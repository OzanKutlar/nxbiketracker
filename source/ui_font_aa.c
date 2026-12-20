#include "ui_font_aa.h"
#include <string.h>

enum {
    MAX_TEXT_CHARS = 256,
    MAX_GLYPH_CMDS = 12,
    MAX_FLAT_SEGS = 48,
    MAX_DOTS = 4,
    CACHE_SLOTS = 512,
    ARENA_BANKS = 2,
    BANK_BYTES = 384 * 1024,
    TABULAR_DIGIT_ADV = 64,
    TABULAR_COLON_ADV = 26,
};

#define PI_F 3.14159265f
#define DEG_TO_RAD (PI_F / 180.0f)
#define HALF_PI_F 1.57079633f

typedef enum {
    GCMD_END = 0,
    GCMD_LINE = 1,
    GCMD_QUAD = 2,
    GCMD_ARC = 3,
    GCMD_DOT = 4,
} GlyphCmdKind;

typedef struct {
    uint8_t kind;
    int16_t a, b, c, d, e, f;
} GlyphCmd;

typedef struct {
    uint8_t adv; // Advance in 1/100 em units (vertical grid: cap 10..82, x 34..82, desc 100).
    GlyphCmd cmds[MAX_GLYPH_CMDS];
} GlyphDef;

typedef struct {
    float x0, y0, x1, y1;
    float minx, miny, maxx, maxy;
} Seg2;

typedef struct {
    float cx, cy, r;
} Dot2;

typedef struct {
    uint32_t key;
    uint32_t offset;
    int16_t ox, oy;
    uint16_t bw, bh;
    uint16_t adv_px;
    uint8_t bank;
    bool used;
} CacheEntry;

static CacheEntry g_cache[CACHE_SLOTS];
static CacheEntry g_rehash[CACHE_SLOTS];
static uint8_t g_arena[ARENA_BANKS][BANK_BYTES];
static uint32_t g_bank_used[ARENA_BANKS];
static uint32_t g_bank_entries[ARENA_BANKS];
static uint8_t g_active_bank;
static uint32_t g_cache_count;

#define GL(x0, y0, x1, y1) {GCMD_LINE, (x0), (y0), (x1), (y1), 0, 0}
#define GQ(x0, y0, cx, cy, x1, y1) {GCMD_QUAD, (x0), (y0), (cx), (cy), (x1), (y1)}
#define GA(cx, cy, rx, ry, a0, a1) {GCMD_ARC, (cx), (cy), (rx), (ry), (a0), (a1)}
#define GD(cx, cy, rscale) {GCMD_DOT, (cx), (cy), (rscale), 0, 0, 0}

