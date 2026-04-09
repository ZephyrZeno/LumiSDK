/**
 * view.c — UI view tree and properties
 * Copyright 2026 Lumi Team. Apache-2.0
 */

#include "lumiapp.h"
#include <stdlib.h>
#include <string.h>

#define MAX_CHILDREN 256

struct lumi_view {
    lumi_view_type_t type;
    char *id;
    char *text;         /* for text/button/text_field */
    bool visible;

    /* Style */
    float width, height;
    float pad_top, pad_right, pad_bottom, pad_left;
    float mar_top, mar_right, mar_bottom, mar_left;
    uint32_t background;
    uint32_t foreground;
    float font_size;
    float border_radius;
    float opacity;
    float blur_radius;
    float saturation;
    float corner_smoothness;
    float glass_highlight_opacity;
    uint32_t glass_highlight_color;
    float glass_refraction_offset;
    float glass_backdrop_zoom;
    float glass_chromatic_shift;
    float glass_noise_opacity;
    float border_width;
    uint32_t border_color;
    float shadow_blur;
    uint32_t shadow_color;
    int motion_duration_ms;
    float spring_stiffness;
    float spring_damping;
    float spring_mass;

    /* Tree */
    lumi_view_t *children[MAX_CHILDREN];
    int child_count;
    lumi_view_t *parent;

    /* Callbacks */
    lumi_click_cb  on_click_cb;
    void          *on_click_data;
    lumi_click_cb  on_long_click_cb;
    void          *on_long_click_data;
    lumi_text_cb   on_text_change_cb;
    void          *on_text_change_data;
};

static lumi_view_t *view_alloc(lumi_view_type_t type) {
    lumi_view_t *v = calloc(1, sizeof(lumi_view_t));
    if (!v) return NULL;
    v->type = type;
    v->visible = true;
    v->font_size = 14.0f;
    v->foreground = 0x000000FF;
    v->background = 0x00000000;
    v->opacity = 1.0f;
    v->saturation = 1.0f;
    v->corner_smoothness = 1.0f;
    v->glass_backdrop_zoom = 1.0f;
    v->spring_mass = 1.0f;
    return v;
}

static float clamp_zero(float value) {
    return value < 0.0f ? 0.0f : value;
}

static float clamp_unit(float value) {
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}

/* ── Constructors ──────────────────────────────────────────────── */

lumi_view_t *lumi_column(void)  { return view_alloc(LUMI_VIEW_COLUMN); }
lumi_view_t *lumi_row(void)     { return view_alloc(LUMI_VIEW_ROW); }
lumi_view_t *lumi_stack(void)   { return view_alloc(LUMI_VIEW_STACK); }
lumi_view_t *lumi_scroll(void)  { return view_alloc(LUMI_VIEW_SCROLL); }
lumi_view_t *lumi_spacer(void)  { return view_alloc(LUMI_VIEW_SPACER); }
lumi_view_t *lumi_divider(void) { return view_alloc(LUMI_VIEW_DIVIDER); }
lumi_view_t *lumi_card(void)    { return view_alloc(LUMI_VIEW_CARD); }

lumi_view_t *lumi_text(const char *content) {
    lumi_view_t *v = view_alloc(LUMI_VIEW_TEXT);
    if (v && content) v->text = strdup(content);
    return v;
}

lumi_view_t *lumi_button(const char *label) {
    lumi_view_t *v = view_alloc(LUMI_VIEW_BUTTON);
    if (v && label) v->text = strdup(label);
    return v;
}

lumi_view_t *lumi_image(const char *source) {
    lumi_view_t *v = view_alloc(LUMI_VIEW_IMAGE);
    if (v && source) v->text = strdup(source);
    return v;
}

lumi_view_t *lumi_text_field(const char *placeholder) {
    lumi_view_t *v = view_alloc(LUMI_VIEW_TEXT_FIELD);
    if (v && placeholder) v->text = strdup(placeholder);
    return v;
}

/* ── Tree manipulation ─────────────────────────────────────────── */

void lumi_view_add_child(lumi_view_t *parent, lumi_view_t *child) {
    if (!parent || !child) return;
    if (parent == child) return;
    if (parent->child_count >= MAX_CHILDREN) return;
    for (int i = 0; i < parent->child_count; i++) {
        if (parent->children[i] == child) {
            return;
        }
    }
    if (child->parent) {
        lumi_view_remove_child(child->parent, child);
    }
    parent->children[parent->child_count++] = child;
    child->parent = parent;
}

