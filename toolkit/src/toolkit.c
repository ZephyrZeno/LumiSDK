/**
 * toolkit.c - Liquid glass UI toolkit implementation.
 * Copyright 2026 Lumi Team. Apache-2.0
 */

#include "lumi_toolkit.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const lumi_theme_t k_theme = {
    .background = 0xE8EEF6FF,
    .surface = 0xFFFFFFFF,
    .surface_alt = 0xF6F8FBFF,
    .text_primary = 0x111827FF,
    .text_secondary = 0x667085FF,
    .separator = 0xD0D5DD66,
    .primary = 0x0F6CBDFF,
    .secondary = 0x5856D6FF,
    .success = 0x34C759FF,
    .warning = 0xFF9500FF,
    .danger = 0xFF3B30FF,
    .glass_tint = 0xFFFFFFB8,
};

#define LUMI_GLASS_PROFILE_VERSION_KEY "system.glass.profile_version"
#define LUMI_GLASS_HIGHLIGHT_KEY       "system.glass.highlight"
#define LUMI_GLASS_REFRACTION_KEY      "system.glass.refraction"
#define LUMI_GLASS_NOISE_KEY           "system.glass.noise"
#define LUMI_GLASS_CHROMATIC_KEY       "system.glass.chromatic"
#define LUMI_GLASS_CORNER_KEY          "system.glass.corner"

static const lumi_glass_style_t k_glass_styles[] = {
    { 14.0f, 0.34f, 1.22f, 22.0f, 0.92f, 0.8f, 0xFFFFFF48, 0xFFFFFF52, 18.0f, 0x08101B18, 0.24f, 0xFFFFFFB4, 0.90f, 1.03f, 0.08f, 0.06f },
    { 22.0f, 0.46f, 1.42f, 24.0f, 0.94f, 1.0f, 0xFFFFFF66, 0xFFFFFF64, 24.0f, 0x08101B22, 0.30f, 0xFFFFFFC2, 1.15f, 1.04f, 0.12f, 0.08f },
    { 30.0f, 0.58f, 1.65f, 28.0f, 0.96f, 1.0f, 0xFFFFFF82, 0xFFFFFF74, 30.0f, 0x08101B28, 0.38f, 0xFFFFFFD6, 1.50f, 1.05f, 0.18f, 0.10f },
    { 40.0f, 0.72f, 1.88f, 32.0f, 0.98f, 1.0f, 0xFFFFFFA4, 0xFFFFFF86, 38.0f, 0x08101B30, 0.46f, 0xFFFFFFE4, 1.90f, 1.06f, 0.24f, 0.13f },
    { 34.0f, 0.64f, 1.96f, 30.0f, 0.98f, 1.0f, 0xD7E7FF8C, 0xFFFFFF86, 36.0f, 0x08101B2C, 0.42f, 0xE7F1FFF2, 1.80f, 1.06f, 0.34f, 0.14f },
};

static const lumi_motion_t k_motion_presets[] = {
    { 350, 400.0f, 28.0f, 1.0f },
    { 400, 200.0f, 20.0f, 1.0f },
    { 400, 300.0f, 15.0f, 1.0f },
    { 300, 500.0f, 30.0f, 1.0f },
};

static float clamp_unit(float value) {
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}

static float clamp_at_least(float value, float min_value) {
    return value < min_value ? min_value : value;
}

static float read_storage_float(const char *key, float fallback) {
    const char *value = lumi_storage_get(key);
    char *end = NULL;
    float parsed;

    if (!value || value[0] == '\0') {
        return fallback;
    }

    parsed = strtof(value, &end);
    if (end == value || (end && *end != '\0')) {
        return fallback;
    }
    return parsed;
}

static void apply_personalized_glass(lumi_view_t *view,
                                     const lumi_glass_style_t *style,
                                     const lumi_glass_personalization_t *profile) {
    float highlight_boost;
    float refraction_boost;
    float noise_boost;
    float chromatic_boost;

    if (!view || !style || !profile) {
        return;
    }

    highlight_boost = 0.45f + clamp_unit(profile->highlight_strength);
    refraction_boost = 0.45f + clamp_unit(profile->refraction_strength);
    noise_boost = 0.30f + clamp_unit(profile->noise_strength);
    chromatic_boost = clamp_unit(profile->chromatic_strength);

    lumi_view_set_background(view, style->tint);
    lumi_view_set_opacity(view, style->opacity);
    lumi_view_set_blur_radius(view, style->blur_radius);
    lumi_view_set_saturation(view, style->saturation);
    lumi_view_set_border_radius(view, style->corner_radius);
    lumi_view_set_corner_smoothness(view,
                                    clamp_unit((style->corner_smoothness + profile->corner_softness) * 0.5f));
    lumi_view_set_border(view, style->border_width, style->border_color);
    lumi_view_set_shadow(view, style->shadow_blur, style->shadow_color);
    lumi_view_set_glass_highlight(view,
                                  clamp_unit(style->highlight_opacity * highlight_boost),
                                  style->highlight_color);
    lumi_view_set_glass_refraction(view, style->refraction_offset * refraction_boost);
    lumi_view_set_glass_backdrop_zoom(view,
                                      clamp_at_least(style->backdrop_zoom + (profile->refraction_strength * 0.05f), 1.0f));
    lumi_view_set_glass_chromatic_shift(view,
                                        style->chromatic_shift + (chromatic_boost * 0.35f));
    lumi_view_set_glass_noise(view, clamp_unit(style->noise_opacity * noise_boost));
}

