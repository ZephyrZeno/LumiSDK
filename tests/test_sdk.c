/**
 * test_sdk.c — Unit tests for liblumiapp
 * Copyright 2026 Lumi Team. Apache-2.0
 */

#include "lumiapp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

static int tests_run = 0;
static int tests_passed = 0;

static void set_storage_path_env(const char *path) {
#ifdef _WIN32
    _putenv_s("LUMI_STORAGE_PATH", path ? path : "");
#else
    if (path && path[0] != '\0') {
        setenv("LUMI_STORAGE_PATH", path, 1);
    } else {
        unsetenv("LUMI_STORAGE_PATH");
    }
#endif
}

static void make_storage_test_path(char *buffer, size_t len, const char *name) {
    const char *base = NULL;

#ifdef _WIN32
    base = getenv("TEMP");
    if (!base || base[0] == '\0') {
        base = "C:/Windows/Temp";
    }
#else
    base = getenv("TMPDIR");
    if (!base || base[0] == '\0') {
        base = "/tmp";
    }
#endif

    snprintf(buffer, len, "%s/%s", base, name ? name : "lumi_storage_test.db");
}

static void build_storage_sidecar_path(char *buffer,
                                       size_t len,
                                       const char *path,
                                       const char *suffix) {
    size_t path_len = path ? strlen(path) : 0;
    size_t suffix_len = suffix ? strlen(suffix) : 0;

    assert(buffer != NULL);
    assert(len > 0);
    assert(path_len + suffix_len + 1 <= len);

    if (path_len > 0) {
        memcpy(buffer, path, path_len);
    }
    if (suffix_len > 0) {
        memcpy(buffer + path_len, suffix, suffix_len);
    }
    buffer[path_len + suffix_len] = '\0';
}

static void cleanup_storage_test_files(const char *path) {
    char lock_path[512];
    char temp_path[512];

    if (!path || path[0] == '\0') {
        return;
    }

    build_storage_sidecar_path(lock_path, sizeof(lock_path), path, ".lock");
    build_storage_sidecar_path(temp_path, sizeof(temp_path), path, ".tmp");
    remove(path);
    remove(lock_path);
    remove(temp_path);
}

static void assert_storage_sidecars_clean(const char *path) {
    char lock_path[512];
    char temp_path[512];

    build_storage_sidecar_path(lock_path, sizeof(lock_path), path, ".lock");
    build_storage_sidecar_path(temp_path, sizeof(temp_path), path, ".tmp");
    assert(lumi_file_exists(lock_path) == false);
    assert(lumi_file_exists(temp_path) == false);
}

static size_t read_text_file(const char *path, char *buffer, size_t len) {
    FILE *file;
    size_t used;

    if (!path || !buffer || len == 0) {
        return 0;
    }

    file = fopen(path, "rb");
    assert(file != NULL);
    used = fread(buffer, 1, len - 1, file);
    buffer[used] = '\0';
    fclose(file);
    return used;
}

static void write_hex_encoded(FILE *file, const char *value) {
    static const char k_hex[] = "0123456789ABCDEF";
    const unsigned char *cursor = (const unsigned char *)(value ? value : "");

    assert(file != NULL);

    while (*cursor != '\0') {
        fputc(k_hex[(*cursor >> 4) & 0x0F], file);
        fputc(k_hex[*cursor & 0x0F], file);
        cursor++;
    }
}

static void write_legacy_storage_file(const char *path,
                                      const char *key,
                                      const char *value) {
    FILE *file = fopen(path, "wb");

    assert(file != NULL);
    write_hex_encoded(file, key);
    fputc('\t', file);
    write_hex_encoded(file, value);
    fputc('\n', file);
    fclose(file);
}

#define TEST(name) do { \
    printf("  TEST %-40s ", #name); \
    tests_run++; \
    test_##name(); \
    tests_passed++; \
    printf("PASS\n"); \
} while(0)

/* ── Result codes ──────────────────────────────────────────────── */

static void test_result_str(void) {
    assert(strcmp(lumi_result_str(LUMI_OK), "OK") == 0);
    assert(strcmp(lumi_result_str(LUMI_ERR_NOMEM), "Out of memory") == 0);
    assert(strcmp(lumi_result_str(LUMI_ERR_INVALID), "Invalid argument") == 0);
    assert(strcmp(lumi_result_str(LUMI_ERR_NOT_FOUND), "Not found") == 0);
    assert(strcmp(lumi_result_str(LUMI_ERR_IO), "I/O error") == 0);
}