// Geometric sans-serif ASCII 32..126 on a 100-unit vertical grid (cap 10..82, x-height 34..82, desc 100).
static const GlyphDef GLYPHS[95] = {
    /* 32 ' ' */ {32, {{0}}},
    /* 33 '!' */ {28, {GL(14, 10, 14, 60), GD(14, 79, 130)}},
    /* 34 '"' */ {42, {GL(14, 10, 14, 30), GL(28, 10, 28, 30)}},
    /* 35 '#' */ {62, {GL(22, 12, 16, 82), GL(46, 12, 40, 82), GL(8, 34, 54, 34), GL(6, 58, 52, 58)}},
    /* 36 '$' */ {62, {GA(31, 29, 18, 15, 90, 338), GA(31, 61, 20, 17, -90, 158), GL(31, 4, 31, 88)}},
    /* 37 '%' */ {78, {GA(20, 24, 11, 13, 0, 360), GA(58, 68, 11, 13, 0, 360), GL(58, 10, 20, 82)}},
    /* 38 '&' */ {68, {GA(28, 24, 13, 14, 120, 420), GL(18, 33, 56, 82), GA(27, 63, 18, 19, 30, 250), GL(54, 48, 36, 76)}},
    /* 39 ''' */ {24, {GL(12, 10, 12, 28)}},
    /* 40 '(' */ {34, {GA(34, 48, 22, 46, 125, 235)}},
    /* 41 ')' */ {34, {GA(0, 48, 22, 46, -55, 55)}},
    /* 42 '*' */ {42, {GD(21, 46, 135)}}, // Crisp centered bullet dot matching HTML cue separators
    /* 43 '+' */ {58, {GL(10, 48, 48, 48), GL(29, 29, 29, 67)}},
    /* 44 ',' */ {28, {GD(14, 79, 125), GQ(15, 81, 14, 90, 9, 95)}},
    /* 45 '-' */ {40, {GL(9, 48, 31, 48)}},
    /* 46 '.' */ {26, {GD(13, 79, 130)}},
    /* 47 '/' */ {42, {GL(34, 8, 8, 86)}},
    /* 48 '0' */ {64, {GA(32, 30, 21, 20, 180, 360), GL(53, 30, 53, 62), GA(32, 62, 21, 20, 0, 180), GL(11, 62, 11, 30)}},
    /* 49 '1' */ {64, {GL(18, 23, 34, 10), GL(34, 10, 34, 82), GL(19, 82, 49, 82)}},
    /* 50 '2' */ {64, {GA(32, 28, 20, 18, 200, 395), GQ(49, 38, 36, 56, 12, 82), GL(12, 82, 53, 82)}},
    /* 51 '3' */ {64, {GA(31, 27, 20, 17, 208, 450), GL(26, 44, 31, 44), GA(31, 63, 22, 19, -90, 152)}},
    /* 52 '4' */ {64, {GL(43, 82, 43, 10), GL(43, 10, 10, 58), GL(10, 58, 55, 58)}},
    /* 53 '5' */ {64, {GL(50, 10, 17, 10), GL(17, 10, 14, 42), GL(14, 42, 22, 41), GA(32, 60, 21, 22, 240, 515)}},
    /* 54 '6' */ {64, {GA(32, 60, 21, 22, 0, 360), GQ(11, 58, 12, 16, 45, 10)}},
    /* 55 '7' */ {64, {GL(11, 10, 53, 10), GQ(53, 10, 36, 42, 24, 82)}},
    /* 56 '8' */ {64, {GA(32, 27, 18, 17, 0, 360), GA(32, 63, 21, 19, 0, 360)}},
    /* 57 '9' */ {64, {GA(32, 32, 21, 22, 0, 360), GQ(53, 34, 52, 76, 19, 82)}},
    /* 58 ':' */ {26, {GD(13, 34, 130), GD(13, 74, 130)}},
    /* 59 ';' */ {28, {GD(14, 38, 125), GD(14, 78, 125), GQ(15, 80, 14, 90, 9, 95)}},
    /* 60 '<' */ {56, {GL(46, 26, 10, 48), GL(10, 48, 46, 70)}},
    /* 61 '=' */ {58, {GL(10, 38, 48, 38), GL(10, 58, 48, 58)}},
    /* 62 '>' */ {56, {GL(10, 26, 46, 48), GL(46, 48, 10, 70)}},
    /* 63 '?' */ {56, {GA(28, 26, 17, 16, 195, 435), GQ(34, 41, 28, 46, 28, 60), GD(28, 79, 130)}},
    /* 64 '@' */ {78, {GA(40, 48, 30, 34, 65, 365), GA(38, 50, 14, 16, 0, 360), GL(52, 34, 52, 62), GA(61, 56, 9, 12, 0, 180)}},
    /* 65 'A' */ {64, {GL(8, 82, 32, 10), GL(32, 10, 56, 82), GL(16, 58, 48, 58)}},
    /* 66 'B' */ {64, {GL(11, 10, 11, 82), GL(11, 10, 34, 10), GA(34, 27, 18, 17, -90, 90), GL(11, 44, 36, 44), GA(36, 63, 20, 19, -90, 90), GL(11, 82, 36, 82)}},
    /* 67 'C' */ {66, {GA(36, 46, 25, 36, 42, 318)}},
    /* 68 'D' */ {68, {GL(11, 10, 11, 82), GL(11, 10, 30, 10), GL(11, 82, 30, 82), GA(30, 46, 27, 36, -90, 90)}},
    /* 69 'E' */ {60, {GL(11, 10, 11, 82), GL(11, 10, 50, 10), GL(11, 45, 44, 45), GL(11, 82, 51, 82)}},
    /* 70 'F' */ {56, {GL(11, 10, 11, 82), GL(11, 10, 49, 10), GL(11, 46, 43, 46)}},
    /* 71 'G' */ {70, {GA(36, 46, 25, 36, 22, 318), GL(38, 48, 59, 48), GL(59, 48, 59, 82)}},
    /* 72 'H' */ {68, {GL(11, 10, 11, 82), GL(57, 10, 57, 82), GL(11, 45, 57, 45)}},
    /* 73 'I' */ {28, {GL(14, 10, 14, 82)}},
    /* 74 'J' */ {52, {GL(39, 10, 39, 60), GA(23, 60, 16, 22, 0, 162)}},
    /* 75 'K' */ {62, {GL(11, 10, 11, 82), GL(52, 10, 11, 50), GL(23, 39, 54, 82)}},
    /* 76 'L' */ {56, {GL(11, 10, 11, 82), GL(11, 82, 50, 82)}},
    /* 77 'M' */ {82, {GL(11, 82, 11, 10), GL(11, 10, 41, 62), GL(41, 62, 71, 10), GL(71, 10, 71, 82)}},
    /* 78 'N' */ {68, {GL(11, 82, 11, 10), GL(11, 10, 57, 82), GL(57, 82, 57, 10)}},
    /* 79 'O' */ {72, {GA(36, 46, 26, 36, 0, 360)}},
    /* 80 'P' */ {62, {GL(11, 10, 11, 82), GL(11, 10, 34, 10), GL(11, 48, 34, 48), GA(34, 29, 20, 19, -90, 90)}},
    /* 81 'Q' */ {72, {GA(36, 46, 26, 36, 0, 360), GL(44, 64, 64, 88)}},
    /* 82 'R' */ {64, {GL(11, 10, 11, 82), GL(11, 10, 34, 10), GL(11, 48, 34, 48), GA(34, 29, 20, 19, -90, 90), GL(34, 48, 55, 82)}},
    /* 83 'S' */ {62, {GA(31, 27, 20, 17, 90, 338), GA(31, 63, 21, 19, -90, 158)}},
    /* 84 'T' */ {60, {GL(6, 10, 54, 10), GL(30, 10, 30, 82)}},
    /* 85 'U' */ {68, {GL(11, 10, 11, 58), GA(34, 58, 23, 24, 0, 180), GL(57, 10, 57, 58)}},
    /* 86 'V' */ {64, {GL(8, 10, 32, 82), GL(56, 10, 32, 82)}},
    /* 87 'W' */ {88, {GL(8, 10, 24, 82), GL(24, 82, 44, 24), GL(44, 24, 64, 82), GL(64, 82, 80, 10)}},
    /* 88 'X' */ {62, {GL(9, 10, 53, 82), GL(53, 10, 9, 82)}},
    /* 89 'Y' */ {62, {GL(8, 10, 31, 48), GL(54, 10, 31, 48), GL(31, 48, 31, 82)}},
    /* 90 'Z' */ {60, {GL(9, 10, 51, 10), GL(51, 10, 9, 82), GL(9, 82, 51, 82)}},
    /* 91 '[' */ {34, {GL(24, 8, 12, 8), GL(12, 8, 12, 92), GL(12, 92, 24, 92)}},
    /* 92 '\' */ {42, {GL(8, 8, 34, 86)}},
    /* 93 ']' */ {34, {GL(10, 8, 22, 8), GL(22, 8, 22, 92), GL(22, 92, 10, 92)}},
    /* 94 '^' */ {52, {GL(10, 36, 26, 12), GL(26, 12, 42, 36)}},
    /* 95 '_' */ {54, {GL(4, 90, 50, 90)}},
    /* 96 '`' */ {32, {GL(11, 10, 21, 24)}},
    /* 97 'a' */ {56, {GA(27, 46, 18, 12, 205, 360), GL(45, 46, 45, 82), GL(45, 56, 24, 56), GA(24, 69, 14, 13, 90, 270), GL(24, 82, 45, 82)}},
    /* 98 'b' */ {60, {GL(12, 10, 12, 82), GA(30, 58, 18, 24, 0, 360)}},
    /* 99 'c' */ {54, {GA(30, 58, 20, 24, 42, 318)}},
    /* 100 'd' */ {60, {GL(48, 10, 48, 82), GA(30, 58, 18, 24, 0, 360)}},
    /* 101 'e' */ {58, {GA(29, 58, 19, 24, 36, 360), GL(10, 58, 48, 58)}},
    /* 102 'f' */ {38, {GA(28, 22, 12, 12, 180, 325), GL(16, 22, 16, 82), GL(6, 38, 33, 38)}},
    /* 103 'g' */ {60, {GA(30, 56, 18, 22, 0, 360), GL(48, 36, 48, 84), GA(30, 84, 18, 16, 0, 160)}},
    /* 104 'h' */ {58, {GL(12, 10, 12, 82), GA(29, 52, 17, 18, 180, 360), GL(46, 52, 46, 82)}},
    /* 105 'i' */ {26, {GD(13, 18, 125), GL(13, 36, 13, 82)}},
    /* 106 'j' */ {30, {GD(18, 18, 125), GL(18, 36, 18, 86), GA(6, 86, 12, 14, 0, 140)}},
    /* 107 'k' */ {54, {GL(12, 10, 12, 82), GL(44, 36, 12, 62), GL(24, 52, 46, 82)}},
    /* 108 'l' */ {26, {GL(13, 10, 13, 82)}},
    /* 109 'm' */ {82, {GL(10, 36, 10, 82), GA(25, 50, 15, 16, 180, 360), GL(40, 50, 40, 82), GA(55, 50, 15, 16, 180, 360), GL(70, 50, 70, 82)}},
    /* 110 'n' */ {58, {GL(12, 36, 12, 82), GA(29, 52, 17, 18, 180, 360), GL(46, 52, 46, 82)}},
    /* 111 'o' */ {60, {GA(30, 58, 20, 24, 0, 360)}},
    /* 112 'p' */ {60, {GL(12, 36, 12, 100), GA(30, 58, 18, 24, 0, 360)}},
    /* 113 'q' */ {60, {GL(48, 36, 48, 100), GA(30, 58, 18, 24, 0, 360)}},
    /* 114 'r' */ {40, {GL(12, 36, 12, 82), GA(27, 52, 15, 18, 180, 315)}},
    /* 115 's' */ {52, {GA(26, 46, 15, 12, 90, 338), GA(26, 70, 16, 12, -90, 158)}},
    /* 116 't' */ {38, {GL(17, 16, 17, 70), GA(27, 70, 10, 12, 90, 180), GL(6, 36, 32, 36)}},
    /* 117 'u' */ {58, {GL(12, 36, 12, 64), GA(29, 64, 17, 18, 0, 180), GL(46, 36, 46, 82)}},
    /* 118 'v' */ {54, {GL(8, 36, 27, 82), GL(46, 36, 27, 82)}},
    /* 119 'w' */ {76, {GL(8, 36, 22, 82), GL(22, 82, 38, 42), GL(38, 42, 54, 82), GL(54, 82, 68, 36)}},
    /* 120 'x' */ {54, {GL(9, 36, 45, 82), GL(45, 36, 9, 82)}},
    /* 121 'y' */ {54, {GL(8, 36, 27, 79), GQ(46, 36, 28, 78, 14, 100)}},
    /* 122 'z' */ {52, {GL(9, 36, 43, 36), GL(43, 36, 9, 82), GL(9, 82, 43, 82)}},
    /* 123 '{' */ {40, {GA(28, 20, 10, 12, 180, 270), GL(18, 20, 18, 40), GA(8, 40, 10, 10, 0, 90), GA(8, 60, 10, 10, 270, 360), GL(18, 60, 18, 80), GA(28, 80, 10, 12, 90, 180)}},
    /* 124 '|' */ {28, {GL(14, 6, 14, 94)}},
    /* 125 '}' */ {40, {GA(12, 20, 10, 12, 270, 360), GL(22, 20, 22, 40), GA(32, 40, 10, 10, 90, 180), GA(32, 60, 10, 10, 180, 270), GL(22, 60, 22, 80), GA(12, 80, 10, 12, 0, 90)}},
    /* 126 '~' */ {58, {GA(20, 50, 11, 9, 200, 355), GA(39, 48, 11, 9, 20, 175)}},
};

