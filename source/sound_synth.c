#include "sound_synth.h"
#include <stdlib.h>
#include <string.h>

enum {
    RATE = SOUND_SYNTH_RATE,
    FADE_IN_FRAMES = 24,
    FADE_OUT_FRAMES = 960,
};

#define PEAK_LEVEL 11000.0f
#define PI_F 3.14159265f
#define TWO_PI_F 6.28318531f
#define HALF_PI_F 1.57079633f
#define MAX_PARTIAL_HZ ((float)RATE * 0.45f)

typedef struct {
    float start;
    float freq;
    float gain;
    float attack;
    float decay_tau;
    float damp_at;
    float damp_tau;
} TonePartial;

typedef void (*CueRenderFn)(float *out, size_t frames);

typedef struct {
    unsigned ms;
    CueRenderFn render;
} CueSpec;

static float sine_cycles(float phase) {
    float x = (phase < 0.5f ? phase : phase - 1.0f) * TWO_PI_F;
    if (x > HALF_PI_F) x = PI_F - x;
    else if (x < -HALF_PI_F) x = -PI_F - x;
    float x2 = x * x;
    return x * (1.0f + x2 * (-1.0f / 6.0f + x2 * (1.0f / 120.0f +
                x2 * (-1.0f / 5040.0f + x2 * (1.0f / 362880.0f)))));
}

static float wrap01(float x) {
    float w = x - (float)(int)x;
    return w < 0.0f ? w + 1.0f : w;
}

static float decay_mul(float tau) {
    if (tau <= 0.0f) return 1.0f;
    float x = 1.0f / (tau * (float)RATE);
    if (x > 0.5f) x = 0.5f;
    return 1.0f - x + 0.5f * x * x;
}

static size_t sec_to_frames(float seconds) {
    return seconds > 0.0f ? (size_t)(seconds * (float)RATE + 0.5f) : 0;
}

static float smoothstep(float t) { return t * t * (3.0f - 2.0f * t); }

static void add_tone(float *out, size_t frames, const TonePartial *p) {
    size_t start = sec_to_frames(p->start);
    if (start >= frames || p->freq <= 0.0f) return;
    size_t attack = sec_to_frames(p->attack);
    if (attack == 0) attack = 1;
    const size_t damp_at = p->damp_at > 0.0f ? sec_to_frames(p->damp_at) : frames;
    const float amp_mul = decay_mul(p->decay_tau);
    const float damp_mul = decay_mul(p->damp_tau);
    float freq = p->freq > MAX_PARTIAL_HZ ? MAX_PARTIAL_HZ : p->freq;
    float step = freq / (float)RATE;
    float amp = 1.0f, phase = 0.0f;
    for (size_t n = 0; n < frames - start; n++) {
        float env = amp * (n < attack ? smoothstep((float)n / (float)attack) : 1.0f);
        out[start + n] += p->gain * env * sine_cycles(phase);
        phase = wrap01(phase + step);
        amp *= amp_mul;
        if (n >= damp_at) amp *= damp_mul;
    }
}

static void add_chime_note(float *out, size_t frames, float start, float freq, float dur, float gain) {
    const TonePartial fund = {
        .start = start, .freq = freq, .gain = gain,
        .attack = 0.015f, .decay_tau = dur * 0.45f, .damp_at = dur, .damp_tau = 0.025f,
    };
    const TonePartial overtone = {
        .start = start, .freq = freq * 2.0f, .gain = gain * 0.14f,
        .attack = 0.008f, .decay_tau = dur * 0.22f, .damp_at = dur, .damp_tau = 0.02f,
    };
    add_tone(out, frames, &fund);
    add_tone(out, frames, &overtone);
}

// 880 Hz countdown ding (matches workout_tracker.html playDing).
static void render_ding(float *out, size_t frames) {
    add_chime_note(out, frames, 0.0f, 880.0f, 0.28f, 1.0f);
}

// Short rounded pluck for menu changes and quest rerolls.
static void render_soft_tick(float *out, size_t frames) {
    add_chime_note(out, frames, 0.0f, 659.25f, 0.065f, 0.85f);
    add_chime_note(out, frames, 0.008f, 987.77f, 0.04f, 0.24f);
}

