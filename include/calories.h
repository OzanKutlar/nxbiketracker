#pragma once
#include <stdbool.h>
#include <stdint.h>

enum {
    PULSE_MIN_BPM = 40, PULSE_MAX_BPM = 210,
    PULSE_INTERVAL_MS = 60000, PULSE_VALID_MS = 120000,
    PROFILE_MIN_AGE = 18, PROFILE_MAX_AGE = 100,
    PROFILE_MIN_KG = 30, PROFILE_MAX_KG = 300
};

typedef enum { FORMULA_UNSET, FORMULA_FEMALE, FORMULA_MALE } CalorieFormula;
typedef struct {
    bool enabled;
    CalorieFormula formula;
    uint16_t age, kg;  // zero means not entered
} PulseProfile;

typedef struct {
    uint32_t kcal_tenths, covered_sec;
    uint16_t mean_bpm, peak_bpm, readings;
} PulseSummary;

typedef struct {
    uint64_t next_ms, accepted_ms, covered_ms;
    uint32_t bpm_sum;
    uint16_t bpm, peak_bpm, readings;
    double kcal, kcal_per_min;
} RidePulse;

bool calories_ready(const PulseProfile *profile);
double calories_rate(const PulseProfile *profile, unsigned bpm);
bool pulse_take_prompt(RidePulse *ride, uint64_t active_ms);
bool pulse_record(RidePulse *ride, const PulseProfile *profile, unsigned bpm, uint64_t active_ms);
bool pulse_current(const RidePulse *ride, uint64_t active_ms);
void pulse_advance(RidePulse *ride, uint64_t active_ms, uint64_t step_ms);
PulseSummary pulse_summary(const RidePulse *ride);