static float clampf_aa(float v, float lo, float hi) {
    if (v < lo) return lo;
    return v > hi ? hi : v;
}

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

static float sin_rad(float x) {
    // Fold to [-pi, pi], then [-pi/2, pi/2] and apply 9th-order Taylor polynomial.
    const float two_pi = 2.0f * PI_F;
    int turns = (int)(x / two_pi);
    x -= (float)turns * two_pi;
    if (x > PI_F) x -= two_pi;
    if (x < -PI_F) x += two_pi;
    if (x > HALF_PI_F) x = PI_F - x;
    else if (x < -HALF_PI_F) x = -PI_F - x;
    float x2 = x * x;
    return x * (1.0f + x2 * (-1.0f / 6.0f + x2 * (1.0f / 120.0f +
                x2 * (-1.0f / 5040.0f + x2 * (1.0f / 362880.0f)))));
}

static float cos_rad(float x) {
    return sin_rad(x + HALF_PI_F);
}

static float stroke_radius_px(int px_h, UiFontWeight weight) {
    float frac = 0.044f;
    float min_r = 0.78f;
    if (weight == UI_FONT_SEMIBOLD) {
        frac = 0.054f;
        min_r = 0.92f;
    } else if (weight == UI_FONT_BOLD) {
        frac = 0.064f;
        min_r = 1.05f;
    }
    float r = (float)px_h * frac;
    return r < min_r ? min_r : r;
}

