#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "workout.h"

bool haptics_init(void);
void haptics_exit(void);
bool haptics_active(void);
void haptics_play(WorkoutCue cue, uint64_t now_ms);
void haptics_tick(uint64_t now_ms);
