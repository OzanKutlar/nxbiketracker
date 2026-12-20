#include "ui.h"
#include "ui_font_aa.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef WORKOUT_UI_TEST_HOOK
extern void workout_ui_test_record(const UiViewModel *vm, bool is_black);
#endif

enum {
    // Shared touch and drawing geometry.
    LEFT_X = 32, LEFT_Y = 76, LEFT_W = 616, LEFT_H = 572,
    RIGHT_X = 668, RIGHT_Y = 76, RIGHT_W = 580, RIGHT_H = 572,

    TAB_Y = 92, TAB_H = 42, TAB_W = 282,
    TAB_Z2_X = 52, TAB_INT_X = 346,

    PRESET_Y = 148, PRESET_H = 40, PRESET_W = 135, PRESET_GAP = 12,
    PRESET_X0 = 52,

    STEP_X = 52, STEP_W = 576, STEP_Y0 = 200, STEP_H = 44, STEP_DY = 52,
    STEP_MINUS_X = 414, STEP_BTN_W = 48, STEP_VAL_X = 468, STEP_VAL_W = 96, STEP_PLUS_X = 570,

    PREVIEW_X = 52, PREVIEW_Y = 468, PREVIEW_W = 576, PREVIEW_H = 82,
    START_X = 52, START_Y = 566, START_W = 1176, START_H = 60,

    RROW_X = 688, RROW_W = 540, RROW_Y0 = 96, RROW_H = 56, RROW_DY = 67,
    TIP_X = 688, TIP_Y = 496, TIP_W = 540, TIP_H = 54,
    HEART_ROW_Y = 166, HEART_ROW_DY = 58, HEART_BAR_Y = 590, HEART_BAR_H = 54,
    HEART_STOP_X = 698, HEART_STOP_W = 276,

    // Sub-views
    SUB_X = 36, SUB_Y = 76, SUB_W = 1208, SUB_H = 572,
    SUB_LIST_Y0 = 142, SUB_ROW_H = 60, SUB_ROW_DY = 68, SUB_VISIBLE = UI_LIST_ROWS,
    SUB_BTN_Y = 576, SUB_BTN_H = 52,
    SUB_RELOAD_X = 60, SUB_RELOAD_W = 210,
    SUB_RESET_X = 290, SUB_RESET_W = 225,
    SUB_ADD_X = 535, SUB_ADD_W = 220,
    EVT_EDIT_X = 1044, EVT_EDIT_W = 82,
    EVT_DEL_X = 1134, EVT_DEL_W = 72,
    SUB_CLEAR_X = 60, SUB_CLEAR_W = 320,
    SUB_BACK_X = 994, SUB_BACK_W = 220,

    // History / Activity header tabs & cards
    HTAB_BG_X = 866, HTAB_BG_Y = 78, HTAB_BG_W = 354, HTAB_BG_H = 42,
    HTAB_Y = 82, HTAB_H = 34, HTAB_W = 112,
    HTAB_LIST_X = 870, HTAB_MONTH_X = 987, HTAB_GH_X = 1104,
    HIST_LOG_X = 404, HIST_LOG_W = 220,
    HIST_GOALS_X = 644, HIST_GOALS_W = 180,

    ACT_LEFT_X = 60, ACT_LEFT_Y = 142, ACT_LEFT_W = 360, ACT_LEFT_H = 418,
    ACT_RIGHT_X = 438, ACT_RIGHT_Y = 142, ACT_RIGHT_W = 782, ACT_RIGHT_H = 418,
    ACT_PREV_X = 76, ACT_NEXT_X = 360, ACT_NAV_Y = 158, ACT_NAV_W = 44, ACT_NAV_H = 40,
    ACT_MONTH_LBL_X = 124, ACT_MONTH_LBL_W = 232,
    ACT_METRIC_Y = 212, ACT_METRIC_H = 38, ACT_METRIC_W = 160,
    ACT_METRIC_TIME_X = 76, ACT_METRIC_KCAL_X = 244,
    ACT_BTN_LOG_X = 60, ACT_BTN_LOG_W = 210,
    ACT_BTN_DAY_X = 290, ACT_BTN_DAY_W = 210,
    ACT_BTN_GOALS_X = 520, ACT_BTN_GOALS_W = 170,
    ACT_BTN_TOGGLE_X = 710, ACT_BTN_TOGGLE_W = 210,

    // Home screen split layout (Left: Workout Setup, Right: Live Monthly/GitHub Tracker)
    HOME_TAB_Z2_X = 48, HOME_TAB_INT_X = 310, HOME_TAB_Y = 66, HOME_TAB_W = 254, HOME_TAB_H = 38,
    HOME_PRE_X0 = 48, HOME_PRE_Y = 116, HOME_PRE_W = 122, HOME_PRE_H = 34, HOME_PRE_GAP = 9,
    HOME_STEP_X = 48, HOME_STEP_W = 516, HOME_STEP_Y0 = 160, HOME_STEP_H = 38, HOME_STEP_DY = 44,
    HOME_STEP_MINUS_X = 366, HOME_STEP_BTN_W = 44, HOME_STEP_VAL_X = 414, HOME_STEP_VAL_W = 100, HOME_STEP_PLUS_X = 518,
    HOME_OPT_X = 48, HOME_OPT_Y = 384, HOME_OPT_W = 516, HOME_OPT_H = 94,
    HOME_CHIP_Y0 = 392, HOME_CHIP_Y1 = 434, HOME_CHIP_H = 36,
    HOME_CHIP_X0 = 56, HOME_CHIP_W0 = 162, HOME_CHIP_X1 = 226, HOME_CHIP_W1 = 162, HOME_CHIP_X2 = 396, HOME_CHIP_W2 = 160,
    HOME_PREV_X = 48, HOME_PREV_Y = 486, HOME_PREV_W = 516, HOME_PREV_H = 70,
    HOME_START_X = 48, HOME_START_Y = 566, HOME_START_W = 516, HOME_START_H = 64,

    HOME_ACT_X = 584, HOME_ACT_Y = 62, HOME_ACT_W = 650, HOME_ACT_H = 568,
    HOME_NAV_Y = 74, HOME_NAV_H = 36, HOME_PREV_M_X = 598, HOME_NAV_W = 36,
    HOME_MLBL_X = 636, HOME_MLBL_W = 178, HOME_NEXT_M_X = 816,
    HOME_VTAB_X = 868, HOME_VTAB_W = 172, HOME_VTAB_M_X = 870, HOME_VTAB_G_X = 955, HOME_VTAB_BTN_W = 83,
    HOME_MTAB_X = 1052, HOME_MTAB_W = 168, HOME_MTAB_T_X = 1054, HOME_MTAB_K_X = 1137, HOME_MTAB_BTN_W = 81,
    HOME_SUM_X = 598, HOME_SUM_Y = 118, HOME_SUM_W = 622, HOME_SUM_H = 58,
    HOME_GOALS_X = 1126, HOME_GOALS_Y = 128, HOME_GOALS_W = 84, HOME_GOALS_H = 38,
    HOME_DAY_X = 598, HOME_DAY_Y = 514, HOME_DAY_W = 622, HOME_DAY_H = 104,
    HOME_DAY_BTN_Y = 564, HOME_DAY_BTN_H = 44,
    HOME_LOG_X = 612, HOME_LOG_W = 186, HOME_DET_X = 812, HOME_DET_W = 186, HOME_RIDES_X = 1012, HOME_RIDES_W = 194,

    // Grid geometry inside ACT_RIGHT card (History full view)
    GRID_M_X0 = 521, GRID_M_Y0 = 192, GRID_M_COL_W = 88, GRID_M_ORB = 44, GRID_M_ROW_PITCH = 50,
    GRID_GH_X0 = 496, GRID_GH_Y0 = 192, GRID_GH_CELL = 36, GRID_GH_GAP = 7, GRID_GH_PITCH = 43,

    // Day Detail modal
    DD_X = 220, DD_Y = 66, DD_W = 840, DD_H = 574,
    DD_LIST_Y0 = 246, DD_ROW_H = 56, DD_ROW_DY = 64,
    DD_EDIT_X = 856, DD_EDIT_W = 80, DD_DEL_X = 944, DD_DEL_W = 72,
    DD_BTN_Y = 568, DD_BTN_H = 48,
    DD_ADD_X = 252, DD_ADD_W = 250,
    DD_QUICK_X = 518, DD_QUICK_W = 290,
    DD_CLOSE_X = 824, DD_CLOSE_W = 204,

    // Manual Entry modal
    ME_X = 260, ME_Y = 84, ME_W = 760, ME_H = 544,
    ME_ROW_X = 296, ME_ROW_W = 688, ME_ROW_Y0 = 156, ME_ROW_H = 46, ME_ROW_DY = 56,
    ME_MINUS_X = 644, ME_BTN_W = 50, ME_VAL_X = 700, ME_VAL_W = 228, ME_PLUS_X = 934,
    ME_PRE_Y = 388, ME_PRE_H = 38,
    ME_DUR_W = 86, ME_KCAL_W = 116,
    ME_BTN_Y = 550, ME_BTN_H = 52,
    ME_CANCEL_X = 296, ME_CANCEL_W = 210,
    ME_SAVE_X = 754, ME_SAVE_W = 230,

    // Goals modal
    GL_X = 300, GL_Y = 160, GL_W = 680, GL_H = 380,
    GL_ROW_X = 336, GL_ROW_W = 608, GL_ROW_Y0 = 264, GL_ROW_H = 48, GL_ROW_DY = 66,
    GL_MINUS_X = 676, GL_BTN_W = 50, GL_VAL_X = 732, GL_VAL_W = 156, GL_PLUS_X = 894,
    GL_BTN_Y = 456, GL_BTN_H = 52,
    GL_CANCEL_X = 336, GL_CANCEL_W = 180,
    GL_SAVE_X = 724, GL_SAVE_W = 220,