const lumi_theme_t *lumi_tk_theme_default(void) {
    return &k_theme;
}

const lumi_glass_style_t *lumi_tk_glass_style(lumi_glass_variant_t variant) {
    if (variant < LUMI_GLASS_ULTRA_THIN || variant > LUMI_GLASS_CHROMATIC) {
        return &k_glass_styles[LUMI_GLASS_REGULAR];
    }
    return &k_glass_styles[variant];
}

const lumi_motion_t *lumi_tk_motion_preset(lumi_motion_preset_t preset) {
    if (preset < LUMI_MOTION_RESPONSIVE || preset > LUMI_MOTION_STIFF) {
        return &k_motion_presets[LUMI_MOTION_RESPONSIVE];
    }
    return &k_motion_presets[preset];
}

void lumi_tk_glass_personalization_defaults(lumi_glass_personalization_t *profile) {
    if (!profile) {
        return;
    }

    profile->highlight_strength = 0.72f;
    profile->refraction_strength = 0.58f;
    profile->noise_strength = 0.36f;
    profile->chromatic_strength = 0.42f;
    profile->corner_softness = 0.96f;
}

bool lumi_tk_glass_personalization_load(lumi_glass_personalization_t *profile) {
    bool found = false;

    if (!profile) {
        return false;
    }

    lumi_tk_glass_personalization_defaults(profile);

    if (lumi_storage_get(LUMI_GLASS_PROFILE_VERSION_KEY)) {
        found = true;
    }

    profile->highlight_strength = clamp_unit(
        read_storage_float(LUMI_GLASS_HIGHLIGHT_KEY, profile->highlight_strength));
    profile->refraction_strength = clamp_unit(
        read_storage_float(LUMI_GLASS_REFRACTION_KEY, profile->refraction_strength));
    profile->noise_strength = clamp_unit(
        read_storage_float(LUMI_GLASS_NOISE_KEY, profile->noise_strength));
    profile->chromatic_strength = clamp_unit(
        read_storage_float(LUMI_GLASS_CHROMATIC_KEY, profile->chromatic_strength));
    profile->corner_softness = clamp_unit(
        read_storage_float(LUMI_GLASS_CORNER_KEY, profile->corner_softness));

    return found;
}

bool lumi_tk_glass_personalization_save(const lumi_glass_personalization_t *profile) {
    char value[32];

    if (!profile) {
        return false;
    }

    if (lumi_storage_set_reserved(LUMI_GLASS_PROFILE_VERSION_KEY, "1") != LUMI_OK) {
        return false;
    }

    snprintf(value, sizeof(value), "%.2f", clamp_unit(profile->highlight_strength));
    if (lumi_storage_set_reserved(LUMI_GLASS_HIGHLIGHT_KEY, value) != LUMI_OK) {
        return false;
    }

    snprintf(value, sizeof(value), "%.2f", clamp_unit(profile->refraction_strength));
    if (lumi_storage_set_reserved(LUMI_GLASS_REFRACTION_KEY, value) != LUMI_OK) {
        return false;
    }

    snprintf(value, sizeof(value), "%.2f", clamp_unit(profile->noise_strength));
    if (lumi_storage_set_reserved(LUMI_GLASS_NOISE_KEY, value) != LUMI_OK) {
        return false;
    }

    snprintf(value, sizeof(value), "%.2f", clamp_unit(profile->chromatic_strength));
    if (lumi_storage_set_reserved(LUMI_GLASS_CHROMATIC_KEY, value) != LUMI_OK) {
        return false;
    }

    snprintf(value, sizeof(value), "%.2f", clamp_unit(profile->corner_softness));
    if (lumi_storage_set_reserved(LUMI_GLASS_CORNER_KEY, value) != LUMI_OK) {
        return false;
    }

    return true;
}

void lumi_tk_apply_motion(lumi_view_t *view, lumi_motion_preset_t preset) {
    const lumi_motion_t *motion = lumi_tk_motion_preset(preset);
    if (!view || !motion) return;
    lumi_view_set_motion(view, motion->duration_ms,
                         motion->stiffness, motion->damping, motion->mass);
}

