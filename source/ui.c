#include "ui.h"
#include "ui_font.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#ifdef WORKOUT_UI_TEST_HOOK
extern void workout_ui_test_record(const UiViewModel *vm, bool is_black);
#endif

enum {
    MAX_TEXT_CHARS = 256,
    GLYPH_ADVANCE = 7,

    // Setup screen layout
    LEFT_X = 32, LEFT_Y = 76, LEFT_W = 616, LEFT_H = 572,
    RIGHT_X = 668, RIGHT_Y = 76, RIGHT_W = 580, RIGHT_H = 572,

    TAB_Y = 92, TAB_H = 42, TAB_W = 282,
    TAB_Z2_X = 52, TAB_INT_X = 346,

    PRESET_Y = 148, PRESET_H = 40, PRESET_W = 135, PRESET_GAP = 12,
    PRESET_X0 = 52,

    STEP_X = 52, STEP_W = 576, STEP_Y0 = 200, STEP_H = 44, STEP_DY = 52,
    STEP_MINUS_X = 414, STEP_BTN_W = 48, STEP_VAL_X = 468, STEP_VAL_W = 96, STEP_PLUS_X = 570,

    PREVIEW_X = 52, PREVIEW_Y = 468, PREVIEW_W = 576, PREVIEW_H = 82,
    START_X = 52, START_Y = 566, START_W = 576, START_H = 64,

    RROW_X = 688, RROW_W = 540, RROW_Y0 = 124, RROW_H = 54, RROW_DY = 62,
    TIP_X = 688, TIP_Y = 444, TIP_W = 540, TIP_H = 186,

    // Sub-views (Events & History)
    SUB_X = 36, SUB_Y = 76, SUB_W = 1208, SUB_H = 572,
    SUB_LIST_Y0 = 142, SUB_ROW_H = 60, SUB_ROW_DY = 68, SUB_VISIBLE = 6,
    SUB_BTN_Y = 576, SUB_BTN_H = 52,
    SUB_RELOAD_X = 60, SUB_RELOAD_W = 250,
    SUB_RESET_X = 330, SUB_RESET_W = 270,
    SUB_CLEAR_X = 60, SUB_CLEAR_W = 320,
    SUB_BACK_X = 994, SUB_BACK_W = 220,

    // Tracker controls
    TRK_BTN_Y = 508, TRK_BTN_H = 64,
    TRK_PAUSE_X = 60, TRK_PAUSE_W = 220,
    TRK_SKIP_X = 296, TRK_SKIP_W = 220,
    TRK_EVT_X = 532, TRK_EVT_W = 220,
    TRK_MUTE_X = 768, TRK_MUTE_W = 210,
    TRK_END_X = 994, TRK_END_W = 226,

    // Side-Quest modal
    Q_CARD_X = 190, Q_CARD_Y = 62, Q_CARD_W = 900, Q_CARD_H = 586,
    Q_TMR_X = 340, Q_TMR_Y = 274, Q_TMR_W = 600, Q_TMR_H = 242,
    Q_TOGGLE_X = 364, Q_TOGGLE_Y = 394, Q_TOGGLE_W = 286, Q_TOGGLE_H = 46,
    Q_RESET_X = 668, Q_RESET_Y = 394, Q_RESET_W = 248, Q_RESET_H = 46,
    Q_PRE_Y = 452, Q_PRE_H = 44, Q_PRE_W = 120,
    Q_PRE30_X = 440, Q_PRE45_X = 580, Q_PRE60_X = 720,
    Q_ACT_Y = 548, Q_ACT_H = 64,
    Q_DONE_X = 224, Q_DONE_W = 380,
    Q_REROLL_X = 622, Q_REROLL_W = 210,
    Q_SKIP_X = 850, Q_SKIP_W = 206,

    // Summary screen
    SUM_X = 220, SUM_Y = 78, SUM_W = 840, SUM_H = 564,
    SUM_NEW_X = 340, SUM_NEW_Y = 556, SUM_NEW_W = 600, SUM_NEW_H = 64,
};

typedef struct {
    uint32_t *fb;
    int w, h, stride;
} Canvas;

typedef struct {
    uint8_t r, g, b;
} Rgb;

static const Rgb COL_BG_SETUP    = {22, 25, 30};
static const Rgb COL_BG_WARMUP   = {27, 73, 101};
static const Rgb COL_BG_ZONE2    = {27, 94, 32};
static const Rgb COL_BG_FAST     = {139, 30, 30};
static const Rgb COL_BG_COOLDOWN = {15, 92, 92};
static const Rgb COL_BG_PAUSED   = {54, 57, 63};

static const Rgb COL_HEADER      = {14, 17, 22};
static const Rgb COL_CARD        = {20, 24, 31};
static const Rgb COL_INSET       = {32, 37, 46};
static const Rgb COL_BTN         = {50, 56, 66};
static const Rgb COL_BORDER      = {67, 75, 87};
static const Rgb COL_TEXT        = {255, 255, 255};
static const Rgb COL_MUTED       = {183, 192, 204};
static const Rgb COL_DIM         = {136, 146, 160};
static const Rgb COL_GREEN       = {46, 125, 50};
static const Rgb COL_GREEN_HI    = {102, 187, 106};
static const Rgb COL_GREEN_LIGHT = {129, 199, 132};
static const Rgb COL_SKY         = {79, 195, 247};
static const Rgb COL_BLUE        = {100, 181, 246};
static const Rgb COL_BLUE_LIGHT  = {144, 202, 249};
static const Rgb COL_RED         = {239, 83, 80};
static const Rgb COL_DANGER      = {183, 28, 28};
static const Rgb COL_TEAL        = {77, 182, 172};
static const Rgb COL_AMBER       = {245, 158, 11};
static const Rgb COL_BLACK       = {0, 0, 0};

static uint32_t pack_rgb(Rgb c) {
    return (uint32_t)c.r | ((uint32_t)c.g << 8) | ((uint32_t)c.b << 16) | 0xFF000000u;
}

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    return v > hi ? hi : v;
}

static int isqrt_u32(uint32_t n) {
    uint32_t res = 0, bit = 1u << 30;
    for (int i = 0; i < 16; i++) {
        if (n >= res + bit) {
            n -= res + bit;
            res = (res >> 1) + bit;
        } else {
            res >>= 1;
        }
        bit >>= 2;
    }
    return (int)res;
}

static void blend_pixel(Canvas *c, int x, int y, Rgb col, uint8_t alpha) {
    if (x < 0 || y < 0 || x >= c->w || y >= c->h || alpha == 0) return;
    uint32_t *dst = &c->fb[y * c->stride + x];
    if (alpha == 255) {
        *dst = pack_rgb(col);
        return;
    }
    uint32_t bg = *dst;
    uint32_t br = bg & 0xFFu, bg_c = (bg >> 8) & 0xFFu, bb = (bg >> 16) & 0xFFu;
    uint32_t inv = 255u - alpha;
    uint32_t r = (col.r * alpha + br * inv) / 255u;
    uint32_t g = (col.g * alpha + bg_c * inv) / 255u;
    uint32_t b = (col.b * alpha + bb * inv) / 255u;
    *dst = r | (g << 8) | (b << 16) | 0xFF000000u;
}

static void fill_span(Canvas *c, int x0, int x1, int y, Rgb col, uint8_t alpha) {
    if (y < 0 || y >= c->h || alpha == 0) return;
    if (x0 < 0) x0 = 0;
    if (x1 > c->w) x1 = c->w;
    if (x0 >= x1) return;
    if (alpha == 255) {
        uint32_t px = pack_rgb(col);
        uint32_t *row = c->fb + y * c->stride;
        for (int x = x0; x < x1; x++) row[x] = px;
        return;
    }
    for (int x = x0; x < x1; x++) blend_pixel(c, x, y, col, alpha);
}

static void fill_rect(Canvas *c, int x, int y, int w, int h, Rgb col, uint8_t alpha) {
    int y0 = y < 0 ? 0 : y;
    int y1 = (y + h) > c->h ? c->h : (y + h);
    for (int row = y0; row < y1; row++) fill_span(c, x, x + w, row, col, alpha);
}

static void fill_round_rect(Canvas *c, int x, int y, int w, int h, int r, Rgb col, uint8_t alpha) {
    if (w <= 0 || h <= 0 || alpha == 0) return;
    if (r < 0) r = 0;
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    int r2 = r * r;
    for (int dy = 0; dy < h; dy++) {
        int inset = 0;
        if (dy < r) {
            int cy = r - 1 - dy;
            inset = r - isqrt_u32((uint32_t)(r2 - cy * cy));
        } else if (dy >= h - r) {
            int cy = dy - (h - r);
            inset = r - isqrt_u32((uint32_t)(r2 - cy * cy));
        }
        fill_span(c, x + inset, x + w - inset, y + dy, col, alpha);
    }
}