// C5 -> E5 -> G5 ascending triad (matches playPhaseChange).
static void render_phase_change(float *out, size_t frames) {
    add_chime_note(out, frames, 0.00f, 523.25f, 0.22f, 0.80f);
    add_chime_note(out, frames, 0.14f, 659.25f, 0.22f, 0.85f);
    add_chime_note(out, frames, 0.28f, 783.99f, 0.40f, 1.00f);
}

// D5 -> A5 -> D6 bright side-quest alert (matches playEventChime).
static void render_event_chime(float *out, size_t frames) {
    add_chime_note(out, frames, 0.00f, 587.33f, 0.22f, 0.85f);
    add_chime_note(out, frames, 0.16f, 880.00f, 0.22f, 0.90f);
    add_chime_note(out, frames, 0.32f, 1174.66f, 0.48f, 1.00f);
}

// C5 -> E5 -> G5 -> C6 ride-complete fanfare.
static void render_complete(float *out, size_t frames) {
    add_chime_note(out, frames, 0.00f, 523.25f, 0.20f, 0.75f);
    add_chime_note(out, frames, 0.13f, 659.25f, 0.20f, 0.80f);
    add_chime_note(out, frames, 0.26f, 783.99f, 0.22f, 0.85f);
    add_chime_note(out, frames, 0.40f, 1046.50f, 0.48f, 1.00f);
}

static const CueSpec CUE_SPECS[WORKOUT_CUE_COUNT] = {
    [WORKOUT_CUE_NONE] = {0, NULL},
    [WORKOUT_CUE_DING] = {350, render_ding},
    [WORKOUT_CUE_SOFT_TICK] = {160, render_soft_tick},
    [WORKOUT_CUE_PHASE_CHANGE] = {740, render_phase_change},
    [WORKOUT_CUE_EVENT_CHIME] = {880, render_event_chime},
    [WORKOUT_CUE_COMPLETE] = {920, render_complete},
};

static void apply_edges(float *out, size_t frames) {
    size_t fin = frames < (size_t)FADE_IN_FRAMES ? frames : (size_t)FADE_IN_FRAMES;
    for (size_t i = 0; i < fin; i++) out[i] *= (float)i / (float)fin;
    size_t fout = frames < (size_t)FADE_OUT_FRAMES ? frames : (size_t)FADE_OUT_FRAMES;
    for (size_t i = 0; i < fout; i++) out[frames - 1 - i] *= (float)i / (float)fout;
}

static int16_t to_sample(float v) {
    float r = v >= 0.0f ? v + 0.5f : v - 0.5f;
    if (r > 32767.0f) r = 32767.0f;
    if (r < -32768.0f) r = -32768.0f;
    return (int16_t)r;
}

size_t sound_synth_frames(WorkoutCue cue) {
    if (cue <= WORKOUT_CUE_NONE || cue >= WORKOUT_CUE_COUNT || !CUE_SPECS[cue].render) return 0;
    size_t frames = (size_t)CUE_SPECS[cue].ms * RATE / 1000;
    return frames < SOUND_SYNTH_MAX_FRAMES ? frames : SOUND_SYNTH_MAX_FRAMES;
}

size_t sound_synth_render(WorkoutCue cue, int16_t *out, size_t cap) {
    size_t frames = sound_synth_frames(cue);
    if (!out || frames == 0 || cap == 0) return 0;
    if (frames > cap) frames = cap;
    float *mix_buf = (float *)calloc(frames, sizeof(float));
    if (!mix_buf) return 0;
    CUE_SPECS[cue].render(mix_buf, frames);
    apply_edges(mix_buf, frames);
    float peak = 0.0f;
    for (size_t i = 0; i < frames; i++) {
        float v = mix_buf[i] < 0.0f ? -mix_buf[i] : mix_buf[i];
        if (v > peak) peak = v;
    }
    if (!(peak > 1e-6f)) {
        free(mix_buf);
        return 0;
    }
    float scale = PEAK_LEVEL / peak;
    for (size_t i = 0; i < frames; i++) out[i] = to_sample(mix_buf[i] * scale);
    free(mix_buf);
    return frames;
}
