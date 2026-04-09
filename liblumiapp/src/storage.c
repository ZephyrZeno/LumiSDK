/**
 * storage.c - Key-value persistent storage
 * Copyright 2026 Lumi Team. Apache-2.0
 */

#include "lumiapp.h"

#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#include <windows.h>
#define close_fd _close
#define mkdir_portable(path) _mkdir(path)
#define open_lock_file(path) _open(path, _O_CREAT | _O_EXCL | _O_RDWR, _S_IREAD | _S_IWRITE)
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#define close_fd close
#define mkdir_portable(path) mkdir(path, 0755)
#define open_lock_file(path) open(path, O_CREAT | O_EXCL | O_RDWR, 0600)
#endif

#define MAX_ENTRIES 1024
#define STORAGE_LOCK_ATTEMPTS 100
#define STORAGE_LOCK_SLEEP_MS 20
#define STORAGE_FORMAT_HEADER "#LUMI_STORAGE_V1"
#define STORAGE_RESERVED_SYSTEM_PREFIX "system."

typedef struct {
    char *key;
    char *value;
} kv_entry_t;

typedef struct {
    bool present;
    long long mtime;
    long long size;
} storage_signature_t;

typedef struct {
    int fd;
    bool held;
    char path[768];
} storage_lock_t;

static kv_entry_t g_store[MAX_ENTRIES];
static int g_store_count = 0;
static bool g_store_loaded = false;
static storage_signature_t g_store_signature = { false, -1, -1 };
static char g_store_path[768] = "";

static void copy_string(char *dst, size_t len, const char *src) {
    size_t used;

    if (!dst || len == 0) {
        return;
    }
    if (!src) {
        dst[0] = '\0';
        return;
    }

    used = strlen(src);
    if (used >= len) {
        used = len - 1;
    }
    memcpy(dst, src, used);
    dst[used] = '\0';
}

static char *dup_string(const char *value) {
    size_t len;
    char *copy;

    if (!value) {
        return NULL;
    }

    len = strlen(value);
    copy = (char *)malloc(len + 1);
    if (!copy) {
        return NULL;
    }

    memcpy(copy, value, len + 1);
    return copy;
}

static void normalize_separators(char *path) {
    if (!path) {
        return;
    }

    for (char *cursor = path; *cursor; cursor++) {
        if (*cursor == '\\') {
            *cursor = '/';
        }
    }
}

static void free_store(void) {
    for (int i = 0; i < g_store_count; i++) {
        free(g_store[i].key);
        free(g_store[i].value);
        g_store[i].key = NULL;
        g_store[i].value = NULL;
    }
    g_store_count = 0;
}

static void sleep_ms(unsigned int delay_ms) {
#ifdef _WIN32
    Sleep(delay_ms);
#else
    usleep(delay_ms * 1000U);
#endif
}

static int find_key(const char *key) {
    for (int i = 0; i < g_store_count; i++) {
        if (g_store[i].key && strcmp(g_store[i].key, key) == 0) {
            return i;
        }
    }
    return -1;
}

static int hex_value(char ch) {
    if (ch >= '0' && ch <= '9') {
        return ch - '0';
    }
    if (ch >= 'a' && ch <= 'f') {
        return ch - 'a' + 10;
    }
    if (ch >= 'A' && ch <= 'F') {
        return ch - 'A' + 10;
    }
    return -1;
}

static char *hex_encode(const char *value) {
    static const char k_hex[] = "0123456789ABCDEF";
    size_t len;
    char *encoded;

    if (!value) {
        return dup_string("");
    }

    len = strlen(value);
    encoded = (char *)malloc(len * 2 + 1);
    if (!encoded) {
        return NULL;
    }

    for (size_t i = 0; i < len; i++) {
        unsigned char byte = (unsigned char)value[i];
        encoded[i * 2] = k_hex[(byte >> 4) & 0x0F];
        encoded[i * 2 + 1] = k_hex[byte & 0x0F];
    }
    encoded[len * 2] = '\0';
    return encoded;
}

static char *hex_decode(const char *value) {
    size_t len;
    char *decoded;

    if (!value) {
        return NULL;
    }

    len = strlen(value);
    if ((len % 2) != 0) {
        return NULL;
    }

    decoded = (char *)malloc(len / 2 + 1);
    if (!decoded) {
        return NULL;
    }

    for (size_t i = 0; i < len; i += 2) {
        int high = hex_value(value[i]);
        int low = hex_value(value[i + 1]);
        if (high < 0 || low < 0) {
            free(decoded);
            return NULL;
        }
        decoded[i / 2] = (char)((high << 4) | low);
    }

    decoded[len / 2] = '\0';
    return decoded;
}