/* ── Logging ───────────────────────────────────────────────────── */

static void test_log(void) {
    lumi_log_set_level(LUMI_LOG_VERBOSE);
    lumi_log(LUMI_LOG_INFO, "test", "Log test message: %d", 42);
    lumi_log(LUMI_LOG_ERROR, "test", "Error test");
    lumi_log_set_level(LUMI_LOG_INFO);
    /* If we get here without crash, logging works */
}

/* ── App lifecycle ─────────────────────────────────────────────── */

static int create_called = 0;
static int start_called = 0;
static int resume_called = 0;
static int pause_called = 0;
static int stop_called = 0;
static int destroy_called = 0;

static void on_create(lumi_app_t *app, void *ud) {
    (void)app; (void)ud;
    create_called = 1;
}

static void on_destroy_cb(lumi_app_t *app, void *ud) {
    (void)app; (void)ud;
    destroy_called = 1;
}

static void on_start_cb(lumi_app_t *app, void *ud) {
    (void)app; (void)ud;
    start_called = 1;
}

static void on_resume_cb(lumi_app_t *app, void *ud) {
    (void)app; (void)ud;
    resume_called = 1;
}

static void on_pause_cb(lumi_app_t *app, void *ud) {
    (void)app; (void)ud;
    pause_called = 1;
}

static void on_stop_cb(lumi_app_t *app, void *ud) {
    (void)app; (void)ud;
    stop_called = 1;
}

static void test_app_lifecycle(void) {
    lumi_manifest_t manifest = {
        .app_id  = "com.test.app",
        .name    = "TestApp",
        .version = "1.0.0",
        .icon    = NULL,
    };
    lumi_lifecycle_t lc = {
        .on_create  = on_create,
        .on_start   = on_start_cb,
        .on_resume  = on_resume_cb,
        .on_pause   = on_pause_cb,
        .on_stop    = on_stop_cb,
        .on_destroy = on_destroy_cb,
    };

    int userdata = 42;
    lumi_app_t *app = lumi_app_create(&manifest, &lc, &userdata);
    assert(app != NULL);

    const lumi_manifest_t *m = lumi_app_get_manifest(app);
    assert(m != NULL);
    assert(strcmp(m->app_id, "com.test.app") == 0);
    assert(strcmp(m->name, "TestApp") == 0);

    void *ud = lumi_app_get_userdata(app);
    assert(ud == &userdata);
    assert(lumi_app_is_running(app) == false);
    assert(lumi_app_is_paused(app) == false);
    assert(lumi_app_pause(app) == LUMI_ERR_INVALID);
    assert(lumi_app_resume(app) == LUMI_ERR_INVALID);

    /* run will call on_create then exit (headless) */
    create_called = 0;
    start_called = 0;
    resume_called = 0;
    pause_called = 0;
    stop_called = 0;
    lumi_app_run(app);
    assert(create_called == 1);
    assert(start_called == 1);
    assert(resume_called == 1);
    assert(pause_called == 1);
    assert(stop_called == 1);
    assert(lumi_app_is_running(app) == false);
    assert(lumi_app_is_paused(app) == false);

    destroy_called = 0;
    lumi_app_destroy(app);
    assert(destroy_called == 1);
}

static void test_app_null(void) {
    assert(lumi_app_create(NULL, NULL, NULL) == NULL);
    lumi_app_destroy(NULL); /* should not crash */
}

static void test_manifest_permissions(void) {
    const char *permissions[] = {
        LUMI_PERMISSION_SYSTEM_SESSION_WRITE,
        LUMI_PERMISSION_SYSTEM_DISPLAY_WRITE,
    };
    lumi_manifest_t manifest = {
        .app_id = "com.test.permissions",
        .name = "PermissionTest",
        .version = "1.0.0",
        .icon = NULL,
        .permissions = permissions,
        .permission_count = sizeof(permissions) / sizeof(permissions[0]),
    };
    lumi_lifecycle_t lc = {0};
    lumi_app_t *app = lumi_app_create(&manifest, &lc, NULL);
    const lumi_manifest_t *stored;

    assert(app != NULL);
    stored = lumi_app_get_manifest(app);
    assert(stored != NULL);
    assert(lumi_manifest_get_permission_count(stored) == 2U);
    assert(lumi_manifest_has_permission(stored, LUMI_PERMISSION_SYSTEM_SESSION_WRITE) == true);
    assert(lumi_manifest_has_permission(stored, LUMI_PERMISSION_SYSTEM_DISPLAY_WRITE) == true);
    assert(lumi_manifest_has_permission(stored, LUMI_PERMISSION_SYSTEM_DEVICE_WRITE) == false);
    assert(lumi_app_has_permission(app, LUMI_PERMISSION_SYSTEM_SESSION_WRITE) == true);
    assert(lumi_app_has_permission(app, "unknown.permission") == false);

    lumi_app_destroy(app);
}

