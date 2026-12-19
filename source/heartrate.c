#include "heartrate.h"
#include <string.h>

enum { MARGIN = 12, N = HR_WINDOW - 2 * MARGIN, MAX_LAG = 38 };

// Symmetric smoothing and local mean subtraction remove slow lighting drift.
static bool filter_signal(const float *raw, float *signal) {
    float energy = 0, mean = 0, peak = 0;
    for (int i = 0; i < N; ++i) {
        float sum = 0;
        for (int j = 0; j <= 2 * MARGIN; ++j) sum += raw[i + j];
        const float *p = raw + i + MARGIN;
        float x = (p[-1] + 2 * p[0] + p[1]) * 0.25f - sum / (2 * MARGIN + 1);
        signal[i] = x;
        mean += p[0];
        energy += x * x;
        if (x * x > peak) peak = x * x;
    }
    mean /= N;
    energy /= N;
    // Reject black, effectively flat, large movement and isolated spikes.
    return mean > 0 && energy > mean * mean * 1e-8f &&
           energy < mean * mean * 0.0064f && peak < 16 * energy;
}

static float correlation(const float *x, int lag) {
    float cross = 0, power = 0;
    for (int i = lag; i < N; ++i) {
        float a = x[i], b = x[i - lag];
        cross += a * b;
        power += a * a + b * b;
    }
    return power > 0 ? 2 * cross / power : 0;
}

static unsigned estimate(const float *raw) {
    float x[N], c[MAX_LAG + 2];
    if (!filter_signal(raw, x)) return 0;
    for (int i = 0; i <= MAX_LAG + 1; ++i) c[i] = correlation(x, i);

    // Prefer the first strong periodic peak to its multiples. The negative
    // half-cycle check rejects a high correlation caused only by slow drift.
    for (int i = 3; i <= MAX_LAG; ++i) {
        if (c[i] < 0.68f || c[i] < c[i - 1] || c[i] <= c[i + 1] || c[i / 2] > -0.15f) continue;
        // A faster fundamental could otherwise appear as a slower harmonic.
        if (i < 7) return 0;
        float curve = 2 * c[i] - c[i - 1] - c[i + 1];
        if (curve < 0.0001f) continue;
        float period = i + 0.5f * (c[i + 1] - c[i - 1]) / curve;
        unsigned bpm = (unsigned)(60.0f * HR_HZ / period + 0.5f);
        return bpm >= PULSE_MIN_BPM && bpm <= PULSE_MAX_BPM ? bpm : 0;
    }
    return 0;
}

static void evaluate(HeartReading *h) {
    unsigned bpm = estimate(h->trace);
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
        memmove(h->trace, h->trace + 1, (HR_WINDOW - 1) * sizeof(float));
        --h->count;
    }
    h->trace[h->count++] = value;
    ++h->since_check;
    if (h->count == HR_WINDOW && h->since_check >= HR_HZ) {
        h->since_check = 0;
        evaluate(h);
    }
}

void heart_feed(HeartReading *h, uint64_t ms, float value) {
    if (!h || h->status == HR_OK || (h->samples && ms <= h->last_ms)) return;
    if (!(value >= 0 && value <= 65535)) {
        h->count = h->confirmations = h->since_check = 0;
        h->status = HR_WEAK;
        return;
    }
    uint64_t dt = ms - h->last_ms;
    float change = value - h->raw;
    bool moved = change > h->raw * 0.18f || change < -h->raw * 0.18f;
    if (!h->count || dt > 125 || moved || value == 0) {
        h->count = h->confirmations = h->since_check = 0;
        h->status = value > 0 ? HR_COLLECT : HR_WAIT;
        h->next_ms = ms + 1000 / HR_HZ;
        append(h, value);
    } else {
        // A gap longer than 125 ms resets the window above. At most four
        // interpolated samples are needed for a shorter UI frame delay.
        for (int j = 0; j < 4 && h->next_ms <= ms && h->status != HR_OK; ++j) {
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
    case HR_COLLECT: return "Reading IR light - hold still";
    case HR_WEAK: return "Weak signal - adjust your fingertip";
    case HR_STEADY: return "Checking pulse consistency";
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