static float dist_sq_seg(float px, float py, const Seg2 *s) {
    float vx = s->x1 - s->x0;
    float vy = s->y1 - s->y0;
    float wx = px - s->x0;
    float wy = py - s->y0;
    float len2 = vx * vx + vy * vy;
    float t = (len2 > 1e-6f) ? clampf_aa((wx * vx + wy * vy) / len2, 0.0f, 1.0f) : 0.0f;
    float dx = wx - t * vx;
    float dy = wy - t * vy;
    return dx * dx + dy * dy;
}

static Seg2 make_seg(float x0, float y0, float x1, float y1) {
    return (Seg2){
        x0, y0, x1, y1,
        x0 < x1 ? x0 : x1, y0 < y1 ? y0 : y1,
        x0 > x1 ? x0 : x1, y0 > y1 ? y0 : y1,
    };
}

static void flatten_glyph(const GlyphDef *g, float scale, float stroke_r,
                          Seg2 *segs, int *seg_count, Dot2 *dots, int *dot_count) {
    int ns = 0, nd = 0;
    for (int i = 0; i < MAX_GLYPH_CMDS; i++) {
        const GlyphCmd *c = &g->cmds[i];
        if (c->kind == GCMD_END) break;
        if (c->kind == GCMD_LINE && ns < MAX_FLAT_SEGS) {
            segs[ns++] = make_seg((float)c->a * scale, (float)c->b * scale,
                                  (float)c->c * scale, (float)c->d * scale);
        } else if (c->kind == GCMD_QUAD) {
            enum { STEPS = 8 };
            float x0 = (float)c->a * scale, y0 = (float)c->b * scale;
            float cx = (float)c->c * scale, cy = (float)c->d * scale;
            float x1 = (float)c->e * scale, y1 = (float)c->f * scale;
            float px = x0, py = y0;
            for (int k = 1; k <= STEPS && ns < MAX_FLAT_SEGS; k++) {
                float t = (float)k / (float)STEPS;
                float u = 1.0f - t;
                float nx = u * u * x0 + 2.0f * u * t * cx + t * t * x1;
                float ny = u * u * y0 + 2.0f * u * t * cy + t * t * y1;
                segs[ns++] = make_seg(px, py, nx, ny);
                px = nx;
                py = ny;
            }
        } else if (c->kind == GCMD_ARC) {
            float span = (float)(c->f - c->e);
            float abs_span = span < 0.0f ? -span : span;
            int steps = (int)(abs_span / 22.5f + 0.5f);
            if (steps < 4) steps = 4;
            if (steps > 18) steps = 18;
            float cx = (float)c->a * scale, cy = (float)c->b * scale;
            float rx = (float)c->c * scale, ry = (float)c->d * scale;
            float a0 = (float)c->e * DEG_TO_RAD;
            float da = (span * DEG_TO_RAD) / (float)steps;
            float px = cx + rx * cos_rad(a0);
            float py = cy + ry * sin_rad(a0);
            for (int k = 1; k <= steps && ns < MAX_FLAT_SEGS; k++) {
                float ang = a0 + da * (float)k;
                float nx = cx + rx * cos_rad(ang);
                float ny = cy + ry * sin_rad(ang);
                segs[ns++] = make_seg(px, py, nx, ny);
                px = nx;
                py = ny;
            }
        } else if (c->kind == GCMD_DOT && nd < MAX_DOTS) {
            float dr = stroke_r * ((float)c->c / 100.0f);
            dots[nd++] = (Dot2){(float)c->a * scale, (float)c->b * scale, dr};
        }
    }
    *seg_count = ns;
    *dot_count = nd;
}

