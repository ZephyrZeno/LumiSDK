/**
 * app.c — Application lifecycle management
 * Copyright 2026 Lumi Team. Apache-2.0
 */

#include "lumiapp.h"
#include <stdlib.h>
#include <string.h>
#include <signal.h>

struct lumi_app {
    lumi_manifest_t  manifest;
    lumi_lifecycle_t lifecycle;
    void            *userdata;
    lumi_view_t     *root_view;
    bool             running;
    bool             paused;
};

static lumi_app_t *g_current_app = NULL;

static void free_manifest(lumi_manifest_t *manifest) {
    if (!manifest) {
        return;
    }

    if (manifest->permissions) {
        for (size_t i = 0; i < manifest->permission_count; i++) {
            free((void *)manifest->permissions[i]);
        }
        free((void *)manifest->permissions);
    }

    free((void *)manifest->app_id);
    free((void *)manifest->name);
    free((void *)manifest->version);
    free((void *)manifest->icon);
    memset(manifest, 0, sizeof(*manifest));
}

static bool copy_manifest(lumi_manifest_t *dst, const lumi_manifest_t *src) {
    if (!dst || !src) {
        return false;
    }

    memset(dst, 0, sizeof(*dst));
    dst->app_id  = src->app_id  ? strdup(src->app_id)  : NULL;
    dst->name    = src->name    ? strdup(src->name)    : NULL;
    dst->version = src->version ? strdup(src->version) : NULL;
    dst->icon    = src->icon    ? strdup(src->icon)    : NULL;

    if (src->permission_count > 0) {
        const char **permissions =
            calloc(src->permission_count, sizeof(const char *));

        if (!permissions) {
            free_manifest(dst);
            return false;
        }

        dst->permissions = permissions;
        dst->permission_count = src->permission_count;
        for (size_t i = 0; i < src->permission_count; i++) {
            if (!src->permissions || !src->permissions[i]) {
                continue;
            }

            permissions[i] = strdup(src->permissions[i]);
            if (!permissions[i]) {
                free_manifest(dst);
                return false;
            }
        }
    }

    return true;
}

static void app_invoke(void (*callback)(lumi_app_t *app, void *userdata),
                       lumi_app_t *app) {
    if (callback) {
        callback(app, app->userdata);
    }
}

static void sigint_handler(int sig) {
    (void)sig;
    if (g_current_app) {
        g_current_app->running = false;
    }
}

lumi_app_t *lumi_app_create(const lumi_manifest_t *manifest,
                             const lumi_lifecycle_t *lifecycle,
                             void *userdata) {
    if (!manifest || !lifecycle) return NULL;

    lumi_app_t *app = calloc(1, sizeof(lumi_app_t));
    if (!app) return NULL;

    if (!copy_manifest(&app->manifest, manifest)) {
        free(app);
        return NULL;
    }
    app->lifecycle = *lifecycle;
    app->userdata  = userdata;
    app->running   = false;
    app->paused    = false;
    app->root_view = NULL;

    lumi_log(LUMI_LOG_INFO, "app", "Created app: %s (%s) v%s",
             app->manifest.name ? app->manifest.name : "?",
             app->manifest.app_id ? app->manifest.app_id : "?",
             app->manifest.version ? app->manifest.version : "?");

    return app;
}

void lumi_app_destroy(lumi_app_t *app) {
    if (!app) return;

    if (app->lifecycle.on_destroy) {
        app->lifecycle.on_destroy(app, app->userdata);
    }

    if (app->root_view) {
        lumi_view_destroy(app->root_view);
    }

    free_manifest(&app->manifest);
    free(app);

    if (g_current_app == app) {
        g_current_app = NULL;
    }
}

int lumi_app_run(lumi_app_t *app) {
    if (!app) return -1;

    g_current_app = app;
    signal(SIGINT, sigint_handler);

    app->running = true;
    app->paused = true;

    app_invoke(app->lifecycle.on_create, app);
    app_invoke(app->lifecycle.on_start, app);
    lumi_app_resume(app);

    lumi_log(LUMI_LOG_INFO, "app", "Entering main loop");

    /* Main event loop (simplified — real impl ties into Wayland) */
    while (app->running) {
        /* TODO: integrate with Wayland/display event loop */
        /* For now, just a stub that breaks immediately in headless mode */
        break;
    }

    lumi_app_pause(app);
    app_invoke(app->lifecycle.on_stop, app);
    app->running = false;
    app->paused = false;

    lumi_log(LUMI_LOG_INFO, "app", "App stopped");
    return 0;
}

void lumi_app_quit(lumi_app_t *app) {
    if (app) {
        app->running = false;
    }
}

lumi_result_t lumi_app_pause(lumi_app_t *app) {
    if (!app || !app->running) return LUMI_ERR_INVALID;
    if (app->paused) return LUMI_OK;

    app->paused = true;
    app_invoke(app->lifecycle.on_pause, app);
    return LUMI_OK;
}

lumi_result_t lumi_app_resume(lumi_app_t *app) {
    if (!app || !app->running) return LUMI_ERR_INVALID;
    if (!app->paused) return LUMI_OK;

    app->paused = false;
    app_invoke(app->lifecycle.on_resume, app);
    return LUMI_OK;
}

bool lumi_app_is_running(const lumi_app_t *app) {
    return app ? app->running : false;
}

bool lumi_app_is_paused(const lumi_app_t *app) {
    return app ? app->paused : false;
}

void *lumi_app_get_userdata(lumi_app_t *app) {
    return app ? app->userdata : NULL;
}

const lumi_manifest_t *lumi_app_get_manifest(lumi_app_t *app) {
    return app ? &app->manifest : NULL;
}

bool lumi_manifest_has_permission(const lumi_manifest_t *manifest, const char *permission) {
    if (!manifest || !permission || permission[0] == '\0') {
        return false;
    }

    for (size_t i = 0; i < manifest->permission_count; i++) {
        if (manifest->permissions &&
            manifest->permissions[i] &&
            strcmp(manifest->permissions[i], permission) == 0) {
            return true;
        }
    }

    return false;
}

size_t lumi_manifest_get_permission_count(const lumi_manifest_t *manifest) {
    return manifest ? manifest->permission_count : 0U;
}

bool lumi_app_has_permission(const lumi_app_t *app, const char *permission) {
    return app ? lumi_manifest_has_permission(&app->manifest, permission) : false;
}

void lumi_app_set_content(lumi_app_t *app, lumi_view_t *root) {
    if (!app) return;
    if (app->root_view) {
        lumi_view_destroy(app->root_view);
    }
    app->root_view = root;
}