void lumi_tk_apply_glass(lumi_view_t *view, lumi_glass_variant_t variant) {
    const lumi_glass_style_t *style = lumi_tk_glass_style(variant);
    lumi_glass_personalization_t profile;
    if (!view || !style) return;
    lumi_tk_glass_personalization_load(&profile);
    apply_personalized_glass(view, style, &profile);
}

void lumi_tk_apply_page_root(lumi_view_t *view) {
    if (!view) return;
    lumi_view_set_background(view, k_theme.background);
    lumi_view_set_foreground(view, k_theme.text_primary);
}

void lumi_tk_apply_surface(lumi_view_t *view) {
    if (!view) return;
    lumi_view_set_background(view, k_theme.surface);
    lumi_view_set_foreground(view, k_theme.text_primary);
    lumi_view_set_border_radius(view, 22.0f);
    lumi_view_set_corner_smoothness(view, 0.96f);
    lumi_view_set_glass_highlight(view, 0.16f, 0xFFFFFFB0);
    lumi_view_set_border(view, 1.0f, 0xFFFFFF1A);
    lumi_view_set_shadow(view, 18.0f, 0x0F172A14);
}

void lumi_tk_apply_primary_button(lumi_view_t *view) {
    if (!view) return;
    lumi_view_set_background(view, k_theme.primary);
    lumi_view_set_foreground(view, 0xFFFFFFFF);
    lumi_view_set_border_radius(view, 18.0f);
    lumi_view_set_corner_smoothness(view, 0.98f);
    lumi_view_set_glass_highlight(view, 0.18f, 0xFFFFFFC8);
    lumi_view_set_border(view, 1.0f, 0xFFFFFF26);
    lumi_view_set_shadow(view, 18.0f, 0x0F6CBD30);
    lumi_tk_apply_motion(view, LUMI_MOTION_RESPONSIVE);
}

void lumi_tk_apply_secondary_button(lumi_view_t *view) {
    if (!view) return;
    lumi_tk_apply_glass(view, LUMI_GLASS_THIN);
    lumi_view_set_foreground(view, k_theme.text_primary);
    lumi_view_set_glass_highlight(view, 0.24f, 0xFFFFFFD8);
    lumi_tk_apply_motion(view, LUMI_MOTION_GENTLE);
}

void lumi_tk_apply_input(lumi_view_t *view) {
    if (!view) return;
    lumi_tk_apply_glass(view, LUMI_GLASS_THIN);
    lumi_view_set_foreground(view, k_theme.text_primary);
    lumi_view_set_border(view, 1.0f, 0xFFFFFF5A);
    lumi_view_set_glass_refraction(view, lumi_view_get_glass_refraction(view) + 0.40f);
    lumi_tk_apply_motion(view, LUMI_MOTION_GENTLE);
}

void lumi_tk_apply_list_row(lumi_view_t *view, bool active) {
    if (!view) return;
    lumi_tk_apply_glass(view, active ? LUMI_GLASS_REGULAR : LUMI_GLASS_ULTRA_THIN);
    lumi_view_set_background(view, active ? 0xFFFFFFC4 : 0xFFFFFF72);
    lumi_view_set_glass_highlight(view, active ? 0.34f : 0.22f, 0xFFFFFFE8);
    lumi_tk_apply_motion(view, LUMI_MOTION_RESPONSIVE);
}

lumi_view_t *lumi_tk_appbar(const lumi_appbar_config_t *config) {
    lumi_view_t *bar = lumi_row();
    if (!bar) return NULL;

    lumi_tk_apply_glass(bar, LUMI_GLASS_ULTRA_THIN);
    lumi_view_set_height(bar, 60.0f);
    lumi_view_set_padding(bar, 10, 16, 10, 16);
    lumi_view_set_background(bar, config ? config->background : k_theme.glass_tint);
    lumi_view_set_border_radius(bar, 26.0f);
    lumi_view_set_corner_smoothness(bar, 1.0f);
    lumi_view_set_glass_highlight(bar, 0.32f, 0xFFFFFFF2);
    lumi_view_set_glass_refraction(bar, lumi_view_get_glass_refraction(bar) + 0.55f);
    lumi_view_set_glass_backdrop_zoom(bar, lumi_view_get_glass_backdrop_zoom(bar) + 0.03f);

    if (config && config->show_back) {
        lumi_view_t *back = lumi_button("<");
        lumi_tk_apply_secondary_button(back);
        lumi_view_set_width(back, 42.0f);
        if (config->on_back) {
            lumi_view_on_click(back, config->on_back, config->on_back_data);
        }
        lumi_view_add_child(bar, back);
    }

    if (config && config->title) {
        lumi_view_t *title = lumi_text(config->title);
        lumi_view_set_font_size(title, 20.0f);
        lumi_view_set_foreground(title, 0xFFFFFFFF);
        lumi_view_add_child(bar, title);
    }

    return bar;
}