void ui_font_cache_reset(void) {
    memset(g_cache, 0, sizeof(g_cache));
    g_bank_used[0] = g_bank_used[1] = 0;
    g_bank_entries[0] = g_bank_entries[1] = 0;
    g_active_bank = 0;
    g_cache_count = 0;
}

static uint32_t make_cache_key(char ch, int px_h, UiFontWeight weight) {
    return ((uint32_t)(unsigned char)ch) | ((uint32_t)(px_h & 0xFFFF) << 8) | ((uint32_t)weight << 24);
}

static uint32_t hash_key(uint32_t k) {
    k ^= k >> 16;
    k *= 0x7FEB352Du;
    k ^= k >> 15;
    return k & (CACHE_SLOTS - 1u);
}

static void flip_cache_bank(void) {
    uint8_t keep = g_active_bank;
    uint8_t next = (uint8_t)(1u - keep);
    uint32_t nkept = 0;
    for (uint32_t i = 0; i < CACHE_SLOTS; i++) {
        if (g_cache[i].used && g_cache[i].bank == keep) g_rehash[nkept++] = g_cache[i];
    }
    memset(g_cache, 0, sizeof(g_cache));
    g_cache_count = 0;
    for (uint32_t i = 0; i < nkept; i++) {
        uint32_t slot = hash_key(g_rehash[i].key);
        for (unsigned probe = 0; probe < CACHE_SLOTS; probe++) {
            CacheEntry *e = &g_cache[(slot + probe) & (CACHE_SLOTS - 1u)];
            if (!e->used) {
                *e = g_rehash[i];
                g_cache_count++;
                break;
            }
        }
    }
    g_bank_entries[keep] = nkept;
    g_active_bank = next;
    g_bank_used[next] = 0;
    g_bank_entries[next] = 0;
}