static void stroke_round_rect(Canvas *c, int x, int y, int w, int h, int r, int thick, Rgb col, uint8_t alpha) {
    if (w <= 0 || h <= 0 || thick <= 0 || alpha == 0) return;
    if (r < 0) r = 0;
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    int r2 = r * r;
    int ri = r - thick;
    if (ri < 0) ri = 0;
    int ri2 = ri * ri;
    for (int dy = 0; dy < h; dy++) {
        int out_in = 0;
        if (dy < r) {
            int cy = r - 1 - dy;
            out_in = r - isqrt_u32((uint32_t)(r2 - cy * cy));
        } else if (dy >= h - r) {
            int cy = dy - (h - r);
            out_in = r - isqrt_u32((uint32_t)(r2 - cy * cy));
        }
        if (dy < thick || dy >= h - thick) {
            fill_span(c, x + out_in, x + w - out_in, y + dy, col, alpha);
        } else {
            int in_in = thick;
            if (dy < r) {
                int cy = r - 1 - dy;
                int inner_dx = (cy * cy < ri2) ? isqrt_u32((uint32_t)(ri2 - cy * cy)) : 0;
                in_in = r - inner_dx;
            } else if (dy >= h - r) {
                int cy = dy - (h - r);
                int inner_dx = (cy * cy < ri2) ? isqrt_u32((uint32_t)(ri2 - cy * cy)) : 0;
                in_in = r - inner_dx;
            }
            if (in_in < out_in + thick) in_in = out_in + thick;
            if (2 * in_in >= w) {
                fill_span(c, x + out_in, x + w - out_in, y + dy, col, alpha);
            } else {
                fill_span(c, x + out_in, x + in_in, y + dy, col, alpha);
                fill_span(c, x + w - in_in, x + w - out_in, y + dy, col, alpha);
            }
        }
    }
}

static void fill_circle(Canvas *c, int cx, int cy, int r, Rgb col, uint8_t alpha) {
    if (r <= 0 || alpha == 0) return;
    int r2 = r * r;
    for (int dy = -r; dy <= r; dy++) {
        int dx = isqrt_u32((uint32_t)(r2 - dy * dy));
        fill_span(c, cx - dx, cx + dx + 1, cy + dy, col, alpha);
    }
}

static int text_width(const char *text, int scale) {
    if (!text || scale <= 0) return 0;
    int n = 0;
    for (; text[n] && n < MAX_TEXT_CHARS; n++) {}
    return n > 0 ? (n * GLYPH_ADVANCE * scale - scale) : 0;
}

static void draw_glyph(Canvas *c, int x, int y, char ch, int scale, Rgb col, uint8_t alpha) {
    if (ch < 32 || ch > 126) ch = '?';
    const uint8_t *rows = UI_FONT_8X8[(unsigned char)ch - 32];
    for (int r = 0; r < 8; r++) {
        uint8_t bits = rows[r];
        if (!bits) continue;
        for (int ci = 0; ci < 8; ci++) {
            if (bits & (0x80u >> ci))
                fill_rect(c, x + ci * scale, y + r * scale, scale, scale, col, alpha);
        }
    }
}

static void draw_text_clipped(Canvas *c, int x, int y, const char *text, int scale,
                              Rgb col, uint8_t alpha, int max_px) {
    if (!text || scale <= 0 || alpha == 0) return;
    int step = GLYPH_ADVANCE * scale;
    int cx = x;
    for (int i = 0; text[i] && i < MAX_TEXT_CHARS; i++) {
        if (max_px > 0 && cx - x + step > max_px) {
            if (cx - x + step <= max_px + step) {
                draw_glyph(c, cx, y, '.', scale, col, alpha);
                draw_glyph(c, cx + step / 2, y, '.', scale, col, alpha);
            }
            break;
        }
        draw_glyph(c, cx, y, text[i], scale, col, alpha);
        cx += step;
    }
}

static void draw_text(Canvas *c, int x, int y, const char *text, int scale, Rgb col) {
    draw_text_clipped(c, x, y, text, scale, col, 255, 0);
}

static void draw_text_centered(Canvas *c, int cx, int y, const char *text, int scale, Rgb col, uint8_t alpha) {
    int w = text_width(text, scale);
    draw_text_clipped(c, cx - w / 2, y, text, scale, col, alpha, 0);
}

static void draw_text_wrapped(Canvas *c, int x, int y, int max_w, int max_lines, int line_h,
                              const char *text, int scale, Rgb col, bool centered) {
    if (!text || scale <= 0 || max_w <= 0 || max_lines <= 0) return;
    int step = GLYPH_ADVANCE * scale;
    int max_chars = max_w / step;
    if (max_chars < 4) max_chars = 4;
    if (max_chars > 120) max_chars = 120;

    size_t len = strlen(text);
    if (len > MAX_TEXT_CHARS) len = MAX_TEXT_CHARS;
    size_t pos = 0;
    for (int line_i = 0; line_i < max_lines && pos < len; line_i++) {
        while (pos < len && text[pos] == ' ') pos++;
        if (pos >= len) break;
        size_t rem = len - pos;
        size_t take = rem <= (size_t)max_chars ? rem : (size_t)max_chars;
        if (take < rem && line_i + 1 < max_lines) {
            size_t cut = take;
            while (cut > 0 && text[pos + cut] != ' ') cut--;
            if (cut > 0) take = cut;
        }
        char line[128];
        if (take >= sizeof(line)) take = sizeof(line) - 1;
        memcpy(line, text + pos, take);
        line[take] = '\0';
        if (line_i + 1 == max_lines && pos + take < len && take >= 3) {
            line[take - 2] = '.';
            line[take - 1] = '.';
        }
        if (centered) {
            draw_text_centered(c, x + max_w / 2, y + line_i * line_h, line, scale, col, 255);
        } else {
            draw_text(c, x, y + line_i * line_h, line, scale, col);
        }
        pos += take;
    }
}

static void draw_battery(Canvas *c, int right_x, int y, const UiViewModel *vm) {
    if (!vm || !vm->has_battery) return;
    enum { BODY_W = 44, BODY_H = 22, NUB_W = 4 };
    int bx = right_x - (BODY_W + NUB_W);
    uint8_t pct = vm->battery_pct > 100 ? 100 : vm->battery_pct;

    char pct_buf[8];
    snprintf(pct_buf, sizeof(pct_buf), "%u%%", (unsigned)pct);
    int tw = text_width(pct_buf, 2);
    draw_text(c, bx - 10 - tw, y + 3, pct_buf, 2, COL_TEXT);

    Rgb fill = COL_GREEN_HI;
    if (vm->charging) fill = COL_SKY;
    else if (pct <= 10) fill = COL_RED;
    else if (pct <= 20) fill = COL_AMBER;

    fill_round_rect(c, bx, y, BODY_W, BODY_H, 5, COL_INSET, 255);
    stroke_round_rect(c, bx, y, BODY_W, BODY_H, 5, 2, COL_MUTED, 255);
    fill_round_rect(c, bx + BODY_W, y + 6, NUB_W, 10, 2, COL_MUTED, 255);

    int max_fw = BODY_W - 8;
    int fw = (max_fw * (int)pct + 50) / 100;
    if (pct > 0 && fw < 2) fw = 2;
    if (fw > 0) fill_round_rect(c, bx + 4, y + 4, fw, BODY_H - 8, 2, fill, 240);
}

static int draw_button_hint(Canvas *c, int x, int y, const char *glyph, const char *label, Rgb badge_col) {
    fill_circle(c, x + 15, y + 15, 14, badge_col, 255);
    draw_text_centered(c, x + 16, y + 7, glyph, 2, COL_HEADER, 255);
    draw_text(c, x + 38, y + 7, label, 2, COL_MUTED);
    return x + 46 + text_width(label, 2) + 22;
}

static Rgb target_bg_color(const WorkoutState *w) {
    if (!w || w->screen != SCREEN_TRACKER) return COL_BG_SETUP;
    if (w->is_paused) return COL_BG_PAUSED;
    const WorkoutPhase *p = workout_current_phase(w);
    if (!p) return COL_BG_SETUP;
    switch (p->type) {
    case PHASE_WARMUP: return COL_BG_WARMUP;
    case PHASE_ZONE2:
    case PHASE_SLOW: return COL_BG_ZONE2;
    case PHASE_FAST: return COL_BG_FAST;
    case PHASE_COOLDOWN: return COL_BG_COOLDOWN;
    default: return COL_BG_ZONE2;
    }
}

static Rgb update_bg_color(UiAnimator *anim, const WorkoutState *w, uint64_t now_ms) {
    Rgb tgt = target_bg_color(w);
    if (!anim) return tgt;
    if (!anim->bg_initialized) {
        anim->bg_r = (float)tgt.r;
        anim->bg_g = (float)tgt.g;
        anim->bg_b = (float)tgt.b;
        anim->bg_initialized = true;
        anim->last_ms = now_ms;
        return tgt;
    }
    uint64_t dt_ms = (now_ms >= anim->last_ms) ? (now_ms - anim->last_ms) : 16ULL;
    if (dt_ms > 100ULL) dt_ms = 100ULL;
    anim->last_ms = now_ms;
    float step = clampf((float)dt_ms / 180.0f, 0.0f, 1.0f);
    anim->bg_r += ((float)tgt.r - anim->bg_r) * step;
    anim->bg_g += ((float)tgt.g - anim->bg_g) * step;
    anim->bg_b += ((float)tgt.b - anim->bg_b) * step;
    return (Rgb){
        (uint8_t)clampf(anim->bg_r + 0.5f, 0.0f, 255.0f),
        (uint8_t)clampf(anim->bg_g + 0.5f, 0.0f, 255.0f),
        (uint8_t)clampf(anim->bg_b + 0.5f, 0.0f, 255.0f),
    };
}