lumi_view_t *lumi_tk_scaffold(const lumi_appbar_config_t *appbar, lumi_view_t *body) {
    lumi_view_t *root = lumi_column();
    if (!root) return NULL;
    lumi_tk_apply_page_root(root);

    if (appbar) {
        lumi_view_t *bar = lumi_tk_appbar(appbar);
        if (bar) lumi_view_add_child(root, bar);
    }

    if (body) {
        lumi_view_add_child(root, body);
    }

    return root;
}

lumi_view_t *lumi_tk_list(void **items, int count,
                          lumi_list_builder_cb builder, void *userdata) {
    lumi_view_t *scroll = lumi_scroll();
    lumi_view_t *col = lumi_column();
    if (!scroll || !col) {
        lumi_view_destroy(scroll);
        lumi_view_destroy(col);
        return NULL;
    }

    for (int i = 0; i < count; i++) {
        lumi_view_t *item = builder ? builder(i, items[i], userdata) : NULL;
        if (item) lumi_view_add_child(col, item);
    }

    lumi_view_add_child(scroll, col);
    return scroll;
}

lumi_view_t *lumi_tk_section_header(const char *title, const char *subtitle) {
    lumi_view_t *col = lumi_column();
    if (!col) return NULL;

    if (title) {
        lumi_view_t *t = lumi_text(title);
        lumi_view_set_font_size(t, 22.0f);
        lumi_view_set_foreground(t, k_theme.text_primary);
        lumi_view_add_child(col, t);
    }

    if (subtitle) {
        lumi_view_t *s = lumi_text(subtitle);
        lumi_view_set_font_size(s, 13.0f);
        lumi_view_set_foreground(s, k_theme.text_secondary);
        lumi_view_set_padding(s, 6, 0, 0, 0);
        lumi_view_add_child(col, s);
    }

    return col;
}

lumi_view_t *lumi_tk_glass_card(const char *title, const char *subtitle,
                                lumi_glass_variant_t variant) {
    lumi_view_t *card = lumi_card();
    lumi_view_t *header = lumi_tk_section_header(title, subtitle);
    if (!card || !header) {
        lumi_view_destroy(card);
        lumi_view_destroy(header);
        return NULL;
    }
    lumi_tk_apply_glass(card, variant);
    lumi_view_set_padding(card, 18, 18, 18, 18);
    lumi_view_set_glass_highlight(card, 0.30f, 0xFFFFFFEA);
    lumi_view_add_child(card, header);
    return card;
}

lumi_view_t *lumi_tk_hero_banner(const char *eyebrow,
                                 const char *title,
                                 const char *subtitle,
                                 const char *status,
                                 uint32_t accent,
                                 lumi_glass_variant_t variant) {
    lumi_view_t *card = lumi_card();
    lumi_view_t *col = lumi_column();
    lumi_view_t *top = lumi_row();

    if (!card || !col || !top) {
        lumi_view_destroy(card);
        lumi_view_destroy(col);
        lumi_view_destroy(top);
        return NULL;
    }

    lumi_tk_apply_glass(card, variant);
    lumi_view_set_padding(card, 22, 22, 22, 22);
    lumi_view_set_margin(card, 0, 0, 18, 0);
    lumi_view_set_glass_highlight(card, 0.36f, 0xFFFFFFF2);
    lumi_view_set_glass_refraction(card, lumi_view_get_glass_refraction(card) + 0.70f);
    lumi_view_set_glass_backdrop_zoom(card, lumi_view_get_glass_backdrop_zoom(card) + 0.04f);

    if (eyebrow && eyebrow[0] != '\0') {
        lumi_view_t *eyebrow_badge = lumi_tk_badge(eyebrow, accent ? accent : k_theme.primary);
        if (eyebrow_badge) {
            lumi_view_add_child(top, eyebrow_badge);
        }
    }

    if (status && status[0] != '\0') {
        lumi_view_t *status_badge = lumi_tk_badge(status, 0x0F172A88);
        if (status_badge) {
            lumi_view_set_margin(status_badge, 0, 0, 0, 10);
            lumi_view_add_child(top, status_badge);
        }
    }

    lumi_view_add_child(col, top);

    if (title && title[0] != '\0') {
        lumi_view_t *title_view = lumi_text(title);
        lumi_view_set_font_size(title_view, 28.0f);
        lumi_view_set_foreground(title_view, k_theme.text_primary);
        lumi_view_set_padding(title_view, 14, 0, 0, 0);
        lumi_view_add_child(col, title_view);
    }

    if (subtitle && subtitle[0] != '\0') {
        lumi_view_t *subtitle_view = lumi_text(subtitle);
        lumi_view_set_font_size(subtitle_view, 14.0f);
        lumi_view_set_foreground(subtitle_view, k_theme.text_secondary);
        lumi_view_set_padding(subtitle_view, 8, 0, 0, 0);
        lumi_view_add_child(col, subtitle_view);
    }

    lumi_view_add_child(card, col);
    return card;
}

