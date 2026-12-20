#include "heartrate.h"
#include <string.h>

enum {
    MARGIN = 12,
    N_MAX = HR_WINDOW - 2 * MARGIN,
    N_MIN = 90,
    OVERLAP_MIN = 36,
    WAVE_MIN_SAMPLES = 6,
    MAX_LAG = 38,
    CORR_LIMIT = 3 * MAX_LAG + 10,
    HR_CHECK_STEP = 8,
};

static void linearize_trace(const HeartReading *h, float *dst) {
    unsigned head = h->head % HR_WINDOW;
    unsigned first = HR_WINDOW - head;
    if (first >= h->count) {
        memcpy(dst, h->trace + head, h->count * sizeof(float));
    } else {
        memcpy(dst, h->trace + head, first * sizeof(float));
        memcpy(dst + first, h->trace, (h->count - first) * sizeof(float));
    }
}

static float local_change(const float *p) {
    float sum = 0;
    // Subtract first to retain small changes riding on a large DC offset.
    for (int j = -MARGIN; j <= MARGIN; ++j) sum += p[j] - p[0];
    // Five-tap binomial smoothing, relative to the center sample.
    float near = (p[-1] - p[0]) + (p[1] - p[0]);
    float far = (p[-2] - p[0]) + (p[2] - p[0]);
    float smooth = (4.0f * near + far) / 16.0f;
    return smooth - sum / (2 * MARGIN + 1);
}

// Subtract a local linear fit before smoothing so trailing live samples
// show heartbeat motion immediately without lag or baseline drift bias.
static float edge_change(const float *linear, unsigned count, unsigned idx) {
    unsigned lo = 0, hi = count - 1;
    if (count > 2 * MARGIN + 1) {
        if (idx < MARGIN) hi = 2 * MARGIN;
        else if (idx + MARGIN >= count) lo = count - 1 - 2 * MARGIN;
        else { lo = idx - MARGIN; hi = idx + MARGIN; }
    }
    float p0 = linear[idx];
    float m = (float)(hi - lo + 1);
    float sum_t = 0.0f, sum_y = 0.0f, sum_tt = 0.0f, sum_ty = 0.0f;
    for (unsigned k = lo; k <= hi; ++k) {
        float t = (float)((int)k - (int)idx);
        float y = linear[k] - p0;
        sum_t += t;
        sum_y += y;
        sum_tt += t * t;
        sum_ty += t * y;
    }
    float t_mean = sum_t / m;
    float y_mean = sum_y / m;
    float var_t = sum_tt - m * t_mean * t_mean;
    float cov_ty = sum_ty - m * t_mean * y_mean;
    float slope = var_t > 1e-6f ? (cov_ty / var_t) : 0.0f;
    float intercept = y_mean - slope * t_mean;
    float res[5];
    for (int d = -2; d <= 2; ++d) {
        int k = (int)idx + d;
        if (k < 0) k = 0;
        else if ((unsigned)k >= count) k = (int)count - 1;
        res[d + 2] = (linear[k] - p0) - (intercept + slope * (float)(k - (int)idx));
    }
    return (res[0] + 4.0f * res[1] + 6.0f * res[2] + 4.0f * res[3] + res[4]) / 16.0f;
}

unsigned heart_wave(const HeartReading *h, float *out, unsigned capacity) {
    if (!h || !out || capacity == 0 || h->count < WAVE_MIN_SAMPLES || h->count > HR_WINDOW) return 0;
    float linear[HR_WINDOW];
    linearize_trace(h, linear);
    unsigned n = h->count < capacity ? h->count : capacity;
    unsigned first = h->count - n;
    for (unsigned i = 0; i < n; ++i) {
        unsigned idx = first + i;
        if (idx >= MARGIN && idx + MARGIN < h->count) out[i] = local_change(linear + idx);
        else out[i] = edge_change(linear, h->count, idx);
    }
    return n;
}

// Symmetric smoothing and local mean subtraction remove slow lighting drift.
static bool filter_signal_n(const float *raw, float *signal, unsigned n) {
    float energy = 0, mean = 0, peak = 0;
    for (unsigned i = 0; i < n; ++i) {
        const float *p = raw + i + MARGIN;
        float x = local_change(p);
        signal[i] = x;
        mean += p[0];
        energy += x * x;
        if (x * x > peak) peak = x * x;
    }
    mean /= (float)n;
    energy /= (float)n;
    // Reject black, effectively flat, large movement and isolated spikes.
    return mean > 0 && energy > mean * mean * 1e-8f &&
           energy < mean * mean * 0.0064f && peak < 16 * energy;
}

static float correlation_n(const float *x, unsigned n, int lag) {
    float cross = 0, power = 0;
    for (unsigned i = (unsigned)lag; i < n; ++i) {
        float a = x[i], b = x[i - (unsigned)lag];
        cross += a * b;
        power += a * a + b * b;
    }
    return power > 0 ? 2 * cross / power : 0;
}