static void draw_header(Canvas *c, const UiViewModel *vm) {
    fill_rect(c, 0, 0, c->w, 64, COL_HEADER, 245);
    fill_rect(c, 0, 63, c->w, 1, COL_BORDER, 255);
    draw_text(c, 32, 18, "ZONE 2 BIKE TIMER", 3, COL_TEXT);
    char ver[32];
    snprintf(ver, sizeof(ver), "v%.20s", vm->version[0] ? vm->version : "1.0");
    int vw = text_width(ver, 2) + 20;
    fill_round_rect(c, 404, 16, vw, 32, 8, COL_INSET, 255);
    stroke_round_rect(c, 404, 16, vw, 32, 8, 1, COL_BORDER, 255);
    draw_text(c, 414, 24, ver, 2, COL_MUTED);
    draw_text(c, 420 + vw, 24, "Liver health & happy knees", 2, COL_DIM);
    draw_battery(c, c->w - 32, 21, vm);
}

static void draw_footer(Canvas *c, const UiViewModel *vm) {
    const int y = 660;
    fill_rect(c, 0, y, c->w, c->h - y, COL_HEADER, 245);
    fill_rect(c, 0, y, c->w, 1, COL_BORDER, 255);
    const WorkoutState *w = vm->workout;
    int bx = 32;
    if (w->screen == SCREEN_SETUP) {
        bx = draw_button_hint(c, bx, y + 14, "A", "Select", COL_GREEN_HI);
        bx = draw_button_hint(c, bx, y + 14, "L/R", "Mode", COL_SKY);
        bx = draw_button_hint(c, bx, y + 14, "ZR", "Start Ride", COL_GREEN_LIGHT);
        (void)draw_button_hint(c, bx, y + 14, "+", "Exit", COL_MUTED);
        const char *hint = vm->status_toast[0] ? vm->status_toast : "Up/Dn: Move   Left/Right: Adjust   Touch supported";
        int hw = text_width(hint, 2);
        draw_text_clipped(c, c->w - 32 - (hw > 520 ? 520 : hw), y + 21, hint, 2, COL_DIM, 255, 520);
    } else if (w->screen == SCREEN_EVENTS) {
        bx = draw_button_hint(c, bx, y + 14, "Y", "Reload File", COL_SKY);
        bx = draw_button_hint(c, bx, y + 14, "X", "Reset Defaults", COL_AMBER);
        bx = draw_button_hint(c, bx, y + 14, "B", "Back", COL_GREEN_HI);
        (void)draw_button_hint(c, bx, y + 14, "+", "Exit", COL_MUTED);
        const char *hint = vm->status_toast[0] ? vm->status_toast : "Up/Dn: Scroll";
        int hw = text_width(hint, 2);
        draw_text_clipped(c, c->w - 32 - (hw > 420 ? 420 : hw), y + 21, hint, 2, COL_DIM, 255, 420);
    } else if (w->screen == SCREEN_HISTORY) {
        bx = draw_button_hint(c, bx, y + 14, "Y", w->clear_history_pending ? "Confirm Clear" : "Clear History", COL_RED);
        bx = draw_button_hint(c, bx, y + 14, "B", "Back", COL_GREEN_HI);
        (void)draw_button_hint(c, bx, y + 14, "+", "Exit", COL_MUTED);
        const char *hint = "Up/Dn: Scroll saved rides";
        draw_text(c, c->w - 32 - text_width(hint, 2), y + 21, hint, 2, COL_DIM);
    } else if (w->screen == SCREEN_TRACKER && w->is_event_active) {
        bx = draw_button_hint(c, bx, y + 14, "A", "Done", COL_GREEN_HI);
        bx = draw_button_hint(c, bx, y + 14, "Y", "Timer", COL_SKY);
        bx = draw_button_hint(c, bx, y + 14, "X", "Reset", COL_MUTED);
        bx = draw_button_hint(c, bx, y + 14, "R", "Reroll", COL_AMBER);
        (void)draw_button_hint(c, bx, y + 14, "B", "Skip", COL_RED);
        const char *hint = "Left/Right: 30s / 45s / 60s";
        draw_text(c, c->w - 32 - text_width(hint, 2), y + 21, hint, 2, COL_DIM);
    } else if (w->screen == SCREEN_TRACKER) {
        bx = draw_button_hint(c, bx, y + 14, "A", w->is_paused ? "Resume" : "Pause", COL_GREEN_HI);
        bx = draw_button_hint(c, bx, y + 14, "R", "Skip", COL_SKY);
        if (workout_can_manual_trigger_event(w)) {
            bx = draw_button_hint(c, bx, y + 14, "Y", "Side-Quest", COL_AMBER);
        }
        bx = draw_button_hint(c, bx, y + 14, "L", w->settings.sound_enabled ? "Mute" : "Unmute", COL_MUTED);
        bx = draw_button_hint(c, bx, y + 14, "X", "Screen Off", COL_BLUE);
        (void)draw_button_hint(c, bx, y + 14, "B", "End", COL_RED);
    } else {
        bx = draw_button_hint(c, bx, y + 14, "A", "New Ride", COL_GREEN_HI);
        (void)draw_button_hint(c, bx, y + 14, "+", "Exit", COL_MUTED);
        const char *hint = "Up/Dn: Scroll completed side-quests";
        draw_text(c, c->w - 32 - text_width(hint, 2), y + 21, hint, 2, COL_DIM);
    }
}

static void draw_stepper_row(Canvas *c, int y, const char *label, const char *val,
                             bool focused, bool disabled) {
    fill_round_rect(c, STEP_X, y, STEP_W, STEP_H, 10, COL_INSET, disabled ? 115 : 235);
    stroke_round_rect(c, STEP_X, y, STEP_W, STEP_H, 10, focused ? 2 : 1,
                      focused ? COL_GREEN_LIGHT : COL_BORDER, disabled ? 100 : 255);
    draw_text_clipped(c, STEP_X + 16, y + 14, label, 2, disabled ? COL_DIM : COL_TEXT, 255, 340);

    Rgb btn_col = disabled ? COL_INSET : COL_BTN;
    Rgb fg = disabled ? COL_DIM : COL_TEXT;
    fill_round_rect(c, STEP_MINUS_X, y + 5, STEP_BTN_W, 34, 8, btn_col, 255);
    stroke_round_rect(c, STEP_MINUS_X, y + 5, STEP_BTN_W, 34, 8, 1, COL_BORDER, disabled ? 100 : 255);
    draw_text_centered(c, STEP_MINUS_X + STEP_BTN_W / 2, y + 14, "-", 2, fg, 255);

    fill_round_rect(c, STEP_VAL_X, y + 5, STEP_VAL_W, 34, 8, COL_CARD, 255);
    draw_text_centered(c, STEP_VAL_X + STEP_VAL_W / 2, y + 14, val, 2,
                       disabled ? COL_DIM : (focused ? COL_GREEN_LIGHT : COL_TEXT), 255);

    fill_round_rect(c, STEP_PLUS_X, y + 5, STEP_BTN_W, 34, 8, btn_col, 255);
    stroke_round_rect(c, STEP_PLUS_X, y + 5, STEP_BTN_W, 34, 8, 1, COL_BORDER, disabled ? 100 : 255);
    draw_text_centered(c, STEP_PLUS_X + STEP_BTN_W / 2, y + 14, "+", 2, fg, 255);
}

static void draw_right_row(Canvas *c, int y, const char *title, const char *sub,
                           const char *pill, bool pill_active, bool focused, bool disabled) {
    fill_round_rect(c, RROW_X, y, RROW_W, RROW_H, 10, COL_INSET, disabled ? 120 : 235);
    stroke_round_rect(c, RROW_X, y, RROW_W, RROW_H, 10, focused ? 2 : 1,
                      focused ? COL_GREEN_LIGHT : COL_BORDER, disabled ? 100 : 255);
    if (sub && sub[0]) {
        draw_text_clipped(c, RROW_X + 16, y + 9, title, 2, disabled ? COL_DIM : COL_TEXT, 255, 345);
        draw_text_clipped(c, RROW_X + 16, y + 32, sub, 2, COL_DIM, 255, 345);
    } else {
        draw_text_clipped(c, RROW_X + 16, y + 19, title, 2, disabled ? COL_DIM : COL_TEXT, 255, 345);
    }
    const int pw = 148, ph = 36;
    int px = RROW_X + RROW_W - 14 - pw;
    int py = y + (RROW_H - ph) / 2;
    Rgb bg = (pill_active && !disabled) ? COL_GREEN : COL_BTN;
    stroke_round_rect(c, px, py, pw, ph, 18, 1, (pill_active && !disabled) ? COL_GREEN_HI : COL_BORDER, 255);
    fill_round_rect(c, px + 1, py + 1, pw - 2, ph - 2, 17, bg, disabled ? 120 : 255);
    draw_text_centered(c, px + pw / 2, py + 10, pill, 2, disabled ? COL_DIM : COL_TEXT, 255);
}