lumi_view_t *lumi_tk_stat_card(const char *label, const char *value,
                               uint32_t accent, lumi_glass_variant_t variant) {
    lumi_view_t *card = lumi_card();
    lumi_view_t *col = lumi_column();
    lumi_view_t *v = lumi_text(value ? value : "");
    lumi_view_t *l = lumi_text(label ? label : "");

    if (!card || !col || !v || !l) {
        lumi_view_destroy(card);
        lumi_view_destroy(col);
        lumi_view_destroy(v);
        lumi_view_destroy(l);
        return NULL;
    }

    lumi_tk_apply_glass(card, variant);
    lumi_view_set_padding(card, 16, 16, 16, 16);
    lumi_view_set_margin(card, 0, 12, 0, 0);
    lumi_view_set_glass_highlight(card, 0.28f, 0xFFFFFFE2);

    lumi_view_set_font_size(v, 20.0f);
    lumi_view_set_foreground(v, accent);
    lumi_view_add_child(col, v);

    lumi_view_set_font_size(l, 12.0f);
    lumi_view_set_foreground(l, k_theme.text_secondary);
    lumi_view_add_child(col, l);

    lumi_view_add_child(card, col);
    return card;
}

lumi_view_t *lumi_tk_toggle_tile(const char *label,
                                 const char *detail,
                                 bool enabled,
                                 uint32_t accent,
                                 lumi_click_cb on_click,
                                 void *userdata) {
    lumi_view_t *card = lumi_card();
    lumi_view_t *col = lumi_column();
    lumi_view_t *top = lumi_row();
    lumi_view_t *title = lumi_text(label ? label : "");
    lumi_view_t *status = lumi_tk_badge(enabled ? "Active" : "Standby",
                                        enabled ? (accent ? accent : k_theme.primary) : 0x98A2B3FF);

    if (!card || !col || !top || !title || !status) {
        lumi_view_destroy(card);
        lumi_view_destroy(col);
        lumi_view_destroy(top);
        lumi_view_destroy(title);
        lumi_view_destroy(status);
        return NULL;
    }

    lumi_tk_apply_glass(card, enabled ? LUMI_GLASS_REGULAR : LUMI_GLASS_THIN);
    lumi_view_set_padding(card, 16, 16, 16, 16);
    lumi_view_set_margin(card, 0, 12, 12, 0);
    lumi_view_set_width(card, 196.0f);
    lumi_view_set_height(card, 118.0f);
    lumi_view_set_glass_highlight(card, enabled ? 0.36f : 0.24f, 0xFFFFFFF0);
    if (enabled && accent != 0) {
        lumi_view_set_border(card, 1.0f, accent);
        lumi_view_set_shadow(card, 24.0f, 0x0F172A20);
    }

    lumi_view_set_font_size(title, 16.0f);
    lumi_view_set_foreground(title, k_theme.text_primary);
    lumi_view_add_child(top, title);
    lumi_view_add_child(top, status);
    lumi_view_add_child(col, top);

    if (detail && detail[0] != '\0') {
        lumi_view_t *detail_view = lumi_text(detail);
        lumi_view_set_font_size(detail_view, 13.0f);
        lumi_view_set_foreground(detail_view, k_theme.text_secondary);
        lumi_view_set_padding(detail_view, 12, 0, 0, 0);
        lumi_view_add_child(col, detail_view);
    }

    {
        lumi_view_t *footer = lumi_text(enabled ? "Tap to adjust" : "Tap to enable");
        lumi_view_set_font_size(footer, 12.0f);
        lumi_view_set_foreground(footer, enabled ? (accent ? accent : k_theme.primary) : k_theme.text_secondary);
        lumi_view_set_padding(footer, 14, 0, 0, 0);
        lumi_view_add_child(col, footer);
    }

    lumi_view_add_child(card, col);
    lumi_tk_apply_motion(card, enabled ? LUMI_MOTION_BOUNCY : LUMI_MOTION_GENTLE);
    if (on_click) {
        lumi_view_on_click(card, on_click, userdata);
    }
    return card;
}

