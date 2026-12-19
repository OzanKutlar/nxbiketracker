#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "workout.h"

bool sound_init(void);
void sound_exit(void);
bool sound_active(void);
void sound_play(WorkoutCue cue, uint64_t now_ms);
void sound_tick(uint64_t now_ms);
