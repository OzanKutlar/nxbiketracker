#include "ui.h"
#include "ui_font_aa.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#ifdef WORKOUT_UI_TEST_HOOK
extern void workout_ui_test_record(const UiViewModel *vm, bool is_black);
#endif

enum {
    // Setup screen layout (preserved for ui_hit_test & touch targets)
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
    TIP_X = 688, TIP_Y = 504, TIP_W = 540, TIP_H = 126,
    HEART_ROW_Y = 166, HEART_ROW_DY = 58, HEART_BAR_Y = 590, HEART_BAR_H = 54,

    // Sub-views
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

typedef UiSurface Canvas;
typedef UiRgb Rgb;

static const Rgb COL_BG_SETUP    = {22, 25, 30};
static const Rgb COL_BG_WARMUP   = {27, 73, 101};
static const Rgb COL_BG_ZONE2    = {27, 94, 32};
static const Rgb COL_BG_FAST     = {139, 30, 30};
static const Rgb COL_BG_COOLDOWN = {15, 92, 92};
static const Rgb COL_BG_PAUSED   = {54, 57, 63};

static const Rgb COL_HEADER      = {14, 17, 22};
static const Rgb COL_CARD_DARK   = {8, 10, 14};
static const Rgb COL_INSET       = {38, 43, 51};
static const Rgb COL_BTN         = {50, 56, 66};
static const Rgb COL_BORDER      = {92, 104, 120};
static const Rgb COL_WHITE       = {255, 255, 255};
static const Rgb COL_MUTED       = {188, 198, 210};
static const Rgb COL_DIM         = {144, 156, 172};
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

static float absf(float v) { return v < 0.0f ? -v : v; }

static float sqrtf_exact(float x) {
    if (x <= 0.0f) return 0.0f;
    uint32_t bits = 0;
    memcpy(&bits, &x, sizeof(bits));
    bits = (bits >> 1) + 0x1FC00000u;
    float y = 0.0f;
    memcpy(&y, &bits, sizeof(y));
    for (int i = 0; i < 4; i++) y = 0.5f * (y + x / y);
    return y;
}

static Rgb shade_rgb(Rgb c, float factor) {
    return (Rgb){
        (uint8_t)clampf((float)c.r * factor + 0.5f, 0.0f, 255.0f),
        (uint8_t)clampf((float)c.g * factor + 0.5f, 0.0f, 255.0f),
        (uint8_t)clampf((float)c.b * factor + 0.5f, 0.0f, 255.0f),
    };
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
    uint32_t r = (col.r * alpha + br * inv + 127u) / 255u;
    uint32_t g = (col.g * alpha + bg_c * inv + 127u) / 255u;
    uint32_t b = (col.b * alpha + bb * inv + 127u) / 255u;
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
    uint32_t *row = c->fb + y * c->stride;
    uint32_t inv = 255u - alpha;
    uint32_t cr = col.r * alpha + 127u;
    uint32_t cg = col.g * alpha + 127u;
    uint32_t cb = col.b * alpha + 127u;
    for (int x = x0; x < x1; x++) {
        uint32_t bg = row[x];
        uint32_t r = (cr + (bg & 0xFFu) * inv) / 255u;
        uint32_t g = (cg + ((bg >> 8) & 0xFFu) * inv) / 255u;
        uint32_t b = (cb + ((bg >> 16) & 0xFFu) * inv) / 255u;
        row[x] = r | (g << 8) | (b << 16) | 0xFF000000u;
    }
}

static void fill_rect(Canvas *c, int x, int y, int w, int h, Rgb col, uint8_t alpha) {
    int y0 = y < 0 ? 0 : y;
    int y1 = (y + h) > c->h ? c->h : (y + h);
    for (int row = y0; row < y1; row++) fill_span(c, x, x + w, row, col, alpha);
}

// Signed distance to a rounded box centered at (cx, cy) with inner half-extents (bx, by) and corner radius r.
static float sd_round_box(float px, float py, float cx, float cy, float bx, float by, float r) {
    float qx = absf(px - cx) - bx;
    float qy = absf(py - cy) - by;
    float ox = qx > 0.0f ? qx : 0.0f;
    float oy = qy > 0.0f ? qy : 0.0f;
    float inside = qx > qy ? qx : qy;
    if (inside > 0.0f) inside = 0.0f;
    return sqrtf_exact(ox * ox + oy * oy) + inside - r;
}

// Smooth sub-pixel anti-aliased rounded rectangle with fast interior span bypass.
static void fill_round_rect(Canvas *c, int x, int y, int w, int h, float r, Rgb col, uint8_t alpha) {
    if (w <= 0 || h <= 0 || alpha == 0) return;
    float max_r = 0.5f * (float)(w < h ? w : h);
    if (r < 0.0f) r = 0.0f;
    if (r > max_r) r = max_r;
    float cx = (float)x + 0.5f * (float)w;
    float cy = (float)y + 0.5f * (float)h;
    float bx = 0.5f * (float)w - r;
    float by = 0.5f * (float)h - r;
    int ri = (int)(r + 1.5f);

    int y0 = y < 0 ? 0 : y;
    int y1 = (y + h) > c->h ? c->h : (y + h);
    int x0 = x < 0 ? 0 : x;
    int x1 = (x + w) > c->w ? c->w : (x + w);
    int mid_y0 = y + ri;
    int mid_y1 = y + h - ri;

    for (int py = y0; py < y1; py++) {
        if (py >= mid_y0 && py < mid_y1) {
            fill_span(c, x0, x1, py, col, alpha);
            continue;
        }
        float fy = (float)py + 0.5f;
        int left_end = x + ri;
        int right_start = x + w - ri;
        if (left_end > right_start) left_end = right_start = x + w / 2;
        int lx0 = x0, lx1 = left_end < x1 ? left_end : x1;
        for (int px = lx0; px < lx1; px++) {
            float d = sd_round_box((float)px + 0.5f, fy, cx, cy, bx, by, r);
            float cov = clampf(0.5f - d, 0.0f, 1.0f);
            if (cov > 0.002f) blend_pixel(c, px, py, col, (uint8_t)(cov * (float)alpha + 0.5f));
        }
        if (left_end < right_start) {
            float d_mid = sd_round_box(cx, fy, cx, cy, bx, by, r);
            float cov_mid = clampf(0.5f - d_mid, 0.0f, 1.0f);
            if (cov_mid > 0.002f) {
                fill_span(c, left_end, right_start, py, col, (uint8_t)(cov_mid * (float)alpha + 0.5f));
            }
        }
        int rx0 = right_start > x0 ? right_start : x0;
        for (int px = rx0; px < x1; px++) {
            float d = sd_round_box((float)px + 0.5f, fy, cx, cy, bx, by, r);
            float cov = clampf(0.5f - d, 0.0f, 1.0f);
            if (cov > 0.002f) blend_pixel(c, px, py, col, (uint8_t)(cov * (float)alpha + 0.5f));
        }
    }
}

// Smooth sub-pixel anti-aliased rounded border sitting cleanly on the inside edge of the box.
static void stroke_round_rect(Canvas *c, int x, int y, int w, int h, float r, float thick,
                              Rgb col, uint8_t alpha) {
    if (w <= 0 || h <= 0 || thick <= 0.0f || alpha == 0) return;
    float max_r = 0.5f * (float)(w < h ? w : h);
    if (r < 0.0f) r = 0.0f;
    if (r > max_r) r = max_r;
    float cx = (float)x + 0.5f * (float)w;
    float cy = (float)y + 0.5f * (float)h;
    float bx = 0.5f * (float)w - r;
    float by = 0.5f * (float)h - r;
    float half_t = 0.5f * thick;
    int band = (int)(r + thick + 2.0f);
    int edge = (int)(thick + 2.0f);

    int y0 = (y - 1) < 0 ? 0 : (y - 1);
    int y1 = (y + h + 1) > c->h ? c->h : (y + h + 1);
    int x0 = (x - 1) < 0 ? 0 : (x - 1);
    int x1 = (x + w + 1) > c->w ? c->w : (x + w + 1);
    int mid_y0 = y + band;
    int mid_y1 = y + h - band;

    for (int py = y0; py < y1; py++) {
        float fy = (float)py + 0.5f;
        bool in_mid = (py >= mid_y0 && py < mid_y1);
        if (in_mid) {
            int l1 = (x + edge) < x1 ? (x + edge) : x1;
            for (int px = x0; px < l1; px++) {
                float d = sd_round_box((float)px + 0.5f, fy, cx, cy, bx, by, r);
                float dr = absf(d + half_t) - half_t;
                float cov = clampf(0.5f - dr, 0.0f, 1.0f);
                if (cov > 0.002f) blend_pixel(c, px, py, col, (uint8_t)(cov * (float)alpha + 0.5f));
            }
            int r0 = (x + w - edge) > x0 ? (x + w - edge) : x0;
            for (int px = r0; px < x1; px++) {
                float d = sd_round_box((float)px + 0.5f, fy, cx, cy, bx, by, r);
                float dr = absf(d + half_t) - half_t;
                float cov = clampf(0.5f - dr, 0.0f, 1.0f);
                if (cov > 0.002f) blend_pixel(c, px, py, col, (uint8_t)(cov * (float)alpha + 0.5f));
            }
            continue;
        }
        for (int px = x0; px < x1; px++) {
            float d = sd_round_box((float)px + 0.5f, fy, cx, cy, bx, by, r);
            float dr = absf(d + half_t) - half_t;
            float cov = clampf(0.5f - dr, 0.0f, 1.0f);
            if (cov > 0.002f) blend_pixel(c, px, py, col, (uint8_t)(cov * (float)alpha + 0.5f));
        }
    }
}

// Soft analytical SDF drop shadow around a rounded rectangle (skips card interior for speed).
static void draw_soft_shadow(Canvas *c, int x, int y, int w, int h, float r,
                             int spread, int dy_off, uint8_t max_alpha) {
    if (w <= 0 || h <= 0 || spread <= 0 || max_alpha == 0) return;
    float cx = (float)x + 0.5f * (float)w;
    float cy = (float)(y + dy_off) + 0.5f * (float)h;
    float bx = 0.5f * (float)w - r;
    float by = 0.5f * (float)h - r;
    float inv_s = 1.0f / (float)spread;

    int sx0 = (x - spread) < 0 ? 0 : (x - spread);
    int sx1 = (x + w + spread) > c->w ? c->w : (x + w + spread);
    int sy0 = (y + dy_off - spread) < 0 ? 0 : (y + dy_off - spread);
    int sy1 = (y + dy_off + h + spread) > c->h ? c->h : (y + dy_off + h + spread);

    int in_x0 = x + (int)r;
    int in_x1 = x + w - (int)r;
    int in_y0 = y + (int)r;
    int in_y1 = y + h - (int)r;

    for (int py = sy0; py < sy1; py++) {
        float fy = (float)py + 0.5f;
        bool skip_inner = (py >= in_y0 && py < in_y1 && in_x0 < in_x1);
        for (int px = sx0; px < sx1; px++) {
            if (skip_inner && px >= in_x0 && px < in_x1) {
                px = in_x1 - 1;
                continue;
            }
            float d = sd_round_box((float)px + 0.5f, fy, cx, cy, bx, by, r);
            if (d >= (float)spread) continue;
            float t = d <= 0.0f ? 1.0f : (1.0f - d * inv_s);
            uint8_t a = (uint8_t)((float)max_alpha * t * t + 0.5f);
            if (a > 1u) blend_pixel(c, px, py, COL_BLACK, a);
        }
    }
}

static void fill_circle_aa(Canvas *c, float cx, float cy, float r, Rgb col, uint8_t alpha) {
    if (r <= 0.0f || alpha == 0) return;
    int x0 = (int)(cx - r - 1.5f);
    int x1 = (int)(cx + r + 2.0f);
    int y0 = (int)(cy - r - 1.5f);
    int y1 = (int)(cy + r + 2.0f);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > c->w) x1 = c->w;
    if (y1 > c->h) y1 = c->h;
    for (int py = y0; py < y1; py++) {
        float dy = (float)py + 0.5f - cy;
        for (int px = x0; px < x1; px++) {
            float dx = (float)px + 0.5f - cx;
            float d = sqrtf_exact(dx * dx + dy * dy) - r;
            float cov = clampf(0.5f - d, 0.0f, 1.0f);
            if (cov > 0.002f) blend_pixel(c, px, py, col, (uint8_t)(cov * (float)alpha + 0.5f));
        }
    }
}