static void storage_path(char *buffer, size_t len) {
    const char *override = getenv("LUMI_STORAGE_PATH");
    const char *base = NULL;

    if (!buffer || len == 0) {
        return;
    }

    if (override && override[0] != '\0') {
        copy_string(buffer, len, override);
        normalize_separators(buffer);
        return;
    }

#ifdef _WIN32
    base = getenv("APPDATA");
    if (base && base[0] != '\0') {
        snprintf(buffer, len, "%s/LumiOS/storage.db", base);
    } else {
        base = getenv("USERPROFILE");
        snprintf(buffer, len, "%s/.lumios/storage.db", base && base[0] != '\0' ? base : ".");
    }
#else
    base = getenv("XDG_DATA_HOME");
    if (base && base[0] != '\0') {
        snprintf(buffer, len, "%s/lumios/storage.db", base);
    } else {
        base = getenv("HOME");
        snprintf(buffer, len, "%s/.lumios/storage.db", base && base[0] != '\0' ? base : ".");
    }
#endif

    normalize_separators(buffer);
}

static void build_sidecar_path(const char *path,
                               const char *suffix,
                               char *buffer,
                               size_t len) {
    if (!buffer || len == 0) {
        return;
    }

    snprintf(buffer, len, "%s%s", path ? path : "", suffix ? suffix : "");
    normalize_separators(buffer);
}

static void invalidate_signature(void) {
    g_store_loaded = false;
    g_store_signature.present = false;
    g_store_signature.mtime = -1;
    g_store_signature.size = -1;
    g_store_path[0] = '\0';
}

static bool read_signature(const char *path, storage_signature_t *signature) {
    struct stat st;

    if (!path || !signature) {
        return false;
    }

    if (stat(path, &st) != 0) {
        if (errno == ENOENT) {
            signature->present = false;
            signature->mtime = -1;
            signature->size = -1;
            return true;
        }
        return false;
    }

    signature->present = true;
    signature->mtime = (long long)st.st_mtime;
    signature->size = (long long)st.st_size;
    return true;
}

static bool signatures_equal(const storage_signature_t *left,
                             const storage_signature_t *right) {
    if (!left || !right) {
        return false;
    }
    if (left->present != right->present) {
        return false;
    }
    if (!left->present) {
        return true;
    }
    return left->mtime == right->mtime && left->size == right->size;
}

static bool same_store_path(const char *path) {
    if (!path) {
        return false;
    }
    return strcmp(g_store_path, path) == 0;
}

static int ensure_parent_dirs(const char *file_path) {
    char buffer[768];
    size_t len;
    size_t start = 0;

    if (!file_path || file_path[0] == '\0') {
        return 0;
    }

    copy_string(buffer, sizeof(buffer), file_path);
    normalize_separators(buffer);
    len = strlen(buffer);

    while (len > 0 && buffer[len - 1] != '/') {
        buffer[--len] = '\0';
    }
    if (len == 0) {
        return 0;
    }

    if (buffer[0] == '/' && buffer[1] != '\0') {
        start = 1;
    } else if (isalpha((unsigned char)buffer[0]) && buffer[1] == ':' && buffer[2] == '/') {
        start = 3;
    }

    for (size_t i = start; buffer[i] != '\0'; i++) {
        char saved;

        if (buffer[i] != '/') {
            continue;
        }

        saved = buffer[i];
        buffer[i] = '\0';
        if (buffer[0] != '\0' && mkdir_portable(buffer) != 0 && errno != EEXIST) {
            buffer[i] = saved;
            return -1;
        }
        buffer[i] = saved;
    }

    return 0;
}

static lumi_result_t acquire_storage_lock(const char *path, storage_lock_t *lock) {
    if (!path || !lock) {
        return LUMI_ERR_INVALID;
    }

    if (ensure_parent_dirs(path) != 0) {
        return LUMI_ERR_IO;
    }

    memset(lock, 0, sizeof(*lock));
    build_sidecar_path(path, ".lock", lock->path, sizeof(lock->path));

    for (int attempt = 0; attempt < STORAGE_LOCK_ATTEMPTS; attempt++) {
        errno = 0;
        lock->fd = open_lock_file(lock->path);
        if (lock->fd >= 0) {
            lock->held = true;
            return LUMI_OK;
        }

        if (errno != EEXIST && errno != EACCES) {
            return LUMI_ERR_IO;
        }
        sleep_ms(STORAGE_LOCK_SLEEP_MS);
    }

    return LUMI_ERR_TIMEOUT;
}

static void release_storage_lock(storage_lock_t *lock) {
    if (!lock || !lock->held) {
        return;
    }

    close_fd(lock->fd);
    remove(lock->path);
    lock->held = false;
    lock->fd = -1;
}

static int flush_file(FILE *file) {
    if (!file || fflush(file) != 0) {
        return -1;
    }

#ifdef _WIN32
    return _commit(_fileno(file));
#else
    return fsync(fileno(file));
#endif
}