lumi_view_t *lumi_tk_setting_row(const char *title,
                                 const char *subtitle,
                                 const char *value,
                                 bool emphasized,
                                 lumi_click_cb on_click,
                                 void *userdata) {
    lumi_view_t *row = lumi_row();
    lumi_view_t *info = lumi_column();
    lumi_view_t *title_view = lumi_text(title ? title : "");

    if (!row || !info || !title_view) {
        lumi_view_destroy(row);
        lumi_view_destroy(info);
        lumi_view_destroy(title_view);
        return NULL;
    }

    lumi_tk_apply_list_row(row, emphasized);
    lumi_view_set_padding(row, 14, 14, 14, 14);
    lumi_view_set_margin(row, 0, 0, 10, 0);
    lumi_view_set_glass_backdrop_zoom(row, lumi_view_get_glass_backdrop_zoom(row) + 0.02f);

    lumi_view_set_font_size(title_view, 15.0f);
    lumi_view_set_foreground(title_view, k_theme.text_primary);
    lumi_view_add_child(info, title_view);

    if (subtitle && subtitle[0] != '\0') {
        lumi_view_t *subtitle_view = lumi_text(subtitle);
        lumi_view_set_font_size(subtitle_view, 12.5f);
        lumi_view_set_foreground(subtitle_view, k_theme.text_secondary);
        lumi_view_set_padding(subtitle_view, 4, 0, 0, 0);
        lumi_view_add_child(info, subtitle_view);
    }

    lumi_view_add_child(row, info);

    if (value && value[0] != '\0') {
        lumi_view_t *value_badge = lumi_tk_badge(value, emphasized ? k_theme.primary : 0x98A2B3FF);
        if (value_badge) {
            lumi_view_add_child(row, value_badge);
        }
    }

    lumi_tk_apply_motion(row, emphasized ? LUMI_MOTION_RESPONSIVE : LUMI_MOTION_GENTLE);
    if (on_click) {
        lumi_view_on_click(row, on_click, userdata);
    }
    return row;
}

lumi_view_t *lumi_tk_icon_button(const char *icon_path, const char *label,
                                 lumi_click_cb on_click, void *userdata) {
    lumi_view_t *col = lumi_column();
    if (!col) return NULL;

    lumi_tk_apply_glass(col, LUMI_GLASS_THIN);
    lumi_view_set_padding(col, 10, 10, 10, 10);
    lumi_view_set_glass_highlight(col, 0.26f, 0xFFFFFFD8);

    if (icon_path) {
        lumi_view_t *icon = lumi_image(icon_path);
        lumi_view_set_width(icon, 24.0f);
        lumi_view_set_height(icon, 24.0f);
        lumi_view_add_child(col, icon);
    }

    if (label) {
        lumi_view_t *txt = lumi_text(label);
        lumi_view_set_font_size(txt, 12.0f);
        lumi_view_set_foreground(txt, k_theme.text_primary);
        lumi_view_add_child(col, txt);
    }

    if (on_click) {
        lumi_view_on_click(col, on_click, userdata);
    }
    lumi_tk_apply_motion(col, LUMI_MOTION_RESPONSIVE);
    return col;
}

lumi_view_t *lumi_tk_switch(bool initial, lumi_click_cb on_toggle, void *userdata) {
    lumi_view_t *btn = lumi_button(initial ? "ON" : "OFF");
    if (!btn) return NULL;
    lumi_view_set_background(btn, initial ? k_theme.success : 0x98A2B3CC);
    lumi_view_set_foreground(btn, 0xFFFFFFFF);
    lumi_view_set_border_radius(btn, 16.0f);
    lumi_view_set_width(btn, 58.0f);
    lumi_view_set_height(btn, 30.0f);
    lumi_view_set_shadow(btn, 14.0f, initial ? 0x34C75933 : 0x0F172A12);
    if (on_toggle) {
        lumi_view_on_click(btn, on_toggle, userdata);
    }
    lumi_tk_apply_motion(btn, LUMI_MOTION_GENTLE);
    return btn;
}

lumi_view_t *lumi_tk_progress_bar(float progress) {
    lumi_view_t *track = lumi_row();
    lumi_view_t *fill = lumi_spacer();
    float clamped = progress < 0.0f ? 0.0f : (progress > 1.0f ? 1.0f : progress);

    lumi_tk_apply_glass(track, LUMI_GLASS_ULTRA_THIN);
    lumi_view_set_height(track, 6.0f);
    lumi_view_set_background(track, 0xFFFFFF88);
    lumi_view_set_border_radius(track, 999.0f);
    lumi_view_set_corner_smoothness(track, 1.0f);

    lumi_view_set_width(fill, clamped * 220.0f);
    lumi_view_set_height(fill, 6.0f);
    lumi_view_set_background(fill, k_theme.primary);
    lumi_view_set_border_radius(fill, 999.0f);
    lumi_view_set_corner_smoothness(fill, 1.0f);
    lumi_view_set_shadow(fill, 10.0f, 0x0F6CBD40);

    lumi_view_add_child(track, fill);
    return track;
}