/* ── View system ───────────────────────────────────────────────── */

static void test_view_create(void) {
    lumi_view_t *col = lumi_column();
    assert(col != NULL);
    assert(lumi_view_get_type(col) == LUMI_VIEW_COLUMN);
    assert(lumi_view_get_visible(col) == true);

    lumi_view_t *txt = lumi_text("Hello");
    assert(txt != NULL);
    assert(strcmp(lumi_text_get_content(txt), "Hello") == 0);

    lumi_view_t *btn = lumi_button("Click");
    assert(btn != NULL);
    assert(lumi_view_get_type(btn) == LUMI_VIEW_BUTTON);

    lumi_view_destroy(col);
    lumi_view_destroy(txt);
    lumi_view_destroy(btn);
}

static void test_view_tree(void) {
    lumi_view_t *col = lumi_column();
    lumi_view_t *t1 = lumi_text("A");
    lumi_view_t *t2 = lumi_text("B");
    lumi_view_t *row = lumi_row();

    lumi_view_add_child(col, t1);
    lumi_view_add_child(col, t2);
    lumi_view_add_child(col, t2); /* duplicate should be ignored */
    lumi_view_add_child(t1, t1);  /* self add should be ignored */
    lumi_view_add_child(row, t2); /* moving child should detach from old parent */

    /* remove child */
    lumi_view_remove_child(col, t1);

    /* destroy trees (should recursively free moved child only once) */
    lumi_view_destroy(col);
    lumi_view_destroy(row);
    /* t1 was removed, free separately */
    lumi_view_destroy(t1);
}

static void test_view_properties(void) {
    lumi_view_t *v = lumi_text("test");

    lumi_view_set_id(v, "my-text");
    assert(strcmp(lumi_view_get_id(v), "my-text") == 0);

    lumi_view_set_visible(v, false);
    assert(lumi_view_get_visible(v) == false);

    lumi_view_set_width(v, 100.0f);
    lumi_view_set_height(v, 50.0f);
    lumi_view_set_background(v, 0xFF0000FF);
    lumi_view_set_font_size(v, 18.0f);
    lumi_view_set_border_radius(v, 8.0f);
    lumi_view_set_opacity(v, 0.75f);
    lumi_view_set_blur_radius(v, 24.0f);
    lumi_view_set_saturation(v, 1.8f);
    lumi_view_set_corner_smoothness(v, 0.95f);
    lumi_view_set_glass_highlight(v, 0.42f, 0xFFFFFFE8);
    lumi_view_set_glass_refraction(v, 1.4f);
    lumi_view_set_glass_backdrop_zoom(v, 1.08f);
    lumi_view_set_glass_chromatic_shift(v, 0.20f);
    lumi_view_set_glass_noise(v, 0.18f);
    lumi_view_set_border(v, 1.0f, 0xFFFFFFFF);
    lumi_view_set_shadow(v, 18.0f, 0x00000022);
    lumi_view_set_motion(v, 350, 400.0f, 28.0f, 1.0f);

    assert(lumi_view_get_opacity(v) == 0.75f);
    assert(lumi_view_get_blur_radius(v) == 24.0f);
    assert(lumi_view_get_saturation(v) == 1.8f);
    assert(lumi_view_get_corner_smoothness(v) == 0.95f);
    assert(lumi_view_get_glass_highlight_opacity(v) == 0.42f);
    assert(lumi_view_get_glass_highlight_color(v) == 0xFFFFFFE8);
    assert(lumi_view_get_glass_refraction(v) == 1.4f);
    assert(lumi_view_get_glass_backdrop_zoom(v) == 1.08f);
    assert(lumi_view_get_glass_chromatic_shift(v) == 0.20f);
    assert(lumi_view_get_glass_noise(v) == 0.18f);
    assert(lumi_view_get_border_width(v) == 1.0f);
    assert(lumi_view_get_border_color(v) == 0xFFFFFFFF);
    assert(lumi_view_get_shadow_blur(v) == 18.0f);
    assert(lumi_view_get_shadow_color(v) == 0x00000022);
    assert(lumi_view_get_motion_duration(v) == 350);

    lumi_text_set_content(v, "updated");
    assert(strcmp(lumi_text_get_content(v), "updated") == 0);

    lumi_view_destroy(v);
}