static void draw_bg_gradient(Canvas *c, Rgb base) {
    for (int y = 0; y < c->h; y++) {
        float t = (float)y / (float)(c->h - 1);
        float factor = 1.07f - 0.16f * t;
        fill_span(c, 0, c->w, y, shade_rgb(base, factor), 255);
    }
}

static void draw_glass_card(Canvas *c, int x, int y, int w, int h, float r) {
    draw_soft_shadow(c, x, y, w, h, r, 18, 8, 86);
    fill_round_rect(c, x, y, w, h, r, COL_CARD_DARK, 152);
    stroke_round_rect(c, x, y, w, h, r, 1.25f, COL_WHITE, 30);
}

static void draw_battery(Canvas *c, int right_x, int y, const UiViewModel *vm) {
    if (!vm || !vm->has_battery) return;
    enum { BODY_W = 42, BODY_H = 20, NUB_W = 4 };
    int bx = right_x - (BODY_W + NUB_W);
    uint8_t pct = vm->battery_pct > 100 ? 100 : vm->battery_pct;

    char pct_buf[8];
    snprintf(pct_buf, sizeof(pct_buf), "%u%%", (unsigned)pct);
    int tw = ui_font_measure(pct_buf, 18, UI_FONT_SEMIBOLD, false);
    ui_font_draw(c, bx - 10 - tw, y + 1, pct_buf, 18, UI_FONT_SEMIBOLD, COL_WHITE, 235, 0, false);

    Rgb fill = COL_GREEN_HI;
    if (vm->charging) fill = COL_SKY;
    else if (pct <= 10) fill = COL_RED;
    else if (pct <= 20) fill = COL_AMBER;

    fill_round_rect(c, bx, y, BODY_W, BODY_H, 5.0f, COL_INSET, 230);
    stroke_round_rect(c, bx, y, BODY_W, BODY_H, 5.0f, 1.5f, COL_MUTED, 220);
    fill_round_rect(c, bx + BODY_W, y + 5, NUB_W, 10, 2.0f, COL_MUTED, 220);

    int max_fw = BODY_W - 8;
    int fw = (max_fw * (int)pct + 50) / 100;
    if (pct > 0 && fw < 3) fw = 3;
    if (fw > 0) fill_round_rect(c, bx + 4, y + 4, fw, BODY_H - 8, 2.5f, fill, 240);
}

static int draw_button_hint(Canvas *c, int x, int y, const char *glyph, const char *label, Rgb badge_col) {
    int gw = ui_font_measure(glyph, 16, UI_FONT_BOLD, false);
    int pill_w = gw + 18;
    if (pill_w < 30) pill_w = 30;
    fill_round_rect(c, x, y, pill_w, 30, 15.0f, badge_col, 245);
    ui_font_draw_centered(c, x + pill_w / 2, y + 7, glyph, 16, UI_FONT_BOLD, COL_HEADER, 255, false);
    ui_font_draw(c, x + pill_w + 9, y + 6, label, 18, UI_FONT_SEMIBOLD, COL_MUTED, 245, 0, false);
    return x + pill_w + 9 + ui_font_measure(label, 18, UI_FONT_SEMIBOLD, false) + 22;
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
    fill_rect(c, 0, 0, c->w, 64, COL_HEADER, 235);
    fill_rect(c, 0, 63, c->w, 1, COL_WHITE, 22);
    ui_font_draw(c, 32, 16, "Zone 2 Bike Timer", 30, UI_FONT_BOLD, COL_WHITE, 255, 0, false);
    int title_w = ui_font_measure("Zone 2 Bike Timer", 30, UI_FONT_BOLD, false);

    char ver[32];
    snprintf(ver, sizeof(ver), "v%.20s", vm->version[0] ? vm->version : "1.0");
    int vw = ui_font_measure(ver, 16, UI_FONT_SEMIBOLD, false) + 20;
    int vx = 48 + title_w;
    fill_round_rect(c, vx, 18, vw, 28, 14.0f, COL_WHITE, 18);
    stroke_round_rect(c, vx, 18, vw, 28, 14.0f, 1.0f, COL_WHITE, 32);
    ui_font_draw_centered(c, vx + vw / 2, 24, ver, 16, UI_FONT_SEMIBOLD, COL_MUTED, 255, false);

    ui_font_draw(c, vx + vw + 16, 22, "Steady aerobic cardio for liver health & happy knees",
                 18, UI_FONT_REGULAR, COL_DIM, 235, 0, false);
    draw_battery(c, c->w - 32, 22, vm);
}

static void draw_footer(Canvas *c, const UiViewModel *vm) {
    const int y = 660;
    fill_rect(c, 0, y, c->w, c->h - y, COL_HEADER, 230);
    fill_rect(c, 0, y, c->w, 1, COL_WHITE, 22);
    const WorkoutState *w = vm->workout;
    int bx = 32;
    if (w->screen == SCREEN_SETUP) {
        bx = draw_button_hint(c, bx, y + 15, "A", "Select", COL_GREEN_HI);
        bx = draw_button_hint(c, bx, y + 15, "L/R", "Mode", COL_SKY);
        bx = draw_button_hint(c, bx, y + 15, "ZR", "Start Ride", COL_GREEN_LIGHT);
        (void)draw_button_hint(c, bx, y + 15, "+", "Exit", COL_MUTED);
        const char *hint = vm->status_toast[0] ? vm->status_toast : "D-Pad/Stick: Adjust  *  Touchscreen supported";
        int hw = ui_font_measure(hint, 17, UI_FONT_REGULAR, false);
        if (hw > 480) hw = 480;
        ui_font_draw(c, c->w - 32 - hw, y + 21, hint, 17, UI_FONT_REGULAR, COL_DIM, 235, 480, false);
    } else if (w->screen == SCREEN_HEARTBEAT) {
        bx = draw_button_hint(c, bx, y + 15, "A", "Test / Retry", COL_GREEN_HI);
        bx = draw_button_hint(c, bx, y + 15, "X", "Close-up", COL_SKY);
        (void)draw_button_hint(c, bx, y + 15, "B", "Back", COL_SKY);
        const char *hint = vm->status_toast[0] ? vm->status_toast : "Up/Down to select  *  Left/Right to change";
        ui_font_draw(c, 704, y + 21, hint, 17, UI_FONT_REGULAR, COL_MUTED, 255, 530, false);
    } else if (w->screen == SCREEN_EVENTS) {
        bx = draw_button_hint(c, bx, y + 15, "Y", "Reload File", COL_SKY);
        bx = draw_button_hint(c, bx, y + 15, "X", "Reset Defaults", COL_AMBER);
        bx = draw_button_hint(c, bx, y + 15, "B", "Back", COL_GREEN_HI);
        (void)draw_button_hint(c, bx, y + 15, "+", "Exit", COL_MUTED);
        const char *hint = vm->status_toast[0] ? vm->status_toast : "Up/Down: Scroll";
        int hw = ui_font_measure(hint, 17, UI_FONT_REGULAR, false);
        if (hw > 360) hw = 360;
        ui_font_draw(c, c->w - 32 - hw, y + 21, hint, 17, UI_FONT_REGULAR, COL_DIM, 235, 360, false);
    } else if (w->screen == SCREEN_HISTORY) {
        bx = draw_button_hint(c, bx, y + 15, "Y", w->clear_history_pending ? "Confirm Clear" : "Clear History", COL_RED);
        bx = draw_button_hint(c, bx, y + 15, "B", "Back", COL_GREEN_HI);
        (void)draw_button_hint(c, bx, y + 15, "+", "Exit", COL_MUTED);
        const char *hint = "Up/Down: Scroll saved rides";
        int hw = ui_font_measure(hint, 17, UI_FONT_REGULAR, false);
        ui_font_draw(c, c->w - 32 - hw, y + 21, hint, 17, UI_FONT_REGULAR, COL_DIM, 235, 0, false);
    } else if (w->screen == SCREEN_TRACKER && w->is_event_active) {
        bx = draw_button_hint(c, bx, y + 15, "A", "Done", COL_GREEN_HI);
        bx = draw_button_hint(c, bx, y + 15, "Y", "Timer", COL_SKY);
        bx = draw_button_hint(c, bx, y + 15, "X", "Reset", COL_MUTED);
        bx = draw_button_hint(c, bx, y + 15, "R", "Reroll", COL_AMBER);
        (void)draw_button_hint(c, bx, y + 15, "B", "Skip", COL_RED);
        const char *hint = "Left/Right: 30s / 45s / 60s";
        int hw = ui_font_measure(hint, 17, UI_FONT_REGULAR, false);
        ui_font_draw(c, c->w - 32 - hw, y + 21, hint, 17, UI_FONT_REGULAR, COL_DIM, 235, 0, false);
    } else if (w->screen == SCREEN_TRACKER) {
        bx = draw_button_hint(c, bx, y + 15, "A", w->is_paused ? "Resume" : "Pause", COL_GREEN_HI);
        bx = draw_button_hint(c, bx, y + 15, "R", "Skip", COL_SKY);
        if (workout_can_manual_trigger_event(w)) {
            bx = draw_button_hint(c, bx, y + 15, "Y", "Side-Quest", COL_AMBER);
        }
        bx = draw_button_hint(c, bx, y + 15, "L", w->settings.sound_enabled ? "Mute" : "Unmute", COL_MUTED);
        bx = draw_button_hint(c, bx, y + 15, "X", "Screen Off", COL_BLUE);
        (void)draw_button_hint(c, bx, y + 15, "B", "End", COL_RED);
    } else {
        bx = draw_button_hint(c, bx, y + 15, "A", "New Ride", COL_GREEN_HI);
        (void)draw_button_hint(c, bx, y + 15, "+", "Exit", COL_MUTED);
        const char *hint = vm->status_toast[0] ? vm->status_toast : "Up/Down: Scroll completed side-quests";
        int hw = ui_font_measure(hint, 17, UI_FONT_REGULAR, false);
        ui_font_draw(c, c->w - 32 - hw, y + 21, hint, 17, UI_FONT_REGULAR, COL_DIM, 235, 0, false);
    }
}