lumi_view_t *lumi_tk_dialog(const char *title, const char *message,
                            const char *ok_label, const char *cancel_label,
                            lumi_click_cb on_ok, lumi_click_cb on_cancel,
                            void *userdata) {
    lumi_view_t *card = lumi_card();
    lumi_view_t *col = lumi_column();
    lumi_view_t *actions = lumi_row();

    if (!card || !col || !actions) {
        lumi_view_destroy(card);
        lumi_view_destroy(col);
        lumi_view_destroy(actions);
        return NULL;
    }

    lumi_tk_apply_glass(card, LUMI_GLASS_THICK);
    lumi_view_set_padding(card, 24, 24, 24, 24);
    lumi_view_set_width(card, 320.0f);

    if (title) {
        lumi_view_t *t = lumi_text(title);
        lumi_view_set_font_size(t, 18.0f);
        lumi_view_set_foreground(t, k_theme.text_primary);
        lumi_view_add_child(col, t);
    }
    if (message) {
        lumi_view_t *m = lumi_text(message);
        lumi_view_set_font_size(m, 14.0f);
        lumi_view_set_foreground(m, k_theme.text_secondary);
        lumi_view_set_padding(m, 8, 0, 0, 0);
        lumi_view_add_child(col, m);
    }

    lumi_view_set_padding(actions, 16, 0, 0, 0);
    if (cancel_label) {
        lumi_view_t *btn = lumi_button(cancel_label);
        lumi_tk_apply_secondary_button(btn);
        if (on_cancel) lumi_view_on_click(btn, on_cancel, userdata);
        lumi_view_add_child(actions, btn);
    }
    if (ok_label) {
        lumi_view_t *btn = lumi_button(ok_label);
        lumi_tk_apply_primary_button(btn);
        if (on_ok) lumi_view_on_click(btn, on_ok, userdata);
        lumi_view_add_child(actions, btn);
    }
    lumi_view_add_child(col, actions);
    lumi_view_add_child(card, col);
    return card;
}

lumi_view_t *lumi_tk_toast(const char *message) {
    lumi_view_t *v = lumi_text(message ? message : "");
    if (!v) return NULL;
    lumi_tk_apply_glass(v, LUMI_GLASS_THIN);
    lumi_view_set_foreground(v, 0xFFFFFFFF);
    lumi_view_set_font_size(v, 13.0f);
    lumi_view_set_padding(v, 10, 18, 10, 18);
    lumi_view_set_glass_highlight(v, 0.30f, 0xFFFFFFEA);
    return v;
}

lumi_view_t *lumi_tk_avatar(const char *image_path, float size) {
    lumi_view_t *img = lumi_image(image_path ? image_path : "");
    if (!img) return NULL;
    lumi_tk_apply_glass(img, LUMI_GLASS_CHROMATIC);
    lumi_view_set_width(img, size);
    lumi_view_set_height(img, size);
    lumi_view_set_border_radius(img, size / 2.0f);
    return img;
}

lumi_view_t *lumi_tk_badge(const char *text, uint32_t color) {
    lumi_view_t *v = lumi_text(text ? text : "");
    if (!v) return NULL;
    lumi_view_set_background(v, color);
    lumi_view_set_foreground(v, 0xFFFFFFFF);
    lumi_view_set_font_size(v, 10.0f);
    lumi_view_set_border_radius(v, 999.0f);
    lumi_view_set_padding(v, 3, 8, 3, 8);
    lumi_view_set_shadow(v, 10.0f, 0x0F172A14);
    return v;
}

lumi_view_t *lumi_tk_status_pill(const char *label, const char *value, uint32_t accent) {
    char buffer[160];
    lumi_view_t *pill;

    if (label && value && value[0] != '\0') {
        snprintf(buffer, sizeof(buffer), "%s %s", label, value);
    } else if (label) {
        snprintf(buffer, sizeof(buffer), "%s", label);
    } else {
        snprintf(buffer, sizeof(buffer), "%s", value ? value : "");
    }

    pill = lumi_text(buffer);
    if (!pill) {
        return NULL;
    }

    lumi_tk_apply_glass(pill, LUMI_GLASS_ULTRA_THIN);
    lumi_view_set_background(pill, accent ? accent : 0xFFFFFF46);
    lumi_view_set_foreground(pill, 0xFFFFFFFF);
    lumi_view_set_font_size(pill, 11.5f);
    lumi_view_set_padding(pill, 6, 10, 6, 10);
    lumi_view_set_border_radius(pill, 999.0f);
    lumi_view_set_corner_smoothness(pill, 1.0f);
    lumi_view_set_glass_highlight(pill, 0.22f, 0xFFFFFFEE);
    return pill;
}