static void draw_setup_screen(Canvas *c, const UiViewModel *vm) {
    const WorkoutState *w = vm->workout;
    const WorkoutSettings *s = &w->settings;
    bool is_int = (s->mode == WORKOUT_MODE_INTERVALS);

    // Left card: Workout config
    fill_round_rect(c, LEFT_X, LEFT_Y, LEFT_W, LEFT_H, 16, COL_CARD, 240);
    stroke_round_rect(c, LEFT_X, LEFT_Y, LEFT_W, LEFT_H, 16, 1, COL_BORDER, 255);

    // Mode tabs
    bool mode_focus = (vm->setup_focus == SETUP_FOCUS_MODE);
    fill_round_rect(c, TAB_Z2_X, TAB_Y, TAB_W, TAB_H, 10, !is_int ? COL_GREEN : COL_INSET, 255);
    stroke_round_rect(c, TAB_Z2_X, TAB_Y, TAB_W, TAB_H, 10, mode_focus ? 2 : 1,
                      mode_focus ? COL_GREEN_LIGHT : (!is_int ? COL_GREEN_HI : COL_BORDER), 255);
    draw_text_centered(c, TAB_Z2_X + TAB_W / 2, TAB_Y + 13, "ZONE 2 STEADY", 2, !is_int ? COL_TEXT : COL_MUTED, 255);

    fill_round_rect(c, TAB_INT_X, TAB_Y, TAB_W, TAB_H, 10, is_int ? COL_GREEN : COL_INSET, 255);
    stroke_round_rect(c, TAB_INT_X, TAB_Y, TAB_W, TAB_H, 10, mode_focus ? 2 : 1,
                      mode_focus ? COL_GREEN_LIGHT : (is_int ? COL_GREEN_HI : COL_BORDER), 255);
    draw_text_centered(c, TAB_INT_X + TAB_W / 2, TAB_Y + 13, "INTERVALS", 2, is_int ? COL_TEXT : COL_MUTED, 255);

    // Preset buttons (30m, 45m, 60m, 90m)
    static const uint16_t presets[4] = {30, 45, 60, 90};
    static const char *const plabels[4] = {"30m", "45m", "60m", "90m"};
    bool pre_focus = (vm->setup_focus == SETUP_FOCUS_PRESETS);
    for (int i = 0; i < 4; i++) {
        int px = PRESET_X0 + i * (PRESET_W + PRESET_GAP);
        bool active = (s->main_min == presets[i]);
        fill_round_rect(c, px, PRESET_Y, PRESET_W, PRESET_H, 8, active ? COL_GREEN : COL_BTN, 255);
        stroke_round_rect(c, px, PRESET_Y, PRESET_W, PRESET_H, 8, (active || pre_focus) ? 2 : 1,
                          pre_focus ? COL_GREEN_LIGHT : (active ? COL_GREEN_HI : COL_BORDER), 255);
        draw_text_centered(c, px + PRESET_W / 2, PRESET_Y + 12, plabels[i], 2, COL_TEXT, 255);
    }

    // 5 duration steppers
    char val[24];
    snprintf(val, sizeof(val), "%um", (unsigned)s->main_min);
    draw_stepper_row(c, STEP_Y0 + 0 * STEP_DY,
                     is_int ? "Total Interval Duration" : "Zone 2 Duration",
                     val, vm->setup_focus == SETUP_FOCUS_MAIN_MIN, false);

    workout_format_half_min(s->slow_half_min, val, sizeof(val));
    draw_stepper_row(c, STEP_Y0 + 1 * STEP_DY, "Easy Phase (Intervals)",
                     val, vm->setup_focus == SETUP_FOCUS_EASY_MIN, !is_int);

    workout_format_half_min(s->fast_half_min, val, sizeof(val));
    draw_stepper_row(c, STEP_Y0 + 2 * STEP_DY, "Brisk Phase (Intervals)",
                     val, vm->setup_focus == SETUP_FOCUS_BRISK_MIN, !is_int);

    workout_format_half_min(s->warmup_half_min, val, sizeof(val));
    draw_stepper_row(c, STEP_Y0 + 3 * STEP_DY, "Warm-up",
                     val, vm->setup_focus == SETUP_FOCUS_WARMUP, false);

    workout_format_half_min(s->cooldown_half_min, val, sizeof(val));
    draw_stepper_row(c, STEP_Y0 + 4 * STEP_DY, "Cooldown",
                     val, vm->setup_focus == SETUP_FOCUS_COOLDOWN, false);

    // Live ride preview box
    fill_round_rect(c, PREVIEW_X, PREVIEW_Y, PREVIEW_W, PREVIEW_H, 10, COL_GREEN, 42);
    stroke_round_rect(c, PREVIEW_X, PREVIEW_Y, PREVIEW_W, PREVIEW_H, 10, 1, COL_GREEN_LIGHT, 120);
    char preview[192];
    workout_format_preview(s, preview, sizeof(preview));
    draw_text_wrapped(c, PREVIEW_X + 14, PREVIEW_Y + 16, PREVIEW_W - 28, 2, 26, preview, 2, COL_TEXT, true);

    // START RIDE button
    bool start_focus = (vm->setup_focus == SETUP_FOCUS_START);
    fill_round_rect(c, START_X, START_Y, START_W, START_H, 12, COL_GREEN, 255);
    stroke_round_rect(c, START_X, START_Y, START_W, START_H, 12, start_focus ? 3 : 2,
                      start_focus ? COL_TEXT : COL_GREEN_HI, 255);
    draw_text_centered(c, START_X + START_W / 2, START_Y + 20, "START RIDE", 3, COL_TEXT, 255);

    // Right card: Side-Quests, Audio, History & Knee Safety
    fill_round_rect(c, RIGHT_X, RIGHT_Y, RIGHT_W, RIGHT_H, 16, COL_CARD, 240);
    stroke_round_rect(c, RIGHT_X, RIGHT_Y, RIGHT_W, RIGHT_H, 16, 1, COL_BORDER, 255);
    draw_text(c, RROW_X, 94, "SIDE-QUESTS, AUDIO & HISTORY", 2, COL_MUTED);

    draw_right_row(c, RROW_Y0 + 0 * RROW_DY, "Random Side-Quests", "Strength & stretch prompts",
                   s->events_enabled ? "ON" : "OFF", s->events_enabled,
                   vm->setup_focus == SETUP_FOCUS_EVENTS_TOGGLE, false);

    char freq_pill[24];
    snprintf(freq_pill, sizeof(freq_pill), "< %s >", workout_freq_label(s->event_freq));
    draw_right_row(c, RROW_Y0 + 1 * RROW_DY, "Event Frequency", workout_freq_window_text(s->event_freq),
                   freq_pill, s->events_enabled,
                   vm->setup_focus == SETUP_FOCUS_EVENT_FREQ, !s->events_enabled);

    char evt_title[48];
    snprintf(evt_title, sizeof(evt_title), "Customize Events (%u)", (unsigned)w->event_pool.count);
    draw_right_row(c, RROW_Y0 + 2 * RROW_DY, evt_title, "View list or reload events.txt",
                   "VIEW >", false, vm->setup_focus == SETUP_FOCUS_EVENTS_VIEW, !s->events_enabled);

    draw_right_row(c, RROW_Y0 + 3 * RROW_DY, "Sound Effects", "Chimes & 5s countdown beeps",
                   s->sound_enabled ? "ON" : "OFF", s->sound_enabled,
                   vm->setup_focus == SETUP_FOCUS_SOUND, false);

    uint32_t wk_rides = 0, wk_mins = 0;
    workout_weekly_stats(&w->history, vm->now_epoch_sec, &wk_rides, &wk_mins);
    char hist_sub[64];
    snprintf(hist_sub, sizeof(hist_sub), "%u saved * %u min last 7d", (unsigned)w->history.count, (unsigned)wk_mins);
    draw_right_row(c, RROW_Y0 + 4 * RROW_DY, "Recent Rides", hist_sub,
                   "OPEN >", wk_rides > 0, vm->setup_focus == SETUP_FOCUS_HISTORY_VIEW, false);

    // Knee-Safe Check tip box
    fill_round_rect(c, TIP_X, TIP_Y, TIP_W, TIP_H, 10, COL_BLUE, 34);
    stroke_round_rect(c, TIP_X, TIP_Y, TIP_W, TIP_H, 10, 1, COL_BLUE, 100);
    fill_round_rect(c, TIP_X, TIP_Y, 6, TIP_H, 3, COL_BLUE, 255);
    draw_text(c, TIP_X + 20, TIP_Y + 16, "KNEE-SAFE CHECK", 2, COL_TEXT);
    draw_text_wrapped(c, TIP_X + 20, TIP_Y + 46, TIP_W - 36, 5, 25,
                      "Set seat height for a slight (~25 deg) bend at the bottom of your pedal stroke. Spin smoothly at 80-90 RPM with light-to-moderate resistance - avoid heavy grinding.",
                      2, COL_MUTED, false);
}

static void format_epoch_short(uint64_t epoch_sec, char *out, size_t cap) {
    if (epoch_sec == 0ULL) {
        snprintf(out, cap, "Saved ride");
        return;
    }
    time_t t = (time_t)epoch_sec;
    const struct tm *tmv = localtime(&t);
    if (!tmv) {
        snprintf(out, cap, "Ride #%llu", (unsigned long long)epoch_sec);
        return;
    }
    static const char *const MONTHS[12] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    int m = (tmv->tm_mon >= 0 && tmv->tm_mon < 12) ? tmv->tm_mon : 0;
    snprintf(out, cap, "%s %d, %02d:%02d", MONTHS[m], tmv->tm_mday, tmv->tm_hour, tmv->tm_min);
}

