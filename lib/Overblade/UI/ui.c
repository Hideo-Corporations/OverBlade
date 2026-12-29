#include "overblade_ui.h"

/* hideoOS Dark Theme Palette (ARGB 32-bit) */
#define OB_COLOR_BG          0xFF121417
#define OB_COLOR_HEADER      0xFF1E2229
#define OB_COLOR_BTN_NORMAL  0xFF2B6CB0
#define OB_COLOR_BTN_PRESSED 0xFF1A365D
#define OB_COLOR_BORDER      0xFF4A5568
#define OB_COLOR_TEXT        0xFFF7FAFC

static void ob_str_copy(char *dst, const char *src, size_t max_len) {
    size_t i = 0;
    if (!dst || max_len == 0) return;
    while (src && src[i] != '\0' && i < max_len - 1) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static size_t ob_str_len(const char *s) {
    size_t len = 0;
    while (s && s[len] != '\0') len++;
    return len;
}

static void ob_draw_rect(const ob_window_t *win, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color) {
    if (!win || !win->framebuffer) return;
    for (int32_t row = y; row < y + h; row++) {
        if (row < 0 || row >= win->screen_h) continue;
        for (int32_t col = x; col < x + w; col++) {
            if (col < 0 || col >= win->screen_w) continue;
            win->framebuffer[row * win->pitch + col] = color;
        }
    }
}

/* Minimal 5x7 glyph block renderer placeholder for freestanding environments */
static void ob_draw_text_blocks(const ob_window_t *win, int32_t x, int32_t y, const char *text, uint32_t color) {
    size_t len = ob_str_len(text);
    for (size_t i = 0; i < len; i++) {
        if (text[i] == ' ') continue;
        /* Renders crisp 6x10 character cells; swap with hideo_font_draw() if kernel font is linked */
        ob_draw_rect(win, x + (int32_t)(i * 8), y, 6, 10, color);
        ob_draw_rect(win, x + (int32_t)(i * 8) + 2, y + 2, 2, 6, OB_COLOR_BG);
    }
}

void ob_ui_init(ob_window_t *win, const char *title, uint32_t *fb, int32_t w, int32_t h, int32_t pitch) {
    if (!win) return;
    ob_str_copy(win->title, title, OB_MAX_TEXT_LEN);
    win->framebuffer = fb;
    win->screen_w = w;
    win->screen_h = h;
    win->pitch = pitch;
    win->cursor_y = 44; /* Start below 32px hideoOS title bar */
    win->element_count = 0;
}

int ob_ui_add_label(ob_window_t *win, const char *text) {
    if (!win || win->element_count >= OB_MAX_ELEMENTS) return -1;

    ob_element_t *el = &win->elements[win->element_count++];
    el->type = OB_ELEM_LABEL;
    ob_str_copy(el->text, text, OB_MAX_TEXT_LEN);
    el->x = 16;
    el->y = win->cursor_y;
    el->w = win->screen_w - 32;
    el->h = 24;
    el->bg_color = OB_COLOR_BG;
    el->fg_color = OB_COLOR_TEXT;
    el->on_tap = NULL;
    el->pressed = 0;

    win->cursor_y += 32;
    return (int)(win->element_count - 1);
}

int ob_ui_add_button(ob_window_t *win, const char *text, ob_tap_callback_t callback) {
    if (!win || win->element_count >= OB_MAX_ELEMENTS) return -1;

    ob_element_t *el = &win->elements[win->element_count++];
    el->type = OB_ELEM_BUTTON;
    ob_str_copy(el->text, text, OB_MAX_TEXT_LEN);
    el->x = 16;
    el->y = win->cursor_y;
    el->w = 180;
    el->h = 36;
    el->bg_color = OB_COLOR_BTN_NORMAL;
    el->fg_color = OB_COLOR_TEXT;
    el->on_tap = callback;
    el->pressed = 0;

    win->cursor_y += 46;
    return (int)(win->element_count - 1);
}

void ob_ui_render(const ob_window_t *win) {
    if (!win || !win->framebuffer) return;

    /* 1. Clear window background & draw top bar */
    ob_draw_rect(win, 0, 0, win->screen_w, win->screen_h, OB_COLOR_BG);
    ob_draw_rect(win, 0, 0, win->screen_w, 32, OB_COLOR_HEADER);
    ob_draw_text_blocks(win, 12, 11, win->title, OB_COLOR_TEXT);

    /* 2. Render stacked OverBlade UI elements */
    for (size_t i = 0; i < win->element_count; i++) {
        const ob_element_t *el = &win->elements[i];

        if (el->type == OB_ELEM_LABEL) {
            ob_draw_text_blocks(win, el->x, el->y + 6, el->text, el->fg_color);
        } else if (el->type == OB_ELEM_BUTTON) {
            uint32_t fill = el->pressed ? OB_COLOR_BTN_PRESSED : el->bg_color;
            ob_draw_rect(win, el->x - 1, el->y - 1, el->w + 2, el->h + 2, OB_COLOR_BORDER);
            ob_draw_rect(win, el->x, el->y, el->w, el->h, fill);
            ob_draw_text_blocks(win, el->x + 12, el->y + 13, el->text, el->fg_color);
        }
    }
}

void ob_ui_handle_tap(ob_window_t *win, int32_t tap_x, int32_t tap_y) {
    if (!win) return;

    for (size_t i = 0; i < win->element_count; i++) {
        ob_element_t *el = &win->elements[i];
        if (el->type != OB_ELEM_BUTTON) continue;

        int hit_x = (tap_x >= el->x) && (tap_x <= (el->x + el->w));
        int hit_y = (tap_y >= el->y) && (tap_y <= (el->y + el->h));

        if (hit_x && hit_y) {
            el->pressed = 1;
            ob_ui_render(win);
            if (el->on_tap) {
                el->on_tap();
            }
            el->pressed = 0;
            ob_ui_render(win);
            break;
        }
    }
}