void lumi_view_remove_child(lumi_view_t *parent, lumi_view_t *child) {
    if (!parent || !child) return;
    for (int i = 0; i < parent->child_count; i++) {
        if (parent->children[i] == child) {
            child->parent = NULL;
            for (int j = i; j < parent->child_count - 1; j++) {
                parent->children[j] = parent->children[j + 1];
            }
            parent->child_count--;
            return;
        }
    }
}

void lumi_view_destroy(lumi_view_t *view) {
    if (!view) return;
    for (int i = 0; i < view->child_count; i++) {
        lumi_view_destroy(view->children[i]);
    }
    free(view->id);
    free(view->text);
    free(view);
}

/* ── Properties ────────────────────────────────────────────────── */

void lumi_view_set_id(lumi_view_t *view, const char *id) {
    if (!view) return;
    free(view->id);
    view->id = id ? strdup(id) : NULL;
}

const char *lumi_view_get_id(lumi_view_t *view) {
    return view ? view->id : NULL;
}

lumi_view_type_t lumi_view_get_type(lumi_view_t *view) {
    return view ? view->type : LUMI_VIEW_CUSTOM;
}

void lumi_view_set_visible(lumi_view_t *view, bool visible) {
    if (view) view->visible = visible;
}

bool lumi_view_get_visible(lumi_view_t *view) {
    return view ? view->visible : false;
}

/* ── Styling ───────────────────────────────────────────────────── */

void lumi_view_set_width(lumi_view_t *view, float w) { if (view) view->width = w; }
void lumi_view_set_height(lumi_view_t *view, float h) { if (view) view->height = h; }

void lumi_view_set_padding(lumi_view_t *view, float top, float right, float bottom, float left) {
    if (!view) return;
    view->pad_top = top; view->pad_right = right;
    view->pad_bottom = bottom; view->pad_left = left;
}

void lumi_view_set_margin(lumi_view_t *view, float top, float right, float bottom, float left) {
    if (!view) return;
    view->mar_top = top; view->mar_right = right;
    view->mar_bottom = bottom; view->mar_left = left;
}