static void promote_entry(CacheEntry *e) {
    if (e->bank == g_active_bank) return;
    uint32_t need = (uint32_t)e->bw * (uint32_t)e->bh;
    if (g_bank_used[g_active_bank] + need > (BANK_BYTES * 3u) / 4u ||
            g_bank_entries[g_active_bank] >= (CACHE_SLOTS * 3u) / 8u) {
        return;
    }
    uint32_t new_off = g_bank_used[g_active_bank];
    if (need > 0) memcpy(g_arena[g_active_bank] + new_off, g_arena[e->bank] + e->offset, need);
    if (g_bank_entries[e->bank] > 0) g_bank_entries[e->bank]--;
    e->bank = g_active_bank;
    e->offset = new_off;
    g_bank_used[g_active_bank] += need;
    g_bank_entries[g_active_bank]++;
}

static const CacheEntry *lookup_or_rasterize(char ch, int px_h, UiFontWeight weight) {
    if (ch < 32 || ch > 126) ch = '?';
    if (px_h < 10) px_h = 10;
    if (px_h > 200) px_h = 200;

    uint32_t key = make_cache_key(ch, px_h, weight);
    uint32_t slot = hash_key(key);
    for (unsigned probe = 0; probe < CACHE_SLOTS; probe++) {
        CacheEntry *e = &g_cache[(slot + probe) & (CACHE_SLOTS - 1u)];
        if (!e->used) break;
        if (e->key == key) {
            promote_entry(e);
            return e;
        }
    }

    const GlyphDef *g = &GLYPHS[(unsigned char)ch - 32];
    float scale = (float)px_h / 100.0f;
    float sr = stroke_radius_px(px_h, weight);
    uint16_t adv_px = (uint16_t)((float)g->adv * scale + 0.5f);

    Seg2 segs[MAX_FLAT_SEGS];
    Dot2 dots[MAX_DOTS];
    int nsegs = 0, ndots = 0;
    flatten_glyph(g, scale, sr, segs, &nsegs, dots, &ndots);

    int x0 = 0, y0 = 0, bw = 0, bh = 0;
    if (nsegs > 0 || ndots > 0) {
        float minx = 1e9f, miny = 1e9f, maxx = -1e9f, maxy = -1e9f;
        for (int i = 0; i < nsegs; i++) {
            if (segs[i].minx < minx) minx = segs[i].minx;
            if (segs[i].maxx > maxx) maxx = segs[i].maxx;
            if (segs[i].miny < miny) miny = segs[i].miny;
            if (segs[i].maxy > maxy) maxy = segs[i].maxy;
        }
        float pad = sr + 1.5f;
        minx -= pad; miny -= pad; maxx += pad; maxy += pad;
        for (int i = 0; i < ndots; i++) {
            float dp = dots[i].r + 1.5f;
            if (dots[i].cx - dp < minx) minx = dots[i].cx - dp;
            if (dots[i].cx + dp > maxx) maxx = dots[i].cx + dp;
            if (dots[i].cy - dp < miny) miny = dots[i].cy - dp;
            if (dots[i].cy + dp > maxy) maxy = dots[i].cy + dp;
        }
        x0 = (int)(minx < 0.0f ? (minx - 1.0f) : minx);
        y0 = (int)(miny < 0.0f ? (miny - 1.0f) : miny);
        int x1 = (int)(maxx + 1.0f);
        int y1 = (int)(maxy + 1.0f);
        bw = x1 - x0;
        bh = y1 - y0;
        if (bw < 0) bw = 0;
        if (bh < 0) bh = 0;
    }

    uint32_t need = (uint32_t)bw * (uint32_t)bh;
    if (need > BANK_BYTES) return NULL;
    if (g_bank_used[g_active_bank] + need > BANK_BYTES ||
            g_bank_entries[g_active_bank] >= CACHE_SLOTS / 2u ||
            g_cache_count >= (CACHE_SLOTS * 3u) / 4u) {
        flip_cache_bank();
        if (g_cache_count >= (CACHE_SLOTS * 3u) / 4u) ui_font_cache_reset();
    }

    uint8_t bank = g_active_bank;
    uint32_t off = g_bank_used[bank];
    uint8_t *alpha_buf = g_arena[bank] + off;
    g_bank_used[bank] += need;

    float cutoff = sr + 0.55f;
    float cutoff_d2 = cutoff * cutoff;
    for (int py = 0; py < bh; py++) {
        float fy = (float)(y0 + py) + 0.5f;
        for (int px = 0; px < bw; px++) {
            float fx = (float)(x0 + px) + 0.5f;
            float min_sd = 1e9f;
            if (nsegs > 0) {
                float min_d2 = cutoff_d2;
                for (int i = 0; i < nsegs; i++) {
                    const Seg2 *s = &segs[i];
                    if (fx < s->minx - cutoff || fx > s->maxx + cutoff ||
                            fy < s->miny - cutoff || fy > s->maxy + cutoff) continue;
                    float d2 = dist_sq_seg(fx, fy, s);
                    if (d2 < min_d2) min_d2 = d2;
                }
                if (min_d2 < cutoff_d2) min_sd = sqrtf_exact(min_d2) - sr;
            }
            for (int i = 0; i < ndots; i++) {
                float dx = fx - dots[i].cx;
                float dy = fy - dots[i].cy;
                float d2 = dx * dx + dy * dy;
                float dc = dots[i].r + 0.55f;
                if (d2 >= dc * dc) continue;
                float sd = sqrtf_exact(d2) - dots[i].r;
                if (sd < min_sd) min_sd = sd;
            }
            float cov = min_sd < 0.5f ? clampf_aa(0.5f - min_sd, 0.0f, 1.0f) : 0.0f;
            alpha_buf[(uint32_t)py * (uint32_t)bw + (uint32_t)px] = (uint8_t)(cov * 255.0f + 0.5f);
        }
    }

    slot = hash_key(key);
    for (unsigned probe = 0; probe < CACHE_SLOTS; probe++) {
        CacheEntry *e = &g_cache[(slot + probe) & (CACHE_SLOTS - 1u)];
        if (!e->used) {
            e->key = key;
            e->offset = off;
            e->ox = (int16_t)x0;
            e->oy = (int16_t)y0;
            e->bw = (uint16_t)bw;
            e->bh = (uint16_t)bh;
            e->adv_px = adv_px;
            e->bank = bank;
            e->used = true;
            g_cache_count++;
            g_bank_entries[bank]++;
            return e;
        }
    }
    return NULL;
}