static int replace_file_atomically(const char *from_path, const char *to_path) {
#ifdef _WIN32
    if (MoveFileExA(from_path,
                    to_path,
                    MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        return 0;
    }
#else
    if (rename(from_path, to_path) == 0) {
        return 0;
    }
#endif

    remove(from_path);
    return -1;
}

static lumi_result_t write_store_file(const char *path) {
    char temp_path[768];
    FILE *file;

    if (!path || path[0] == '\0') {
        return LUMI_ERR_INVALID;
    }

    if (ensure_parent_dirs(path) != 0) {
        return LUMI_ERR_IO;
    }

    build_sidecar_path(path, ".tmp", temp_path, sizeof(temp_path));
    file = fopen(temp_path, "wb");
    if (!file) {
        return LUMI_ERR_IO;
    }

    fprintf(file, "%s\n", STORAGE_FORMAT_HEADER);
    for (int i = 0; i < g_store_count; i++) {
        char *encoded_key = hex_encode(g_store[i].key);
        char *encoded_value = hex_encode(g_store[i].value);
        if (!encoded_key || !encoded_value) {
            free(encoded_key);
            free(encoded_value);
            fclose(file);
            remove(temp_path);
            return LUMI_ERR_NOMEM;
        }

        fprintf(file, "%s\t%s\n", encoded_key, encoded_value);
        free(encoded_key);
        free(encoded_value);
    }

    if (flush_file(file) != 0) {
        fclose(file);
        remove(temp_path);
        return LUMI_ERR_IO;
    }
    fclose(file);

    if (replace_file_atomically(temp_path, path) != 0) {
        return LUMI_ERR_IO;
    }

    if (!read_signature(path, &g_store_signature)) {
        invalidate_signature();
        return LUMI_ERR_IO;
    }
    copy_string(g_store_path, sizeof(g_store_path), path);
    g_store_loaded = true;
    return LUMI_OK;
}

static bool should_skip_line(const char *line) {
    if (!line || line[0] == '\0') {
        return true;
    }
    if (line[0] == '#') {
        return true;
    }
    return false;
}

static void load_store(bool force_reload) {
    char path[768];
    FILE *file;
    char line[4096];
    storage_signature_t current_signature;

    storage_path(path, sizeof(path));
    if (!read_signature(path, &current_signature)) {
        return;
    }

    if (!force_reload &&
        g_store_loaded &&
        same_store_path(path) &&
        signatures_equal(&g_store_signature, &current_signature)) {
        return;
    }

    free_store();

    if (!current_signature.present) {
        g_store_loaded = true;
        g_store_signature = current_signature;
        copy_string(g_store_path, sizeof(g_store_path), path);
        return;
    }

    file = fopen(path, "rb");
    if (!file) {
        invalidate_signature();
        return;
    }

    while (fgets(line, sizeof(line), file) && g_store_count < MAX_ENTRIES) {
        char *separator;
        char *key;
        char *value;

        line[strcspn(line, "\r\n")] = '\0';
        if (should_skip_line(line)) {
            continue;
        }

        separator = strchr(line, '\t');
        if (!separator) {
            continue;
        }
        *separator++ = '\0';

        key = hex_decode(line);
        value = hex_decode(separator);
        if (!key || !value) {
            free(key);
            free(value);
            continue;
        }

        g_store[g_store_count].key = key;
        g_store[g_store_count].value = value;
        g_store_count++;
    }

    fclose(file);
    g_store_loaded = true;
    g_store_signature = current_signature;
    copy_string(g_store_path, sizeof(g_store_path), path);
}

static bool is_reserved_key(const char *key) {
    if (!key) {
        return false;
    }
    return strncmp(key,
                   STORAGE_RESERVED_SYSTEM_PREFIX,
                   strlen(STORAGE_RESERVED_SYSTEM_PREFIX)) == 0;
}

static lumi_result_t remove_store_file(const char *path) {
    char temp_path[768];

    if (!path || path[0] == '\0') {
        return LUMI_ERR_INVALID;
    }

    if (remove(path) != 0 && errno != ENOENT) {
        return LUMI_ERR_IO;
    }

    build_sidecar_path(path, ".tmp", temp_path, sizeof(temp_path));
    remove(temp_path);
    g_store_loaded = true;
    g_store_signature.present = false;
    g_store_signature.mtime = -1;
    g_store_signature.size = -1;
    copy_string(g_store_path, sizeof(g_store_path), path);
    return LUMI_OK;
}

static lumi_result_t set_key_internal(const char *key,
                                      const char *value,
                                      bool allow_reserved) {
    char path[768];
    int idx;
    storage_lock_t lock;
    lumi_result_t lock_result;

    if (!key || !value) {
        return LUMI_ERR_INVALID;
    }
    if (is_reserved_key(key) && !allow_reserved) {
        return LUMI_ERR_PERMISSION;
    }

    storage_path(path, sizeof(path));
    lock_result = acquire_storage_lock(path, &lock);
    if (lock_result != LUMI_OK) {
        return lock_result;
    }

    load_store(true);
    idx = find_key(key);
    if (idx >= 0) {
        char *updated = dup_string(value);
        lumi_result_t result;
        if (!updated) {
            release_storage_lock(&lock);
            return LUMI_ERR_NOMEM;
        }
        free(g_store[idx].value);
        g_store[idx].value = updated;
        result = write_store_file(path);
        release_storage_lock(&lock);
        return result;
    }

    if (g_store_count >= MAX_ENTRIES) {
        release_storage_lock(&lock);
        return LUMI_ERR_NOMEM;
    }

    g_store[g_store_count].key = dup_string(key);
    g_store[g_store_count].value = dup_string(value);
    if (!g_store[g_store_count].key || !g_store[g_store_count].value) {
        free(g_store[g_store_count].key);
        free(g_store[g_store_count].value);
        g_store[g_store_count].key = NULL;
        g_store[g_store_count].value = NULL;
        release_storage_lock(&lock);
        return LUMI_ERR_NOMEM;
    }

    g_store_count++;
    {
        lumi_result_t result = write_store_file(path);
        release_storage_lock(&lock);
        return result;
    }
}

static lumi_result_t remove_key_internal(const char *key, bool allow_reserved) {
    char path[768];
    int idx;
    storage_lock_t lock;
    lumi_result_t lock_result;

    if (!key) {
        return LUMI_ERR_INVALID;
    }
    if (is_reserved_key(key) && !allow_reserved) {
        return LUMI_ERR_PERMISSION;
    }

    storage_path(path, sizeof(path));
    lock_result = acquire_storage_lock(path, &lock);
    if (lock_result != LUMI_OK) {
        return lock_result;
    }

    load_store(true);
    idx = find_key(key);
    if (idx < 0) {
        release_storage_lock(&lock);
        return LUMI_ERR_NOT_FOUND;
    }

    free(g_store[idx].key);
    free(g_store[idx].value);

    for (int i = idx; i < g_store_count - 1; i++) {
        g_store[i] = g_store[i + 1];
    }
    g_store_count--;
    g_store[g_store_count].key = NULL;
    g_store[g_store_count].value = NULL;

    {
        lumi_result_t result;

        if (g_store_count == 0) {
            result = remove_store_file(path);
        } else {
            result = write_store_file(path);
        }
        release_storage_lock(&lock);
        return result;
    }
}

static lumi_result_t clear_store_internal(bool include_reserved) {
    char path[768];
    storage_lock_t lock;
    lumi_result_t lock_result;

    storage_path(path, sizeof(path));
    lock_result = acquire_storage_lock(path, &lock);
    if (lock_result != LUMI_OK) {
        return lock_result;
    }

    load_store(true);

    if (!include_reserved) {
        int write_index = 0;
        bool removed_any = false;

        for (int i = 0; i < g_store_count; i++) {
            if (is_reserved_key(g_store[i].key)) {
                if (write_index != i) {
                    g_store[write_index] = g_store[i];
                }
                write_index++;
                continue;
            }

            free(g_store[i].key);
            free(g_store[i].value);
            removed_any = true;
        }

        for (int i = write_index; i < g_store_count; i++) {
            g_store[i].key = NULL;
            g_store[i].value = NULL;
        }
        g_store_count = write_index;

        if (!removed_any) {
            release_storage_lock(&lock);
            return LUMI_OK;
        }
        if (g_store_count > 0) {
            lumi_result_t result = write_store_file(path);
            release_storage_lock(&lock);
            return result;
        }
    } else {
        free_store();
    }

    {
        lumi_result_t result = remove_store_file(path);
        release_storage_lock(&lock);
        return result;
    }
}

lumi_result_t lumi_storage_set(const char *key, const char *value) {
    return set_key_internal(key, value, false);
}

const char *lumi_storage_get(const char *key) {
    int idx;

    if (!key) {
        return NULL;
    }

    load_store(false);
    idx = find_key(key);
    return (idx >= 0) ? g_store[idx].value : NULL;
}

lumi_result_t lumi_storage_remove(const char *key) {
    return remove_key_internal(key, false);
}

lumi_result_t lumi_storage_clear(void) {
    return clear_store_internal(false);
}

lumi_result_t lumi_storage_set_reserved(const char *key, const char *value) {
    return set_key_internal(key, value, true);
}

lumi_result_t lumi_storage_remove_reserved(const char *key) {
    return remove_key_internal(key, true);
}

lumi_result_t lumi_storage_clear_all(void) {
    return clear_store_internal(true);
}