    // Tracker controls
    TRK_BTN_Y = 508, TRK_BTN_H = 64,
    TRK_SCROFF_X = 32, TRK_SCROFF_Y = 22, TRK_SCROFF_W = 132, TRK_SCROFF_H = 36,
    TRK_UNDO_X = 176, TRK_UNDO_Y = 22, TRK_UNDO_W = 152, TRK_UNDO_H = 36,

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

static const unsigned PRESET_MINUTES[] = {30, 45, 60, 90};

static const Rgb COL_BG_SETUP    = {22, 25, 30};
static const Rgb COL_BG_WARMUP   = {27, 73, 101};
static const Rgb COL_BG_ZONE2    = {27, 94, 32};
static const Rgb COL_BG_FAST     = {139, 30, 30};
static const Rgb COL_BG_COOLDOWN = {15, 92, 92};
static const Rgb COL_BG_PAUSED   = {54, 57, 63};

static const Rgb COL_HEADER      = {14, 17, 22};
static const Rgb COL_CARD_DARK   = {11, 13, 16};
static const Rgb COL_INSET       = {38, 43, 51};
static const Rgb COL_BTN         = {50, 56, 66};
static const Rgb COL_BORDER      = {67, 75, 87};
static const Rgb COL_WHITE       = {255, 255, 255};
static const Rgb COL_MUTED       = {183, 192, 204};
static const Rgb COL_DIM         = {170, 180, 192};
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

// GitHub-style intensity ramps (matching WorkTimerApp dark palette + amber kcal ramp)
static const Rgb COL_GRID_EMPTY   = {38, 38, 43};
static const Rgb COL_GRID_WEEKEND = {28, 28, 32};
static const Rgb COL_TIME_L1      = {19, 78, 46};
static const Rgb COL_TIME_L2      = {33, 136, 78};
static const Rgb COL_TIME_L3      = {52, 199, 123};
static const Rgb COL_KCAL_L1      = {92, 54, 16};
static const Rgb COL_KCAL_L2      = {184, 109, 20};
static const Rgb COL_KCAL_L3      = {245, 158, 11};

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

static Rgb mix_color(Rgb a, Rgb b, float t) {
    t = clampf(t, 0, 1);
    return (Rgb){(uint8_t)(a.r + (b.r - a.r) * t + 0.5f),
                 (uint8_t)(a.g + (b.g - a.g) * t + 0.5f),
                 (uint8_t)(a.b + (b.b - a.b) * t + 0.5f)};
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

// A rounded rectangle has one contiguous span per row. Only the two
// fractional pixels at the ends need coverage blending.
static float corner_cut(int row, int height, float radius) {
    int edge = row < height - 1 - row ? row : height - 1 - row;
    float dy = radius - (float)edge - 0.5f;
    if (dy <= 0) return 0;
    return radius - sqrtf_exact(radius * radius - dy * dy);
}

static void span_aa(Canvas *c, int y, float left, float right, Rgb col, uint8_t alpha) {
    left = clampf(left, 0, (float)c->w);
    right = clampf(right, 0, (float)c->w);
    if (right <= left) return;
    int x0 = (int)left, x1 = (int)right;
    if (x0 == x1) {
        blend_pixel(c, x0, y, col, (uint8_t)((right - left) * alpha + 0.5f));
        return;
    }
    if (left > x0) {
        blend_pixel(c, x0, y, col, (uint8_t)((1 - (left - x0)) * alpha + 0.5f));
        ++x0;
    }
    fill_span(c, x0, x1, y, col, alpha);
    if (right > x1) blend_pixel(c, x1, y, col, (uint8_t)((right - x1) * alpha + 0.5f));
}

static void fill_round_rect(Canvas *c, int x, int y, int w, int h, float r, Rgb col, uint8_t alpha) {
    if (w <= 0 || h <= 0 || !alpha) return;
    r = clampf(r, 0, 0.5f * (w < h ? w : h));
    int rows = (int)(r + 0.499f);
    for (int row = 0; row < rows; ++row) {
        float cut = corner_cut(row, h, r);
        span_aa(c, y + row, x + cut, x + w - cut, col, alpha);
        span_aa(c, y + h - row - 1, x + cut, x + w - cut, col, alpha);
    }
    fill_rect(c, x, y + rows, w, h - rows * 2, col, alpha);
}

static void stroke_round_rect(Canvas *c, int x, int y, int w, int h, float r, int thick,
                              Rgb col, uint8_t alpha) {
    if (w <= 0 || h <= 0 || thick <= 0 || !alpha) return;
    r = clampf(r, 0, 0.5f * (w < h ? w : h));
    if (2 * thick >= w || 2 * thick >= h) {
        fill_round_rect(c, x, y, w, h, r, col, alpha);
        return;
    }
    float inner_r = r > thick ? r - thick : 0;
    for (int row = 0; row < h; ++row) {
        float cut = corner_cut(row, h, r);
        if (row < thick || row >= h - thick) {
            span_aa(c, y + row, x + cut, x + w - cut, col, alpha);
        } else {
            float inner = thick + corner_cut(row - thick, h - 2 * thick, inner_r);
            span_aa(c, y + row, x + cut, x + inner, col, alpha);
            span_aa(c, y + row, x + w - inner, x + w - cut, col, alpha);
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

static void panel(Canvas *c, int x, int y, int w, int h, int r, Rgb bg) {
    // Narrow rings keep the shadow outside the opaque panel.
    for (int i = 5; i >= 1; --i) {
        int spread = 2 * i;
        stroke_round_rect(c, x - spread, y - i, w + 2 * spread, h + 2 * spread,
                          r + spread, 3, COL_BLACK, (uint8_t)(8 * (6 - i)));
    }
    fill_round_rect(c, x, y, w, h, r, bg, 255);
    stroke_round_rect(c, x, y, w, h, r, 1, COL_WHITE, 28);
}

static void group_box(Canvas *c, int x, int y, int w, int h) {
    fill_round_rect(c, x, y, w, h, 10, (Rgb){23, 25, 28}, 255);
    stroke_round_rect(c, x, y, w, h, 10, 1, COL_WHITE, 26);
}

static void action(Canvas *c, int x, int y, int w, int h, const char *label, Rgb bg, int px) {
    fill_round_rect(c, x, y, w, h, 8, bg, 255);
    stroke_round_rect(c, x, y, w, h, 8, 1, COL_WHITE, 34);
    ui_font_draw_centered(c, x + w / 2, y + (h - px) / 2 + 1, label, px,
                          px > 20 ? UI_FONT_BOLD : UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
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
    stroke_round_rect(c, bx, y, BODY_W, BODY_H, 5.0f, 2, COL_MUTED, 220);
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
    fill_round_rect(c, x, y, pill_w, 30, 15, badge_col, 42);
    stroke_round_rect(c, x, y, pill_w, 30, 15, 1, badge_col, 150);
    ui_font_draw_centered(c, x + pill_w / 2, y + 7, glyph, 16, UI_FONT_BOLD, badge_col, 255, false);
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

// Keep all visual timing local to the renderer. Interruptions start from
// the visible value, even when the user changes direction mid-transition.
static float ease(float t) {
    t = clampf(t, 0, 1);
    return t * t * (3 - 2 * t);
}

static void transition(UiAnimator *anim, UiTransition *v, float target,
                       unsigned duration, bool snap) {
    if (snap) {
        *v = (UiTransition){target, target, target, anim->last_ms};
        return;
    }
    if (target != v->target) {
        v->start = v->value;
        v->target = target;
        v->changed_ms = anim->last_ms;
    }
    uint64_t age = anim->last_ms - v->changed_ms;
    if (age >= duration || v->start == target) {
        v->value = target;
        return;
    }
    v->value = v->start + (target - v->start) * ease((float)age / duration);
    anim->busy = true;
}

static unsigned first_visible(unsigned scroll, unsigned count, unsigned rows) {
    if (count <= rows) return 0;
    return scroll < count - rows ? scroll : count - rows;
}

static Rgb update_animation(UiAnimator *a, const UiViewModel *vm) {
    const WorkoutState *w = vm->workout;
    bool reset = !a->initialized || vm->now_ms < a->last_ms || vm->now_ms - a->last_ms > 600;
    bool enter = reset || a->screen != w->screen;
    a->initialized = true;
    a->screen = w->screen;
    a->last_ms = vm->now_ms;
    a->busy = false;
    Rgb bg = target_bg_color(w);
    transition(a, &a->red, bg.r, 500, reset);
    transition(a, &a->green, bg.g, 500, reset);
    transition(a, &a->blue, bg.b, 500, reset);
    transition(a, &a->tab, w->settings.mode == WORKOUT_MODE_INTERVALS, 190, enter);
    for (unsigned i = 0; i < 4; ++i)
        transition(a, &a->preset[i], w->settings.main_min == PRESET_MINUTES[i], 170, enter);
    transition(a, &a->events, w->settings.events_enabled, 160, enter);
    transition(a, &a->sound, w->settings.sound_enabled, 160, enter);
    transition(a, &a->haptics, w->settings.haptics_enabled, 160, enter);
    unsigned focus = w->screen == SCREEN_HEARTBEAT ? vm->profile_focus : vm->setup_focus;
    for (unsigned i = 0; i < SETUP_FOCUS_COUNT; ++i)
        transition(a, &a->focus[i], i == focus, 135, enter);
    // Animate large jumps on Skip for 250 ms. During ordinary riding the
    // exact phase clock already supplies a continuous sub-pixel position.
    if (w->screen == SCREEN_TRACKER && w->total_planned_ms) {
        uint64_t elapsed = 0;
        for (unsigned i = 0; i < w->phase_index && i < w->phase_count; ++i)
            elapsed += w->phases[i].duration_ms;
        const WorkoutPhase *phase = workout_current_phase(w);
        if (phase && phase->duration_ms >= w->phase_remaining_ms)
            elapsed += phase->duration_ms - w->phase_remaining_ms;
        UiTransition *p = &a->progress;
        float position = (float)elapsed / w->total_planned_ms;
        if (enter || w->is_paused || w->is_event_active || position < p->target) {
            *p = (UiTransition){position, position, position, vm->now_ms};
        } else {
            if (position - p->target > 0.002f) {
                p->start = p->value;
                p->changed_ms = vm->now_ms;
            }
            p->target = position;
            float t = ease((float)(vm->now_ms - p->changed_ms) / 250);
            p->value = p->start + (position - p->start) * t;
        }
    }
    bool pulse_active = vm->camera && vm->camera->running &&
                        (w->screen == SCREEN_HEARTBEAT ||
                         (w->screen == SCREEN_TRACKER && w->settings.profile.enabled &&
                          !w->is_paused && !w->is_event_active));
    float pulse_target = pulse_active ? 1.0f : 0.0f;
    if (reset) {
        a->pulse = (UiTransition){pulse_target, pulse_target, pulse_target, vm->now_ms};
    } else if (enter) {
        a->pulse = (UiTransition){0.0f, 0.0f, 0.0f, vm->now_ms};
        transition(a, &a->pulse, pulse_target, 750, false);
    } else {
        transition(a, &a->pulse, pulse_target, pulse_active ? 750 : 650, false);
    }
    unsigned scroll = 0;
    if (w->screen == SCREEN_HISTORY)
        scroll = first_visible(vm->history_scroll, w->history.count, UI_LIST_ROWS);
    if (w->screen == SCREEN_EVENTS)
        scroll = first_visible(vm->events_scroll, w->event_pool.count, UI_LIST_ROWS);
    if (w->screen == SCREEN_SUMMARY)
        scroll = first_visible(vm->summary_scroll, w->completed_event_count, UI_SUMMARY_ROWS);
    transition(a, &a->scroll, (float)scroll, 155, enter || absf(a->scroll.value - scroll) > 3);
    float morph_target = 0.0f;
    bool direct_grid_switch = false;
    if (w->screen == SCREEN_SETUP) {
        morph_target = vm->home_github_mode ? 1.0f : 0.0f;
        direct_grid_switch = !enter;
    } else if (w->screen == SCREEN_HISTORY) {
        morph_target = (vm->history_view == HIST_VIEW_GITHUB) ? 1.0f : 0.0f;
        direct_grid_switch = !enter && vm->history_view != HIST_VIEW_LIST && a->last_hist_view != HIST_VIEW_LIST;
        a->last_hist_view = vm->history_view;
    }
    transition(a, &a->grid_morph, morph_target, 480, !direct_grid_switch);
    return (Rgb){(uint8_t)(a->red.value + 0.5f), (uint8_t)(a->green.value + 0.5f),
                 (uint8_t)(a->blue.value + 0.5f)};
}

static void focus_ring(Canvas *c, int x, int y, int w, int h, float focus) {
    if (focus <= 0) return;
    int gap = 2 + (int)((1 - focus) * 2);
    stroke_round_rect(c, x - gap, y - gap, w + 2 * gap, h + 2 * gap, 10, 2,
                      COL_GREEN_LIGHT, (uint8_t)(focus * 255));
}

static void draw_header(Canvas *c, const UiViewModel *vm) {
    char ver[32];
    snprintf(ver, sizeof(ver), "v%.20s", vm->version[0] ? vm->version : "1.0");
    if (vm->workout->screen == SCREEN_SETUP) {
        ui_font_draw(c, 48, 25, ver, 15, UI_FONT_REGULAR, COL_DIM, 255, 180, false);
        draw_battery(c, 1232, 23, vm);
        ui_font_draw_centered(c, 640, 17, "Zone 2 Bike Timer", 26, UI_FONT_BOLD, COL_WHITE, 255, false);
        return;
    }
    ui_font_draw(c, 54, 34, ver, 16, UI_FONT_REGULAR, COL_DIM, 255, 200, false);
    draw_battery(c, 1226, 32, vm);
    ui_font_draw_centered(c, 640, 23, "Zone 2 Bike Timer", 30, UI_FONT_BOLD, COL_WHITE, 255, false);
}

static void draw_toast_pill(Canvas *c, const char *toast) {
    if (!toast || !toast[0]) return;
    int tw = ui_font_measure(toast, 18, UI_FONT_SEMIBOLD, false);
    int pw = tw + 44;
    if (pw > c->w - 80) pw = c->w - 80;
    int px = (c->w - pw) / 2;
    int py = 614;
    fill_round_rect(c, px, py, pw, 38, 19, COL_HEADER, 245);
    stroke_round_rect(c, px, py, pw, 38, 19, 1, COL_SKY, 195);
    ui_font_draw_centered(c, c->w / 2, py + 10, toast, 18, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
}

static void draw_footer(Canvas *c, const UiViewModel *vm) {
    const int y = 660;
    fill_rect(c, 0, y, c->w, c->h - y, COL_HEADER, 255);
    fill_rect(c, 0, y, c->w, 1, COL_WHITE, 22);
    const WorkoutState *w = vm->workout;
    int bx = 42;
    if ((w->screen == SCREEN_SETUP || w->screen == SCREEN_HISTORY) && vm->hist_modal != HIST_MODAL_NONE) {
        if (vm->hist_modal == HIST_MODAL_DAY_DETAIL) {
            bx = draw_button_hint(c, bx, y + 15, "A", "Log Entry", COL_GREEN_HI);
            bx = draw_button_hint(c, bx, y + 15, "Y", "Quick Log", COL_SKY);
            (void)draw_button_hint(c, bx, y + 15, "B", "Close", COL_MUTED);
            const char *hint = "Tap Edit/Del on manual logs * Up/Down to scroll";
            int hw = ui_font_measure(hint, 17, UI_FONT_REGULAR, false);
            ui_font_draw(c, c->w - 32 - hw, y + 21, hint, 17, UI_FONT_REGULAR, COL_DIM, 235, 0, false);
        } else {
            bx = draw_button_hint(c, bx, y + 15, "A", "Save", COL_GREEN_HI);
            (void)draw_button_hint(c, bx, y + 15, "B", "Cancel", COL_RED);
            const char *hint = "Up/Down select field * Left/Right adjust";
            int hw = ui_font_measure(hint, 17, UI_FONT_REGULAR, false);
            ui_font_draw(c, c->w - 32 - hw, y + 21, hint, 17, UI_FONT_REGULAR, COL_DIM, 235, 0, false);
        }
    } else if (w->screen == SCREEN_SETUP) {
        bx = draw_button_hint(c, bx, y + 15, "A", "Select", COL_GREEN_HI);
        bx = draw_button_hint(c, bx, y + 15, "X", vm->home_github_mode ? "Month" : "GitHub", COL_SKY);
        bx = draw_button_hint(c, bx, y + 15, "Y", vm->activity_metric == ACT_METRIC_TIME ? "Kcal" : "Time", COL_AMBER);
        bx = draw_button_hint(c, bx, y + 15, "ZL", "Log", COL_BLUE);
        bx = draw_button_hint(c, bx, y + 15, "ZR", "Start", COL_GREEN_LIGHT);
        (void)draw_button_hint(c, bx, y + 15, "+", "Exit", COL_MUTED);
        const char *hint = "L/R mode * Tap any day to log";
        int hw = ui_font_measure(hint, 16, UI_FONT_REGULAR, false);
        ui_font_draw(c, c->w - 32 - hw, y + 21, hint, 16, UI_FONT_REGULAR, COL_DIM, 235, 360, false);
    } else if (w->screen == SCREEN_HEARTBEAT) {
        bx = draw_button_hint(c, bx, y + 15, "A", "Test / Retry", COL_GREEN_HI);
        if (vm->camera && vm->camera->running)
            bx = draw_button_hint(c, bx, y + 15, "X", "Stop", COL_RED);
        (void)draw_button_hint(c, bx, y + 15, "B", "Back", COL_SKY);
        const char *hint = "Up/Down to select  *  Left/Right to change";
        ui_font_draw(c, 704, y + 21, hint, 17, UI_FONT_REGULAR, COL_MUTED, 255, 530, false);
    } else if (w->screen == SCREEN_EVENTS) {
        bx = draw_button_hint(c, bx, y + 15, "A", "Add", COL_GREEN_HI);
        bx = draw_button_hint(c, bx, y + 15, "Y", "Reload", COL_SKY);
        bx = draw_button_hint(c, bx, y + 15, "X", "Reset", COL_AMBER);
        bx = draw_button_hint(c, bx, y + 15, "B", "Back", COL_MUTED);
        const char *hint = w->event_pool.count > SUB_VISIBLE ? "L/R page * ZR edit * - delete" : "ZR edit * - delete";
        int hw = ui_font_measure(hint, 17, UI_FONT_REGULAR, false);
        if (hw > 360) hw = 360;
        ui_font_draw(c, c->w - 32 - hw, y + 21, hint, 17, UI_FONT_REGULAR, COL_DIM, 235, 360, false);
    } else if (w->screen == SCREEN_HISTORY) {
        if (vm->history_view == HIST_VIEW_LIST) {
            bx = draw_button_hint(c, bx, y + 15, "X", "Grid View", COL_SKY);
            bx = draw_button_hint(c, bx, y + 15, "ZL", "Log", COL_GREEN_HI);
            if (w->history.count) bx = draw_button_hint(c, bx, y + 15, "Y", w->clear_history_pending ? "Confirm Clear" : "Clear", COL_RED);
            (void)draw_button_hint(c, bx, y + 15, "B", "Back", COL_MUTED);
            const char *hint = w->history.count > SUB_VISIBLE ? "Up/Down scroll * L/R page" : "Tap Month/GitHub tabs above";
            int hw = ui_font_measure(hint, 17, UI_FONT_REGULAR, false);
            ui_font_draw(c, c->w - 32 - hw, y + 21, hint, 17, UI_FONT_REGULAR, COL_DIM, 235, 0, false);
        } else {
            bx = draw_button_hint(c, bx, y + 15, "A", "Day Detail", COL_GREEN_HI);
            bx = draw_button_hint(c, bx, y + 15, "X", vm->history_view == HIST_VIEW_GITHUB ? "Month" : "GitHub", COL_SKY);
            bx = draw_button_hint(c, bx, y + 15, "Y", vm->activity_metric == ACT_METRIC_TIME ? "Kcal" : "Time", COL_AMBER);
            bx = draw_button_hint(c, bx, y + 15, "L/R", "Month", COL_BLUE);
            (void)draw_button_hint(c, bx, y + 15, "B", "Back", COL_MUTED);
            const char *hint = "D-Pad select day * ZL log * ZR goals * - rides";
            int hw = ui_font_measure(hint, 16, UI_FONT_REGULAR, false);
            ui_font_draw(c, c->w - 32 - hw, y + 21, hint, 16, UI_FONT_REGULAR, COL_DIM, 235, 0, false);
        }
    } else if (w->screen == SCREEN_TRACKER && w->is_event_active) {
        bx = draw_button_hint(c, bx, y + 15, "A", "Done", COL_GREEN_HI);
        bx = draw_button_hint(c, bx, y + 15, "Y", "Timer", COL_SKY);
        bx = draw_button_hint(c, bx, y + 15, "X", "Reset", COL_MUTED);
        bx = draw_button_hint(c, bx, y + 15, "R", "Reroll", COL_AMBER);
        (void)draw_button_hint(c, bx, y + 15, "B", "Skip", COL_RED);
        const char *hint = "Left/Right for 30s / 45s / 60s";
        int hw = ui_font_measure(hint, 17, UI_FONT_REGULAR, false);
        ui_font_draw(c, c->w - 32 - hw, y + 21, hint, 17, UI_FONT_REGULAR, COL_DIM, 235, 0, false);
    } else if (w->screen == SCREEN_TRACKER) {
        bx = draw_button_hint(c, bx, y + 15, "A", w->is_paused ? "Resume" : "Pause", COL_GREEN_HI);
        bx = draw_button_hint(c, bx, y + 15, "R", w->skip_confirm_pending ? "Confirm Skip" : "Skip",
                              w->skip_confirm_pending ? COL_AMBER : COL_SKY);
        if (workout_can_manual_trigger_event(w)) {
            bx = draw_button_hint(c, bx, y + 15, "Y", "Side-Quest", COL_AMBER);
        }
        bx = draw_button_hint(c, bx, y + 15, "L", w->settings.sound_enabled ? "Mute" : "Unmute", COL_MUTED);
        bx = draw_button_hint(c, bx, y + 15, "X", "Screen Off", COL_BLUE);
        (void)draw_button_hint(c, bx, y + 15, "B", w->end_confirm_pending ? "Confirm End" : "End", COL_RED);
    } else {
        bx = draw_button_hint(c, bx, y + 15, "A", "New Ride", COL_GREEN_HI);
        (void)draw_button_hint(c, bx, y + 15, "+", "Exit", COL_MUTED);
        const char *hint = w->completed_event_count > UI_SUMMARY_ROWS ? "Swipe or press Up/Down to scroll" : "";
        int hw = ui_font_measure(hint, 17, UI_FONT_REGULAR, false);
        ui_font_draw(c, c->w - 32 - hw, y + 21, hint, 17, UI_FONT_REGULAR, COL_DIM, 235, 0, false);
    }
}

// Keep steady mode compact, as in the HTML form. Hit testing uses these
// same row positions, so hidden interval controls cannot consume a tap.
static int duration_y(bool intervals, unsigned row) {
    if (intervals) return HOME_STEP_Y0 + (int)row * HOME_STEP_DY;
    if (row == 1 || row == 2) return -1;
    return 172 + (row == 0 ? 0 : (int)row - 2) * 76;
}

static void draw_stepper_row(Canvas *c, int y, const char *label, const char *value, float focus) {
    ui_font_draw(c, STEP_X + 8, y + 12, label, 19, UI_FONT_SEMIBOLD,
                 mix_color(COL_WHITE, COL_GREEN_LIGHT, focus), 255, 342, false);
    const int width = STEP_PLUS_X + STEP_BTN_W - STEP_MINUS_X;
    fill_round_rect(c, STEP_MINUS_X, y, width, STEP_H, 7, COL_INSET, 255);
    stroke_round_rect(c, STEP_MINUS_X, y, width, STEP_H, 7, 1, COL_BORDER, 255);
    for (int i = 0; i < 2; ++i) {
        int x = i == 0 ? STEP_MINUS_X : STEP_PLUS_X;
        fill_rect(c, i == 0 ? x + STEP_BTN_W : x, y + 7, 1, STEP_H - 14, COL_BORDER, 255);
        ui_font_draw_centered(c, x + STEP_BTN_W / 2, y + 10, i ? "+" : "-", 24,
                              UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
    }
    ui_font_draw_centered(c, STEP_VAL_X + STEP_VAL_W / 2, y + 12, value, 19,
                          UI_FONT_SEMIBOLD, COL_WHITE, 255, true);
    focus_ring(c, STEP_X, y, STEP_W, STEP_H, focus);
}

typedef struct {
    int box_x, box_y, box_w, box_h;
    int m_x0, m_y0, m_col_w, m_orb, m_row_pitch;
    int gh_x0, gh_y0, gh_cell, gh_pitch, gh_day_lbl_x;
    int hdr_y, legend_y;
    bool draw_box;
} GridLayout;

static const GridLayout HOME_GRID_LAYOUT = {
    .box_x = 598, .box_y = 184, .box_w = 622, .box_h = 322,
    .m_x0 = 629, .m_y0 = 216, .m_col_w = 80, .m_orb = 38, .m_row_pitch = 43,
    .gh_x0 = 630, .gh_y0 = 216, .gh_cell = 30, .gh_pitch = 36, .gh_day_lbl_x = 604,
    .hdr_y = 190, .legend_y = 482, .draw_box = false,
};

static const GridLayout HIST_GRID_LAYOUT = {
    .box_x = ACT_RIGHT_X, .box_y = ACT_RIGHT_Y, .box_w = ACT_RIGHT_W, .box_h = ACT_RIGHT_H,
    .m_x0 = GRID_M_X0, .m_y0 = GRID_M_Y0, .m_col_w = GRID_M_COL_W, .m_orb = GRID_M_ORB, .m_row_pitch = GRID_M_ROW_PITCH,
    .gh_x0 = GRID_GH_X0, .gh_y0 = GRID_GH_Y0, .gh_cell = GRID_GH_CELL, .gh_pitch = GRID_GH_PITCH, .gh_day_lbl_x = 464,
    .hdr_y = 162, .legend_y = 516, .draw_box = true,
};

static void draw_home_stepper_row(Canvas *c, int y, const char *label, const char *value, float focus) {
    ui_font_draw(c, HOME_STEP_X + 6, y + 10, label, 18, UI_FONT_SEMIBOLD,
                 mix_color(COL_WHITE, COL_GREEN_LIGHT, focus), 255, 304, false);
    const int width = HOME_STEP_PLUS_X + HOME_STEP_BTN_W - HOME_STEP_MINUS_X;
    fill_round_rect(c, HOME_STEP_MINUS_X, y, width, HOME_STEP_H, 7, COL_INSET, 255);
    stroke_round_rect(c, HOME_STEP_MINUS_X, y, width, HOME_STEP_H, 7, 1, COL_BORDER, 255);
    for (int i = 0; i < 2; ++i) {
        int x = i == 0 ? HOME_STEP_MINUS_X : HOME_STEP_PLUS_X;
        fill_rect(c, i == 0 ? x + HOME_STEP_BTN_W : x, y + 6, 1, HOME_STEP_H - 12, COL_BORDER, 255);
        ui_font_draw_centered(c, x + HOME_STEP_BTN_W / 2, y + 8, i ? "+" : "-", 22,
                              UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
    }
    ui_font_draw_centered(c, HOME_STEP_VAL_X + HOME_STEP_VAL_W / 2, y + 10, value, 18,
                          UI_FONT_SEMIBOLD, COL_WHITE, 255, true);
    focus_ring(c, HOME_STEP_X, y, HOME_STEP_W, HOME_STEP_H, focus);
}

static void draw_home_chip(Canvas *c, int x, int y, int w, int h, const char *label,
                           Rgb bg, Rgb fg, bool enabled, float focus) {
    fill_round_rect(c, x, y, w, h, 7, enabled ? bg : (Rgb){28, 31, 37}, 255);
    stroke_round_rect(c, x, y, w, h, 7, 1, COL_WHITE, enabled ? 34 : 14);
    ui_font_draw_centered(c, x + w / 2, y + (h - 15) / 2, label, 15, UI_FONT_SEMIBOLD,
                          enabled ? fg : COL_DIM, enabled ? 255 : 155, false);
    focus_ring(c, x, y, w, h, focus);
}

static void resolve_view_calendar(const UiViewModel *vm, uint16_t *out_y, uint8_t *out_m,
                                  ActivityDate *out_today, ActivityDate *out_sel);
static void format_hm_short(uint64_t total_sec, char *out, size_t cap);
static void format_kcal_whole(uint32_t kcal_tenths, char *out, size_t cap);
static void format_date_long(ActivityDate d, char *out, size_t cap);
static void draw_activity_grid(Canvas *c, const GridLayout *g, const UiViewModel *vm, float morph,
                               uint16_t year, uint8_t month, ActivityDate today,
                               ActivityDate selected, const ActivityDayRecord grid[ACTIVITY_GRID_DAYS],
                               ActivityDate grid_start);
static void draw_day_detail_modal(Canvas *c, const UiViewModel *vm, ActivityDate today, ActivityDate selected);
static void draw_manual_entry_modal(Canvas *c, const UiViewModel *vm);
static void draw_goals_modal(Canvas *c, const UiViewModel *vm);

static const WorkoutPreview *cached_preview(UiAnimator *anim, const WorkoutSettings *s) {
    UiPreviewCache *cache = &anim->preview_cache;
    if (!cache->valid || cache->mode != s->mode || cache->main_min != s->main_min ||
            cache->slow_half_min != s->slow_half_min || cache->fast_half_min != s->fast_half_min ||
            cache->warmup_half_min != s->warmup_half_min ||
            cache->cooldown_half_min != s->cooldown_half_min) {
        cache->valid = true;
        cache->mode = s->mode;
        cache->main_min = s->main_min;
        cache->slow_half_min = s->slow_half_min;
        cache->fast_half_min = s->fast_half_min;
        cache->warmup_half_min = s->warmup_half_min;
        cache->cooldown_half_min = s->cooldown_half_min;
        workout_compute_preview(s, &cache->preview);
    }
    return &cache->preview;
}

static void draw_ride_preview(Canvas *c, const WorkoutSettings *s, UiAnimator *anim) {
    const WorkoutPreview *p = cached_preview(anim, s);
    if (!p->total_ms) return;
    fill_round_rect(c, HOME_PREV_X, HOME_PREV_Y, HOME_PREV_W, HOME_PREV_H, 9, (Rgb){20, 36, 25}, 255);
    stroke_round_rect(c, HOME_PREV_X, HOME_PREV_Y, HOME_PREV_W, HOME_PREV_H, 9, 1, COL_GREEN_LIGHT, 90);
    int cx = HOME_PREV_X + HOME_PREV_W / 2;
    ui_font_draw_centered(c, cx, HOME_PREV_Y + 12, p->headline, 18, UI_FONT_BOLD, COL_WHITE, 255, false);
    ui_font_draw_centered(c, cx, HOME_PREV_Y + 40, p->breakdown, 15, UI_FONT_REGULAR,
                          (Rgb){226, 243, 228}, 255, false);
}

static void draw_home_activity_panel(Canvas *c, const UiViewModel *vm, const UiAnimator *anim) {
    const WorkoutState *w = vm->workout;
    const WorkoutSettings *s = &w->settings;
    const UiTransition *focus = anim->focus;
    bool is_kcal = vm->activity_metric == ACT_METRIC_KCAL;
    Rgb accent = is_kcal ? COL_AMBER : COL_GREEN_LIGHT;

    uint16_t year = 2025;
    uint8_t month = 1;
    ActivityDate today = {2025, 1, 1}, selected = {2025, 1, 1};
    resolve_view_calendar(vm, &year, &month, &today, &selected);

    ActivityDate grid_start = activity_grid_start(year, month);
    ActivityDayRecord grid[ACTIVITY_GRID_DAYS];
    activity_resolve_range(grid_start, ACTIVITY_GRID_DAYS, &w->history, vm->activity,
                           s->daily_time_goal_min, s->daily_kcal_goal, grid);
    ActivityMonthSummary ms;
    activity_resolve_month(year, month, &w->history, vm->activity,
                           s->daily_time_goal_min, s->daily_kcal_goal, &ms);
    ActivityDayRecord sel_rec;
    activity_resolve_day(selected, &w->history, vm->activity,
                         s->daily_time_goal_min, s->daily_kcal_goal, &sel_rec);

    group_box(c, HOME_ACT_X, HOME_ACT_Y, HOME_ACT_W, HOME_ACT_H);

    // Row 1: Month selector + Month|GitHub morph pill + Time|Kcal pill
    action(c, HOME_PREV_M_X, HOME_NAV_Y, HOME_NAV_W, HOME_NAV_H, "<", COL_BTN, 18);
    char mtitle[32];
    snprintf(mtitle, sizeof(mtitle), "%s %u", activity_month_name(month), (unsigned)year);
    ui_font_draw_centered(c, HOME_MLBL_X + HOME_MLBL_W / 2, HOME_NAV_Y + 9,
                          mtitle, 18, UI_FONT_BOLD, COL_WHITE, 255, false);
    action(c, HOME_NEXT_M_X, HOME_NAV_Y, HOME_NAV_W, HOME_NAV_H, ">", COL_BTN, 18);

    fill_round_rect(c, HOME_VTAB_X, HOME_NAV_Y, HOME_VTAB_W, HOME_NAV_H, 8, (Rgb){16, 19, 23}, 255);
    stroke_round_rect(c, HOME_VTAB_X, HOME_NAV_Y, HOME_VTAB_W, HOME_NAV_H, 8, 1, COL_WHITE, 26);
    fill_round_rect(c, vm->home_github_mode ? HOME_VTAB_G_X : HOME_VTAB_M_X,
                    HOME_NAV_Y + 2, HOME_VTAB_BTN_W, HOME_NAV_H - 4, 6, COL_GREEN, 255);
    ui_font_draw_centered(c, HOME_VTAB_M_X + HOME_VTAB_BTN_W / 2, HOME_NAV_Y + 10, "Month", 14,
                          UI_FONT_SEMIBOLD, !vm->home_github_mode ? COL_WHITE : COL_MUTED, 255, false);
    ui_font_draw_centered(c, HOME_VTAB_G_X + HOME_VTAB_BTN_W / 2, HOME_NAV_Y + 10, "GitHub", 14,
                          UI_FONT_SEMIBOLD, vm->home_github_mode ? COL_WHITE : COL_MUTED, 255, false);

    fill_round_rect(c, HOME_MTAB_X, HOME_NAV_Y, HOME_MTAB_W, HOME_NAV_H, 8, (Rgb){16, 19, 23}, 255);
    stroke_round_rect(c, HOME_MTAB_X, HOME_NAV_Y, HOME_MTAB_W, HOME_NAV_H, 8, 1, COL_WHITE, 26);
    fill_round_rect(c, is_kcal ? HOME_MTAB_K_X : HOME_MTAB_T_X, HOME_NAV_Y + 2,
                    HOME_MTAB_BTN_W, HOME_NAV_H - 4, 6, is_kcal ? (Rgb){168, 96, 12} : COL_GREEN, 255);
    ui_font_draw_centered(c, HOME_MTAB_T_X + HOME_MTAB_BTN_W / 2, HOME_NAV_Y + 10, "Time", 14,
                          UI_FONT_SEMIBOLD, !is_kcal ? COL_WHITE : COL_MUTED, 255, false);
    ui_font_draw_centered(c, HOME_MTAB_K_X + HOME_MTAB_BTN_W / 2, HOME_NAV_Y + 10, "Kcal", 14,
                          UI_FONT_SEMIBOLD, is_kcal ? COL_WHITE : COL_MUTED, 255, false);

    // Row 2: Monthly Totals + Progress Bar + Goals button
    fill_round_rect(c, HOME_SUM_X, HOME_SUM_Y, HOME_SUM_W, HOME_SUM_H, 9, (Rgb){16, 19, 23}, 255);
    stroke_round_rect(c, HOME_SUM_X, HOME_SUM_Y, HOME_SUM_W, HOME_SUM_H, 9, 1, COL_WHITE, 22);
    char hm[24], kc[24], sline1[72], sline2[80];
    format_hm_short(ms.total_sec, hm, sizeof(hm));
    format_kcal_whole(ms.total_kcal_tenths, kc, sizeof(kc));
    uint8_t goal_days = is_kcal ? ms.kcal_goal_days : ms.time_goal_days;
    if (is_kcal) {
        snprintf(sline1, sizeof(sline1), "%s  *  %s", kc, hm);
        snprintf(sline2, sizeof(sline2), "%u active %s  *  %u/%u hit %u kcal",
                 (unsigned)ms.active_days, ms.active_days == 1u ? "day" : "days",
                 (unsigned)goal_days, (unsigned)ms.days_in_month, (unsigned)s->daily_kcal_goal);
    } else {
        snprintf(sline1, sizeof(sline1), "%s  *  %s", hm, kc);
        snprintf(sline2, sizeof(sline2), "%u active %s  *  %u/%u hit %um goal",
                 (unsigned)ms.active_days, ms.active_days == 1u ? "day" : "days",
                 (unsigned)goal_days, (unsigned)ms.days_in_month, (unsigned)s->daily_time_goal_min);
    }
    ui_font_draw(c, HOME_SUM_X + 14, HOME_SUM_Y + 8, sline1, 18, UI_FONT_BOLD, COL_WHITE, 255, 310, true);
    ui_font_draw(c, HOME_SUM_X + 14, HOME_SUM_Y + 33, sline2, 14, UI_FONT_SEMIBOLD, accent, 255, 310, false);

    fill_round_rect(c, 932, HOME_SUM_Y + 24, 180, 10, 5.0f, COL_INSET, 255);
    int fill_w = ms.days_in_month ? (int)((180u * (unsigned)goal_days) / (unsigned)ms.days_in_month) : 0;
    if (goal_days > 0u && fill_w < 8) fill_w = 8;
    if (fill_w > 180) fill_w = 180;
    if (fill_w > 0) fill_round_rect(c, 932, HOME_SUM_Y + 24, fill_w, 10, 5.0f, accent, 255);
    action(c, HOME_GOALS_X, HOME_GOALS_Y, HOME_GOALS_W, HOME_GOALS_H, "Goals", COL_BTN, 15);

    // Row 3: Live Morphing Grid (Monthly default <-> 16-week GitHub heatmap)
    draw_activity_grid(c, &HOME_GRID_LAYOUT, vm, anim->grid_morph.value,
                       year, month, today, selected, grid, grid_start);
    focus_ring(c, HOME_GRID_LAYOUT.box_x, HOME_GRID_LAYOUT.box_y,
               HOME_GRID_LAYOUT.box_w, HOME_GRID_LAYOUT.box_h, focus[SETUP_FOCUS_ACTIVITY_GRID].value);

    // Row 4: Selected Day Summary + Direct Actions
    fill_round_rect(c, HOME_DAY_X, HOME_DAY_Y, HOME_DAY_W, HOME_DAY_H, 10, (Rgb){16, 19, 23}, 255);
    stroke_round_rect(c, HOME_DAY_X, HOME_DAY_Y, HOME_DAY_W, HOME_DAY_H, 10, 1, COL_SKY, 85);
    char dstr[40];
    format_date_long(selected, dstr, sizeof(dstr));
    ui_font_draw(c, HOME_DAY_X + 14, HOME_DAY_Y + 12, dstr, 17, UI_FONT_BOLD, COL_WHITE, 255, 220, false);
    if (activity_date_compare(selected, today) == 0) {
        int dx = HOME_DAY_X + 20 + ui_font_measure(dstr, 17, UI_FONT_BOLD, false);
        fill_round_rect(c, dx, HOME_DAY_Y + 10, 62, 22, 11, COL_SKY, 48);
        ui_font_draw_centered(c, dx + 31, HOME_DAY_Y + 15, "TODAY", 12, UI_FONT_BOLD, COL_SKY, 255, false);
    }
    char day_sum[72];
    if (sel_rec.total_sec > 0u || sel_rec.total_kcal_tenths > 0u) {
        char dhm[24], dkc[24];
        format_hm_short(sel_rec.total_sec, dhm, sizeof(dhm));
        format_kcal_whole(sel_rec.total_kcal_tenths, dkc, sizeof(dkc));
        snprintf(day_sum, sizeof(day_sum), "%s  *  %s", dhm, dkc);
    } else {
        snprintf(day_sum, sizeof(day_sum), "No activity logged");
    }
    int dsw = ui_font_measure(day_sum, 16, UI_FONT_BOLD, true);
    ui_font_draw(c, HOME_DAY_X + HOME_DAY_W - 14 - dsw, HOME_DAY_Y + 13, day_sum, 16, UI_FONT_BOLD,
                 (sel_rec.total_sec > 0u || sel_rec.total_kcal_tenths > 0u) ? accent : COL_MUTED, 255, 0, true);

    action(c, HOME_LOG_X, HOME_DAY_BTN_Y, HOME_LOG_W, HOME_DAY_BTN_H, "+ Log Entry", (Rgb){27, 73, 101}, 17);
    action(c, HOME_DET_X, HOME_DAY_BTN_Y, HOME_DET_W, HOME_DAY_BTN_H, "Day Details", COL_BTN, 17);
    char rides_lbl[36];
    snprintf(rides_lbl, sizeof(rides_lbl), "Recent Rides (%u)", (unsigned)w->history.count);
    action(c, HOME_RIDES_X, HOME_DAY_BTN_Y, HOME_RIDES_W, HOME_DAY_BTN_H, rides_lbl, COL_BTN, 16);
    focus_ring(c, HOME_RIDES_X, HOME_DAY_BTN_Y, HOME_RIDES_W, HOME_DAY_BTN_H, focus[SETUP_FOCUS_HISTORY_VIEW].value);
}

static void draw_setup_screen(Canvas *c, const UiViewModel *vm, UiAnimator *anim) {
    const WorkoutState *w = vm->workout;
    const WorkoutSettings *s = &w->settings;
    bool intervals = s->mode == WORKOUT_MODE_INTERVALS;
    const UiTransition *focus = anim->focus;

    // Left Column: Workout Setup
    fill_round_rect(c, HOME_TAB_Z2_X - 4, HOME_TAB_Y - 4, HOME_STEP_W + 8, HOME_TAB_H + 8, 9, (Rgb){26, 28, 31}, 255);
    int active_x = HOME_TAB_Z2_X + (int)(anim->tab.value * (HOME_TAB_INT_X - HOME_TAB_Z2_X) + 0.5f);
    fill_round_rect(c, active_x, HOME_TAB_Y, HOME_TAB_W, HOME_TAB_H, 6, COL_GREEN, 255);
    for (int i = 0; i < 2; ++i) {
        float amount = i ? anim->tab.value : 1 - anim->tab.value;
        ui_font_draw_centered(c, (i ? HOME_TAB_INT_X : HOME_TAB_Z2_X) + HOME_TAB_W / 2, HOME_TAB_Y + 9,
                              i ? "Intervals" : "Zone 2 Steady", 18, UI_FONT_SEMIBOLD,
                              mix_color((Rgb){196, 205, 214}, COL_WHITE, amount), 255, false);
    }
    focus_ring(c, HOME_TAB_Z2_X - 2, HOME_TAB_Y - 2, HOME_STEP_W + 4, HOME_TAB_H + 4, focus[SETUP_FOCUS_MODE].value);

    static const char *const labels[] = {"30m", "45m", "60m", "90m"};
    for (int i = 0; i < 4; ++i) {
        int x = HOME_PRE_X0 + i * (HOME_PRE_W + HOME_PRE_GAP);
        float active = anim->preset[i].value;
        action(c, x, HOME_PRE_Y, HOME_PRE_W, HOME_PRE_H, labels[i], mix_color(COL_BTN, COL_GREEN, active), 17);
        stroke_round_rect(c, x, HOME_PRE_Y, HOME_PRE_W, HOME_PRE_H, 8, 1, COL_GREEN_HI, (uint8_t)(active * 255));
    }
    focus_ring(c, HOME_PRE_X0, HOME_PRE_Y, HOME_STEP_W, HOME_PRE_H, focus[SETUP_FOCUS_PRESETS].value);

    const char *fields[] = {intervals ? "Interval Duration" : "Zone 2 Duration",
                            "Easy Phase", "Brisk Phase", "Warm-up", "Cooldown"};
    uint16_t halves[] = {(uint16_t)(s->main_min * 2), s->slow_half_min, s->fast_half_min,
                         s->warmup_half_min, s->cooldown_half_min};
    for (unsigned row = 0; row < 5; ++row) {
        int y = duration_y(intervals, row);
        if (y < 0) continue;
        char value[20];
        workout_format_half_min(halves[row], value, sizeof(value));
        draw_home_stepper_row(c, y, fields[row], value, focus[SETUP_FOCUS_MAIN_MIN + row].value);
    }
    float reveal = intervals ? anim->tab.value : 1 - anim->tab.value;
    if (reveal < 1) fill_rect(c, HOME_STEP_X - 4, HOME_STEP_Y0 - 4, HOME_STEP_W + 8, 224,
                              COL_CARD_DARK, (uint8_t)(100 * (1 - reveal)));

    // Compact Ride Options Box
    group_box(c, HOME_OPT_X, HOME_OPT_Y, HOME_OPT_W, HOME_OPT_H);
    char chip_txt[48];
    draw_home_chip(c, HOME_CHIP_X0, HOME_CHIP_Y0, HOME_CHIP_W0, HOME_CHIP_H,
                   s->events_enabled ? "Quests: On" : "Quests: Off",
                   mix_color(COL_BTN, COL_GREEN, anim->events.value), COL_WHITE, true,
                   focus[SETUP_FOCUS_EVENTS_TOGGLE].value);
    draw_home_chip(c, HOME_CHIP_X1, HOME_CHIP_Y0, HOME_CHIP_W1, HOME_CHIP_H,
                   workout_freq_label(s->event_freq), COL_INSET, COL_WHITE, s->events_enabled,
                   focus[SETUP_FOCUS_EVENT_FREQ].value);
    snprintf(chip_txt, sizeof(chip_txt), "Events (%u)", (unsigned)w->event_pool.count);
    draw_home_chip(c, HOME_CHIP_X2, HOME_CHIP_Y0, HOME_CHIP_W2, HOME_CHIP_H,
                   chip_txt, COL_BTN, COL_BLUE_LIGHT, s->events_enabled,
                   focus[SETUP_FOCUS_EVENTS_VIEW].value);

    snprintf(chip_txt, sizeof(chip_txt), "Sound: %s", workout_volume_label(s->sound_enabled, s->sound_volume));
    draw_home_chip(c, HOME_CHIP_X0, HOME_CHIP_Y1, HOME_CHIP_W0, HOME_CHIP_H,
                   chip_txt, mix_color(COL_BTN, (Rgb){33, 86, 44}, anim->sound.value),
                   s->sound_enabled ? COL_GREEN_LIGHT : COL_MUTED, true,
                   focus[SETUP_FOCUS_SOUND].value);
    draw_home_chip(c, HOME_CHIP_X1, HOME_CHIP_Y1, HOME_CHIP_W1, HOME_CHIP_H,
                   s->profile.enabled ? "HR: 1 min" : "Heartbeat",
                   s->profile.enabled ? (Rgb){27, 73, 101} : COL_BTN, COL_BLUE_LIGHT, true,
                   focus[SETUP_FOCUS_HEARTBEAT].value);
    draw_home_chip(c, HOME_CHIP_X2, HOME_CHIP_Y1, HOME_CHIP_W2, HOME_CHIP_H,
                   s->haptics_enabled ? "Rumble: On" : "Rumble: Off",
                   mix_color(COL_BTN, COL_GREEN, anim->haptics.value), COL_WHITE, true,
                   focus[SETUP_FOCUS_HAPTICS].value);

    draw_ride_preview(c, s, anim);
    action(c, HOME_START_X, HOME_START_Y, HOME_START_W, HOME_START_H, "START RIDE", COL_GREEN, 22);
    focus_ring(c, HOME_START_X, HOME_START_Y, HOME_START_W, HOME_START_H, focus[SETUP_FOCUS_START].value);

    // Right Column: Live Monthly / GitHub Calorie & Time Tracker
    draw_home_activity_panel(c, vm, anim);

    if (vm->hist_modal != HIST_MODAL_NONE) {
        ActivityDate today = {2025, 1, 1}, selected = {2025, 1, 1};
        resolve_view_calendar(vm, NULL, NULL, &today, &selected);
        if (vm->hist_modal == HIST_MODAL_DAY_DETAIL) draw_day_detail_modal(c, vm, today, selected);
        else if (vm->hist_modal == HIST_MODAL_MANUAL_ENTRY) draw_manual_entry_modal(c, vm);
        else if (vm->hist_modal == HIST_MODAL_GOALS) draw_goals_modal(c, vm);
    }
}

static void draw_profile(Canvas *c, const UiViewModel *vm, const UiAnimator *anim) {
    const PulseProfile *p = &vm->workout->settings.profile;
    panel(c, LEFT_X, LEFT_Y, LEFT_W, LEFT_H, 16, COL_CARD_DARK);
    ui_font_draw_centered(c, 340, 96, "Heartbeat", 30, UI_FONT_BOLD, COL_WHITE, 255, false);
    ui_font_draw_centered(c, 340, 135, "Ride settings", 17, UI_FONT_REGULAR, COL_MUTED, 255, false);
    char age[16] = "--", kg[16] = "--";
    if (p->age) snprintf(age, sizeof(age), "%u", (unsigned)p->age);
    if (p->kg) snprintf(kg, sizeof(kg), "%u kg", (unsigned)p->kg);
    const char *labels[] = {"Check every minute", "Gender for calorie formula", "Age in years", "Weight"};
    const char *values[] = {p->enabled ? "On" : "Off",
        p->formula == FORMULA_MALE ? "Male" : p->formula == FORMULA_FEMALE ? "Female" : "--", age, kg};
    for (unsigned i = 0; i < PROFILE_ROWS; ++i)
        draw_stepper_row(c, HEART_ROW_Y + (int)i * HEART_ROW_DY, labels[i], values[i], anim->focus[i].value);

    bool ready = calories_ready(p);
    HeartZoneRange z2;
    char z2_note[192];
    const char *note = !ready ? "Select a formula and enter age and weight for calorie estimates. You can test the camera without a profile."
        : !p->enabled ? "Turn on minute checks to estimate calories during a ride. You can test the camera at any time."
        : "Ride checks start with the timer. Each valid reading is used for up to two active minutes.";
    if (heart_zone2_range(p, &z2)) {
        const char *tail = !ready ? "Enter formula & weight for kcal; test anytime."
            : !p->enabled ? "Enable minute checks to monitor during rides."
            : "Checks start with the timer; each reading covers up to 2 min.";
        snprintf(z2_note, sizeof(z2_note), "Zone 2 target: %u-%u BPM (60-70%% est. max HR). %s",
                 (unsigned)z2.low_bpm, (unsigned)z2.high_bpm, tail);
        note = z2_note;
    }
    group_box(c, 52, 398, 576, 92);
    ui_font_draw_wrapped(c, 68, 412, 544, 3, 23, note, 17, UI_FONT_REGULAR, COL_MUTED, 255, false);
    ui_font_draw(c, 56, 505, "Estimates only. Not for medical use.", 17, UI_FONT_SEMIBOLD, COL_AMBER, 255, 560, false);
    ui_font_draw(c, 56, 532, "Profile saves to the SD card when you leave.", 16, UI_FONT_REGULAR, COL_DIM, 255, 560, false);
    bool retry = vm->camera && vm->camera->reading.status != HR_IDLE;
    action(c, STEP_X, SUB_BTN_Y, STEP_W, SUB_BTN_H, retry ? "Retry test" : "Start test", COL_GREEN, 19);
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

static uint8_t scale_alpha(uint8_t base, uint8_t alpha) {
    return (uint8_t)(((unsigned)base * (unsigned)alpha + 127u) / 255u);
}

static void draw_pulse_wave(Canvas *c, int x, int y, int w, int h,
                            const HeartReading *hr, const IrCamera *cam,
                            uint8_t box_alpha, uint8_t trace_alpha) {
    if (box_alpha == 0 || w <= 24 || h <= 24) return;
    fill_round_rect(c, x, y, w, h, 9, (Rgb){8, 16, 21}, scale_alpha(242, box_alpha));
    stroke_round_rect(c, x, y, w, h, 9, 1, COL_BLUE_LIGHT, scale_alpha(72, box_alpha));
    for (int i = 1; i < 8; ++i)
        fill_rect(c, x + i * w / 8, y + 6, 1, h - 12, COL_WHITE, scale_alpha(i % 2 ? 10 : 23, box_alpha));
    int mid_y = y + h / 2;
    fill_rect(c, x + 8, mid_y, w - 16, 1, COL_WHITE, scale_alpha(45, box_alpha));
    if (trace_alpha == 0) return;

    enum { SAMPLES = HR_HZ * 4 };
    float wave[SAMPLES];
    bool usable = hr != NULL;
    if (cam && cam->running && cam->quality != IR_SETTLING && cam->quality != IR_VARYING)
        usable = false;
    unsigned n = usable ? heart_wave(hr, wave, SAMPLES) : 0;
    Rgb ink = (hr && (hr->status == HR_OK || hr->status == HR_STEADY)) ? COL_TEAL : COL_SKY;
    uint8_t line_a = scale_alpha(230, trace_alpha);
    uint8_t edge_a = (uint8_t)(0.85f * (float)line_a + 0.5f);
    float cy = (float)mid_y + 0.5f;

    if (n < 2) {
        fill_span(c, x + 8, x + w - 8, mid_y - 1, ink, edge_a);
        fill_span(c, x + 8, x + w - 8, mid_y, ink, line_a);
        fill_span(c, x + 8, x + w - 8, mid_y + 1, ink, edge_a);
        fill_circle_aa(c, (float)(x + w - 8), cy, 4.0f, ink, trace_alpha);
        return;
    }

    float px[SAMPLES], py[SAMPLES];
    float scale = trace_scale(wave, n, hr->raw);
    float x0 = (float)(x + 8);
    float span = (float)(w - 16);
    float amp_h = (float)(h / 2 - 10);
    unsigned pad = SAMPLES - n;
    for (unsigned i = 0; i < SAMPLES; ++i) {
        px[i] = x0 + (float)i * span / (float)(SAMPLES - 1);
        if (i < pad) {
            py[i] = cy;
        } else {
            float sample = wave[i - pad];
            unsigned idx = i - pad;
            if (pad > 0 && idx < 4) sample *= (float)(idx + 1) / 5.0f;
            py[i] = cy - clampf(sample / scale, -1.0f, 1.0f) * amp_h;
        }
    }

    unsigned start_seg = pad > 1 ? pad - 1 : 0;
    const float rad = 1.35f;
    const float cutoff = rad + 0.65f;
    const float cutoff_d2 = cutoff * cutoff;
    int gx0 = (int)(px[start_seg] - cutoff);
    int gx1 = (int)(px[SAMPLES - 1] + cutoff) + 1;
    if (gx0 < x + 2) gx0 = x + 2;
    if (gx1 > x + w - 2) gx1 = x + w - 2;
    if (pad > 1 && gx0 > x + 8) {
        fill_span(c, x + 8, gx0, mid_y - 1, ink, edge_a);
        fill_span(c, x + 8, gx0, mid_y, ink, line_a);
        fill_span(c, x + 8, gx0, mid_y + 1, ink, edge_a);
    }
    unsigned seg = start_seg;
    for (int ix = gx0; ix <= gx1; ++ix) {
        float fx = (float)ix + 0.5f;
        while (seg + 1 < SAMPLES - 1 && px[seg + 1] + cutoff < fx) ++seg;
        float lo_y = (float)(y + h), hi_y = (float)y;
        unsigned end = seg;
        while (end < SAMPLES - 1 && px[end] - cutoff <= fx) {
            float a = py[end] < py[end + 1] ? py[end] : py[end + 1];
            float b = py[end] > py[end + 1] ? py[end] : py[end + 1];
            if (a < lo_y) lo_y = a;
            if (b > hi_y) hi_y = b;
            ++end;
        }
        int iy0 = (int)(lo_y - cutoff);
        int iy1 = (int)(hi_y + cutoff) + 1;
        if (iy0 < y + 2) iy0 = y + 2;
        if (iy1 > y + h - 2) iy1 = y + h - 2;
        for (int iy = iy0; iy <= iy1; ++iy) {
            float fy = (float)iy + 0.5f;
            float min_d2 = cutoff_d2;
            for (unsigned k = seg; k < end; ++k) {
                float vx = px[k + 1] - px[k], vy = py[k + 1] - py[k];
                float wx = fx - px[k], wy = fy - py[k];
                float len2 = vx * vx + vy * vy;
                float t = len2 > 1e-6f ? clampf((wx * vx + wy * vy) / len2, 0.0f, 1.0f) : 0.0f;
                float dx = wx - t * vx, dy = wy - t * vy;
                float d2 = dx * dx + dy * dy;
                if (d2 < min_d2) min_d2 = d2;
            }
            if (min_d2 < cutoff_d2) {
                float cov = clampf(0.5f - (sqrtf_exact(min_d2) - rad), 0.0f, 1.0f);
                if (cov > 0.002f) blend_pixel(c, ix, iy, ink, (uint8_t)(cov * (float)line_a + 0.5f));
            }
        }
    }
    fill_circle_aa(c, px[SAMPLES - 1], py[SAMPLES - 1], 4.0f, ink, trace_alpha);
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
    case IR_DARK: return "Cover IR window - check finger position";
    case IR_SLOW: return "Too few frames for a pulse";
    case IR_FLAT: return "No change in IR light";
    case IR_MOTION: return "Cover the window and hold still";
    default: return heart_message(h->status);
    }
}

static void draw_heartbeat_screen(Canvas *c, const UiViewModel *vm, const UiAnimator *anim) {
    draw_profile(c, vm, anim);
    panel(c, RIGHT_X, RIGHT_Y, RIGHT_W, RIGHT_H, 16, COL_CARD_DARK);
    const IrCamera *cam = vm->camera;
    const HeartReading empty = {0};
    const HeartReading *h = cam ? &cam->reading : &empty;
    int cx = RIGHT_X + RIGHT_W / 2;
    char route[70] = "RIGHT JOY-CON  /  IR TEST";
    if (cam && cam->selected) {
        char controller[24] = "Handheld";
        if (cam->id != HidNpadIdType_Handheld)
            snprintf(controller, sizeof(controller), "Player %u", (unsigned)cam->id + 1u);
        const char *mode = cam->mode == IR_IMAGE ? "Image - dim" : "Camera setup";
        snprintf(route, sizeof(route), "IR TEST  /  %s  /  %s", controller, mode);
    }
    ui_font_draw_centered(c, cx, 101, route, 17, UI_FONT_SEMIBOLD, COL_BLUE_LIGHT, 255, false);
    char text[100] = "--";
    draw_light_map(c, cam);
    if (h->status == HR_OK) snprintf(text, sizeof(text), "%u", h->bpm);
    ui_font_draw_centered(c, cx, 130, text, 82, UI_FONT_BOLD, COL_WHITE, 255, true);
    ui_font_draw_centered(c, cx, 218, "ESTIMATED BPM", 15, UI_FONT_BOLD, COL_MUTED, 255, false);
    Rgb tone = h->status == HR_OK ? COL_GREEN_LIGHT :
               h->status == HR_WEAK || h->status >= HR_UNAVAILABLE ? COL_AMBER : COL_SKY;
    if (cam && cam->running && cam->quality >= IR_FLAT) tone = COL_AMBER;
    const char *status_line = pulse_status(cam, h);
    char zone_status[96];
    HeartZoneRange z2;
    if (h->status == HR_OK && heart_zone2_range(&vm->workout->settings.profile, &z2)) {
        HeartZone zone = heart_zone2_classify(&vm->workout->settings.profile, h->bpm);
        snprintf(zone_status, sizeof(zone_status), "%s  *  %s (%u-%u)",
                 status_line, heart_zone2_label(zone), (unsigned)z2.low_bpm, (unsigned)z2.high_bpm);
        status_line = zone_status;
        if (zone == HR_ZONE_BELOW) tone = COL_SKY;
        else if (zone == HR_ZONE_ABOVE) tone = COL_AMBER;
    }
    ui_font_draw_centered(c, cx, 252, status_line, 19, UI_FONT_SEMIBOLD, tone, 255, false);
    uint8_t trace_a = 180;
    if (cam && cam->running)
        trace_a = (uint8_t)(clampf(anim ? anim->pulse.value : 1.0f, 0.0f, 1.0f) * 255.0f + 0.5f);
    else if (h->status == HR_OK) trace_a = 255;
    else if (h->status == HR_IDLE) trace_a = 115;
    draw_pulse_wave(c, 698, 296, 520, 128, h, cam, 255, trace_a);
    if (h->error) snprintf(text, sizeof(text), "IR error 0x%08X  *  %u frames", (unsigned)h->error, h->samples);
    else if (h->samples && cam) {
        char fps[20] = "-- fps";
        if (cam->fps) snprintf(fps, sizeof(fps), "%u fps", cam->fps);
        snprintf(text, sizeof(text), "IR %.3f  *  %s  *  %u%% near white", (double)h->raw, fps, cam->clipped_pct);
    }
    else if (h->status == HR_IDLE) snprintf(text, sizeof(text), "Press A or tap Start test");
    else snprintf(text, sizeof(text), "0 frames  *  %s", cam && cam->running ? "Starting" : "Test stopped");
    ui_font_draw(c, 698, 438, text, 16, UI_FONT_SEMIBOLD, COL_MUTED, 255, 398, false);
    if (cam && cam->running && h->samples) {
        uint64_t elapsed = vm->now_ms >= cam->started_ms ? vm->now_ms - cam->started_ms : 0;
        snprintf(text, sizeof(text), "Live %us", (unsigned)(elapsed / 1000));
        ui_font_draw(c, 1126, 438, text, 16, UI_FONT_BOLD, COL_SKY, 255, 95, true);
    }
    const char *help = "Rest your thumb lightly over the dark window at the bottom of the right Joy-Con and hold still.";
    if (h->status == HR_OK)
        help = "The graph shows the last four seconds of filtered IR light. Press A to take another reading.";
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
            help = "Place the pad of your thumb lightly over the window. The flatline will start beating until BPM is locked.";
        else if (cam->quality == IR_SLOW)
            help = "The camera is updating too slowly. Press A to retry.";
        else help = "Keep your thumb still with light contact. Checks run continuously until a steady heartbeat pattern locks your BPM.";
    }
    ui_font_draw_wrapped(c, 698, 489, 515, 3, 23, help, 17, UI_FONT_REGULAR, COL_WHITE, 245, false);
    if (cam && cam->running) {
        action(c, HEART_STOP_X, SUB_BTN_Y, HEART_STOP_W, SUB_BTN_H, "Stop test", COL_DANGER, 19);
    } else {
        ui_font_draw(c, 698, 595, "Test readings are discarded.", 16, UI_FONT_REGULAR, COL_DIM, 255, 285, false);
    }
    action(c, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H, "Back", COL_BTN, 19);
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

// Restrict moving rows to a sub-surface. Text as well as shapes is clipped
// by the existing blitters, without a second screen-sized framebuffer.
static Canvas list_surface(Canvas *c, int y, int height) {
    if (y >= c->h) return (Canvas){0};
    Canvas rows = *c;
    rows.fb += y * c->stride;
    rows.h = height < c->h - y ? height : c->h - y;
    return rows;
}

static void scroll_thumb(Canvas *c, int x, int y, int height, unsigned count, unsigned visible, float offset) {
    if (count <= visible) return;
    int h = (int)(height * visible / count);
    if (h < 18) h = 18;
    int top = (int)((height - h) * clampf(offset / (count - visible), 0, 1) + 0.5f);
    fill_round_rect(c, x, y, 5, height, 2, COL_WHITE, 28);
    fill_round_rect(c, x, y + top, 5, h, 2, COL_BLUE_LIGHT, 232);
}

static void list_title(Canvas *c, const char *title, const char *sub) {
    panel(c, SUB_X, SUB_Y - 8, SUB_W, SUB_H + 8, 16, COL_CARD_DARK);
    ui_font_draw_centered(c, 640, 78, title, 26, UI_FONT_BOLD, COL_WHITE, 255, false);
    ui_font_draw_centered(c, 640, 113, sub, 16, UI_FONT_REGULAR, COL_BLUE_LIGHT, 255, false);
}

static void draw_events_screen(Canvas *c, const UiViewModel *vm, float offset) {
    const EventList *pool = &vm->workout->event_pool;
    char heading[56];
    snprintf(heading, sizeof(heading), "Customize Events (%u)", (unsigned)pool->count);
    list_title(c, heading, "Add or edit directly on Switch, or edit sdmc:/switch/nxbiketracker/events.txt");
    Canvas rows = list_surface(c, SUB_LIST_Y0, SUB_VISIBLE * SUB_ROW_DY - 8);
    unsigned first = (unsigned)offset;
    for (unsigned i = first; i < pool->count && i <= first + SUB_VISIBLE && rows.fb; ++i) {
        int ry = (int)(i * SUB_ROW_DY) - (int)(offset * SUB_ROW_DY + 0.5f);
        if (ry >= rows.h) break;
        group_box(&rows, 60, ry, SUB_W - 48, SUB_ROW_H);
        char idx[16];
        snprintf(idx, sizeof(idx), "%02u", i + 1);
        ui_font_draw_centered(&rows, 98, ry + 21, idx, 18, UI_FONT_BOLD, COL_GREEN_LIGHT, 255, true);
        const char *entry = pool->items[i];
        bool wrap = ui_font_measure(entry, 19, UI_FONT_REGULAR, false) > 880;
        if (wrap)
            ui_font_draw_wrapped(&rows, 140, ry + 9, 880, 2, 23, entry, 17,
                                 UI_FONT_REGULAR, COL_WHITE, 255, false);
        else ui_font_draw(&rows, 140, ry + 20, entry, 19, UI_FONT_REGULAR, COL_WHITE, 255, 880, false);
        action(&rows, EVT_EDIT_X, ry + 10, EVT_EDIT_W, 40, "Edit", COL_BTN, 16);
        if (pool->count > 1u)
            action(&rows, EVT_DEL_X, ry + 10, EVT_DEL_W, 40, "Del", (Rgb){106, 25, 28}, 16);
    }
    if (!pool->count) ui_font_draw_centered(c, 640, 320, "Reload the file or restore the default events.",
                                             20, UI_FONT_REGULAR, COL_MUTED, 255, false);
    scroll_thumb(c, 1228, SUB_LIST_Y0, rows.h, pool->count, SUB_VISIBLE, offset);
    action(c, SUB_RELOAD_X, SUB_BTN_Y, SUB_RELOAD_W, SUB_BTN_H, "Reload File", COL_BTN, 19);
    action(c, SUB_RESET_X, SUB_BTN_Y, SUB_RESET_W, SUB_BTN_H, "Reset Defaults", COL_BTN, 19);
    action(c, SUB_ADD_X, SUB_BTN_Y, SUB_ADD_W, SUB_BTN_H, "Add Event", (Rgb){27, 73, 101}, 19);
    action(c, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H, "Back", COL_GREEN, 19);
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

static void resolve_view_calendar(const UiViewModel *vm, uint16_t *out_y, uint8_t *out_m,
                                  ActivityDate *out_today, ActivityDate *out_sel) {
    ActivityDate today = activity_date_from_epoch(vm->now_epoch_sec);
    uint16_t y = (vm->activity_year >= 1970u && vm->activity_year <= 2099u) ? vm->activity_year : today.year;
    uint8_t m = (vm->activity_month >= 1u && vm->activity_month <= 12u) ? vm->activity_month : today.month;
    ActivityDate sel = activity_date_valid(vm->selected_date) ? vm->selected_date : today;
    if (out_y) *out_y = y;
    if (out_m) *out_m = m;
    if (out_today) *out_today = today;
    if (out_sel) *out_sel = sel;
}

static void format_hm_short(uint64_t total_sec, char *out, size_t cap) {
    uint64_t mins = total_sec / 60ULL;
    uint64_t h = mins / 60ULL;
    uint64_t m = mins % 60ULL;
    if (h > 0ULL && m > 0ULL) snprintf(out, cap, "%lluh %llum", (unsigned long long)h, (unsigned long long)m);
    else if (h > 0ULL) snprintf(out, cap, "%lluh", (unsigned long long)h);
    else snprintf(out, cap, "%llum", (unsigned long long)m);
}

static void format_kcal_whole(uint32_t kcal_tenths, char *out, size_t cap) {
    unsigned kcal = (unsigned)((kcal_tenths + 5u) / 10u);
    snprintf(out, cap, "%u kcal", kcal);
}

static void format_date_long(ActivityDate d, char *out, size_t cap) {
    uint8_t dow = activity_day_of_week(d);
    snprintf(out, cap, "%s %u %s %u", activity_weekday_short(dow),
             (unsigned)d.day, activity_month_short(d.month), (unsigned)d.year);
}

static Rgb grid_cell_color(const ActivityDayRecord *rec, ActivityMetric metric) {
    uint8_t lvl = metric == ACT_METRIC_KCAL ? rec->kcal_level : rec->time_level;
    if (lvl == 0u) return rec->is_weekend ? COL_GRID_WEEKEND : COL_GRID_EMPTY;
    if (metric == ACT_METRIC_KCAL) {
        return lvl == 3u ? COL_KCAL_L3 : (lvl == 2u ? COL_KCAL_L2 : COL_KCAL_L1);
    }
    return lvl == 3u ? COL_TIME_L3 : (lvl == 2u ? COL_TIME_L2 : COL_TIME_L1);
}

static void draw_grid_orb(Canvas *c, const ActivityDayRecord *rec, ActivityMetric metric,
                          ActivityDate today, ActivityDate selected, float cx, float cy,
                          float size, float radius, float alpha, float num_alpha) {
    if (size <= 1.0f || alpha <= 0.01f) return;
    int x = (int)(cx - size * 0.5f + 0.5f);
    int y = (int)(cy - size * 0.5f + 0.5f);
    int sz = (int)(size + 0.5f);
    uint8_t a = (uint8_t)(clampf(alpha, 0.0f, 1.0f) * 255.0f + 0.5f);
    Rgb fill = grid_cell_color(rec, metric);
    fill_round_rect(c, x, y, sz, sz, radius, fill, a);

    if (activity_date_compare(rec->date, today) == 0) {
        stroke_round_rect(c, x, y, sz, sz, radius, 2, COL_WHITE, a);
    }
    if (activity_date_compare(rec->date, selected) == 0) {
        stroke_round_rect(c, x - 3, y - 3, sz + 6, sz + 6, radius + 3.0f, 2, COL_SKY, a);
    }
    if (num_alpha > 0.02f) {
        uint8_t lvl = metric == ACT_METRIC_KCAL ? rec->kcal_level : rec->time_level;
        Rgb txt_col = lvl >= 2u ? (metric == ACT_METRIC_KCAL && lvl == 3u ? COL_BLACK : COL_WHITE)
                                : (rec->is_weekend ? COL_MUTED : COL_WHITE);
        uint8_t na = (uint8_t)(clampf(num_alpha * alpha, 0.0f, 1.0f) * 255.0f + 0.5f);
        char dnum[4];
        snprintf(dnum, sizeof(dnum), "%u", (unsigned)rec->date.day);
        ui_font_draw_centered(c, (int)(cx + 0.5f), (int)(cy - 7.5f + 0.5f), dnum, 15,
                              UI_FONT_BOLD, txt_col, na, true);
    }
}

static void draw_activity_grid(Canvas *c, const GridLayout *g, const UiViewModel *vm, float morph,
                               uint16_t year, uint8_t month, ActivityDate today,
                               ActivityDate selected, const ActivityDayRecord grid[ACTIVITY_GRID_DAYS],
                               ActivityDate grid_start) {
    if (g->draw_box) group_box(c, g->box_x, g->box_y, g->box_w, g->box_h);
    float t = clampf(morph, 0.0f, 1.0f);
    ActivityMetric metric = vm->activity_metric;
    uint8_t dim = activity_days_in_month(year, month);
    ActivityDate month_end = {year, month, dim};
    uint8_t first_dow = activity_day_of_week((ActivityDate){year, month, 1});
    uint8_t first_col = activity_first_month_col(grid_start, year, month);
    float gh_rad = g->gh_cell >= 34 ? 7.0f : 6.0f;
    float m_rad = (float)g->m_orb * 0.5f;

    // Month weekday headers (fade out as morph -> 1)
    float m_hdr_a = clampf(1.0f - t * 2.5f, 0.0f, 1.0f);
    if (m_hdr_a > 0.01f) {
        static const char *const WDAYS[7] = {"M", "T", "W", "T", "F", "S", "S"};
        uint8_t ha = (uint8_t)(m_hdr_a * 255.0f + 0.5f);
        for (int col = 0; col < 7; ++col) {
            int cx = g->m_x0 + col * g->m_col_w + g->m_col_w / 2;
            ui_font_draw_centered(c, cx, g->hdr_y, WDAYS[col], 14, UI_FONT_BOLD, COL_MUTED, ha, false);
        }
    }

    // GitHub axis labels (fade in after t > 0.45)
    float gh_lbl_a = clampf((t - 0.45f) / 0.55f, 0.0f, 1.0f);
    if (gh_lbl_a > 0.01f) {
        static const char *const ROW_LBL[7] = {"M", "", "W", "", "F", "", "S"};
        uint8_t la = (uint8_t)(gh_lbl_a * 255.0f + 0.5f);
        for (int row = 0; row < 7; ++row) {
            if (ROW_LBL[row][0]) {
                int cy = g->gh_y0 + row * g->gh_pitch + g->gh_cell / 2 - 7;
                ui_font_draw(c, g->gh_day_lbl_x, cy, ROW_LBL[row], 13, UI_FONT_BOLD, COL_MUTED, la, 0, false);
            }
        }
        int last_end_x = -100;
        for (int col = 0; col < ACTIVITY_GRID_WEEKS; ++col) {
            ActivityDate wstart = activity_date_add_days(grid_start, col * 7);
            uint8_t show_m = 0;
            uint16_t show_y = 0;
            if (col == 0) {
                show_m = wstart.month;
                show_y = wstart.year;
            } else {
                for (int r = 0; r < 7; ++r) {
                    ActivityDate d = activity_date_add_days(wstart, r);
                    if (activity_date_compare(d, month_end) <= 0 && d.day == 1u) {
                        show_m = d.month;
                        show_y = d.year;
                        break;
                    }
                }
            }
            if (show_m) {
                int lx = g->gh_x0 + col * g->gh_pitch;
                if (lx >= last_end_x + 8) {
                    const char *mstr = activity_month_short(show_m);
                    bool is_cur = (show_y == year && show_m == month);
                    ui_font_draw(c, lx, g->hdr_y, mstr, 13, is_cur ? UI_FONT_BOLD : UI_FONT_SEMIBOLD,
                                 is_cur ? COL_WHITE : COL_MUTED, la, 0, false);
                    last_end_x = lx + ui_font_measure(mstr, 13, UI_FONT_BOLD, false);
                }
            }
        }
    }

    // Prior-week cells stagger-spawn as t rises from 0 -> 1
    if (t > 0.02f) {
        int max_dist = first_col > 0u ? (int)first_col : 1;
        for (int col = 0; col < ACTIVITY_GRID_WEEKS; ++col) {
            for (int row = 0; row < 7; ++row) {
                int idx = col * 7 + row;
                const ActivityDayRecord *rec = &grid[idx];
                if (activity_date_compare(rec->date, month_end) > 0) continue;
                if (rec->date.year == year && rec->date.month == month) continue;
                int dist = (int)first_col - col;
                if (dist < 1) dist = 1;
                float norm = clampf((float)dist / (float)max_dist, 0.0f, 1.0f);
                float spawn = 0.20f + norm * 0.32f;
                float lt = clampf((t - spawn) / (1.0f - spawn), 0.0f, 1.0f);
                if (lt > 0.01f) {
                    float inv = 1.0f - lt;
                    float scale = 1.0f - inv * inv * inv;
                    float sz = (float)g->gh_cell * scale;
                    float cx = (float)(g->gh_x0 + col * g->gh_pitch) + (float)g->gh_cell * 0.5f;
                    float cy = (float)(g->gh_y0 + row * g->gh_pitch) + (float)g->gh_cell * 0.5f;
                    float rad = sz * 0.5f + (gh_rad - sz * 0.5f) * lt;
                    draw_grid_orb(c, rec, metric, today, selected, cx, cy, sz, rad, lt, 0.0f);
                }
            }
        }
    }

    // Displayed-month orbs glide between Month calendar circles and GitHub squares
    float num_a = clampf(1.0f - t * 2.5f, 0.0f, 1.0f);
    for (int col = 0; col < ACTIVITY_GRID_WEEKS; ++col) {
        for (int row = 0; row < 7; ++row) {
            int idx = col * 7 + row;
            const ActivityDayRecord *rec = &grid[idx];
            if (rec->date.year != year || rec->date.month != month) continue;
            int slot = (int)first_dow + (int)rec->date.day - 1;
            int mcol = slot % 7;
            int mrow = slot / 7;
            float m_cx = (float)(g->m_x0 + mcol * g->m_col_w) + (float)g->m_col_w * 0.5f;
            float m_cy = (float)(g->m_y0 + mrow * g->m_row_pitch) + (float)g->m_orb * 0.5f;
            float gh_cx = (float)(g->gh_x0 + col * g->gh_pitch) + (float)g->gh_cell * 0.5f;
            float gh_cy = (float)(g->gh_y0 + row * g->gh_pitch) + (float)g->gh_cell * 0.5f;
            float cx = m_cx + (gh_cx - m_cx) * t;
            float cy = m_cy + (gh_cy - m_cy) * t;
            float sz = (float)g->m_orb + ((float)g->gh_cell - (float)g->m_orb) * t;
            float rad = m_rad + (gh_rad - m_rad) * t;
            draw_grid_orb(c, rec, metric, today, selected, cx, cy, sz, rad, 1.0f, num_a);
        }
    }

    // Legend row at bottom of grid
    int ly = g->legend_y;
    int lx = g->gh_day_lbl_x;
    ui_font_draw(c, lx, ly + 1, "Less", 13, UI_FONT_REGULAR, COL_MUTED, 235, 0, false);
    const Rgb swatches[4] = {
        COL_GRID_EMPTY,
        metric == ACT_METRIC_KCAL ? COL_KCAL_L1 : COL_TIME_L1,
        metric == ACT_METRIC_KCAL ? COL_KCAL_L2 : COL_TIME_L2,
        metric == ACT_METRIC_KCAL ? COL_KCAL_L3 : COL_TIME_L3,
    };
    for (int i = 0; i < 4; ++i) {
        fill_round_rect(c, lx + 40 + i * 20, ly, 15, 15, 3.5f, swatches[i], 255);
    }
    ui_font_draw(c, lx + 124, ly + 1, "More", 13, UI_FONT_REGULAR, COL_MUTED, 235, 0, false);
    stroke_round_rect(c, lx + 178, ly, 15, 15, 3.5f, 2, COL_WHITE, 255);
    ui_font_draw(c, lx + 200, ly + 1, "Today", 13, UI_FONT_REGULAR, COL_MUTED, 235, 0, false);
    stroke_round_rect(c, lx + 258, ly, 15, 15, 3.5f, 2, COL_SKY, 255);
    ui_font_draw(c, lx + 280, ly + 1, "Selected", 13, UI_FONT_REGULAR, COL_MUTED, 235, 0, false);
    const char *tap_hint = g->draw_box ? "Tap any day to log or edit" : "Tap any day to log";
    int tw = ui_font_measure(tap_hint, 13, UI_FONT_REGULAR, false);
    ui_font_draw(c, g->box_x + g->box_w - 14 - tw, ly + 1, tap_hint, 13,
                 UI_FONT_REGULAR, COL_DIM, 235, 0, false);
}

static void draw_activity_left_card(Canvas *c, const UiViewModel *vm, uint16_t year, uint8_t month,
                                    ActivityDate today, ActivityDate selected,
                                    const ActivityMonthSummary *ms, const ActivityDayRecord *sel_rec) {
    const WorkoutSettings *s = &vm->workout->settings;
    bool is_kcal = vm->activity_metric == ACT_METRIC_KCAL;
    Rgb accent = is_kcal ? COL_AMBER : COL_GREEN_LIGHT;
    group_box(c, ACT_LEFT_X, ACT_LEFT_Y, ACT_LEFT_W, ACT_LEFT_H);

    // Month navigation row
    action(c, ACT_PREV_X, ACT_NAV_Y, ACT_NAV_W, ACT_NAV_H, "<", COL_BTN, 20);
    char mtitle[32];
    snprintf(mtitle, sizeof(mtitle), "%s %u", activity_month_name(month), (unsigned)year);
    ui_font_draw_centered(c, ACT_MONTH_LBL_X + ACT_MONTH_LBL_W / 2, ACT_NAV_Y + 10,
                          mtitle, 19, UI_FONT_BOLD, COL_WHITE, 255, false);
    action(c, ACT_NEXT_X, ACT_NAV_Y, ACT_NAV_W, ACT_NAV_H, ">", COL_BTN, 20);

    // Metric toggle (Time | Calories)
    action(c, ACT_METRIC_TIME_X, ACT_METRIC_Y, ACT_METRIC_W, ACT_METRIC_H, "Time",
           !is_kcal ? COL_GREEN : COL_BTN, 17);
    action(c, ACT_METRIC_KCAL_X, ACT_METRIC_Y, ACT_METRIC_W, ACT_METRIC_H, "Calories",
           is_kcal ? (Rgb){168, 96, 12} : COL_BTN, 17);

    // Monthly totals
    char hero[40], sub[80], goal_line[80];
    char hm_buf[24], kc_buf[24];
    format_hm_short(ms->total_sec, hm_buf, sizeof(hm_buf));
    format_kcal_whole(ms->total_kcal_tenths, kc_buf, sizeof(kc_buf));
    if (is_kcal) {
        snprintf(hero, sizeof(hero), "%s", kc_buf);
        snprintf(sub, sizeof(sub), "%s active  *  %u active %s", hm_buf,
                 (unsigned)ms->active_days, ms->active_days == 1u ? "day" : "days");
        snprintf(goal_line, sizeof(goal_line), "Goal %u kcal/day  *  %u %s met",
                 (unsigned)s->daily_kcal_goal, (unsigned)ms->kcal_goal_days,
                 ms->kcal_goal_days == 1u ? "day" : "days");
    } else {
        snprintf(hero, sizeof(hero), "%s", hm_buf);
        snprintf(sub, sizeof(sub), "%s  *  %u active %s", kc_buf,
                 (unsigned)ms->active_days, ms->active_days == 1u ? "day" : "days");
        snprintf(goal_line, sizeof(goal_line), "Goal %um/day  *  %u %s met",
                 (unsigned)s->daily_time_goal_min, (unsigned)ms->time_goal_days,
                 ms->time_goal_days == 1u ? "day" : "days");
    }
    ui_font_draw(c, 76, 266, hero, 34, UI_FONT_BOLD, COL_WHITE, 255, 328, true);
    ui_font_draw(c, 76, 310, sub, 15, UI_FONT_REGULAR, COL_MUTED, 255, 328, false);
    ui_font_draw(c, 76, 336, goal_line, 15, UI_FONT_SEMIBOLD, accent, 255, 328, false);

    // Monthly active-days progress bar
    fill_round_rect(c, 76, 366, 328, 10, 5.0f, COL_INSET, 255);
    uint8_t goal_days = is_kcal ? ms->kcal_goal_days : ms->time_goal_days;
    int fill_w = ms->days_in_month ? (int)((328u * (unsigned)goal_days) / (unsigned)ms->days_in_month) : 0;
    if (goal_days > 0u && fill_w < 10) fill_w = 10;
    if (fill_w > 328) fill_w = 328;
    if (fill_w > 0) fill_round_rect(c, 76, 366, fill_w, 10, 5.0f, accent, 255);
    char bar_lbl[64];
    snprintf(bar_lbl, sizeof(bar_lbl), "%u / %u days hit %s goal",
             (unsigned)goal_days, (unsigned)ms->days_in_month, is_kcal ? "calorie" : "time");
    ui_font_draw(c, 76, 383, bar_lbl, 14, UI_FONT_REGULAR, COL_DIM, 235, 328, false);

    // Selected day quick summary box
    fill_round_rect(c, 76, 412, 328, 132, 10, (Rgb){16, 19, 23}, 255);
    stroke_round_rect(c, 76, 412, 328, 132, 10, 1, COL_SKY, 90);
    char dstr[40];
    format_date_long(selected, dstr, sizeof(dstr));
    ui_font_draw(c, 92, 424, dstr, 17, UI_FONT_BOLD, COL_WHITE, 255, 224, false);
    if (activity_date_compare(selected, today) == 0) {
        fill_round_rect(c, 326, 422, 64, 22, 11, COL_SKY, 48);
        ui_font_draw_centered(c, 358, 427, "TODAY", 12, UI_FONT_BOLD, COL_SKY, 255, false);
    }
    if (sel_rec->total_sec > 0u || sel_rec->total_kcal_tenths > 0u) {
        char dhm[24], dkc[24], dline[72];
        format_hm_short(sel_rec->total_sec, dhm, sizeof(dhm));
        format_kcal_whole(sel_rec->total_kcal_tenths, dkc, sizeof(dkc));
        snprintf(dline, sizeof(dline), "%s  *  %s", dhm, dkc);
        ui_font_draw(c, 92, 456, dline, 21, UI_FONT_BOLD, accent, 255, 300, true);
        snprintf(dline, sizeof(dline), "%u %s  *  %u manual %s",
                 (unsigned)sel_rec->ride_count, sel_rec->ride_count == 1u ? "ride" : "rides",
                 (unsigned)sel_rec->manual_count, sel_rec->manual_count == 1u ? "log" : "logs");
        ui_font_draw(c, 92, 488, dline, 15, UI_FONT_REGULAR, COL_MUTED, 255, 300, false);
    } else {
        ui_font_draw(c, 92, 460, "No activity logged", 18, UI_FONT_SEMIBOLD, COL_MUTED, 255, 300, false);
        ui_font_draw(c, 92, 488, "Tap day or press A to log", 15, UI_FONT_REGULAR, COL_DIM, 235, 300, false);
    }
    ui_font_draw(c, 92, 518, "A: Open Day Detail  *  ZL: Log Entry", 13, UI_FONT_REGULAR, COL_BLUE_LIGHT, 235, 300, false);
}

typedef struct {
    bool is_manual;
    uint32_t entry_id;
    char title[48];
    char subtitle[72];
    char right_top[28];
    char right_sub[28];
} DayRowItem;

static unsigned collect_day_rows(const WorkoutState *w, const ActivityLog *log, ActivityDate date,
                                 DayRowItem *out, unsigned cap) {
    unsigned n = 0;
    if (w) {
        uint16_t hc = w->history.count > WORKOUT_MAX_HISTORY ? WORKOUT_MAX_HISTORY : w->history.count;
        for (uint16_t i = 0; i < hc && n < cap; i++) {
            const RideHistoryItem *it = &w->history.items[i];
            if (it->timestamp_sec == 0ULL) continue;
            if (activity_date_compare(activity_date_from_epoch(it->timestamp_sec), date) != 0) continue;
            DayRowItem *r = &out[n++];
            memset(r, 0, sizeof(*r));
            r->is_manual = false;
            snprintf(r->title, sizeof(r->title), "%s%s",
                     it->mode == WORKOUT_MODE_INTERVALS ? "Intervals" : "Zone 2 Steady",
                     it->completed_naturally ? "" : " (Early)");
            char dt[24];
            format_epoch_short(it->timestamp_sec, dt, sizeof(dt));
            if (it->pulse.readings) {
                snprintf(r->subtitle, sizeof(r->subtitle), "%s  *  %u avg / %u peak BPM",
                         dt, (unsigned)it->pulse.mean_bpm, (unsigned)it->pulse.peak_bpm);
            } else {
                snprintf(r->subtitle, sizeof(r->subtitle), "%s  *  Recorded ride", dt);
            }
            workout_format_duration(it->active_sec, false, r->right_top, sizeof(r->right_top));
            if (it->pulse.kcal_tenths > 0u) {
                format_kcal_whole(it->pulse.kcal_tenths, r->right_sub, sizeof(r->right_sub));
            } else {
                snprintf(r->right_sub, sizeof(r->right_sub), "-- kcal");
            }
        }
    }
    if (log) {
        uint16_t lc = log->count > ACTIVITY_MAX_ENTRIES ? ACTIVITY_MAX_ENTRIES : log->count;
        for (uint16_t i = 0; i < lc && n < cap; i++) {
            const ActivityEntry *e = &log->items[i];
            if (activity_date_compare(e->date, date) != 0) continue;
            DayRowItem *r = &out[n++];
            memset(r, 0, sizeof(*r));
            r->is_manual = true;
            r->entry_id = e->id;
            snprintf(r->title, sizeof(r->title), "%s", activity_mode_label(e->mode));
            snprintf(r->subtitle, sizeof(r->subtitle), "Manual calorie & time entry");
            format_hm_short((uint64_t)e->duration_min * 60ULL, r->right_top, sizeof(r->right_top));
            format_kcal_whole(e->kcal_tenths, r->right_sub, sizeof(r->right_sub));
        }
    }
    return n;
}

static void draw_day_detail_modal(Canvas *c, const UiViewModel *vm, ActivityDate today,
                                  ActivityDate selected) {
    const WorkoutState *w = vm->workout;
    const WorkoutSettings *s = &w->settings;
    fill_rect(c, 0, 0, c->w, c->h - 60, COL_BLACK, 192);
    panel(c, DD_X, DD_Y, DD_W, DD_H, 18, COL_CARD_DARK);
    stroke_round_rect(c, DD_X, DD_Y, DD_W, DD_H, 18, 1, COL_SKY, 110);

    char title[48];
    format_date_long(selected, title, sizeof(title));
    ui_font_draw(c, DD_X + 32, DD_Y + 20, title, 26, UI_FONT_BOLD, COL_WHITE, 255, 560, false);
    bool is_future = vm->now_epoch_sec > 0ULL && activity_date_compare(selected, today) > 0;
    const char *badge = activity_date_compare(selected, today) == 0 ? "TODAY" :
                        (is_future ? "UPCOMING" : (activity_is_weekend(selected) ? "WEEKEND" : "DAY LOG"));
    Rgb bcol = activity_date_compare(selected, today) == 0 ? COL_SKY :
               (is_future ? COL_AMBER : COL_GREEN_LIGHT);
    int bw = ui_font_measure(badge, 14, UI_FONT_BOLD, false) + 28;
    fill_round_rect(c, DD_X + DD_W - 32 - bw, DD_Y + 22, bw, 28, 14, bcol, 44);
    ui_font_draw_centered(c, DD_X + DD_W - 32 - bw / 2, DD_Y + 29, badge, 14, UI_FONT_BOLD, bcol, 255, false);

    ActivityDayRecord rec;
    activity_resolve_day(selected, &w->history, vm->activity,
                         s->daily_time_goal_min, s->daily_kcal_goal, &rec);

    // Combined Time & Calorie Goal Strip
    group_box(c, DD_X + 32, DD_Y + 62, DD_W - 64, 76);
    char hm[24], kc[24], line[72];
    format_hm_short(rec.total_sec, hm, sizeof(hm));
    format_kcal_whole(rec.total_kcal_tenths, kc, sizeof(kc));
    snprintf(line, sizeof(line), "Time: %s / %um%s", hm, (unsigned)s->daily_time_goal_min,
             rec.time_goal_met ? "  (Met)" : "");
    ui_font_draw(c, DD_X + 52, DD_Y + 76, line, 18, UI_FONT_BOLD,
                 rec.time_goal_met ? COL_GREEN_LIGHT : COL_WHITE, 255, 350, true);
    float tf = s->daily_time_goal_min ? clampf((float)rec.total_sec / ((float)s->daily_time_goal_min * 60.0f), 0.0f, 1.0f) : 0.0f;
    fill_round_rect(c, DD_X + 52, DD_Y + 110, 344, 10, 5.0f, COL_INSET, 255);
    if (tf > 0.0f) fill_round_rect(c, DD_X + 52, DD_Y + 110, (int)(344.0f * tf + 0.5f), 10, 5.0f, COL_GREEN_HI, 255);

    snprintf(line, sizeof(line), "Calories: %s / %u%s", kc, (unsigned)s->daily_kcal_goal,
             rec.kcal_goal_met ? "  (Met)" : "");
    ui_font_draw(c, DD_X + 436, DD_Y + 76, line, 18, UI_FONT_BOLD,
                 rec.kcal_goal_met ? COL_AMBER : COL_WHITE, 255, 360, true);
    float kf = s->daily_kcal_goal ? clampf((float)rec.total_kcal_tenths / ((float)s->daily_kcal_goal * 10.0f), 0.0f, 1.0f) : 0.0f;
    fill_round_rect(c, DD_X + 436, DD_Y + 110, 344, 10, 5.0f, COL_INSET, 255);
    if (kf > 0.0f) fill_round_rect(c, DD_X + 436, DD_Y + 110, (int)(344.0f * kf + 0.5f), 10, 5.0f, COL_AMBER, 255);

    // Entries list
    DayRowItem rows_data[64];
    unsigned count = collect_day_rows(w, vm->activity, selected, rows_data, 64);
    snprintf(line, sizeof(line), "Logged Entries (%u)", count);
    ui_font_draw(c, DD_X + 32, DD_Y + 150, line, 16, UI_FONT_BOLD, COL_BLUE_LIGHT, 255, 400, false);

    if (count == 0u) {
        group_box(c, DD_X + 32, DD_LIST_Y0, DD_W - 64, 248);
        ui_font_draw_centered(c, DD_X + DD_W / 2, DD_LIST_Y0 + 90,
                              "No rides or calorie logs for this day", 20, UI_FONT_SEMIBOLD, COL_MUTED, 255, false);
        ui_font_draw_centered(c, DD_X + DD_W / 2, DD_LIST_Y0 + 128,
                              is_future ? "Entries can only be logged for today or past dates."
                                        : "Use + Log Entry or Quick Log below to record activity.",
                              16, UI_FONT_REGULAR, COL_DIM, 235, false);
    } else {
        unsigned first = first_visible(vm->day_detail_scroll, count, UI_DAY_DETAIL_ROWS);
        for (unsigned i = 0; i < UI_DAY_DETAIL_ROWS && first + i < count; ++i) {
            const DayRowItem *r = &rows_data[first + i];
            int ry = DD_LIST_Y0 + (int)i * DD_ROW_DY;
            group_box(c, DD_X + 32, ry, DD_W - 64, DD_ROW_H);
            Rgb pcol = r->is_manual ? COL_SKY : COL_GREEN_HI;
            fill_round_rect(c, DD_X + 46, ry + 15, 58, 26, 13, pcol, 44);
            ui_font_draw_centered(c, DD_X + 75, ry + 21, r->is_manual ? "LOG" : "RIDE", 13,
                                  UI_FONT_BOLD, pcol, 255, false);
            ui_font_draw(c, DD_X + 118, ry + 8, r->title, 18, UI_FONT_SEMIBOLD, COL_WHITE, 255, 360, false);
            ui_font_draw(c, DD_X + 118, ry + 32, r->subtitle, 14, UI_FONT_REGULAR, COL_MUTED, 255, 380, false);
            int rx_right = r->is_manual ? (DD_EDIT_X - 18) : (DD_X + DD_W - 48);
            int tw1 = ui_font_measure(r->right_top, 18, UI_FONT_BOLD, true);
            int tw2 = ui_font_measure(r->right_sub, 14, UI_FONT_SEMIBOLD, true);
            ui_font_draw(c, rx_right - tw1, ry + 8, r->right_top, 18, UI_FONT_BOLD, COL_GREEN_LIGHT, 255, 0, true);
            ui_font_draw(c, rx_right - tw2, ry + 32, r->right_sub, 14, UI_FONT_SEMIBOLD, COL_AMBER, 255, 0, true);
            if (r->is_manual) {
                action(c, DD_EDIT_X, ry + 8, DD_EDIT_W, 40, "Edit", COL_BTN, 16);
                action(c, DD_DEL_X, ry + 8, DD_DEL_W, 40, "Del", (Rgb){106, 25, 28}, 16);
            }
        }
        scroll_thumb(c, DD_X + DD_W - 22, DD_LIST_Y0, UI_DAY_DETAIL_ROWS * DD_ROW_DY - 8,
                     count, UI_DAY_DETAIL_ROWS, (float)first);
    }

    // Action row
    char quick_lbl[48];
    snprintf(quick_lbl, sizeof(quick_lbl), "Quick Log %um / %u kcal",
             (unsigned)s->daily_time_goal_min, (unsigned)s->daily_kcal_goal);
    action(c, DD_ADD_X, DD_BTN_Y, DD_ADD_W, DD_BTN_H, "+ Log Entry",
           is_future ? COL_INSET : COL_GREEN, 18);
    action(c, DD_QUICK_X, DD_BTN_Y, DD_QUICK_W, DD_BTN_H, quick_lbl,
           is_future ? COL_INSET : (Rgb){27, 73, 101}, 17);
    action(c, DD_CLOSE_X, DD_BTN_Y, DD_CLOSE_W, DD_BTN_H, "Close", COL_BTN, 18);
}

static void draw_modal_stepper(Canvas *c, int x, int y, int w, int h, int minus_x, int btn_w,
                               int val_x, int val_w, int plus_x, const char *label,
                               const char *value, bool focused) {
    ui_font_draw(c, x + 8, y + (h - 19) / 2, label, 19, UI_FONT_SEMIBOLD,
                 focused ? COL_GREEN_LIGHT : COL_WHITE, 255, minus_x - x - 16, false);
    int box_w = plus_x + btn_w - minus_x;
    fill_round_rect(c, minus_x, y, box_w, h, 7, COL_INSET, 255);
    stroke_round_rect(c, minus_x, y, box_w, h, 7, 1, COL_BORDER, 255);
    fill_rect(c, minus_x + btn_w, y + 7, 1, h - 14, COL_BORDER, 255);
    fill_rect(c, plus_x, y + 7, 1, h - 14, COL_BORDER, 255);
    ui_font_draw_centered(c, minus_x + btn_w / 2, y + (h - 24) / 2, "-", 24, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
    ui_font_draw_centered(c, plus_x + btn_w / 2, y + (h - 24) / 2, "+", 24, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
    ui_font_draw_centered(c, val_x + val_w / 2, y + (h - 19) / 2, value, 19, UI_FONT_SEMIBOLD, COL_WHITE, 255, true);
    if (focused) focus_ring(c, x, y, w, h, 1.0f);
}

static void draw_manual_entry_modal(Canvas *c, const UiViewModel *vm) {
    const WorkoutState *w = vm->workout;
    const WorkoutSettings *s = &w->settings;
    fill_rect(c, 0, 0, c->w, c->h - 60, COL_BLACK, 204);
    panel(c, ME_X, ME_Y, ME_W, ME_H, 18, COL_CARD_DARK);
    stroke_round_rect(c, ME_X, ME_Y, ME_W, ME_H, 18, 1, COL_GREEN_LIGHT, 110);

    const char *title = vm->edit_entry_id ? "Edit Calorie & Time Entry" : "Log Calorie & Time Entry";
    ui_font_draw_centered(c, ME_X + ME_W / 2, ME_Y + 22, title, 25, UI_FONT_BOLD, COL_WHITE, 255, false);

    char dval[40], dur_val[24], kc_val[24];
    ActivityDate d = activity_date_valid(vm->draft_date) ? vm->draft_date : activity_date_from_epoch(vm->now_epoch_sec);
    format_date_long(d, dval, sizeof(dval));
    snprintf(dur_val, sizeof(dur_val), "%um", (unsigned)vm->draft_duration_min);
    snprintf(kc_val, sizeof(kc_val), "%u kcal", (unsigned)vm->draft_kcal);

    const char *labels[MANUAL_ROWS] = {"Date", "Activity Type", "Duration", "Calories"};
    const char *vals[MANUAL_ROWS] = {dval, activity_mode_label(vm->draft_mode), dur_val, kc_val};
    for (unsigned r = 0; r < MANUAL_ROWS; ++r) {
        int ry = ME_ROW_Y0 + (int)r * ME_ROW_DY;
        draw_modal_stepper(c, ME_ROW_X, ry, ME_ROW_W, ME_ROW_H, ME_MINUS_X, ME_BTN_W,
                           ME_VAL_X, ME_VAL_W, ME_PLUS_X, labels[r], vals[r], vm->modal_focus == r);
    }

    // Quick presets
    static const uint16_t DUR_PRE[3] = {30, 45, 60};
    static const char *const DUR_LBL[3] = {"30m", "45m", "60m"};
    for (int i = 0; i < 3; ++i) {
        bool active = vm->draft_duration_min == DUR_PRE[i];
        action(c, ME_ROW_X + i * 96, ME_PRE_Y, ME_DUR_W, ME_PRE_H, DUR_LBL[i],
               active ? COL_GREEN : COL_BTN, 16);
    }
    static const uint16_t KCAL_PRE[3] = {150, 300, 450};
    static const char *const KCAL_LBL[3] = {"150 kcal", "300 kcal", "450 kcal"};
    for (int i = 0; i < 3; ++i) {
        bool active = vm->draft_kcal == KCAL_PRE[i];
        action(c, 602 + i * 126, ME_PRE_Y, ME_KCAL_W, ME_PRE_H, KCAL_LBL[i],
               active ? (Rgb){168, 96, 12} : COL_BTN, 16);
    }

    // Live day preview or inline error
    if (vm->modal_error[0]) {
        fill_round_rect(c, ME_ROW_X, 442, ME_ROW_W, 84, 10, (Rgb){72, 22, 24}, 255);
        stroke_round_rect(c, ME_ROW_X, 442, ME_ROW_W, 84, 10, 1, COL_RED, 210);
        ui_font_draw_centered(c, ME_X + ME_W / 2, 474, vm->modal_error, 18, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
    } else {
        ActivityDayRecord existing;
        activity_resolve_day(d, &w->history, vm->activity,
                             s->daily_time_goal_min, s->daily_kcal_goal, &existing);
        uint64_t new_sec = existing.total_sec + (uint64_t)vm->draft_duration_min * 60ULL;
        uint32_t new_kcal = existing.total_kcal_tenths + (uint32_t)vm->draft_kcal * 10u;
        if (vm->edit_entry_id) {
            const ActivityEntry *orig = activity_find_entry(vm->activity, vm->edit_entry_id);
            if (orig && activity_date_compare(orig->date, d) == 0) {
                uint64_t old_s = (uint64_t)orig->duration_min * 60ULL;
                new_sec = new_sec > old_s ? (new_sec - old_s) : 0ULL;
                new_kcal = new_kcal > orig->kcal_tenths ? (new_kcal - orig->kcal_tenths) : 0u;
            }
        }
        char hm[24], kc[24], l1[84], l2[96];
        format_hm_short(new_sec, hm, sizeof(hm));
        format_kcal_whole(new_kcal, kc, sizeof(kc));
        snprintf(l1, sizeof(l1), "Entry: %um  *  %u kcal  (%s)",
                 (unsigned)vm->draft_duration_min, (unsigned)vm->draft_kcal, activity_mode_label(vm->draft_mode));
        snprintf(l2, sizeof(l2), "Day total after save: %s / %um  *  %s / %u kcal",
                 hm, (unsigned)s->daily_time_goal_min, kc, (unsigned)s->daily_kcal_goal);
        fill_round_rect(c, ME_ROW_X, 442, ME_ROW_W, 84, 10, (Rgb){20, 36, 25}, 255);
        stroke_round_rect(c, ME_ROW_X, 442, ME_ROW_W, 84, 10, 1, COL_GREEN_LIGHT, 90);
        ui_font_draw_centered(c, ME_X + ME_W / 2, 458, l1, 18, UI_FONT_BOLD, COL_WHITE, 255, false);
        ui_font_draw_centered(c, ME_X + ME_W / 2, 488, l2, 16, UI_FONT_REGULAR, (Rgb){226, 243, 228}, 255, false);
    }

    action(c, ME_CANCEL_X, ME_BTN_Y, ME_CANCEL_W, ME_BTN_H, "Cancel", COL_BTN, 19);
    action(c, ME_SAVE_X, ME_BTN_Y, ME_SAVE_W, ME_BTN_H, "Save Entry", COL_GREEN, 19);
}

static void draw_goals_modal(Canvas *c, const UiViewModel *vm) {
    fill_rect(c, 0, 0, c->w, c->h - 60, COL_BLACK, 204);
    panel(c, GL_X, GL_Y, GL_W, GL_H, 18, COL_CARD_DARK);
    stroke_round_rect(c, GL_X, GL_Y, GL_W, GL_H, 18, 1, COL_AMBER, 120);
    ui_font_draw_centered(c, GL_X + GL_W / 2, GL_Y + 24, "Daily Activity Goals", 25, UI_FONT_BOLD, COL_WHITE, 255, false);
    ui_font_draw_centered(c, GL_X + GL_W / 2, GL_Y + 60,
                          "Sets 100% target for heatmap intensity & daily progress bars",
                          16, UI_FONT_REGULAR, COL_MUTED, 255, false);

    char tval[24], kval[24];
    snprintf(tval, sizeof(tval), "%u min", (unsigned)vm->draft_time_goal_min);
    snprintf(kval, sizeof(kval), "%u kcal", (unsigned)vm->draft_kcal_goal);
    draw_modal_stepper(c, GL_ROW_X, GL_ROW_Y0, GL_ROW_W, GL_ROW_H, GL_MINUS_X, GL_BTN_W,
                       GL_VAL_X, GL_VAL_W, GL_PLUS_X, "Daily Time Goal", tval, vm->modal_focus == GOALS_ROW_TIME);
    draw_modal_stepper(c, GL_ROW_X, GL_ROW_Y0 + GL_ROW_DY, GL_ROW_W, GL_ROW_H, GL_MINUS_X, GL_BTN_W,
                       GL_VAL_X, GL_VAL_W, GL_PLUS_X, "Daily Calorie Goal", kval, vm->modal_focus == GOALS_ROW_KCAL);

    action(c, GL_CANCEL_X, GL_BTN_Y, GL_CANCEL_W, GL_BTN_H, "Cancel", COL_BTN, 19);
    action(c, GL_SAVE_X, GL_BTN_Y, GL_SAVE_W, GL_BTN_H, "Save Goals", COL_GREEN, 19);
}

static void draw_history_screen(Canvas *c, const UiViewModel *vm, const UiAnimator *anim) {
    const WorkoutState *w = vm->workout;
    float offset = anim->scroll.value;
    uint16_t year = 2025;
    uint8_t month = 1;
    ActivityDate today = {2025, 1, 1}, selected = {2025, 1, 1};
    resolve_view_calendar(vm, &year, &month, &today, &selected);

    panel(c, SUB_X, SUB_Y - 8, SUB_W, SUB_H + 8, 16, COL_CARD_DARK);
    ui_font_draw(c, 60, 77, "Activity & Rides", 24, UI_FONT_BOLD, COL_WHITE, 255, 320, false);

    // 3-way view tabs: Rides | Month | GitHub
    fill_round_rect(c, HTAB_BG_X, HTAB_BG_Y, HTAB_BG_W, HTAB_BG_H, 10, (Rgb){26, 28, 32}, 255);
    stroke_round_rect(c, HTAB_BG_X, HTAB_BG_Y, HTAB_BG_W, HTAB_BG_H, 10, 1, COL_WHITE, 28);
    const int tab_x[3] = {HTAB_LIST_X, HTAB_MONTH_X, HTAB_GH_X};
    const char *tab_lbl[3] = {"Rides", "Month", "GitHub"};
    for (int i = 0; i < 3; ++i) {
        bool active = ((int)vm->history_view == i);
        if (active) fill_round_rect(c, tab_x[i], HTAB_Y, HTAB_W, HTAB_H, 7, COL_GREEN, 255);
        ui_font_draw_centered(c, tab_x[i] + HTAB_W / 2, HTAB_Y + 8, tab_lbl[i], 16,
                              UI_FONT_SEMIBOLD, active ? COL_WHITE : COL_MUTED, 255, false);
    }

    char label[144];
    if (vm->history_view == HIST_VIEW_LIST) {
        uint32_t rides, minutes;
        workout_weekly_stats(&w->history, vm->now_epoch_sec, &rides, &minutes);
        const LifetimeStats *lt = &w->history.lifetime;
        unsigned all_min = (unsigned)((lt->total_active_sec + 30ULL) / 60ULL);
        if (lt->total_rides > 0u) {
            snprintf(label, sizeof(label), "All-time: %u %s (%u min)  *  Last 7d: %u %s, %u min",
                     (unsigned)lt->total_rides, lt->total_rides == 1 ? "ride" : "rides", all_min,
                     (unsigned)rides, rides == 1 ? "ride" : "rides", (unsigned)minutes);
        } else {
            snprintf(label, sizeof(label), "%u saved  *  %u %s and %u active min in the last 7 days",
                     (unsigned)w->history.count, (unsigned)rides, rides == 1 ? "ride" : "rides", (unsigned)minutes);
        }
        ui_font_draw(c, 60, 108, label, 15, UI_FONT_REGULAR, COL_BLUE_LIGHT, 255, 790, false);
        if (!w->history.count) {
            ui_font_draw_centered(c, 640, 291, "No completed rides yet", 26, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
            ui_font_draw_centered(c, 640, 339, "Complete a ride or switch to Month / GitHub view to log calories & time.",
                                  18, UI_FONT_REGULAR, COL_MUTED, 255, false);
        } else {
            Canvas rows = list_surface(c, SUB_LIST_Y0, SUB_VISIBLE * SUB_ROW_DY - 8);
            unsigned first = (unsigned)offset;
            for (unsigned i = first; i < w->history.count && i <= first + SUB_VISIBLE && rows.fb; ++i) {
                const RideHistoryItem *it = &w->history.items[i];
                int ry = (int)(i * SUB_ROW_DY) - (int)(offset * SUB_ROW_DY + 0.5f);
                if (ry >= rows.h) break;
                group_box(&rows, 60, ry, SUB_W - 48, SUB_ROW_H);
                snprintf(label, sizeof(label), "%s%s", it->mode == WORKOUT_MODE_INTERVALS ? "Intervals" : "Zone 2 Steady",
                         it->completed_naturally ? "" : " (Ended Early)");
                ui_font_draw(&rows, 82, ry + 9, label, 19, UI_FONT_SEMIBOLD, COL_WHITE, 255, 320, false);
                char date[32];
                format_epoch_short(it->timestamp_sec, date, sizeof(date));
                if (it->quests_completed)
                    snprintf(label, sizeof(label), "%s * %u %s", date, (unsigned)it->quests_completed,
                             it->quests_completed == 1 ? "side-quest" : "side-quests");
                else snprintf(label, sizeof(label), "%s", date);
                ui_font_draw(&rows, 82, ry + 35, label, 16, UI_FONT_REGULAR, COL_MUTED, 255, 330, false);
                if (it->pulse.readings) {
                    char summary[140];
                    format_pulse_summary(&it->pulse, summary, sizeof(summary));
                    ui_font_draw(&rows, 425, ry + 22, summary, 16, UI_FONT_REGULAR, COL_BLUE_LIGHT, 255, 625, false);
                }
                char duration[24];
                workout_format_duration(it->active_sec, false, duration, sizeof(duration));
                int width = ui_font_measure(duration, 24, UI_FONT_BOLD, true);
                ui_font_draw(&rows, 1197 - width, ry + 18, duration, 24, UI_FONT_BOLD, COL_GREEN_LIGHT, 255, 0, true);
            }
            scroll_thumb(c, 1228, SUB_LIST_Y0, rows.h, w->history.count, SUB_VISIBLE, offset);
            action(c, SUB_CLEAR_X, SUB_BTN_Y, SUB_CLEAR_W, SUB_BTN_H,
                   w->clear_history_pending ? "Press Again to Clear" : "Clear History",
                   w->clear_history_pending ? COL_DANGER : (Rgb){106, 25, 28}, 19);
        }
        action(c, HIST_LOG_X, SUB_BTN_Y, HIST_LOG_W, SUB_BTN_H, "+ Log Entry", (Rgb){27, 73, 101}, 19);
        action(c, HIST_GOALS_X, SUB_BTN_Y, HIST_GOALS_W, SUB_BTN_H, "Goals", COL_BTN, 19);
        action(c, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H, "Back", COL_GREEN, 19);
    } else {
        snprintf(label, sizeof(label), "Daily calorie & time tracker  *  Combines recorded rides + manual logs");
        ui_font_draw(c, 60, 108, label, 15, UI_FONT_REGULAR, COL_BLUE_LIGHT, 255, 790, false);

        ActivityDate grid_start = activity_grid_start(year, month);
        ActivityDayRecord grid[ACTIVITY_GRID_DAYS];
        activity_resolve_range(grid_start, ACTIVITY_GRID_DAYS, &w->history, vm->activity,
                               w->settings.daily_time_goal_min, w->settings.daily_kcal_goal, grid);
        ActivityMonthSummary ms;
        activity_resolve_month(year, month, &w->history, vm->activity,
                               w->settings.daily_time_goal_min, w->settings.daily_kcal_goal, &ms);
        ActivityDayRecord sel_rec;
        activity_resolve_day(selected, &w->history, vm->activity,
                             w->settings.daily_time_goal_min, w->settings.daily_kcal_goal, &sel_rec);

        draw_activity_left_card(c, vm, year, month, today, selected, &ms, &sel_rec);
        draw_activity_grid(c, &HIST_GRID_LAYOUT, vm, anim->grid_morph.value, year, month, today, selected, grid, grid_start);

        action(c, ACT_BTN_LOG_X, SUB_BTN_Y, ACT_BTN_LOG_W, SUB_BTN_H, "+ Log Entry", (Rgb){27, 73, 101}, 18);
        action(c, ACT_BTN_DAY_X, SUB_BTN_Y, ACT_BTN_DAY_W, SUB_BTN_H, "Day Details", COL_BTN, 18);
        action(c, ACT_BTN_GOALS_X, SUB_BTN_Y, ACT_BTN_GOALS_W, SUB_BTN_H, "Goals", COL_BTN, 18);
        action(c, ACT_BTN_TOGGLE_X, SUB_BTN_Y, ACT_BTN_TOGGLE_W, SUB_BTN_H,
               vm->history_view == HIST_VIEW_GITHUB ? "Month View" : "GitHub Grid", COL_BTN, 18);
        action(c, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H, "Back", COL_GREEN, 19);
    }

    if (vm->hist_modal == HIST_MODAL_DAY_DETAIL) {
        draw_day_detail_modal(c, vm, today, selected);
    } else if (vm->hist_modal == HIST_MODAL_MANUAL_ENTRY) {
        draw_manual_entry_modal(c, vm);
    } else if (vm->hist_modal == HIST_MODAL_GOALS) {
        draw_goals_modal(c, vm);
    }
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

static void draw_progress_track(Canvas *c, const WorkoutState *w, float progress) {
    enum { H = 10 };
    fill_rect(c, 0, 0, c->w, H, COL_BLACK, 115);
    if (!w->phase_count || !w->total_planned_ms) return;
    int gap = w->phase_count > 28 ? 0 : 2;
    int usable = c->w - gap * (w->phase_count - 1);
    if (usable <= 0) return;
    uint64_t elapsed = 0;
    int start = 0;
    for (unsigned i = 0; i < w->phase_count; ++i) {
        elapsed += w->phases[i].duration_ms;
        int end = (int)(elapsed * (unsigned)usable / w->total_planned_ms) + gap * (int)i;
        float edge = clampf(progress * usable + gap * i, (float)start, (float)end);
        fill_rect(c, start, 0, end - start, H, COL_WHITE, 36);
        if (edge > start) {
            Rgb col = segment_color(w->phases[i].type);
            for (int y = 0; y < H; ++y) span_aa(c, y, (float)start, edge, col, 255);
        }
        start = end + gap;
    }
}

typedef struct {
    UiHit hit;
    const char *label;
    int x, width;
} RideControl;

// The HTML hides the quest action outside main phases. Center the
// remaining buttons and return the same rectangles for drawing and taps.
static unsigned ride_controls(const WorkoutState *w, RideControl controls[5]) {
    unsigned n = 0;
    controls[n++] = (RideControl){UI_HIT_TRACKER_PAUSE, w->is_paused ? "Resume" : "Pause", 0, 0};
    const char *skip_label = w->skip_confirm_pending
        ? (w->phase_index + 1 >= w->phase_count ? "Confirm Finish" : "Confirm Skip")
        : (w->phase_index + 1 >= w->phase_count ? "Finish Phase" : "Skip Phase");
    controls[n++] = (RideControl){UI_HIT_TRACKER_SKIP, skip_label, 0, 0};
    if (workout_can_manual_trigger_event(w))
        controls[n++] = (RideControl){UI_HIT_TRACKER_EVENT, "Side-Quest Now", 0, 0};
    controls[n++] = (RideControl){UI_HIT_TRACKER_MUTE, w->settings.sound_enabled ? "Sound On" : "Sound Off", 0, 0};
    controls[n++] = (RideControl){UI_HIT_TRACKER_END, w->end_confirm_pending ? "Confirm End" : "End Ride", 0, 0};
    int width = n == 4 ? 250 : 216;
    int left = (UI_WIDTH - ((width + 16) * (int)n - 16)) / 2;
    for (unsigned i = 0; i < n; ++i) {
        controls[i].x = left + (int)i * (width + 16);
        controls[i].width = width;
    }
    return n;
}

static void draw_ride_pulse(Canvas *c, const UiViewModel *vm, const UiAnimator *anim) {
    const WorkoutState *w = vm->workout;
    const RidePulse *p = &w->pulse;
    const IrCamera *cam = vm->camera;
    bool fresh = pulse_current(p, w->total_active_ms);
    float pulse_vis = anim ? clampf(anim->pulse.value, 0.0f, 1.0f) : 0.0f;
    uint8_t text_a = (uint8_t)((1.0f - pulse_vis) * 255.0f + 0.5f);
    uint8_t wave_a = (uint8_t)(pulse_vis * 255.0f + 0.5f);

    char bpm[40] = "-- BPM", kcal[48] = "-- kcal", detail[72] = "Waiting for a reading";
    if (fresh) snprintf(bpm, sizeof(bpm), "%u BPM", (unsigned)p->bpm);
    else if (p->readings) snprintf(bpm, sizeof(bpm), "Stale reading");
    if (p->readings) {
        PulseSummary ps = pulse_summary(p);
        snprintf(detail, sizeof(detail), "%u avg  *  %u peak BPM",
                 (unsigned)ps.mean_bpm, (unsigned)ps.peak_bpm);
    }
    if (text_a > 2) {
        ui_font_draw_centered(c, 220, 74, bpm, 32, UI_FONT_BOLD, COL_WHITE, text_a, true);
        ui_font_draw_centered(c, 220, 116, detail, 17, UI_FONT_SEMIBOLD, COL_WHITE,
                              scale_alpha(210, text_a), false);
        HeartZoneRange z2;
        if (heart_zone2_range(&w->settings.profile, &z2)) {
            char ztext[44];
            Rgb zcol = COL_MUTED;
            if (fresh) {
                HeartZone zone = heart_zone2_classify(&w->settings.profile, p->bpm);
                snprintf(ztext, sizeof(ztext), "%s (%u-%u)", heart_zone2_label(zone),
                         (unsigned)z2.low_bpm, (unsigned)z2.high_bpm);
                if (zone == HR_ZONE_TARGET) zcol = COL_GREEN_LIGHT;
                else if (zone == HR_ZONE_BELOW) zcol = COL_SKY;
                else if (zone == HR_ZONE_ABOVE) zcol = COL_AMBER;
            } else {
                snprintf(ztext, sizeof(ztext), "Zone 2: %u-%u BPM",
                         (unsigned)z2.low_bpm, (unsigned)z2.high_bpm);
            }
            int zw = ui_font_measure(ztext, 15, UI_FONT_SEMIBOLD, false) + 22;
            fill_round_rect(c, 220 - zw / 2, 141, zw, 26, 13, COL_BLACK, scale_alpha(90, text_a));
            ui_font_draw_centered(c, 220, 147, ztext, 15, UI_FONT_SEMIBOLD, zcol, text_a, false);
        }
    }
    if (wave_a > 2) {
        const HeartReading *hr = cam ? &cam->reading : NULL;
        draw_pulse_wave(c, 44, 66, 352, 84, hr, cam, wave_a, wave_a);
        const char *cap = "Place finger on IR window";
        Rgb cap_col = COL_SKY;
        if (cam && !cam->running && hr->status == HR_OK) {
            cap = "Pulse detected!";
            cap_col = COL_GREEN_LIGHT;
        } else if (cam && cam->running && hr->samples) {
            if (cam->quality == IR_DARK) { cap = "Place finger on IR window"; cap_col = COL_SKY; }
            else if (cam->quality == IR_CLIPPED) { cap = "Too bright - ease finger"; cap_col = COL_AMBER; }
            else if (cam->quality == IR_FLAT) { cap = "Hold steady - no pulse yet"; cap_col = COL_AMBER; }
            else if (cam->quality == IR_MOTION) { cap = "Hold still to measure"; cap_col = COL_AMBER; }
            else if (cam->quality == IR_SLOW) { cap = "Slow IR frames..."; cap_col = COL_AMBER; }
            else if (hr->status == HR_STEADY) { cap = "Locking BPM..."; cap_col = COL_GREEN_LIGHT; }
            else { cap = "Reading heartbeat..."; cap_col = COL_TEAL; }
        }
        ui_font_draw_centered(c, 220, 156, cap, 15, UI_FONT_SEMIBOLD, cap_col,
                              scale_alpha(240, wave_a), false);
    }

    if (p->covered_ms) snprintf(kcal, sizeof(kcal), "%.1f kcal", p->kcal);
    const char *rate = "Estimate paused";
    if (!calories_ready(&w->settings.profile)) rate = "Complete profile for kcal";
    else if (fresh && p->kcal_per_min > 0 && !w->is_paused) {
        snprintf(detail, sizeof(detail), "Est. %.1f kcal/min", p->kcal_per_min);
        rate = detail;
    }
    ui_font_draw_centered(c, 1060, 74, kcal, 32, UI_FONT_BOLD, COL_WHITE, 255, true);
    ui_font_draw_centered(c, 1060, 116, rate, 17, UI_FONT_SEMIBOLD, COL_WHITE, 210, false);
    if (w->is_paused || !cam) return;
    bool reading = cam->running;
    char line[164];
    if (reading && !cam->reading.samples) {
        snprintf(line, sizeof(line), "%s  *  Skip (ZL)", heart_message(cam->reading.status));
    } else if (reading) {
        snprintf(line, sizeof(line), "Right Joy-Con IR  *  %s  *  Skip (ZL)",
                 pulse_status(cam, &cam->reading));
    } else {
        unsigned next = p->next_ms > w->total_active_ms ? (unsigned)((p->next_ms - w->total_active_ms + 999) / 1000) : 0;
        snprintf(line, sizeof(line), "%s  *  Next check in %us  *  Check now (ZL)",
                 pulse_status(cam, &cam->reading), next);
    }
    fill_round_rect(c, 60, HEART_BAR_Y, 1160, HEART_BAR_H, 14, reading ? COL_HEADER : COL_BLACK, reading ? 230 : 85);
    ui_font_draw_centered(c, 640, HEART_BAR_Y + 17, line, 19, UI_FONT_SEMIBOLD, reading ? COL_SKY : COL_WHITE, 255, false);
}

static void draw_tracker_screen(Canvas *c, const UiViewModel *vm, const UiAnimator *anim) {
    const WorkoutState *w = vm->workout;
    const WorkoutPhase *phase = workout_current_phase(w);
    draw_progress_track(c, w, anim->progress.value);
    fill_round_rect(c, TRK_SCROFF_X, TRK_SCROFF_Y, TRK_SCROFF_W, TRK_SCROFF_H, 18, COL_BLACK, 85);
    stroke_round_rect(c, TRK_SCROFF_X, TRK_SCROFF_Y, TRK_SCROFF_W, TRK_SCROFF_H, 18, 1, COL_WHITE, 48);
    ui_font_draw_centered(c, TRK_SCROFF_X + TRK_SCROFF_W / 2, TRK_SCROFF_Y + 10,
                          "Screen Off", 17, UI_FONT_SEMIBOLD, COL_WHITE, 235, false);
    if (w->can_undo_skip) {
        fill_round_rect(c, TRK_UNDO_X, TRK_UNDO_Y, TRK_UNDO_W, TRK_UNDO_H, 18, COL_HEADER, 215);
        stroke_round_rect(c, TRK_UNDO_X, TRK_UNDO_Y, TRK_UNDO_W, TRK_UNDO_H, 18, 1, COL_AMBER, 200);
        ui_font_draw_centered(c, TRK_UNDO_X + TRK_UNDO_W / 2, TRK_UNDO_Y + 10,
                              "Undo Skip (-)", 16, UI_FONT_SEMIBOLD, COL_AMBER, 255, false);
    }
    draw_battery(c, c->w - 32, 30, vm);
    if (w->settings.profile.enabled) draw_ride_pulse(c, vm, anim);

    char text[160], rem_str[24];
    ui_font_draw_centered(c, 640, 39, "TOTAL ACTIVE TIME", 19, UI_FONT_SEMIBOLD, COL_WHITE, 210, false);
    workout_format_duration(w->total_active_ms / 1000, true, text, sizeof(text));
    ui_font_draw_centered(c, 640, 70, text, 60, UI_FONT_BOLD, COL_WHITE, 255, true);
    workout_format_duration((workout_remaining_ms(w) + 999ULL) / 1000ULL, false, rem_str, sizeof(rem_str));
    snprintf(text, sizeof(text), "Ride left  %s", rem_str);
    ui_font_draw_centered(c, 640, 134, text, 17, UI_FONT_SEMIBOLD, COL_WHITE, 195, true);

    const char *label = phase ? workout_phase_label(phase->type) : "Complete";
    snprintf(text, sizeof(text), "%s%s", label, w->is_paused ? " (Paused)" : "");
    for (char *p = text; *p; ++p)
        if (*p >= 'a' && *p <= 'z') *p -= 'a' - 'A';
    ui_font_draw_centered(c, 640, 166, text, 26, UI_FONT_SEMIBOLD, COL_WHITE, 220, false);
    workout_format_duration((w->phase_remaining_ms + 999) / 1000, false, text, sizeof(text));
    int px = strlen(text) <= 5 ? 176 : 142;
    ui_font_draw_centered(c, 640, 290 - px / 2, text, px, UI_FONT_BOLD, COL_WHITE, 255, true);

    const char *cue = w->is_paused ? "Timer paused  *  Press A or tap Resume when ready" :
                      phase ? workout_phase_cue(phase->type) : "";
    int cue_w = ui_font_measure(cue, 20, UI_FONT_SEMIBOLD, false) + 50;
    fill_round_rect(c, 640 - cue_w / 2, 384, cue_w, 50, 25, COL_BLACK, 82);
    stroke_round_rect(c, 640 - cue_w / 2, 384, cue_w, 50, 25, 1, COL_WHITE, 52);
    ui_font_draw_centered(c, 640, 400, cue, 20, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);

    char stage[40], quests[50] = "", next[48] = "";
    if (phase && w->settings.mode == WORKOUT_MODE_INTERVALS && workout_is_main_phase(phase->type))
        snprintf(stage, sizeof(stage), "Set %u / %u", (unsigned)phase->set_num, (unsigned)w->total_sets);
    else snprintf(stage, sizeof(stage), "Stage %u / %u", (unsigned)w->phase_index + 1, (unsigned)w->phase_count);
    if (w->session_events_enabled)
        snprintf(quests, sizeof(quests), "    *    %u side-quest%s done", (unsigned)w->completed_event_count,
                 w->completed_event_count == 1 ? "" : "s");
    if (w->phase_index + 1 < w->phase_count)
        snprintf(next, sizeof(next), "    *    Next up   %s", workout_phase_label(w->phases[w->phase_index+1].type));
    snprintf(text, sizeof(text), "%s%s%s", stage, next, quests);
    ui_font_draw_centered(c, 640, 459, text, 19, UI_FONT_SEMIBOLD, COL_WHITE, 235, false);

    RideControl controls[5];
    unsigned n = ride_controls(w, controls);
    for (unsigned i = 0; i < n; ++i) {
        const RideControl *b = &controls[i];
        bool end = b->hit == UI_HIT_TRACKER_END;
        bool skip_c = b->hit == UI_HIT_TRACKER_SKIP && w->skip_confirm_pending;
        Rgb btn_col = end ? COL_DANGER : (skip_c ? (Rgb){140, 78, 8} : COL_WHITE);
        uint8_t btn_a = end ? (w->end_confirm_pending ? 255 : 192) : (skip_c ? 235 : 31);
        Rgb brd_col = end ? (Rgb){255,138,128} : (skip_c ? COL_AMBER : COL_WHITE);
        uint8_t brd_a = end ? 90 : (skip_c ? 210 : 45);
        fill_round_rect(c, b->x, TRK_BTN_Y, b->width, TRK_BTN_H, 8, btn_col, btn_a);
        stroke_round_rect(c, b->x, TRK_BTN_Y, b->width, TRK_BTN_H, 8, 1, brd_col, brd_a);
        ui_font_draw_centered(c, b->x + b->width / 2, TRK_BTN_Y + 22, b->label, 20,
                              UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
    }
    if (w->skip_confirm_pending && n > 1) {
        const RideControl *skip_btn = &controls[1];
        ui_font_draw_centered(c, skip_btn->x + skip_btn->width / 2, TRK_BTN_Y - 25,
                              "Press R again to skip", 16, UI_FONT_SEMIBOLD, COL_AMBER, 255, false);
    }
    if (w->end_confirm_pending && n > 0) {
        const RideControl *end_btn = &controls[n - 1];
        ui_font_draw_centered(c, end_btn->x + end_btn->width / 2, TRK_BTN_Y - 25,
                              "Press B again to end", 16, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
    }
}

static void draw_event_overlay(Canvas *c, const UiViewModel *vm) {
    const WorkoutState *w = vm->workout;
    // Two smooth 900 ms pulses, then a steady dim backdrop.
    uint64_t age = vm->now_ms >= w->event_opened_ms ? vm->now_ms - w->event_opened_ms : 0;
    float t = age < 1800 ? ease(1 - absf((float)(age % 900) / 450 - 1)) : 0;
    Rgb backdrop = mix_color((Rgb){12,16,23}, COL_GREEN, t);
    fill_rect(c, 0, 0, c->w, c->h - 60, backdrop, (uint8_t)(237 - 122 * t));
    panel(c, Q_CARD_X, Q_CARD_Y, Q_CARD_W, Q_CARD_H, 20, (Rgb){30,36,46});
    stroke_round_rect(c, Q_CARD_X, Q_CARD_Y, Q_CARD_W, Q_CARD_H, 20, 2, COL_GREEN_HI, 255);

    // Full-pill badge
    const char *badge = "SIDE-QUEST * BIKE TIMER PAUSED";
    int bw = ui_font_measure(badge, 16, UI_FONT_BOLD, false) + 42;
    fill_round_rect(c, c->w / 2 - bw / 2, Q_CARD_Y + 22, bw, 34, 17.0f, COL_GREEN_HI, 48);
    ui_font_draw_centered(c, c->w / 2, Q_CARD_Y + 31, badge, 16, UI_FONT_BOLD, COL_GREEN_LIGHT, 255, false);

    // Quest Title
    int length = ui_font_measure(w->current_event_text, 30, UI_FONT_BOLD, false);
    int size = length > 2050 ? 23 : 30;
    int top = length <= Q_CARD_W - 88 ? 100 : length < 1450 ? 85 : 68;
    ui_font_draw_wrapped(c, Q_CARD_X + 44, Q_CARD_Y + top, Q_CARD_W - 88, size == 30 ? 3 : 4, size + 4,
                         w->current_event_text, size, UI_FONT_BOLD, COL_WHITE, 255, true);
    ui_font_draw_centered(c, c->w / 2, Q_CARD_Y + 180,
                          "Keep good form and protect your joints. Bike timer resumes when ready.",
                          18, UI_FONT_REGULAR, COL_MUTED, 235, false);

    // Side-Quest Mini-Timer Box
    fill_round_rect(c, Q_TMR_X, Q_TMR_Y, Q_TMR_W, Q_TMR_H, 16.0f, COL_WHITE, 14);
    stroke_round_rect(c, Q_TMR_X, Q_TMR_Y, Q_TMR_W, Q_TMR_H, 16.0f, 1, COL_WHITE, 30);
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
    ui_font_draw_centered(c, c->w / 2, Q_TMR_Y + 39, qtime, 60, UI_FONT_BOLD,
                          qdone ? COL_GREEN_LIGHT : COL_WHITE, 255, true);

    const char *tbtn = w->quest_timer.is_running
                           ? "Pause Timer"
                           : (qdone ? "Restart Timer" : "Start Timer");
    if (w->quest_timer.default_ms > 0) {
        float fraction = clampf(1 - (float)w->quest_timer.remaining_ms / w->quest_timer.default_ms, 0, 1);
        fill_rect(c, Q_TOGGLE_X, Q_TOGGLE_Y - 12, 552, 3, COL_WHITE, 28);
        fill_rect(c, Q_TOGGLE_X, Q_TOGGLE_Y - 12, (int)(552 * fraction), 3, COL_GREEN_HI, 245);
    }
    action(c, Q_TOGGLE_X, Q_TOGGLE_Y, Q_TOGGLE_W, Q_TOGGLE_H, tbtn, COL_BTN, 18);
    action(c, Q_RESET_X, Q_RESET_Y, Q_RESET_W, Q_RESET_H, "Reset", COL_BTN, 18);
    static const unsigned seconds[] = {30, 45, 60};
    static const int positions[] = {Q_PRE30_X, Q_PRE45_X, Q_PRE60_X};
    static const char *const labels[] = {"30s", "45s", "60s"};
    for (int i = 0; i < 3; ++i) {
        bool active = w->quest_timer.default_ms == seconds[i] * 1000;
        action(c, positions[i], Q_PRE_Y, Q_PRE_W, Q_PRE_H, labels[i], active ? COL_GREEN : COL_BTN, 18);
    }
    action(c, Q_DONE_X, Q_ACT_Y, Q_DONE_W, Q_ACT_H, "DONE - RESUME", COL_GREEN, 22);
    action(c, Q_REROLL_X, Q_ACT_Y, Q_REROLL_W, Q_ACT_H, "Reroll", COL_BTN, 19);
    action(c, Q_SKIP_X, Q_ACT_Y, Q_SKIP_W, Q_ACT_H, "Skip", COL_BTN, 19);
}

static int completed_list_top(const WorkoutState *w) {
    return SUM_Y + (w->settings.profile.enabled ? 286 : 255);
}

static void draw_summary_screen(Canvas *c, const UiViewModel *vm, float offset) {
    const WorkoutState *w = vm->workout;
    bool show_list = w->completed_event_count > 0;
    int y = show_list ? SUM_Y : (w->settings.profile.enabled ? 211 : 250);
    panel(c, SUM_X, y, SUM_W, SUM_Y + SUM_H - y, 16, COL_CARD_DARK);
    ui_font_draw_centered(c, 640, y + 20, w->completed_naturally ? "Ride Complete!" : "Ride Summary",
                          30, UI_FONT_BOLD, COL_WHITE, 255, false);
    char text[160];
    workout_format_duration(w->total_active_ms / 1000, true, text, sizeof(text));
    ui_font_draw_centered(c, 640, y + 65, text, 66, UI_FONT_BOLD, COL_GREEN_LIGHT, 255, true);
    ui_font_draw_centered(c, 640, y + 140, "TOTAL ACTIVE RIDE TIME", 16, UI_FONT_SEMIBOLD, COL_MUTED, 255, false);
    snprintf(text, sizeof(text), "%s  *  %s", w->settings.mode == WORKOUT_MODE_ZONE2 ? "Zone 2 Steady" : "Intervals",
             w->completed_naturally ? "All stages complete" : "Ended early");
    ui_font_draw_centered(c, 640, y + 174, text, 19, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
    uint32_t rides, minutes;
    workout_weekly_stats(&w->history, vm->now_epoch_sec, &rides, &minutes);
    snprintf(text, sizeof(text), "Last 7 days   *   %u active min across %u %s", (unsigned)minutes,
             (unsigned)rides, rides == 1 ? "ride" : "rides");
    ui_font_draw_centered(c, 640, y + 206, text, 18, UI_FONT_SEMIBOLD, COL_BLUE_LIGHT, 255, false);
    if (w->settings.profile.enabled) {
        PulseSummary summary = pulse_summary(&w->pulse);
        format_pulse_summary(&summary, text, sizeof(text));
        ui_font_draw_wrapped(c, SUM_X + 24, y + 239, SUM_W - 48, 2, 20, text,
                             17, UI_FONT_REGULAR, COL_MUTED, 255, true);
    }
    if (show_list) {
        int x = SUM_X + 36, top = completed_list_top(w);
        int width = SUM_W - 72;
        group_box(c, x, top, width, 179);
        snprintf(text, sizeof(text), "Side-Quests Completed (%u)", (unsigned)w->completed_event_count);
        ui_font_draw(c, x + 18, top + 12, text, 18, UI_FONT_SEMIBOLD, COL_GREEN_LIGHT, 255, 0, false);
        Canvas rows = list_surface(c, top + 41, 25 * UI_SUMMARY_ROWS);
        unsigned first = (unsigned)offset;
        for (unsigned i = first; i < w->completed_event_count && i <= first + UI_SUMMARY_ROWS && rows.fb; ++i) {
            int row = (int)(i * 25) - (int)(offset * 25 + 0.5f);
            if (row >= rows.h) break;
            fill_circle_aa(&rows, x + 24, row + 10, 3, COL_MUTED, 255);
            ui_font_draw(&rows, x + 40, row, w->completed_events[i], 17, UI_FONT_REGULAR,
                         COL_WHITE, 245, width - 68, false);
        }
        scroll_thumb(c, x + width - 14, top + 41, rows.h, w->completed_event_count, UI_SUMMARY_ROWS, offset);
    }
    action(c, SUM_NEW_X, SUM_NEW_Y, SUM_NEW_W, SUM_NEW_H, "NEW RIDE", COL_GREEN, 23);
}

static bool in_rect(int x, int y, int rx, int ry, int rw, int rh) {
    return x >= rx && x < rx + rw && y >= ry && y < ry + rh;
}

int ui_list_stride(const WorkoutState *w, int x, int y) {
    if (!w) return 0;
    if (w->screen == SCREEN_EVENTS || w->screen == SCREEN_HISTORY) {
        unsigned count = w->screen == SCREEN_EVENTS ? w->event_pool.count : w->history.count;
        if (count > SUB_VISIBLE && in_rect(x, y, 60, SUB_LIST_Y0, SUB_W - 48, SUB_VISIBLE * SUB_ROW_DY - 8))
            return SUB_ROW_DY;
    }
    if (w->screen == SCREEN_SUMMARY && w->completed_event_count > UI_SUMMARY_ROWS) {
        int top = completed_list_top(w);
        if (in_rect(x, y, SUM_X + 36, top, SUM_W - 72, 179)) return 25;
    }
    return 0;
}

static UiHit hit_test_activity_modal(const UiViewModel *vm, int x, int y, unsigned *arg_out) {
    const WorkoutState *w = vm->workout;
    if (vm->hist_modal == HIST_MODAL_DAY_DETAIL) {
        ActivityDate today = {2025, 1, 1}, selected = {2025, 1, 1};
        resolve_view_calendar(vm, NULL, NULL, &today, &selected);
        bool is_future = vm->now_epoch_sec > 0ULL && activity_date_compare(selected, today) > 0;
        if (!is_future && in_rect(x, y, DD_ADD_X, DD_BTN_Y, DD_ADD_W, DD_BTN_H)) return UI_HIT_DAY_ADD;
        if (!is_future && in_rect(x, y, DD_QUICK_X, DD_BTN_Y, DD_QUICK_W, DD_BTN_H)) return UI_HIT_DAY_QUICK_LOG;
        if (in_rect(x, y, DD_CLOSE_X, DD_BTN_Y, DD_CLOSE_W, DD_BTN_H)) return UI_HIT_DAY_CLOSE;
        DayRowItem rows_data[64];
        unsigned count = collect_day_rows(w, vm->activity, selected, rows_data, 64);
        unsigned first = first_visible(vm->day_detail_scroll, count, UI_DAY_DETAIL_ROWS);
        for (unsigned i = 0; i < UI_DAY_DETAIL_ROWS && first + i < count; ++i) {
            const DayRowItem *r = &rows_data[first + i];
            if (!r->is_manual) continue;
            int ry = DD_LIST_Y0 + (int)i * DD_ROW_DY;
            if (in_rect(x, y, DD_EDIT_X, ry + 8, DD_EDIT_W, 40)) {
                if (arg_out) *arg_out = r->entry_id;
                return UI_HIT_DAY_EDIT;
            }
            if (in_rect(x, y, DD_DEL_X, ry + 8, DD_DEL_W, 40)) {
                if (arg_out) *arg_out = r->entry_id;
                return UI_HIT_DAY_DELETE;
            }
        }
        return UI_HIT_NONE;
    }
    if (vm->hist_modal == HIST_MODAL_MANUAL_ENTRY) {
        for (unsigned r = 0; r < MANUAL_ROWS; ++r) {
            int ry = ME_ROW_Y0 + (int)r * ME_ROW_DY;
            if (in_rect(x, y, ME_MINUS_X, ry, ME_BTN_W, ME_ROW_H)) {
                if (arg_out) *arg_out = r;
                return UI_HIT_MANUAL_MINUS;
            }
            if (in_rect(x, y, ME_PLUS_X, ry, ME_BTN_W, ME_ROW_H)) {
                if (arg_out) *arg_out = r;
                return UI_HIT_MANUAL_PLUS;
            }
        }
        if (in_rect(x, y, ME_ROW_X + 0 * 96, ME_PRE_Y, ME_DUR_W, ME_PRE_H)) return UI_HIT_MANUAL_DUR_30;
        if (in_rect(x, y, ME_ROW_X + 1 * 96, ME_PRE_Y, ME_DUR_W, ME_PRE_H)) return UI_HIT_MANUAL_DUR_45;
        if (in_rect(x, y, ME_ROW_X + 2 * 96, ME_PRE_Y, ME_DUR_W, ME_PRE_H)) return UI_HIT_MANUAL_DUR_60;
        if (in_rect(x, y, 602 + 0 * 126, ME_PRE_Y, ME_KCAL_W, ME_PRE_H)) return UI_HIT_MANUAL_KCAL_150;
        if (in_rect(x, y, 602 + 1 * 126, ME_PRE_Y, ME_KCAL_W, ME_PRE_H)) return UI_HIT_MANUAL_KCAL_300;
        if (in_rect(x, y, 602 + 2 * 126, ME_PRE_Y, ME_KCAL_W, ME_PRE_H)) return UI_HIT_MANUAL_KCAL_450;
        if (in_rect(x, y, ME_CANCEL_X, ME_BTN_Y, ME_CANCEL_W, ME_BTN_H)) return UI_HIT_MANUAL_CANCEL;
        if (in_rect(x, y, ME_SAVE_X, ME_BTN_Y, ME_SAVE_W, ME_BTN_H)) return UI_HIT_MANUAL_SAVE;
        return UI_HIT_NONE;
    }
    if (vm->hist_modal == HIST_MODAL_GOALS) {
        for (unsigned r = 0; r < GOALS_ROWS; ++r) {
            int ry = GL_ROW_Y0 + (int)r * GL_ROW_DY;
            if (in_rect(x, y, GL_MINUS_X, ry, GL_BTN_W, GL_ROW_H)) {
                if (arg_out) *arg_out = r;
                return UI_HIT_GOALS_MINUS;
            }
            if (in_rect(x, y, GL_PLUS_X, ry, GL_BTN_W, GL_ROW_H)) {
                if (arg_out) *arg_out = r;
                return UI_HIT_GOALS_PLUS;
            }
        }
        if (in_rect(x, y, GL_CANCEL_X, GL_BTN_Y, GL_CANCEL_W, GL_BTN_H)) return UI_HIT_GOALS_CANCEL;
        if (in_rect(x, y, GL_SAVE_X, GL_BTN_Y, GL_SAVE_W, GL_BTN_H)) return UI_HIT_GOALS_SAVE;
        return UI_HIT_NONE;
    }
    return UI_HIT_NONE;
}

static UiHit hit_test_activity_grid(const UiViewModel *vm, const GridLayout *g, bool github_mode,
                                    int x, int y, unsigned *arg_out) {
    uint16_t year = 2025;
    uint8_t month = 1;
    resolve_view_calendar(vm, &year, &month, NULL, NULL);
    ActivityDate grid_start = activity_grid_start(year, month);
    ActivityDate month_end = {year, month, activity_days_in_month(year, month)};
    if (!github_mode) {
        int lx = x - g->m_x0;
        int ly = y - g->m_y0;
        if (lx >= 0 && ly >= 0) {
            int col = lx / g->m_col_w;
            int row = ly / g->m_row_pitch;
            uint8_t nrows = activity_month_rows(year, month);
            if (col >= 0 && col < 7 && row >= 0 && row < (int)nrows) {
                int first_dow = (int)activity_day_of_week((ActivityDate){year, month, 1});
                int dom = row * 7 + col - first_dow + 1;
                if (dom >= 1 && dom <= (int)month_end.day) {
                    ActivityDate tapped = {year, month, (uint8_t)dom};
                    int32_t idx = activity_date_to_days(tapped) - activity_date_to_days(grid_start);
                    if (idx >= 0 && idx < ACTIVITY_GRID_DAYS) {
                        if (arg_out) *arg_out = (unsigned)idx;
                        return UI_HIT_ACT_CELL;
                    }
                }
            }
        }
    } else {
        int gx = x - g->gh_x0;
        int gy = y - g->gh_y0;
        if (gx >= 0 && gy >= 0) {
            int col = gx / g->gh_pitch;
            int row = gy / g->gh_pitch;
            if (col >= 0 && col < ACTIVITY_GRID_WEEKS && row >= 0 && row < 7) {
                int idx = col * 7 + row;
                ActivityDate tapped = activity_date_add_days(grid_start, idx);
                if (activity_date_compare(tapped, month_end) <= 0) {
                    if (arg_out) *arg_out = (unsigned)idx;
                    return UI_HIT_ACT_CELL;
                }
            }
        }
    }
    return UI_HIT_NONE;
}

UiHit ui_hit_test(const UiViewModel *vm, int x, int y, unsigned *arg_out) {
    if (!vm || !vm->workout || x < 0 || y < 0 || x >= UI_WIDTH || y >= UI_HEIGHT) return UI_HIT_NONE;
    const WorkoutState *w = vm->workout;
    if (arg_out) *arg_out = 0;

    if (w->screen == SCREEN_SETUP) {
        if (vm->hist_modal != HIST_MODAL_NONE) return hit_test_activity_modal(vm, x, y, arg_out);
        if (in_rect(x, y, HOME_TAB_Z2_X, HOME_TAB_Y, HOME_TAB_W, HOME_TAB_H)) return UI_HIT_MODE_ZONE2;
        if (in_rect(x, y, HOME_TAB_INT_X, HOME_TAB_Y, HOME_TAB_W, HOME_TAB_H)) return UI_HIT_MODE_INTERVALS;
        static const UiHit preset_hits[4] = {
            UI_HIT_PRESET_30, UI_HIT_PRESET_45, UI_HIT_PRESET_60, UI_HIT_PRESET_90
        };
        for (int i = 0; i < 4; i++) {
            int px = HOME_PRE_X0 + i * (HOME_PRE_W + HOME_PRE_GAP);
            if (in_rect(x, y, px, HOME_PRE_Y, HOME_PRE_W, HOME_PRE_H)) return preset_hits[i];
        }
        for (unsigned row = 0; row < 5u; row++) {
            int ry = duration_y(w->settings.mode == WORKOUT_MODE_INTERVALS, row);
            if (ry < 0) continue;
            if (in_rect(x, y, HOME_STEP_MINUS_X, ry, HOME_STEP_BTN_W, HOME_STEP_H)) {
                if (arg_out) *arg_out = row;
                return UI_HIT_STEP_MINUS;
            }
            if (in_rect(x, y, HOME_STEP_PLUS_X, ry, HOME_STEP_BTN_W, HOME_STEP_H)) {
                if (arg_out) *arg_out = row;
                return UI_HIT_STEP_PLUS;
            }
        }
        if (in_rect(x, y, HOME_CHIP_X0, HOME_CHIP_Y0, HOME_CHIP_W0, HOME_CHIP_H)) return UI_HIT_TOGGLE_EVENTS;
        if (w->settings.events_enabled && in_rect(x, y, HOME_CHIP_X1, HOME_CHIP_Y0, HOME_CHIP_W1, HOME_CHIP_H)) return UI_HIT_CYCLE_FREQ;
        if (w->settings.events_enabled && in_rect(x, y, HOME_CHIP_X2, HOME_CHIP_Y0, HOME_CHIP_W2, HOME_CHIP_H)) return UI_HIT_OPEN_EVENTS;
        if (in_rect(x, y, HOME_CHIP_X0, HOME_CHIP_Y1, HOME_CHIP_W0, HOME_CHIP_H))
            return x >= HOME_CHIP_X0 + HOME_CHIP_W0 / 2 ? UI_HIT_CYCLE_SOUND_VOL : UI_HIT_TOGGLE_SOUND;
        if (in_rect(x, y, HOME_CHIP_X1, HOME_CHIP_Y1, HOME_CHIP_W1, HOME_CHIP_H)) return UI_HIT_HEARTBEAT;
        if (in_rect(x, y, HOME_CHIP_X2, HOME_CHIP_Y1, HOME_CHIP_W2, HOME_CHIP_H)) return UI_HIT_TOGGLE_HAPTICS;
        if (in_rect(x, y, HOME_START_X, HOME_START_Y, HOME_START_W, HOME_START_H)) return UI_HIT_START_RIDE;

        // Right Column: Live Activity Tracker on Home Screen
        if (in_rect(x, y, HOME_PREV_M_X, HOME_NAV_Y, HOME_NAV_W, HOME_NAV_H)) return UI_HIT_ACT_PREV_MONTH;
        if (in_rect(x, y, HOME_MLBL_X, HOME_NAV_Y, HOME_MLBL_W, HOME_NAV_H)) return UI_HIT_ACT_TODAY_MONTH;
        if (in_rect(x, y, HOME_NEXT_M_X, HOME_NAV_Y, HOME_NAV_W, HOME_NAV_H)) return UI_HIT_ACT_NEXT_MONTH;
        if (in_rect(x, y, HOME_VTAB_M_X, HOME_NAV_Y, HOME_VTAB_BTN_W, HOME_NAV_H)) return UI_HIT_HIST_TAB_MONTH;
        if (in_rect(x, y, HOME_VTAB_G_X, HOME_NAV_Y, HOME_VTAB_BTN_W, HOME_NAV_H)) return UI_HIT_HIST_TAB_GITHUB;
        if (in_rect(x, y, HOME_MTAB_T_X, HOME_NAV_Y, HOME_MTAB_BTN_W, HOME_NAV_H)) return UI_HIT_ACT_METRIC_TIME;
        if (in_rect(x, y, HOME_MTAB_K_X, HOME_NAV_Y, HOME_MTAB_BTN_W, HOME_NAV_H)) return UI_HIT_ACT_METRIC_KCAL;
        if (in_rect(x, y, HOME_GOALS_X, HOME_GOALS_Y, HOME_GOALS_W, HOME_GOALS_H)) return UI_HIT_ACT_GOALS;
        if (in_rect(x, y, HOME_LOG_X, HOME_DAY_BTN_Y, HOME_LOG_W, HOME_DAY_BTN_H)) return UI_HIT_ACT_LOG_ENTRY;
        if (in_rect(x, y, HOME_DET_X, HOME_DAY_BTN_Y, HOME_DET_W, HOME_DAY_BTN_H)) return UI_HIT_ACT_DAY_DETAILS;
        if (in_rect(x, y, HOME_RIDES_X, HOME_DAY_BTN_Y, HOME_RIDES_W, HOME_DAY_BTN_H)) return UI_HIT_OPEN_HISTORY;
        return hit_test_activity_grid(vm, &HOME_GRID_LAYOUT, vm->home_github_mode, x, y, arg_out);
    }
    if (w->screen == SCREEN_HEARTBEAT) {
        if (in_rect(x, y, STEP_X, SUB_BTN_Y, STEP_W, SUB_BTN_H)) return UI_HIT_TEST_PULSE;
        if (vm->camera && vm->camera->running &&
                in_rect(x, y, HEART_STOP_X, SUB_BTN_Y, HEART_STOP_W, SUB_BTN_H)) {
            return UI_HIT_STOP_PULSE;
        }
        if (in_rect(x, y, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H)) return UI_HIT_SUBVIEW_BACK;
        for (unsigned row = 0; row < PROFILE_ROWS; ++row) {
            int ry = HEART_ROW_Y + (int)row * HEART_ROW_DY;
            if (in_rect(x, y, STEP_MINUS_X, ry, STEP_BTN_W, STEP_H) ||
                in_rect(x, y, STEP_PLUS_X, ry, STEP_BTN_W, STEP_H)) {
                if (arg_out) *arg_out = row;
                return x >= STEP_PLUS_X ? UI_HIT_PROFILE_PLUS : UI_HIT_PROFILE_MINUS;
            }
            if (row == PROFILE_CHECKS && in_rect(x, y, STEP_X, ry, STEP_W, STEP_H)) {
                if (arg_out) *arg_out = row;
                return UI_HIT_PROFILE_PLUS;
            }
            if (row == PROFILE_FORMULA && in_rect(x, y, STEP_VAL_X, ry, STEP_VAL_W, STEP_H)) {
                if (arg_out) *arg_out = row;
                return UI_HIT_PROFILE_PLUS;
            }
        }
        return UI_HIT_NONE;
    }
    if (w->screen == SCREEN_EVENTS) {
        if (in_rect(x, y, SUB_RELOAD_X, SUB_BTN_Y, SUB_RELOAD_W, SUB_BTN_H)) return UI_HIT_EVENTS_RELOAD;
        if (in_rect(x, y, SUB_RESET_X, SUB_BTN_Y, SUB_RESET_W, SUB_BTN_H)) return UI_HIT_EVENTS_RESET;
        if (in_rect(x, y, SUB_ADD_X, SUB_BTN_Y, SUB_ADD_W, SUB_BTN_H)) return UI_HIT_EVENTS_ADD;
        if (in_rect(x, y, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H)) return UI_HIT_SUBVIEW_BACK;
        unsigned first = first_visible(vm->events_scroll, w->event_pool.count, SUB_VISIBLE);
        for (unsigned i = 0; i < SUB_VISIBLE && first + i < w->event_pool.count; i++) {
            int ry = SUB_LIST_Y0 + (int)i * SUB_ROW_DY;
            if (in_rect(x, y, EVT_EDIT_X, ry + 10, EVT_EDIT_W, 40)) {
                if (arg_out) *arg_out = first + i;
                return UI_HIT_EVENTS_EDIT;
            }
            if (w->event_pool.count > 1u && in_rect(x, y, EVT_DEL_X, ry + 10, EVT_DEL_W, 40)) {
                if (arg_out) *arg_out = first + i;
                return UI_HIT_EVENTS_DELETE;
            }
        }
        return UI_HIT_NONE;
    }
    if (w->screen == SCREEN_HISTORY) {
        if (vm->hist_modal != HIST_MODAL_NONE) return hit_test_activity_modal(vm, x, y, arg_out);

        // 3-way tab switcher
        if (in_rect(x, y, HTAB_LIST_X, HTAB_Y, HTAB_W, HTAB_H)) return UI_HIT_HIST_TAB_LIST;
        if (in_rect(x, y, HTAB_MONTH_X, HTAB_Y, HTAB_W, HTAB_H)) return UI_HIT_HIST_TAB_MONTH;
        if (in_rect(x, y, HTAB_GH_X, HTAB_Y, HTAB_W, HTAB_H)) return UI_HIT_HIST_TAB_GITHUB;
        if (in_rect(x, y, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H)) return UI_HIT_SUBVIEW_BACK;

        if (vm->history_view == HIST_VIEW_LIST) {
            if (w->history.count > 0u && in_rect(x, y, SUB_CLEAR_X, SUB_BTN_Y, SUB_CLEAR_W, SUB_BTN_H))
                return UI_HIT_HISTORY_CLEAR;
            if (in_rect(x, y, HIST_LOG_X, SUB_BTN_Y, HIST_LOG_W, SUB_BTN_H)) return UI_HIT_ACT_LOG_ENTRY;
            if (in_rect(x, y, HIST_GOALS_X, SUB_BTN_Y, HIST_GOALS_W, SUB_BTN_H)) return UI_HIT_ACT_GOALS;
            return UI_HIT_NONE;
        }

        // Month / GitHub left panel + bottom bar
        if (in_rect(x, y, ACT_PREV_X, ACT_NAV_Y, ACT_NAV_W, ACT_NAV_H)) return UI_HIT_ACT_PREV_MONTH;
        if (in_rect(x, y, ACT_NEXT_X, ACT_NAV_Y, ACT_NAV_W, ACT_NAV_H)) return UI_HIT_ACT_NEXT_MONTH;
        if (in_rect(x, y, ACT_MONTH_LBL_X, ACT_NAV_Y, ACT_MONTH_LBL_W, ACT_NAV_H)) return UI_HIT_ACT_TODAY_MONTH;
        if (in_rect(x, y, ACT_METRIC_TIME_X, ACT_METRIC_Y, ACT_METRIC_W, ACT_METRIC_H)) return UI_HIT_ACT_METRIC_TIME;
        if (in_rect(x, y, ACT_METRIC_KCAL_X, ACT_METRIC_Y, ACT_METRIC_W, ACT_METRIC_H)) return UI_HIT_ACT_METRIC_KCAL;
        if (in_rect(x, y, ACT_BTN_LOG_X, SUB_BTN_Y, ACT_BTN_LOG_W, SUB_BTN_H)) return UI_HIT_ACT_LOG_ENTRY;
        if (in_rect(x, y, ACT_BTN_DAY_X, SUB_BTN_Y, ACT_BTN_DAY_W, SUB_BTN_H)) return UI_HIT_ACT_DAY_DETAILS;
        if (in_rect(x, y, ACT_BTN_GOALS_X, SUB_BTN_Y, ACT_BTN_GOALS_W, SUB_BTN_H)) return UI_HIT_ACT_GOALS;
        if (in_rect(x, y, ACT_BTN_TOGGLE_X, SUB_BTN_Y, ACT_BTN_TOGGLE_W, SUB_BTN_H)) return UI_HIT_ACT_TOGGLE_GRID;
        if (in_rect(x, y, 76, 412, 328, 132)) return UI_HIT_ACT_DAY_DETAILS;

        return hit_test_activity_grid(vm, &HIST_GRID_LAYOUT, vm->history_view == HIST_VIEW_GITHUB, x, y, arg_out);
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
        if (in_rect(x, y, TRK_SCROFF_X, TRK_SCROFF_Y, TRK_SCROFF_W, TRK_SCROFF_H))
            return UI_HIT_TRACKER_SCREEN_OFF;
        if (w->can_undo_skip && in_rect(x, y, TRK_UNDO_X, TRK_UNDO_Y, TRK_UNDO_W, TRK_UNDO_H))
            return UI_HIT_TRACKER_UNDO_SKIP;
        if (w->settings.profile.enabled && !w->is_paused && in_rect(x, y, 60, HEART_BAR_Y, 1160, HEART_BAR_H))
            return UI_HIT_RIDE_PULSE;
        RideControl controls[5];
        unsigned n = ride_controls(w, controls);
        for (unsigned i = 0; i < n; ++i)
            if (in_rect(x, y, controls[i].x, TRK_BTN_Y, controls[i].width, TRK_BTN_H))
                return controls[i].hit;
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
    UiAnimator local = {0};
    if (!anim) anim = &local;
    Rgb bg = update_animation(anim, vm);
    fill_rect(&c, 0, 0, c.w, c.h, bg, 255);
    WorkoutScreen scr = vm->workout->screen;
    if (scr == SCREEN_SETUP) panel(&c, 28, 8, 1224, 642, 16, COL_CARD_DARK);
    if (scr != SCREEN_TRACKER) draw_header(&c, vm);

    if (scr == SCREEN_SETUP) draw_setup_screen(&c, vm, anim);
    else if (scr == SCREEN_HEARTBEAT) draw_heartbeat_screen(&c, vm, anim);
    else if (scr == SCREEN_EVENTS) draw_events_screen(&c, vm, anim->scroll.value);
    else if (scr == SCREEN_HISTORY) draw_history_screen(&c, vm, anim);
    else if (scr == SCREEN_TRACKER) {
        draw_tracker_screen(&c, vm, anim);
        if (vm->workout->is_event_active) draw_event_overlay(&c, vm);
    } else draw_summary_screen(&c, vm, anim->scroll.value);
    draw_footer(&c, vm);
    draw_toast_pill(&c, vm->status_toast);
}

static uint64_t hash_u64(uint64_t h, uint64_t v) {
    h ^= v;
    return h * 1099511628211ULL;
}

static uint64_t hash_bytes(uint64_t h, const void *data, size_t len) {
    const uint8_t *p = (const uint8_t *)data;
    for (size_t i = 0; i < len; i++) {
        h ^= p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

static uint64_t hash_str(uint64_t h, const char *s) {
    if (!s) return hash_u64(h, 0);
    for (size_t i = 0; s[i] && i < 256; i++) {
        h ^= (uint8_t)s[i];
        h *= 1099511628211ULL;
    }
    return hash_u64(h, 0xFF);
}

static uint64_t ui_view_hash(const UiViewModel *vm) {
    const WorkoutState *w = vm->workout;
    const WorkoutSettings *s = &w->settings;
    uint64_t h = 14695981039346656037ULL;
    h = hash_u64(h, (uint64_t)w->screen);
    h = hash_u64(h, (uint64_t)s->mode);
    h = hash_u64(h, s->main_min);
    h = hash_u64(h, s->slow_half_min);
    h = hash_u64(h, s->fast_half_min);
    h = hash_u64(h, s->warmup_half_min);
    h = hash_u64(h, s->cooldown_half_min);
    h = hash_u64(h, (uint64_t)s->events_enabled | ((uint64_t)s->event_freq << 1) |
                    ((uint64_t)s->sound_enabled << 4) | ((uint64_t)s->sound_volume << 5) |
                    ((uint64_t)s->haptics_enabled << 8));
    h = hash_u64(h, (uint64_t)s->profile.enabled | ((uint64_t)s->profile.formula << 1) |
                    ((uint64_t)s->profile.age << 4) | ((uint64_t)s->profile.kg << 20));
    h = hash_u64(h, (uint64_t)w->is_running | ((uint64_t)w->is_paused << 1) |
                    ((uint64_t)w->is_event_active << 2) | ((uint64_t)w->completed_naturally << 3) |
                    ((uint64_t)w->end_confirm_pending << 4) | ((uint64_t)w->clear_history_pending << 5) |
                    ((uint64_t)w->can_undo_skip << 6) | ((uint64_t)w->skip_confirm_pending << 7));
    h = hash_u64(h, vm->setup_focus);
    h = hash_u64(h, vm->profile_focus);
    h = hash_u64(h, vm->events_scroll);
    h = hash_u64(h, vm->history_scroll);
    h = hash_u64(h, vm->summary_scroll);
    h = hash_u64(h, (uint64_t)vm->has_battery | ((uint64_t)vm->battery_pct << 1) |
                    ((uint64_t)vm->charging << 9));
    h = hash_str(h, vm->status_toast);
    h = hash_str(h, vm->version);
    h = hash_u64(h, s->daily_time_goal_min);
    h = hash_u64(h, s->daily_kcal_goal);
    h = hash_u64(h, w->event_pool.count);
    h = hash_u64(h, w->history.count);
    h = hash_u64(h, vm->activity ? vm->activity->count : 0u);
    h = hash_u64(h, w->completed_event_count);
    if (w->screen == SCREEN_SETUP || w->screen == SCREEN_HISTORY || w->screen == SCREEN_SUMMARY) {
        uint32_t rides = 0, minutes = 0;
        workout_weekly_stats(&w->history, vm->now_epoch_sec, &rides, &minutes);
        h = hash_u64(h, ((uint64_t)rides << 32) | minutes);
    }
    if (w->screen == SCREEN_EVENTS) {
        for (uint16_t i = 0; i < w->event_pool.count && i < WORKOUT_MAX_EVENTS; i++)
            h = hash_str(h, w->event_pool.items[i]);
    } else if (w->screen == SCREEN_SETUP || w->screen == SCREEN_HISTORY) {
        h = hash_u64(h, (uint64_t)vm->history_view | ((uint64_t)vm->activity_metric << 3) |
                        ((uint64_t)vm->hist_modal << 6) | ((uint64_t)vm->home_github_mode << 9) |
                        ((uint64_t)vm->activity_year << 10) | ((uint64_t)vm->activity_month << 26));
        h = hash_bytes(h, &vm->selected_date, sizeof(vm->selected_date));
        h = hash_u64(h, vm->day_detail_scroll);
        h = hash_u64(h, vm->modal_focus);
        h = hash_u64(h, vm->edit_entry_id);
        h = hash_bytes(h, &vm->draft_date, sizeof(vm->draft_date));
        h = hash_u64(h, (uint64_t)vm->draft_mode | ((uint64_t)vm->draft_duration_min << 8) |
                        ((uint64_t)vm->draft_kcal << 24));
        h = hash_u64(h, (uint64_t)vm->draft_time_goal_min | ((uint64_t)vm->draft_kcal_goal << 16));
        h = hash_str(h, vm->modal_error);
        ActivityDate today = activity_date_from_epoch(vm->now_epoch_sec);
        h = hash_bytes(h, &today, sizeof(today));
        h = hash_bytes(h, &w->history.lifetime, sizeof(w->history.lifetime));
        for (uint16_t i = 0; i < w->history.count && i < WORKOUT_MAX_HISTORY; i++)
            h = hash_bytes(h, &w->history.items[i], sizeof(w->history.items[i]));
        if (vm->activity) {
            for (uint16_t i = 0; i < vm->activity->count && i < ACTIVITY_MAX_ENTRIES; i++)
                h = hash_bytes(h, &vm->activity->items[i], sizeof(vm->activity->items[i]));
        }
    } else if (w->screen == SCREEN_SUMMARY) {
        h = hash_u64(h, w->total_active_ms / 1000ULL);
        PulseSummary ps = pulse_summary(&w->pulse);
        h = hash_bytes(h, &ps, sizeof(ps));
        for (uint16_t i = 0; i < w->completed_event_count && i < WORKOUT_MAX_COMPLETED_EVENTS; i++)
            h = hash_str(h, w->completed_events[i]);
    } else if (w->screen == SCREEN_TRACKER) {
        h = hash_u64(h, w->phase_index);
        h = hash_u64(h, w->phase_count);
        h = hash_u64(h, w->total_sets);
        h = hash_u64(h, w->total_active_ms / 1000ULL);
        h = hash_u64(h, (w->phase_remaining_ms + 999ULL) / 1000ULL);
        if (w->total_planned_ms) {
            uint64_t elapsed = 0;
            for (unsigned i = 0; i < w->phase_index && i < w->phase_count; ++i)
                elapsed += w->phases[i].duration_ms;
            const WorkoutPhase *ph = workout_current_phase(w);
            if (ph && ph->duration_ms >= w->phase_remaining_ms)
                elapsed += ph->duration_ms - w->phase_remaining_ms;
            h = hash_u64(h, elapsed * UI_WIDTH / w->total_planned_ms);
        }
        if (w->is_event_active) {
            const QuestTimer *qt = &w->quest_timer;
            h = hash_str(h, w->current_event_text);
            h = hash_u64(h, qt->default_ms);
            h = hash_u64(h, (qt->remaining_ms + 999u) / 1000u);
            h = hash_u64(h, (uint64_t)qt->is_running | ((uint64_t)qt->detected << 1));
            if (qt->is_running && qt->default_ms)
                h = hash_u64(h, (uint64_t)(qt->default_ms - qt->remaining_ms) * 552ULL / qt->default_ms);
        }
        if (s->profile.enabled) {
            const RidePulse *p = &w->pulse;
            h = hash_u64(h, p->readings);
            h = hash_u64(h, p->bpm);
            h = hash_u64(h, p->peak_bpm);
            h = hash_u64(h, pulse_summary(p).mean_bpm);
            h = hash_u64(h, (uint64_t)(p->kcal * 10.0));
            h = hash_u64(h, p->covered_ms > 0 ? 1ULL : 0ULL);
            h = hash_u64(h, pulse_current(p, w->total_active_ms) ? 1ULL : 0ULL);
            if (!w->is_paused) {
                uint64_t next_s = p->next_ms > w->total_active_ms
                                      ? (p->next_ms - w->total_active_ms + 999ULL) / 1000ULL : 0ULL;
                h = hash_u64(h, next_s);
            }
        }
    }
    if (vm->camera && (w->screen == SCREEN_HEARTBEAT || (w->screen == SCREEN_TRACKER && s->profile.enabled))) {
        const IrCamera *cam = vm->camera;
        const HeartReading *hr = &cam->reading;
        h = hash_u64(h, (uint64_t)cam->running | ((uint64_t)cam->selected << 1) |
                        ((uint64_t)cam->mode << 2) | ((uint64_t)cam->quality << 5));
        h = hash_u64(h, (uint64_t)cam->id);
        h = hash_u64(h, cam->session_ms);
        h = hash_u64(h, cam->started_ms);
        h = hash_u64(h, cam->fps);
        h = hash_u64(h, cam->clipped_pct);
        h = hash_u64(h, (uint64_t)hr->status | ((uint64_t)hr->bpm << 8) | ((uint64_t)hr->samples << 24));
        h = hash_u64(h, hr->error);
        if (cam->running && hr->samples && w->screen == SCREEN_HEARTBEAT) {
            uint64_t elapsed_sec = vm->now_ms >= cam->started_ms ? (vm->now_ms - cam->started_ms) / 1000ULL : 0ULL;
            h = hash_u64(h, elapsed_sec);
        }
    }
    return h;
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
    ui->backbuf = (uint32_t *)calloc((size_t)UI_WIDTH * UI_HEIGHT, sizeof(uint32_t));
    ui->initialized = true;
    return 0;
}

void ui_exit(UiContext *ui) {
    if (!ui || !ui->initialized) return;
    free(ui->backbuf);
    ui->backbuf = NULL;
    framebufferClose(&ui->fb);
    ui->initialized = false;
    ui->has_frame = false;
}

void ui_invalidate(UiContext *ui) {
    if (ui) ui->has_frame = false;
}

bool ui_draw(UiContext *ui, const UiViewModel *vm) {
    if (!ui || !ui->initialized || !vm || !vm->workout) return false;
    const WorkoutState *w = vm->workout;
    bool quest_pulse = w->screen == SCREEN_TRACKER && w->is_event_active &&
                       vm->now_ms >= w->event_opened_ms &&
                       vm->now_ms - w->event_opened_ms <= 1900ULL;
    uint64_t hash = ui_view_hash(vm);
    if (ui->has_frame && !ui->anim.busy && !quest_pulse && hash == ui->last_frame_hash) {
        return false;
    }
    u32 stride = 0;
    uint32_t *buf = (uint32_t *)framebufferBegin(&ui->fb, &stride);
    if (buf) {
        uint32_t stride_px = stride / 4;
        if (ui->backbuf) {
            ui_render_to_buffer(ui->backbuf, UI_WIDTH, UI_HEIGHT, UI_WIDTH, vm, &ui->anim);
            if (stride_px == UI_WIDTH) {
                memcpy(buf, ui->backbuf, (size_t)UI_WIDTH * UI_HEIGHT * sizeof(uint32_t));
            } else {
                for (uint32_t y = 0; y < UI_HEIGHT; y++) {
                    memcpy(buf + y * stride_px, ui->backbuf + y * UI_WIDTH,
                           (size_t)UI_WIDTH * sizeof(uint32_t));
                }
            }
        } else {
            ui_render_to_buffer(buf, UI_WIDTH, UI_HEIGHT, stride_px, vm, &ui->anim);
        }
        framebufferEnd(&ui->fb);
    }
    ui->has_frame = true;
    ui->last_frame_hash = hash;
#ifdef WORKOUT_UI_TEST_HOOK
    workout_ui_test_record(vm, false);
#endif
    return true;
}

void ui_draw_black(UiContext *ui) {
    if (!ui || !ui->initialized) return;
    ui_invalidate(ui);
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