static int char_advance_px(char ch, int px_h, bool tabular) {
    if (ch < 32 || ch > 126) ch = '?';
    int adv_units = GLYPHS[(unsigned char)ch - 32].adv;
    if (tabular) {
        if (ch >= '0' && ch <= '9') adv_units = TABULAR_DIGIT_ADV;
        else if (ch == ':') adv_units = TABULAR_COLON_ADV;
    }
    return (int)((float)adv_units * ((float)px_h / 100.0f) + 0.5f);
}

static void blit_glyph(UiSurface *dst, int gx, int gy, const CacheEntry *e, UiRgb col, uint8_t alpha) {
    if (!dst || !dst->fb || !e || e->bw == 0 || e->bh == 0 || alpha == 0) return;
    const uint8_t *src = g_arena[e->bank] + e->offset;
    int x_base = gx + e->ox;
    int y_base = gy + e->oy;
    int y0 = y_base < 0 ? -y_base : 0;
    int y1 = (y_base + e->bh > dst->h) ? (dst->h - y_base) : e->bh;
    int x0 = x_base < 0 ? -x_base : 0;
    int x1 = (x_base + e->bw > dst->w) ? (dst->w - x_base) : e->bw;
    uint32_t opaque_px = (uint32_t)col.r | ((uint32_t)col.g << 8) | ((uint32_t)col.b << 16) | 0xFF000000u;

    for (int py = y0; py < y1; py++) {
        uint32_t *drow = dst->fb + (y_base + py) * dst->stride;
        const uint8_t *srow = src + (uint32_t)py * e->bw;
        for (int px = x0; px < x1; px++) {
            uint32_t ga = srow[px];
            if (ga == 0u) continue;
            uint32_t a = (alpha == 255u) ? ga : ((ga * alpha + 127u) / 255u);
            if (a == 0u) continue;
            if (a == 255u) {
                drow[x_base + px] = opaque_px;
                continue;
            }
            uint32_t bg = drow[x_base + px];
            uint32_t br = bg & 0xFFu, bg_c = (bg >> 8) & 0xFFu, bb = (bg >> 16) & 0xFFu;
            uint32_t inv = 255u - a;
            uint32_t r = (col.r * a + br * inv + 127u) / 255u;
            uint32_t g = (col.g * a + bg_c * inv + 127u) / 255u;
            uint32_t b = (col.b * a + bb * inv + 127u) / 255u;
            drow[x_base + px] = r | (g << 8) | (b << 16) | 0xFF000000u;
        }
    }
}