static void draw_events_screen(Canvas *c, const UiViewModel *vm) {
    const WorkoutState *w = vm->workout;
    fill_round_rect(c, SUB_X, SUB_Y, SUB_W, SUB_H, 16, COL_CARD, 245);
    stroke_round_rect(c, SUB_X, SUB_Y, SUB_W, SUB_H, 16, 1, COL_BORDER, 255);

    char hdr[64];
    snprintf(hdr, sizeof(hdr), "SIDE-QUEST EVENTS (%u)", (unsigned)w->event_pool.count);
    draw_text(c, SUB_X + 24, SUB_Y + 20, hdr, 2, COL_TEXT);
    const char *path_hint = "Edit sdmc:/switch/nxbiketracker/events.txt (one per line)";
    draw_text(c, SUB_X + SUB_W - 24 - text_width(path_hint, 2), SUB_Y + 20, path_hint, 2, COL_DIM);
    fill_rect(c, SUB_X + 24, SUB_Y + 52, SUB_W - 48, 1, COL_BORDER, 255);

    unsigned count = w->event_pool.count;
    unsigned first = vm->events_scroll;
    if (count > SUB_VISIBLE && first > count - SUB_VISIBLE) first = count - SUB_VISIBLE;
    if (count <= SUB_VISIBLE) first = 0;
    unsigned last = first + SUB_VISIBLE;
    if (last > count) last = count;

    for (unsigned i = first; i < last; i++) {
        int ry = SUB_LIST_Y0 + (int)(i - first) * SUB_ROW_DY;
        fill_round_rect(c, SUB_X + 24, ry, SUB_W - 48, SUB_ROW_H, 10, COL_INSET, 240);
        stroke_round_rect(c, SUB_X + 24, ry, SUB_W - 48, SUB_ROW_H, 10, 1, COL_BORDER, 255);
        char idx_str[12];
        snprintf(idx_str, sizeof(idx_str), "#%u", i + 1u);
        draw_text(c, SUB_X + 42, ry + 22, idx_str, 2, COL_GREEN_LIGHT);
        draw_text_clipped(c, SUB_X + 104, ry + 22, w->event_pool.items[i], 2, COL_TEXT, 255, SUB_W - 160);
    }

    // Action buttons
    fill_round_rect(c, SUB_RELOAD_X, SUB_BTN_Y, SUB_RELOAD_W, SUB_BTN_H, 10, COL_BTN, 255);
    stroke_round_rect(c, SUB_RELOAD_X, SUB_BTN_Y, SUB_RELOAD_W, SUB_BTN_H, 10, 1, COL_SKY, 200);
    draw_text_centered(c, SUB_RELOAD_X + SUB_RELOAD_W / 2, SUB_BTN_Y + 18, "RELOAD FILE (Y)", 2, COL_TEXT, 255);

    fill_round_rect(c, SUB_RESET_X, SUB_BTN_Y, SUB_RESET_W, SUB_BTN_H, 10, COL_BTN, 255);
    stroke_round_rect(c, SUB_RESET_X, SUB_BTN_Y, SUB_RESET_W, SUB_BTN_H, 10, 1, COL_AMBER, 200);
    draw_text_centered(c, SUB_RESET_X + SUB_RESET_W / 2, SUB_BTN_Y + 18, "RESET DEFAULTS (X)", 2, COL_TEXT, 255);

    fill_round_rect(c, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H, 10, COL_GREEN, 255);
    stroke_round_rect(c, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H, 10, 1, COL_GREEN_HI, 255);
    draw_text_centered(c, SUB_BACK_X + SUB_BACK_W / 2, SUB_BTN_Y + 18, "BACK (B)", 2, COL_TEXT, 255);
}

static void draw_history_screen(Canvas *c, const UiViewModel *vm) {
    const WorkoutState *w = vm->workout;
    fill_round_rect(c, SUB_X, SUB_Y, SUB_W, SUB_H, 16, COL_CARD, 245);
    stroke_round_rect(c, SUB_X, SUB_Y, SUB_W, SUB_H, 16, 1, COL_BORDER, 255);

    uint32_t wk_rides = 0, wk_mins = 0;
    workout_weekly_stats(&w->history, vm->now_epoch_sec, &wk_rides, &wk_mins);
    draw_text(c, SUB_X + 24, SUB_Y + 20, "RECENT RIDES", 2, COL_TEXT);
    char stat_hdr[96];
    snprintf(stat_hdr, sizeof(stat_hdr), "%u in last 7 days * %u active min * %u saved",
             (unsigned)wk_rides, (unsigned)wk_mins, (unsigned)w->history.count);
    draw_text(c, SUB_X + SUB_W - 24 - text_width(stat_hdr, 2), SUB_Y + 20, stat_hdr, 2, COL_BLUE_LIGHT);
    fill_rect(c, SUB_X + 24, SUB_Y + 52, SUB_W - 48, 1, COL_BORDER, 255);

    unsigned count = w->history.count;
    if (count == 0u) {
        draw_text_centered(c, SUB_X + SUB_W / 2, SUB_Y + 230, "No completed rides yet.", 3, COL_MUTED, 255);
        draw_text_centered(c, SUB_X + SUB_W / 2, SUB_Y + 276,
                           "Completed sessions (>= 5 sec) are saved locally on your SD card.",
                           2, COL_DIM, 255);
    } else {
        unsigned first = vm->history_scroll;
        if (count > SUB_VISIBLE && first > count - SUB_VISIBLE) first = count - SUB_VISIBLE;
        if (count <= SUB_VISIBLE) first = 0;
        unsigned last = first + SUB_VISIBLE;
        if (last > count) last = count;

        for (unsigned i = first; i < last; i++) {
            const RideHistoryItem *it = &w->history.items[i];
            int ry = SUB_LIST_Y0 + (int)(i - first) * SUB_ROW_DY;
            fill_round_rect(c, SUB_X + 24, ry, SUB_W - 48, SUB_ROW_H, 10, COL_INSET, 240);
            stroke_round_rect(c, SUB_X + 24, ry, SUB_W - 48, SUB_ROW_H, 10, 1, COL_BORDER, 255);

            char title[64];
            snprintf(title, sizeof(title), "%s%s",
                     it->mode == WORKOUT_MODE_INTERVALS ? "Intervals" : "Zone 2 Steady",
                     it->completed_naturally ? "" : " (Ended Early)");
            draw_text(c, SUB_X + 42, ry + 11, title, 2, COL_TEXT);

            char date_str[32], sub[96];
            format_epoch_short(it->timestamp_sec, date_str, sizeof(date_str));
            if (it->quests_completed > 0u) {
                snprintf(sub, sizeof(sub), "%s * %u %s", date_str, (unsigned)it->quests_completed,
                         it->quests_completed == 1u ? "side-quest" : "side-quests");
            } else {
                snprintf(sub, sizeof(sub), "%s", date_str);
            }
            draw_text(c, SUB_X + 42, ry + 34, sub, 2, COL_MUTED);

            char dur[24];
            workout_format_duration(it->active_sec, it->active_sec >= 3600u, dur, sizeof(dur));
            int dw = text_width(dur, 3);
            draw_text(c, SUB_X + SUB_W - 42 - dw, ry + 18, dur, 3, COL_GREEN_LIGHT);
        }

        fill_round_rect(c, SUB_CLEAR_X, SUB_BTN_Y, SUB_CLEAR_W, SUB_BTN_H, 10, COL_DANGER, 220);
        stroke_round_rect(c, SUB_CLEAR_X, SUB_BTN_Y, SUB_CLEAR_W, SUB_BTN_H, 10, 1, COL_RED, 255);
        draw_text_centered(c, SUB_CLEAR_X + SUB_CLEAR_W / 2, SUB_BTN_Y + 18,
                           w->clear_history_pending ? "PRESS AGAIN TO CLEAR" : "CLEAR HISTORY (Y)",
                           2, COL_TEXT, 255);
    }

    fill_round_rect(c, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H, 10, COL_GREEN, 255);
    stroke_round_rect(c, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H, 10, 1, COL_GREEN_HI, 255);
    draw_text_centered(c, SUB_BACK_X + SUB_BACK_W / 2, SUB_BTN_Y + 18, "BACK (B)", 2, COL_TEXT, 255);
}

static Rgb segment_color(PhaseType type) {
    switch (type) {
    case PHASE_WARMUP: return COL_SKY;
    case PHASE_ZONE2:
    case PHASE_SLOW: return COL_GREEN_HI;
    case PHASE_FAST: return COL_RED;
    case PHASE_COOLDOWN: return COL_TEAL;
    default: return COL_GREEN_HI;
    }
}

