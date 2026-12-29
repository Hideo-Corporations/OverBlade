#ifndef OVERBLADE_UI_H
#define OVERBLADE_UI_H

#include <stdint.h>
#include <stddef.h>

#define OB_MAX_ELEMENTS 32
#define OB_MAX_TEXT_LEN 64

typedef enum {
    OB_ELEM_LABEL = 1,
    OB_ELEM_BUTTON = 2
} ob_elem_type_t;

typedef void (*ob_tap_callback_t)(void);

typedef struct {
    ob_elem_type_t type;
    char text[OB_MAX_TEXT_LEN];
    int32_t x;
    int32_t y;
    int32_t w;
    int32_t h;
    uint32_t bg_color;
    uint32_t fg_color;
    ob_tap_callback_t on_tap;
    uint8_t pressed;
} ob_element_t;

typedef struct {
    char title[OB_MAX_TEXT_LEN];
    uint32_t *framebuffer;
    int32_t screen_w;
    int32_t screen_h;
    int32_t pitch; /* pixels per row */
    int32_t cursor_y;
    ob_element_t elements[OB_MAX_ELEMENTS];
    size_t element_count;
} ob_window_t;

/* Core OverBlade UI Lifecycle */
void ob_ui_init(ob_window_t *win, const char *title, uint32_t *fb, int32_t w, int32_t h, int32_t pitch);
int  ob_ui_add_label(ob_window_t *win, const char *text);
int  ob_ui_add_button(ob_window_t *win, const char *text, ob_tap_callback_t callback);

/* Rendering & Touch/Pointer Input */
void ob_ui_render(const ob_window_t *win);
void ob_ui_handle_tap(ob_window_t *win, int32_t tap_x, int32_t tap_y);

#endif /* OVERBLADE_UI_H */
