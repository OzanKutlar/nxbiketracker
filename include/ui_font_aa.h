#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    UI_FONT_REGULAR = 0,
    UI_FONT_SEMIBOLD = 1,
    UI_FONT_BOLD = 2,
} UiFontWeight;

typedef struct {
    uint32_t *fb;
    int w;
    int h;
    int stride;
} UiSurface;

typedef struct {
    uint8_t r, g, b;
} UiRgb;

// Measures proportional or tabular string width in pixels at the given pixel height.
int ui_font_measure(const char *text, int px_h, UiFontWeight weight, bool tabular);

// Draws smooth anti-aliased sans-serif text with top-left origin (x, y).
void ui_font_draw(UiSurface *dst, int x, int y, const char *text, int px_h,
                  UiFontWeight weight, UiRgb col, uint8_t alpha, int max_px, bool tabular);

// Draws centered smooth anti-aliased sans-serif text around horizontal center cx.
void ui_font_draw_centered(UiSurface *dst, int cx, int y, const char *text, int px_h,
                           UiFontWeight weight, UiRgb col, uint8_t alpha, bool tabular);

// Draws word-wrapped smooth anti-aliased text within max_w across up to max_lines.
void ui_font_draw_wrapped(UiSurface *dst, int x, int y, int max_w, int max_lines, int line_h,
                          const char *text, int px_h, UiFontWeight weight,
                          UiRgb col, uint8_t alpha, bool centered);

// Resets the internal glyph alpha cache (useful for tests).
void ui_font_cache_reset(void);