static void draw_progress_track(Canvas *c, const WorkoutState *w) {
    const int h = 18;
    fill_rect(c, 0, 0, c->w, h, COL_BLACK, 130);
    if (w->phase_count == 0u || w->total_planned_ms == 0ULL) return;
    int gap = w->phase_count > 28u ? 0 : 2;
    int usable = c->w - gap * (int)(w->phase_count - 1u);
    if (usable < 1) usable = c->w;
    uint64_t cum_ms = 0;
    int prev_end = 0;
    for (uint16_t i = 0; i < w->phase_count; i++) {
        cum_ms += w->phases[i].duration_ms;
        int x0 = prev_end + (i > 0 ? gap : 0);
        int x1 = (i + 1u == w->phase_count)
                     ? c->w
                     : (int)((cum_ms * (uint64_t)usable) / w->total_planned_ms) + gap * (int)i;
        if (x1 < x0 + 1) x1 = x0 + 1;
        if (x1 > c->w) x1 = c->w;
        int seg_w = x1 - x0;
        fill_rect(c, x0, 0, seg_w, h, COL_TEXT, 36);
        Rgb col = segment_color(w->phases[i].type);
        if (i < w->phase_index) {
            fill_rect(c, x0, 0, seg_w, h, col, 255);
        } else if (i == w->phase_index) {
            uint64_t dur = w->phases[i].duration_ms;
            uint64_t done = (dur > w->phase_remaining_ms) ? (dur - w->phase_remaining_ms) : 0ULL;
            int fill_w = (dur > 0ULL) ? (int)((done * (uint64_t)seg_w) / dur) : seg_w;
            if (fill_w > seg_w) fill_w = seg_w;
            if (fill_w > 0) fill_rect(c, x0, 0, fill_w, h, col, 255);
        }
        prev_end = x1;
    }
}

static void draw_tracker_button(Canvas *c, int x, int w, const char *label, Rgb bg, Rgb border, bool enabled) {
    fill_round_rect(c, x, TRK_BTN_Y, w, TRK_BTN_H, 12, bg, enabled ? 225 : 70);
    stroke_round_rect(c, x, TRK_BTN_Y, w, TRK_BTN_H, 12, 2, border, enabled ? 210 : 70);
    draw_text_centered(c, x + w / 2, TRK_BTN_Y + 24, label, 2, enabled ? COL_TEXT : COL_DIM, 255);
}

static void draw_tracker_screen(Canvas *c, const UiViewModel *vm) {
    const WorkoutState *w = vm->workout;
    const WorkoutPhase *phase = workout_current_phase(w);
    draw_progress_track(c, w);

    // Top HUD strip
    char stage_str[48];
    if (phase && w->settings.mode == WORKOUT_MODE_INTERVALS && workout_is_main_phase(phase->type)) {
        snprintf(stage_str, sizeof(stage_str), "SET %u / %u", (unsigned)phase->set_num, (unsigned)w->total_sets);
    } else {
        snprintf(stage_str, sizeof(stage_str), "STAGE %u / %u",
                 (unsigned)(w->phase_index + 1u), (unsigned)w->phase_count);
    }
    int sw = text_width(stage_str, 2) + 32;
    fill_round_rect(c, 32, 30, sw, 36, 18, COL_BLACK, 90);
    stroke_round_rect(c, 32, 30, sw, 36, 18, 1, COL_TEXT, 70);
    draw_text(c, 48, 40, stage_str, 2, COL_TEXT);

    if (w->session_events_enabled) {
        char qbuf[48];
        snprintf(qbuf, sizeof(qbuf), "SIDE-QUESTS: %u DONE", (unsigned)w->completed_event_count);
        int qw = text_width(qbuf, 2) + 32;
        int qx = (c->w - qw) / 2;
        fill_round_rect(c, qx, 30, qw, 36, 18, COL_BLACK, 90);
        stroke_round_rect(c, qx, 30, qw, 36, 18, 1, COL_TEXT, 70);
        draw_text(c, qx + 16, 40, qbuf, 2, COL_TEXT);
    }
    draw_battery(c, c->w - 32, 37, vm);

    // Total Active Time
    draw_text_centered(c, c->w / 2, 86, "TOTAL ACTIVE TIME", 2, COL_TEXT, 200);
    char total_str[24];
    workout_format_duration(w->total_active_ms / 1000ULL, true, total_str, sizeof(total_str));
    draw_text_centered(c, c->w / 2, 114, total_str, 5, COL_TEXT, 255);

    // Phase label + Giant Countdown
    char plabel[48];
    const char *base_label = phase ? workout_phase_label(phase->type) : "Complete";
    snprintf(plabel, sizeof(plabel), "%s%s", base_label, w->is_paused ? " (PAUSED)" : "");
    draw_text_centered(c, c->w / 2, 184, plabel, 3, COL_TEXT, 220);

    char ptime[24];
    uint64_t secs_left = (w->phase_remaining_ms + 999ULL) / 1000ULL;
    workout_format_duration(secs_left, false, ptime, sizeof(ptime));
    int pscale = strlen(ptime) <= 5 ? 14 : 11;
    int py = pscale == 14 ? 228 : 240;
    draw_text_centered(c, c->w / 2, py, ptime, pscale, COL_TEXT, 255);

    // Cue Pill
    const char *cue = w->is_paused
                          ? "Timer paused - press A or tap Resume when ready"
                          : (phase ? workout_phase_cue(phase->type) : "");
    int cue_w = text_width(cue, 2) + 52;
    if (cue_w > 1160) cue_w = 1160;
    if (cue_w < 460) cue_w = 460;
    int cue_x = (c->w - cue_w) / 2;
    fill_round_rect(c, cue_x, 386, cue_w, 54, 27, COL_BLACK, 92);
    stroke_round_rect(c, cue_x, 386, cue_w, 54, 27, 1, COL_TEXT, 75);
    draw_text_centered(c, c->w / 2, 405, cue, 2, COL_TEXT, 255);

    // Controls Bar
    draw_tracker_button(c, TRK_PAUSE_X, TRK_PAUSE_W,
                        w->is_paused ? "RESUME (A)" : "PAUSE (A)",
                        COL_BLACK, COL_TEXT, true);
    bool last_phase = (w->phase_index + 1u >= w->phase_count);
    draw_tracker_button(c, TRK_SKIP_X, TRK_SKIP_W,
                        last_phase ? "FINISH (R)" : "SKIP PHASE (R)",
                        COL_BLACK, COL_TEXT, true);
    bool can_evt = workout_can_manual_trigger_event(w);
    draw_tracker_button(c, TRK_EVT_X, TRK_EVT_W, "SIDE-QUEST (Y)",
                        COL_BLACK, can_evt ? COL_GREEN_LIGHT : COL_BORDER, can_evt);
    draw_tracker_button(c, TRK_MUTE_X, TRK_MUTE_W,
                        w->settings.sound_enabled ? "SOUND: ON (L)" : "SOUND: OFF (L)",
                        COL_BLACK, COL_TEXT, true);
    draw_tracker_button(c, TRK_END_X, TRK_END_W,
                        w->end_confirm_pending ? "CONFIRM END (B)" : "END RIDE (B)",
                        COL_DANGER, COL_RED, true);
}