static int click_count = 0;
static void on_click(lumi_view_t *v, void *ud) {
    (void)v; (void)ud;
    click_count++;
}

static void test_view_callbacks(void) {
    lumi_view_t *btn = lumi_button("Test");
    lumi_view_on_click(btn, on_click, NULL);
    /* callbacks are stored but not triggered in test — no crash means OK */
    lumi_view_destroy(btn);
}

/* ── Storage ───────────────────────────────────────────────────── */

static void test_storage(void) {
    char path[512];
    make_storage_test_path(path, sizeof(path), "lumi_sdk_storage_test.db");
    set_storage_path_env(path);
    cleanup_storage_test_files(path);
    lumi_storage_clear_all();

    assert(lumi_storage_set("key1", "value1") == LUMI_OK);
    assert(lumi_storage_set("key2", "value2") == LUMI_OK);

    const char *v = lumi_storage_get("key1");
    assert(v != NULL);
    assert(strcmp(v, "value1") == 0);

    assert(lumi_storage_get("nonexist") == NULL);

    /* overwrite */
    assert(lumi_storage_set("key1", "updated") == LUMI_OK);
    assert(strcmp(lumi_storage_get("key1"), "updated") == 0);

    /* remove */
    assert(lumi_storage_remove("key1") == LUMI_OK);
    assert(lumi_storage_get("key1") == NULL);
    assert(lumi_storage_remove("key1") == LUMI_ERR_NOT_FOUND);

    /* clear */
    assert(lumi_storage_clear() == LUMI_OK);
    assert(lumi_storage_get("key2") == NULL);
    assert(lumi_file_exists(path) == false);
    set_storage_path_env(NULL);
}

static void test_storage_invalid(void) {
    assert(lumi_storage_set(NULL, "v") == LUMI_ERR_INVALID);
    assert(lumi_storage_set("k", NULL) == LUMI_ERR_INVALID);
    assert(lumi_storage_get(NULL) == NULL);
    assert(lumi_storage_remove(NULL) == LUMI_ERR_INVALID);
}

static void test_storage_file_backing(void) {
    char path[512];

    make_storage_test_path(path, sizeof(path), "lumi_sdk_storage_file_test.db");
    set_storage_path_env(path);
    cleanup_storage_test_files(path);
    lumi_storage_clear_all();

    assert(lumi_storage_set("app.theme", "glass") == LUMI_OK);
    assert(lumi_file_exists(path) == true);
    assert(strcmp(lumi_storage_get("app.theme"), "glass") == 0);

    assert(lumi_storage_set("app.theme", "liquid") == LUMI_OK);
    assert(strcmp(lumi_storage_get("app.theme"), "liquid") == 0);

    assert(lumi_storage_clear_all() == LUMI_OK);
    assert(lumi_file_exists(path) == false);
    assert_storage_sidecars_clean(path);
    set_storage_path_env(NULL);
}

static void test_storage_format_header(void) {
    char path[512];
    char content[1024];

    make_storage_test_path(path, sizeof(path), "lumi_sdk_storage_header_test.db");
    set_storage_path_env(path);
    cleanup_storage_test_files(path);
    lumi_storage_clear_all();

    assert(lumi_storage_set("app.theme", "liquid-glass") == LUMI_OK);
    assert(read_text_file(path, content, sizeof(content)) > 0);
    assert(strncmp(content, "#LUMI_STORAGE_V1\n", strlen("#LUMI_STORAGE_V1\n")) == 0);
    assert_storage_sidecars_clean(path);

    assert(lumi_storage_clear_all() == LUMI_OK);
    assert(lumi_file_exists(path) == false);
    assert_storage_sidecars_clean(path);
    set_storage_path_env(NULL);
}

