#pragma once
#include <stddef.h>
#include <stdint.h>
#include "workout.h"

// Pure-C offline PCM synthesizer (48 kHz mono int16, no libm dependency).
#define SOUND_SYNTH_RATE 48000
#define SOUND_SYNTH_MAX_MS 950
#define SOUND_SYNTH_MAX_FRAMES (SOUND_SYNTH_RATE * SOUND_SYNTH_MAX_MS / 1000)

size_t sound_synth_frames(WorkoutCue cue);
size_t sound_synth_render(WorkoutCue cue, int16_t *out, size_t cap);