static void draw_event_overlay(Canvas *c, const UiViewModel *vm) {
    const WorkoutState *w = vm->workout;
    // Subtle green pulse for the first 1800ms after opening (matches CSS eventPulse).
    Rgb backdrop = {12, 16, 23};
    uint8_t back_alpha = 236;
    if (vm->now_ms >= w->event_opened_ms && (vm->now_ms - w->event_opened_ms) < 1800ULL) {
        uint64_t cycle = (vm->now_ms - w->event_opened_ms) % 900ULL;
        float t = (cycle < 450ULL) ? ((float)cycle / 450.0f) : ((float)(900ULL - cycle) / 450.0f);
        backdrop.r = (uint8_t)(12.0f + 34.0f * t);
        backdrop.g = (uint8_t)(16.0f + 85.0f * t);
        backdrop.b = (uint8_t)(23.0f + 27.0f * t);
    }
    fill_rect(c, 0, 0, c->w, c->h - 60, backdrop, back_alpha);

    fill_round_rect(c, Q_CARD_X, Q_CARD_Y, Q_CARD_W, Q_CARD_H, 20, (Rgb){30, 36, 46}, 255);
    stroke_round_rect(c, Q_CARD_X, Q_CARD_Y, Q_CARD_W, Q_CARD_H, 20, 3, COL_GREEN_HI, 255);

    // Badge
    const char *badge = "SIDE-QUEST  *  BIKE TIMER PAUSED";
    int bw = text_width(badge, 2) + 40;
    fill_round_rect(c, c->w / 2 - bw / 2, Q_CARD_Y + 20, bw, 34, 17, COL_GREEN_HI, 48);
    draw_text_centered(c, c->w / 2, Q_CARD_Y + 29, badge, 2, COL_GREEN_LIGHT, 255);

    // Quest Text
    draw_text_wrapped(c, Q_CARD_X + 36, Q_CARD_Y + 72, Q_CARD_W - 72, 3, 32,
                      w->current_event_text, 3, COL_TEXT, true);
    draw_text_centered(c, c->w / 2, Q_CARD_Y + 178,
                       "Keep good form and protect your joints. Bike timer resumes when ready.",
                       2, COL_MUTED, 255);

    // Side-Quest Mini-Timer Box
    fill_round_rect(c, Q_TMR_X, Q_TMR_Y, Q_TMR_W, Q_TMR_H, 14, COL_INSET, 240);
    stroke_round_rect(c, Q_TMR_X, Q_TMR_Y, Q_TMR_W, Q_TMR_H, 14, 1, COL_BORDER, 255);
    draw_text(c, Q_TMR_X + 20, Q_TMR_Y + 14, "SIDE-QUEST TIMER", 2, COL_DIM);
    char hint[32];
    snprintf(hint, sizeof(hint), "%s: %us", w->quest_timer.detected ? "Detected" : "Preset",
             (unsigned)(w->quest_timer.default_ms / 1000u));
    draw_text(c, Q_TMR_X + Q_TMR_W - 20 - text_width(hint, 2), Q_TMR_Y + 14, hint, 2, COL_MUTED);

    char qtime[16];
    uint32_t qsecs = (w->quest_timer.remaining_ms + 999u) / 1000u;
    workout_format_duration(qsecs, false, qtime, sizeof(qtime));
    bool qdone = (w->quest_timer.remaining_ms == 0u);
    draw_text_centered(c, c->w / 2, Q_TMR_Y + 48, qtime, 6, qdone ? COL_GREEN_LIGHT : COL_TEXT, 255);

    const char *tbtn = w->quest_timer.is_running
                           ? "PAUSE TIMER (Y)"
                           : (qdone ? "RESTART TIMER (Y)" : "START TIMER (Y)");
    fill_round_rect(c, Q_TOGGLE_X, Q_TOGGLE_Y, Q_TOGGLE_W, Q_TOGGLE_H, 10, COL_BTN, 255);
    stroke_round_rect(c, Q_TOGGLE_X, Q_TOGGLE_Y, Q_TOGGLE_W, Q_TOGGLE_H, 10, 1, COL_SKY, 220);
    draw_text_centered(c, Q_TOGGLE_X + Q_TOGGLE_W / 2, Q_TOGGLE_Y + 15, tbtn, 2, COL_TEXT, 255);

    fill_round_rect(c, Q_RESET_X, Q_RESET_Y, Q_RESET_W, Q_RESET_H, 10, COL_BTN, 255);
    stroke_round_rect(c, Q_RESET_X, Q_RESET_Y, Q_RESET_W, Q_RESET_H, 10, 1, COL_BORDER, 255);
    draw_text_centered(c, Q_RESET_X + Q_RESET_W / 2, Q_RESET_Y + 15, "RESET (X)", 2, COL_TEXT, 255);

    static const uint32_t qpre[3] = {30, 45, 60};
    static const int qpx[3] = {Q_PRE30_X, Q_PRE45_X, Q_PRE60_X};
    static const char *const qpl[3] = {"30s", "45s", "60s"};
    for (int i = 0; i < 3; i++) {
        bool active = (w->quest_timer.default_ms == qpre[i] * 1000u);
        fill_round_rect(c, qpx[i], Q_PRE_Y, Q_PRE_W, Q_PRE_H, 8, active ? COL_GREEN : COL_BTN, 255);
        stroke_round_rect(c, qpx[i], Q_PRE_Y, Q_PRE_W, Q_PRE_H, 8, 1,
                          active ? COL_GREEN_HI : COL_BORDER, 255);
        draw_text_centered(c, qpx[i] + Q_PRE_W / 2, Q_PRE_Y + 14, qpl[i], 2, COL_TEXT, 255);
    }

    // Bottom actions
    fill_round_rect(c, Q_DONE_X, Q_ACT_Y, Q_DONE_W, Q_ACT_H, 12, COL_GREEN, 255);
    stroke_round_rect(c, Q_DONE_X, Q_ACT_Y, Q_DONE_W, Q_ACT_H, 12, 2, COL_GREEN_HI, 255);
    draw_text_centered(c, Q_DONE_X + Q_DONE_W / 2, Q_ACT_Y + 24, "DONE - RESUME (A)", 2, COL_TEXT, 255);

    fill_round_rect(c, Q_REROLL_X, Q_ACT_Y, Q_REROLL_W, Q_ACT_H, 12, COL_BTN, 255);
    stroke_round_rect(c, Q_REROLL_X, Q_ACT_Y, Q_REROLL_W, Q_ACT_H, 12, 1, COL_AMBER, 220);
    draw_text_centered(c, Q_REROLL_X + Q_REROLL_W / 2, Q_ACT_Y + 24, "REROLL (R)", 2, COL_TEXT, 255);

    fill_round_rect(c, Q_SKIP_X, Q_ACT_Y, Q_SKIP_W, Q_ACT_H, 12, COL_BTN, 255);
    stroke_round_rect(c, Q_SKIP_X, Q_ACT_Y, Q_SKIP_W, Q_ACT_H, 12, 1, COL_BORDER, 255);
    draw_text_centered(c, Q_SKIP_X + Q_SKIP_W / 2, Q_ACT_Y + 24, "SKIP (B)", 2, COL_TEXT, 255);
}

static void draw_summary_screen(Canvas *c, const UiViewModel *vm) {
    const WorkoutState *w = vm->workout;
    fill_round_rect(c, SUM_X, SUM_Y, SUM_W, SUM_H, 18, COL_CARD, 245);
    stroke_round_rect(c, SUM_X, SUM_Y, SUM_W, SUM_H, 18, 2, COL_GREEN_HI, 200);

    draw_text_centered(c, c->w / 2, SUM_Y + 22,
                       w->completed_naturally ? "RIDE COMPLETE!" : "RIDE SUMMARY", 3, COL_TEXT, 255);

    char tstr[24];
    workout_format_duration(w->total_active_ms / 1000ULL, true, tstr, sizeof(tstr));
    draw_text_centered(c, c->w / 2, SUM_Y + 64, tstr, 6, COL_GREEN_LIGHT, 255);
    draw_text_centered(c, c->w / 2, SUM_Y + 124, "TOTAL ACTIVE RIDE TIME", 2, COL_MUTED, 255);

    const char *mode_txt = w->settings.mode == WORKOUT_MODE_ZONE2 ? "Zone 2 Steady" : "Interval Ride";
    char meta[140];
    snprintf(meta, sizeof(meta), "%s %s", mode_txt,
             w->completed_naturally
                 ? "completed! Great work supporting your liver and knees."
                 : "ended early. Every minute of consistent movement counts!");
    draw_text_wrapped(c, SUM_X + 40, SUM_Y + 154, SUM_W - 80, 2, 24, meta, 2, COL_TEXT, true);

    uint32_t wk_rides = 0, wk_mins = 0;
    workout_weekly_stats(&w->history, vm->now_epoch_sec, &wk_rides, &wk_mins);
    char wk_buf[96];
    snprintf(wk_buf, sizeof(wk_buf), "Last 7 days: %u active min across %u %s",
             (unsigned)wk_mins, (unsigned)wk_rides, wk_rides == 1u ? "ride" : "rides");
    draw_text_centered(c, c->w / 2, SUM_Y + 210, wk_buf, 2, COL_BLUE_LIGHT, 255);

    if (w->session_events_enabled) {
        const int bx = SUM_X + 40, by = SUM_Y + 244, bw = SUM_W - 80, bh = 216;
        fill_round_rect(c, bx, by, bw, bh, 12, COL_INSET, 240);
        stroke_round_rect(c, bx, by, bw, bh, 12, 1, COL_BORDER, 255);
        char qtitle[48];
        snprintf(qtitle, sizeof(qtitle), "SIDE-QUESTS COMPLETED (%u)", (unsigned)w->completed_event_count);
        draw_text(c, bx + 18, by + 14, qtitle, 2, COL_GREEN_LIGHT);

        if (w->completed_event_count == 0u) {
            draw_text(c, bx + 18, by + 48, "None completed this session.", 2, COL_MUTED);
        } else {
            enum { SUM_VIS = 5 };
            unsigned count = w->completed_event_count;
            unsigned first = vm->summary_scroll;
            if (count > SUM_VIS && first > count - SUM_VIS) first = count - SUM_VIS;
            if (count <= SUM_VIS) first = 0;
            unsigned last = first + SUM_VIS;
            if (last > count) last = count;
            for (unsigned i = first; i < last; i++) {
                char row[144];
                snprintf(row, sizeof(row), "* %s", w->completed_events[i]);
                draw_text_clipped(c, bx + 18, by + 46 + (int)(i - first) * 32, row, 2, COL_TEXT, 255, bw - 36);
            }
        }
    }

    fill_round_rect(c, SUM_NEW_X, SUM_NEW_Y, SUM_NEW_W, SUM_NEW_H, 12, COL_GREEN, 255);
    stroke_round_rect(c, SUM_NEW_X, SUM_NEW_Y, SUM_NEW_W, SUM_NEW_H, 12, 2, COL_GREEN_HI, 255);
    draw_text_centered(c, SUM_NEW_X + SUM_NEW_W / 2, SUM_NEW_Y + 20, "NEW RIDE (A)", 3, COL_TEXT, 255);
}

static bool in_rect(int x, int y, int rx, int ry, int rw, int rh) {
    return x >= rx && x < rx + rw && y >= ry && y < ry + rh;
}

