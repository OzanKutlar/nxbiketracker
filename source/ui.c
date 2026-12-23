#include "ui.h"
#include "ui_font_aa.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef WORKOUT_UI_TEST_HOOK
extern void workout_ui_test_record(const UiViewModel *vm, bool is_black);
#endif

#define PI_UI 3.14159265f
#define TWO_PI_UI 6.28318531f
#define HALF_PI_UI 1.57079633f

enum {
    // Shared touch and drawing geometry.
    LEFT_X = 32, LEFT_Y = 76, LEFT_W = 616, LEFT_H = 572,
    RIGHT_X = 668, RIGHT_Y = 76, RIGHT_W = 580, RIGHT_H = 572,

    STEP_X = 52, STEP_W = 576, STEP_H = 44,
    STEP_MINUS_X = 414, STEP_BTN_W = 48, STEP_VAL_X = 468, STEP_VAL_W = 96, STEP_PLUS_X = 570,

    HEART_ROW_Y = 164, HEART_ROW_DY = 48, HEART_STEP_H = 42, HEART_BAR_Y = 590, HEART_BAR_H = 54,
    HEART_STOP_X = 698, HEART_STOP_W = 276,

    // Sub-views
    SUB_X = 36, SUB_Y = 76, SUB_W = 1208, SUB_H = 572,
    SUB_LIST_Y0 = 142, SUB_ROW_H = 60, SUB_ROW_DY = 68, SUB_VISIBLE = UI_LIST_ROWS,
    SUB_BTN_Y = 576, SUB_BTN_H = 52,
    SUB_RELOAD_X = 60, SUB_RELOAD_W = 210,
    SUB_RESET_X = 290, SUB_RESET_W = 225,
    SUB_ADD_X = 535, SUB_ADD_W = 220,
    EVT_UNDO_X = 775, EVT_UNDO_W = 199,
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

    // Home screen split layout (Left: Workout Setup, Right: Live Monthly/16 weeks Tracker)
    HOME_TAB_Z2_X = 48, HOME_TAB_INT_X = 310, HOME_TAB_Y = 66, HOME_TAB_W = 254, HOME_TAB_H = 38,
    HOME_PRE_X0 = 48, HOME_PRE_Y = 116, HOME_PRE_W = 122, HOME_PRE_H = 34, HOME_PRE_GAP = 9,
    HOME_STEP_X = 48, HOME_STEP_W = 516, HOME_STEP_Y0 = 160, HOME_STEP_H = 38, HOME_STEP_DY = 44,
    HOME_STEP_MINUS_X = 366, HOME_STEP_BTN_W = 44, HOME_STEP_VAL_X = 414, HOME_STEP_VAL_W = 100, HOME_STEP_PLUS_X = 518,
    HOME_OPT_X = 48, HOME_OPT_Y = 384, HOME_OPT_W = 516, HOME_OPT_H = 94,
    HOME_CHIP_Y0 = 392, HOME_CHIP_Y1 = 434, HOME_CHIP_H = 36,
    HOME_CHIP_X0 = 56, HOME_CHIP_W0 = 162, HOME_CHIP_X1 = 226, HOME_CHIP_W1 = 162, HOME_CHIP_X2 = 396, HOME_CHIP_W2 = 160,
    HOME_HEART_TOGGLE_X = HOME_CHIP_X1 + HOME_CHIP_W1 - 52,
    HOME_PREV_X = 48, HOME_PREV_Y = 486, HOME_PREV_W = 516, HOME_PREV_H = 70,
    HOME_START_X = 48, HOME_START_Y = 566, HOME_START_W = 516, HOME_START_H = 64,