static void test_storage_path_switch_reload(void) {
    char first_path[512];
    char second_path[512];

    make_storage_test_path(first_path, sizeof(first_path), "lumi_sdk_storage_switch_a.db");
    make_storage_test_path(second_path, sizeof(second_path), "lumi_sdk_storage_switch_b.db");
    cleanup_storage_test_files(first_path);
    cleanup_storage_test_files(second_path);

    set_storage_path_env(first_path);
    lumi_storage_clear_all();
    assert(lumi_storage_set("profile.name", "alpha") == LUMI_OK);

    set_storage_path_env(second_path);
    lumi_storage_clear_all();
    assert(lumi_storage_set("profile.name", "beta") == LUMI_OK);

    set_storage_path_env(first_path);
    assert(strcmp(lumi_storage_get("profile.name"), "alpha") == 0);

    set_storage_path_env(second_path);
    assert(strcmp(lumi_storage_get("profile.name"), "beta") == 0);

    assert(lumi_storage_clear_all() == LUMI_OK);
    set_storage_path_env(first_path);
    assert(lumi_storage_clear_all() == LUMI_OK);
    set_storage_path_env(NULL);
}

static void test_storage_legacy_compatibility(void) {
    char path[512];
    char content[1024];

    make_storage_test_path(path, sizeof(path), "lumi_sdk_storage_legacy_test.db");
    set_storage_path_env(path);
    cleanup_storage_test_files(path);
    write_legacy_storage_file(path, "legacy.key", "legacy-value");

    assert(strcmp(lumi_storage_get("legacy.key"), "legacy-value") == 0);
    assert(lumi_storage_set("modern.key", "modern-value") == LUMI_OK);
    assert(strcmp(lumi_storage_get("legacy.key"), "legacy-value") == 0);
    assert(strcmp(lumi_storage_get("modern.key"), "modern-value") == 0);

    assert(read_text_file(path, content, sizeof(content)) > 0);
    assert(strncmp(content, "#LUMI_STORAGE_V1\n", strlen("#LUMI_STORAGE_V1\n")) == 0);
    assert_storage_sidecars_clean(path);

    assert(lumi_storage_clear_all() == LUMI_OK);
    set_storage_path_env(NULL);
}

static void test_storage_reserved_namespace_guard(void) {
    char path[512];

    make_storage_test_path(path, sizeof(path), "lumi_sdk_storage_reserved_test.db");
    set_storage_path_env(path);
    cleanup_storage_test_files(path);
    assert(lumi_storage_clear_all() == LUMI_OK);

    assert(lumi_storage_set("system.wifi", "true") == LUMI_ERR_PERMISSION);
    assert(lumi_storage_remove("system.wifi") == LUMI_ERR_PERMISSION);
    assert(lumi_storage_set_reserved("system.wifi", "true") == LUMI_OK);
    assert(strcmp(lumi_storage_get("system.wifi"), "true") == 0);

    assert(lumi_storage_set("app.theme", "liquid") == LUMI_OK);
    assert(lumi_storage_clear() == LUMI_OK);
    assert(strcmp(lumi_storage_get("system.wifi"), "true") == 0);
    assert(lumi_storage_get("app.theme") == NULL);

    assert(lumi_storage_remove_reserved("system.wifi") == LUMI_OK);
    assert(lumi_storage_get("system.wifi") == NULL);
    assert(lumi_storage_clear_all() == LUMI_OK);
    set_storage_path_env(NULL);
}

static int event_received = 0;
static char event_type_seen[64];
static char event_source_seen[64];
static char event_payload_seen[256];

static void on_event(const lumi_event_t *event, void *userdata) {
    (void)userdata;

    event_received++;
    snprintf(event_type_seen, sizeof(event_type_seen), "%s", event->type ? event->type : "");
    snprintf(event_source_seen, sizeof(event_source_seen), "%s", event->source_app ? event->source_app : "");
    snprintf(event_payload_seen, sizeof(event_payload_seen), "%s", event->payload ? event->payload : "");
}

static void test_event_bus(void) {
    lumi_event_t event = {
        .channel = LUMI_EVENT_CHANNEL_SYSTEM,
        .type = "system.state.updated",
        .source_app = "com.test.permissions",
        .payload = "writer=test;active_app=com.test.permissions",
    };

    event_received = 0;
    event_type_seen[0] = '\0';
    event_source_seen[0] = '\0';
    event_payload_seen[0] = '\0';

    assert(lumi_event_subscribe(LUMI_EVENT_CHANNEL_SYSTEM,
                                "system.state.updated",
                                on_event,
                                NULL) == LUMI_OK);
    assert(lumi_event_publish(&event) == LUMI_OK);
    assert(event_received == 1);
    assert(strcmp(event_type_seen, "system.state.updated") == 0);
    assert(strcmp(event_source_seen, "com.test.permissions") == 0);
    assert(strstr(event_payload_seen, "writer=test") != NULL);
    assert(lumi_event_subscribe(NULL, "event", on_event, NULL) == LUMI_ERR_INVALID);
    assert(lumi_event_publish(NULL) == LUMI_ERR_INVALID);
}

