#pragma once
#include <stdint.h>
#include "calories.h"

enum { HR_HZ = 25, HR_WINDOW = HR_HZ * 8, HR_TIMEOUT_MS = 15000 };
typedef enum {
    HR_IDLE, HR_WAIT, HR_COLLECT, HR_WEAK, HR_STEADY, HR_OK,
    HR_LOOKING, HR_STARTING, HR_UNAVAILABLE, HR_ERROR, HR_TIMEOUT, HR_CANCELLED,
    HR_NO_FRAMES, HR_STALLED, HR_FIRMWARE, HR_UNSUPPORTED, HR_DISCONNECTED
} HeartStatus;

typedef struct {
    HeartStatus status;
    uint64_t last_ms, next_ms;
    float raw, trace[HR_WINDOW];
    unsigned samples, head, count, since_check, candidate, confirmations, bpm;
    uint32_t error;
} HeartReading;

// Push only distinct frames, timestamped with the same monotonic clock.
void heart_feed(HeartReading *h, uint64_t ms, float intensity);
// Produce centered, smoothed samples for the display only. The estimator
// evaluates unscaled data and never infers a beat from the plot.
unsigned heart_wave(const HeartReading *h, float *out, unsigned capacity);
const char *heart_message(HeartStatus state);