    HOME_ACT_X = 589, HOME_ACT_Y = 58, HOME_ACT_W = 654, HOME_ACT_H = 586,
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
    GRID_GH_X0 = 496, GRID_GH_Y0 = 192, GRID_GH_CELL = 36, GRID_GH_PITCH = 43,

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

typedef enum {
    EASE_IN_OUT = 0,
    EASE_OUT_CUBIC = 1,
    EASE_OUT_BACK = 2,
} UiEaseKind;

typedef enum {
    ICON_NONE = 0,
    ICON_PLAY,
    ICON_PAUSE,
    ICON_SKIP,
    ICON_STOP,
    ICON_HEART,
    ICON_FLAME,
    ICON_CLOCK,
    ICON_SPEAKER_OFF,
    ICON_SPEAKER_LOW,
    ICON_SPEAKER_MED,
    ICON_SPEAKER_HIGH,
    ICON_RUMBLE,
    ICON_SPARK,
    ICON_LIST,
    ICON_CHEVRON_LEFT,
    ICON_CHEVRON_RIGHT,
    ICON_CHECK,
    ICON_MOON,
    ICON_REFRESH,
    ICON_PLUS,
    ICON_CALENDAR,
    ICON_GRID,
} UiIconKind;

static const unsigned PRESET_MINUTES[] = {30, 45, 60, 90};

// Preserve base phase RGB targets while layering rich atmospheric studio gradients.
static const Rgb COL_BG_SETUP    = {16, 21, 37};
static const Rgb COL_BG_WARMUP   = {24, 56, 100};
static const Rgb COL_BG_ZONE2    = {16, 66, 82};
static const Rgb COL_BG_FAST     = {84, 37, 71};
static const Rgb COL_BG_COOLDOWN = {41, 39, 84};
static const Rgb COL_BG_PAUSED   = {36, 44, 69};

static const Rgb COL_HEADER      = {11, 16, 32};
static const Rgb COL_CARD_DARK   = {25, 34, 59};
static const Rgb COL_INSET       = {17, 24, 46};
static const Rgb COL_BTN         = {48, 62, 96};
static const Rgb COL_BORDER      = {71, 90, 128};
static const Rgb COL_WHITE       = {246, 249, 255};
static const Rgb COL_MUTED       = {194, 205, 228};
static const Rgb COL_DIM         = {168, 183, 215};
static const Rgb COL_ACTIVE       = {18, 99, 102};
static const Rgb COL_AQUA    = {35, 229, 207};
static const Rgb COL_MINT = {117, 250, 233};
static const Rgb COL_SKY         = {104, 199, 255};
static const Rgb COL_BLUE        = {130, 167, 255};
static const Rgb COL_BLUE_LIGHT  = {180, 210, 255};
static const Rgb COL_RED         = {255, 104, 127};
static const Rgb COL_DANGER      = {166, 41, 75};
static const Rgb COL_TEAL        = {178, 160, 255};
static const Rgb COL_AMBER       = {255, 212, 92};
static const Rgb COL_BLACK       = {0, 0, 0};

// heatmap-style intensity ramps (emerald time + warm amber kcal).
static const Rgb COL_GRID_EMPTY   = {42, 56, 89};
static const Rgb COL_GRID_WEEKEND = {34, 45, 74};
static const Rgb COL_TIME_L1      = {24, 83, 102};
static const Rgb COL_TIME_L2      = {18, 116, 119};
static const Rgb COL_TIME_L3      = {58, 234, 209};
static const Rgb COL_KCAL_L1      = {104, 68, 33};
static const Rgb COL_KCAL_L2      = {153, 81, 34};
static const Rgb COL_KCAL_L3      = {255, 207, 87};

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

static float sin_rad_ui(float x) {
    int turns = (int)(x / TWO_PI_UI);
    x -= (float)turns * TWO_PI_UI;
    if (x > PI_UI) x -= TWO_PI_UI;
    if (x < -PI_UI) x += TWO_PI_UI;
    if (x > HALF_PI_UI) x = PI_UI - x;
    else if (x < -HALF_PI_UI) x = -PI_UI - x;
    float x2 = x * x;
    return x * (1.0f + x2 * (-1.0f / 6.0f + x2 * (1.0f / 120.0f +
                x2 * (-1.0f / 5040.0f + x2 * (1.0f / 362880.0f)))));
}

static float cos_rad_ui(float x) {
    return sin_rad_ui(x + HALF_PI_UI);
}

// Returns clockwise angle fraction in [0, 1) starting from 12 o'clock.
static float atan2_cw_top(float dx, float dy) {
    float ax = absf(dx), ay = absf(dy);
    if (ax < 1e-6f && ay < 1e-6f) return 0.0f;
    float u = (ax > ay) ? (ay / ax) : (ax / ay);
    float u2 = u * u;
    float ang = u * (0.9998660f + u2 * (-0.3302995f + u2 * (0.1801410f +
                     u2 * (-0.0851330f + u2 * 0.0208351f))));
    if (ay > ax) ang = HALF_PI_UI - ang;
    if (dx < 0.0f) ang = PI_UI - ang;
    if (dy < 0.0f) ang = -ang;
    float cw = (ang + HALF_PI_UI) / TWO_PI_UI;
    if (cw < 0.0f) cw += 1.0f;
    if (cw >= 1.0f) cw -= 1.0f;
    return cw;
}

static Rgb mix_color(Rgb a, Rgb b, float t) {
    t = clampf(t, 0.0f, 1.0f);
    return (Rgb){(uint8_t)(a.r + (b.r - a.r) * t + 0.5f),
                 (uint8_t)(a.g + (b.g - a.g) * t + 0.5f),
                 (uint8_t)(a.b + (b.b - a.b) * t + 0.5f)};
}

static Rgb lighten_color(Rgb c, float amt) {
    return mix_color(c, COL_WHITE, amt);
}

static Rgb darken_color(Rgb c, float amt) {
    return mix_color(c, COL_BLACK, amt);
}

static uint8_t scale_alpha(uint8_t base, uint8_t alpha) {
    return (uint8_t)(((unsigned)base * (unsigned)alpha + 127u) / 255u);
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

static void fill_grad_rect_v(Canvas *c, int x, int y, int w, int h, Rgb top, Rgb bot, uint8_t alpha) {
    if (w <= 0 || h <= 0 || alpha == 0) return;
    int y0 = y < 0 ? 0 : y;
    int y1 = (y + h) > c->h ? c->h : (y + h);
    float denom = h > 1 ? (float)(h - 1) : 1.0f;
    for (int row = y0; row < y1; row++) {
        float t = (float)(row - y) / denom;
        fill_span(c, x, x + w, row, mix_color(top, bot, t), alpha);
    }
}

static void fill_grad_rect_h(Canvas *c, int x, int y, int w, int h, Rgb left, Rgb right, uint8_t alpha) {
    if (w <= 0 || h <= 0 || alpha == 0) return;
    int x0 = x < 0 ? 0 : x;
    int x1 = (x + w) > c->w ? c->w : (x + w);
    int y0 = y < 0 ? 0 : y;
    int y1 = (y + h) > c->h ? c->h : (y + h);
    float denom = w > 1 ? (float)(w - 1) : 1.0f;
    for (int px = x0; px < x1; px++) {
        Rgb col = mix_color(left, right, (float)(px - x) / denom);
        for (int py = y0; py < y1; py++) blend_pixel(c, px, py, col, alpha);
    }
}

static float corner_cut(int row, int height, float radius) {
    int edge = row < height - 1 - row ? row : height - 1 - row;
    float dy = radius - (float)edge - 0.5f;
    if (dy <= 0.0f) return 0.0f;
    return radius - sqrtf_exact(radius * radius - dy * dy);
}

static void span_aa(Canvas *c, int y, float left, float right, Rgb col, uint8_t alpha) {
    left = clampf(left, 0.0f, (float)c->w);
    right = clampf(right, 0.0f, (float)c->w);
    if (right <= left) return;
    int x0 = (int)left, x1 = (int)right;
    if (x0 == x1) {
        blend_pixel(c, x0, y, col, (uint8_t)((right - left) * (float)alpha + 0.5f));
        return;
    }
    if (left > (float)x0) {
        blend_pixel(c, x0, y, col, (uint8_t)((1.0f - (left - (float)x0)) * (float)alpha + 0.5f));
        ++x0;
    }
    fill_span(c, x0, x1, y, col, alpha);
    if (right > (float)x1) blend_pixel(c, x1, y, col, (uint8_t)((right - (float)x1) * (float)alpha + 0.5f));
}

static void fill_round_rect(Canvas *c, int x, int y, int w, int h, float r, Rgb col, uint8_t alpha) {
    if (w <= 0 || h <= 0 || !alpha) return;
    r = clampf(r, 0.0f, 0.5f * (float)(w < h ? w : h));
    int rows = (int)(r + 0.499f);
    for (int row = 0; row < rows; ++row) {
        float cut = corner_cut(row, h, r);
        span_aa(c, y + row, (float)x + cut, (float)(x + w) - cut, col, alpha);
        span_aa(c, y + h - row - 1, (float)x + cut, (float)(x + w) - cut, col, alpha);
    }
    fill_rect(c, x, y + rows, w, h - rows * 2, col, alpha);
}

static void fill_grad_round_rect_v(Canvas *c, int x, int y, int w, int h, float r,
                                   Rgb top, Rgb bot, uint8_t alpha) {
    if (w <= 0 || h <= 0 || !alpha) return;
    r = clampf(r, 0.0f, 0.5f * (float)(w < h ? w : h));
    float denom = h > 1 ? (float)(h - 1) : 1.0f;
    for (int row = 0; row < h; ++row) {
        int py = y + row;
        if (py < 0 || py >= c->h) continue;
        float cut = corner_cut(row, h, r);
        Rgb col = mix_color(top, bot, (float)row / denom);
        span_aa(c, py, (float)x + cut, (float)(x + w) - cut, col, alpha);
    }
}

static void stroke_round_rect(Canvas *c, int x, int y, int w, int h, float r, int thick,
                              Rgb col, uint8_t alpha) {
    if (w <= 0 || h <= 0 || thick <= 0 || !alpha) return;
    r = clampf(r, 0.0f, 0.5f * (float)(w < h ? w : h));
    if (2 * thick >= w || 2 * thick >= h) {
        fill_round_rect(c, x, y, w, h, r, col, alpha);
        return;
    }
    float inner_r = r > (float)thick ? r - (float)thick : 0.0f;
    for (int row = 0; row < h; ++row) {
        float cut = corner_cut(row, h, r);
        if (row < thick || row >= h - thick) {
            span_aa(c, y + row, (float)x + cut, (float)(x + w) - cut, col, alpha);
        } else {
            float inner = (float)thick + corner_cut(row - thick, h - 2 * thick, inner_r);
            span_aa(c, y + row, (float)x + cut, (float)x + inner, col, alpha);
            span_aa(c, y + row, (float)(x + w) - inner, (float)(x + w) - cut, col, alpha);
        }
    }
}

static void draw_glow_round_rect(Canvas *c, int x, int y, int w, int h, float r, Rgb col, uint8_t strength) {
    if (strength < 4 || w <= 0 || h <= 0) return;
    static const int SPREADS[3] = {6, 4, 2};
    static const uint8_t WEIGHTS[3] = {24, 46, 84};
    for (int i = 0; i < 3; ++i) {
        int sp = SPREADS[i];
        uint8_t a = scale_alpha(WEIGHTS[i], strength);
        if (a > 0)
            stroke_round_rect(c, x - sp, y - sp, w + sp * 2, h + sp * 2, r + (float)sp, 2, col, a);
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

static void draw_line_aa(Canvas *c, float x0, float y0, float x1, float y1, float rad, Rgb col, uint8_t alpha) {
    if (rad <= 0.05f || alpha == 0) return;
    float minx = (x0 < x1 ? x0 : x1) - rad - 1.5f;
    float maxx = (x0 > x1 ? x0 : x1) + rad + 2.0f;
    float miny = (y0 < y1 ? y0 : y1) - rad - 1.5f;
    float maxy = (y0 > y1 ? y0 : y1) + rad + 2.0f;
    int ix0 = minx < 0.0f ? 0 : (int)minx;
    int iy0 = miny < 0.0f ? 0 : (int)miny;
    int ix1 = maxx > (float)c->w ? c->w : (int)maxx;
    int iy1 = maxy > (float)c->h ? c->h : (int)maxy;
    float vx = x1 - x0, vy = y1 - y0;
    float len2 = vx * vx + vy * vy;
    float cutoff = rad + 0.7f;
    float cutoff2 = cutoff * cutoff;
    for (int py = iy0; py < iy1; py++) {
        float fy = (float)py + 0.5f;
        for (int px = ix0; px < ix1; px++) {
            float fx = (float)px + 0.5f;
            float wx = fx - x0, wy = fy - y0;
            float t = len2 > 1e-6f ? clampf((wx * vx + wy * vy) / len2, 0.0f, 1.0f) : 0.0f;
            float dx = wx - t * vx, dy = wy - t * vy;
            float d2 = dx * dx + dy * dy;
            if (d2 >= cutoff2) continue;
            float cov = clampf(0.5f - (sqrtf_exact(d2) - rad), 0.0f, 1.0f);
            if (cov > 0.002f) blend_pixel(c, px, py, col, (uint8_t)(cov * (float)alpha + 0.5f));
        }
    }
}

// Single-pass anti-aliased circular arc with rounded endcaps (clockwise from 12 o'clock).
static void draw_arc_aa(Canvas *c, float cx, float cy, float radius, float half_w,
                        float start_frac, float sweep_frac, Rgb col, uint8_t alpha) {
    if (!c || !c->fb || radius <= 0.5f || half_w <= 0.1f || sweep_frac <= 0.0005f || alpha == 0) return;
    sweep_frac = clampf(sweep_frac, 0.0f, 1.0f);
    while (start_frac < 0.0f) start_frac += 1.0f;
    while (start_frac >= 1.0f) start_frac -= 1.0f;
    float r_out = radius + half_w + 1.0f;
    float r_in = radius - half_w - 1.0f;
    if (r_in < 0.0f) r_in = 0.0f;
    float r_out2 = r_out * r_out, r_in2 = r_in * r_in;
    float cap_cut = half_w + 0.8f;
    float cap_cut2 = cap_cut * cap_cut;
    bool full = sweep_frac >= 0.999f;
    float a0 = start_frac * TWO_PI_UI - HALF_PI_UI;
    float a1 = (start_frac + sweep_frac) * TWO_PI_UI - HALF_PI_UI;
    float sx = cx + radius * cos_rad_ui(a0), sy = cy + radius * sin_rad_ui(a0);
    float ex = cx + radius * cos_rad_ui(a1), ey = cy + radius * sin_rad_ui(a1);
    int ix0 = (int)(cx - r_out) - 1, ix1 = (int)(cx + r_out) + 2;
    int iy0 = (int)(cy - r_out) - 1, iy1 = (int)(cy + r_out) + 2;
    if (ix0 < 0) ix0 = 0;
    if (iy0 < 0) iy0 = 0;
    if (ix1 > c->w) ix1 = c->w;
    if (iy1 > c->h) iy1 = c->h;
    for (int py = iy0; py < iy1; py++) {
        float fy = (float)py + 0.5f;
        float dy = fy - cy;
        for (int px = ix0; px < ix1; px++) {
            float fx = (float)px + 0.5f;
            float dx = fx - cx;
            float d2 = dx * dx + dy * dy;
            if (d2 > r_out2 || d2 < r_in2) continue;
            float dist;
            if (full) {
                dist = absf(sqrtf_exact(d2) - radius);
            } else {
                float ang = atan2_cw_top(dx, dy);
                float rel = ang - start_frac;
                if (rel < 0.0f) rel += 1.0f;
                if (rel <= sweep_frac) {
                    dist = absf(sqrtf_exact(d2) - radius);
                } else {
                    float ds2 = (fx - sx) * (fx - sx) + (fy - sy) * (fy - sy);
                    float de2 = (fx - ex) * (fx - ex) + (fy - ey) * (fy - ey);
                    float m2 = ds2 < de2 ? ds2 : de2;
                    if (m2 >= cap_cut2) continue;
                    dist = sqrtf_exact(m2);
                }
            }
            float cov = clampf(0.5f - (dist - half_w), 0.0f, 1.0f);
            if (cov > 0.002f) blend_pixel(c, px, py, col, (uint8_t)(cov * (float)alpha + 0.5f));
        }
    }
}

static void draw_text_centered_shadow(Canvas *c, int cx, int y, const char *text, int px_h,
                                      UiFontWeight weight, Rgb col, uint8_t alpha,
                                      bool tabular, uint8_t shadow_a) {
    if (shadow_a > 0 && alpha > 0) {
        ui_font_draw_centered(c, cx, y + 2, text, px_h, weight, COL_BLACK,
                              scale_alpha(shadow_a, alpha), tabular);
    }
    ui_font_draw_centered(c, cx, y, text, px_h, weight, col, alpha, tabular);
}

// --- Custom Anti-Aliased Vector Icons ---

static void draw_play_icon(Canvas *c, float cx, float cy, float s, Rgb col, uint8_t alpha) {
    float x0 = cx - 0.34f * s, y0 = cy - 0.44f * s;
    float x1 = cx - 0.34f * s, y1 = cy + 0.44f * s;
    float x2 = cx + 0.46f * s, y2 = cy;
    int ix0 = (int)(x0 - 2.0f), ix1 = (int)(x2 + 2.5f);
    int iy0 = (int)(y0 - 2.0f), iy1 = (int)(y1 + 2.5f);
    if (ix0 < 0) ix0 = 0;
    if (iy0 < 0) iy0 = 0;
    if (ix1 > c->w) ix1 = c->w;
    if (iy1 > c->h) iy1 = c->h;
    float e1x = x2 - x0, e1y = y2 - y0;
    float l1 = sqrtf_exact(e1x * e1x + e1y * e1y);
    float n1x = e1y / l1, n1y = -e1x / l1;
    float e2x = x1 - x2, e2y = y1 - y2;
    float l2 = sqrtf_exact(e2x * e2x + e2y * e2y);
    float n2x = e2y / l2, n2y = -e2x / l2;
    for (int py = iy0; py < iy1; py++) {
        float fy = (float)py + 0.5f;
        for (int px = ix0; px < ix1; px++) {
            float fx = (float)px + 0.5f;
            float d0 = x0 - fx;
            float d1 = (fx - x0) * n1x + (fy - y0) * n1y;
            float d2 = (fx - x2) * n2x + (fy - y2) * n2y;
            float d = d0 > d1 ? d0 : d1;
            if (d2 > d) d = d2;
            float cov = clampf(0.5f - d, 0.0f, 1.0f);
            if (cov > 0.002f) blend_pixel(c, px, py, col, (uint8_t)(cov * (float)alpha + 0.5f));
        }
    }
}

static void draw_pause_icon(Canvas *c, float cx, float cy, float s, Rgb col, uint8_t alpha) {
    int bw = (int)(s * 0.24f + 0.5f);
    if (bw < 3) bw = 3;
    int bh = (int)(s * 0.84f + 0.5f);
    int gap = (int)(s * 0.16f + 0.5f);
    if (gap < 2) gap = 2;
    int y = (int)(cy - (float)bh * 0.5f + 0.5f);
    fill_round_rect(c, (int)(cx + 0.5f) - gap / 2 - bw, y, bw, bh, 1.8f, col, alpha);
    fill_round_rect(c, (int)(cx + 0.5f) + (gap + 1) / 2, y, bw, bh, 1.8f, col, alpha);
}

static void draw_skip_icon(Canvas *c, float cx, float cy, float s, Rgb col, uint8_t alpha) {
    draw_play_icon(c, cx - 0.14f * s, cy, s * 0.86f, col, alpha);
    int bw = (int)(s * 0.17f + 0.5f);
    if (bw < 2) bw = 2;
    int bh = (int)(s * 0.78f + 0.5f);
    fill_round_rect(c, (int)(cx + 0.26f * s), (int)(cy - (float)bh * 0.5f + 0.5f), bw, bh, 1.5f, col, alpha);
}

static void draw_stop_icon(Canvas *c, float cx, float cy, float s, Rgb col, uint8_t alpha) {
    int sz = (int)(s * 0.76f + 0.5f);
    fill_round_rect(c, (int)(cx - (float)sz * 0.5f + 0.5f), (int)(cy - (float)sz * 0.5f + 0.5f),
                    sz, sz, 2.5f, col, alpha);
}

static void draw_heart_icon(Canvas *c, float cx, float cy, float s, Rgb col, uint8_t alpha) {
    if (s <= 1.0f || alpha == 0) return;
    int ix0 = (int)(cx - s * 0.8f) - 1, ix1 = (int)(cx + s * 0.8f) + 2;
    int iy0 = (int)(cy - s * 0.7f) - 1, iy1 = (int)(cy + s * 0.7f) + 2;
    if (ix0 < 0) ix0 = 0;
    if (iy0 < 0) iy0 = 0;
    if (ix1 > c->w) ix1 = c->w;
    if (iy1 > c->h) iy1 = c->h;
    for (int py = iy0; py < iy1; py++) {
        float fy = (float)py + 0.5f;
        float y = (cy + 0.55f * s - fy) / s;
        for (int px = ix0; px < ix1; px++) {
            float fx = (float)px + 0.5f;
            float x = absf((fx - cx) / s);
            float d;
            if (y + x > 1.0f) {
                float dx = x - 0.25f, dy = y - 0.75f;
                d = sqrtf_exact(dx * dx + dy * dy) - 0.35355339f;
            } else {
                float d1 = x * x + (y - 1.0f) * (y - 1.0f);
                float m = 0.5f * (x + y);
                if (m < 0.0f) m = 0.0f;
                float d2 = (x - m) * (x - m) + (y - m) * (y - m);
                float sign = (x - y) >= 0.0f ? 1.0f : -1.0f;
                d = sqrtf_exact(d1 < d2 ? d1 : d2) * sign;
            }
            float cov = clampf(0.5f - d * s, 0.0f, 1.0f);
            if (cov > 0.002f) blend_pixel(c, px, py, col, (uint8_t)(cov * (float)alpha + 0.5f));
        }
    }
}

static void draw_flame_icon(Canvas *c, float cx, float cy, float s, Rgb col, uint8_t alpha) {
    if (s <= 1.0f || alpha == 0) return;
    int ix0 = (int)(cx - s * 0.6f) - 1, ix1 = (int)(cx + s * 0.6f) + 2;
    int iy0 = (int)(cy - s * 0.65f) - 1, iy1 = (int)(cy + s * 0.65f) + 2;
    if (ix0 < 0) ix0 = 0;
    if (iy0 < 0) iy0 = 0;
    if (ix1 > c->w) ix1 = c->w;
    if (iy1 > c->h) iy1 = c->h;
    Rgb core = lighten_color(col, 0.55f);
    for (int py = iy0; py < iy1; py++) {
        float fy = (float)py + 0.5f;
        float t = ((fy - cy) / s + 0.52f) / 1.02f;
        if (t < -0.08f || t > 1.08f) continue;
        float tc = clampf(t, 0.0f, 1.0f);
        float hw = 0.39f * 2.598f * tc * sqrtf_exact(1.0f - tc);
        float v_cov = clampf(t * s * 1.1f + 0.4f, 0.0f, 1.0f) *
                      clampf((1.0f - t) * s * 1.1f + 0.4f, 0.0f, 1.0f);
        for (int px = ix0; px < ix1; px++) {
            float fx = (float)px + 0.5f;
            float u = absf((fx - cx) / s);
            float h_cov = clampf(0.5f - (u - hw) * s, 0.0f, 1.0f);
            float cov = h_cov * v_cov;
            if (cov <= 0.002f) continue;
            float ic = clampf(1.0f - sqrtf_exact(u * u * 5.0f + (tc - 0.72f) * (tc - 0.72f) * 8.0f), 0.0f, 1.0f);
            blend_pixel(c, px, py, mix_color(col, core, ic * 0.75f), (uint8_t)(cov * (float)alpha + 0.5f));
        }
    }
}

static void draw_clock_icon(Canvas *c, float cx, float cy, float s, Rgb col, uint8_t alpha) {
    float r = s * 0.44f;
    draw_arc_aa(c, cx, cy, r, 1.05f, 0.0f, 1.0f, col, alpha);
    draw_line_aa(c, cx, cy, cx, cy - r * 0.58f, 0.95f, col, alpha);
    draw_line_aa(c, cx, cy, cx + r * 0.46f, cy + r * 0.14f, 0.95f, col, alpha);
}

static void draw_speaker_icon(Canvas *c, float cx, float cy, float s, int level, Rgb col, uint8_t alpha) {
    int bx = (int)(cx - 0.46f * s);
    int by = (int)(cy - 0.18f * s);
    int bw = (int)(0.24f * s + 0.5f);
    int bh = (int)(0.36f * s + 0.5f);
    if (bw < 3) bw = 3;
    if (bh < 5) bh = 5;
    fill_round_rect(c, bx, by, bw, bh, 1.0f, col, alpha);
    draw_line_aa(c, cx - 0.24f * s, cy - 0.16f * s, cx + 0.02f * s, cy - 0.38f * s, 1.2f, col, alpha);
    draw_line_aa(c, cx - 0.24f * s, cy + 0.16f * s, cx + 0.02f * s, cy + 0.38f * s, 1.2f, col, alpha);
    draw_line_aa(c, cx + 0.02f * s, cy - 0.36f * s, cx + 0.02f * s, cy + 0.36f * s, 1.2f, col, alpha);
    if (level <= 0) {
        draw_line_aa(c, cx + 0.16f * s, cy - 0.22f * s, cx + 0.48f * s, cy + 0.22f * s, 1.15f, COL_RED, alpha);
        draw_line_aa(c, cx + 0.48f * s, cy - 0.22f * s, cx + 0.16f * s, cy + 0.22f * s, 1.15f, COL_RED, alpha);
    } else {
        for (int i = 0; i < level && i < 3; ++i) {
            float rr = s * (0.24f + 0.15f * (float)i);
            draw_arc_aa(c, cx + 0.02f * s, cy, rr, 0.9f, 0.15f, 0.20f, col, alpha);
        }
    }
}

static void draw_rumble_icon(Canvas *c, float cx, float cy, float s, Rgb col, uint8_t alpha) {
    int rw = (int)(s * 0.36f + 0.5f);
    int rh = (int)(s * 0.68f + 0.5f);
    if (rw < 4) rw = 4;
    if (rh < 8) rh = 8;
    fill_round_rect(c, (int)(cx - (float)rw * 0.5f + 0.5f), (int)(cy - (float)rh * 0.5f + 0.5f),
                    rw, rh, 2.5f, col, alpha);
    draw_arc_aa(c, cx + 0.14f * s, cy, s * 0.32f, 0.95f, 0.15f, 0.20f, col, alpha);
    draw_arc_aa(c, cx - 0.14f * s, cy, s * 0.32f, 0.95f, 0.65f, 0.20f, col, alpha);
}

static void draw_spark_icon(Canvas *c, float cx, float cy, float s, Rgb col, uint8_t alpha) {
    float r = s * 0.46f;
    draw_line_aa(c, cx, cy - r, cx, cy + r, 1.25f, col, alpha);
    draw_line_aa(c, cx - r, cy, cx + r, cy, 1.25f, col, alpha);
    float d = r * 0.58f;
    draw_line_aa(c, cx - d, cy - d, cx + d, cy + d, 0.95f, col, scale_alpha(200, alpha));
    draw_line_aa(c, cx + d, cy - d, cx - d, cy + d, 0.95f, col, scale_alpha(200, alpha));
    fill_circle_aa(c, cx, cy, s * 0.16f, col, alpha);
}

static void draw_list_icon(Canvas *c, float cx, float cy, float s, Rgb col, uint8_t alpha) {
    float x0 = cx - 0.42f * s, x1 = cx + 0.44f * s;
    for (int i = -1; i <= 1; ++i) {
        float ly = cy + (float)i * 0.30f * s;
        fill_circle_aa(c, x0, ly, 1.3f, col, alpha);
        draw_line_aa(c, x0 + 0.24f * s, ly, x1, ly, 1.05f, col, alpha);
    }
}

static void draw_chevron_icon(Canvas *c, float cx, float cy, float s, bool right, Rgb col, uint8_t alpha) {
    float dx = right ? 0.20f * s : -0.20f * s;
    draw_line_aa(c, cx - dx, cy - 0.36f * s, cx + dx, cy, 1.35f, col, alpha);
    draw_line_aa(c, cx + dx, cy, cx - dx, cy + 0.36f * s, 1.35f, col, alpha);
}

static void draw_check_icon(Canvas *c, float cx, float cy, float s, Rgb col, uint8_t alpha) {
    draw_line_aa(c, cx - 0.38f * s, cy + 0.02f * s, cx - 0.08f * s, cy + 0.32f * s, s * 0.105f, col, alpha);
    draw_line_aa(c, cx - 0.08f * s, cy + 0.32f * s, cx + 0.42f * s, cy - 0.28f * s, s * 0.105f, col, alpha);
}

static void draw_moon_icon(Canvas *c, float cx, float cy, float r, Rgb col, uint8_t alpha) {
    int ix0 = (int)(cx - r) - 2, ix1 = (int)(cx + r) + 2;
    int iy0 = (int)(cy - r) - 2, iy1 = (int)(cy + r) + 2;
    if (ix0 < 0) ix0 = 0;
    if (iy0 < 0) iy0 = 0;
    if (ix1 > c->w) ix1 = c->w;
    if (iy1 > c->h) iy1 = c->h;
    float ox = cx + 0.38f * r, oy = cy - 0.22f * r, cut_r = r * 0.84f;
    for (int py = iy0; py < iy1; py++) {
        float fy = (float)py + 0.5f;
        for (int px = ix0; px < ix1; px++) {
            float fx = (float)px + 0.5f;
            float d1 = sqrtf_exact((fx - cx) * (fx - cx) + (fy - cy) * (fy - cy)) - r;
            float d2 = cut_r - sqrtf_exact((fx - ox) * (fx - ox) + (fy - oy) * (fy - oy));
            float d = d1 > d2 ? d1 : d2;
            float cov = clampf(0.5f - d, 0.0f, 1.0f);
            if (cov > 0.002f) blend_pixel(c, px, py, col, (uint8_t)(cov * (float)alpha + 0.5f));
        }
    }
}

static void draw_bolt_icon(Canvas *c, float cx, float cy, float s, Rgb col, uint8_t alpha) {
    draw_line_aa(c, cx + 0.12f * s, cy - 0.44f * s, cx - 0.18f * s, cy + 0.02f * s, 1.0f, col, alpha);
    draw_line_aa(c, cx - 0.18f * s, cy + 0.02f * s, cx + 0.16f * s, cy + 0.02f * s, 1.0f, col, alpha);
    draw_line_aa(c, cx + 0.16f * s, cy + 0.02f * s, cx - 0.12f * s, cy + 0.44f * s, 1.0f, col, alpha);
}

static void draw_refresh_icon(Canvas *c, float cx, float cy, float s, Rgb col, uint8_t alpha) {
    float r = s * 0.36f;
    draw_arc_aa(c, cx, cy, r, 1.15f, 0.08f, 0.74f, col, alpha);
    draw_line_aa(c, cx + 0.16f * s, cy - 0.36f * s, cx + 0.36f * s, cy - 0.18f * s, 1.1f, col, alpha);
    draw_line_aa(c, cx + 0.36f * s, cy - 0.18f * s, cx + 0.10f * s, cy - 0.12f * s, 1.1f, col, alpha);
}

static void draw_plus_icon(Canvas *c, float cx, float cy, float s, Rgb col, uint8_t alpha) {
    float r = s * 0.38f;
    draw_line_aa(c, cx - r, cy, cx + r, cy, 1.25f, col, alpha);
    draw_line_aa(c, cx, cy - r, cx, cy + r, 1.25f, col, alpha);
}

static void draw_calendar_icon(Canvas *c, float cx, float cy, float s, Rgb col, uint8_t alpha) {
    int w = (int)(s * 0.84f + 0.5f), h = (int)(s * 0.78f + 0.5f);
    int x = (int)(cx - (float)w * 0.5f + 0.5f), y = (int)(cy - (float)h * 0.5f + 0.5f);
    stroke_round_rect(c, x, y, w, h, 2.5f, 1, col, alpha);
    fill_rect(c, x + 1, y + 3, w - 2, 2, col, alpha);
    fill_rect(c, x + 3, y + 7, 2, 2, col, alpha);
    fill_rect(c, x + w - 5, y + 7, 2, 2, col, alpha);
}

static void draw_grid_icon(Canvas *c, float cx, float cy, float s, Rgb col, uint8_t alpha) {
    int cell = (int)(s * 0.24f + 0.5f);
    if (cell < 3) cell = 3;
    int pitch = cell + 2;
    int x0 = (int)(cx - (float)(pitch + cell / 2) + 0.5f);
    int y0 = (int)(cy - (float)(pitch + cell / 2) + 0.5f);
    for (int r = 0; r < 3; ++r) {
        for (int cl = 0; cl < 3; ++cl) {
            uint8_t ca = ((r + cl) % 2 == 0) ? alpha : scale_alpha(150, alpha);
            fill_round_rect(c, x0 + cl * pitch, y0 + r * pitch, cell, cell, 1.0f, col, ca);
        }
    }
}

static void draw_ui_icon(Canvas *c, UiIconKind icon, float cx, float cy, float s, Rgb col, uint8_t alpha) {
    switch (icon) {
    case ICON_PLAY: draw_play_icon(c, cx, cy, s, col, alpha); break;
    case ICON_PAUSE: draw_pause_icon(c, cx, cy, s, col, alpha); break;
    case ICON_SKIP: draw_skip_icon(c, cx, cy, s, col, alpha); break;
    case ICON_STOP: draw_stop_icon(c, cx, cy, s, col, alpha); break;
    case ICON_HEART: draw_heart_icon(c, cx, cy, s, col, alpha); break;
    case ICON_FLAME: draw_flame_icon(c, cx, cy, s, col, alpha); break;
    case ICON_CLOCK: draw_clock_icon(c, cx, cy, s, col, alpha); break;
    case ICON_SPEAKER_OFF: draw_speaker_icon(c, cx, cy, s, 0, col, alpha); break;
    case ICON_SPEAKER_LOW: draw_speaker_icon(c, cx, cy, s, 1, col, alpha); break;
    case ICON_SPEAKER_MED: draw_speaker_icon(c, cx, cy, s, 2, col, alpha); break;
    case ICON_SPEAKER_HIGH: draw_speaker_icon(c, cx, cy, s, 3, col, alpha); break;
    case ICON_RUMBLE: draw_rumble_icon(c, cx, cy, s, col, alpha); break;
    case ICON_SPARK: draw_spark_icon(c, cx, cy, s, col, alpha); break;
    case ICON_LIST: draw_list_icon(c, cx, cy, s, col, alpha); break;
    case ICON_CHEVRON_LEFT: draw_chevron_icon(c, cx, cy, s, false, col, alpha); break;
    case ICON_CHEVRON_RIGHT: draw_chevron_icon(c, cx, cy, s, true, col, alpha); break;
    case ICON_CHECK: draw_check_icon(c, cx, cy, s, col, alpha); break;
    case ICON_MOON: draw_moon_icon(c, cx, cy, s * 0.44f, col, alpha); break;
    case ICON_REFRESH: draw_refresh_icon(c, cx, cy, s, col, alpha); break;
    case ICON_PLUS: draw_plus_icon(c, cx, cy, s, col, alpha); break;
    case ICON_CALENDAR: draw_calendar_icon(c, cx, cy, s, col, alpha); break;
    case ICON_GRID: draw_grid_icon(c, cx, cy, s, col, alpha); break;
    default: break;
    }
}

// A short wheelbase road bike. The same geometry is used for the header and rider.
static void draw_bike(Canvas *c, int x, int y, float s, Rgb frame, Rgb rim) {
    for (int wheel = -1; wheel <= 1; wheel += 2) {
        float cx = x + wheel * 43*s;
        draw_arc_aa(c, cx, y, 27*s, 4*s, 0, 1, COL_HEADER, 255);
        draw_arc_aa(c, cx, y, 26*s, 2*s, 0, 1, rim, 255);
        fill_circle_aa(c, cx, y, 4*s, rim, 255);
    }
    static const int lines[][4] = {
        {-43,0,-20,-36}, {-43,0,-4,0}, {-4,0,-22,-44}, {-19,-34,27,-37},
        {-4,0,30,-29}, {43,0,24,-48}, {24,-48,36,-48}, {-31,-44,-14,-44}
    };
    for (unsigned i = 0; i < sizeof(lines)/sizeof(lines[0]); ++i) {
        const int *p = lines[i];
        draw_line_aa(c, x+p[0]*s, y+p[1]*s, x+p[2]*s, y+p[3]*s, 3*s, i<6 ? frame : rim, 255);
    }
    fill_circle_aa(c, x-4*s, y, 6*s, rim, 255);
}

static void draw_rider(Canvas *c, int x, int y) {
    const Rgb peach = {255,196,147};
    draw_bike(c, x, y, 1.0f, COL_AQUA, COL_WHITE);
    draw_line_aa(c, x-20,y-50, x-27,y-26, 7, COL_HEADER,255);
    draw_line_aa(c, x-27,y-26, x-16,y-12, 5, peach,255);
    draw_line_aa(c, x-20,y-52, x+6,y-74, 11, COL_RED,255);
    draw_line_aa(c, x-14,y-63, x+6,y-78, 6, COL_RED,255);
    draw_line_aa(c, x-23,y-60, x-15,y-51, 2, COL_WHITE,255);
    draw_line_aa(c, x-21,y-48, x+2,y-42, 9, COL_HEADER,255);
    draw_line_aa(c, x+2,y-42, x+14,y-36, 6, peach,255);
    draw_line_aa(c, x+14,y-36, x+5,y+8, 5, peach,255);
    draw_line_aa(c, x+5,y+8, x+16,y+8, 4, COL_WHITE,255);
    draw_line_aa(c, x+8,y-74, x+14,y-54, 5, peach,255);
    draw_line_aa(c, x+14,y-54, x+33,y-49, 4, peach,255);
    draw_line_aa(c, x+5,y-76, x+9,y-67, 7, COL_RED,255);
    fill_circle_aa(c, x+20,y-88, 11, peach,255);
    draw_line_aa(c, x+10,y-95, x+26,y-95, 6, COL_WHITE,255);
    draw_line_aa(c, x+18,y-89, x+32,y-89, 2.5f, COL_HEADER,255);
}

// Scanline triangles keep the mountain layers cheap and allow off-screen peaks.
static void peak(Canvas *c, int x, int base, int left, int right, int h, Rgb col) {
    if (h < 1) return;
    for (int i = 0; i < h; ++i) {
        float t = (float)(i+1)/h;
        span_aa(c, base - h + i, x-left*t, x+right*t, col, 255);
    }
}

static void fir(Canvas *c, int x, int base, int h, Rgb col) {
    fill_rect(c, x-h/36, base-h/3, h/18+1, h/3, col, 255);
    for (int i = 0; i < 3; ++i) {
        int r = h*(6+i*2)/48;
        peak(c,x,base-h*(5-2*i)/12,r,r,h/2,col);
    }
}

static void panorama(Canvas *c, Rgb sky, bool paused, bool results, unsigned motion) {
    int horizon = results ? 566 : 461;
    Rgb far = mix_color(sky, COL_BLUE, 0.56f);
    Rgb mid = mix_color(sky, COL_SKY, 0.29f);
    Rgb close = mix_color(sky, COL_HEADER, 0.54f);
    int sun = horizon - 172;
    int sun_x = results ? 1150 : 1092;
    fill_grad_rect_v(c,0,horizon-265,1280,265,sky,mix_color(sky,COL_SKY,0.64f),255);
    Rgb glow = paused ? COL_BLUE_LIGHT : COL_AMBER;
    fill_circle_aa(c, sun_x, sun, 93, glow, 18);
    fill_circle_aa(c, sun_x, sun, 74, glow, 30);
    fill_circle_aa(c, sun_x, sun, 57, glow, 255);
    for (int i=0; i<4; ++i)
        fill_round_rect(c, sun_x-64, sun+6+i*9, 128, 2+i, 2, sky, 200);
    for (int i=0; i<12; ++i) {
        int px = (i*397+59+1320-(int)(motion/6%1320))%1320-30;
        int py = horizon-256+(i*61)%110;
        fill_round_rect(c,px,py,27+(i*23)%73,3,1.5f,COL_WHITE,95);
    }
    peak(c,47,horizon,140,308,187,far);
    peak(c,263,horizon,244,288,221,far);
    peak(c,927,horizon,260,290,187,far);
    peak(c,1245,horizon,254,250,203,far);
    peak(c,263,horizon-182,43,51,39,COL_BLUE_LIGHT);
    peak(c,263,horizon,70,275,220,mid);
    peak(c,1245,horizon-157,58,56,46,COL_BLUE_LIGHT);
    peak(c,1245,horizon,90,275,203,mid);
    peak(c,0,horizon,100,381,140,mid);
    peak(c,1170,horizon,265,218,112,mid);
    for (int i=0; i<34; ++i) {
        int x = (i*79+350+(i%2 ? 1 : -1)*(int)(motion/2%350))%350;
        int height = 25 + (i*13)%36 + x/9;
        fir(c,i%2 ? 1280-x : x,horizon-30,height,close);
    }
    peak(c,0,horizon,10,434,96,close);
    peak(c,1280,horizon,422,10,91,close);
    fir(c,24,horizon,195,COL_HEADER);
    fir(c,64,horizon,135,COL_HEADER);
    fir(c,1252,horizon,168,COL_HEADER);
    fir(c,1192,horizon,108,COL_HEADER);
    fill_rect(c,0,horizon,1280,660-horizon,COL_HEADER,255);
    fill_rect(c,0,horizon-4,1280,4,COL_BLUE_LIGHT,165);
    for (int x=-(int)(motion%96); x<1280; x+=96) fill_rect(c,x,horizon+13,52,3,COL_WHITE,88);
    draw_rider(c,results ? (int)motion : 174,horizon-32);
    // Keep the middle of the scene quiet behind the timer, including hour-long rides.
    for (int i=0; i<124; ++i) {
        uint8_t alpha = (uint8_t)(255*i/124);
        fill_rect(c,250+i,horizon-265,1,287,sky,alpha);
        fill_rect(c,1029-i,horizon-265,1,287,sky,alpha);
    }
    fill_rect(c,374,horizon-265,532,287,sky,255);
    for (int i=0;i<32;++i)
        fill_span(c,0,1280,horizon-10+i,COL_HEADER,(uint8_t)(255*i/31));
}

static void draw_ambient_backdrop(Canvas *c, Rgb base, const UiViewModel *vm) {
    const WorkoutState *workout=vm->workout;
    if (workout->screen == SCREEN_TRACKER) {
        fill_grad_rect_v(c,0,0,c->w,196,COL_HEADER,base,255);
        if(vm->fit && (vm->fit->book.flags&STILL_SKY)) fill_grad_rect_v(c,0,196,c->w,c->h-196,base,COL_HEADER,255);
        else panorama(c,base,workout->is_paused,false,vm->fit ? workout->total_active_ms/32 : 0);
        return;
    }
    fill_grad_rect_v(c,0,0,c->w,c->h,base,COL_HEADER,255);
    fill_circle_aa(c,815,35,22,COL_AMBER,245);
    for (int i=0; i<7; ++i) {
        int x=550+i*66;
        peak(c,x,58,83,82,16+(i*17)%31,i%2 ? COL_BTN : COL_ACTIVE);
    }
    peak(c,731,58,124,115,28,COL_INSET);
    peak(c,871,58,110,91,35,COL_INSET);
    for (int i=0;i<14;++i) fir(c,553+i*34,58,9+(i*11)%22,COL_HEADER);
}

static void panel(Canvas *c, int x, int y, int w, int h, int r, Rgb bg) {
    fill_round_rect(c,x,y+5,w,h,r,COL_BLACK,78);
    fill_round_rect(c,x,y,w,h,r,bg,255);
    stroke_round_rect(c,x,y,w,h,r,1,COL_BLUE_LIGHT,46);
}

static void group_box(Canvas *c, int x, int y, int w, int h) {
    fill_round_rect(c,x,y,w,h,12,COL_INSET,255);
}

static void action_icon(Canvas *c, int x, int y, int w, int h, UiIconKind icon,
                        const char *label, Rgb bg, int px) {
    bool primary = bg.r == COL_ACTIVE.r && bg.g == COL_ACTIVE.g && bg.b == COL_ACTIVE.b;
    Rgb ink = primary ? COL_HEADER : COL_WHITE;
    float radius = h >= 44 ? 15.0f : 10.0f;
    fill_round_rect(c, x, y + 3, w, h, radius, primary ? COL_ACTIVE : COL_HEADER, 215);
    fill_round_rect(c, x, y, w, h, radius, primary ? COL_AQUA : bg, 255);
    stroke_round_rect(c, x, y, w, h, radius, 1, COL_WHITE, primary ? 88 : 26);
    int reserve = icon == ICON_NONE ? 0 : px + 10;
    for (; label && px > 12 && ui_font_measure(label, px, UI_FONT_BOLD, false) + reserve > w - 12; --px) {}
    UiFontWeight weight = px > 20 ? UI_FONT_BOLD : UI_FONT_SEMIBOLD;
    if (icon != ICON_NONE && label && label[0]) {
        float isz = (float)px * 0.92f;
        int gap = px >= 20 ? 10 : 7;
        int tw = ui_font_measure(label, px, weight, false);
        int total = (int)isz + gap + tw;
        int sx = x + (w - total) / 2;
        draw_ui_icon(c, icon, (float)sx + isz * 0.5f, (float)y + (float)h * 0.5f, isz, ink, 250);
        ui_font_draw(c, sx + (int)isz + gap, y + (h - px) / 2 + 1, label, px, weight, ink, 255, 0, false);
    } else if (icon != ICON_NONE) {
        draw_ui_icon(c, icon, (float)x + (float)w * 0.5f, (float)y + (float)h * 0.5f,
                     (float)px * 0.95f, ink, 250);
    } else if (label && label[0]) {
        ui_font_draw_centered(c, x + w / 2, y + (h - px) / 2 + 1, label, px, weight, ink, 255, false);
    }
}

static void action(Canvas *c, int x, int y, int w, int h, const char *label, Rgb bg, int px) {
    action_icon(c, x, y, w, h, ICON_NONE, label, bg, px);
}

static void draw_battery(Canvas *c, int right_x, int y, const UiViewModel *vm) {
    if (!vm || !vm->has_battery) return;
    enum { BODY_W = 44, BODY_H = 20, NUB_W = 4 };
    int bx = right_x - (BODY_W + NUB_W);
    uint8_t pct = vm->battery_pct > 100 ? 100 : vm->battery_pct;

    char pct_buf[8];
    snprintf(pct_buf, sizeof(pct_buf), "%u%%", (unsigned)pct);
    int tw = ui_font_measure(pct_buf, 17, UI_FONT_SEMIBOLD, true);
    ui_font_draw(c, bx - 10 - tw, y + 2, pct_buf, 17, UI_FONT_SEMIBOLD, COL_WHITE, 235, 0, true);

    Rgb fill = COL_AQUA;
    if (vm->charging) fill = COL_SKY;
    else if (pct <= 10) fill = COL_RED;
    else if (pct <= 20) fill = COL_AMBER;

    if (!vm->charging && pct <= 20) {
        draw_glow_round_rect(c, bx, y, BODY_W, BODY_H, 5.0f, fill, 120);
    }
    fill_round_rect(c, bx, y, BODY_W, BODY_H, 5.0f, COL_INSET, 235);
    stroke_round_rect(c, bx, y, BODY_W, BODY_H, 5.0f, 2, COL_MUTED, 215);
    fill_round_rect(c, bx + BODY_W, y + 5, NUB_W, 10, 2.0f, COL_MUTED, 215);

    int max_fw = BODY_W - 8;
    int fw = (max_fw * (int)pct + 50) / 100;
    if (pct > 0 && fw < 3) fw = 3;
    if (fw > 0) {
        fill_grad_round_rect_v(c, bx + 4, y + 4, fw, BODY_H - 8, 2.5f,
                               lighten_color(fill, 0.16f), darken_color(fill, 0.10f), 245);
    }
    if (vm->charging) {
        draw_bolt_icon(c, (float)bx + (float)BODY_W * 0.5f, (float)y + (float)BODY_H * 0.5f, 13.0f, COL_WHITE, 255);
    }
}

static int draw_button_hint(Canvas *c, int x, int y, const char *glyph, const char *label, Rgb badge_col) {
    bool shoulder = glyph[0] == 'Z' || glyph[0] == 'L' || glyph[0] == 'R';
    int wide = shoulder ? ui_font_measure(glyph, 16, UI_FONT_BOLD, false) + 22 : 29;
    Rgb cap = mix_color(COL_WHITE, badge_col, 0.74f);
    fill_round_rect(c, x, y, wide, 29, shoulder ? 8.0f : 14.5f, cap, 255);
    ui_font_draw_centered(c, x + wide / 2, y + 6, glyph, 17, UI_FONT_BOLD, COL_HEADER, 255, false);
    ui_font_draw(c, x + wide + 9, y + 5, label, 18, UI_FONT_SEMIBOLD, COL_WHITE, 255, 0, false);
    return x + wide + 9 + ui_font_measure(label, 18, UI_FONT_SEMIBOLD, false) + 25;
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

// Expressive easing curves: symmetric cubic S-curve, snappy ease-out, subtle spring back.
static float ease_curve(float t, UiEaseKind kind) {
    t = clampf(t, 0.0f, 1.0f);
    if (kind == EASE_OUT_CUBIC) {
        float u = 1.0f - t;
        return 1.0f - u * u * u;
    }
    if (kind == EASE_OUT_BACK) {
        float u = t - 1.0f;
        const float s = 1.15f;
        return 1.0f + u * u * ((s + 1.0f) * u + s);
    }
    if (t < 0.5f) return 4.0f * t * t * t;
    float u = 1.0f - t;
    return 1.0f - 4.0f * u * u * u;
}

static void transition_ex(UiAnimator *anim, UiTransition *v, float target,
                          unsigned duration, UiEaseKind kind, bool snap) {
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
    v->value = v->start + (target - v->start) * ease_curve((float)age / (float)duration, kind);
    anim->busy = true;
}

static void transition(UiAnimator *anim, UiTransition *v, float target,
                       unsigned duration, bool snap) {
    transition_ex(anim, v, target, duration, EASE_IN_OUT, snap);
}

static unsigned first_visible(unsigned scroll, unsigned count, unsigned rows) {
    if (count <= rows) return 0;
    return scroll < count - rows ? scroll : count - rows;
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

static void resolve_view_calendar(const UiViewModel *vm, uint16_t *out_y, uint8_t *out_m,
                                  ActivityDate *out_today, ActivityDate *out_sel);
static void format_hm_short(uint64_t total_sec, char *out, size_t cap);
static void format_kcal_whole(uint32_t kcal_tenths, char *out, size_t cap);
static void format_date_long(ActivityDate d, char *out, size_t cap);
static bool grid_cell_center(const GridLayout *g, uint16_t year, uint8_t month,
                             ActivityDate grid_start, ActivityDate target, float morph,
                             float *out_cx, float *out_cy);
static void draw_activity_grid(Canvas *c, const GridLayout *g, const UiViewModel *vm,
                               const UiAnimator *anim, uint16_t year, uint8_t month,
                               ActivityDate today, ActivityDate selected,
                               const ActivityDayRecord grid[ACTIVITY_GRID_DAYS],
                               ActivityDate grid_start);
static void draw_day_detail_modal(Canvas *c, const UiViewModel *vm, const UiAnimator *anim,
                                  ActivityDate today, ActivityDate selected);
static void draw_manual_entry_modal(Canvas *c, const UiViewModel *vm, const UiAnimator *anim);
static void draw_goals_modal(Canvas *c, const UiViewModel *vm, const UiAnimator *anim);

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

    if (w->screen == SCREEN_SUMMARY) {
        if (enter && !reset) a->results = (UiTransition){0,0,0,vm->now_ms};
        transition_ex(a, &a->results, 1.0f, 800, EASE_OUT_CUBIC, reset);
    }

    // Smooth screen entrance lift/fade on screen switches.
    if (reset) {
        a->screen_enter = (UiTransition){1.0f, 1.0f, 1.0f, vm->now_ms};
    } else if (enter) {
        a->screen_enter = (UiTransition){0.0f, 0.0f, 0.0f, vm->now_ms};
        transition_ex(a, &a->screen_enter, 1.0f, 240, EASE_OUT_CUBIC, false);
    } else {
        transition_ex(a, &a->screen_enter, 1.0f, 240, EASE_OUT_CUBIC, false);
    }

    transition(a, &a->tab, w->settings.mode == WORKOUT_MODE_INTERVALS ? 1.0f : 0.0f, 190, enter);
    for (unsigned i = 0; i < 4; ++i)
        transition_ex(a, &a->preset[i], w->settings.main_min == PRESET_MINUTES[i] ? 1.0f : 0.0f,
                      170, EASE_OUT_CUBIC, enter);
    transition_ex(a, &a->events, w->settings.events_enabled ? 1.0f : 0.0f, 160, EASE_OUT_CUBIC, enter);
    transition_ex(a, &a->sound, w->settings.sound_enabled ? 1.0f : 0.0f, 160, EASE_OUT_CUBIC, enter);
    transition_ex(a, &a->haptics, w->settings.haptics_enabled ? 1.0f : 0.0f, 160, EASE_OUT_CUBIC, enter);
    transition_ex(a, &a->heartbeat, w->settings.profile.enabled ? 1.0f : 0.0f, 160, EASE_OUT_CUBIC, enter);
    unsigned focus = w->screen == SCREEN_HEARTBEAT ? vm->profile_focus : vm->setup_focus;
    for (unsigned i = 0; i < SETUP_FOCUS_COUNT; ++i)
        transition_ex(a, &a->focus[i], i == focus ? 1.0f : 0.0f, 135, EASE_OUT_CUBIC, enter);

    // Animate large jumps on Skip for 250 ms; ordinary riding uses exact continuous clock.
    if (w->screen == SCREEN_TRACKER && w->total_planned_ms) {
        uint64_t elapsed = 0;
        for (unsigned i = 0; i < w->phase_index && i < w->phase_count; ++i)
            elapsed += w->phases[i].duration_ms;
        const WorkoutPhase *phase = workout_current_phase(w);
        if (phase && phase->duration_ms >= w->phase_remaining_ms)
            elapsed += phase->duration_ms - w->phase_remaining_ms;
        UiTransition *p = &a->progress;
        float position = (float)elapsed / (float)w->total_planned_ms;
        if (enter || w->is_paused || w->is_event_active || position < p->target) {
            *p = (UiTransition){position, position, position, vm->now_ms};
        } else {
            if (position - p->target > 0.002f) {
                p->start = p->value;
                p->changed_ms = vm->now_ms;
            }
            p->target = position;
            float t = ease_curve((float)(vm->now_ms - p->changed_ms) / 250.0f, EASE_OUT_CUBIC);
            p->value = p->start + (position - p->start) * t;
        }
    }

    // Phase badge pop animation on phase change or pause toggle.
    if (w->screen == SCREEN_TRACKER) {
        if (reset) {
            a->phase_pop = (UiTransition){1.0f, 1.0f, 1.0f, vm->now_ms};
        } else if (enter || w->phase_index != a->last_phase_index || w->is_paused != a->last_paused) {
            a->phase_pop = (UiTransition){0.0f, 0.0f, 0.0f, vm->now_ms};
            transition_ex(a, &a->phase_pop, 1.0f, 280, EASE_OUT_BACK, false);
        } else {
            transition_ex(a, &a->phase_pop, 1.0f, 280, EASE_OUT_BACK, false);
        }
        a->last_phase_index = w->phase_index;
        a->last_paused = w->is_paused;
    }

    // Side-quest timer smooth progress bar.
    if (w->screen == SCREEN_TRACKER && w->is_event_active && w->quest_timer.default_ms > 0u) {
        float qf = clampf(1.0f - (float)w->quest_timer.remaining_ms / (float)w->quest_timer.default_ms, 0.0f, 1.0f);
        transition_ex(a, &a->quest_bar, qf, 120, EASE_OUT_CUBIC, reset || !a->last_event_active);
    }

    // Modal pop-in animation (Day Detail, Manual Entry, Goals, Side-Quest).
    bool modal_open = ((w->screen == SCREEN_SETUP || w->screen == SCREEN_HISTORY) && vm->hist_modal != HIST_MODAL_NONE) ||
                      (w->screen == SCREEN_TRACKER && w->is_event_active);
    bool modal_changed = (vm->hist_modal != a->last_modal && vm->hist_modal != HIST_MODAL_NONE) ||
                         (w->is_event_active && !a->last_event_active);
    if (!modal_open) {
        a->modal_anim = (UiTransition){0.0f, 0.0f, 0.0f, vm->now_ms};
    } else if (reset) {
        a->modal_anim = (UiTransition){1.0f, 1.0f, 1.0f, vm->now_ms};
    } else if (modal_changed) {
        a->modal_anim = (UiTransition){0.0f, 0.0f, 0.0f, vm->now_ms};
        transition_ex(a, &a->modal_anim, 1.0f, 230, EASE_OUT_CUBIC, false);
    } else {
        transition_ex(a, &a->modal_anim, 1.0f, 230, EASE_OUT_CUBIC, false);
    }
    a->last_modal = vm->hist_modal;
    a->last_event_active = w->is_event_active;

    // Toast slide/fade animation (preserves text briefly while fading out).
    bool has_toast = vm->status_toast[0] != '\0';
    if (has_toast) snprintf(a->last_toast, sizeof(a->last_toast), "%s", vm->status_toast);
    if (reset) {
        a->toast_anim = (UiTransition){has_toast ? 1.0f : 0.0f, has_toast ? 1.0f : 0.0f, has_toast ? 1.0f : 0.0f, vm->now_ms};
        if (!has_toast) a->last_toast[0] = '\0';
    } else {
        transition_ex(a, &a->toast_anim, has_toast ? 1.0f : 0.0f, has_toast ? 190 : 220, EASE_OUT_CUBIC, false);
        if (!has_toast && a->toast_anim.value <= 0.005f) a->last_toast[0] = '\0';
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
    transition_ex(a, &a->scroll, (float)scroll, 155, EASE_OUT_CUBIC,
                  enter || absf(a->scroll.value - (float)scroll) > 3.0f);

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
    // Keep the selection anchored on the last frame too. Otherwise the halo
    // begins a second glide from the penultimate position after the grid stops.
    bool grid_was_moving = a->grid_morph.value != a->grid_morph.target;
    transition(a, &a->grid_morph, morph_target, 480, !direct_grid_switch);

    // Sliding tab pills, metric cross-fade, goal bar, and gliding selection halo.
    float metric_t = vm->activity_metric == ACT_METRIC_KCAL ? 1.0f : 0.0f;
    transition(a, &a->home_vtab, vm->home_github_mode ? 1.0f : 0.0f, 220, enter);
    transition(a, &a->home_mtab, metric_t, 220, enter);
    transition_ex(a, &a->hist_tab, (float)vm->history_view, 220, EASE_OUT_CUBIC, enter);
    transition(a, &a->act_metric, metric_t, 260, enter);

    bool show_grid = w->screen == SCREEN_SETUP ||
                     (w->screen == SCREEN_HISTORY && vm->history_view != HIST_VIEW_LIST);
    if (show_grid) {
        uint16_t yr = 2025;
        uint8_t mo = 1;
        ActivityDate sel = {2025, 1, 1};
        resolve_view_calendar(vm, &yr, &mo, NULL, &sel);
        ActivityMonthSummary ms;
        activity_resolve_month(yr, mo, &w->history, vm->activity,
                               w->settings.daily_time_goal_min, w->settings.daily_kcal_goal, &ms);
        uint8_t gdays = vm->activity_metric == ACT_METRIC_KCAL ? ms.kcal_goal_days : ms.time_goal_days;
        float bar_t = ms.days_in_month ? clampf((float)gdays / (float)ms.days_in_month, 0.0f, 1.0f) : 0.0f;
        transition_ex(a, &a->month_bar, bar_t, 280, EASE_OUT_CUBIC, enter);

        const GridLayout *gl = (w->screen == SCREEN_SETUP) ? &HOME_GRID_LAYOUT : &HIST_GRID_LAYOUT;
        ActivityDate gs = activity_grid_start(yr, mo);
        float scx = 0.0f, scy = 0.0f;
        if (grid_cell_center(gl, yr, mo, gs, sel, a->grid_morph.value, &scx, &scy)) {
            bool snap_sel = enter || grid_was_moving || !a->has_sel_pos || a->grid_morph.value != a->grid_morph.target;
            transition_ex(a, &a->sel_x, scx, 165, EASE_OUT_CUBIC, snap_sel);
            transition_ex(a, &a->sel_y, scy, 165, EASE_OUT_CUBIC, snap_sel);
            a->has_sel_pos = true;
        } else {
            a->has_sel_pos = false;
        }
    } else {
        a->has_sel_pos = false;
    }

    return (Rgb){(uint8_t)(a->red.value + 0.5f), (uint8_t)(a->green.value + 0.5f),
                 (uint8_t)(a->blue.value + 0.5f)};
}

static void focus_ring(Canvas *c, int x, int y, int w, int h, float focus) {
    if (focus <= 0.01f) return;
    int pad = 3 + (int)((1.0f - focus) * 3);
    float radius = h >= 44 ? 17.0f : 12.0f;
    uint8_t a = (uint8_t)(255 * clampf(focus, 0, 1));
    stroke_round_rect(c, x-pad-2, y-pad-2, w+2*pad+4, h+2*pad+4, radius+2, 5, COL_AQUA, scale_alpha(54,a));
    stroke_round_rect(c, x-pad, y-pad, w+2*pad, h+2*pad, radius, 3, COL_MINT, a);
}

static void draw_header(Canvas *c, const UiViewModel *vm) {
    const char *section = "Ride setup";
    switch (vm->workout->screen) {
        case SCREEN_HISTORY: section = "Activity"; break;
        case SCREEN_EVENTS: section = "Side-quests"; break;
        case SCREEN_HEARTBEAT: section = "Heartbeat"; break;
        case SCREEN_SUMMARY: section = "Results"; break;
        default: break;
    }
    draw_bike(c, 70, 37, 0.37f, COL_AQUA, COL_WHITE);
    ui_font_draw(c, 108, 16, "Zone 2 Bike Timer", 28, UI_FONT_BOLD, COL_WHITE, 255, 270, false);
    fill_rect(c, 378, 18, 2, 25, COL_DIM, 105);
    ui_font_draw(c, 400, 20, section, 21, UI_FONT_SEMIBOLD, COL_MINT, 255, 170, false);
    char ver[26];
    snprintf(ver, sizeof(ver), "v%.20s", vm->version[0] ? vm->version : "1.0");
    ui_font_draw(c, 1020, 23, ver, 15, UI_FONT_SEMIBOLD, COL_DIM, 255, 100, false);
    draw_battery(c, 1232, 20, vm);
}

static void draw_toast_pill(Canvas *c, const UiViewModel *vm, const UiAnimator *anim) {
    float vis = anim ? clampf(anim->toast_anim.value, 0.0f, 1.0f) : (vm->status_toast[0] ? 1.0f : 0.0f);
    const char *toast = vm->status_toast[0] ? vm->status_toast : (anim ? anim->last_toast : "");
    if (vis <= 0.01f || !toast || !toast[0]) return;
    uint8_t alpha = (uint8_t)(vis * 255.0f + 0.5f);
    int tw = ui_font_measure(toast, 17, UI_FONT_SEMIBOLD, false);
    int pw = tw + 56;
    if (pw > c->w - 80) pw = c->w - 80;
    int px = (c->w - pw) / 2;
    int py = 614 + (int)((1.0f - vis) * 16.0f + 0.5f);
    draw_glow_round_rect(c, px, py, pw, 38, 19.0f, COL_SKY, scale_alpha(120, alpha));
    fill_grad_round_rect_v(c, px, py, pw, 38, 19.0f, (Rgb){20, 28, 38}, (Rgb){13, 18, 26}, scale_alpha(246, alpha));
    stroke_round_rect(c, px, py, pw, 38, 19.0f, 1, COL_SKY, scale_alpha(210, alpha));
    fill_circle_aa(c, (float)px + 20.0f, (float)py + 19.0f, 4.0f, COL_SKY, alpha);
    ui_font_draw(c, px + 34, py + 10, toast, 17, UI_FONT_SEMIBOLD, COL_WHITE, alpha, pw - 48, false);
}

static void draw_footer(Canvas *c, const UiViewModel *vm) {
    const int y = 660;
    fill_grad_rect_v(c, 0, y, c->w, c->h - y, COL_HEADER, COL_HEADER, 255);
    fill_rect(c, 0, y, c->w, 1, COL_WHITE, 28);
    const WorkoutState *w = vm->workout;
    int bx = 40;
    if ((w->screen == SCREEN_SETUP || w->screen == SCREEN_HISTORY) && vm->hist_modal != HIST_MODAL_NONE) {
        if (vm->hist_modal == HIST_MODAL_DAY_DETAIL) {
            bx = draw_button_hint(c, bx, y + 16, "A", "Log Entry", COL_AQUA);
            bx = draw_button_hint(c, bx, y + 16, "Y", "Quick Log", COL_SKY);
            (void)draw_button_hint(c, bx, y + 16, "B", "Close", COL_MUTED);
            const char *hint = "Tap Edit/Del on manual logs   Up/Down to scroll";
            int hw = ui_font_measure(hint, 16, UI_FONT_REGULAR, false);
            ui_font_draw(c, c->w - 32 - hw, y + 22, hint, 16, UI_FONT_REGULAR, COL_DIM, 235, 0, false);
        } else {
            bx = draw_button_hint(c, bx, y + 16, "A", "Save", COL_AQUA);
            (void)draw_button_hint(c, bx, y + 16, "B", "Cancel", COL_RED);
            const char *hint = "Up/Down select field    Left/Right adjust";
            int hw = ui_font_measure(hint, 16, UI_FONT_REGULAR, false);
            ui_font_draw(c, c->w - 32 - hw, y + 22, hint, 16, UI_FONT_REGULAR, COL_DIM, 235, 0, false);
        }
    } else if (w->screen == SCREEN_SETUP) {
        const char *action_name = "Change";
        switch (vm->setup_focus) {
            case SETUP_FOCUS_START: action_name = "Start ride"; break;
            case SETUP_FOCUS_EVENTS_VIEW:
            case SETUP_FOCUS_HISTORY_VIEW:
            case SETUP_FOCUS_HEARTBEAT: action_name = "Open"; break;
            case SETUP_FOCUS_ACTIVITY_GRID: action_name = "Details"; break;
            case SETUP_FOCUS_SOUND:
            case SETUP_FOCUS_HAPTICS:
            case SETUP_FOCUS_EVENTS_TOGGLE: action_name = "Toggle"; break;
            default: break;
        }
        bx = draw_button_hint(c, bx, y + 16, "A", action_name, COL_AQUA);
        bx = draw_button_hint(c, bx, y + 16, "X", vm->home_github_mode ? "Month" : "16 weeks", COL_SKY);
        bx = draw_button_hint(c, bx, y + 16, "Y", vm->activity_metric == ACT_METRIC_TIME ? "Kcal" : "Time", COL_AMBER);
        bx = draw_button_hint(c, bx, y + 16, "ZL", "Log", COL_BLUE);
        bx = draw_button_hint(c, bx, y + 16, "ZR", "Start", COL_MINT);
        (void)draw_button_hint(c, bx, y + 16, "+", "Exit", COL_MUTED);
        const char *hint = "L/R tabs    Left/Right adjust";
        int hw = ui_font_measure(hint, 16, UI_FONT_REGULAR, false);
        ui_font_draw(c, c->w - 32 - hw, y + 22, hint, 16, UI_FONT_REGULAR, COL_DIM, 235, 360, false);
    } else if (w->screen == SCREEN_HEARTBEAT) {
        bx = draw_button_hint(c, bx, y + 16, "A", "Test / Retry", COL_AQUA);
        if (vm->camera && vm->camera->running)
            bx = draw_button_hint(c, bx, y + 16, "X", "Stop", COL_RED);
        (void)draw_button_hint(c, bx, y + 16, "B", "Back", COL_SKY);
        const char *hint = "Up/Down to select   /   Left/Right to change";
        ui_font_draw(c, 704, y + 22, hint, 16, UI_FONT_REGULAR, COL_MUTED, 255, 530, false);
    } else if (w->screen == SCREEN_EVENTS) {
        bx = draw_button_hint(c, bx, y + 16, "A", "Add", COL_AQUA);
        if (vm->can_restore_events) bx = draw_button_hint(c,bx,y+16,"ZL","Undo",COL_AMBER);
        bx = draw_button_hint(c, bx, y + 16, "Y", "Reload", COL_SKY);
        bx = draw_button_hint(c, bx, y + 16, "X", "Reset", COL_AMBER);
        bx = draw_button_hint(c, bx, y + 16, "B", "Back", COL_MUTED);
        const char *hint = w->event_pool.count > SUB_VISIBLE ? "L/R page    ZR edit    - delete" : "ZR edit    - delete";
        int hw = ui_font_measure(hint, 16, UI_FONT_REGULAR, false);
        if (hw > 360) hw = 360;
        ui_font_draw(c, c->w - 32 - hw, y + 22, hint, 16, UI_FONT_REGULAR, COL_DIM, 235, 360, false);
    } else if (w->screen == SCREEN_HISTORY) {
        if (vm->history_view == HIST_VIEW_LIST) {
            bx = draw_button_hint(c, bx, y + 16, "X", "Grid View", COL_SKY);
            bx = draw_button_hint(c, bx, y + 16, "ZL", "Log", COL_AQUA);
            if (w->history.count) bx = draw_button_hint(c, bx, y + 16, "Y", w->clear_history_pending ? "Confirm Clear" : "Clear", COL_RED);
            (void)draw_button_hint(c, bx, y + 16, "B", "Back", COL_MUTED);
            const char *hint = w->history.count > SUB_VISIBLE ? "Up/Down scroll    L/R page" : "Choose a tab to view activity";
            int hw = ui_font_measure(hint, 16, UI_FONT_REGULAR, false);
            ui_font_draw(c, c->w - 32 - hw, y + 22, hint, 16, UI_FONT_REGULAR, COL_DIM, 235, 0, false);
        } else {
            bx = draw_button_hint(c, bx, y + 16, "A", "Day Detail", COL_AQUA);
            bx = draw_button_hint(c, bx, y + 16, "X", vm->history_view == HIST_VIEW_GITHUB ? "Month" : "16 weeks", COL_SKY);
            bx = draw_button_hint(c, bx, y + 16, "Y", vm->activity_metric == ACT_METRIC_TIME ? "Kcal" : "Time", COL_AMBER);
            bx = draw_button_hint(c, bx, y + 16, "L/R", "Month", COL_BLUE);
            (void)draw_button_hint(c, bx, y + 16, "B", "Back", COL_MUTED);
            const char *hint = "D-Pad select day    ZL log    ZR goals    - rides";
            int hw = ui_font_measure(hint, 15, UI_FONT_REGULAR, false);
            ui_font_draw(c, c->w - 32 - hw, y + 22, hint, 15, UI_FONT_REGULAR, COL_DIM, 235, 0, false);
        }
    } else if (w->screen == SCREEN_TRACKER && w->is_event_active) {
        bx = draw_button_hint(c, bx, y + 16, "A", "Done", COL_AQUA);
        bx = draw_button_hint(c, bx, y + 16, "Y", "Timer", COL_SKY);
        bx = draw_button_hint(c, bx, y + 16, "X", "Reset", COL_MUTED);
        bx = draw_button_hint(c, bx, y + 16, "R", "Reroll", COL_AMBER);
        (void)draw_button_hint(c, bx, y + 16, "B", "Skip", COL_RED);
        const char *hint = "Left/Right for 30s / 45s / 60s";
        int hw = ui_font_measure(hint, 16, UI_FONT_REGULAR, false);
        ui_font_draw(c, c->w - 32 - hw, y + 22, hint, 16, UI_FONT_REGULAR, COL_DIM, 235, 0, false);
    } else if (w->screen == SCREEN_TRACKER) {
        bx = draw_button_hint(c, bx, y + 16, "A", w->is_paused ? "Resume" : "Pause", COL_AQUA);
        bx = draw_button_hint(c, bx, y + 16, "R", w->skip_confirm_pending ? "Confirm" : (w->phase_index + 1 >= w->phase_count ? "Finish" : "Skip"),
                              w->skip_confirm_pending ? COL_AMBER : COL_SKY);
        if (workout_can_manual_trigger_event(w)) {
            bx = draw_button_hint(c, bx, y + 16, "Y", "Side-Quest", COL_AMBER);
        }
        bx = draw_button_hint(c, bx, y + 16, "L", w->settings.sound_enabled ? "Mute" : "Unmute", COL_MUTED);
        bx = draw_button_hint(c, bx, y + 16, "X", "Screen Off", COL_BLUE);
        bx = draw_button_hint(c, bx, y + 16, "B", w->end_confirm_pending ? "Confirm End" : "End", COL_RED);
        if(vm->fit) {
            bx=draw_button_hint(c,bx,y+16,"ZR","Controls",COL_MINT);
            if(bx<1010) ui_font_draw(c,1040,y+22,"Up  Focus    Down  Effort",16,UI_FONT_SEMIBOLD,COL_MUTED,255,223,false);
        }
        else if (w->can_undo_skip) (void)draw_button_hint(c, bx, y + 16, "-", "Undo", COL_AMBER);
    } else {
        bx = draw_button_hint(c, bx, y + 16, "A", "New Ride", COL_AQUA);
        bx=draw_button_hint(c,bx,y+16,"B","Today",COL_MUTED);
        (void)draw_button_hint(c,bx,y+16,"X","Mood & insights",COL_MINT);
        const char *hint = w->completed_event_count > UI_SUMMARY_ROWS ? "Swipe or press Up/Down to scroll" : "";
        int hw = ui_font_measure(hint, 16, UI_FONT_REGULAR, false);
        ui_font_draw(c, c->w - 32 - hw, y + 22, hint, 16, UI_FONT_REGULAR, COL_DIM, 235, 0, false);
    }
}

static int duration_y(bool intervals, unsigned row) {
    if (intervals) return HOME_STEP_Y0 + (int)row * HOME_STEP_DY;
    if (row == 1 || row == 2) return -1;
    return HOME_STEP_Y0 + (row == 0 ? 0 : (int)row - 2) * 77;
}

static void draw_stepper_row(Canvas *c, int y, const char *label, const char *value, float focus) {
    const int h = HEART_STEP_H;
    if (focus > 0.02f) {
        fill_round_rect(c, STEP_X, y, STEP_W, h, 8.0f, COL_AQUA, (uint8_t)(focus * 20.0f));
    }
    ui_font_draw(c, STEP_X + 10, y + (h - 18) / 2, label, 18, UI_FONT_SEMIBOLD,
                 mix_color(COL_WHITE, COL_MINT, focus), 255, 342, false);
    const int width = STEP_PLUS_X + STEP_BTN_W - STEP_MINUS_X;
    fill_grad_round_rect_v(c, STEP_MINUS_X, y, width, h, 8.0f, COL_BTN, COL_INSET, 255);
    stroke_round_rect(c, STEP_MINUS_X, y, width, h, 8.0f, 1, mix_color(COL_BORDER, COL_MINT, focus * 0.5f), 255);
    fill_round_rect(c, STEP_MINUS_X + 2, y + 2, STEP_BTN_W - 4, h - 4, 6.0f, COL_WHITE, 14);
    fill_round_rect(c, STEP_PLUS_X + 2, y + 2, STEP_BTN_W - 4, h - 4, 6.0f, COL_WHITE, 14);
    ui_font_draw_centered(c, STEP_MINUS_X + STEP_BTN_W / 2, y + (h - 24) / 2, "-", 23, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
    ui_font_draw_centered(c, STEP_PLUS_X + STEP_BTN_W / 2, y + (h - 24) / 2, "+", 23, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
    ui_font_draw_centered(c, STEP_VAL_X + STEP_VAL_W / 2, y + (h - 19) / 2, value, 19,
                          UI_FONT_BOLD, COL_WHITE, 255, true);
    focus_ring(c, STEP_X, y, STEP_W, h, focus);
}

static int home_step_height(bool intervals) {
    return intervals ? HOME_STEP_H : 60;
}

static void draw_home_stepper_row(Canvas *c, int y, const char *label, const char *value,
                                  float focus, unsigned row, bool intervals) {
    const Rgb colors[] = {COL_AQUA, COL_AQUA, COL_RED, COL_SKY, COL_TEAL};
    int h = home_step_height(intervals), cy = y+h/2;
    Rgb accent = colors[row];
    fill_round_rect(c, HOME_STEP_X, y, HOME_STEP_W, h, 12, mix_color(COL_INSET,COL_ACTIVE,focus*0.52f),255);
    fill_round_rect(c, HOME_STEP_X+12, cy-11, 5, 22, 2.5f, accent,255);
    int px = intervals ? 18 : 20;
    ui_font_draw(c, HOME_STEP_X+30, cy-px/2, label, px, UI_FONT_SEMIBOLD, COL_WHITE,255,272,false);
    for (int i=0;i<2;++i) {
        int x = i ? HOME_STEP_PLUS_X : HOME_STEP_MINUS_X;
        int cx = x + HOME_STEP_BTN_W/2;
        fill_round_rect(c,x,cy-16,HOME_STEP_BTN_W,32,10,COL_BTN,255);
        draw_line_aa(c,cx-7,cy,cx+7,cy,1.8f,COL_WHITE,255);
        if (i) draw_line_aa(c,cx,cy-7,cx,cy+7,1.8f,COL_WHITE,255);
    }
    ui_font_draw_centered(c, HOME_STEP_VAL_X + HOME_STEP_VAL_W/2, cy-11, value,22,
                          UI_FONT_BOLD, accent,255,true);
    focus_ring(c, HOME_STEP_X, y, HOME_STEP_W, h, focus);
}

static void home_toggle(Canvas *c, int x, int w, UiIconKind icon, const char *label,
                        float amount, float focus) {
    int y = icon == ICON_SPARK ? HOME_CHIP_Y0 : HOME_CHIP_Y1;
    int cy = y+HOME_CHIP_H/2;
    fill_round_rect(c,x,y,w,HOME_CHIP_H,9,COL_BTN,255);
    draw_ui_icon(c,icon,x+17,cy,15,COL_WHITE,250);
    ui_font_draw(c,x+32,cy-8,label,16,UI_FONT_SEMIBOLD,COL_WHITE,255,w-81,false);
    fill_round_rect(c,x+w-46,cy-11,38,22,11,mix_color(COL_INSET,COL_AQUA,amount),255);
    fill_circle_aa(c,x+w-35+16*amount,cy,8,mix_color(COL_WHITE,COL_HEADER,amount),255);
    focus_ring(c,x,y,w,HOME_CHIP_H,focus);
}

static void draw_home_chip(Canvas *c, int x, int y, int w, int h, UiIconKind icon,
                           const char *label, Rgb bg, Rgb fg, Rgb icon_col,
                           bool enabled, float focus) {
    fill_round_rect(c, x, y, w, h, 9, enabled ? bg : COL_INSET, 255);
    uint8_t ta = enabled ? 255 : 140;
    Rgb tcol = enabled ? fg : COL_DIM;
    if (icon != ICON_NONE) {
        int tw = ui_font_measure(label, 14, UI_FONT_SEMIBOLD, false);
        int total = 15 + 7 + tw;
        int sx = x + (w - total) / 2;
        if (sx < x + 8) sx = x + 8;
        draw_ui_icon(c, icon, (float)sx + 7.5f, (float)y + (float)h * 0.5f, 14.5f,
                     enabled ? icon_col : COL_DIM, ta);
        ui_font_draw(c, sx + 22, y + (h - 14) / 2, label, 14, UI_FONT_SEMIBOLD, tcol, ta, w - 28, false);
    } else {
        ui_font_draw_centered(c, x + w / 2, y + (h - 14) / 2, label, 14, UI_FONT_SEMIBOLD, tcol, ta, false);
    }
    focus_ring(c, x, y, w, h, focus);
}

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

static void draw_workout_timeline_bar(Canvas *c, const WorkoutSettings *s, const WorkoutPreview *p,
                                      int x, int y, int w, int h) {
    if (!p || !p->total_ms || w <= 8) return;
    fill_round_rect(c, x, y, w, h, (float)h * 0.5f, COL_BLACK, 110);
    uint64_t warm = (uint64_t)s->warmup_half_min * 30000ULL;
    uint64_t cool = (uint64_t)s->cooldown_half_min * 30000ULL;
    uint64_t main_ms = p->total_ms > (warm + cool) ? (p->total_ms - warm - cool) : 0ULL;
    int ww = warm ? (int)((warm * (uint64_t)w + p->total_ms / 2) / p->total_ms) : 0;
    int cw = cool ? (int)((cool * (uint64_t)w + p->total_ms / 2) / p->total_ms) : 0;
    if (warm && ww < 6) ww = 6;
    if (cool && cw < 6) cw = 6;
    int mw = w - ww - cw;
    if (mw < 8) mw = 8;
    int cx = x;
    if (ww > 0) {
        fill_round_rect(c, cx, y, ww - 1, h, (float)h * 0.5f, COL_SKY, 245);
        cx += ww;
    }
    if (s->mode == WORKOUT_MODE_ZONE2 || !p->sets) {
        fill_round_rect(c, cx, y, mw - (cw > 0 ? 1 : 0), h, (float)h * 0.5f, COL_AQUA, 245);
    } else {
        unsigned shown = p->sets <= 12u ? p->sets : 12u;
        uint32_t slow = s->slow_half_min ? s->slow_half_min : 1u;
        uint32_t fast = s->fast_half_min ? s->fast_half_min : 1u;
        uint32_t unit = slow + fast;
        int avail = mw - (cw > 0 ? 1 : 0);
        for (unsigned i = 0; i < shown; ++i) {
            int bx0 = cx + (int)((uint64_t)i * (uint64_t)avail / shown);
            int bx1 = cx + (int)((uint64_t)(i + 1u) * (uint64_t)avail / shown);
            int bw = bx1 - bx0;
            if (bw < 2) continue;
            int sw = (int)((uint64_t)bw * slow / unit);
            if (sw < 1) sw = 1;
            if (sw > bw - 1) sw = bw - 1;
            fill_round_rect(c, bx0, y, sw > 1 ? sw - 1 : sw, h, 2.0f, COL_AQUA, 240);
            fill_round_rect(c, bx0 + sw, y, (bw - sw) > 1 ? (bw - sw) - 1 : (bw - sw), h, 2.0f, COL_RED, 240);
        }
    }
    cx += mw;
    if (cw > 0) {
        fill_round_rect(c, cx, y, x + w - cx, h, (float)h * 0.5f, COL_TEAL, 245);
    }
    (void)main_ms;
}

static void draw_ride_preview(Canvas *c, const WorkoutSettings *s, UiAnimator *anim) {
    const WorkoutPreview *p = cached_preview(anim, s);
    if (!p->total_ms) return;
    group_box(c, HOME_PREV_X, HOME_PREV_Y, HOME_PREV_W, HOME_PREV_H);
    stroke_round_rect(c, HOME_PREV_X, HOME_PREV_Y, HOME_PREV_W, HOME_PREV_H, 10.0f, 1, COL_MINT, 105);
    fill_span(c, HOME_PREV_X + 12, HOME_PREV_X + HOME_PREV_W - 12, HOME_PREV_Y + 1, COL_MINT, 48);
    int cx = HOME_PREV_X + HOME_PREV_W / 2;
    ui_font_draw_centered(c, cx, HOME_PREV_Y + 9, p->headline, 17, UI_FONT_BOLD, COL_WHITE, 255, false);
    ui_font_draw_centered(c, cx, HOME_PREV_Y + 31, p->breakdown, 15, UI_FONT_REGULAR,
                          COL_MUTED, 240, false);
    draw_workout_timeline_bar(c, s, p, HOME_PREV_X + 16, HOME_PREV_Y + 54, HOME_PREV_W - 32, 7);
}

static void draw_home_activity_panel(Canvas *c, const UiViewModel *vm, const UiAnimator *anim) {
    const WorkoutState *w = vm->workout;
    const WorkoutSettings *s = &w->settings;
    const UiTransition *focus = anim->focus;
    float mt = clampf(anim->act_metric.value, 0.0f, 1.0f);
    bool is_kcal = vm->activity_metric == ACT_METRIC_KCAL;
    Rgb accent = mix_color(COL_MINT, COL_AMBER, mt);
    Rgb bar_col = mix_color(COL_AQUA, COL_AMBER, mt);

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

    panel(c, HOME_ACT_X, HOME_ACT_Y, HOME_ACT_W, HOME_ACT_H, 18, COL_CARD_DARK);

    // Row 1: Month selector + animated Month|16 weeks pill + animated Time|Kcal pill
    action_icon(c, HOME_PREV_M_X, HOME_NAV_Y, HOME_NAV_W, HOME_NAV_H, ICON_CHEVRON_LEFT, "", COL_BTN, 17);
    char mtitle[32];
    snprintf(mtitle, sizeof(mtitle), "%s %u", activity_month_name(month), (unsigned)year);
    ui_font_draw_centered(c, HOME_MLBL_X + HOME_MLBL_W / 2, HOME_NAV_Y + 9,
                          mtitle, 18, UI_FONT_BOLD, COL_WHITE, 255, false);
    action_icon(c, HOME_NEXT_M_X, HOME_NAV_Y, HOME_NAV_W, HOME_NAV_H, ICON_CHEVRON_RIGHT, "", COL_BTN, 17);

    fill_round_rect(c, HOME_VTAB_X, HOME_NAV_Y, HOME_VTAB_W, HOME_NAV_H, 9.0f, COL_INSET, 255);
    stroke_round_rect(c, HOME_VTAB_X, HOME_NAV_Y, HOME_VTAB_W, HOME_NAV_H, 9.0f, 1, COL_WHITE, 26);
    int vx = HOME_VTAB_M_X + (int)(clampf(anim->home_vtab.value, 0.0f, 1.0f) * (float)(HOME_VTAB_G_X - HOME_VTAB_M_X) + 0.5f);
    fill_grad_round_rect_v(c, vx, HOME_NAV_Y + 2, HOME_VTAB_BTN_W, HOME_NAV_H - 4, 7.0f,
                           lighten_color(COL_ACTIVE, 0.12f), darken_color(COL_ACTIVE, 0.12f), 255);
    ui_font_draw_centered(c, HOME_VTAB_M_X + HOME_VTAB_BTN_W / 2, HOME_NAV_Y + 10, "Month", 14,
                          UI_FONT_SEMIBOLD, mix_color(COL_WHITE, COL_MUTED, anim->home_vtab.value), 255, false);
    ui_font_draw_centered(c, HOME_VTAB_G_X + HOME_VTAB_BTN_W / 2, HOME_NAV_Y + 10, "16 weeks", 14,
                          UI_FONT_SEMIBOLD, mix_color(COL_MUTED, COL_WHITE, anim->home_vtab.value), 255, false);

    fill_round_rect(c, HOME_MTAB_X, HOME_NAV_Y, HOME_MTAB_W, HOME_NAV_H, 9.0f, COL_INSET, 255);
    stroke_round_rect(c, HOME_MTAB_X, HOME_NAV_Y, HOME_MTAB_W, HOME_NAV_H, 9.0f, 1, COL_WHITE, 26);
    int mx = HOME_MTAB_T_X + (int)(clampf(anim->home_mtab.value, 0.0f, 1.0f) * (float)(HOME_MTAB_K_X - HOME_MTAB_T_X) + 0.5f);
    Rgb mpill = mix_color(COL_ACTIVE, (Rgb){182, 102, 14}, anim->home_mtab.value);
    fill_grad_round_rect_v(c, mx, HOME_NAV_Y + 2, HOME_MTAB_BTN_W, HOME_NAV_H - 4, 7.0f,
                           lighten_color(mpill, 0.12f), darken_color(mpill, 0.12f), 255);
    ui_font_draw_centered(c, HOME_MTAB_T_X + HOME_MTAB_BTN_W / 2, HOME_NAV_Y + 10, "Time", 14,
                          UI_FONT_SEMIBOLD, mix_color(COL_WHITE, COL_MUTED, anim->home_mtab.value), 255, false);
    ui_font_draw_centered(c, HOME_MTAB_K_X + HOME_MTAB_BTN_W / 2, HOME_NAV_Y + 10, "Kcal", 14,
                          UI_FONT_SEMIBOLD, mix_color(COL_MUTED, COL_WHITE, anim->home_mtab.value), 255, false);

    // Row 2: Monthly Totals + Smooth Goal Progress Bar + Goals button
    fill_grad_round_rect_v(c, HOME_SUM_X, HOME_SUM_Y, HOME_SUM_W, HOME_SUM_H, 10.0f,
                           COL_INSET, COL_INSET, 255);
    stroke_round_rect(c, HOME_SUM_X, HOME_SUM_Y, HOME_SUM_W, HOME_SUM_H, 10.0f, 1, accent, 55);
    fill_round_rect(c, HOME_SUM_X + 10, HOME_SUM_Y + 11, 36, 36, 10.0f, accent, 34);
    draw_ui_icon(c, is_kcal ? ICON_FLAME : ICON_CLOCK,
                 (float)(HOME_SUM_X + 28), (float)(HOME_SUM_Y + 29), 18.0f, accent, 250);

    char hm[24], kc[24], sline1[72], sline2[80];
    format_hm_short(ms.total_sec, hm, sizeof(hm));
    format_kcal_whole(ms.total_kcal_tenths, kc, sizeof(kc));
    uint8_t goal_days = is_kcal ? ms.kcal_goal_days : ms.time_goal_days;
    if (is_kcal) {
        snprintf(sline1, sizeof(sline1), "%s   /   %s", kc, hm);
        snprintf(sline2, sizeof(sline2), "%u active %s   /   %u/%u hit %u kcal",
                 (unsigned)ms.active_days, ms.active_days == 1u ? "day" : "days",
                 (unsigned)goal_days, (unsigned)ms.days_in_month, (unsigned)s->daily_kcal_goal);
    } else {
        snprintf(sline1, sizeof(sline1), "%s   /   %s", hm, kc);
        snprintf(sline2, sizeof(sline2), "%u active %s   /   %u/%u hit %um goal",
                 (unsigned)ms.active_days, ms.active_days == 1u ? "day" : "days",
                 (unsigned)goal_days, (unsigned)ms.days_in_month, (unsigned)s->daily_time_goal_min);
    }
    ui_font_draw(c, HOME_SUM_X + 56, HOME_SUM_Y + 8, sline1, 18, UI_FONT_BOLD, COL_WHITE, 255, 272, true);
    ui_font_draw(c, HOME_SUM_X + 56, HOME_SUM_Y + 33, sline2, 14, UI_FONT_SEMIBOLD, accent, 255, 274, false);

    fill_round_rect(c, 932, HOME_SUM_Y + 24, 180, 10, 5.0f, COL_BTN, 255);
    int fill_w = (int)(clampf(anim->month_bar.value, 0.0f, 1.0f) * 180.0f + 0.5f);
    if (goal_days > 0u && fill_w < 10) fill_w = 10;
    if (fill_w > 180) fill_w = 180;
    if (fill_w > 0) {
        fill_grad_round_rect_v(c, 932, HOME_SUM_Y + 24, fill_w, 10, 5.0f,
                               lighten_color(bar_col, 0.18f), darken_color(bar_col, 0.08f), 255);
        fill_circle_aa(c, (float)(932 + fill_w - 5), (float)(HOME_SUM_Y + 29), 3.0f, COL_WHITE, 185);
    }
    action(c, HOME_GOALS_X, HOME_GOALS_Y, HOME_GOALS_W, HOME_GOALS_H, "Goals", COL_BTN, 15);

    // Row 3: Live Morphing Grid (Monthly default <-> 16-week heatmap)
    draw_activity_grid(c, &HOME_GRID_LAYOUT, vm, anim, year, month, today, selected, grid, grid_start);
    focus_ring(c, HOME_GRID_LAYOUT.box_x, HOME_GRID_LAYOUT.box_y,
               HOME_GRID_LAYOUT.box_w, HOME_GRID_LAYOUT.box_h, focus[SETUP_FOCUS_ACTIVITY_GRID].value);

    // Row 4: Selected Day Summary + Direct Actions
    fill_grad_round_rect_v(c, HOME_DAY_X, HOME_DAY_Y, HOME_DAY_W, HOME_DAY_H, 11.0f,
                           COL_INSET, COL_INSET, 255);
    stroke_round_rect(c, HOME_DAY_X, HOME_DAY_Y, HOME_DAY_W, HOME_DAY_H, 11.0f, 1, COL_SKY, 95);
    fill_round_rect(c, HOME_DAY_X + 6, HOME_DAY_Y + 11, 4, 24, 2.0f, COL_SKY, 220);
    char dstr[40];
    format_date_long(selected, dstr, sizeof(dstr));
    ui_font_draw(c, HOME_DAY_X + 18, HOME_DAY_Y + 13, dstr, 17, UI_FONT_BOLD, COL_WHITE, 255, 220, false);
    if (activity_date_compare(selected, today) == 0) {
        int dx = HOME_DAY_X + 24 + ui_font_measure(dstr, 17, UI_FONT_BOLD, false);
        fill_round_rect(c, dx, HOME_DAY_Y + 11, 60, 22, 11.0f, COL_SKY, 48);
        stroke_round_rect(c, dx, HOME_DAY_Y + 11, 60, 22, 11.0f, 1, COL_SKY, 130);
        ui_font_draw_centered(c, dx + 30, HOME_DAY_Y + 16, "TODAY", 12, UI_FONT_BOLD, COL_SKY, 255, false);
    }
    char day_sum[72];
    bool has_act = sel_rec.total_sec > 0u || sel_rec.total_kcal_tenths > 0u;
    if (has_act) {
        char dhm[24], dkc[24];
        format_hm_short(sel_rec.total_sec, dhm, sizeof(dhm));
        format_kcal_whole(sel_rec.total_kcal_tenths, dkc, sizeof(dkc));
        snprintf(day_sum, sizeof(day_sum), "%s   /   %s", dhm, dkc);
    } else {
        snprintf(day_sum, sizeof(day_sum), "No entries yet");
    }
    int dsw = ui_font_measure(day_sum, 16, UI_FONT_BOLD, true);
    ui_font_draw(c, HOME_DAY_X + HOME_DAY_W - 14 - dsw, HOME_DAY_Y + 14, day_sum, 16, UI_FONT_BOLD,
                 has_act ? accent : COL_MUTED, 255, 0, true);

    action_icon(c, HOME_LOG_X, HOME_DAY_BTN_Y, HOME_LOG_W, HOME_DAY_BTN_H, ICON_PLUS,
                "Log Entry", (Rgb){31,84,148}, 16);
    action_icon(c, HOME_DET_X, HOME_DAY_BTN_Y, HOME_DET_W, HOME_DAY_BTN_H, ICON_CALENDAR,
                "Day Details", COL_BTN, 16);
    char rides_lbl[36];
    snprintf(rides_lbl, sizeof(rides_lbl), "Rides (%u)", (unsigned)w->history.count);
    action_icon(c, HOME_RIDES_X, HOME_DAY_BTN_Y, HOME_RIDES_W, HOME_DAY_BTN_H, ICON_LIST,
                rides_lbl, COL_BTN, 16);
    focus_ring(c, HOME_RIDES_X, HOME_DAY_BTN_Y, HOME_RIDES_W, HOME_DAY_BTN_H, focus[SETUP_FOCUS_HISTORY_VIEW].value);
}

static void draw_setup_screen(Canvas *c, const UiViewModel *vm, UiAnimator *anim) {
    const WorkoutState *w = vm->workout;
    const WorkoutSettings *s = &w->settings;
    bool intervals = s->mode == WORKOUT_MODE_INTERVALS;
    const UiTransition *focus = anim->focus;

    // Left Column: Workout Setup
    fill_round_rect(c, HOME_TAB_Z2_X - 4, HOME_TAB_Y - 4, HOME_STEP_W + 8, HOME_TAB_H + 8,
                    10.0f, COL_INSET, 255);
    stroke_round_rect(c, HOME_TAB_Z2_X - 4, HOME_TAB_Y - 4, HOME_STEP_W + 8, HOME_TAB_H + 8,
                      10.0f, 1, COL_WHITE, 24);
    int active_x = HOME_TAB_Z2_X + (int)(anim->tab.value * (float)(HOME_TAB_INT_X - HOME_TAB_Z2_X) + 0.5f);
    fill_round_rect(c, active_x, HOME_TAB_Y, HOME_TAB_W, HOME_TAB_H, 10, COL_AQUA, 255);
    stroke_round_rect(c, active_x, HOME_TAB_Y, HOME_TAB_W, HOME_TAB_H, 7.0f, 1, COL_MINT, 120);
    for (int i = 0; i < 2; ++i) {
        float amount = i ? anim->tab.value : 1.0f - anim->tab.value;
        ui_font_draw_centered(c, (i ? HOME_TAB_INT_X : HOME_TAB_Z2_X) + HOME_TAB_W / 2, HOME_TAB_Y + 10,
                              i ? "Intervals" : "Zone 2 Steady", 17, UI_FONT_BOLD,
                              mix_color(COL_MUTED, COL_HEADER, amount), 255, false);
    }
    for (int i=0;i<2;++i) {
        int x = i ? HOME_TAB_INT_X+HOME_TAB_W-38 : HOME_TAB_Z2_X+10;
        fill_round_rect(c,x,HOME_TAB_Y+8,28,22,6,COL_HEADER,255);
        ui_font_draw_centered(c,x+14,HOME_TAB_Y+12,i ? ">" : "<",14,UI_FONT_BOLD,COL_WHITE,255,false);
    }
    focus_ring(c, HOME_TAB_Z2_X - 2, HOME_TAB_Y - 2, HOME_STEP_W + 4, HOME_TAB_H + 4, focus[SETUP_FOCUS_MODE].value);

    static const char *const labels[] = {"30 min", "45 min", "60 min", "90 min"};
    for (int i = 0; i < 4; ++i) {
        int x = HOME_PRE_X0 + i * (HOME_PRE_W + HOME_PRE_GAP);
        float active = anim->preset[i].value;
        action(c, x, HOME_PRE_Y, HOME_PRE_W, HOME_PRE_H, labels[i], mix_color(COL_BTN, (Rgb){18,100,105}, active), 16);
        if (active > 0.05f) {
            stroke_round_rect(c, x, HOME_PRE_Y, HOME_PRE_W, HOME_PRE_H, 9.0f, 1,
                              COL_MINT, (uint8_t)(active * 220.0f));
        }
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
        draw_home_stepper_row(c, y, fields[row], value, focus[SETUP_FOCUS_MAIN_MIN + row].value, row, intervals);
    }
    float reveal = intervals ? anim->tab.value : 1.0f - anim->tab.value;
    if (reveal < 0.99f) fill_rect(c, HOME_STEP_X - 4, HOME_STEP_Y0 - 4, HOME_STEP_W + 8, 224,
                                  COL_CARD_DARK, (uint8_t)(95.0f * (1.0f - reveal)));

    // Compact Ride Options Box with crisp vector icons
    group_box(c, HOME_OPT_X, HOME_OPT_Y, HOME_OPT_W, HOME_OPT_H);
    char chip_txt[48];
    home_toggle(c, HOME_CHIP_X0, HOME_CHIP_W0, ICON_SPARK, "Quests",
                anim->events.value, focus[SETUP_FOCUS_EVENTS_TOGGLE].value);
    draw_home_chip(c, HOME_CHIP_X1, HOME_CHIP_Y0, HOME_CHIP_W1, HOME_CHIP_H, ICON_NONE,
                   workout_freq_label(s->event_freq), COL_INSET, COL_WHITE, COL_WHITE, s->events_enabled,
                   focus[SETUP_FOCUS_EVENT_FREQ].value);
    // Frequency intensity dots inside frequency chip
    int freq_dots = (int)s->event_freq + 1;
    for (int d = 0; d < 3; ++d) {
        Rgb dcol = (d < freq_dots && s->events_enabled) ? COL_SKY : COL_DIM;
        uint8_t da = (d < freq_dots && s->events_enabled) ? 240 : 70;
        fill_circle_aa(c, (float)(HOME_CHIP_X1 + HOME_CHIP_W1 - 24 + d * 7), (float)(HOME_CHIP_Y0 + 18), 2.3f, dcol, da);
    }
    snprintf(chip_txt, sizeof(chip_txt), "Events (%u)", (unsigned)w->event_pool.count);
    draw_home_chip(c, HOME_CHIP_X2, HOME_CHIP_Y0, HOME_CHIP_W2, HOME_CHIP_H, ICON_LIST,
                   chip_txt, COL_BTN, COL_BLUE_LIGHT, COL_SKY, s->events_enabled,
                   focus[SETUP_FOCUS_EVENTS_VIEW].value);

    UiIconKind spk_icon = !s->sound_enabled ? ICON_SPEAKER_OFF :
                          (s->sound_volume == SOUND_VOL_LOW ? ICON_SPEAKER_LOW :
                           (s->sound_volume == SOUND_VOL_MED ? ICON_SPEAKER_MED : ICON_SPEAKER_HIGH));
    // A visible split mirrors the two independent touch targets.
    int half = HOME_CHIP_W0 / 2;
    fill_round_rect(c,HOME_CHIP_X0, HOME_CHIP_Y1, HOME_CHIP_W0, HOME_CHIP_H, 9, COL_BTN,255);
    fill_rect(c,HOME_CHIP_X0+half, HOME_CHIP_Y1+5, 1, HOME_CHIP_H-10,COL_WHITE,95);
    draw_ui_icon(c,spk_icon,HOME_CHIP_X0+18,HOME_CHIP_Y1+18,15,COL_WHITE,255);
    ui_font_draw(c,HOME_CHIP_X0+32,HOME_CHIP_Y1+10,s->sound_enabled ? "On" : "Off",16,
                 UI_FONT_BOLD,mix_color(COL_MUTED,COL_MINT,anim->sound.value),255,0,false);
    ui_font_draw_centered(c,HOME_CHIP_X0+half+half/2,HOME_CHIP_Y1+10,
                          workout_volume_label(true,s->sound_volume),16,UI_FONT_SEMIBOLD,COL_WHITE,255,false);
    focus_ring(c,HOME_CHIP_X0,HOME_CHIP_Y1,HOME_CHIP_W0,HOME_CHIP_H,focus[SETUP_FOCUS_SOUND].value);
    {
        int hx = HOME_CHIP_X1, hy = HOME_CHIP_Y1, hw = HOME_CHIP_W1, hh = HOME_CHIP_H;
        int hcy = hy + hh / 2;
        float hamt = anim->heartbeat.value;
        char hr_lbl[24];
        if (s->profile.enabled) snprintf(hr_lbl, sizeof(hr_lbl), "Sensor");
        else if (s->profile.default_bpm) snprintf(hr_lbl, sizeof(hr_lbl), "HR: %u", (unsigned)s->profile.default_bpm);
        else snprintf(hr_lbl, sizeof(hr_lbl), "Sensor");
        fill_round_rect(c, hx, hy, hw, hh, 9, mix_color(COL_BTN, (Rgb){26, 72, 104}, hamt), 255);
        draw_ui_icon(c, ICON_HEART, hx + 17, hcy, 14.5f, mix_color(COL_SKY, COL_RED, hamt), 250);
        ui_font_draw(c, hx + 32, hcy - 8, hr_lbl, 15, UI_FONT_SEMIBOLD, COL_WHITE, 255, hw - 81, false);
        fill_round_rect(c, hx + hw - 46, hcy - 11, 38, 22, 11, mix_color(COL_INSET, COL_AQUA, hamt), 255);
        fill_circle_aa(c, hx + hw - 35 + 16 * hamt, hcy, 8, mix_color(COL_WHITE, COL_HEADER, hamt), 255);
        focus_ring(c, hx, hy, hw, hh, focus[SETUP_FOCUS_HEARTBEAT].value);
    }
    home_toggle(c, HOME_CHIP_X2, HOME_CHIP_W2, ICON_RUMBLE, "Rumble",
                anim->haptics.value, focus[SETUP_FOCUS_HAPTICS].value);

    draw_ride_preview(c, s, anim);
    action_icon(c, HOME_START_X, HOME_START_Y, HOME_START_W, HOME_START_H, ICON_PLAY,
                "Start ride", COL_ACTIVE, 27);
    focus_ring(c, HOME_START_X, HOME_START_Y, HOME_START_W, HOME_START_H, focus[SETUP_FOCUS_START].value);

    // Right Column: Monthly calendar and 16-week activity heatmap
    draw_home_activity_panel(c, vm, anim);

    if (vm->hist_modal != HIST_MODAL_NONE) {
        ActivityDate today = {2025, 1, 1}, selected = {2025, 1, 1};
        resolve_view_calendar(vm, NULL, NULL, &today, &selected);
        if (vm->hist_modal == HIST_MODAL_DAY_DETAIL) draw_day_detail_modal(c, vm, anim, today, selected);
        else if (vm->hist_modal == HIST_MODAL_MANUAL_ENTRY) draw_manual_entry_modal(c, vm, anim);
        else if (vm->hist_modal == HIST_MODAL_GOALS) draw_goals_modal(c, vm, anim);
    }
}

static void draw_profile(Canvas *c, const UiViewModel *vm, const UiAnimator *anim) {
    const PulseProfile *p = &vm->workout->settings.profile;
    panel(c, LEFT_X, LEFT_Y, LEFT_W, LEFT_H, 16, COL_CARD_DARK);
    draw_heart_icon(c, 250.0f, 111.0f, 18.0f, COL_RED, 240);
    ui_font_draw_centered(c, 352, 96, "Heartbeat", 30, UI_FONT_BOLD, COL_WHITE, 255, false);
    ui_font_draw_centered(c, 340, 134, "Ride pulse & calorie settings", 16, UI_FONT_REGULAR, COL_MUTED, 255, false);
    char age[16] = "--", kg[16] = "--", def_hr[16] = "--";
    if (p->age) snprintf(age, sizeof(age), "%u", (unsigned)p->age);
    if (vm->fit && (vm->fit->book.flags&HIDE_KG)) strcpy(kg,"Hidden");
    else if (p->kg) snprintf(kg, sizeof(kg), "%u kg", (unsigned)p->kg);
    if (p->default_bpm) snprintf(def_hr, sizeof(def_hr), "%u bpm", (unsigned)p->default_bpm);
    const char *labels[] = {"Heartbeat sensor", "Gender for calorie formula", "Age in years", "Weight", "Default HR (sensor off)"};
    const char *values[] = {p->enabled ? "On" : "Off",
        p->formula == FORMULA_MALE ? "Male" : p->formula == FORMULA_FEMALE ? "Female" : "--", age, kg, def_hr};
    for (unsigned i = 0; i < PROFILE_ROWS; ++i)
        draw_stepper_row(c, HEART_ROW_Y + (int)i * HEART_ROW_DY, labels[i], values[i], anim->focus[i].value);

    bool ready = calories_ready(p);
    HeartZoneRange z2;
    char z2_note[224], plain_note[192];
    const char *note;
    if (!ready) {
        note = "Select a formula and enter age and weight for calorie estimates. You can test the camera without a profile.";
    } else if (!p->enabled && p->default_bpm) {
        snprintf(plain_note, sizeof(plain_note), "Sensor off: assuming %u BPM throughout rides to estimate calories. You can test the camera anytime.", (unsigned)p->default_bpm);
        note = plain_note;
    } else if (!p->enabled) {
        note = "Turn on the sensor or set a default HR to estimate calories during a ride. You can test the camera at any time.";
    } else {
        note = "Ride checks start with the timer. Each valid reading is used for up to two active minutes.";
    }
    if (heart_zone2_range(p, &z2)) {
        char tail[128];
        if (!ready) snprintf(tail, sizeof(tail), "Enter formula & weight for kcal; test anytime.");
        else if (!p->enabled && p->default_bpm) snprintf(tail, sizeof(tail), "Sensor off: assuming %u BPM for ride calories.", (unsigned)p->default_bpm);
        else if (!p->enabled) snprintf(tail, sizeof(tail), "Turn on sensor or set default HR for ride kcal.");
        else snprintf(tail, sizeof(tail), "Checks start with the timer; each covers up to 2 min.");
        snprintf(z2_note, sizeof(z2_note), "Zone 2 target: %u-%u BPM (60-70%% est. max HR). %s",
                 (unsigned)z2.low_bpm, (unsigned)z2.high_bpm, tail);
        note = z2_note;
    }
    group_box(c, 52, 406, 576, 82);
    fill_round_rect(c, 58, 415, 4, 64, 2.0f, ready ? COL_AQUA : COL_SKY, 210);
    ui_font_draw_wrapped(c, 74, 416, 538, 3, 22, note, 16, UI_FONT_REGULAR, COL_MUTED, 255, false);
    fill_round_rect(c, 52, 496, 576, 30, 8.0f, COL_AMBER, 24);
    ui_font_draw(c, 66, 502, "Estimates only. Not for medical use.", 16, UI_FONT_SEMIBOLD, COL_AMBER, 255, 548, false);
    ui_font_draw(c, 56, 536, "Profile saves to the SD card when you leave.", 15, UI_FONT_REGULAR, COL_DIM, 255, 560, false);
    bool retry = vm->camera && vm->camera->reading.status != HR_IDLE;
    action_icon(c, STEP_X, SUB_BTN_Y, STEP_W, SUB_BTN_H, ICON_HEART,
                retry ? "Retry test" : "Start test", COL_ACTIVE, 19);
}

static float trace_scale(const float *v, unsigned n, float level) {
    float sorted[4 * HR_HZ];
    if (!n || n > 4 * HR_HZ) return 1.0f;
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

static void draw_pulse_wave(Canvas *c, int x, int y, int w, int h,
                            const HeartReading *hr, const IrCamera *cam,
                            uint8_t box_alpha, uint8_t trace_alpha) {
    if (box_alpha == 0 || w <= 24 || h <= 24) return;
    fill_grad_round_rect_v(c, x, y, w, h, 11.0f, (Rgb){9, 18, 26}, (Rgb){6, 12, 18},
                           scale_alpha(244, box_alpha));
    stroke_round_rect(c, x, y, w, h, 11.0f, 1, COL_SKY, scale_alpha(86, box_alpha));
    for (int i = 1; i < 8; ++i)
        fill_rect(c, x + i * w / 8, y + 7, 1, h - 14, COL_WHITE, scale_alpha(i % 2 ? 10 : 22, box_alpha));
    int mid_y = y + h / 2;
    fill_rect(c, x + 8, y + h / 4, w - 16, 1, COL_WHITE, scale_alpha(14, box_alpha));
    fill_rect(c, x + 8, mid_y, w - 16, 1, COL_WHITE, scale_alpha(44, box_alpha));
    fill_rect(c, x + 8, y + (h * 3) / 4, w - 16, 1, COL_WHITE, scale_alpha(14, box_alpha));
    if (trace_alpha == 0) return;

    enum { SAMPLES = HR_HZ * 4 };
    float wave[SAMPLES];
    bool usable = hr != NULL;
    if (cam && cam->running && cam->quality != IR_SETTLING && cam->quality != IR_VARYING)
        usable = false;
    unsigned n = usable ? heart_wave(hr, wave, SAMPLES) : 0;
    Rgb ink = (hr && (hr->status == HR_OK || hr->status == HR_STEADY)) ? COL_TEAL : COL_SKY;
    uint8_t line_a = scale_alpha(238, trace_alpha);
    uint8_t edge_a = (uint8_t)(0.82f * (float)line_a + 0.5f);
    float cy = (float)mid_y + 0.5f;

    if (n < 2) {
        fill_span(c, x + 8, x + w - 8, mid_y - 1, ink, edge_a);
        fill_span(c, x + 8, x + w - 8, mid_y, ink, line_a);
        fill_span(c, x + 8, x + w - 8, mid_y + 1, ink, edge_a);
        fill_circle_aa(c, (float)(x + w - 8), cy, 8.0f, ink, scale_alpha(64, trace_alpha));
        fill_circle_aa(c, (float)(x + w - 8), cy, 4.0f, ink, trace_alpha);
        fill_circle_aa(c, (float)(x + w - 8), cy, 1.8f, COL_WHITE, scale_alpha(210, trace_alpha));
        return;
    }

    float px[SAMPLES], py[SAMPLES];
    float scale = trace_scale(wave, n, hr->raw);
    float x0 = (float)(x + 8);
    float span = (float)(w - 16);
    float amp_h = (float)(h / 2 - 11);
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

    // Subtle translucent area gradient fill under the active waveform.
    int bot_y = y + h - 5;
    for (int ix = x + 8; ix < x + w - 8; ++ix) {
        float fx = (float)ix + 0.5f;
        float t_idx = clampf((fx - x0) * (float)(SAMPLES - 1) / span, 0.0f, (float)(SAMPLES - 1));
        unsigned i0 = (unsigned)t_idx;
        unsigned i1 = i0 + 1u < SAMPLES ? i0 + 1u : i0;
        float frac = t_idx - (float)i0;
        float wy = py[i0] + (py[i1] - py[i0]) * frac;
        int sy = (int)(wy + 1.0f);
        if (sy < y + 4) sy = y + 4;
        int fill_h = bot_y - sy;
        if (fill_h <= 1) continue;
        for (int iy = sy; iy < bot_y; ++iy) {
            float v = 1.0f - (float)(iy - sy) / (float)fill_h;
            uint8_t fa = scale_alpha((uint8_t)(42.0f * v * v + 0.5f), trace_alpha);
            if (fa > 1) blend_pixel(c, ix, iy, ink, fa);
        }
    }

    unsigned start_seg = pad > 1 ? pad - 1 : 0;
    const float rad = 1.45f;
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
    fill_circle_aa(c, px[SAMPLES - 1], py[SAMPLES - 1], 8.5f, ink, scale_alpha(68, trace_alpha));
    fill_circle_aa(c, px[SAMPLES - 1], py[SAMPLES - 1], 4.2f, ink, trace_alpha);
    fill_circle_aa(c, px[SAMPLES - 1], py[SAMPLES - 1], 1.8f, COL_WHITE, scale_alpha(220, trace_alpha));
}

static void draw_light_map(Canvas *c, const IrCamera *cam) {
    if (!cam || !cam->reading.samples) return;
    fill_round_rect(c, 704, 144, 112, 66, 10.0f, (Rgb){13, 18, 25}, 225);
    stroke_round_rect(c, 704, 144, 112, 66, 10.0f, 1, COL_WHITE, 24);
    char frames[32];
    snprintf(frames, sizeof(frames), "%u", cam->reading.samples);
    ui_font_draw_centered(c, 760, 156, frames, 25, UI_FONT_BOLD, COL_WHITE, 245, true);
    ui_font_draw_centered(c, 760, 188, "FRAMES", 13, UI_FONT_BOLD, COL_MUTED, 230, false);
    if (cam->mode != IR_IMAGE) return;
    fill_round_rect(c, 1094, 139, 114, 64, 8.0f, COL_BLACK, 235);
    stroke_round_rect(c, 1094, 139, 114, 64, 8.0f, 1, COL_WHITE, 36);
    for (int i = 0; i < 50; ++i) {
        uint8_t v = cam->grid[i];
        Rgb color = v >= 250 ? COL_AMBER : (Rgb){v, v, v};
        fill_round_rect(c, 1101 + (i % 10) * 10, 146 + (i / 10) * 10, 8, 8, 2.0f, color, 255);
    }
    ui_font_draw_centered(c, 1151, 208, "IR LIGHT", 13, UI_FONT_BOLD, COL_MUTED, 235, false);
}

// The camera can measure reflected light and variation, but not thumb pressure
// or which direction a finger should move. Give one correction at a time.
typedef struct {
    const char *title;
    const char *detail;
    Rgb color;
    bool show_pad;
} ThumbHint;

static ThumbHint thumb_hint(const IrCamera *cam) {
    const ThumbHint locate = {"Cover the dark window", "Rest your thumb pad flat on it. Use light pressure.", COL_SKY, false};
    if (!cam) return locate;
    const HeartReading *h = &cam->reading;
    if (!cam->running) {
        if (h->status == HR_OK)
            return (ThumbHint){"Lift your thumb", "Pulse recorded. You can let go now.", COL_MINT, false};
        return locate;
    }
    if (!h->samples) {
        if (h->status == HR_LOOKING)
            return (ThumbHint){"Finding the right Joy-Con", "Keep the controller connected.", COL_SKY, false};
        return locate;
    }
    if (cam->quality == IR_SLOW)
        return (ThumbHint){"Camera is slow", "Keep still. If this persists, stop and retry.", COL_AMBER, true};
    if (cam->quality == IR_DARK || h->raw < 5.0f)
        return (ThumbHint){"Center your thumb pad", "Cover the whole window lightly. No need to press harder.", COL_AMBER, false};
    if (cam->quality == IR_CLIPPED || h->raw > 245.0f || cam->clipped_pct > 70)
        return (ThumbHint){"Ease off slightly", "Too bright. Keep the window covered with a light touch.", COL_AMBER, true};
    if (cam->quality == IR_MOTION)
        return (ThumbHint){"Keep your hand still", "Rest your thumb in place. Avoid sliding or squeezing.", COL_AMBER, true};
    if (cam->quality == IR_FLAT || h->status == HR_WEAK)
        return (ThumbHint){"Shift your thumb slightly", "Weak signal. Move once, then hold still with a light touch.", COL_AMBER, false};
    if (h->status == HR_STEADY)
        return (ThumbHint){"Pulse found. Hold still", "Keep the same light touch until your BPM appears.", COL_MINT, true};
    if (h->status == HR_COLLECT || cam->quality == IR_VARYING)
        return (ThumbHint){"Hold still", "Reading the signal. Keep the same light touch.", COL_MINT, true};
    return locate;
}

// Front silhouette and an enlarged view of the bottom edge. The lit outline
// surrounds the window even when the thumb overlaps it.
static void draw_thumb_guide(Canvas *c, int x, int y, ThumbHint hint, uint64_t now) {
    const Rgb skin = {254, 185, 136};
    const Rgb nail = {255, 223, 191};
    fill_round_rect(c,x,y,36,76,16,COL_RED,255);
    fill_rect(c,x,y,11,76,COL_RED,255);
    fill_round_rect(c,x-3,y+2,4,71,2,COL_DIM,230);
    draw_plus_icon(c,x+8,y+9,7,COL_HEADER,255);
    for (int i=0; i<4; ++i)
        fill_circle_aa(c,x+19+7*cos_rad_ui(i*HALF_PI_UI),y+25+7*sin_rad_ui(i*HALF_PI_UI),3,COL_HEADER,255);
    fill_circle_aa(c,x+18,y+47,8,COL_HEADER,255);
    fill_circle_aa(c,x+18,y+47,5,COL_BTN,255);
    fill_circle_aa(c,x+9,y+61,3,COL_HEADER,225);
    fill_round_rect(c,x+6,y+70,24,7,3,COL_HEADER,255);
    stroke_round_rect(c,x+3,y+67,30,13,5,2,hint.color,255);
    draw_line_aa(c,x+34,y+73,x+52,y+73,1,hint.color,225);
    draw_line_aa(c,x+52,y+73,x+76,y+30,1,hint.color,225);
    fill_round_rect(c,x+62,y+2,96,32,16,COL_RED,255);
    fill_round_rect(c,x+77,y+7,66,22,10,COL_HEADER,255);
    fill_round_rect(c,x+85,y+11,38,3,1.5f,COL_BLUE_LIGHT,100);
    float wave = 0.5f + 0.5f*sin_rad_ui((now%1200)*TWO_PI_UI/1200.0f);
    int tip = y + (hint.show_pad ? 20 : 34 + (int)(5*wave));
    fill_round_rect(c,x+86,tip,48,40,20,skin,255);
    fill_rect(c,x+86,tip+20,48,y+80-tip-20,skin,255);
    fill_round_rect(c,x+94,tip+6,32,26,11,nail,255);
    stroke_round_rect(c,x+74,y+4,72,28,12,3,hint.color,255);
    if (!hint.show_pad) {
        draw_line_aa(c,x+104,y+36,x+110,y+30,1.7f,hint.color,255);
        draw_line_aa(c,x+116,y+36,x+110,y+30,1.7f,hint.color,255);
    }
}

static void capture_ring(Canvas *c,const IrCamera *cam,int x,int y) {
    const HeartReading *h=&cam->reading;
    bool weak=cam->quality==IR_DARK || cam->quality==IR_CLIPPED || cam->quality==IR_FLAT ||
              cam->quality==IR_MOTION || h->status==HR_WEAK;
    bool done=h->status==HR_OK;
    float fill=done ? 1 : weak ? 0.06f : 0.55f*clampf((float)h->count/HR_WINDOW,0,1)+0.14f*h->confirmations;
    draw_arc_aa(c,x,y,22,3,0,1,COL_BTN,255);
    draw_arc_aa(c,x,y,22,3,0,fill,weak ? COL_AMBER : COL_AQUA,255);
    draw_heart_icon(c,x,y,16,done ? COL_MINT : COL_RED,255);
    const char *status=done ? "Locked" : weak ? "Weak" : h->confirmations ? "Steady" : "Settling";
    ui_font_draw_centered(c,x,y+32,status,15,UI_FONT_BOLD,weak ? COL_AMBER : COL_MINT,255,false);
}

static bool show_pulse_guide(Canvas *c, const UiViewModel *vm) {
    const WorkoutState *w = vm->workout;
    const IrCamera *cam = vm->camera;
    if (!w->settings.profile.enabled || !cam || w->is_paused || w->is_event_active) return false;
    const RidePulse *p = &w->pulse;
    bool success = cam->reading.status == HR_OK && p->readings &&
                   w->total_active_ms >= p->accepted_ms && w->total_active_ms - p->accepted_ms < 4000 &&
                   vm->now_ms >= cam->reading.last_ms && vm->now_ms - cam->reading.last_ms < 4000;
    if (!cam->running && !success) return false;
    ThumbHint hint = thumb_hint(cam);
    fill_round_rect(c,218,378,844,102,18,COL_HEADER,255);
    stroke_round_rect(c,218,378,844,102,18,2,hint.color,225);
    if (success) {
        fill_circle_aa(c,322,429,33,COL_AQUA,255);
        draw_check_icon(c,322,429,32,COL_HEADER,255);
    } else {
        draw_thumb_guide(c,240,388,hint,vm->now_ms);
    }
    capture_ring(c,cam,1004,419);
    fill_rect(c,417,392,1,74,COL_WHITE,55);
    ui_font_draw(c,438,389,success ? "PULSE CHECK COMPLETE" : "RIGHT JOY-CON   /   BOTTOM EDGE",
                 15,UI_FONT_BOLD,hint.color,255,590,false);
    ui_font_draw(c,438,411,hint.title,28,UI_FONT_BOLD,COL_WHITE,255,600,false);
    char result[64];
    if (success) snprintf(result,sizeof(result),"Estimated pulse   /   %u BPM",(unsigned)p->bpm);
    ui_font_draw(c,438,449,success ? result : hint.detail,18,UI_FONT_SEMIBOLD,COL_MUTED,255,505,false);
    return true;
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
        const char *mode = cam->mode == IR_IMAGE ? "Adaptive IR" : "Camera setup";
        snprintf(route, sizeof(route), "IR TEST  /  %s  /  %s", controller, mode);
    }
    int rw = ui_font_measure(route, 15, UI_FONT_SEMIBOLD, false) + 28;
    fill_round_rect(c, cx - rw / 2, 95, rw, 26, 13.0f, COL_SKY, 28);
    stroke_round_rect(c, cx - rw / 2, 95, rw, 26, 13.0f, 1, COL_SKY, 90);
    ui_font_draw_centered(c, cx, 101, route, 15, UI_FONT_SEMIBOLD, COL_BLUE_LIGHT, 255, false);

    char text[100] = "--";
    draw_light_map(c, cam);
    if (h->status == HR_OK) snprintf(text, sizeof(text), "%u", h->bpm);
    draw_text_centered_shadow(c, cx, 130, text, 82, UI_FONT_BOLD, COL_WHITE, 255, true, 120);
    float h_beat = 0.0f;
    if (cam && (cam->running || h->status == HR_OK)) {
        h_beat = 0.5f + 0.5f * sin_rad_ui((float)(vm->now_ms % 850ULL) * (TWO_PI_UI / 850.0f));
    }
    draw_heart_icon(c, (float)cx - 68.0f, 224.0f, 12.0f + 2.4f * h_beat,
                    h->status == HR_OK ? COL_AQUA : COL_RED, 235);
    ui_font_draw_centered(c, cx + 8, 217, "ESTIMATED BPM", 15, UI_FONT_BOLD, COL_MUTED, 255, false);

    Rgb tone = h->status == HR_OK ? COL_MINT :
               h->status == HR_WEAK || h->status >= HR_UNAVAILABLE ? COL_AMBER : COL_SKY;
    if (cam && cam->running && cam->quality >= IR_FLAT) tone = COL_AMBER;
    ThumbHint guidance = thumb_hint(cam);
    const char *status_line = cam && cam->running ? guidance.title : heart_message(h->status);
    if (cam && cam->running) tone = guidance.color;
    char zone_status[96];
    HeartZoneRange z2;
    if (h->status == HR_OK && heart_zone2_range(&vm->workout->settings.profile, &z2)) {
        HeartZone zone = heart_zone2_classify(&vm->workout->settings.profile, h->bpm);
        snprintf(zone_status, sizeof(zone_status), "%s   /   %s (%u-%u)",
                 status_line, heart_zone2_label(zone), (unsigned)z2.low_bpm, (unsigned)z2.high_bpm);
        status_line = zone_status;
        if (zone == HR_ZONE_BELOW) tone = COL_SKY;
        else if (zone == HR_ZONE_ABOVE) tone = COL_AMBER;
    }
    int sw = ui_font_measure(status_line, 17, UI_FONT_SEMIBOLD, false) + 30;
    if (sw > 528) sw = 528;
    fill_round_rect(c, cx - sw / 2, 246, sw, 32, 16.0f, tone, 28);
    stroke_round_rect(c, cx - sw / 2, 246, sw, 32, 16.0f, 1, tone, 110);
    ui_font_draw(c, cx - sw/2 + 15, 254, status_line, 17, UI_FONT_SEMIBOLD, tone, 255, sw - 30, false);

    uint8_t trace_a = 180;
    if (cam && cam->running)
        trace_a = (uint8_t)(clampf(anim ? anim->pulse.value : 1.0f, 0.0f, 1.0f) * 255.0f + 0.5f);
    else if (h->status == HR_OK) trace_a = 255;
    else if (h->status == HR_IDLE) trace_a = 115;
    draw_pulse_wave(c, 698, 296, 520, 128, h, cam, 255, trace_a);

    if (h->error) snprintf(text, sizeof(text), "IR error 0x%08X   /   %u frames", (unsigned)h->error, h->samples);
    else if (h->samples && cam) {
        char fps[20] = "-- fps";
        if (cam->fps) snprintf(fps, sizeof(fps), "%u fps", cam->fps);
        snprintf(text, sizeof(text), "IR %.3f   /   %s   /   %u%% near white", (double)h->raw, fps, cam->clipped_pct);
    } else if (h->status == HR_IDLE) snprintf(text, sizeof(text), "Press A or tap Start test");
    else snprintf(text, sizeof(text), "0 frames   /   %s", cam && cam->running ? "Starting" : "Test stopped");
    ui_font_draw(c, 698, 439, text, 16, UI_FONT_SEMIBOLD, COL_MUTED, 255, 398, false);
    if (cam && cam->running && h->samples) {
        uint64_t elapsed = vm->now_ms >= cam->started_ms ? vm->now_ms - cam->started_ms : 0;
        snprintf(text, sizeof(text), "Live %us", (unsigned)(elapsed / 1000));
        fill_round_rect(c, 1116, 434, 102, 26, 13.0f, COL_SKY, 32);
        ui_font_draw_centered(c, 1167, 440, text, 15, UI_FONT_BOLD, COL_SKY, 255, true);
    }
    const char *help = guidance.detail;
    if (h->status == HR_IDLE || h->status == HR_CANCELLED)
        help = "Find the dark window on the bottom edge of the right Joy-Con. Rest your thumb pad lightly across it.";
    else if (h->status == HR_OK)
        help = "Lift your thumb now. Press A to take another reading.";
    else if (h->status == HR_FIRMWARE)
        help = "Update the Joy-Con in System Settings, then retry the test.";
    else if (h->status == HR_NO_FRAMES || h->status == HR_STALLED || h->status == HR_ERROR)
        help = "Retry with A. If it fails again, note the controller, mode, frame count and IR error code.";
    else if (h->status == HR_UNAVAILABLE || h->status == HR_DISCONNECTED)
        help = "Connect the right Joy-Con, then press A to retry.";
    else if (h->status == HR_UNSUPPORTED)
        help = "Try a right Joy-Con with an IR Motion Camera.";
    else if (h->status == HR_TIMEOUT)
        help = "Recenter your thumb pad and press A to retry.";
    fill_round_rect(c,690,465,536,101,12,COL_HEADER,255);
    if (h->status == HR_OK) {
        draw_check_icon(c,779,515,40,COL_MINT,255);
    } else {
        draw_thumb_guide(c,703,475,guidance,cam && cam->running ? vm->now_ms : 0);
    }
    if(cam && (cam->running || h->status==HR_OK)) capture_ring(c,cam,1178,505);
    ui_font_draw_wrapped(c,875,475,257,4,21,help,16,UI_FONT_SEMIBOLD,COL_WHITE,255,false);
    if (cam && cam->running) {
        action_icon(c, HEART_STOP_X, SUB_BTN_Y, HEART_STOP_W, SUB_BTN_H, ICON_STOP, "Stop test", COL_DANGER, 19);
    } else {
        ui_font_draw(c, 698, 595, "Test readings are discarded.", 16, UI_FONT_REGULAR, COL_DIM, 255, 285, false);
    }
    action_icon(c, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H, ICON_CHEVRON_LEFT, "Back", COL_BTN, 19);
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
    if (h < 22) h = 22;
    int top = (int)((float)(height - h) * clampf(offset / (float)(count - visible), 0.0f, 1.0f) + 0.5f);
    fill_round_rect(c, x, y, 6, height, 3.0f, COL_WHITE, 26);
    fill_round_rect(c, x, y + top, 6, h, 3.0f, COL_SKY, 235);
}

static void list_title(Canvas *c, const char *title, const char *sub) {
    panel(c, SUB_X, SUB_Y - 8, SUB_W, SUB_H + 8, 16, COL_CARD_DARK);
    draw_text_centered_shadow(c, 640, 78, title, 26, UI_FONT_BOLD, COL_WHITE, 255, false, 100);
    ui_font_draw_centered(c, 640, 113, sub, 15, UI_FONT_REGULAR, COL_BLUE_LIGHT, 240, false);
}

static void draw_events_screen(Canvas *c, const UiViewModel *vm, float offset) {
    const EventList *pool = &vm->workout->event_pool;
    char heading[56];
    snprintf(heading, sizeof(heading), "Customize Side-Quests (%u)", (unsigned)pool->count);
    list_title(c, heading, "Up/Down selects a quest. Press ZR to edit or tap a row button.");
    Canvas rows = list_surface(c, SUB_LIST_Y0, SUB_VISIBLE * SUB_ROW_DY - 8);
    unsigned first = (unsigned)offset;
    for (unsigned i = first; i < pool->count && i <= first + SUB_VISIBLE && rows.fb; ++i) {
        int ry = (int)(i * SUB_ROW_DY) - (int)(offset * (float)SUB_ROW_DY + 0.5f);
        if (ry >= rows.h) break;
        group_box(&rows, 60, ry, SUB_W - 48, SUB_ROW_H);
        if (i == vm->event_cursor) {
            fill_round_rect(&rows,60,ry,SUB_W-48,SUB_ROW_H,12,COL_AQUA,24);
            stroke_round_rect(&rows,60,ry,SUB_W-48,SUB_ROW_H,12,3,COL_AQUA,255);
        }
        fill_round_rect(&rows, 74, ry + 13, 44, 34, 10.0f, COL_AQUA, 32);
        stroke_round_rect(&rows, 74, ry + 13, 44, 34, 10.0f, 1, COL_AQUA, 95);
        char idx[16];
        snprintf(idx, sizeof(idx), "%02u", i + 1);
        ui_font_draw_centered(&rows, 96, ry + 22, idx, 16, UI_FONT_BOLD, COL_MINT, 255, true);
        const char *entry = pool->items[i];
        bool wrap = ui_font_measure(entry, 18, UI_FONT_REGULAR, false) > 880;
        if (wrap)
            ui_font_draw_wrapped(&rows, 136, ry + 9, 884, 2, 22, entry, 16,
                                 UI_FONT_REGULAR, COL_WHITE, 255, false);
        else ui_font_draw(&rows, 136, ry + 21, entry, 18, UI_FONT_REGULAR, COL_WHITE, 255, 884, false);
        action(&rows, EVT_EDIT_X, ry + 10, EVT_EDIT_W, 40, "Edit", COL_BTN, 15);
        if (pool->count > 1u)
            action(&rows, EVT_DEL_X, ry + 10, EVT_DEL_W, 40, "Del", (Rgb){109,36,65}, 15);
    }
    if (!pool->count) ui_font_draw_centered(c, 640, 320, "Reload the file or restore the default events.",
                                             20, UI_FONT_REGULAR, COL_MUTED, 255, false);
    scroll_thumb(c, 1228, SUB_LIST_Y0, rows.h, pool->count, SUB_VISIBLE, offset);
    if (vm->can_restore_events)
        action_icon(c,EVT_UNDO_X,SUB_BTN_Y,EVT_UNDO_W,SUB_BTN_H,ICON_REFRESH,"Undo",COL_BTN,18);
    action_icon(c, SUB_RELOAD_X, SUB_BTN_Y, SUB_RELOAD_W, SUB_BTN_H, ICON_REFRESH, "Reload File", COL_BTN, 18);
    action(c, SUB_RESET_X, SUB_BTN_Y, SUB_RESET_W, SUB_BTN_H, "Reset Defaults", COL_BTN, 18);
    action_icon(c, SUB_ADD_X, SUB_BTN_Y, SUB_ADD_W, SUB_BTN_H, ICON_PLUS, "Add Event", (Rgb){31,84,148}, 18);
    action_icon(c, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H, ICON_CHEVRON_LEFT, "Back", COL_ACTIVE, 18);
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
    snprintf(out, size, "%s   /   %u avg / %u peak BPM   /   %u %s", energy,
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

static Rgb grid_cell_color(const ActivityDayRecord *rec, float metric_t) {
    Rgb tcol = rec->time_level == 0u ? (rec->is_weekend ? COL_GRID_WEEKEND : COL_GRID_EMPTY) :
               (rec->time_level == 3u ? COL_TIME_L3 : (rec->time_level == 2u ? COL_TIME_L2 : COL_TIME_L1));
    Rgb kcol = rec->kcal_level == 0u ? (rec->is_weekend ? COL_GRID_WEEKEND : COL_GRID_EMPTY) :
               (rec->kcal_level == 3u ? COL_KCAL_L3 : (rec->kcal_level == 2u ? COL_KCAL_L2 : COL_KCAL_L1));
    return mix_color(tcol, kcol, metric_t);
}

static bool grid_cell_center(const GridLayout *g, uint16_t year, uint8_t month,
                             ActivityDate grid_start, ActivityDate target, float morph,
                             float *out_cx, float *out_cy) {
    float t = clampf(morph, 0.0f, 1.0f);
    ActivityDate month_end = {year, month, activity_days_in_month(year, month)};
    int32_t idx = activity_date_to_days(target) - activity_date_to_days(grid_start);
    if (idx < 0 || idx >= ACTIVITY_GRID_DAYS || activity_date_compare(target, month_end) > 0) return false;
    int col = idx / 7;
    int row = idx % 7;
    float gh_cx = (float)(g->gh_x0 + col * g->gh_pitch) + (float)g->gh_cell * 0.5f;
    float gh_cy = (float)(g->gh_y0 + row * g->gh_pitch) + (float)g->gh_cell * 0.5f;
    if (target.year == year && target.month == month) {
        uint8_t first_dow = activity_day_of_week((ActivityDate){year, month, 1});
        int slot = (int)first_dow + (int)target.day - 1;
        int mcol = slot % 7;
        int mrow = slot / 7;
        float m_cx = (float)(g->m_x0 + mcol * g->m_col_w) + (float)g->m_col_w * 0.5f;
        float m_cy = (float)(g->m_y0 + mrow * g->m_row_pitch) + (float)g->m_orb * 0.5f;
        if (out_cx) *out_cx = m_cx + (gh_cx - m_cx) * t;
        if (out_cy) *out_cy = m_cy + (gh_cy - m_cy) * t;
        return true;
    }
    if (t < 0.05f) return false;
    if (out_cx) *out_cx = gh_cx;
    if (out_cy) *out_cy = gh_cy;
    return true;
}

static void draw_grid_orb(Canvas *c, const ActivityDayRecord *rec, ActivityMetric metric,
                          float metric_t, ActivityDate today, float cx, float cy,
                          float size, float radius, float alpha, float num_alpha) {
    if (size <= 1.0f || alpha <= 0.01f) return;
    int x = (int)(cx - size * 0.5f + 0.5f);
    int y = (int)(cy - size * 0.5f + 0.5f);
    int sz = (int)(size + 0.5f);
    uint8_t a = (uint8_t)(clampf(alpha, 0.0f, 1.0f) * 255.0f + 0.5f);
    Rgb fill = grid_cell_color(rec, metric_t);
    uint8_t lvl = metric == ACT_METRIC_KCAL ? rec->kcal_level : rec->time_level;
    fill_grad_round_rect_v(c, x, y, sz, sz, radius,
                           fill, fill, a);
    if (lvl == 3u) {
        stroke_round_rect(c, x, y, sz, sz, radius, 1, lighten_color(fill, 0.35f), scale_alpha(150, a));
    }
    if (activity_date_compare(rec->date, today) == 0) {
        stroke_round_rect(c, x, y, sz, sz, radius, 2, COL_WHITE, a);
    }
    if (num_alpha > 0.02f) {
        Rgb txt_col = fill.g > 160 ? COL_HEADER : COL_WHITE;
        uint8_t na = (uint8_t)(clampf(num_alpha * alpha, 0.0f, 1.0f) * 255.0f + 0.5f);
        char dnum[4];
        snprintf(dnum, sizeof(dnum), "%u", (unsigned)rec->date.day);
        ui_font_draw_centered(c, (int)(cx + 0.5f), (int)(cy - 8.5f + 0.5f), dnum, 17,
                              UI_FONT_BOLD, txt_col, na, true);
    }
}

static void draw_activity_grid(Canvas *c, const GridLayout *g, const UiViewModel *vm,
                               const UiAnimator *anim, uint16_t year, uint8_t month,
                               ActivityDate today, ActivityDate selected,
                               const ActivityDayRecord grid[ACTIVITY_GRID_DAYS],
                               ActivityDate grid_start) {
    if (g->draw_box) group_box(c, g->box_x, g->box_y, g->box_w, g->box_h);
    float t = clampf(anim->grid_morph.value, 0.0f, 1.0f);
    float mt = clampf(anim->act_metric.value, 0.0f, 1.0f);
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
            ui_font_draw_centered(c, cx, g->hdr_y, WDAYS[col], 14, UI_FONT_BOLD,
                                  col >= 5 ? COL_DIM : COL_MUTED, ha, false);
        }
    }

    // Heatmap axis labels (fade in after t > 0.45)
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
                    draw_grid_orb(c, rec, metric, mt, today, cx, cy, sz, rad, lt, 0.0f);
                }
            }
        }
    }

    // Displayed-month orbs glide between Month calendar circles and heatmap squares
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
            draw_grid_orb(c, rec, metric, mt, today, cx, cy, sz, rad, 1.0f, num_a);
        }
    }

    // Gliding glowing sky-blue selection halo.
    if (anim->has_sel_pos) {
        bool in_month = selected.year == year && selected.month == month;
        float sz = in_month ? ((float)g->m_orb + ((float)g->gh_cell - (float)g->m_orb) * t) : (float)g->gh_cell;
        float rad = in_month ? (m_rad + (gh_rad - m_rad) * t) : gh_rad;
        int sx = (int)(anim->sel_x.value - sz * 0.5f + 0.5f);
        int sy = (int)(anim->sel_y.value - sz * 0.5f + 0.5f);
        int ssz = (int)(sz + 0.5f);
        draw_glow_round_rect(c, sx - 3, sy - 3, ssz + 6, ssz + 6, rad + 3.0f, COL_SKY, 140);
        stroke_round_rect(c, sx - 3, sy - 3, ssz + 6, ssz + 6, rad + 3.0f, 2, COL_SKY, 255);
    }

    // Legend row at bottom of grid
    int ly = g->legend_y;
    int lx = g->gh_day_lbl_x;
    ui_font_draw(c, lx, ly + 1, "Less", 13, UI_FONT_REGULAR, COL_MUTED, 235, 0, false);
    const Rgb swatches[4] = {
        COL_GRID_EMPTY,
        mix_color(COL_TIME_L1, COL_KCAL_L1, mt),
        mix_color(COL_TIME_L2, COL_KCAL_L2, mt),
        mix_color(COL_TIME_L3, COL_KCAL_L3, mt),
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

static void draw_activity_left_card(Canvas *c, const UiViewModel *vm, const UiAnimator *anim,
                                    uint16_t year, uint8_t month, ActivityDate today,
                                    ActivityDate selected, const ActivityMonthSummary *ms,
                                    const ActivityDayRecord *sel_rec) {
    const WorkoutSettings *s = &vm->workout->settings;
    float mt = clampf(anim->act_metric.value, 0.0f, 1.0f);
    bool is_kcal = vm->activity_metric == ACT_METRIC_KCAL;
    Rgb accent = mix_color(COL_MINT, COL_AMBER, mt);
    Rgb bar_col = mix_color(COL_AQUA, COL_AMBER, mt);
    group_box(c, ACT_LEFT_X, ACT_LEFT_Y, ACT_LEFT_W, ACT_LEFT_H);

    // Month navigation row
    action_icon(c, ACT_PREV_X, ACT_NAV_Y, ACT_NAV_W, ACT_NAV_H, ICON_CHEVRON_LEFT, "", COL_BTN, 19);
    char mtitle[32];
    snprintf(mtitle, sizeof(mtitle), "%s %u", activity_month_name(month), (unsigned)year);
    ui_font_draw_centered(c, ACT_MONTH_LBL_X + ACT_MONTH_LBL_W / 2, ACT_NAV_Y + 11,
                          mtitle, 19, UI_FONT_BOLD, COL_WHITE, 255, false);
    action_icon(c, ACT_NEXT_X, ACT_NAV_Y, ACT_NAV_W, ACT_NAV_H, ICON_CHEVRON_RIGHT, "", COL_BTN, 19);

    // Animated sliding metric toggle (Time | Calories)
    int mbox_w = ACT_METRIC_KCAL_X + ACT_METRIC_W - ACT_METRIC_TIME_X;
    fill_round_rect(c, ACT_METRIC_TIME_X, ACT_METRIC_Y, mbox_w, ACT_METRIC_H, 10.0f, COL_INSET, 255);
    stroke_round_rect(c, ACT_METRIC_TIME_X, ACT_METRIC_Y, mbox_w, ACT_METRIC_H, 10.0f, 1, COL_WHITE, 26);
    int pill_x = ACT_METRIC_TIME_X + 2 + (int)(mt * (float)(ACT_METRIC_KCAL_X - ACT_METRIC_TIME_X) + 0.5f);
    Rgb pill_col = mix_color(COL_ACTIVE, (Rgb){182, 102, 14}, mt);
    fill_grad_round_rect_v(c, pill_x, ACT_METRIC_Y + 2, ACT_METRIC_W - 4, ACT_METRIC_H - 4, 8.0f,
                           lighten_color(pill_col, 0.12f), darken_color(pill_col, 0.12f), 255);
    draw_ui_icon(c, ICON_CLOCK, (float)(ACT_METRIC_TIME_X + 44), (float)(ACT_METRIC_Y + 19), 15.0f,
                 mix_color(COL_WHITE, COL_MUTED, mt), 245);
    ui_font_draw_centered(c, ACT_METRIC_TIME_X + ACT_METRIC_W / 2 + 10, ACT_METRIC_Y + 10, "Time", 16,
                          UI_FONT_SEMIBOLD, mix_color(COL_WHITE, COL_MUTED, mt), 255, false);
    draw_ui_icon(c, ICON_FLAME, (float)(ACT_METRIC_KCAL_X + 34), (float)(ACT_METRIC_Y + 19), 15.0f,
                 mix_color(COL_MUTED, COL_WHITE, mt), 245);
    ui_font_draw_centered(c, ACT_METRIC_KCAL_X + ACT_METRIC_W / 2 + 10, ACT_METRIC_Y + 10, "Calories", 16,
                          UI_FONT_SEMIBOLD, mix_color(COL_MUTED, COL_WHITE, mt), 255, false);

    // Monthly totals
    char hero[40], sub[80], goal_line[80];
    char hm_buf[24], kc_buf[24];
    format_hm_short(ms->total_sec, hm_buf, sizeof(hm_buf));
    format_kcal_whole(ms->total_kcal_tenths, kc_buf, sizeof(kc_buf));
    if (is_kcal) {
        snprintf(hero, sizeof(hero), "%s", kc_buf);
        snprintf(sub, sizeof(sub), "%s active   /   %u active %s", hm_buf,
                 (unsigned)ms->active_days, ms->active_days == 1u ? "day" : "days");
        snprintf(goal_line, sizeof(goal_line), "Goal %u kcal/day   /   %u %s met",
                 (unsigned)s->daily_kcal_goal, (unsigned)ms->kcal_goal_days,
                 ms->kcal_goal_days == 1u ? "day" : "days");
    } else {
        snprintf(hero, sizeof(hero), "%s", hm_buf);
        snprintf(sub, sizeof(sub), "%s   /   %u active %s", kc_buf,
                 (unsigned)ms->active_days, ms->active_days == 1u ? "day" : "days");
        snprintf(goal_line, sizeof(goal_line), "Goal %um/day   /   %u %s met",
                 (unsigned)s->daily_time_goal_min, (unsigned)ms->time_goal_days,
                 ms->time_goal_days == 1u ? "day" : "days");
    }
    ui_font_draw(c, 76, 266, hero, 34, UI_FONT_BOLD, COL_WHITE, 255, 328, true);
    ui_font_draw(c, 76, 310, sub, 15, UI_FONT_REGULAR, COL_MUTED, 255, 328, false);
    ui_font_draw(c, 76, 336, goal_line, 15, UI_FONT_SEMIBOLD, accent, 255, 328, false);

    // Smooth monthly active-days progress bar
    fill_round_rect(c, 76, 366, 328, 10, 5.0f, COL_INSET, 255);
    uint8_t goal_days = is_kcal ? ms->kcal_goal_days : ms->time_goal_days;
    int fill_w = (int)(clampf(anim->month_bar.value, 0.0f, 1.0f) * 328.0f + 0.5f);
    if (goal_days > 0u && fill_w < 10) fill_w = 10;
    if (fill_w > 328) fill_w = 328;
    if (fill_w > 0) {
        fill_grad_round_rect_v(c, 76, 366, fill_w, 10, 5.0f,
                               lighten_color(bar_col, 0.16f), darken_color(bar_col, 0.08f), 255);
        fill_circle_aa(c, (float)(76 + fill_w - 5), 371.0f, 3.0f, COL_WHITE, 190);
    }
    char bar_lbl[64];
    snprintf(bar_lbl, sizeof(bar_lbl), "%u / %u days hit %s goal",
             (unsigned)goal_days, (unsigned)ms->days_in_month, is_kcal ? "calorie" : "time");
    ui_font_draw(c, 76, 383, bar_lbl, 14, UI_FONT_REGULAR, COL_DIM, 235, 328, false);

    // Selected day quick summary box
    fill_grad_round_rect_v(c, 76, 412, 328, 132, 11.0f, COL_INSET, COL_INSET, 255);
    stroke_round_rect(c, 76, 412, 328, 132, 11.0f, 1, COL_SKY, 100);
    fill_round_rect(c, 82, 422, 4, 24, 2.0f, COL_SKY, 220);
    char dstr[40];
    format_date_long(selected, dstr, sizeof(dstr));
    ui_font_draw(c, 94, 424, dstr, 17, UI_FONT_BOLD, COL_WHITE, 255, 224, false);
    if (activity_date_compare(selected, today) == 0) {
        fill_round_rect(c, 326, 422, 64, 22, 11.0f, COL_SKY, 48);
        stroke_round_rect(c, 326, 422, 64, 22, 11.0f, 1, COL_SKY, 125);
        ui_font_draw_centered(c, 358, 427, "TODAY", 12, UI_FONT_BOLD, COL_SKY, 255, false);
    }
    if (sel_rec->total_sec > 0u || sel_rec->total_kcal_tenths > 0u) {
        char dhm[24], dkc[24], dline[72];
        format_hm_short(sel_rec->total_sec, dhm, sizeof(dhm));
        format_kcal_whole(sel_rec->total_kcal_tenths, dkc, sizeof(dkc));
        snprintf(dline, sizeof(dline), "%s   /   %s", dhm, dkc);
        ui_font_draw(c, 92, 456, dline, 21, UI_FONT_BOLD, accent, 255, 300, true);
        snprintf(dline, sizeof(dline), "%u %s   /   %u manual %s",
                 (unsigned)sel_rec->ride_count, sel_rec->ride_count == 1u ? "ride" : "rides",
                 (unsigned)sel_rec->manual_count, sel_rec->manual_count == 1u ? "log" : "logs");
        ui_font_draw(c, 92, 488, dline, 15, UI_FONT_REGULAR, COL_MUTED, 255, 300, false);
    } else {
        ui_font_draw(c, 92, 460, "No entries yet", 18, UI_FONT_SEMIBOLD, COL_MUTED, 255, 300, false);
        ui_font_draw(c, 92, 488, "Tap day or press A to log", 15, UI_FONT_REGULAR, COL_DIM, 235, 300, false);
    }
    ui_font_draw(c, 92, 518, "A: Open Day Detail   /   ZL: Log Entry", 13, UI_FONT_REGULAR, COL_BLUE_LIGHT, 235, 300, false);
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
                snprintf(r->subtitle, sizeof(r->subtitle), "%s   /   %u avg / %u peak BPM",
                         dt, (unsigned)it->pulse.mean_bpm, (unsigned)it->pulse.peak_bpm);
            } else {
                snprintf(r->subtitle, sizeof(r->subtitle), "%s   /   Recorded ride", dt);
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

static void draw_day_detail_modal(Canvas *c, const UiViewModel *vm, const UiAnimator *anim,
                                  ActivityDate today, ActivityDate selected) {
    const WorkoutState *w = vm->workout;
    const WorkoutSettings *s = &w->settings;
    float mt = anim ? clampf(anim->modal_anim.value, 0.0f, 1.0f) : 1.0f;
    float lift = ease_curve(mt, EASE_OUT_BACK);
    int dy = (int)((1.0f - lift) * 24.0f);

    fill_rect(c, 0, 0, c->w, c->h - 60, COL_BLACK, (uint8_t)(198.0f * mt + 0.5f));
    panel(c, DD_X, DD_Y + dy, DD_W, DD_H, 18, COL_CARD_DARK);
    stroke_round_rect(c, DD_X, DD_Y + dy, DD_W, DD_H, 18.0f, 1, COL_SKY, 125);

    char title[48];
    format_date_long(selected, title, sizeof(title));
    ui_font_draw(c, DD_X + 32, DD_Y + dy + 20, title, 26, UI_FONT_BOLD, COL_WHITE, 255, 560, false);
    bool is_future = vm->now_epoch_sec > 0ULL && activity_date_compare(selected, today) > 0;
    const char *badge = activity_date_compare(selected, today) == 0 ? "TODAY" :
                        (is_future ? "UPCOMING" : (activity_is_weekend(selected) ? "WEEKEND" : "DAY LOG"));
    Rgb bcol = activity_date_compare(selected, today) == 0 ? COL_SKY :
               (is_future ? COL_AMBER : COL_MINT);
    int bw = ui_font_measure(badge, 14, UI_FONT_BOLD, false) + 28;
    fill_round_rect(c, DD_X + DD_W - 32 - bw, DD_Y + dy + 22, bw, 28, 14.0f, bcol, 44);
    stroke_round_rect(c, DD_X + DD_W - 32 - bw, DD_Y + dy + 22, bw, 28, 14.0f, 1, bcol, 130);
    ui_font_draw_centered(c, DD_X + DD_W - 32 - bw / 2, DD_Y + dy + 29, badge, 14, UI_FONT_BOLD, bcol, 255, false);

    ActivityDayRecord rec;
    activity_resolve_day(selected, &w->history, vm->activity,
                         s->daily_time_goal_min, s->daily_kcal_goal, &rec);

    // Combined Time & Calorie Goal Strip
    group_box(c, DD_X + 32, DD_Y + dy + 62, DD_W - 64, 76);
    char hm[24], kc[24], line[72];
    format_hm_short(rec.total_sec, hm, sizeof(hm));
    format_kcal_whole(rec.total_kcal_tenths, kc, sizeof(kc));
    draw_ui_icon(c, ICON_CLOCK, (float)(DD_X + 60), (float)(DD_Y + dy + 85), 16.0f, COL_AQUA, 240);
    snprintf(line, sizeof(line), "Time: %s / %um%s", hm, (unsigned)s->daily_time_goal_min,
             rec.time_goal_met ? "  (Met)" : "");
    ui_font_draw(c, DD_X + 76, DD_Y + dy + 76, line, 17, UI_FONT_BOLD,
                 rec.time_goal_met ? COL_MINT : COL_WHITE, 255, 326, true);
    float tf = s->daily_time_goal_min ? clampf((float)rec.total_sec / ((float)s->daily_time_goal_min * 60.0f), 0.0f, 1.0f) : 0.0f;
    fill_round_rect(c, DD_X + 52, DD_Y + dy + 110, 344, 10, 5.0f, COL_INSET, 255);
    if (tf > 0.0f) {
        int tw = (int)(344.0f * tf + 0.5f);
        fill_grad_round_rect_v(c, DD_X + 52, DD_Y + dy + 110, tw, 10, 5.0f,
                               lighten_color(COL_AQUA, 0.16f), darken_color(COL_AQUA, 0.08f), 255);
    }

    draw_ui_icon(c, ICON_FLAME, (float)(DD_X + 444), (float)(DD_Y + dy + 85), 16.0f, COL_AMBER, 240);
    snprintf(line, sizeof(line), "Calories: %s / %u%s", kc, (unsigned)s->daily_kcal_goal,
             rec.kcal_goal_met ? "  (Met)" : "");
    ui_font_draw(c, DD_X + 460, DD_Y + dy + 76, line, 17, UI_FONT_BOLD,
                 rec.kcal_goal_met ? COL_AMBER : COL_WHITE, 255, 336, true);
    float kf = s->daily_kcal_goal ? clampf((float)rec.total_kcal_tenths / ((float)s->daily_kcal_goal * 10.0f), 0.0f, 1.0f) : 0.0f;
    fill_round_rect(c, DD_X + 436, DD_Y + dy + 110, 344, 10, 5.0f, COL_INSET, 255);
    if (kf > 0.0f) {
        int kw = (int)(344.0f * kf + 0.5f);
        fill_grad_round_rect_v(c, DD_X + 436, DD_Y + dy + 110, kw, 10, 5.0f,
                               lighten_color(COL_AMBER, 0.16f), darken_color(COL_AMBER, 0.08f), 255);
    }

    // Entries list
    DayRowItem rows_data[64];
    unsigned count = collect_day_rows(w, vm->activity, selected, rows_data, 64);
    snprintf(line, sizeof(line), "Logged Entries (%u)", count);
    ui_font_draw(c, DD_X + 32, DD_Y + dy + 150, line, 16, UI_FONT_BOLD, COL_BLUE_LIGHT, 255, 400, false);

    if (count == 0u) {
        group_box(c, DD_X + 32, DD_LIST_Y0 + dy, DD_W - 64, 248);
        ui_font_draw_centered(c, DD_X + DD_W / 2, DD_LIST_Y0 + dy + 90,
                              "No rides or calorie logs for this day", 20, UI_FONT_SEMIBOLD, COL_MUTED, 255, false);
        ui_font_draw_centered(c, DD_X + DD_W / 2, DD_LIST_Y0 + dy + 128,
                              is_future ? "Entries can only be logged for today or past dates."
                                        : "Use + Log Entry or Quick Log below to record activity.",
                              16, UI_FONT_REGULAR, COL_DIM, 235, false);
    } else {
        unsigned first = first_visible(vm->day_detail_scroll, count, UI_DAY_DETAIL_ROWS);
        for (unsigned i = 0; i < UI_DAY_DETAIL_ROWS && first + i < count; ++i) {
            const DayRowItem *r = &rows_data[first + i];
            int ry = DD_LIST_Y0 + dy + (int)i * DD_ROW_DY;
            group_box(c, DD_X + 32, ry, DD_W - 64, DD_ROW_H);
            Rgb pcol = r->is_manual ? COL_SKY : COL_AQUA;
            fill_round_rect(c, DD_X + 46, ry + 15, 58, 26, 13.0f, pcol, 42);
            stroke_round_rect(c, DD_X + 46, ry + 15, 58, 26, 13.0f, 1, pcol, 115);
            ui_font_draw_centered(c, DD_X + 75, ry + 21, r->is_manual ? "LOG" : "RIDE", 13,
                                  UI_FONT_BOLD, pcol, 255, false);
            ui_font_draw(c, DD_X + 118, ry + 8, r->title, 18, UI_FONT_SEMIBOLD, COL_WHITE, 255, 360, false);
            ui_font_draw(c, DD_X + 118, ry + 32, r->subtitle, 14, UI_FONT_REGULAR, COL_MUTED, 255, 380, false);
            int rx_right = r->is_manual ? (DD_EDIT_X - 18) : (DD_X + DD_W - 48);
            int tw1 = ui_font_measure(r->right_top, 18, UI_FONT_BOLD, true);
            int tw2 = ui_font_measure(r->right_sub, 14, UI_FONT_SEMIBOLD, true);
            ui_font_draw(c, rx_right - tw1, ry + 8, r->right_top, 18, UI_FONT_BOLD, COL_MINT, 255, 0, true);
            ui_font_draw(c, rx_right - tw2, ry + 32, r->right_sub, 14, UI_FONT_SEMIBOLD, COL_AMBER, 255, 0, true);
            if (r->is_manual) {
                action(c, DD_EDIT_X, ry + 8, DD_EDIT_W, 40, "Edit", COL_BTN, 15);
                action(c, DD_DEL_X, ry + 8, DD_DEL_W, 40, "Del", (Rgb){109,36,65}, 15);
            }
        }
        scroll_thumb(c, DD_X + DD_W - 22, DD_LIST_Y0 + dy, UI_DAY_DETAIL_ROWS * DD_ROW_DY - 8,
                     count, UI_DAY_DETAIL_ROWS, (float)first);
    }

    // Action row
    char quick_lbl[48];
    snprintf(quick_lbl, sizeof(quick_lbl), "Quick Log %um / %u kcal",
             (unsigned)s->daily_time_goal_min, (unsigned)s->daily_kcal_goal);
    action_icon(c, DD_ADD_X, DD_BTN_Y + dy, DD_ADD_W, DD_BTN_H, ICON_PLUS, "Log Entry",
                is_future ? COL_INSET : COL_ACTIVE, 18);
    action_icon(c, DD_QUICK_X, DD_BTN_Y + dy, DD_QUICK_W, DD_BTN_H, ICON_SPARK, quick_lbl,
                is_future ? COL_INSET : (Rgb){31,84,148}, 16);
    action(c, DD_CLOSE_X, DD_BTN_Y + dy, DD_CLOSE_W, DD_BTN_H, "Close", COL_BTN, 18);
}

static void draw_modal_stepper(Canvas *c, int x, int y, int w, int h, int minus_x, int btn_w,
                               int val_x, int val_w, int plus_x, const char *label,
                               const char *value, bool focused) {
    if (focused) fill_round_rect(c, x, y, w, h, 8.0f, COL_AQUA, 22);
    ui_font_draw(c, x + 10, y + (h - 19) / 2, label, 19, UI_FONT_SEMIBOLD,
                 focused ? COL_MINT : COL_WHITE, 255, minus_x - x - 16, false);
    int box_w = plus_x + btn_w - minus_x;
    fill_grad_round_rect_v(c, minus_x, y, box_w, h, 8.0f, COL_BTN, COL_INSET, 255);
    stroke_round_rect(c, minus_x, y, box_w, h, 8.0f, 1, focused ? COL_MINT : COL_BORDER, 255);
    fill_round_rect(c, minus_x + 2, y + 2, btn_w - 4, h - 4, 6.0f, COL_WHITE, 16);
    fill_round_rect(c, plus_x + 2, y + 2, btn_w - 4, h - 4, 6.0f, COL_WHITE, 16);
    ui_font_draw_centered(c, minus_x + btn_w / 2, y + (h - 24) / 2, "-", 24, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
    ui_font_draw_centered(c, plus_x + btn_w / 2, y + (h - 24) / 2, "+", 24, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
    ui_font_draw_centered(c, val_x + val_w / 2, y + (h - 19) / 2, value, 19, UI_FONT_BOLD, COL_WHITE, 255, true);
    if (focused) focus_ring(c, x, y, w, h, 1.0f);
}

static void draw_manual_entry_modal(Canvas *c, const UiViewModel *vm, const UiAnimator *anim) {
    const WorkoutState *w = vm->workout;
    const WorkoutSettings *s = &w->settings;
    float mt = anim ? clampf(anim->modal_anim.value, 0.0f, 1.0f) : 1.0f;
    float lift = ease_curve(mt, EASE_OUT_BACK);
    int dy = (int)((1.0f - lift) * 24.0f);

    fill_rect(c, 0, 0, c->w, c->h - 60, COL_BLACK, (uint8_t)(206.0f * mt + 0.5f));
    panel(c, ME_X, ME_Y + dy, ME_W, ME_H, 18, COL_CARD_DARK);
    stroke_round_rect(c, ME_X, ME_Y + dy, ME_W, ME_H, 18.0f, 1, COL_MINT, 125);

    const char *title = vm->edit_entry_id ? "Edit Calorie & Time Entry" : "Log Calorie & Time Entry";
    draw_text_centered_shadow(c, ME_X + ME_W / 2, ME_Y + dy + 22, title, 25, UI_FONT_BOLD, COL_WHITE, 255, false, 100);

    char dval[40], dur_val[24], kc_val[24];
    ActivityDate d = activity_date_valid(vm->draft_date) ? vm->draft_date : activity_date_from_epoch(vm->now_epoch_sec);
    format_date_long(d, dval, sizeof(dval));
    snprintf(dur_val, sizeof(dur_val), "%um", (unsigned)vm->draft_duration_min);
    snprintf(kc_val, sizeof(kc_val), "%u kcal", (unsigned)vm->draft_kcal);

    const char *labels[MANUAL_ROWS] = {"Date", "Activity Type", "Duration", "Calories"};
    const char *vals[MANUAL_ROWS] = {dval, activity_mode_label(vm->draft_mode), dur_val, kc_val};
    for (unsigned r = 0; r < MANUAL_ROWS; ++r) {
        int ry = ME_ROW_Y0 + dy + (int)r * ME_ROW_DY;
        draw_modal_stepper(c, ME_ROW_X, ry, ME_ROW_W, ME_ROW_H, ME_MINUS_X, ME_BTN_W,
                           ME_VAL_X, ME_VAL_W, ME_PLUS_X, labels[r], vals[r], vm->modal_focus == r);
    }

    // Quick presets
    static const uint16_t DUR_PRE[3] = {30, 45, 60};
    static const char *const DUR_LBL[3] = {"30m", "45m", "60m"};
    for (int i = 0; i < 3; ++i) {
        bool active = vm->draft_duration_min == DUR_PRE[i];
        action(c, ME_ROW_X + i * 96, ME_PRE_Y + dy, ME_DUR_W, ME_PRE_H, DUR_LBL[i],
               active ? COL_ACTIVE : COL_BTN, 16);
    }
    static const uint16_t KCAL_PRE[3] = {150, 300, 450};
    static const char *const KCAL_LBL[3] = {"150 kcal", "300 kcal", "450 kcal"};
    for (int i = 0; i < 3; ++i) {
        bool active = vm->draft_kcal == KCAL_PRE[i];
        action(c, 602 + i * 126, ME_PRE_Y + dy, ME_KCAL_W, ME_PRE_H, KCAL_LBL[i],
               active ? (Rgb){178, 100, 14} : COL_BTN, 16);
    }

    // Live day preview or inline error
    if (vm->modal_error[0]) {
        fill_grad_round_rect_v(c, ME_ROW_X, 442 + dy, ME_ROW_W, 84, 10.0f, (Rgb){86, 26, 28}, (Rgb){58, 18, 20}, 255);
        stroke_round_rect(c, ME_ROW_X, 442 + dy, ME_ROW_W, 84, 10.0f, 1, COL_RED, 220);
        ui_font_draw_centered(c, ME_X + ME_W / 2, 474 + dy, vm->modal_error, 18, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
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
        char hm[24], kc[24], l1[84], l2[128];
        format_hm_short(new_sec, hm, sizeof(hm));
        format_kcal_whole(new_kcal, kc, sizeof(kc));
        snprintf(l1, sizeof(l1), "Entry: %um   /   %u kcal  (%s)",
                 (unsigned)vm->draft_duration_min, (unsigned)vm->draft_kcal, activity_mode_label(vm->draft_mode));
        snprintf(l2, sizeof(l2), "Day total after save: %s / %um   /   %s / %u kcal",
                 hm, (unsigned)s->daily_time_goal_min, kc, (unsigned)s->daily_kcal_goal);
        fill_grad_round_rect_v(c, ME_ROW_X, 442 + dy, ME_ROW_W, 84, 10.0f, (Rgb){19, 57, 72}, (Rgb){17, 36, 57}, 255);
        stroke_round_rect(c, ME_ROW_X, 442 + dy, ME_ROW_W, 84, 10.0f, 1, COL_MINT, 105);
        ui_font_draw_centered(c, ME_X + ME_W / 2, 458 + dy, l1, 18, UI_FONT_BOLD, COL_WHITE, 255, false);
        ui_font_draw_centered(c, ME_X + ME_W / 2, 488 + dy, l2, 16, UI_FONT_REGULAR, (Rgb){222, 242, 226}, 255, false);
    }

    action(c, ME_CANCEL_X, ME_BTN_Y + dy, ME_CANCEL_W, ME_BTN_H, "Cancel", COL_BTN, 19);
    action_icon(c, ME_SAVE_X, ME_BTN_Y + dy, ME_SAVE_W, ME_BTN_H, ICON_CHECK, "Save Entry", COL_ACTIVE, 19);
}

static void draw_goals_modal(Canvas *c, const UiViewModel *vm, const UiAnimator *anim) {
    float mt = anim ? clampf(anim->modal_anim.value, 0.0f, 1.0f) : 1.0f;
    float lift = ease_curve(mt, EASE_OUT_BACK);
    int dy = (int)((1.0f - lift) * 24.0f);

    fill_rect(c, 0, 0, c->w, c->h - 60, COL_BLACK, (uint8_t)(206.0f * mt + 0.5f));
    panel(c, GL_X, GL_Y + dy, GL_W, GL_H, 18, COL_CARD_DARK);
    stroke_round_rect(c, GL_X, GL_Y + dy, GL_W, GL_H, 18.0f, 1, COL_AMBER, 135);
    draw_text_centered_shadow(c, GL_X + GL_W / 2, GL_Y + dy + 24, "Daily Activity Goals", 25, UI_FONT_BOLD, COL_WHITE, 255, false, 100);
    ui_font_draw_centered(c, GL_X + GL_W / 2, GL_Y + dy + 60,
                          "Sets 100% target for heatmap intensity & daily progress bars",
                          16, UI_FONT_REGULAR, COL_MUTED, 255, false);

    char tval[24], kval[24];
    snprintf(tval, sizeof(tval), "%u min", (unsigned)vm->draft_time_goal_min);
    snprintf(kval, sizeof(kval), "%u kcal", (unsigned)vm->draft_kcal_goal);
    draw_modal_stepper(c, GL_ROW_X, GL_ROW_Y0 + dy, GL_ROW_W, GL_ROW_H, GL_MINUS_X, GL_BTN_W,
                       GL_VAL_X, GL_VAL_W, GL_PLUS_X, "Daily Time Goal", tval, vm->modal_focus == GOALS_ROW_TIME);
    draw_modal_stepper(c, GL_ROW_X, GL_ROW_Y0 + dy + GL_ROW_DY, GL_ROW_W, GL_ROW_H, GL_MINUS_X, GL_BTN_W,
                       GL_VAL_X, GL_VAL_W, GL_PLUS_X, "Daily Calorie Goal", kval, vm->modal_focus == GOALS_ROW_KCAL);

    action(c, GL_CANCEL_X, GL_BTN_Y + dy, GL_CANCEL_W, GL_BTN_H, "Cancel", COL_BTN, 19);
    action_icon(c, GL_SAVE_X, GL_BTN_Y + dy, GL_SAVE_W, GL_BTN_H, ICON_CHECK, "Save Goals", COL_ACTIVE, 19);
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

    // Smooth 3-way sliding tab switcher: Rides | Month | 16 weeks
    fill_round_rect(c, HTAB_BG_X, HTAB_BG_Y, HTAB_BG_W, HTAB_BG_H, 10.0f, COL_INSET, 255);
    stroke_round_rect(c, HTAB_BG_X, HTAB_BG_Y, HTAB_BG_W, HTAB_BG_H, 10.0f, 1, COL_WHITE, 28);
    float hpos = clampf(anim->hist_tab.value, 0.0f, 2.0f);
    float pill_fx = hpos <= 1.0f
        ? ((float)HTAB_LIST_X + hpos * (float)(HTAB_MONTH_X - HTAB_LIST_X))
        : ((float)HTAB_MONTH_X + (hpos - 1.0f) * (float)(HTAB_GH_X - HTAB_MONTH_X));
    fill_grad_round_rect_v(c, (int)(pill_fx + 0.5f), HTAB_Y, HTAB_W, HTAB_H, 7.0f,
                           lighten_color(COL_ACTIVE, 0.14f), darken_color(COL_ACTIVE, 0.12f), 255);
    const int tab_x[3] = {HTAB_LIST_X, HTAB_MONTH_X, HTAB_GH_X};
    const char *tab_lbl[3] = {"Rides", "Month", "16 weeks"};
    for (int i = 0; i < 3; ++i) {
        float dist = absf(hpos - (float)i);
        float act = clampf(1.0f - dist, 0.0f, 1.0f);
        ui_font_draw_centered(c, tab_x[i] + HTAB_W / 2, HTAB_Y + 9, tab_lbl[i], 15,
                              UI_FONT_BOLD, mix_color(COL_MUTED, COL_WHITE, act), 255, false);
    }

    char label[144];
    if (vm->history_view == HIST_VIEW_LIST) {
        uint32_t rides, minutes;
        workout_weekly_stats(&w->history, vm->now_epoch_sec, &rides, &minutes);
        const LifetimeStats *lt = &w->history.lifetime;
        unsigned all_min = (unsigned)((lt->total_active_sec + 30ULL) / 60ULL);
        if (lt->total_rides > 0u) {
            snprintf(label, sizeof(label), "All-time: %u %s (%u min)   /   Last 7d: %u %s, %u min",
                     (unsigned)lt->total_rides, lt->total_rides == 1 ? "ride" : "rides", all_min,
                     (unsigned)rides, rides == 1 ? "ride" : "rides", (unsigned)minutes);
        } else {
            snprintf(label, sizeof(label), "%u saved   /   %u %s and %u active min in the last 7 days",
                     (unsigned)w->history.count, (unsigned)rides, rides == 1 ? "ride" : "rides", (unsigned)minutes);
        }
        ui_font_draw(c, 60, 108, label, 15, UI_FONT_REGULAR, COL_BLUE_LIGHT, 255, 790, false);
        if (!w->history.count) {
            draw_bike(c,640,240,0.85f,COL_AQUA,COL_WHITE);
            ui_font_draw_centered(c, 640, 291, "Your ride history starts here", 26, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);
            ui_font_draw_centered(c, 640, 339, "Finish a ride to see it here. Use Log Entry for activities you tracked elsewhere.",
                                  18, UI_FONT_REGULAR, COL_MUTED, 255, false);
        } else {
            Canvas rows = list_surface(c, SUB_LIST_Y0, SUB_VISIBLE * SUB_ROW_DY - 8);
            unsigned first = (unsigned)offset;
            for (unsigned i = first; i < w->history.count && i <= first + SUB_VISIBLE && rows.fb; ++i) {
                const RideHistoryItem *it = &w->history.items[i];
                int ry = (int)(i * SUB_ROW_DY) - (int)(offset * (float)SUB_ROW_DY + 0.5f);
                if (ry >= rows.h) break;
                group_box(&rows, 60, ry, SUB_W - 48, SUB_ROW_H);
                Rgb mcol = it->mode == WORKOUT_MODE_INTERVALS ? COL_RED : COL_AQUA;
                fill_round_rect(&rows, 67, ry + 11, 4, SUB_ROW_H - 22, 2.0f, mcol, 235);
                snprintf(label, sizeof(label), "%s%s", it->mode == WORKOUT_MODE_INTERVALS ? "Intervals" : "Zone 2 Steady",
                         it->completed_naturally ? "" : " (Ended Early)");
                ui_font_draw(&rows, 84, ry + 9, label, 19, UI_FONT_SEMIBOLD, COL_WHITE, 255, 320, false);
                char date[32];
                format_epoch_short(it->timestamp_sec, date, sizeof(date));
                if (it->quests_completed)
                    snprintf(label, sizeof(label), "%s  /  %u %s", date, (unsigned)it->quests_completed,
                             it->quests_completed == 1 ? "side-quest" : "side-quests");
                else snprintf(label, sizeof(label), "%s", date);
                ui_font_draw(&rows, 84, ry + 35, label, 15, UI_FONT_REGULAR, COL_MUTED, 255, 330, false);
                const FitJournal *book=vm->fit ? &vm->fit->book : NULL;
                unsigned number=book && book->imported>i ? book->imported-i : 0;
                unsigned pos=number%WORKOUT_MAX_HISTORY;
                bool feedback=number && book->feedback[pos].number==number &&
                    (book->feedback[pos].checks || book->feedback[pos].mood);
                if(feedback) {
                    char a[22]="",b[22]="";
                    unsigned n=book->feedback[pos].checks;
                    if(n) snprintf(a,sizeof(a),"Last effort %u/5",book->feedback[pos].effort[n-1].value);
                    if(book->feedback[pos].mood) snprintf(b,sizeof(b),"Mood %u/5",book->feedback[pos].mood);
                    snprintf(label,sizeof(label),"%s    %s",a,b);
                    ui_font_draw(&rows,425,ry+(it->pulse.readings ? 35 : 22),label,15,UI_FONT_SEMIBOLD,COL_MINT,255,620,false);
                }
                if (it->pulse.readings) {
                    char summary[140];
                    format_pulse_summary(&it->pulse, summary, sizeof(summary));
                    ui_font_draw(&rows, 425, ry + (feedback ? 9 : 22), summary, 15, UI_FONT_REGULAR, COL_BLUE_LIGHT, 255, 625, false);
                }
                char duration[24];
                workout_format_duration(it->active_sec, false, duration, sizeof(duration));
                int width = ui_font_measure(duration, 24, UI_FONT_BOLD, true);
                ui_font_draw(&rows, 1197 - width, ry + 18, duration, 24, UI_FONT_BOLD, COL_MINT, 255, 0, true);
            }
            scroll_thumb(c, 1228, SUB_LIST_Y0, rows.h, w->history.count, SUB_VISIBLE, offset);
            action(c, SUB_CLEAR_X, SUB_BTN_Y, SUB_CLEAR_W, SUB_BTN_H,
                   w->clear_history_pending ? "Press Again to Clear" : "Clear History",
                   w->clear_history_pending ? COL_DANGER : (Rgb){109,36,65}, 19);
        }
        action_icon(c, HIST_LOG_X, SUB_BTN_Y, HIST_LOG_W, SUB_BTN_H, ICON_PLUS, "Log Entry", (Rgb){31,84,148}, 18);
        action(c, HIST_GOALS_X, SUB_BTN_Y, HIST_GOALS_W, SUB_BTN_H, "Goals", COL_BTN, 18);
        action_icon(c, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H, ICON_CHEVRON_LEFT, "Back", COL_ACTIVE, 18);
    } else {
        snprintf(label, sizeof(label), "Daily calorie & time tracker   /   Combines recorded rides + manual logs");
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

        draw_activity_left_card(c, vm, anim, year, month, today, selected, &ms, &sel_rec);
        draw_activity_grid(c, &HIST_GRID_LAYOUT, vm, anim, year, month, today, selected, grid, grid_start);

        action_icon(c, ACT_BTN_LOG_X, SUB_BTN_Y, ACT_BTN_LOG_W, SUB_BTN_H, ICON_PLUS, "Log Entry", (Rgb){31,84,148}, 17);
        action_icon(c, ACT_BTN_DAY_X, SUB_BTN_Y, ACT_BTN_DAY_W, SUB_BTN_H, ICON_CALENDAR, "Day Details", COL_BTN, 17);
        action(c, ACT_BTN_GOALS_X, SUB_BTN_Y, ACT_BTN_GOALS_W, SUB_BTN_H, "Goals", COL_BTN, 17);
        action_icon(c, ACT_BTN_TOGGLE_X, SUB_BTN_Y, ACT_BTN_TOGGLE_W, SUB_BTN_H,
                    vm->history_view == HIST_VIEW_GITHUB ? ICON_CALENDAR : ICON_GRID,
                    vm->history_view == HIST_VIEW_GITHUB ? "Month View" : "16-week view", COL_BTN, 17);
        action_icon(c, SUB_BACK_X, SUB_BTN_Y, SUB_BACK_W, SUB_BTN_H, ICON_CHEVRON_LEFT, "Back", COL_ACTIVE, 18);
    }

    if (vm->hist_modal == HIST_MODAL_DAY_DETAIL) {
        draw_day_detail_modal(c, vm, anim, today, selected);
    } else if (vm->hist_modal == HIST_MODAL_MANUAL_ENTRY) {
        draw_manual_entry_modal(c, vm, anim);
    } else if (vm->hist_modal == HIST_MODAL_GOALS) {
        draw_goals_modal(c, vm, anim);
    }
}

static Rgb segment_color(PhaseType type) {
    switch (type) {
    case PHASE_WARMUP: return COL_SKY;
    case PHASE_ZONE2:
    case PHASE_SLOW: return COL_AQUA;
    case PHASE_FAST: return COL_RED;
    case PHASE_COOLDOWN: return COL_TEAL;
    default: return COL_AQUA;
    }
}

static void draw_progress_track(Canvas *c, const WorkoutState *w, float progress) {
    enum { H = 12 };
    fill_rect(c, 0, 0, c->w, H, COL_BLACK, 130);
    if (!w->phase_count || !w->total_planned_ms) return;
    int gap = w->phase_count > 28 ? 0 : 2;
    int usable = c->w - gap * (w->phase_count - 1);
    if (usable <= 0) return;
    uint64_t elapsed = 0;
    int start = 0;
    float tip_x = -1.0f;
    Rgb tip_col = COL_AQUA;
    for (unsigned i = 0; i < w->phase_count; ++i) {
        elapsed += w->phases[i].duration_ms;
        int end = (int)(elapsed * (unsigned)usable / w->total_planned_ms) + gap * (int)i;
        float edge = clampf(progress * (float)usable + (float)(gap * (int)i), (float)start, (float)end);
        fill_rect(c, start, 0, end - start, H, segment_color(w->phases[i].type), 108);
        if (edge > (float)start) {
            Rgb col = segment_color(w->phases[i].type);
            Rgb hi = lighten_color(col, 0.24f);
            for (int y = 0; y < H; ++y) {
                Rgb rc = y < 4 ? mix_color(hi, col, (float)y / 4.0f) : col;
                span_aa(c, y, (float)start, edge, rc, 255);
            }
            tip_x = edge;
            tip_col = col;
        }
        start = end + gap;
    }
    if (tip_x > 2.0f && tip_x < (float)(c->w - 2)) {
        fill_circle_aa(c, tip_x, 6.0f, 8.0f, tip_col, 95);
        fill_circle_aa(c, tip_x, 6.0f, 4.5f, COL_WHITE, 240);
    }
}

typedef struct {
    UiHit hit;
    UiIconKind icon;
    const char *label;
    int x, width;
} RideControl;

static unsigned ride_controls(const WorkoutState *w, RideControl controls[5]) {
    unsigned n = 0;
    controls[n++] = (RideControl){UI_HIT_TRACKER_PAUSE, w->is_paused ? ICON_PLAY : ICON_PAUSE,
                                  w->is_paused ? "Resume" : "Pause", 0, 0};
    const char *skip_label = w->skip_confirm_pending
        ? (w->phase_index + 1 >= w->phase_count ? "Confirm Finish" : "Confirm Skip")
        : (w->phase_index + 1 >= w->phase_count ? "Finish Phase" : "Skip Phase");
    controls[n++] = (RideControl){UI_HIT_TRACKER_SKIP, ICON_SKIP, skip_label, 0, 0};
    if (workout_can_manual_trigger_event(w))
        controls[n++] = (RideControl){UI_HIT_TRACKER_EVENT, ICON_SPARK, "Side-Quest", 0, 0};
    UiIconKind spk = !w->settings.sound_enabled ? ICON_SPEAKER_OFF :
                     (w->settings.sound_volume == SOUND_VOL_LOW ? ICON_SPEAKER_LOW :
                      (w->settings.sound_volume == SOUND_VOL_MED ? ICON_SPEAKER_MED : ICON_SPEAKER_HIGH));
    controls[n++] = (RideControl){UI_HIT_TRACKER_MUTE, spk,
                                  w->settings.sound_enabled ? "Sound On" : "Sound Off", 0, 0};
    controls[n++] = (RideControl){UI_HIT_TRACKER_END, ICON_STOP,
                                  w->end_confirm_pending ? "Confirm End" : "End Ride", 0, 0};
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

    // Frosted left BPM / Live Waveform telemetry card
    fill_round_rect(c, 36, 62, 368, 114, 14.0f, COL_BLACK, 82);
    stroke_round_rect(c, 36, 62, 368, 114, 14.0f, 1, COL_WHITE, 42);

    char bpm[40] = "-- BPM", kcal[48] = "-- kcal", detail[72] = "Waiting for a reading";
    if (fresh) snprintf(bpm, sizeof(bpm), "%u BPM", (unsigned)p->bpm);
    else if (p->readings) snprintf(bpm, sizeof(bpm), "Stale reading");
    if (p->assumed) {
        snprintf(detail, sizeof(detail), "Assumed HR (sensor off)");
    } else if (p->readings) {
        PulseSummary ps = pulse_summary(p);
        snprintf(detail, sizeof(detail), "%u avg   /   %u peak BPM",
                 (unsigned)ps.mean_bpm, (unsigned)ps.peak_bpm);
    }
    if (text_a > 2) {
        float beat = fresh ? (0.5f + 0.5f * sin_rad_ui((float)(vm->now_ms % 900ULL) * (TWO_PI_UI / 900.0f))) : 0.0f;
        int bw = ui_font_measure(bpm, 31, UI_FONT_BOLD, true);
        draw_heart_icon(c, 220.0f - (float)bw * 0.5f - 10.0f, 90.0f, 15.0f + 2.2f * beat,
                        fresh ? COL_RED : COL_MUTED, text_a);
        draw_text_centered_shadow(c, 220 + 10, 74, bpm, 31, UI_FONT_BOLD, COL_WHITE, text_a, true, 90);
        ui_font_draw_centered(c, 220, 113, detail, 16, UI_FONT_SEMIBOLD, COL_WHITE,
                              scale_alpha(205, text_a), false);
        HeartZoneRange z2;
        if (heart_zone2_range(&w->settings.profile, &z2)) {
            char ztext[44];
            Rgb zcol = COL_MUTED;
            if (fresh) {
                HeartZone zone = heart_zone2_classify(&w->settings.profile, p->bpm);
                snprintf(ztext, sizeof(ztext), "%s (%u-%u)", heart_zone2_label(zone),
                         (unsigned)z2.low_bpm, (unsigned)z2.high_bpm);
                if (zone == HR_ZONE_TARGET) zcol = COL_MINT;
                else if (zone == HR_ZONE_BELOW) zcol = COL_SKY;
                else if (zone == HR_ZONE_ABOVE) zcol = COL_AMBER;
            } else {
                snprintf(ztext, sizeof(ztext), "Zone 2: %u-%u BPM",
                         (unsigned)z2.low_bpm, (unsigned)z2.high_bpm);
            }
            int zw = ui_font_measure(ztext, 14, UI_FONT_BOLD, false) + 22;
            fill_round_rect(c, 220 - zw / 2, 139, zw, 26, 13.0f, zcol, scale_alpha(38, text_a));
            stroke_round_rect(c, 220 - zw / 2, 139, zw, 26, 13.0f, 1, zcol, scale_alpha(120, text_a));
            ui_font_draw_centered(c, 220, 145, ztext, 14, UI_FONT_BOLD, zcol, text_a, false);
        }
    }
    if (wave_a > 2) {
        const HeartReading *hr = cam ? &cam->reading : NULL;
        draw_pulse_wave(c, 46, 68, 348, 80, hr, cam, wave_a, wave_a);
        char last[72] = "Live IR signal";
        if (p->readings && w->total_active_ms >= p->accepted_ms) {
            unsigned ago = (unsigned)((w->total_active_ms - p->accepted_ms) / 1000);
            snprintf(last,sizeof(last),"Last check   %u BPM   /   %us ago", (unsigned)p->bpm,ago);
        }
        ui_font_draw_centered(c,220,153,last,16,UI_FONT_SEMIBOLD,COL_MUTED,wave_a,false);
    }

    // Frosted right Calories telemetry card
    fill_round_rect(c, 876, 62, 368, 114, 14.0f, COL_BLACK, 82);
    stroke_round_rect(c, 876, 62, 368, 114, 14.0f, 1, COL_WHITE, 42);
    if (p->covered_ms) snprintf(kcal, sizeof(kcal), "%.1f kcal", p->kcal);
    const char *rate = p->readings ? "Estimate paused" : "Waiting for pulse";
    if (!calories_ready(&w->settings.profile)) rate = "Complete profile for kcal";
    else if (fresh && p->kcal_per_min > 0 && !w->is_paused) {
        snprintf(detail, sizeof(detail), "Est. %.1f kcal/min", p->kcal_per_min);
        rate = detail;
    }
    int kw = ui_font_measure(kcal, 31, UI_FONT_BOLD, true);
    draw_flame_icon(c, 1060.0f - (float)kw * 0.5f - 10.0f, 90.0f, 18.0f, COL_AMBER, 245);
    draw_text_centered_shadow(c, 1060 + 10, 74, kcal, 31, UI_FONT_BOLD, COL_WHITE, 255, true, 90);
    int rw = ui_font_measure(rate, 15, UI_FONT_SEMIBOLD, false) + 24;
    fill_round_rect(c, 1060 - rw / 2, 122, rw, 28, 14.0f, COL_AMBER, 34);
    stroke_round_rect(c, 1060 - rw / 2, 122, rw, 28, 14.0f, 1, COL_AMBER, 105);
    ui_font_draw_centered(c, 1060, 129, rate, 15, UI_FONT_SEMIBOLD, lighten_color(COL_AMBER, 0.25f), 255, false);

    if (w->is_paused || !cam || !w->settings.profile.enabled) return;
    bool reading = cam->running;
    char line[164];
    if (reading) {
        snprintf(line,sizeof(line),"Ride timer running     /     ZL or tap here to skip this check");
    } else {
        unsigned next = p->next_ms > w->total_active_ms ? (unsigned)((p->next_ms - w->total_active_ms + 999) / 1000) : 0;
        const char *status = heart_message(cam->reading.status);
        if (cam->reading.status == HR_OK) status = fresh ? "Pulse recorded" : "Reading expired";
        snprintf(line,sizeof(line),"%s   /   Next check in %us   /   Check now (ZL)",status,next);
    }
    fill_round_rect(c, 60, HEART_BAR_Y, 1160, HEART_BAR_H, 14.0f, reading ? COL_HEADER : COL_BLACK, reading ? 232 : 95);
    stroke_round_rect(c, 60, HEART_BAR_Y, 1160, HEART_BAR_H, 14.0f, 1, reading ? COL_SKY : COL_WHITE, reading ? 140 : 40);
    if (reading) {
        // Live horizontal scanning shimmer across the bottom IR prompt bar.
        float phase = (float)(vm->now_ms % 1600ULL) / 1600.0f;
        int sx = 74 + (int)(phase * 940.0f);
        fill_grad_rect_h(c, sx, HEART_BAR_Y + HEART_BAR_H - 4, 180, 3, COL_HEADER, COL_SKY, 210);
    }
    ui_font_draw_centered(c, 640, HEART_BAR_Y + 18, line, 18, UI_FONT_SEMIBOLD,
                          reading ? COL_SKY : COL_WHITE, 255, false);
}

static void draw_tracker_screen(Canvas *c, const UiViewModel *vm, const UiAnimator *anim) {
    const WorkoutState *w = vm->workout;
    const WorkoutPhase *phase = workout_current_phase(w);
    Rgb ph_col = w->is_paused ? COL_AMBER : (phase ? segment_color(phase->type) : COL_AQUA);
    draw_progress_track(c, w, anim->progress.value);

    // Top-left utility pills: Screen Off + animated Undo Skip countdown pill
    fill_round_rect(c, TRK_SCROFF_X, TRK_SCROFF_Y, TRK_SCROFF_W, TRK_SCROFF_H, 18.0f, COL_BLACK, 96);
    stroke_round_rect(c, TRK_SCROFF_X, TRK_SCROFF_Y, TRK_SCROFF_W, TRK_SCROFF_H, 18.0f, 1, COL_WHITE, 55);
    draw_moon_icon(c, (float)(TRK_SCROFF_X + 20), (float)(TRK_SCROFF_Y + 18), 7.5f, COL_BLUE_LIGHT, 240);
    ui_font_draw(c, TRK_SCROFF_X + 34, TRK_SCROFF_Y + 10, "Screen Off", 16, UI_FONT_SEMIBOLD, COL_WHITE, 240, 0, false);

    if (w->can_undo_skip) {
        fill_round_rect(c, TRK_UNDO_X, TRK_UNDO_Y, TRK_UNDO_W, TRK_UNDO_H, 18.0f, COL_HEADER, 224);
        stroke_round_rect(c, TRK_UNDO_X, TRK_UNDO_Y, TRK_UNDO_W, TRK_UNDO_H, 18.0f, 1, COL_AMBER, 210);
        uint64_t left_ms = w->undo_skip_until_ms > vm->now_ms ? (w->undo_skip_until_ms - vm->now_ms) : 0ULL;
        float ufrac = clampf((float)left_ms / (float)WORKOUT_UNDO_SKIP_MS, 0.0f, 1.0f);
        int uw = (int)((float)(TRK_UNDO_W - 28) * ufrac + 0.5f);
        if (uw > 0) fill_round_rect(c, TRK_UNDO_X + 14, TRK_UNDO_Y + TRK_UNDO_H - 5, uw, 3, 1.5f, COL_AMBER, 235);
        ui_font_draw_centered(c, TRK_UNDO_X + TRK_UNDO_W / 2, TRK_UNDO_Y + 9,
                              "Undo Skip (-)", 15, UI_FONT_BOLD, COL_AMBER, 255, false);
    }
    draw_battery(c, c->w - 32, 30, vm);
    if (w->settings.profile.enabled || w->pulse.assumed) draw_ride_pulse(c, vm, anim);

    // Upper clock summary
    char text[160], rem_str[24];
    ui_font_draw_centered(c, 640, 32, "TOTAL ACTIVE TIME", 16, UI_FONT_BOLD, COL_WHITE, 195, false);
    workout_format_duration(w->total_active_ms / 1000, true, text, sizeof(text));
    draw_text_centered_shadow(c, 640, 56, text, 56, UI_FONT_BOLD, COL_WHITE, 255, true, 120);
    workout_format_duration((workout_remaining_ms(w) + 999ULL) / 1000ULL, false, rem_str, sizeof(rem_str));
    time_t eta=(time_t)(vm->now_epoch_sec+(workout_remaining_ms(w)+999)/1000);
    const struct tm *clock=localtime(&eta);
    if(clock && !w->is_paused && !w->is_event_active)
        snprintf(text,sizeof(text),"Ride left  %s    /    Finish ~%02d:%02d",rem_str,clock->tm_hour,clock->tm_min);
    else snprintf(text,sizeof(text),"Ride left  %s",rem_str);
    int rl_w = ui_font_measure(text, 15, UI_FONT_SEMIBOLD, true) + 26;
    fill_round_rect(c, 640 - rl_w / 2, 118, rl_w, 25, 12.5f, COL_BLACK, 72);
    ui_font_draw_centered(c, 640, 123, text, 15, UI_FONT_SEMIBOLD, COL_WHITE, 225, true);

    // Flanking symmetric tachometer progress arcs around the giant countdown
    float phase_frac = 0.0f;
    if (phase && phase->duration_ms > 0ULL) {
        uint64_t rem = w->phase_remaining_ms < phase->duration_ms ? w->phase_remaining_ms : phase->duration_ms;
        phase_frac = clampf((float)(phase->duration_ms - rem) / (float)phase->duration_ms, 0.0f, 1.0f);
    }
    bool urgent = !w->is_paused && w->phase_remaining_ms > 0ULL && w->phase_remaining_ms <= 5000ULL;
    float urg_pulse = urgent ? (0.5f + 0.5f * sin_rad_ui((float)(vm->now_ms % 1000ULL) * (TWO_PI_UI / 1000.0f))) : 0.0f;
    Rgb arc_col = urgent ? mix_color(ph_col, COL_AMBER, 0.45f + 0.45f * urg_pulse) : lighten_color(ph_col, 0.15f);
    // Two banks of twelve marks fill upwards as the phase advances.
    for (int i = 0; i < 12; ++i) {
        float angle = (i-5.5f) * 0.061f;
        float dx = cos_rad_ui(angle), dy = sin_rad_ui(angle);
        float lit = clampf(phase_frac*12-i, 0, 1);
        for (int side = -1; side <= 1; side += 2) {
            float u = 640 + side * dx * 271;
            float v = 281 - dy * 271;
            draw_line_aa(c,u,v,u+side*dx*13,v-dy*13,3.2f,
                         mix_color(COL_WHITE,arc_col,lit), (uint8_t)(58+197*lit));
        }
    }

    // Phase Badge Pill with pop-in animation and breathing paused dot
    float pop = anim ? anim->phase_pop.value : 1.0f;
    int pop_dy = (int)((1.0f - pop) * 10.0f);
    const char *label = phase ? workout_phase_label(phase->type) : "Complete";
    snprintf(text, sizeof(text), "%s%s", label, w->is_paused ? "   /   PAUSED" : "");
    for (char *p = text; *p; ++p)
        if (*p >= 'a' && *p <= 'z') *p -= 'a' - 'A';
    int p_bw = ui_font_measure(text, 20, UI_FONT_BOLD, false) + 46;
    int p_by = 151 + pop_dy;
    fill_round_rect(c, 640 - p_bw / 2, p_by, p_bw, 34, 17.0f, COL_BLACK, 92);
    stroke_round_rect(c, 640 - p_bw / 2, p_by, p_bw, 34, 17.0f, 1, ph_col, 175);
    float dot_a = w->is_paused
        ? (0.45f + 0.55f * (0.5f + 0.5f * sin_rad_ui((float)(vm->now_ms % 1400ULL) * (TWO_PI_UI / 1400.0f))))
        : 1.0f;
    fill_circle_aa(c, (float)(640 - p_bw / 2 + 18), (float)(p_by + 17), 5.0f, ph_col,
                   (uint8_t)(dot_a * 255.0f + 0.5f));
    ui_font_draw_centered(c, 640 + 6, p_by + 8, text, 20, UI_FONT_BOLD, COL_WHITE, 245, false);

    // Giant Hero Phase Countdown with subtle drop shadow + final-5s warm glow
    workout_format_duration((w->phase_remaining_ms + 999) / 1000, false, text, sizeof(text));
    int px = strlen(text) <= 5 ? 164 : 102;
    for (; px > 70 && ui_font_measure(text, px, UI_FONT_BOLD, true) > 494; px -= 2) {}
    Rgb num_col = urgent ? mix_color(COL_WHITE, lighten_color(COL_AMBER, 0.45f), urg_pulse * 0.65f) : COL_WHITE;
    draw_text_centered_shadow(c, 640, 286 - px / 2, text, px, UI_FONT_BOLD, num_col, 255, true, 135);

    // Sleek phase-remaining bar right below hero digits
    fill_round_rect(c, 460, 364, 360, 7, 3.5f, COL_BLACK, 95);
    int pfill = (int)(360.0f * phase_frac + 0.5f);
    if (pfill > 4) {
        fill_grad_round_rect_v(c, 460, 364, pfill, 7, 3.5f, lighten_color(arc_col, 0.2f), arc_col, 245);
        fill_circle_aa(c, (float)(460 + pfill - 3), 367.5f, 3.5f, COL_WHITE, 215);
    }

    if (!show_pulse_guide(c, vm)) {
        // Coaching Cue Pill
        const char *cue = w->is_paused ? "Press A or tap Resume to continue" :
                          phase ? workout_phase_cue(phase->type) : "";
        if(vm->fit && phase && phase->type==PHASE_COOLDOWN && !w->is_paused && !w->can_undo_skip) {
            const char *steps[]={"Ease your pace","Relax your grip","Settle into a rhythm"};
            unsigned step=(unsigned)((phase->duration_ms-w->phase_remaining_ms)*3/phase->duration_ms);
            snprintf(text,sizeof(text),"%s     /     Left for next cue",steps[(step+vm->fit->session.cool_step)%3]);
            cue=text;
        }
        int cue_w = ui_font_measure(cue, 19, UI_FONT_SEMIBOLD, false) + 56;
        if (cue_w > 1120) cue_w = 1120;
        fill_round_rect(c, 640 - cue_w / 2, 384, cue_w, 48, 24.0f, COL_BLACK, 96);
        stroke_round_rect(c, 640 - cue_w / 2, 384, cue_w, 48, 24.0f, 1, COL_WHITE, 56);
        fill_circle_aa(c, (float)(640 - cue_w / 2 + 18), 408.0f, 4.5f, ph_col, 240);
        ui_font_draw_centered(c, 640 + 6, 399, cue, 19, UI_FONT_SEMIBOLD, COL_WHITE, 255, false);

        // Structured stage / next-up / quests metadata pills
        char pills[3][48];
        unsigned npills = 0;
        if (phase && w->settings.mode == WORKOUT_MODE_INTERVALS && workout_is_main_phase(phase->type))
            snprintf(pills[npills++], 48, "Set %u / %u", (unsigned)phase->set_num, (unsigned)w->total_sets);
        else snprintf(pills[npills++], 48, "Stage %u / %u", (unsigned)w->phase_index + 1, (unsigned)w->phase_count);
        if (w->phase_index + 1 < w->phase_count)
            snprintf(pills[npills++], 48, "Next: %s", workout_phase_label(w->phases[w->phase_index + 1].type));
        if (w->session_events_enabled)
            snprintf(pills[npills++], 48, "%u %s done", (unsigned)w->completed_event_count,
                     w->completed_event_count == 1 ? "quest" : "quests");
        int pw[3], total_pw = 0;
        for (unsigned i = 0; i < npills; ++i) {
            pw[i] = ui_font_measure(pills[i], 16, UI_FONT_SEMIBOLD, false) + 30;
            total_pw += pw[i] + (i > 0 ? 12 : 0);
        }
        int px0 = 640 - total_pw / 2;
        for (unsigned i = 0; i < npills; ++i) {
            fill_round_rect(c, px0, 448, pw[i], 30, 15.0f, COL_BLACK, 72);
            stroke_round_rect(c, px0, 448, pw[i], 30, 15.0f, 1, COL_WHITE, 38);
            ui_font_draw_centered(c, px0 + pw[i] / 2, 456, pills[i], 16, UI_FONT_SEMIBOLD, COL_WHITE, 238, false);
            px0 += pw[i] + 12;
        }
    }

    // Shared geometry keeps controller actions and touchscreen controls in sync.
    RideControl controls[5];
    unsigned n = ride_controls(w, controls);
    for (unsigned i = 0; i < n; ++i) {
        const RideControl *b = &controls[i];
        bool end = b->hit == UI_HIT_TRACKER_END;
        bool skip_c = b->hit == UI_HIT_TRACKER_SKIP && w->skip_confirm_pending;
        if (end && w->end_confirm_pending) {
            draw_glow_round_rect(c, b->x, TRK_BTN_Y, b->width, TRK_BTN_H, 10.0f, COL_RED, 180);
        } else if (skip_c) {
            draw_glow_round_rect(c, b->x, TRK_BTN_Y, b->width, TRK_BTN_H, 10.0f, COL_AMBER, 170);
        }
        Rgb fill = b->hit == UI_HIT_TRACKER_PAUSE ? COL_ACTIVE :
                   end ? (w->end_confirm_pending ? COL_DANGER : (Rgb){116,36,66}) :
                   skip_c ? (Rgb){150,73,19} : COL_BTN;
        action_icon(c,b->x,TRK_BTN_Y,b->width,TRK_BTN_H,b->icon,b->label,fill,20);
    }
    if (!w->settings.profile.enabled || w->is_paused) {
        // Display schedule position, including skipped phases, separately from active time.
        int pct = (int)(clampf(anim->progress.value,0,1)*100);
        snprintf(text,sizeof(text),"%d%% of plan",pct);
        ui_font_draw(c,76,604,text,20,UI_FONT_BOLD,COL_WHITE,255,180,false);
        int x=246, width=922;
        fill_round_rect(c,x,610,width,10,5,COL_BTN,255);
        int cursor=(int)(width*clampf(anim->progress.value,0,1));
        fill_round_rect(c,x,610,cursor,10,5,ph_col,255);
        fill_circle_aa(c,x+cursor,615,10,COL_HEADER,255);
        fill_circle_aa(c,x+cursor,615,7,ph_col,255);
        for (int row=0;row<3;++row)
            for (int col=0;col<4;++col)
                if ((row+col)%2==0) fill_rect(c,1188+7*col,602+row*7,7,7,COL_WHITE,245);
        fill_rect(c,1185,602,3,30,COL_WHITE,245);
    }
    if (w->skip_confirm_pending && n > 1) {
        const RideControl *skip_btn = &controls[1];
        ui_font_draw_centered(c, skip_btn->x + skip_btn->width / 2, TRK_BTN_Y - 24,
                              w->phase_index+1 >= w->phase_count ? "Press R again to finish" : "Press R again to skip", 15, UI_FONT_BOLD, COL_AMBER, 255, false);
    }
    if (w->end_confirm_pending && n > 0) {
        const RideControl *end_btn = &controls[n - 1];
        ui_font_draw_centered(c, end_btn->x + end_btn->width / 2, TRK_BTN_Y - 24,
                              "Press B again to end", 15, UI_FONT_BOLD, COL_WHITE, 255, false);
    }
}

static void draw_event_overlay(Canvas *c, const UiViewModel *vm, const UiAnimator *anim) {
    const WorkoutState *w = vm->workout;
    uint64_t age = vm->now_ms >= w->event_opened_ms ? vm->now_ms - w->event_opened_ms : 0;
    float pulse = age < 1800 ? ease_curve(1.0f - absf((float)(age % 900) / 450.0f - 1.0f), EASE_IN_OUT) : 0.0f;
    float mt = anim ? clampf(anim->modal_anim.value, 0.0f, 1.0f) : 1.0f;
    float lift = ease_curve(mt, EASE_OUT_BACK);
    int dy = (int)((1.0f - lift) * 28.0f);

    Rgb backdrop = mix_color((Rgb){10, 14, 21}, COL_ACTIVE, pulse * 0.85f);
    uint8_t dim_a = (uint8_t)((236.0f - 110.0f * pulse) * mt + 0.5f);
    fill_rect(c, 0, 0, c->w, c->h - 60, backdrop, dim_a);

    draw_glow_round_rect(c, Q_CARD_X, Q_CARD_Y + dy, Q_CARD_W, Q_CARD_H, 20.0f,
                         COL_AQUA, (uint8_t)(110.0f + 95.0f * pulse));
    panel(c, Q_CARD_X, Q_CARD_Y + dy, Q_CARD_W, Q_CARD_H, 20, COL_CARD_DARK);
    stroke_round_rect(c, Q_CARD_X, Q_CARD_Y + dy, Q_CARD_W, Q_CARD_H, 20.0f, 2, COL_AQUA, 245);
    fill_grad_rect_h(c, Q_CARD_X + 26, Q_CARD_Y + dy + 2, Q_CARD_W - 52, 3, COL_AQUA, COL_SKY, 200);

    for (int i=0;i<3;++i) {
        int spread = 258 + i*52;
        float size = i==1 ? 24 : 13;
        draw_spark_icon(c,640-spread,Q_CARD_Y+dy+40,size,COL_AMBER,240);
        draw_spark_icon(c,640+spread,Q_CARD_Y+dy+40,size,COL_AMBER,240);
    }
    // Full-pill badge with vector spark
    const char *badge = "SIDE-QUEST   /   BIKE TIMER PAUSED";
    int bw = ui_font_measure(badge, 15, UI_FONT_BOLD, false) + 56;
    fill_round_rect(c, c->w / 2 - bw / 2, Q_CARD_Y + dy + 22, bw, 34, 17.0f, COL_AQUA, 42);
    stroke_round_rect(c, c->w / 2 - bw / 2, Q_CARD_Y + dy + 22, bw, 34, 17.0f, 1, COL_AQUA, 130);
    draw_spark_icon(c, (float)(c->w / 2 - bw / 2 + 20), (float)(Q_CARD_Y + dy + 39), 15.0f, COL_MINT, 250);
    ui_font_draw_centered(c, c->w / 2 + 8, Q_CARD_Y + dy + 32, badge, 15, UI_FONT_BOLD, COL_MINT, 255, false);

    // Quest Title
    int length = ui_font_measure(w->current_event_text, 30, UI_FONT_BOLD, false);
    int size = length > 2050 ? 23 : 30;
    int top = length <= Q_CARD_W - 88 ? 100 : length < 1450 ? 85 : 68;
    ui_font_draw_wrapped(c, Q_CARD_X + 44, Q_CARD_Y + dy + top, Q_CARD_W - 88, size == 30 ? 3 : 4, size + 4,
                         w->current_event_text, size, UI_FONT_BOLD, COL_WHITE, 255, true);
    ui_font_draw_centered(c, c->w / 2, Q_CARD_Y + dy + 180,
                          "Choose Done to resume your ride, or Reroll for another quest.",
                          17, UI_FONT_REGULAR, COL_MUTED, 235, false);

    // Side-Quest Mini-Timer Box
    fill_grad_round_rect_v(c, Q_TMR_X, Q_TMR_Y + dy, Q_TMR_W, Q_TMR_H, 16.0f,
                           COL_INSET, COL_INSET, 255);
    stroke_round_rect(c, Q_TMR_X, Q_TMR_Y + dy, Q_TMR_W, Q_TMR_H, 16.0f, 1, COL_WHITE, 34);
    ui_font_draw(c, Q_TMR_X + 20, Q_TMR_Y + dy + 15, "SIDE-QUEST TIMER", 14, UI_FONT_BOLD, COL_DIM, 235, 0, false);
    char hint[32];
    snprintf(hint, sizeof(hint), "%s: %us", w->quest_timer.detected ? "Detected" : "Preset",
             (unsigned)(w->quest_timer.default_ms / 1000u));
    int hw = ui_font_measure(hint, 14, UI_FONT_SEMIBOLD, false) + 20;
    fill_round_rect(c, Q_TMR_X + Q_TMR_W - 18 - hw, Q_TMR_Y + dy + 11, hw, 24, 12.0f, COL_SKY, 30);
    ui_font_draw_centered(c, Q_TMR_X + Q_TMR_W - 18 - hw / 2, Q_TMR_Y + dy + 16, hint, 14, UI_FONT_SEMIBOLD, COL_SKY, 245, false);

    char qtime[16];
    uint32_t qsecs = (w->quest_timer.remaining_ms + 999u) / 1000u;
    workout_format_duration(qsecs, false, qtime, sizeof(qtime));
    bool qdone = (w->quest_timer.remaining_ms == 0u);
    bool qurg = w->quest_timer.is_running && w->quest_timer.remaining_ms > 0u && w->quest_timer.remaining_ms <= 3000u;
    float qu_p = qurg ? (0.5f + 0.5f * sin_rad_ui((float)(vm->now_ms % 800ULL) * (TWO_PI_UI / 800.0f))) : 0.0f;
    Rgb qcol = qdone ? COL_MINT : (qurg ? mix_color(COL_WHITE, COL_AMBER, qu_p * 0.8f) : COL_WHITE);
    draw_text_centered_shadow(c, c->w / 2, Q_TMR_Y + dy + 40, qtime, 60, UI_FONT_BOLD, qcol, 255, true, 120);

    const char *tbtn = w->quest_timer.is_running
                           ? "Pause Timer"
                           : (qdone ? "Restart Timer" : "Start Timer");
    if (w->quest_timer.default_ms > 0) {
        float fraction = anim ? clampf(anim->quest_bar.value, 0.0f, 1.0f)
                              : clampf(1.0f - (float)w->quest_timer.remaining_ms / (float)w->quest_timer.default_ms, 0.0f, 1.0f);
        fill_round_rect(c, Q_TOGGLE_X, Q_TOGGLE_Y + dy - 14, 552, 6, 3.0f, COL_WHITE, 28);
        int qfw = (int)(552.0f * fraction + 0.5f);
        if (qfw > 4) {
            Rgb barc = qurg ? COL_AMBER : COL_AQUA;
            fill_grad_round_rect_v(c, Q_TOGGLE_X, Q_TOGGLE_Y + dy - 14, qfw, 6, 3.0f,
                                   lighten_color(barc, 0.2f), barc, 245);
            fill_circle_aa(c, (float)(Q_TOGGLE_X + qfw - 3), (float)(Q_TOGGLE_Y + dy - 11), 3.5f, COL_WHITE, 220);
        }
    }
    action_icon(c, Q_TOGGLE_X, Q_TOGGLE_Y + dy, Q_TOGGLE_W, Q_TOGGLE_H,
                w->quest_timer.is_running ? ICON_PAUSE : ICON_PLAY, tbtn, COL_BTN, 18);
    action_icon(c, Q_RESET_X, Q_RESET_Y + dy, Q_RESET_W, Q_RESET_H, ICON_REFRESH, "Reset", COL_BTN, 18);
    static const unsigned seconds[] = {30, 45, 60};
    static const int positions[] = {Q_PRE30_X, Q_PRE45_X, Q_PRE60_X};
    static const char *const labels[] = {"30s", "45s", "60s"};
    for (int i = 0; i < 3; ++i) {
        bool active = w->quest_timer.default_ms == seconds[i] * 1000;
        action(c, positions[i], Q_PRE_Y + dy, Q_PRE_W, Q_PRE_H, labels[i], active ? COL_ACTIVE : COL_BTN, 18);
    }
    action_icon(c, Q_DONE_X, Q_ACT_Y + dy, Q_DONE_W, Q_ACT_H, ICON_CHECK, "Done & resume", COL_ACTIVE, 21);
    action_icon(c, Q_REROLL_X, Q_ACT_Y + dy, Q_REROLL_W, Q_ACT_H, ICON_REFRESH, "Reroll", COL_BTN, 19);
    action_icon(c, Q_SKIP_X, Q_ACT_Y + dy, Q_SKIP_W, Q_ACT_H, ICON_SKIP, "Skip", COL_BTN, 19);
}

static int completed_list_top(const WorkoutState *w) {
    return SUM_Y + ((w->settings.profile.enabled || w->pulse.readings > 0) ? 286 : 255);
}

static bool longest_saved_ride(const WorkoutState *w) {
    unsigned count = w->history.count;
    uint64_t seconds = w->total_active_ms / 1000;
    if (count < 2 || count > WORKOUT_MAX_HISTORY || seconds < WORKOUT_MIN_HISTORY_SEC ||
        w->history.items[0].active_sec != seconds || !w->completed_naturally) return false;
    for (unsigned i=1;i<count;++i)
        if (w->history.items[i].active_sec >= seconds) return false;
    return true;
}

// Compare up to seven saved rides, oldest first. Sub-minute rides keep
// their seconds so a short session never appears as zero minutes.
static void draw_recent_durations(Canvas *c, const RideHistory *history, int y, float reveal) {
    unsigned n = history->count < 7u ? history->count : 7u;
    if (!n) return;
    uint32_t longest = 1;
    for (unsigned i = 0; i < n; ++i) {
        if (history->items[i].active_sec > longest) longest = history->items[i].active_sec;
    }
    group_box(c, 256, y, 768, 151);
    ui_font_draw(c, 274, y+12, "Recent rides", 18, UI_FONT_BOLD, COL_WHITE, 255, 230, false);
    ui_font_draw(c, 867, y+14, "Newest on right", 15, UI_FONT_SEMIBOLD, COL_MUTED, 255, 150, false);
    fill_rect(c, 280, y+117, 720, 1, COL_BORDER, 255);
    for (unsigned i = 0; i < n; ++i) {
        unsigned j = n - i - 1u;
        uint32_t sec = history->items[j].active_sec;
        int cx = 280 + (int)((2*i+1)*360/n);
        int height = 3 + (int)(51.0f * reveal * ((float)sec / longest));
        Rgb tone = j == 0 ? COL_AQUA : COL_BLUE;
        fill_round_rect(c,cx-30,y+117-height,60,height,5,tone,255);
        char label[24];
        workout_format_duration(sec, false, label, sizeof(label));
        ui_font_draw_centered(c,cx,y+96-height,label,16,UI_FONT_BOLD,COL_WHITE,255,true);
        format_epoch_short(history->items[j].timestamp_sec,label,sizeof(label));
        char *comma = strchr(label, ',');
        if (comma) *comma = 0;
        ui_font_draw_centered(c,cx,y+125,label,14,UI_FONT_SEMIBOLD,COL_MUTED,255,false);
    }
}

static void draw_summary_screen(Canvas *c, const UiViewModel *vm, const UiAnimator *anim) {
    float offset = anim->scroll.value;
    float reveal = clampf(anim->results.value,0,1);
    const WorkoutState *w = vm->workout;
    bool show_list = w->completed_event_count > 0;
    int y = SUM_Y;
    panel(c, SUM_X, y, SUM_W, SUM_Y + SUM_H - y, 18, COL_CARD_DARK);

    if (w->completed_naturally) {
        for(int r=0;r<3;r++) for(int k=0;k<12;k++) {
            int x=40+k*13+(int)(30*(1-reveal));
            fill_rect(c,x,376+r*13,13,13,(r+k)%2 ? COL_HEADER : COL_WHITE,232);
            fill_rect(c,1267-x,376+r*13,13,13,(r+k)%2 ? COL_HEADER : COL_WHITE,232);
        }
        const Rgb confetti[] = {COL_RED,COL_AQUA,COL_AMBER,COL_SKY};
        for (int i=0;i<40;++i) {
            int x = 25+(i*71+i*i*3)%175;
            if (i%2) x=1280-x;
            int py = 85+(i*53+i*i*13)%280-(int)((1-reveal)*(125+i));
            if (py>75) draw_line_aa(c,x,py,x+((i%3)-1)*6,py+8,2,confetti[i%4],230);
        }
    }
    // Celebratory header medallion
    Rgb badge_col = w->completed_naturally ? COL_AQUA : COL_SKY;
    fill_circle_aa(c, 504.0f, (float)(y + 34), 17.0f, badge_col, 44);
    draw_arc_aa(c, 504.0f, (float)(y + 34), 17.0f, 1.3f, 0.0f, 1.0f, badge_col, 210);
    draw_ui_icon(c, w->completed_naturally ? ICON_CHECK : ICON_CLOCK, 504.0f, (float)(y + 34), 18.0f, badge_col, 255);
    draw_text_centered_shadow(c, 654, y + 20, w->completed_naturally ? "Ride Complete!" : "Ride Summary",
                              29, UI_FONT_BOLD, COL_WHITE, 255, false, 100);

    char text[160];
    uint64_t shown_sec = w->total_active_ms / 1000;
    if (reveal < 1) shown_sec = (uint64_t)(shown_sec * reveal);
    workout_format_duration(shown_sec, true, text, sizeof(text));
    if (vm->fit ? vm->fit->session.record!=0 : longest_saved_ride(w)) {
        fill_round_rect(c,825,y+77,201,34,17,COL_AMBER,255);
        ui_font_draw_centered(c,925,y+86,"Longest saved ride",16,UI_FONT_BOLD,COL_HEADER,255,false);
    }
    draw_text_centered_shadow(c, 640, y + 62, text, 64, UI_FONT_BOLD, COL_MINT, 255, true, 120);
    ui_font_draw_centered(c, 640, y + 132, "TOTAL ACTIVE RIDE TIME", 15, UI_FONT_BOLD, COL_MUTED, 235, false);

    // Structured stat cards row
    int card_y = y + 162;
    int left_cx = SUM_X + 36, card_w = (SUM_W - 88) / 2;
    group_box(c, left_cx, card_y, card_w, 64);
    ui_font_draw(c, left_cx + 16, card_y + 10, "WORKOUT MODE", 12, UI_FONT_BOLD, COL_DIM, 230, 0, false);
    snprintf(text, sizeof(text), "%s   /   %s", w->settings.mode == WORKOUT_MODE_ZONE2 ? "Zone 2 Steady" : "Intervals",
             w->completed_naturally ? "Complete" : "Ended Early");
    ui_font_draw(c, left_cx + 16, card_y + 30, text, 17, UI_FONT_BOLD, COL_WHITE, 255, card_w - 28, false);

    int right_cx = left_cx + card_w + 16;
    group_box(c, right_cx, card_y, card_w, 64);
    ui_font_draw(c, right_cx + 16, card_y + 10, "7-DAY ROLLING TOTAL", 12, UI_FONT_BOLD, COL_DIM, 230, 0, false);
    uint32_t rides, minutes;
    workout_weekly_stats(&w->history, vm->now_epoch_sec, &rides, &minutes);
    snprintf(text, sizeof(text), "%u active min   /   %u %s", (unsigned)minutes,
             (unsigned)rides, rides == 1 ? "ride" : "rides");
    ui_font_draw(c, right_cx + 16, card_y + 30, text, 17, UI_FONT_BOLD, COL_BLUE_LIGHT, 255, card_w - 28, false);

    if (w->settings.profile.enabled || w->pulse.readings > 0) {
        if (w->pulse.assumed) {
            if (w->pulse.covered_ms || w->pulse.kcal > 0.0) {
                char covered[24];
                workout_format_duration((uint64_t)(w->pulse.covered_ms / 1000), false, covered, sizeof(covered));
                snprintf(text, sizeof(text), "Est. %.1f kcal over %s   /   Assumed %u BPM (sensor off)",
                         w->pulse.kcal, covered, (unsigned)w->pulse.bpm);
            } else {
                snprintf(text, sizeof(text), "Assumed %u BPM (sensor off)   /   Calories unavailable",
                         (unsigned)w->pulse.bpm);
            }
        } else {
            PulseSummary summary = pulse_summary(&w->pulse);
            format_pulse_summary(&summary, text, sizeof(text));
        }
        fill_round_rect(c, left_cx, card_y + 74, SUM_W - 72, 38, 10.0f, (Rgb){22, 31, 44}, 255);
        stroke_round_rect(c, left_cx, card_y + 74, SUM_W - 72, 38, 10.0f, 1, COL_SKY, 80);
        draw_heart_icon(c, (float)(left_cx + 22), (float)(card_y + 93), 13.0f, COL_RED, 240);
        ui_font_draw(c, left_cx + 40, card_y + 85, text, 16, UI_FONT_SEMIBOLD, COL_WHITE, 245, SUM_W - 124, false);
    }
    if (show_list) {
        int x = SUM_X + 36, top = completed_list_top(w);
        int width = SUM_W - 72;
        group_box(c, x, top, width, 179);
        snprintf(text, sizeof(text), "Side-Quests Completed (%u)", (unsigned)w->completed_event_count);
        ui_font_draw(c, x + 18, top + 12, text, 17, UI_FONT_BOLD, COL_MINT, 255, 0, false);
        Canvas rows = list_surface(c, top + 41, 25 * UI_SUMMARY_ROWS);
        unsigned first = (unsigned)offset;
        for (unsigned i = first; i < w->completed_event_count && i <= first + UI_SUMMARY_ROWS && rows.fb; ++i) {
            int row = (int)(i * 25) - (int)(offset * 25.0f + 0.5f);
            if (row >= rows.h) break;
            draw_check_icon(&rows, (float)(x + 24), (float)(row + 10), 11.0f, COL_AQUA, 240);
            ui_font_draw(&rows, x + 40, row, w->completed_events[i], 16, UI_FONT_REGULAR,
                         COL_WHITE, 245, width - 68, false);
        }
        scroll_thumb(c, x + width - 14, top + 41, rows.h, w->completed_event_count, UI_SUMMARY_ROWS, offset);
    } else if (w->history.count) {
        draw_recent_durations(c, &w->history, completed_list_top(w)+8, reveal);
    } else {
        draw_bike(c,640,436,0.8f,COL_AQUA,COL_WHITE);
        ui_font_draw_centered(c,640,486,"No saved rides yet",19,UI_FONT_SEMIBOLD,COL_MUTED,255,false);
    }
    draw_glow_round_rect(c, SUM_NEW_X, SUM_NEW_Y, SUM_NEW_W, SUM_NEW_H, 10.0f, COL_AQUA, 110);
    action_icon(c, SUM_NEW_X, SUM_NEW_Y, SUM_NEW_W, SUM_NEW_H, ICON_PLAY, "New ride", COL_ACTIVE, 24);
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
            if (in_rect(x, y, HOME_STEP_MINUS_X, ry, HOME_STEP_BTN_W, home_step_height(w->settings.mode == WORKOUT_MODE_INTERVALS))) {
                if (arg_out) *arg_out = row;
                return UI_HIT_STEP_MINUS;
            }
            if (in_rect(x, y, HOME_STEP_PLUS_X, ry, HOME_STEP_BTN_W, home_step_height(w->settings.mode == WORKOUT_MODE_INTERVALS))) {
                if (arg_out) *arg_out = row;
                return UI_HIT_STEP_PLUS;
            }
        }
        if (in_rect(x, y, HOME_CHIP_X0, HOME_CHIP_Y0, HOME_CHIP_W0, HOME_CHIP_H)) return UI_HIT_TOGGLE_EVENTS;
        if (w->settings.events_enabled && in_rect(x, y, HOME_CHIP_X1, HOME_CHIP_Y0, HOME_CHIP_W1, HOME_CHIP_H)) return UI_HIT_CYCLE_FREQ;
        if (w->settings.events_enabled && in_rect(x, y, HOME_CHIP_X2, HOME_CHIP_Y0, HOME_CHIP_W2, HOME_CHIP_H)) return UI_HIT_OPEN_EVENTS;
        if (in_rect(x, y, HOME_CHIP_X0, HOME_CHIP_Y1, HOME_CHIP_W0, HOME_CHIP_H))
            return x >= HOME_CHIP_X0 + HOME_CHIP_W0 / 2 ? UI_HIT_CYCLE_SOUND_VOL : UI_HIT_TOGGLE_SOUND;
        if (in_rect(x, y, HOME_CHIP_X1, HOME_CHIP_Y1, HOME_CHIP_W1, HOME_CHIP_H))
            return x >= HOME_HEART_TOGGLE_X ? UI_HIT_TOGGLE_HEARTBEAT : UI_HIT_HEARTBEAT;
        if (in_rect(x, y, HOME_CHIP_X2, HOME_CHIP_Y1, HOME_CHIP_W2, HOME_CHIP_H)) return UI_HIT_TOGGLE_HAPTICS;
        if (in_rect(x, y, HOME_START_X, HOME_START_Y, HOME_START_W, HOME_START_H)) return UI_HIT_START_RIDE;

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
            if (in_rect(x, y, STEP_MINUS_X, ry, STEP_BTN_W, HEART_STEP_H) ||
                in_rect(x, y, STEP_PLUS_X, ry, STEP_BTN_W, HEART_STEP_H)) {
                if (arg_out) *arg_out = row;
                return x >= STEP_PLUS_X ? UI_HIT_PROFILE_PLUS : UI_HIT_PROFILE_MINUS;
            }
            if (row == PROFILE_CHECKS && in_rect(x, y, STEP_X, ry, STEP_W, HEART_STEP_H)) {
                if (arg_out) *arg_out = row;
                return UI_HIT_PROFILE_PLUS;
            }
            if (row == PROFILE_FORMULA && in_rect(x, y, STEP_VAL_X, ry, STEP_VAL_W, HEART_STEP_H)) {
                if (arg_out) *arg_out = row;
                return UI_HIT_PROFILE_PLUS;
            }
        }
        return UI_HIT_NONE;
    }
    if (w->screen == SCREEN_EVENTS) {
        if (vm->can_restore_events && in_rect(x,y,EVT_UNDO_X,SUB_BTN_Y,EVT_UNDO_W,SUB_BTN_H))
            return UI_HIT_EVENTS_UNDO;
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

#include "fitness_ui.inc"

void ui_render_to_buffer(uint32_t *fb, uint32_t width, uint32_t height, uint32_t stride_px,
                         const UiViewModel *vm, UiAnimator *anim) {
    if (!fb || !vm || !vm->workout || width == 0 || height == 0 || stride_px < width) return;
    Canvas c = {.fb = fb, .w = (int)width, .h = (int)height, .stride = (int)stride_px};
    UiAnimator local = {0};
    if (!anim) anim = &local;
    Rgb bg = update_animation(anim, vm);
    WorkoutScreen scr = vm->workout->screen;
    draw_ambient_backdrop(&c, bg, vm);
    if (scr == SCREEN_SUMMARY) {
        unsigned pos=vm->workout->completed_naturally ? 28+(unsigned)(140*clampf(anim->results.value,0,1)) : 132;
        panorama(&c,COL_BG_SETUP,false,true,pos);
    }

    // Subtle vertical screen-entrance lift on newly entered screens.
    float enter_v = clampf(anim->screen_enter.value, 0.0f, 1.0f);
    int enter_dy = (int)((1.0f - enter_v) * 12.0f + 0.5f);
    Canvas view = c;
    if (enter_dy > 0 && enter_dy < c.h - 60) {
        view.fb = c.fb + enter_dy * c.stride;
        view.h = c.h - enter_dy;
    }

    if(scr==SCREEN_SETUP && vm->fit && vm->fit->tab!=FIT_RIDE) {
        fill_grad_rect_v(&c,0,0,c.w,c.h,COL_BG_SETUP,COL_HEADER,255);
        fit_tabs(&c,vm);
        switch(vm->fit->tab) {
            case FIT_TODAY: fit_today(&c,vm); break;
            case FIT_CALENDAR: fit_calendar(&c,vm); break;
            case FIT_PROGRESS: fit_reports(&c,vm); break;
            case FIT_PROFILE: fit_profile(&c,vm); break;
        }
        if(vm->hist_modal==HIST_MODAL_GOALS) { draw_goals_modal(&c,vm,anim); draw_footer(&c,vm); }
        fit_dialog(&c,vm);
        draw_toast_pill(&c,vm,anim);
        return;
    }
    if (scr == SCREEN_SETUP) panel(&view, 32, 58, 548, 586, 18, COL_CARD_DARK);
    if (scr==SCREEN_SETUP && vm->fit) fit_tabs(&view,vm);
    else if (scr != SCREEN_TRACKER) draw_header(&view, vm);

    if (scr == SCREEN_SETUP) draw_setup_screen(&view, vm, anim);
    else if (scr == SCREEN_HEARTBEAT) draw_heartbeat_screen(&view, vm, anim);
    else if (scr == SCREEN_EVENTS) draw_events_screen(&view, vm, anim->scroll.value);
    else if (scr == SCREEN_HISTORY) draw_history_screen(&view, vm, anim);
    else if (scr == SCREEN_TRACKER) {
        draw_tracker_screen(&view, vm, anim);
        if (vm->workout->is_event_active) draw_event_overlay(&c, vm, anim);
    } else draw_summary_screen(&view, vm, anim);

    if (enter_v < 0.99f) {
        fill_rect(&c, 0, 0, c.w, c.h - 60, bg, (uint8_t)((1.0f - enter_v) * 110.0f + 0.5f));
    }
    draw_footer(&c, vm);
    if(vm->fit) {
        if(scr==SCREEN_TRACKER) fit_ride(&c,vm);
        if(scr==SCREEN_SUMMARY && vm->fit->finish_ms && vm->now_ms-vm->fit->finish_ms<5000 &&
           vm->workout->total_active_ms>=600000 && vm->workout->total_active_ms%600000<4000) {
            label(&c,46,274,24,COL_MINT,164,"%u min!",(unsigned)(vm->workout->total_active_ms/60000));
        }
        fit_dialog(&c,vm);
    }
    draw_toast_pill(&c, vm, anim);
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
    if(vm->fit) {
        h=hash_u64(h,vm->fit->revision);
        if(w->screen==SCREEN_SUMMARY) h=hash_u64(h,vm->now_ms-vm->fit->finish_ms<5000);
        if(w->screen==SCREEN_TRACKER && !w->is_paused && !w->is_event_active &&
           !(vm->fit->book.flags&STILL_SKY)) h=hash_u64(h,vm->now_ms/64);
    }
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
                    ((uint64_t)s->profile.age << 4) | ((uint64_t)s->profile.kg << 20) |
                    ((uint64_t)s->profile.default_bpm << 36));
    h = hash_u64(h, (uint64_t)w->is_running | ((uint64_t)w->is_paused << 1) |
                    ((uint64_t)w->is_event_active << 2) | ((uint64_t)w->completed_naturally << 3) |
                    ((uint64_t)w->end_confirm_pending << 4) | ((uint64_t)w->clear_history_pending << 5) |
                    ((uint64_t)w->can_undo_skip << 6) | ((uint64_t)w->skip_confirm_pending << 7));
    h = hash_u64(h, vm->setup_focus);
    h = hash_u64(h, vm->profile_focus);
    h = hash_u64(h, vm->events_scroll);
    h = hash_u64(h, vm->event_cursor);
    h = hash_u64(h, vm->can_restore_events);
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
        if (s->profile.enabled || w->pulse.assumed) {
            const RidePulse *p = &w->pulse;
            h = hash_u64(h, p->readings | ((uint64_t)p->assumed << 16));
            if (p->readings && vm->camera && vm->camera->reading.status == HR_OK) {
                uint64_t last = vm->camera->reading.last_ms;
                h = hash_u64(h, vm->now_ms >= last && vm->now_ms - last < 4000);
            }
            h = hash_u64(h, p->bpm);
            h = hash_u64(h, p->peak_bpm);
            h = hash_u64(h, pulse_summary(p).mean_bpm);
            h = hash_u64(h, (uint64_t)(p->kcal * 10.0));
            h = hash_u64(h, p->covered_ms > 0 ? 1ULL : 0ULL);
            h = hash_u64(h, pulse_current(p, w->total_active_ms) ? 1ULL : 0ULL);
            if (s->profile.enabled && !w->is_paused) {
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
                       ((vm->now_ms >= w->event_opened_ms && vm->now_ms - w->event_opened_ms <= 1900ULL) ||
                        (w->quest_timer.is_running && w->quest_timer.remaining_ms <= 3000u));
    bool tracker_fx = w->screen == SCREEN_TRACKER && w->is_running && !w->is_event_active &&
                      ((w->phase_remaining_ms <= 5000ULL && !w->is_paused) ||
                       w->is_paused || w->can_undo_skip ||
                       (vm->camera && vm->camera->running));
    bool heartbeat_fx = w->screen == SCREEN_HEARTBEAT && vm->camera && vm->camera->running;
    bool live_fx = quest_pulse || tracker_fx || heartbeat_fx;
    uint64_t hash = ui_view_hash(vm);
    if (ui->has_frame && !ui->anim.busy && !live_fx && hash == ui->last_frame_hash) {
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