static void draw_stepper_row(Canvas *c, int y, const char *label, const char *val,
                             bool focused, bool disabled) {
    fill_round_rect(c, STEP_X, y, STEP_W, STEP_H, 10.0f, COL_WHITE, disabled ? 8 : (focused ? 24 : 14));
    stroke_round_rect(c, STEP_X, y, STEP_W, STEP_H, 10.0f, focused ? 2.0f : 1.0f,
                      focused ? COL_GREEN_LIGHT : COL_WHITE, disabled ? 16 : (focused ? 230 : 26));
    ui_font_draw(c, STEP_X + 16, y + 13, label, 18, UI_FONT_SEMIBOLD,
                 disabled ? COL_DIM : COL_WHITE, disabled ? 150 : 245, 340, false);

    Rgb btn_col = disabled ? COL_INSET : COL_BTN;
    Rgb fg = disabled ? COL_DIM : COL_WHITE;
    fill_round_rect(c, STEP_MINUS_X, y + 5, STEP_BTN_W, 34, 8.0f, btn_col, disabled ? 120 : 240);
    stroke_round_rect(c, STEP_MINUS_X, y + 5, STEP_BTN_W, 34, 8.0f, 1.0f, COL_WHITE, disabled ? 18 : 34);
    ui_font_draw_centered(c, STEP_MINUS_X + STEP_BTN_W / 2, y + 12, "-", 20, UI_FONT_BOLD, fg, 255, false);

    fill_round_rect(c, STEP_VAL_X, y + 5, STEP_VAL_W, 34, 8.0f, COL_BLACK, 110);
    stroke_round_rect(c, STEP_VAL_X, y + 5, STEP_VAL_W, 34, 8.0f, 1.0f, COL_WHITE, 22);
    ui_font_draw_centered(c, STEP_VAL_X + STEP_VAL_W / 2, y + 13, val, 18, UI_FONT_BOLD,
                          disabled ? COL_DIM : (focused ? COL_GREEN_LIGHT : COL_WHITE), 255, true);

    fill_round_rect(c, STEP_PLUS_X, y + 5, STEP_BTN_W, 34, 8.0f, btn_col, disabled ? 120 : 240);
    stroke_round_rect(c, STEP_PLUS_X, y + 5, STEP_BTN_W, 34, 8.0f, 1.0f, COL_WHITE, disabled ? 18 : 34);
    ui_font_draw_centered(c, STEP_PLUS_X + STEP_BTN_W / 2, y + 12, "+", 20, UI_FONT_BOLD, fg, 255, false);
}

static void draw_toggle_switch(Canvas *c, int rx_right, int cy, bool on, bool disabled) {
    const int w = 58, h = 30;
    int x = rx_right - w;
    int y = cy - h / 2;
    Rgb track = (on && !disabled) ? COL_GREEN_HI : COL_BTN;
    fill_round_rect(c, x, y, w, h, 15.0f, track, disabled ? 110 : 230);
    stroke_round_rect(c, x, y, w, h, 15.0f, 1.0f, COL_WHITE, disabled ? 20 : 48);
    float knob_x = on ? (float)(x + w - 15) : (float)(x + 15);
    fill_circle_aa(c, knob_x, (float)cy + 1.0f, 11.5f, COL_BLACK, 60);
    fill_circle_aa(c, knob_x, (float)cy, 11.0f, COL_WHITE, disabled ? 130 : 255);
}

static void draw_right_row(Canvas *c, int y, const char *title, const char *sub,
                           const char *pill, bool is_toggle, bool active, bool focused, bool disabled) {
    fill_round_rect(c, RROW_X, y, RROW_W, RROW_H, 12.0f, COL_WHITE, disabled ? 8 : (focused ? 24 : 14));
    stroke_round_rect(c, RROW_X, y, RROW_W, RROW_H, 12.0f, focused ? 2.0f : 1.0f,
                      focused ? COL_GREEN_LIGHT : COL_WHITE, disabled ? 16 : (focused ? 230 : 26));
    int text_max = is_toggle ? 420 : 345;
    if (sub && sub[0]) {
        ui_font_draw(c, RROW_X + 16, y + 9, title, 18, UI_FONT_SEMIBOLD,
                     disabled ? COL_DIM : COL_WHITE, disabled ? 150 : 255, text_max, false);
        ui_font_draw(c, RROW_X + 16, y + 31, sub, 15, UI_FONT_REGULAR, COL_MUTED,
                     disabled ? 110 : 200, text_max, false);
    } else {
        ui_font_draw(c, RROW_X + 16, y + 18, title, 18, UI_FONT_SEMIBOLD,
                     disabled ? COL_DIM : COL_WHITE, disabled ? 150 : 255, text_max, false);
    }
    if (is_toggle) {
        draw_toggle_switch(c, RROW_X + RROW_W - 18, y + RROW_H / 2, active, disabled);
    } else {
        const int pw = 148, ph = 34;
        int px = RROW_X + RROW_W - 14 - pw;
        int py = y + (RROW_H - ph) / 2;
        Rgb bg = (active && !disabled) ? COL_GREEN : COL_BTN;
        fill_round_rect(c, px, py, pw, ph, 17.0f, bg, disabled ? 100 : 240);
        stroke_round_rect(c, px, py, pw, ph, 17.0f, 1.0f,
                          (active && !disabled) ? COL_GREEN_HI : COL_WHITE, disabled ? 20 : 48);
        ui_font_draw_centered(c, px + pw / 2, py + 9, pill, 16, UI_FONT_SEMIBOLD,
                              disabled ? COL_DIM : COL_WHITE, 255, false);
    }
}