void lumi_view_set_background(lumi_view_t *view, uint32_t rgba)  { if (view) view->background = rgba; }
void lumi_view_set_foreground(lumi_view_t *view, uint32_t rgba)  { if (view) view->foreground = rgba; }
void lumi_view_set_font_size(lumi_view_t *view, float size)      { if (view) view->font_size = size; }
void lumi_view_set_border_radius(lumi_view_t *view, float r)     { if (view) view->border_radius = r; }
void lumi_view_set_opacity(lumi_view_t *view, float opacity) {
    if (!view) return;
    view->opacity = clamp_unit(opacity);
}
float lumi_view_get_opacity(lumi_view_t *view) {
    return view ? view->opacity : 1.0f;
}
void lumi_view_set_blur_radius(lumi_view_t *view, float radius) {
    if (view) view->blur_radius = clamp_zero(radius);
}
float lumi_view_get_blur_radius(lumi_view_t *view) {
    return view ? view->blur_radius : 0.0f;
}
void lumi_view_set_saturation(lumi_view_t *view, float saturation) {
    if (view) view->saturation = clamp_zero(saturation);
}
float lumi_view_get_saturation(lumi_view_t *view) {
    return view ? view->saturation : 1.0f;
}
void lumi_view_set_corner_smoothness(lumi_view_t *view, float smoothness) {
    if (view) view->corner_smoothness = clamp_unit(smoothness);
}
float lumi_view_get_corner_smoothness(lumi_view_t *view) {
    return view ? view->corner_smoothness : 1.0f;
}
void lumi_view_set_glass_highlight(lumi_view_t *view, float opacity, uint32_t rgba) {
    if (!view) return;
    view->glass_highlight_opacity = clamp_unit(opacity);
    view->glass_highlight_color = rgba;
}
float lumi_view_get_glass_highlight_opacity(lumi_view_t *view) {
    return view ? view->glass_highlight_opacity : 0.0f;
}
uint32_t lumi_view_get_glass_highlight_color(lumi_view_t *view) {
    return view ? view->glass_highlight_color : 0;
}
void lumi_view_set_glass_refraction(lumi_view_t *view, float offset) {
    if (view) view->glass_refraction_offset = clamp_zero(offset);
}
float lumi_view_get_glass_refraction(lumi_view_t *view) {
    return view ? view->glass_refraction_offset : 0.0f;
}
void lumi_view_set_glass_backdrop_zoom(lumi_view_t *view, float zoom) {
    if (view) view->glass_backdrop_zoom = zoom < 1.0f ? 1.0f : zoom;
}
float lumi_view_get_glass_backdrop_zoom(lumi_view_t *view) {
    return view ? view->glass_backdrop_zoom : 1.0f;
}
void lumi_view_set_glass_chromatic_shift(lumi_view_t *view, float shift) {
    if (view) view->glass_chromatic_shift = clamp_zero(shift);
}
float lumi_view_get_glass_chromatic_shift(lumi_view_t *view) {
    return view ? view->glass_chromatic_shift : 0.0f;
}
void lumi_view_set_glass_noise(lumi_view_t *view, float opacity) {
    if (view) view->glass_noise_opacity = clamp_unit(opacity);
}
float lumi_view_get_glass_noise(lumi_view_t *view) {
    return view ? view->glass_noise_opacity : 0.0f;
}
void lumi_view_set_border(lumi_view_t *view, float width, uint32_t rgba) {
    if (!view) return;
    view->border_width = clamp_zero(width);
    view->border_color = rgba;
}
float lumi_view_get_border_width(lumi_view_t *view) {
    return view ? view->border_width : 0.0f;
}
uint32_t lumi_view_get_border_color(lumi_view_t *view) {
    return view ? view->border_color : 0;
}
void lumi_view_set_shadow(lumi_view_t *view, float blur_radius, uint32_t rgba) {
    if (!view) return;
    view->shadow_blur = clamp_zero(blur_radius);
    view->shadow_color = rgba;
}
float lumi_view_get_shadow_blur(lumi_view_t *view) {
    return view ? view->shadow_blur : 0.0f;
}
uint32_t lumi_view_get_shadow_color(lumi_view_t *view) {
    return view ? view->shadow_color : 0;
}
void lumi_view_set_motion(lumi_view_t *view, int duration_ms,
                          float stiffness, float damping, float mass) {
    if (!view) return;
    view->motion_duration_ms = duration_ms < 0 ? 0 : duration_ms;
    view->spring_stiffness = clamp_zero(stiffness);
    view->spring_damping = clamp_zero(damping);
    view->spring_mass = mass <= 0.0f ? 1.0f : mass;
}
int lumi_view_get_motion_duration(lumi_view_t *view) {
    return view ? view->motion_duration_ms : 0;
}

/* ── Event handlers ────────────────────────────────────────────── */

void lumi_view_on_click(lumi_view_t *view, lumi_click_cb cb, void *ud) {
    if (!view) return;
    view->on_click_cb = cb;
    view->on_click_data = ud;
}

void lumi_view_on_long_click(lumi_view_t *view, lumi_click_cb cb, void *ud) {
    if (!view) return;
    view->on_long_click_cb = cb;
    view->on_long_click_data = ud;
}

void lumi_view_on_text_change(lumi_view_t *view, lumi_text_cb cb, void *ud) {
    if (!view) return;
    view->on_text_change_cb = cb;
    view->on_text_change_data = ud;
}

/* ── Text / TextField specifics ────────────────────────────────── */

void lumi_text_set_content(lumi_view_t *view, const char *text) {
    if (!view) return;
    free(view->text);
    view->text = text ? strdup(text) : NULL;
}

const char *lumi_text_get_content(lumi_view_t *view) {
    return view ? view->text : NULL;
}

const char *lumi_text_field_get_value(lumi_view_t *view) {
    return view ? view->text : NULL;
}

void lumi_text_field_set_value(lumi_view_t *view, const char *value) {
    if (!view) return;
    free(view->text);
    view->text = value ? strdup(value) : NULL;
    if (view->on_text_change_cb) {
        view->on_text_change_cb(view, view->text, view->on_text_change_data);
    }
}