static unsigned estimate_n(const float *raw, unsigned count) {
    if (count < 2 * MARGIN + N_MIN || count > HR_WINDOW) return 0;
    unsigned n = count - 2 * MARGIN;
    float x[N_MAX], c[CORR_LIMIT + 1];
    if (!filter_signal_n(raw, x, n)) return 0;
    int max_corr = (int)n - OVERLAP_MIN;
    if (max_corr > CORR_LIMIT) max_corr = CORR_LIMIT;
    if (max_corr < 25) return 0;
    c[0] = 1.0f;
    for (int i = 1; i <= max_corr; ++i) c[i] = correlation_n(x, n, i);

    int max_i = (max_corr - 5) / 3;
    if (max_i > MAX_LAG) max_i = MAX_LAG;
    // Confirm the first plausible peak over two more cycles. If it is too
    // weak, don't fall through to a multiple and report a slower pulse.
    for (int i = 3; i <= max_i; ++i) {
        if (c[i] < 0.48f || c[i] < c[i - 1] || c[i] <= c[i + 1] || c[i / 2] > -0.15f) continue;
        if (i < 7) return 0;
        float period = (float)i;
        for (int cycle = 1; cycle <= 3; ++cycle) {
            int center = (int)(period * cycle + 0.5f);
            if (center < 3 || center + 3 > max_corr) return 0;
            int lag = center;
            if (cycle > 1) {
                for (int j = center - 2; j <= center + 2; ++j)
                    if (c[j] > c[lag]) lag = j;
            }
            if (c[lag] < 0.48f || c[lag - 1] > c[lag] || c[lag + 1] > c[lag]) return 0;
            float curve = 2 * c[lag] - c[lag - 1] - c[lag + 1];
            if (curve < 0.0001f) return 0;
            float sub = 0.5f * (c[lag + 1] - c[lag - 1]) / curve;
            float peak = c[lag] + 0.5f * sub * sub * curve;
            if (cycle == 1 && peak < 0.68f) return 0;
            period = (lag + sub) / cycle;
        }
        unsigned bpm = (unsigned)(60.0f * HR_HZ / period + 0.5f);
        return bpm >= PULSE_MIN_BPM && bpm <= PULSE_MAX_BPM ? bpm : 0;
    }
    return 0;
}

static void evaluate(HeartReading *h) {
    float linear[HR_WINDOW];
    linearize_trace(h, linear);
    unsigned bpm = estimate_n(linear, h->count);
    if (!bpm) {
        h->status = HR_WEAK;
        h->confirmations = 0;
        return;
    }
    if (h->candidate > bpm + 5 || bpm > h->candidate + 5) h->confirmations = 0;
    h->candidate = bpm;
    h->status = HR_STEADY;
    if (++h->confirmations >= 3) {
        h->bpm = bpm;
        h->status = HR_OK;
    }
}

static void append(HeartReading *h, float value) {
    if (h->count == HR_WINDOW) {
        h->trace[h->head % HR_WINDOW] = value;
        h->head = (h->head + 1u) % HR_WINDOW;
    } else {
        h->trace[(h->head + h->count) % HR_WINDOW] = value;
        ++h->count;
    }
    ++h->since_check;
    if (h->count >= 2 * MARGIN + N_MIN && h->since_check >= HR_CHECK_STEP) {
        h->since_check = 0;
        evaluate(h);
    }
}

void heart_feed(HeartReading *h, uint64_t ms, float value) {
    if (!h || h->status == HR_OK || (h->samples && ms <= h->last_ms)) return;
    if (!(value >= 0 && value <= 65535)) {
        h->head = h->count = h->confirmations = h->since_check = h->candidate = 0;
        h->status = HR_WEAK;
        return;
    }
    uint64_t dt = ms - h->last_ms;
    float change = value - h->raw;
    bool moved = change > h->raw * 0.18f || change < -h->raw * 0.18f;
    if (!h->count || dt > 200 || moved || value == 0) {
        h->head = h->count = h->confirmations = h->since_check = h->candidate = 0;
        h->status = value > 0 ? HR_COLLECT : HR_WAIT;
        h->next_ms = ms + 1000 / HR_HZ;
        append(h, value);
    } else {
        // Bridge a single delayed frame. Longer gaps reset the window.
        // The camera also rejects persistently low source frame rates.
        for (int j = 0; j < 5 && h->next_ms <= ms && h->status != HR_OK; ++j) {
            float mix = (float)(h->next_ms - h->last_ms) / (float)dt;
            append(h, h->raw + mix * change);
            h->next_ms += 1000 / HR_HZ;
        }
    }
    h->samples++;
    h->last_ms = ms;
    h->raw = value;
}

const char *heart_message(HeartStatus state) {
    switch (state) {
    case HR_IDLE: return "Ready to test";
    case HR_WAIT: return "Cover the IR window on the right Joy-Con";
    case HR_COLLECT: return "Reading heartbeat - hold still";
    case HR_WEAK: return "Weak signal - adjust your fingertip";
    case HR_STEADY: return "Pulse found - locking BPM";
    case HR_OK: return "Pulse detected";
    case HR_LOOKING: return "Looking for a right Joy-Con";
    case HR_STARTING: return "Starting the IR camera";
    case HR_UNAVAILABLE: return "No right Joy-Con found by the app";
    case HR_NO_FRAMES: return "Controller found - no IR frames";
    case HR_STALLED: return "IR frames stopped - retry";
    case HR_FIRMWARE: return "Controller firmware update needed";
    case HR_UNSUPPORTED: return "Controller reports no IR support";
    case HR_DISCONNECTED: return "Right Joy-Con disconnected";
    case HR_ERROR: return "IR service error - see test details";
    case HR_TIMEOUT: return "No stable pulse - reposition and retry";
    case HR_CANCELLED: return "Check stopped";
    default: return "No reading";
    }
}