static void draw_setup_screen(Canvas *c, const UiViewModel *vm) {
    const WorkoutState *w = vm->workout;
    const WorkoutSettings *s = &w->settings;
    bool is_int = (s->mode == WORKOUT_MODE_INTERVALS);

    // Left glass card: Workout Configuration
    draw_glass_card(c, LEFT_X, LEFT_Y, LEFT_W, LEFT_H, 18.0f);

    // Mode segmented pill track
    fill_round_rect(c, TAB_Z2_X - 4, TAB_Y - 4, TAB_W * 2 + 20, TAB_H + 8, 12.0f, COL_WHITE, 16);
    bool mode_focus = (vm->setup_focus == SETUP_FOCUS_MODE);
    fill_round_rect(c, TAB_Z2_X, TAB_Y, TAB_W, TAB_H, 9.0f, !is_int ? COL_GREEN : COL_BLACK, !is_int ? 255 : 0);
    if (!is_int || mode_focus) {
        stroke_round_rect(c, TAB_Z2_X, TAB_Y, TAB_W, TAB_H, 9.0f, mode_focus ? 2.0f : 1.0f,
                          mode_focus ? COL_GREEN_LIGHT : COL_GREEN_HI, !is_int ? 220 : 120);
    }
    ui_font_draw_centered(c, TAB_Z2_X + TAB_W / 2, TAB_Y + 12, "Zone 2 Steady", 19, UI_FONT_SEMIBOLD,
                          !is_int ? COL_WHITE : COL_MUTED, 255, false);

    fill_round_rect(c, TAB_INT_X, TAB_Y, TAB_W, TAB_H, 9.0f, is_int ? COL_GREEN : COL_BLACK, is_int ? 255 : 0);
    if (is_int || mode_focus) {
        stroke_round_rect(c, TAB_INT_X, TAB_Y, TAB_W, TAB_H, 9.0f, mode_focus ? 2.0f : 1.0f,
                          mode_focus ? COL_GREEN_LIGHT : COL_GREEN_HI, is_int ? 220 : 120);
    }
    ui_font_draw_centered(c, TAB_INT_X + TAB_W / 2, TAB_Y + 12, "Intervals", 19, UI_FONT_SEMIBOLD,
                          is_int ? COL_WHITE : COL_MUTED, 255, false);

    // Preset buttons (30m, 45m, 60m, 90m)
    static const uint16_t presets[4] = {30, 45, 60, 90};
    static const char *const plabels[4] = {"30m", "45m", "60m", "90m"};
    bool pre_focus = (vm->setup_focus == SETUP_FOCUS_PRESETS);
    for (int i = 0; i < 4; i++) {
        int px = PRESET_X0 + i * (PRESET_W + PRESET_GAP);
        bool active = (s->main_min == presets[i]);
        fill_round_rect(c, px, PRESET_Y, PRESET_W, PRESET_H, 10.0f, active ? COL_GREEN : COL_BTN, 245);
        stroke_round_rect(c, px, PRESET_Y, PRESET_W, PRESET_H, 10.0f, (active || pre_focus) ? 2.0f : 1.0f,
                          pre_focus ? COL_GREEN_LIGHT : (active ? COL_GREEN_HI : COL_WHITE),
                          (active || pre_focus) ? 235 : 32);
        ui_font_draw_centered(c, px + PRESET_W / 2, PRESET_Y + 11, plabels[i], 19, UI_FONT_SEMIBOLD,
                              COL_WHITE, 255, false);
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

    // Live Ride Preview banner
    fill_round_rect(c, PREVIEW_X, PREVIEW_Y, PREVIEW_W, PREVIEW_H, 12.0f, COL_GREEN_HI, 38);
    stroke_round_rect(c, PREVIEW_X, PREVIEW_Y, PREVIEW_W, PREVIEW_H, 12.0f, 1.25f, COL_GREEN_LIGHT, 110);
    char preview[192];
    workout_format_preview(s, preview, sizeof(preview));
    ui_font_draw_wrapped(c, PREVIEW_X + 16, PREVIEW_Y + 18, PREVIEW_W - 32, 2, 26,
                         preview, 18, UI_FONT_SEMIBOLD, (Rgb){226, 243, 228}, 255, true);

    // START RIDE primary button with soft shadow
    bool start_focus = (vm->setup_focus == SETUP_FOCUS_START);
    draw_soft_shadow(c, START_X, START_Y, START_W, START_H, 14.0f, 12, 4, 80);
    fill_round_rect(c, START_X, START_Y, START_W, START_H, 14.0f, COL_GREEN, 255);
    stroke_round_rect(c, START_X, START_Y, START_W, START_H, 14.0f, start_focus ? 2.5f : 1.5f,
                      start_focus ? COL_WHITE : COL_GREEN_HI, start_focus ? 240 : 210);
    ui_font_draw_centered(c, START_X + START_W / 2, START_Y + 19, "START RIDE", 26, UI_FONT_BOLD,
                          COL_WHITE, 255, false);

    // Right glass card: Side-Quests, Audio, History & Knee Safety
    draw_glass_card(c, RIGHT_X, RIGHT_Y, RIGHT_W, RIGHT_H, 18.0f);
    ui_font_draw(c, RROW_X, 94, "RIDE OPTIONS", 16, UI_FONT_BOLD, COL_MUTED, 220, 0, false);

    draw_right_row(c, RROW_Y0 + 0 * RROW_DY, "Random Side-Quests", "Strength & stretch prompts",
                   "", true, s->events_enabled, vm->setup_focus == SETUP_FOCUS_EVENTS_TOGGLE, false);

    char freq_pill[24];
    snprintf(freq_pill, sizeof(freq_pill), "< %s >", workout_freq_label(s->event_freq));
    draw_right_row(c, RROW_Y0 + 1 * RROW_DY, "Event Frequency", workout_freq_window_text(s->event_freq),
                   freq_pill, false, s->events_enabled,
                   vm->setup_focus == SETUP_FOCUS_EVENT_FREQ, !s->events_enabled);

    char evt_title[48];
    snprintf(evt_title, sizeof(evt_title), "Customize Events (%u)", (unsigned)w->event_pool.count);
    draw_right_row(c, RROW_Y0 + 2 * RROW_DY, evt_title, "View list or reload events.txt",
                   "View >", false, false, vm->setup_focus == SETUP_FOCUS_EVENTS_VIEW, !s->events_enabled);

    draw_right_row(c, RROW_Y0 + 3 * RROW_DY, "Sound Effects", "Chimes & 5s countdown beeps",
                   "", true, s->sound_enabled, vm->setup_focus == SETUP_FOCUS_SOUND, false);

    uint32_t wk_rides = 0, wk_mins = 0;
    workout_weekly_stats(&w->history, vm->now_epoch_sec, &wk_rides, &wk_mins);
    char hist_sub[64];
    snprintf(hist_sub, sizeof(hist_sub), "%u saved * %u min last 7d", (unsigned)w->history.count, (unsigned)wk_mins);
    draw_right_row(c, RROW_Y0 + 4 * RROW_DY, "Recent Rides", hist_sub,
                   "Open >", false, wk_rides > 0, vm->setup_focus == SETUP_FOCUS_HISTORY_VIEW, false);

    draw_right_row(c, RROW_Y0 + 5 * RROW_DY, "Heartbeat", "Test Joy-Con IR and set your profile",
                   s->profile.enabled ? "On >" : "Open >", false, false,
                   vm->setup_focus == SETUP_FOCUS_HEARTBEAT, false);

    // Knee-Safe Check tip card
    fill_round_rect(c, TIP_X, TIP_Y, TIP_W, TIP_H, 12.0f, COL_BLUE, 34);
    stroke_round_rect(c, TIP_X, TIP_Y, TIP_W, TIP_H, 12.0f, 1.0f, COL_BLUE, 95);
    fill_round_rect(c, TIP_X + 2, TIP_Y + 6, 5, TIP_H - 12, 2.5f, COL_BLUE, 255);
    ui_font_draw(c, TIP_X + 22, TIP_Y + 16, "Knee-Safe Check", 19, UI_FONT_BOLD, COL_WHITE, 255, 0, false);
    ui_font_draw_wrapped(c, TIP_X + 22, TIP_Y + 46, TIP_W - 38, 3, 22,
                         "Keep a slight knee bend at the bottom of each stroke. Spin smoothly at 80-90 RPM with light to moderate resistance.",
                         17, UI_FONT_REGULAR, (Rgb){220, 233, 245}, 240, false);
}

static void draw_profile(Canvas *c, const UiViewModel *vm) {
    const PulseProfile *p = &vm->workout->settings.profile;
    draw_glass_card(c, LEFT_X, LEFT_Y, LEFT_W, LEFT_H, 18.0f);
    ui_font_draw(c, 54, 96, "Heartbeat", 32, UI_FONT_BOLD, COL_WHITE, 255, 0, false);
    ui_font_draw(c, 54, 136, "RIDE SETTINGS", 15, UI_FONT_BOLD, COL_MUTED, 255, 0, false);
    char age[16] = "--", kg[16] = "--";
    if (p->age) snprintf(age, sizeof(age), "%u", (unsigned)p->age);
    if (p->kg) snprintf(kg, sizeof(kg), "%u kg", (unsigned)p->kg);
    const char *labels[] = {"Check every minute", "Gender for calorie formula", "Age in years", "Weight"};
    const char *values[] = {p->enabled ? "On" : "Off",
        p->formula == FORMULA_MALE ? "Male" : p->formula == FORMULA_FEMALE ? "Female" : "--", age, kg};
    for (unsigned i = 0; i < PROFILE_ROWS; ++i)
        draw_stepper_row(c, HEART_ROW_Y + (int)i * HEART_ROW_DY, labels[i], values[i], vm->profile_focus == i, false);

    bool ready = calories_ready(p);
    const char *note = !ready ? "Select a formula and enter age and weight for calorie estimates. You can test the camera without a profile."
        : !p->enabled ? "Turn on minute checks to estimate calories during a ride. You can test the camera at any time."
        : "Ride checks start with the timer. Each valid reading is used for up to two active minutes.";
    ui_font_draw_wrapped(c, 56, 413, 560, 3, 24, note, 18, UI_FONT_REGULAR, COL_MUTED, 255, false);
    ui_font_draw(c, 56, 505, "Estimates only. Not for medical use.", 17, UI_FONT_SEMIBOLD, COL_AMBER, 255, 560, false);
    ui_font_draw(c, 56, 532, "Profile saves to the SD card when you leave.", 16, UI_FONT_REGULAR, COL_DIM, 255, 560, false);
    fill_round_rect(c, SUB_RELOAD_X, SUB_BTN_Y, SUB_RELOAD_W, SUB_BTN_H, 12, COL_GREEN, 255);
    ui_font_draw_centered(c, SUB_RELOAD_X + SUB_RELOAD_W / 2, SUB_BTN_Y + 16,
                          vm->camera && vm->camera->reading.status != HR_IDLE ? "Retry test (A)" : "Start test (A)",
                          19, UI_FONT_BOLD, COL_WHITE, 255, false);
    fill_round_rect(c, SUB_RESET_X, SUB_BTN_Y, SUB_RESET_W, SUB_BTN_H, 12, COL_BTN, 255);
    stroke_round_rect(c, SUB_RESET_X, SUB_BTN_Y, SUB_RESET_W, SUB_BTN_H, 12, 1.5f, COL_SKY, 185);
    ui_font_draw_centered(c, SUB_RESET_X + SUB_RESET_W / 2, SUB_BTN_Y + 16, "Close-up test (X)",
                          19, UI_FONT_BOLD, COL_WHITE, 255, false);
}

// The upper tail of a repositioning spike should not set the vertical
// scale for the whole chart. Use the 90th percentile of absolute changes.
static float trace_scale(const float *v, unsigned n, float level) {
    float sorted[4 * HR_HZ];
    if (!n || n > 4 * HR_HZ) return 1;
    for (unsigned i = 0; i < n; ++i) {
        float value = absf(v[i]);
        unsigned j = i;
        for (; j > 0 && sorted[j - 1] > value; --j) sorted[j] = sorted[j - 1];
        sorted[j] = value;
    }
    float scale = sorted[(n - 1) * 9 / 10] * 1.35f;
    float floor = level * 0.00015f + 0.000001f;
    return scale > floor ? scale : floor;
}

static void draw_ir_trace(Canvas *c, const HeartReading *h) {
    enum { X = 698, Y = 296, W = 520, H = 128, SAMPLES = HR_HZ * 4 };
    fill_round_rect(c, X, Y, W, H, 12, COL_BLACK, 112);
    for (int i = 1; i < 4; ++i) fill_rect(c, X + i * W / 4, Y + 6, 1, H - 12, COL_WHITE, 25);
    fill_rect(c, X + 8, Y + H / 2, W - 16, 1, COL_WHITE, 45);
    float wave[SAMPLES];
    unsigned n = heart_wave(h, wave, SAMPLES);
    if (n < 2) {
        if (h->samples) {
            const char *note = h->status == HR_WAIT ? "Waiting for usable light" :
                               h->status == HR_COLLECT ? "Collecting samples" : "No usable trace";
            ui_font_draw_centered(c, X + W / 2, Y + 28, note, 16, UI_FONT_SEMIBOLD, COL_MUTED, 255, false);
        }
        return;
    }
    float scale = trace_scale(wave, n, h->raw);
    float prev_x = 0, prev_y = 0;
    Rgb ink = h->status == HR_OK || h->status == HR_STEADY ? COL_TEAL : COL_SKY;
    for (unsigned i = 0; i < n; ++i) {
        float x = X + 8 + (float)(i + SAMPLES - n) * (W - 16) / (SAMPLES - 1);
        float y = Y + H / 2 - clampf(wave[i] / scale, -1, 1) * (H / 2 - 10);
        if (i) {
            int steps = (int)(absf(y - prev_y) + x - prev_x) + 1;
            for (int j = 1; j <= steps; ++j) {
                float t = (float)j / steps;
                fill_circle_aa(c, prev_x + (x - prev_x) * t, prev_y + (y - prev_y) * t, 1.35f, ink, 230);
            }
        }
        prev_x = x;
        prev_y = y;
    }
}

static void draw_light_map(Canvas *c, const IrCamera *cam) {
    if (!cam || !cam->reading.samples) return;
    char frames[32];
    snprintf(frames, sizeof(frames), "%u", cam->reading.samples);
    ui_font_draw_centered(c, 760, 158, frames, 26, UI_FONT_BOLD, COL_WHITE, 240, true);
    ui_font_draw_centered(c, 760, 191, "FRAMES", 14, UI_FONT_BOLD, COL_MUTED, 255, false);
    if (cam->mode != IR_IMAGE) return;
    fill_round_rect(c, 1096, 141, 110, 60, 6, COL_BLACK, 220);
    for (int i = 0; i < 50; ++i) {
        uint8_t v = cam->grid[i];
        Rgb color = v >= 250 ? COL_AMBER : (Rgb){v, v, v};
        fill_rect(c, 1101 + (i % 10) * 10, 146 + (i / 10) * 10, 9, 9, color, 255);
    }
    ui_font_draw_centered(c, 1151, 207, "IR LIGHT", 14, UI_FONT_BOLD, COL_MUTED, 255, false);
}

static const char *pulse_status(const IrCamera *cam, const HeartReading *h) {
    if (!cam || h->status == HR_OK || (!cam->running && h->status != HR_TIMEOUT))
        return heart_message(h->status);
    switch (cam->quality) {
    case IR_CLIPPED: return "Too bright - shift your fingertip";
    case IR_DARK: return "Too dark - check finger position";
    case IR_SLOW: return "Too few frames for a pulse";
    case IR_FLAT: return "No change in IR light";
    case IR_MOTION: return "Cover the window and hold still";
    default: return heart_message(h->status);
    }
}

static uint64_t scan_window_ms(const IrCamera *cam) {
    uint64_t setup = cam->started_ms - cam->session_ms;
    if (setup >= IR_SESSION_LIMIT_MS) return 1;
    uint64_t available = IR_SESSION_LIMIT_MS - setup;
    return available < HR_TIMEOUT_MS ? available : HR_TIMEOUT_MS;
}

static void draw_heartbeat_screen(Canvas *c, const UiViewModel *vm) {
    draw_profile(c, vm);
    draw_glass_card(c, RIGHT_X, RIGHT_Y, RIGHT_W, RIGHT_H, 18.0f);
    const IrCamera *cam = vm->camera;
    const HeartReading empty = {0};
    const HeartReading *h = cam ? &cam->reading : &empty;
    int cx = RIGHT_X + RIGHT_W / 2;
    char route[70] = "RIGHT JOY-CON  /  IR TEST";
    if (cam && cam->selected) {
        char controller[24] = "Handheld";
        if (cam->id != HidNpadIdType_Handheld)
            snprintf(controller, sizeof(controller), "Player %u", (unsigned)cam->id + 1u);
        const char *image = cam->exposure == IR_DIM ? "Image - dim" :
                            cam->exposure == IR_NEAR ? "Image - close" : "Image - normal";
        const char *mode = cam->mode == IR_IMAGE ? image :
                           cam->mode == IR_MOMENTS ? "Moments" : "Camera setup";
        snprintf(route, sizeof(route), "IR TEST  /  %s  /  %s", controller, mode);
    }
    ui_font_draw(c, 698, 102, route, 17, UI_FONT_BOLD, COL_SKY, 255, 515, false);
    char text[100] = "--";
    draw_light_map(c, cam);
    if (h->status == HR_OK) snprintf(text, sizeof(text), "%u", h->bpm);
    ui_font_draw_centered(c, cx, 130, text, 82, UI_FONT_BOLD, COL_WHITE, 255, true);
    ui_font_draw_centered(c, cx, 218, "ESTIMATED BPM", 15, UI_FONT_BOLD, COL_MUTED, 255, false);
    Rgb tone = h->status == HR_OK ? COL_GREEN_LIGHT :
               h->status == HR_WEAK || h->status >= HR_UNAVAILABLE ? COL_AMBER : COL_SKY;
    if (cam && cam->running && cam->quality >= IR_FLAT) tone = COL_AMBER;
    ui_font_draw_centered(c, cx, 252, pulse_status(cam, h), 19, UI_FONT_SEMIBOLD, tone, 255, false);
    draw_ir_trace(c, h);
    if (h->error) snprintf(text, sizeof(text), "IR error 0x%08X  *  %u frames", (unsigned)h->error, h->samples);
    else if (h->samples && cam) {
        char fps[20] = "-- fps";
        if (cam->fps) snprintf(fps, sizeof(fps), "%u fps", cam->fps);
        if (cam->mode == IR_IMAGE)
            snprintf(text, sizeof(text), "IR %.3f  *  %s  *  %u%% near white", (double)h->raw, fps, cam->clipped_pct);
        else snprintf(text, sizeof(text), "IR %.5f  *  %s  *  Filtered IR", (double)h->raw, fps);
    }
    else if (h->status == HR_IDLE) snprintf(text, sizeof(text), "Press A or tap Start test");
    else snprintf(text, sizeof(text), "0 frames  *  %s", cam && cam->running ? "Starting" : "Test stopped");
    ui_font_draw(c, 698, 438, text, 16, UI_FONT_SEMIBOLD, COL_MUTED, 255, 398, false);
    if (cam && cam->running && h->samples) {
        uint64_t elapsed = vm->now_ms >= cam->started_ms ? vm->now_ms - cam->started_ms : 0;
        uint64_t window = scan_window_ms(cam);
        if (elapsed > window) elapsed = window;
        snprintf(text, sizeof(text), "%us / %us", (unsigned)(elapsed / 1000), (unsigned)((window + 999) / 1000));
        ui_font_draw(c, 1126, 438, text, 16, UI_FONT_BOLD, COL_SKY, 255, 95, true);
        fill_rect(c, 698, 467, 520, 4, COL_INSET, 255);
        fill_rect(c, 698, 467, (int)(520 * elapsed / window), 4, COL_TEAL, 255);
    }
    const char *help = "Rest your thumb lightly over the dark window at the bottom of the right Joy-Con. If the line stays flat, try Close-up (X).";
    if (h->status == HR_OK)
        help = "The graph shows the last four seconds of filtered IR light. Press A or X to take another reading.";
    else if (h->status == HR_FIRMWARE)
        help = "Update the Joy-Con in System Settings, then retry the test.";
    else if (h->status == HR_NO_FRAMES || h->status == HR_STALLED || h->status == HR_ERROR)
        help = "Retry with A. If it fails again, note the controller and mode above, the frame count and any IR error code.";
    else if (h->status == HR_UNAVAILABLE || h->status == HR_DISCONNECTED)
        help = "Check Change Grip/Order or attach the right Joy-Con, then press A to retry.";
    else if (h->status == HR_UNSUPPORTED)
        help = "Try a right Joy-Con with an IR Motion Camera.";
    else if (cam && cam->mode == IR_IMAGE && (cam->running || h->status == HR_TIMEOUT)) {
        if (cam->quality == IR_CLIPPED || cam->quality == IR_FLAT)
            help = "Ease off the window and shift your thumb slightly. Amber blocks indicate very bright areas. Hold still once the level varies.";
        else if (cam->quality == IR_DARK)
            help = "Center the pad of your thumb over the window. Check that the light map changes when you lift it, then hold still.";
        else if (cam->quality == IR_SLOW)
            help = "The camera is updating too slowly. Press A to try the standard test.";
        else help = "Keep your thumb still with light contact. The graph shows four seconds of filtered IR changes. Only a steady pattern gives BPM.";
    }
    ui_font_draw_wrapped(c, 698, 489, 515, 3, 23, help, 17, UI_FONT_REGULAR, COL_WHITE, 245, false);
    ui_font_draw(c, 698, 595, "Test readings are discarded.", 16, UI_FONT_REGULAR, COL_DIM, 255, 285, false);
    fill_round_rect(c, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H, 12, COL_BTN, 255);
    ui_font_draw_centered(c, SUB_BACK_X + SUB_BACK_W / 2, SUB_BTN_Y + 16, "Back (B)", 19, UI_FONT_BOLD, COL_WHITE, 255, false);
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
    draw_glass_card(c, SUB_X, SUB_Y, SUB_W, SUB_H, 18.0f);

    char hdr[64];
    snprintf(hdr, sizeof(hdr), "Side-Quest Events (%u)", (unsigned)w->event_pool.count);
    ui_font_draw(c, SUB_X + 28, SUB_Y + 18, hdr, 24, UI_FONT_BOLD, COL_WHITE, 255, 0, false);
    const char *path_hint = "Edit sdmc:/switch/nxbiketracker/events.txt (one per line)";
    int pw = ui_font_measure(path_hint, 17, UI_FONT_REGULAR, false);
    ui_font_draw(c, SUB_X + SUB_W - 28 - pw, SUB_Y + 22, path_hint, 17, UI_FONT_REGULAR, COL_DIM, 235, 0, false);
    fill_rect(c, SUB_X + 24, SUB_Y + 54, SUB_W - 48, 1, COL_WHITE, 24);

    unsigned count = w->event_pool.count;
    unsigned first = vm->events_scroll;
    if (count > SUB_VISIBLE && first > count - SUB_VISIBLE) first = count - SUB_VISIBLE;
    if (count <= SUB_VISIBLE) first = 0;
    unsigned last = first + SUB_VISIBLE;
    if (last > count) last = count;

    for (unsigned i = first; i < last; i++) {
        int ry = SUB_LIST_Y0 + (int)(i - first) * SUB_ROW_DY;
        fill_round_rect(c, SUB_X + 24, ry, SUB_W - 48, SUB_ROW_H, 12.0f, COL_WHITE, 14);
        stroke_round_rect(c, SUB_X + 24, ry, SUB_W - 48, SUB_ROW_H, 12.0f, 1.0f, COL_WHITE, 26);
        char idx_str[12];
        snprintf(idx_str, sizeof(idx_str), "#%u", i + 1u);
        ui_font_draw(c, SUB_X + 44, ry + 20, idx_str, 19, UI_FONT_BOLD, COL_GREEN_LIGHT, 255, 0, false);
        ui_font_draw(c, SUB_X + 98, ry + 20, w->event_pool.items[i], 19, UI_FONT_REGULAR,
                     COL_WHITE, 245, SUB_W - 150, false);
    }

    fill_round_rect(c, SUB_RELOAD_X, SUB_BTN_Y, SUB_RELOAD_W, SUB_BTN_H, 12.0f, COL_BTN, 245);
    stroke_round_rect(c, SUB_RELOAD_X, SUB_BTN_Y, SUB_RELOAD_W, SUB_BTN_H, 12.0f, 1.5f, COL_SKY, 200);
    ui_font_draw_centered(c, SUB_RELOAD_X + SUB_RELOAD_W / 2, SUB_BTN_Y + 17, "Reload File (Y)",
                          18, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);

    fill_round_rect(c, SUB_RESET_X, SUB_BTN_Y, SUB_RESET_W, SUB_BTN_H, 12.0f, COL_BTN, 245);
    stroke_round_rect(c, SUB_RESET_X, SUB_BTN_Y, SUB_RESET_W, SUB_BTN_H, 12.0f, 1.5f, COL_AMBER, 200);
    ui_font_draw_centered(c, SUB_RESET_X + SUB_RESET_W / 2, SUB_BTN_Y + 17, "Reset Defaults (X)",
                          18, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);

    fill_round_rect(c, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H, 12.0f, COL_GREEN, 255);
    stroke_round_rect(c, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H, 12.0f, 1.5f, COL_GREEN_HI, 230);
    ui_font_draw_centered(c, SUB_BACK_X + SUB_BACK_W / 2, SUB_BTN_Y + 17, "Back (B)",
                          19, UI_FONT_BOLD, COL_WHITE, 255, false);
}

static void format_pulse_summary(const PulseSummary *s, char *out, size_t size) {
    if (!s->readings) {
        snprintf(out, size, "No valid pulse checks");
        return;
    }
    char energy[64] = "Calories unavailable";
    if (s->covered_sec || s->kcal_tenths) {
        char covered[24];
        workout_format_duration(s->covered_sec, false, covered, sizeof(covered));
        snprintf(energy, sizeof(energy), "Est. %u.%u kcal over %s",
                 (unsigned)(s->kcal_tenths / 10), (unsigned)(s->kcal_tenths % 10), covered);
    }
    snprintf(out, size, "%s  *  %u avg / %u peak BPM  *  %u %s", energy,
             (unsigned)s->mean_bpm, (unsigned)s->peak_bpm, (unsigned)s->readings,
             s->readings == 1 ? "check" : "checks");
}

static void draw_history_screen(Canvas *c, const UiViewModel *vm) {
    const WorkoutState *w = vm->workout;
    draw_glass_card(c, SUB_X, SUB_Y, SUB_W, SUB_H, 18.0f);

    uint32_t wk_rides = 0, wk_mins = 0;
    workout_weekly_stats(&w->history, vm->now_epoch_sec, &wk_rides, &wk_mins);
    ui_font_draw(c, SUB_X + 28, SUB_Y + 18, "Recent Rides", 24, UI_FONT_BOLD, COL_WHITE, 255, 0, false);
    char stat_hdr[96];
    snprintf(stat_hdr, sizeof(stat_hdr), "%u in last 7 days * %u active min * %u saved",
             (unsigned)wk_rides, (unsigned)wk_mins, (unsigned)w->history.count);
    int sw = ui_font_measure(stat_hdr, 18, UI_FONT_SEMIBOLD, false);
    ui_font_draw(c, SUB_X + SUB_W - 28 - sw, SUB_Y + 21, stat_hdr, 18, UI_FONT_SEMIBOLD, COL_BLUE_LIGHT, 255, 0, false);
    fill_rect(c, SUB_X + 24, SUB_Y + 54, SUB_W - 48, 1, COL_WHITE, 24);

    unsigned count = w->history.count;
    if (count == 0u) {
        ui_font_draw_centered(c, SUB_X + SUB_W / 2, SUB_Y + 228, "No completed rides yet.",
                              28, UI_FONT_SEMIBOLD, COL_MUTED, 255, false);
        ui_font_draw_centered(c, SUB_X + SUB_W / 2, SUB_Y + 274,
                              "Completed sessions (>= 5 sec) are saved locally on your SD card.",
                              18, UI_FONT_REGULAR, COL_DIM, 235, false);
    } else {
        unsigned first = vm->history_scroll;
        if (count > SUB_VISIBLE && first > count - SUB_VISIBLE) first = count - SUB_VISIBLE;
        if (count <= SUB_VISIBLE) first = 0;
        unsigned last = first + SUB_VISIBLE;
        if (last > count) last = count;

        for (unsigned i = first; i < last; i++) {
            const RideHistoryItem *it = &w->history.items[i];
            int ry = SUB_LIST_Y0 + (int)(i - first) * SUB_ROW_DY;
            fill_round_rect(c, SUB_X + 24, ry, SUB_W - 48, SUB_ROW_H, 12.0f, COL_WHITE, 14);
            stroke_round_rect(c, SUB_X + 24, ry, SUB_W - 48, SUB_ROW_H, 12.0f, 1.0f, COL_WHITE, 26);

            char title[64];
            snprintf(title, sizeof(title), "%s%s",
                     it->mode == WORKOUT_MODE_INTERVALS ? "Intervals" : "Zone 2 Steady",
                     it->completed_naturally ? "" : " (Ended Early)");
            ui_font_draw(c, SUB_X + 44, ry + 10, title, 19, UI_FONT_SEMIBOLD, COL_WHITE, 255, 0, false);

            char date_str[32], sub[96];
            format_epoch_short(it->timestamp_sec, date_str, sizeof(date_str));
            if (it->quests_completed > 0u) {
                snprintf(sub, sizeof(sub), "%s * %u %s", date_str, (unsigned)it->quests_completed,
                         it->quests_completed == 1u ? "side-quest" : "side-quests");
            } else {
                snprintf(sub, sizeof(sub), "%s", date_str);
            }
            ui_font_draw(c, SUB_X + 44, ry + 34, sub, 16, UI_FONT_REGULAR, COL_MUTED, 220, 0, false);

            if (it->pulse.readings) {
                char summary[140];
                format_pulse_summary(&it->pulse, summary, sizeof(summary));
                ui_font_draw(c, 426, ry + 21, summary, 16, UI_FONT_SEMIBOLD, COL_SKY, 255, 625, false);
            }
            char dur[24];
            workout_format_duration(it->active_sec, it->active_sec >= 3600u, dur, sizeof(dur));
            int dw = ui_font_measure(dur, 24, UI_FONT_BOLD, true);
            ui_font_draw(c, SUB_X + SUB_W - 44 - dw, ry + 18, dur, 24, UI_FONT_BOLD, COL_GREEN_LIGHT, 255, 0, true);
        }

        fill_round_rect(c, SUB_CLEAR_X, SUB_BTN_Y, SUB_CLEAR_W, SUB_BTN_H, 12.0f, COL_DANGER, 220);
        stroke_round_rect(c, SUB_CLEAR_X, SUB_BTN_Y, SUB_CLEAR_W, SUB_BTN_H, 12.0f, 1.5f, COL_RED, 230);
        ui_font_draw_centered(c, SUB_CLEAR_X + SUB_CLEAR_W / 2, SUB_BTN_Y + 17,
                              w->clear_history_pending ? "Press Again to Clear" : "Clear History (Y)",
                              18, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
    }

    fill_round_rect(c, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H, 12.0f, COL_GREEN, 255);
    stroke_round_rect(c, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H, 12.0f, 1.5f, COL_GREEN_HI, 230);
    ui_font_draw_centered(c, SUB_BACK_X + SUB_BACK_W / 2, SUB_BTN_Y + 17, "Back (B)",
                          19, UI_FONT_BOLD, COL_WHITE, 255, false);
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
    const int h = 14;
    fill_rect(c, 0, 0, c->w, h, COL_BLACK, 125);
    if (w->phase_count == 0u || w->total_planned_ms == 0ULL) return;
    int gap = w->phase_count > 28u ? 0 : 3;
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
        fill_round_rect(c, x0, 1, seg_w, h - 2, 4.0f, COL_WHITE, 36);
        Rgb col = segment_color(w->phases[i].type);
        if (i < w->phase_index) {
            fill_round_rect(c, x0, 1, seg_w, h - 2, 4.0f, col, 255);
        } else if (i == w->phase_index) {
            uint64_t dur = w->phases[i].duration_ms;
            uint64_t done = (dur > w->phase_remaining_ms) ? (dur - w->phase_remaining_ms) : 0ULL;
            int fill_w = (dur > 0ULL) ? (int)((done * (uint64_t)seg_w) / dur) : seg_w;
            if (fill_w > seg_w) fill_w = seg_w;
            if (fill_w > 0) fill_round_rect(c, x0, 1, fill_w, h - 2, 4.0f, col, 255);
        }
        prev_end = x1;
    }
}

static void draw_tracker_button(Canvas *c, int x, int w, const char *label,
                                Rgb bg, uint8_t bg_alpha, Rgb border, bool enabled) {
    if (enabled) draw_soft_shadow(c, x, TRK_BTN_Y, w, TRK_BTN_H, 14.0f, 10, 4, 55);
    fill_round_rect(c, x, TRK_BTN_Y, w, TRK_BTN_H, 14.0f, bg, enabled ? bg_alpha : 48);
    stroke_round_rect(c, x, TRK_BTN_Y, w, TRK_BTN_H, 14.0f, 1.5f, border, enabled ? 140 : 40);
    ui_font_draw_centered(c, x + w / 2, TRK_BTN_Y + 23, label, 18, UI_FONT_SEMIBOLD,
                          enabled ? COL_WHITE : COL_DIM, enabled ? 255 : 140, false);
}

static void draw_ride_pulse(Canvas *c, const UiViewModel *vm) {
    const WorkoutState *w = vm->workout;
    const RidePulse *p = &w->pulse;
    const IrCamera *cam = vm->camera;
    bool fresh = pulse_current(p, w->total_active_ms);
    char bpm[40] = "-- BPM", kcal[48] = "-- kcal", detail[72] = "Waiting for a reading";
    if (fresh) snprintf(bpm, sizeof(bpm), "%u BPM", (unsigned)p->bpm);
    else if (p->readings) snprintf(bpm, sizeof(bpm), "Stale reading");
    if (p->readings)
        snprintf(detail, sizeof(detail), "%u avg  *  %u peak BPM",
                 (unsigned)((p->bpm_sum + p->readings / 2) / p->readings), (unsigned)p->peak_bpm);
    ui_font_draw_centered(c, 220, 93, bpm, 32, UI_FONT_BOLD, COL_WHITE, 255, true);
    ui_font_draw_centered(c, 220, 135, detail, 17, UI_FONT_SEMIBOLD, COL_WHITE, 210, false);
    if (p->covered_ms) snprintf(kcal, sizeof(kcal), "%.1f kcal", p->kcal);
    const char *rate = "Estimate paused";
    if (!calories_ready(&w->settings.profile)) rate = "Complete profile for kcal";
    else if (fresh && p->kcal_per_min > 0 && !w->is_paused) {
        snprintf(detail, sizeof(detail), "Est. %.1f kcal/min", p->kcal_per_min);
        rate = detail;
    }
    ui_font_draw_centered(c, 1060, 93, kcal, 32, UI_FONT_BOLD, COL_WHITE, 255, true);
    ui_font_draw_centered(c, 1060, 135, rate, 17, UI_FONT_SEMIBOLD, COL_WHITE, 210, false);
    if (w->is_paused || !cam) return;
    bool reading = cam->running;
    char line[164];
    if (reading && !cam->reading.samples) {
        snprintf(line, sizeof(line), "%s  *  Skip (ZL)", heart_message(cam->reading.status));
    } else if (reading) {
        uint64_t elapsed = vm->now_ms >= cam->started_ms ? vm->now_ms - cam->started_ms : 0;
        uint64_t window = scan_window_ms(cam);
        unsigned left = elapsed < window ? (unsigned)((window - elapsed + 999) / 1000) : 0;
        snprintf(line, sizeof(line), "Right Joy-Con IR  *  %s  *  %us left  *  Skip (ZL)",
                 pulse_status(cam, &cam->reading), left);
    } else {
        unsigned next = p->next_ms > w->total_active_ms ? (unsigned)((p->next_ms - w->total_active_ms + 999) / 1000) : 0;
        snprintf(line, sizeof(line), "%s  *  Next check in %us  *  Check now (ZL)",
                 pulse_status(cam, &cam->reading), next);
    }
    fill_round_rect(c, 60, HEART_BAR_Y, 1160, HEART_BAR_H, 14, reading ? COL_HEADER : COL_BLACK, reading ? 230 : 85);
    ui_font_draw_centered(c, 640, HEART_BAR_Y + 17, line, 19, UI_FONT_SEMIBOLD, reading ? COL_SKY : COL_WHITE, 255, false);
}

static void draw_tracker_screen(Canvas *c, const UiViewModel *vm) {
    const WorkoutState *w = vm->workout;
    const WorkoutPhase *phase = workout_current_phase(w);
    draw_progress_track(c, w);

    // Top HUD strip with smooth pills
    char stage_str[48];
    if (phase && w->settings.mode == WORKOUT_MODE_INTERVALS && workout_is_main_phase(phase->type)) {
        snprintf(stage_str, sizeof(stage_str), "Set %u / %u", (unsigned)phase->set_num, (unsigned)w->total_sets);
    } else {
        snprintf(stage_str, sizeof(stage_str), "Stage %u / %u",
                 (unsigned)(w->phase_index + 1u), (unsigned)w->phase_count);
    }
    int sw = ui_font_measure(stage_str, 18, UI_FONT_SEMIBOLD, false) + 34;
    fill_round_rect(c, 32, 26, sw, 36, 18.0f, COL_BLACK, 88);
    stroke_round_rect(c, 32, 26, sw, 36, 18.0f, 1.0f, COL_WHITE, 55);
    ui_font_draw_centered(c, 32 + sw / 2, 35, stage_str, 18, UI_FONT_SEMIBOLD, COL_WHITE, 245, false);

    if (w->session_events_enabled) {
        char qbuf[48];
        snprintf(qbuf, sizeof(qbuf), "Side-Quests: %u done", (unsigned)w->completed_event_count);
        int qw = ui_font_measure(qbuf, 18, UI_FONT_SEMIBOLD, false) + 34;
        int qx = (c->w - qw) / 2;
        fill_round_rect(c, qx, 26, qw, 36, 18.0f, COL_BLACK, 88);
        stroke_round_rect(c, qx, 26, qw, 36, 18.0f, 1.0f, COL_WHITE, 55);
        ui_font_draw_centered(c, c->w / 2, 35, qbuf, 18, UI_FONT_SEMIBOLD, COL_WHITE, 245, false);
    }
    draw_battery(c, c->w - 32, 34, vm);

    if (w->settings.profile.enabled) draw_ride_pulse(c, vm);

    // Total Active Time
    ui_font_draw_centered(c, c->w / 2, 76, "TOTAL ACTIVE TIME", 19, UI_FONT_SEMIBOLD, COL_WHITE, 195, false);
    char total_str[24];
    workout_format_duration(w->total_active_ms / 1000ULL, true, total_str, sizeof(total_str));
    ui_font_draw_centered(c, c->w / 2, 104, total_str, 58, UI_FONT_BOLD, COL_WHITE, 255, true);

    // Phase label + Giant Silky-Smooth Countdown
    char plabel[48];
    const char *base_label = phase ? workout_phase_label(phase->type) : "Complete";
    snprintf(plabel, sizeof(plabel), "%s%s", base_label, w->is_paused ? " (Paused)" : "");
    ui_font_draw_centered(c, c->w / 2, 180, plabel, 28, UI_FONT_SEMIBOLD, COL_WHITE, 225, false);

    char ptime[24];
    uint64_t secs_left = (w->phase_remaining_ms + 999ULL) / 1000ULL;
    workout_format_duration(secs_left, false, ptime, sizeof(ptime));
    int psize = strlen(ptime) <= 5 ? 156 : 118;
    int py = psize == 156 ? 216 : 234;
    // Subtle drop shadow behind giant timer digits for crisp depth
    ui_font_draw_centered(c, c->w / 2, py + 4, ptime, psize, UI_FONT_BOLD, COL_BLACK, 60, true);
    ui_font_draw_centered(c, c->w / 2, py, ptime, psize, UI_FONT_BOLD, COL_WHITE, 255, true);

    // Full-Pill Cue Banner (matches CSS border-radius: 999px)
    const char *cue = w->is_paused
                          ? "Timer paused - press A or tap Resume when ready"
                          : (phase ? workout_phase_cue(phase->type) : "");
    int cue_w = ui_font_measure(cue, 20, UI_FONT_SEMIBOLD, false) + 56;
    if (cue_w > 1140) cue_w = 1140;
    if (cue_w < 440) cue_w = 440;
    int cue_x = (c->w - cue_w) / 2;
    fill_round_rect(c, cue_x, 404, cue_w, 54, 27.0f, COL_BLACK, 88);
    stroke_round_rect(c, cue_x, 404, cue_w, 54, 27.0f, 1.25f, COL_WHITE, 55);
    ui_font_draw_centered(c, c->w / 2, 421, cue, 20, UI_FONT_SEMIBOLD, COL_WHITE, 250, false);

    // Controls Bar
    draw_tracker_button(c, TRK_PAUSE_X, TRK_PAUSE_W,
                        w->is_paused ? "Resume (A)" : "Pause (A)",
                        COL_WHITE, 34, COL_WHITE, true);
    bool last_phase = (w->phase_index + 1u >= w->phase_count);
    draw_tracker_button(c, TRK_SKIP_X, TRK_SKIP_W,
                        last_phase ? "Finish Phase (R)" : "Skip Phase (R)",
                        COL_WHITE, 34, COL_WHITE, true);
    bool can_evt = workout_can_manual_trigger_event(w);
    draw_tracker_button(c, TRK_EVT_X, TRK_EVT_W, "Side-Quest (Y)",
                        COL_WHITE, 34, can_evt ? COL_GREEN_LIGHT : COL_BORDER, can_evt);
    draw_tracker_button(c, TRK_MUTE_X, TRK_MUTE_W,
                        w->settings.sound_enabled ? "Sound: On (L)" : "Sound: Off (L)",
                        COL_WHITE, 34, COL_WHITE, true);
    draw_tracker_button(c, TRK_END_X, TRK_END_W,
                        w->end_confirm_pending ? "Confirm End (B)" : "End Ride (B)",
                        COL_DANGER, 205, COL_RED, true);
}

static void draw_event_overlay(Canvas *c, const UiViewModel *vm) {
    const WorkoutState *w = vm->workout;
    Rgb backdrop = {12, 16, 23};
    uint8_t back_alpha = 232;
    if (vm->now_ms >= w->event_opened_ms && (vm->now_ms - w->event_opened_ms) < 1800ULL) {
        uint64_t cycle = (vm->now_ms - w->event_opened_ms) % 900ULL;
        float t = (cycle < 450ULL) ? ((float)cycle / 450.0f) : ((float)(900ULL - cycle) / 450.0f);
        backdrop.r = (uint8_t)(12.0f + 34.0f * t);
        backdrop.g = (uint8_t)(16.0f + 85.0f * t);
        backdrop.b = (uint8_t)(23.0f + 27.0f * t);
    }
    fill_rect(c, 0, 0, c->w, c->h - 60, backdrop, back_alpha);

    draw_soft_shadow(c, Q_CARD_X, Q_CARD_Y, Q_CARD_W, Q_CARD_H, 24.0f, 28, 12, 145);
    fill_round_rect(c, Q_CARD_X, Q_CARD_Y, Q_CARD_W, Q_CARD_H, 24.0f, (Rgb){30, 36, 46}, 255);
    stroke_round_rect(c, Q_CARD_X, Q_CARD_Y, Q_CARD_W, Q_CARD_H, 24.0f, 2.5f, COL_GREEN_HI, 245);

    // Full-pill badge
    const char *badge = "SIDE-QUEST * BIKE TIMER PAUSED";
    int bw = ui_font_measure(badge, 16, UI_FONT_BOLD, false) + 42;
    fill_round_rect(c, c->w / 2 - bw / 2, Q_CARD_Y + 22, bw, 34, 17.0f, COL_GREEN_HI, 48);
    ui_font_draw_centered(c, c->w / 2, Q_CARD_Y + 31, badge, 16, UI_FONT_BOLD, COL_GREEN_LIGHT, 255, false);

    // Quest Title
    ui_font_draw_wrapped(c, Q_CARD_X + 44, Q_CARD_Y + 72, Q_CARD_W - 88, 3, 36,
                         w->current_event_text, 30, UI_FONT_BOLD, COL_WHITE, 255, true);
    ui_font_draw_centered(c, c->w / 2, Q_CARD_Y + 180,
                          "Keep good form and protect your joints. Bike timer resumes when ready.",
                          18, UI_FONT_REGULAR, COL_MUTED, 235, false);

    // Side-Quest Mini-Timer Box
    fill_round_rect(c, Q_TMR_X, Q_TMR_Y, Q_TMR_W, Q_TMR_H, 16.0f, COL_WHITE, 14);
    stroke_round_rect(c, Q_TMR_X, Q_TMR_Y, Q_TMR_W, Q_TMR_H, 16.0f, 1.0f, COL_WHITE, 30);
    ui_font_draw(c, Q_TMR_X + 20, Q_TMR_Y + 15, "SIDE-QUEST TIMER", 15, UI_FONT_BOLD, COL_DIM, 230, 0, false);
    char hint[32];
    snprintf(hint, sizeof(hint), "%s: %us", w->quest_timer.detected ? "Detected" : "Preset",
             (unsigned)(w->quest_timer.default_ms / 1000u));
    int hw = ui_font_measure(hint, 15, UI_FONT_SEMIBOLD, false);
    ui_font_draw(c, Q_TMR_X + Q_TMR_W - 20 - hw, Q_TMR_Y + 15, hint, 15, UI_FONT_SEMIBOLD, COL_MUTED, 235, 0, false);

    char qtime[16];
    uint32_t qsecs = (w->quest_timer.remaining_ms + 999u) / 1000u;
    workout_format_duration(qsecs, false, qtime, sizeof(qtime));
    bool qdone = (w->quest_timer.remaining_ms == 0u);
    ui_font_draw_centered(c, c->w / 2, Q_TMR_Y + 46, qtime, 62, UI_FONT_BOLD,
                          qdone ? COL_GREEN_LIGHT : COL_WHITE, 255, true);

    const char *tbtn = w->quest_timer.is_running
                           ? "Pause Timer (Y)"
                           : (qdone ? "Restart Timer (Y)" : "Start Timer (Y)");
    fill_round_rect(c, Q_TOGGLE_X, Q_TOGGLE_Y, Q_TOGGLE_W, Q_TOGGLE_H, 11.0f, COL_BTN, 245);
    stroke_round_rect(c, Q_TOGGLE_X, Q_TOGGLE_Y, Q_TOGGLE_W, Q_TOGGLE_H, 11.0f, 1.5f, COL_SKY, 210);
    ui_font_draw_centered(c, Q_TOGGLE_X + Q_TOGGLE_W / 2, Q_TOGGLE_Y + 14, tbtn,
                          18, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);

    fill_round_rect(c, Q_RESET_X, Q_RESET_Y, Q_RESET_W, Q_RESET_H, 11.0f, COL_BTN, 245);
    stroke_round_rect(c, Q_RESET_X, Q_RESET_Y, Q_RESET_W, Q_RESET_H, 11.0f, 1.0f, COL_WHITE, 42);
    ui_font_draw_centered(c, Q_RESET_X + Q_RESET_W / 2, Q_RESET_Y + 14, "Reset (X)",
                          18, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);

    static const uint32_t qpre[3] = {30, 45, 60};
    static const int qpx[3] = {Q_PRE30_X, Q_PRE45_X, Q_PRE60_X};
    static const char *const qpl[3] = {"30s", "45s", "60s"};
    for (int i = 0; i < 3; i++) {
        bool active = (w->quest_timer.default_ms == qpre[i] * 1000u);
        fill_round_rect(c, qpx[i], Q_PRE_Y, Q_PRE_W, Q_PRE_H, 10.0f, active ? COL_GREEN : COL_BTN, 245);
        stroke_round_rect(c, qpx[i], Q_PRE_Y, Q_PRE_W, Q_PRE_H, 10.0f, active ? 1.5f : 1.0f,
                          active ? COL_GREEN_HI : COL_WHITE, active ? 230 : 34);
        ui_font_draw_centered(c, qpx[i] + Q_PRE_W / 2, Q_PRE_Y + 13, qpl[i],
                              18, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
    }

    // Bottom actions
    draw_soft_shadow(c, Q_DONE_X, Q_ACT_Y, Q_DONE_W, Q_ACT_H, 14.0f, 12, 4, 75);
    fill_round_rect(c, Q_DONE_X, Q_ACT_Y, Q_DONE_W, Q_ACT_H, 14.0f, COL_GREEN, 255);
    stroke_round_rect(c, Q_DONE_X, Q_ACT_Y, Q_DONE_W, Q_ACT_H, 14.0f, 1.5f, COL_GREEN_HI, 240);
    ui_font_draw_centered(c, Q_DONE_X + Q_DONE_W / 2, Q_ACT_Y + 21, "DONE - RESUME (A)",
                          21, UI_FONT_BOLD, COL_WHITE, 255, false);

    fill_round_rect(c, Q_REROLL_X, Q_ACT_Y, Q_REROLL_W, Q_ACT_H, 14.0f, COL_BTN, 245);
    stroke_round_rect(c, Q_REROLL_X, Q_ACT_Y, Q_REROLL_W, Q_ACT_H, 14.0f, 1.5f, COL_AMBER, 210);
    ui_font_draw_centered(c, Q_REROLL_X + Q_REROLL_W / 2, Q_ACT_Y + 22, "Reroll (R)",
                          19, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);

    fill_round_rect(c, Q_SKIP_X, Q_ACT_Y, Q_SKIP_W, Q_ACT_H, 14.0f, COL_BTN, 245);
    stroke_round_rect(c, Q_SKIP_X, Q_ACT_Y, Q_SKIP_W, Q_ACT_H, 14.0f, 1.0f, COL_WHITE, 45);
    ui_font_draw_centered(c, Q_SKIP_X + Q_SKIP_W / 2, Q_ACT_Y + 22, "Skip (B)",
                          19, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
}

static void draw_summary_screen(Canvas *c, const UiViewModel *vm) {
    const WorkoutState *w = vm->workout;
    draw_glass_card(c, SUM_X, SUM_Y, SUM_W, SUM_H, 20.0f);
    stroke_round_rect(c, SUM_X, SUM_Y, SUM_W, SUM_H, 20.0f, 1.5f, COL_GREEN_HI, 120);

    ui_font_draw_centered(c, c->w / 2, SUM_Y + 20,
                          w->completed_naturally ? "Ride Complete!" : "Ride Summary",
                          32, UI_FONT_BOLD, COL_WHITE, 255, false);

    char tstr[24];
    workout_format_duration(w->total_active_ms / 1000ULL, true, tstr, sizeof(tstr));
    ui_font_draw_centered(c, c->w / 2, SUM_Y + 62, tstr, 64, UI_FONT_BOLD, COL_GREEN_LIGHT, 255, true);
    ui_font_draw_centered(c, c->w / 2, SUM_Y + 128, "TOTAL ACTIVE RIDE TIME",
                          16, UI_FONT_SEMIBOLD, COL_MUTED, 225, false);

    const char *mode_txt = w->settings.mode == WORKOUT_MODE_ZONE2 ? "Zone 2 Steady" : "Interval Ride";
    char meta[140];
    snprintf(meta, sizeof(meta), "%s %s", mode_txt,
             w->completed_naturally
                 ? "completed! Great work supporting your liver and knees."
                 : "ended early. Every minute of consistent movement counts!");
    if (w->settings.profile.enabled) {
        PulseSummary summary = pulse_summary(&w->pulse);
        format_pulse_summary(&summary, meta, sizeof(meta));
    }
    ui_font_draw_wrapped(c, SUM_X + 44, SUM_Y + 156, SUM_W - 88, 2, 24, meta,
                         18, UI_FONT_REGULAR, COL_WHITE, 240, true);

    uint32_t wk_rides = 0, wk_mins = 0;
    workout_weekly_stats(&w->history, vm->now_epoch_sec, &wk_rides, &wk_mins);
    char wk_buf[96];
    snprintf(wk_buf, sizeof(wk_buf), "Last 7 days: %u active min across %u %s",
             (unsigned)wk_mins, (unsigned)wk_rides, wk_rides == 1u ? "ride" : "rides");
    ui_font_draw_centered(c, c->w / 2, SUM_Y + 208, wk_buf, 18, UI_FONT_SEMIBOLD, COL_BLUE_LIGHT, 255, false);

    if (w->session_events_enabled) {
        const int bx = SUM_X + 40, by = SUM_Y + 242, bw = SUM_W - 80, bh = 218;
        fill_round_rect(c, bx, by, bw, bh, 14.0f, COL_WHITE, 14);
        stroke_round_rect(c, bx, by, bw, bh, 14.0f, 1.0f, COL_WHITE, 28);
        char qtitle[48];
        snprintf(qtitle, sizeof(qtitle), "Side-Quests Completed (%u)", (unsigned)w->completed_event_count);
        ui_font_draw(c, bx + 18, by + 14, qtitle, 18, UI_FONT_BOLD, COL_GREEN_LIGHT, 255, 0, false);

        if (w->completed_event_count == 0u) {
            ui_font_draw(c, bx + 18, by + 48, "None completed this session.",
                         18, UI_FONT_REGULAR, COL_MUTED, 220, 0, false);
        } else {
            enum { SUM_VIS = 5 };
            unsigned count = w->completed_event_count;
            unsigned first = vm->summary_scroll;
            if (count > SUM_VIS && first > count - SUM_VIS) first = count - SUM_VIS;
            if (count <= SUM_VIS) first = 0;
            unsigned last = first + SUM_VIS;
            if (last > count) last = count;
            for (unsigned i = first; i < last; i++) {
                int ry = by + 48 + (int)(i - first) * 32;
                fill_circle_aa(c, (float)(bx + 24), (float)(ry + 9), 3.5f, COL_GREEN_LIGHT, 255);
                ui_font_draw(c, bx + 38, ry, w->completed_events[i], 18, UI_FONT_REGULAR,
                             COL_WHITE, 240, bw - 54, false);
            }
        }
    }

    draw_soft_shadow(c, SUM_NEW_X, SUM_NEW_Y, SUM_NEW_W, SUM_NEW_H, 14.0f, 12, 4, 80);
    fill_round_rect(c, SUM_NEW_X, SUM_NEW_Y, SUM_NEW_W, SUM_NEW_H, 14.0f, COL_GREEN, 255);
    stroke_round_rect(c, SUM_NEW_X, SUM_NEW_Y, SUM_NEW_W, SUM_NEW_H, 14.0f, 1.5f, COL_GREEN_HI, 235);
    ui_font_draw_centered(c, SUM_NEW_X + SUM_NEW_W / 2, SUM_NEW_Y + 19, "NEW RIDE (A)",
                          25, UI_FONT_BOLD, COL_WHITE, 255, false);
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
        if (in_rect(x, y, RROW_X, RROW_Y0 + 5 * RROW_DY, RROW_W, RROW_H)) return UI_HIT_HEARTBEAT;
        return UI_HIT_NONE;
    }
    if (w->screen == SCREEN_HEARTBEAT) {
        if (in_rect(x, y, SUB_RELOAD_X, SUB_BTN_Y, SUB_RELOAD_W, SUB_BTN_H)) return UI_HIT_TEST_PULSE;
        if (in_rect(x, y, SUB_RESET_X, SUB_BTN_Y, SUB_RESET_W, SUB_BTN_H)) return UI_HIT_CLOSEUP;
        if (in_rect(x, y, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H)) return UI_HIT_SUBVIEW_BACK;
        for (unsigned row = 0; row < PROFILE_ROWS; ++row) {
            int ry = HEART_ROW_Y + (int)row * HEART_ROW_DY;
            if (in_rect(x, y, STEP_MINUS_X, ry, STEP_BTN_W, STEP_H) ||
                in_rect(x, y, STEP_PLUS_X, ry, STEP_BTN_W, STEP_H)) {
                if (arg_out) *arg_out = row;
                return x >= STEP_PLUS_X ? UI_HIT_PROFILE_PLUS : UI_HIT_PROFILE_MINUS;
            }
        }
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
        if (w->settings.profile.enabled && !w->is_paused && in_rect(x, y, 60, HEART_BAR_Y, 1160, HEART_BAR_H))
            return UI_HIT_RIDE_PULSE;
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
    draw_bg_gradient(&c, bg);

    WorkoutScreen scr = vm->workout->screen;
    if (scr != SCREEN_TRACKER) draw_header(&c, vm);

    if (scr == SCREEN_SETUP) {
        draw_setup_screen(&c, vm);
    } else if (scr == SCREEN_HEARTBEAT) {
        draw_heartbeat_screen(&c, vm);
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