/* ── Notifications ─────────────────────────────────────────────── */

static void test_notify(void) {
    assert(lumi_notify_simple("Test Title", "Test Body") == LUMI_OK);
    assert(lumi_notify_simple(NULL, "body") == LUMI_ERR_INVALID);

    lumi_notification_t n = {
        .title = "Alert",
        .body = "Something happened",
        .icon = "alert.png",
        .channel = "alerts",
        .priority = 1,
    };
    assert(lumi_notify(&n) == LUMI_OK);
    assert(lumi_notify(NULL) == LUMI_ERR_INVALID);
}

/* ── Intent / IPC ──────────────────────────────────────────────── */

static int intent_received = 0;
static void intent_cb(const lumi_intent_t *intent, void *ud) {
    (void)ud;
    if (intent && intent->action) intent_received = 1;
}

static void test_intent(void) {
    intent_received = 0;
    assert(lumi_intent_register("com.test.ACTION", intent_cb, NULL) == LUMI_OK);

    lumi_intent_t intent = {
        .action = "com.test.ACTION",
        .data = "hello",
        .mime_type = NULL,
        .target_app = NULL,
    };
    assert(lumi_intent_send(&intent) == LUMI_OK);
    assert(intent_received == 1);

    assert(lumi_intent_send(NULL) == LUMI_ERR_INVALID);
    assert(lumi_intent_register(NULL, intent_cb, NULL) == LUMI_ERR_INVALID);
}

/* ── File utilities ────────────────────────────────────────────── */

static void test_file(void) {
    char path[512];
    const char *data = "Hello LumiOS!";

    make_storage_test_path(path, sizeof(path), "lumi_test_file.txt");
    remove(path);
    assert(lumi_file_write(path, data, strlen(data)) == LUMI_OK);
    assert(lumi_file_exists(path) == true);

    char *read_data = NULL;
    size_t read_len = 0;
    assert(lumi_file_read(path, &read_data, &read_len) == LUMI_OK);
    assert(read_len == strlen(data));
    assert(strcmp(read_data, data) == 0);
    free(read_data);

    assert(lumi_file_remove(path) == LUMI_OK);
    assert(lumi_file_exists(path) == false);

    assert(lumi_file_read(NULL, NULL, NULL) == LUMI_ERR_INVALID);
    assert(lumi_file_write(NULL, NULL, 0) == LUMI_ERR_INVALID);
}

/* ── Timer ─────────────────────────────────────────────────────── */

static void timer_cb_fn(void *ud) { (void)ud; }

static void test_timer(void) {
    int id = lumi_timer_set(1000, false, timer_cb_fn, NULL);
    assert(id > 0);

    int id2 = lumi_timer_set(500, true, timer_cb_fn, NULL);
    assert(id2 > id);

    lumi_timer_cancel(id);
    lumi_timer_cancel(id2);
    lumi_timer_cancel(9999); /* non-existent, should not crash */

    assert(lumi_timer_set(0, false, NULL, NULL) == -1);
}

/* ── Main ──────────────────────────────────────────────────────── */

int main(void) {
    printf("=== LumiSDK Test Suite ===\n\n");

    printf("Result codes:\n");
    TEST(result_str);

    printf("\nLogging:\n");
    TEST(log);

    printf("\nApp lifecycle:\n");
    TEST(app_lifecycle);
    TEST(app_null);
    TEST(manifest_permissions);

    printf("\nView system:\n");
    TEST(view_create);
    TEST(view_tree);
    TEST(view_properties);
    TEST(view_callbacks);

    printf("\nStorage:\n");
    TEST(storage);
    TEST(storage_invalid);
    TEST(storage_file_backing);
    TEST(storage_format_header);
    TEST(storage_path_switch_reload);
    TEST(storage_legacy_compatibility);
    TEST(storage_reserved_namespace_guard);

    printf("\nServices:\n");
    TEST(event_bus);

    printf("\nNotifications:\n");
    TEST(notify);

    printf("\nIntent/IPC:\n");
    TEST(intent);

    printf("\nFile utilities:\n");
    TEST(file);

    printf("\nTimer:\n");
    TEST(timer);

    printf("\n=== Results: %d/%d passed ===\n", tests_passed, tests_run);
    return (tests_passed == tests_run) ? 0 : 1;
}
