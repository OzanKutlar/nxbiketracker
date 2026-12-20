#include "sound.h"
#include "sound_synth.h"
#include <switch.h>
#include <stdint.h>
#include <string.h>

enum {
    SOUND_MAX_CHANNELS = 6,
    CUE_SLOTS = WORKOUT_CUE_COUNT - 1,
    CUE_BYTES_MAX = SOUND_SYNTH_MAX_FRAMES * SOUND_MAX_CHANNELS * (int)sizeof(int16_t),
    CUE_BUFFER_SIZE = (CUE_BYTES_MAX + 0xFFF) & ~0xFFF,
    CUE_SAMPLES = CUE_BUFFER_SIZE / (int)sizeof(int16_t),
    RELEASE_DRAIN_MAX = 16,
    SOUND_IDLE_STOP_MS = 2000,
};

_Static_assert(CUE_BYTES_MAX <= CUE_BUFFER_SIZE, "cue must fit buffer");
_Static_assert(CUE_BUFFER_SIZE % 0x1000 == 0, "audout buffers must be page sized");

typedef struct {
    AudioOutBuffer out;
    bool ready;
    bool in_flight;
} CueBuf;

static int16_t cue_pcm[CUE_SLOTS][CUE_SAMPLES] __attribute__((aligned(0x1000)));
static CueBuf cue_bufs[CUE_SLOTS];
static bool audio_ready;
static bool audio_started;
static unsigned active_channels;
static uint8_t active_volume = SOUND_VOL_HIGH;
static uint8_t target_volume = SOUND_VOL_HIGH;
static unsigned in_flight_count;
static bool idle_armed;
static uint64_t idle_since_ms;

static uint8_t clamp_volume(uint8_t volume) {
    if (volume < SOUND_VOL_LOW) return SOUND_VOL_LOW;
    return volume > SOUND_VOL_HIGH ? SOUND_VOL_HIGH : volume;
}

static void scale_mono(int16_t *samples, size_t frames, uint8_t volume) {
    static const int32_t GAIN_PCT[4] = {0, 30, 60, 100};
    if (volume >= SOUND_VOL_HIGH) return;
    int32_t pct = GAIN_PCT[clamp_volume(volume)];
    for (size_t i = 0; i < frames; i++) {
        samples[i] = (int16_t)(((int32_t)samples[i] * pct) / 100);
    }
}

static void expand_channels(int16_t *samples, size_t frames, unsigned channels) {
    if (channels < 2u) return;
    for (size_t n = frames; n > 0; n--) {
        int16_t s = samples[n - 1];
        size_t base = (n - 1) * channels;
        samples[base] = s;
        samples[base + 1] = s;
        for (unsigned c = 2u; c < channels; c++) samples[base + c] = 0;
    }
}

static void prepare_cue(WorkoutCue cue, unsigned channels, uint8_t volume) {
    unsigned idx = (unsigned)(cue - 1);
    int16_t *data = cue_pcm[idx];
    CueBuf *slot = &cue_bufs[idx];
    memset(data, 0, sizeof(cue_pcm[0]));
    memset(slot, 0, sizeof(*slot));
    size_t frames = sound_synth_render(cue, data, SOUND_SYNTH_MAX_FRAMES);
    if (frames == 0) return;
    scale_mono(data, frames, volume);
    expand_channels(data, frames, channels);
    slot->out.buffer = data;
    slot->out.buffer_size = sizeof(cue_pcm[0]);
    slot->out.data_size = frames * channels * sizeof(int16_t);
    slot->out.data_offset = 0;
    armDCacheFlush(data, sizeof(cue_pcm[0]));
    slot->ready = true;
}

static void apply_pending_volume(void) {
    if (!audio_ready || in_flight_count > 0 || active_volume == target_volume) return;
    active_volume = target_volume;
    for (int c = WORKOUT_CUE_NONE + 1; c < WORKOUT_CUE_COUNT; c++) {
        prepare_cue((WorkoutCue)c, active_channels, active_volume);
    }
}

static bool format_supported(void) {
    u32 channels = audoutGetChannelCount();
    return audoutGetSampleRate() == SOUND_SYNTH_RATE && channels > 0 &&
           channels <= SOUND_MAX_CHANNELS && audoutGetPcmFormat() == PcmFormat_Int16;
}

bool sound_init(void) {
    if (audio_ready) return true;
    if (R_FAILED(audoutInitialize())) return false;
    if (!format_supported() || R_FAILED(audoutStartAudioOut())) {
        audoutExit();
        return false;
    }
    (void)audoutStopAudioOut();
    active_channels = audoutGetChannelCount();
    active_volume = clamp_volume(target_volume);
    for (int c = WORKOUT_CUE_NONE + 1; c < WORKOUT_CUE_COUNT; c++) {
        prepare_cue((WorkoutCue)c, active_channels, active_volume);
    }
    audio_ready = true;
    audio_started = false;
    in_flight_count = 0;
    idle_armed = false;
    idle_since_ms = 0;
    return true;
}

void sound_exit(void) {
    if (!audio_ready) return;
    if (audio_started) (void)audoutStopAudioOut();
    audoutExit();
    audio_ready = false;
    audio_started = false;
    in_flight_count = 0;
    idle_armed = false;
    idle_since_ms = 0;
    for (unsigned i = 0; i < CUE_SLOTS; i++) cue_bufs[i].in_flight = false;
}

bool sound_active(void) { return audio_ready; }

void sound_set_volume(uint8_t volume) {
    target_volume = clamp_volume(volume);
    apply_pending_volume();
}

static void mark_released(const AudioOutBuffer *released) {
    for (unsigned i = 0; i < CUE_SLOTS; i++) {
        if (released == &cue_bufs[i].out && cue_bufs[i].in_flight) {
            cue_bufs[i].in_flight = false;
            if (in_flight_count > 0) in_flight_count--;
            return;
        }
    }
}

static void drain_released(uint64_t now_ms) {
    if (!audio_ready || in_flight_count == 0) return;
    for (unsigned pass = 0; pass < RELEASE_DRAIN_MAX && in_flight_count > 0; pass++) {
        AudioOutBuffer *released = NULL;
        u32 count = 0;
        if (R_FAILED(audoutGetReleasedAudioOutBuffer(&released, &count)) || count == 0 || !released)
            break;
        mark_released(released);
    }
    if (in_flight_count == 0) {
        idle_armed = true;
        idle_since_ms = now_ms;
        apply_pending_volume();
    }
}

void sound_tick(uint64_t now_ms) {
    if (!audio_ready) return;
    if (in_flight_count > 0) drain_released(now_ms);
    if (audio_started && in_flight_count == 0 && idle_armed && now_ms >= idle_since_ms &&
            (now_ms - idle_since_ms) >= (uint64_t)SOUND_IDLE_STOP_MS) {
        (void)audoutStopAudioOut();
        audio_started = false;
        idle_armed = false;
    }
}

void sound_play(WorkoutCue cue, uint64_t now_ms) {
    if (!audio_ready || cue <= WORKOUT_CUE_NONE || cue >= WORKOUT_CUE_COUNT) return;
    if (in_flight_count > 0) drain_released(now_ms);
    apply_pending_volume();
    CueBuf *slot = &cue_bufs[cue - 1];
    if (!slot->ready || slot->in_flight) return;
    if (!audio_started) {
        if (R_FAILED(audoutStartAudioOut())) return;
        audio_started = true;
    }
    if (R_SUCCEEDED(audoutAppendAudioOutBuffer(&slot->out))) {
        slot->in_flight = true;
        in_flight_count++;
        idle_armed = false;
    }
}