lumi_view_t *lumi_tk_status_strip(const char *leading,
                                  const char *center,
                                  const char *trailing,
                                  lumi_glass_variant_t variant) {
    lumi_view_t *strip = lumi_row();
    if (!strip) {
        return NULL;
    }

    lumi_tk_apply_glass(strip, variant);
    lumi_view_set_padding(strip, 10, 12, 10, 12);
    lumi_view_set_margin(strip, 0, 0, 14, 0);
    lumi_view_set_height(strip, 44.0f);
    lumi_view_set_border_radius(strip, 999.0f);
    lumi_view_set_corner_smoothness(strip, 1.0f);
    lumi_view_set_glass_highlight(strip, 0.28f, 0xFFFFFFF2);

    if (leading && leading[0] != '\0') {
        lumi_view_add_child(strip, lumi_tk_status_pill(NULL, leading, 0x0F172A66));
    }
    if (center && center[0] != '\0') {
        lumi_view_add_child(strip, lumi_tk_status_pill(NULL, center, 0x0F6CBDB8));
    }
    if (trailing && trailing[0] != '\0') {
        lumi_view_add_child(strip, lumi_tk_status_pill(NULL, trailing, 0x0F172A66));
    }
    return strip;
}

lumi_view_t *lumi_tk_navigation_dock(const lumi_nav_item_t *items, int count,
                                     lumi_click_cb on_select, void *userdata) {
    lumi_view_t *bar = lumi_row();
    if (!bar) return NULL;
    lumi_tk_apply_glass(bar, LUMI_GLASS_THICK);
    lumi_view_set_height(bar, 72.0f);
    lumi_view_set_padding(bar, 10, 14, 10, 14);
    lumi_view_set_border_radius(bar, 999.0f);
    lumi_view_set_corner_smoothness(bar, 1.0f);
    lumi_view_set_glass_highlight(bar, 0.40f, 0xFFFFFFF4);
    lumi_view_set_glass_backdrop_zoom(bar, lumi_view_get_glass_backdrop_zoom(bar) + 0.04f);

    for (int i = 0; i < count; i++) {
        lumi_view_t *item = lumi_tk_icon_button(
            items[i].icon, items[i].label, on_select,
            on_select ? (void *)(intptr_t)(i + 1) : userdata);
        if (items[i].selected) {
            lumi_tk_apply_glass(item, LUMI_GLASS_CHROMATIC);
            lumi_view_set_background(item, 0xFFFFFFA6);
            lumi_view_set_glass_highlight(item, 0.42f, 0xFFFFFFFA);
        } else {
            lumi_view_set_background(item, 0xFFFFFF30);
        }
        lumi_view_set_border_radius(item, 22.0f);
        lumi_view_set_padding(item, 10, 12, 10, 12);
        lumi_view_add_child(bar, item);
    }

    return bar;
}

lumi_view_t *lumi_tk_bottom_nav(const lumi_nav_item_t *items, int count,
                                lumi_click_cb on_select, void *userdata) {
    return lumi_tk_navigation_dock(items, count, on_select, userdata);
}

lumi_view_t *lumi_tk_tab_bar(const char **labels, int count, int active,
                             lumi_click_cb on_select, void *userdata) {
    lumi_view_t *bar = lumi_row();
    (void)userdata;
    if (!bar) return NULL;
    lumi_tk_apply_glass(bar, LUMI_GLASS_THIN);
    lumi_view_set_height(bar, 58.0f);
    lumi_view_set_padding(bar, 8, 10, 8, 10);
    lumi_view_set_border_radius(bar, 999.0f);
    lumi_view_set_corner_smoothness(bar, 1.0f);
    lumi_view_set_glass_highlight(bar, 0.30f, 0xFFFFFFF0);

    for (int i = 0; i < count; i++) {
        lumi_view_t *tab = lumi_button(labels[i]);
        if (i == active) {
            lumi_tk_apply_glass(tab, LUMI_GLASS_CHROMATIC);
            lumi_view_set_background(tab, 0xFFFFFFB8);
            lumi_view_set_foreground(tab, k_theme.text_primary);
            lumi_view_set_glass_highlight(tab, 0.40f, 0xFFFFFFFA);
        } else {
            lumi_tk_apply_secondary_button(tab);
            lumi_view_set_foreground(tab, k_theme.text_secondary);
        }
        lumi_view_set_border_radius(tab, 18.0f);
        if (on_select) lumi_view_on_click(tab, on_select, (void *)(intptr_t)(i + 1));
        lumi_view_add_child(bar, tab);
    }

    return bar;
}