int ui_font_measure(const char *text, int px_h, UiFontWeight weight, bool tabular) {
    (void)weight;
    if (!text || px_h <= 0) return 0;
    int total = 0;
    for (int i = 0; text[i] && i < MAX_TEXT_CHARS; i++) {
        total += char_advance_px(text[i], px_h, tabular);
    }
    return total;
}

void ui_font_draw(UiSurface *dst, int x, int y, const char *text, int px_h,
                  UiFontWeight weight, UiRgb col, uint8_t alpha, int max_px, bool tabular) {
    if (!dst || !dst->fb || !text || px_h <= 0 || alpha == 0) return;
    int cx = x;
    bool truncated = max_px > 0 && ui_font_measure(text, px_h, weight, tabular) > max_px;
    int ellipsis_w = truncated ? ui_font_measure("...", px_h, weight, false) : 0;
    for (int i = 0; text[i] && i < MAX_TEXT_CHARS; i++) {
        int adv = char_advance_px(text[i], px_h, tabular);
        if (truncated && ellipsis_w <= max_px && (cx - x) + adv + ellipsis_w > max_px) {
            ui_font_draw(dst, cx, y, "...", px_h, weight, col, alpha, 0, false);
            return;
        }
        if (max_px > 0 && (cx - x) + adv > max_px) return;
        const CacheEntry *e = lookup_or_rasterize(text[i], px_h, weight);
        if (e) {
            int dx = tabular ? ((adv - (int)e->adv_px) / 2) : 0;
            blit_glyph(dst, cx + dx, y, e, col, alpha);
        }
        cx += adv;
    }
}

void ui_font_draw_centered(UiSurface *dst, int cx, int y, const char *text, int px_h,
                           UiFontWeight weight, UiRgb col, uint8_t alpha, bool tabular) {
    int w = ui_font_measure(text, px_h, weight, tabular);
    ui_font_draw(dst, cx - w / 2, y, text, px_h, weight, col, alpha, 0, tabular);
}

void ui_font_draw_wrapped(UiSurface *dst, int x, int y, int max_w, int max_lines, int line_h,
                          const char *text, int px_h, UiFontWeight weight,
                          UiRgb col, uint8_t alpha, bool centered) {
    if (!dst || !text || max_w <= 0 || max_lines <= 0 || px_h <= 0 || alpha == 0) return;
    size_t len = strlen(text);
    if (len > MAX_TEXT_CHARS) len = MAX_TEXT_CHARS;
    size_t pos = 0;
    for (int line_i = 0; line_i < max_lines && pos < len; line_i++) {
        while (pos < len && text[pos] == ' ') pos++;
        if (pos >= len) break;
        size_t best_end = pos;
        size_t last_space = 0;
        int cur_w = 0;
        for (size_t i = pos; i < len; i++) {
            int adv = char_advance_px(text[i], px_h, false);
            if (cur_w + adv > max_w && i > pos) break;
            cur_w += adv;
            best_end = i + 1;
            if (text[i] == ' ') last_space = i;
        }
        size_t take = best_end - pos;
        if (best_end < len && line_i + 1 < max_lines && last_space > pos) {
            take = last_space - pos;
        }
        char line[160];
        if (take >= sizeof(line)) take = sizeof(line) - 1;
        memcpy(line, text + pos, take);
        line[take] = '\0';
        if (line_i + 1 == max_lines && pos + take < len) {
            int ell_w = ui_font_measure("...", px_h, weight, false);
            int lw = ui_font_measure(line, px_h, weight, false);
            while (take > 0 && (lw + ell_w > max_w || take + 3 >= sizeof(line))) {
                take--;
                lw -= char_advance_px(line[take], px_h, false);
                line[take] = '\0';
            }
            while (take > 0 && line[take - 1] == ' ') {
                take--;
                line[take] = '\0';
            }
            if (take + 3 < sizeof(line)) {
                line[take] = '.';
                line[take + 1] = '.';
                line[take + 2] = '.';
                line[take + 3] = '\0';
            }
        }
        if (centered) {
            ui_font_draw_centered(dst, x + max_w / 2, y + line_i * line_h, line, px_h, weight, col, alpha, false);
        } else {
            ui_font_draw(dst, x, y + line_i * line_h, line, px_h, weight, col, alpha, max_w, false);
        }
        pos += take;
    }
}
