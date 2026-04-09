/**
 * lumi_toolkit.h - High-level liquid glass UI toolkit for Lumi apps.
 * Copyright 2026 Lumi Team. Apache-2.0
 */

#ifndef LUMI_TOOLKIT_H
#define LUMI_TOOLKIT_H

#include "lumiapp.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    LUMI_GLASS_ULTRA_THIN = 0,
    LUMI_GLASS_THIN,
    LUMI_GLASS_REGULAR,
    LUMI_GLASS_THICK,
    LUMI_GLASS_CHROMATIC,
} lumi_glass_variant_t;

typedef enum {
    LUMI_MOTION_RESPONSIVE = 0,
    LUMI_MOTION_GENTLE,
    LUMI_MOTION_BOUNCY,
    LUMI_MOTION_STIFF,
} lumi_motion_preset_t;

typedef struct {
    uint32_t background;
    uint32_t surface;
    uint32_t surface_alt;
    uint32_t text_primary;
    uint32_t text_secondary;
    uint32_t separator;
    uint32_t primary;
    uint32_t secondary;
    uint32_t success;
    uint32_t warning;
    uint32_t danger;
    uint32_t glass_tint;
} lumi_theme_t;

typedef struct {
    float blur_radius;
    float opacity;
    float saturation;
    float corner_radius;
    float corner_smoothness;
    float border_width;
    uint32_t tint;
    uint32_t border_color;
    float shadow_blur;
    uint32_t shadow_color;
    float highlight_opacity;
    uint32_t highlight_color;
    float refraction_offset;
    float backdrop_zoom;
    float chromatic_shift;
    float noise_opacity;
} lumi_glass_style_t;

typedef struct {
    float highlight_strength;
    float refraction_strength;
    float noise_strength;
    float chromatic_strength;
    float corner_softness;
} lumi_glass_personalization_t;

typedef struct {
    int duration_ms;
    float stiffness;
    float damping;
    float mass;
} lumi_motion_t;

typedef struct {
    const char *title;
    uint32_t background;
    bool show_back;
    lumi_click_cb on_back;
    void *on_back_data;
} lumi_appbar_config_t;

typedef struct {
    const char *label;
    const char *icon;
    bool selected;
} lumi_nav_item_t;

typedef lumi_view_t *(*lumi_list_builder_cb)(int index, void *item, void *userdata);

const lumi_theme_t *lumi_tk_theme_default(void);
const lumi_glass_style_t *lumi_tk_glass_style(lumi_glass_variant_t variant);
const lumi_motion_t *lumi_tk_motion_preset(lumi_motion_preset_t preset);
void lumi_tk_glass_personalization_defaults(lumi_glass_personalization_t *profile);
bool lumi_tk_glass_personalization_load(lumi_glass_personalization_t *profile);
bool lumi_tk_glass_personalization_save(const lumi_glass_personalization_t *profile);

void lumi_tk_apply_page_root(lumi_view_t *view);
void lumi_tk_apply_glass(lumi_view_t *view, lumi_glass_variant_t variant);
void lumi_tk_apply_motion(lumi_view_t *view, lumi_motion_preset_t preset);
void lumi_tk_apply_primary_button(lumi_view_t *view);
void lumi_tk_apply_secondary_button(lumi_view_t *view);
void lumi_tk_apply_input(lumi_view_t *view);
void lumi_tk_apply_list_row(lumi_view_t *view, bool active);
void lumi_tk_apply_surface(lumi_view_t *view);

lumi_view_t *lumi_tk_scaffold(const lumi_appbar_config_t *appbar, lumi_view_t *body);
lumi_view_t *lumi_tk_appbar(const lumi_appbar_config_t *config);
lumi_view_t *lumi_tk_list(void **items, int count,
                          lumi_list_builder_cb builder, void *userdata);
lumi_view_t *lumi_tk_section_header(const char *title, const char *subtitle);
lumi_view_t *lumi_tk_glass_card(const char *title, const char *subtitle,
                                lumi_glass_variant_t variant);
lumi_view_t *lumi_tk_hero_banner(const char *eyebrow,
                                 const char *title,
                                 const char *subtitle,
                                 const char *status,
                                 uint32_t accent,
                                 lumi_glass_variant_t variant);
lumi_view_t *lumi_tk_stat_card(const char *label, const char *value,
                               uint32_t accent, lumi_glass_variant_t variant);
lumi_view_t *lumi_tk_toggle_tile(const char *label,
                                 const char *detail,
                                 bool enabled,
                                 uint32_t accent,
                                 lumi_click_cb on_click,
                                 void *userdata);
lumi_view_t *lumi_tk_setting_row(const char *title,
                                 const char *subtitle,
                                 const char *value,
                                 bool emphasized,
                                 lumi_click_cb on_click,
                                 void *userdata);
lumi_view_t *lumi_tk_icon_button(const char *icon_path, const char *label,
                                 lumi_click_cb on_click, void *userdata);
lumi_view_t *lumi_tk_switch(bool initial, lumi_click_cb on_toggle, void *userdata);
lumi_view_t *lumi_tk_progress_bar(float progress);
lumi_view_t *lumi_tk_dialog(const char *title, const char *message,
                            const char *ok_label, const char *cancel_label,
                            lumi_click_cb on_ok, lumi_click_cb on_cancel,
                            void *userdata);
lumi_view_t *lumi_tk_toast(const char *message);
lumi_view_t *lumi_tk_avatar(const char *image_path, float size);
lumi_view_t *lumi_tk_badge(const char *text, uint32_t color);
lumi_view_t *lumi_tk_status_pill(const char *label, const char *value, uint32_t accent);
lumi_view_t *lumi_tk_status_strip(const char *leading,
                                  const char *center,
                                  const char *trailing,
                                  lumi_glass_variant_t variant);
lumi_view_t *lumi_tk_navigation_dock(const lumi_nav_item_t *items, int count,
                                     lumi_click_cb on_select, void *userdata);
lumi_view_t *lumi_tk_bottom_nav(const lumi_nav_item_t *items, int count,
                                lumi_click_cb on_select, void *userdata);
lumi_view_t *lumi_tk_tab_bar(const char **labels, int count, int active,
                             lumi_click_cb on_select, void *userdata);

#ifdef __cplusplus
}
#endif

#endif /* LUMI_TOOLKIT_H */