UiHit ui_hit_test(const UiViewModel *vm, int x, int y, unsigned *arg_out) {
    if (!vm || !vm->workout || x < 0 || y < 0 || x >= UI_WIDTH || y >= UI_HEIGHT) return UI_HIT_NONE;
    const WorkoutState *w = vm->workout;
    if (arg_out) *arg_out = 0;

    if (w->screen == SCREEN_SETUP) {
        if (in_rect(x, y, TAB_Z2_X, TAB_Y, TAB_W, TAB_H)) return UI_HIT_MODE_ZONE2;
        if (in_rect(x, y, TAB_INT_X, TAB_Y, TAB_W, TAB_H)) return UI_HIT_MODE_INTERVALS;
        static const UiHit preset_hits[4] = {
            UI_HIT_PRESET_30, UI_HIT_PRESET_45, UI_HIT_PRESET_60, UI_HIT_PRESET_90
        };
        for (int i = 0; i < 4; i++) {
            int px = PRESET_X0 + i * (PRESET_W + PRESET_GAP);
            if (in_rect(x, y, px, PRESET_Y, PRESET_W, PRESET_H)) return preset_hits[i];
        }
        for (unsigned row = 0; row < 5u; row++) {
            int ry = STEP_Y0 + (int)row * STEP_DY;
            if (in_rect(x, y, STEP_MINUS_X, ry + 5, STEP_BTN_W, 34)) {
                if (arg_out) *arg_out = row;
                return UI_HIT_STEP_MINUS;
            }
            if (in_rect(x, y, STEP_PLUS_X, ry + 5, STEP_BTN_W, 34)) {
                if (arg_out) *arg_out = row;
                return UI_HIT_STEP_PLUS;
            }
        }
        if (in_rect(x, y, START_X, START_Y, START_W, START_H)) return UI_HIT_START_RIDE;
        if (in_rect(x, y, RROW_X, RROW_Y0 + 0 * RROW_DY, RROW_W, RROW_H)) return UI_HIT_TOGGLE_EVENTS;
        if (in_rect(x, y, RROW_X, RROW_Y0 + 1 * RROW_DY, RROW_W, RROW_H)) return UI_HIT_CYCLE_FREQ;
        if (in_rect(x, y, RROW_X, RROW_Y0 + 2 * RROW_DY, RROW_W, RROW_H)) return UI_HIT_OPEN_EVENTS;
        if (in_rect(x, y, RROW_X, RROW_Y0 + 3 * RROW_DY, RROW_W, RROW_H)) return UI_HIT_TOGGLE_SOUND;
        if (in_rect(x, y, RROW_X, RROW_Y0 + 4 * RROW_DY, RROW_W, RROW_H)) return UI_HIT_OPEN_HISTORY;
        return UI_HIT_NONE;
    }
    if (w->screen == SCREEN_EVENTS) {
        if (in_rect(x, y, SUB_RELOAD_X, SUB_BTN_Y, SUB_RELOAD_W, SUB_BTN_H)) return UI_HIT_EVENTS_RELOAD;
        if (in_rect(x, y, SUB_RESET_X, SUB_BTN_Y, SUB_RESET_W, SUB_BTN_H)) return UI_HIT_EVENTS_RESET;
        if (in_rect(x, y, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H)) return UI_HIT_SUBVIEW_BACK;
        return UI_HIT_NONE;
    }
    if (w->screen == SCREEN_HISTORY) {
        if (w->history.count > 0u && in_rect(x, y, SUB_CLEAR_X, SUB_BTN_Y, SUB_CLEAR_W, SUB_BTN_H))
            return UI_HIT_HISTORY_CLEAR;
        if (in_rect(x, y, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H)) return UI_HIT_SUBVIEW_BACK;
        return UI_HIT_NONE;
    }
    if (w->screen == SCREEN_TRACKER) {
        if (w->is_event_active) {
            if (in_rect(x, y, Q_TOGGLE_X, Q_TOGGLE_Y, Q_TOGGLE_W, Q_TOGGLE_H)) return UI_HIT_QUEST_TIMER_TOGGLE;
            if (in_rect(x, y, Q_RESET_X, Q_RESET_Y, Q_RESET_W, Q_RESET_H)) return UI_HIT_QUEST_TIMER_RESET;
            if (in_rect(x, y, Q_PRE30_X, Q_PRE_Y, Q_PRE_W, Q_PRE_H)) return UI_HIT_QUEST_PRESET_30;
            if (in_rect(x, y, Q_PRE45_X, Q_PRE_Y, Q_PRE_W, Q_PRE_H)) return UI_HIT_QUEST_PRESET_45;
            if (in_rect(x, y, Q_PRE60_X, Q_PRE_Y, Q_PRE_W, Q_PRE_H)) return UI_HIT_QUEST_PRESET_60;
            if (in_rect(x, y, Q_DONE_X, Q_ACT_Y, Q_DONE_W, Q_ACT_H)) return UI_HIT_QUEST_DONE;
            if (in_rect(x, y, Q_REROLL_X, Q_ACT_Y, Q_REROLL_W, Q_ACT_H)) return UI_HIT_QUEST_REROLL;
            if (in_rect(x, y, Q_SKIP_X, Q_ACT_Y, Q_SKIP_W, Q_ACT_H)) return UI_HIT_QUEST_SKIP;
            return UI_HIT_NONE;
        }
        if (in_rect(x, y, TRK_PAUSE_X, TRK_BTN_Y, TRK_PAUSE_W, TRK_BTN_H)) return UI_HIT_TRACKER_PAUSE;
        if (in_rect(x, y, TRK_SKIP_X, TRK_BTN_Y, TRK_SKIP_W, TRK_BTN_H)) return UI_HIT_TRACKER_SKIP;
        if (workout_can_manual_trigger_event(w) && in_rect(x, y, TRK_EVT_X, TRK_BTN_Y, TRK_EVT_W, TRK_BTN_H))
            return UI_HIT_TRACKER_EVENT;
        if (in_rect(x, y, TRK_MUTE_X, TRK_BTN_Y, TRK_MUTE_W, TRK_BTN_H)) return UI_HIT_TRACKER_MUTE;
        if (in_rect(x, y, TRK_END_X, TRK_BTN_Y, TRK_END_W, TRK_BTN_H)) return UI_HIT_TRACKER_END;
        return UI_HIT_NONE;
    }
    if (w->screen == SCREEN_SUMMARY) {
        if (in_rect(x, y, SUM_NEW_X, SUM_NEW_Y, SUM_NEW_W, SUM_NEW_H)) return UI_HIT_SUMMARY_NEW_RIDE;
    }
    return UI_HIT_NONE;
}

void ui_render_to_buffer(uint32_t *fb, uint32_t width, uint32_t height, uint32_t stride_px,
                         const UiViewModel *vm, UiAnimator *anim) {
    if (!fb || !vm || !vm->workout || width == 0 || height == 0 || stride_px < width) return;
    Canvas c = {.fb = fb, .w = (int)width, .h = (int)height, .stride = (int)stride_px};
    Rgb bg = update_bg_color(anim, vm->workout, vm->now_ms);
    fill_rect(&c, 0, 0, c.w, c.h, bg, 255);

    WorkoutScreen scr = vm->workout->screen;
    if (scr != SCREEN_TRACKER) draw_header(&c, vm);

    if (scr == SCREEN_SETUP) {
        draw_setup_screen(&c, vm);
    } else if (scr == SCREEN_EVENTS) {
        draw_events_screen(&c, vm);
    } else if (scr == SCREEN_HISTORY) {
        draw_history_screen(&c, vm);
    } else if (scr == SCREEN_TRACKER) {
        draw_tracker_screen(&c, vm);
        if (vm->workout->is_event_active) draw_event_overlay(&c, vm);
    } else {
        draw_summary_screen(&c, vm);
    }
    draw_footer(&c, vm);
}

Result ui_init(UiContext *ui) {
    if (!ui) return MAKERESULT(Module_Libnx, LibnxError_IoError);
    memset(ui, 0, sizeof(*ui));
    Result rc = framebufferCreate(&ui->fb, nwindowGetDefault(), UI_WIDTH, UI_HEIGHT,
                                  PIXEL_FORMAT_RGBA_8888, 2);
    if (R_FAILED(rc)) return rc;
    rc = framebufferMakeLinear(&ui->fb);
    if (R_FAILED(rc)) {
        framebufferClose(&ui->fb);
        return rc;
    }
    ui->initialized = true;
    return 0;
}

void ui_exit(UiContext *ui) {
    if (!ui || !ui->initialized) return;
    framebufferClose(&ui->fb);
    ui->initialized = false;
}

void ui_draw(UiContext *ui, const UiViewModel *vm) {
    if (!ui || !ui->initialized || !vm || !vm->workout) return;
    u32 stride = 0;
    uint32_t *buf = (uint32_t *)framebufferBegin(&ui->fb, &stride);
    if (buf) {
        ui_render_to_buffer(buf, UI_WIDTH, UI_HEIGHT, stride / 4, vm, &ui->anim);
        framebufferEnd(&ui->fb);
    }
#ifdef WORKOUT_UI_TEST_HOOK
    workout_ui_test_record(vm, false);
#endif
}

void ui_draw_black(UiContext *ui) {
    if (!ui || !ui->initialized) return;
    u32 stride = 0;
    uint32_t *buf = (uint32_t *)framebufferBegin(&ui->fb, &stride);
    if (buf) {
        uint32_t stride_px = stride / 4;
        for (uint32_t y = 0; y < UI_HEIGHT; y++) {
            uint32_t *row = buf + y * stride_px;
            for (uint32_t x = 0; x < UI_WIDTH; x++) row[x] = 0xFF000000u;
        }
        framebufferEnd(&ui->fb);
    }
#ifdef WORKOUT_UI_TEST_HOOK
    workout_ui_test_record(NULL, true);
#endif
}
