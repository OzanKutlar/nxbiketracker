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
typedef enum {
    HR_ZONE_UNKNOWN = 0,
    HR_ZONE_BELOW = 1,
    HR_ZONE_TARGET = 2,
    HR_ZONE_ABOVE = 3,
} HeartZone;

typedef struct {
    uint16_t low_bpm;
    uint16_t high_bpm;
} HeartZoneRange;

typedef struct {
    bool enabled;
    CalorieFormula formula;
    uint16_t age, kg;     // zero means not entered
    uint16_t default_bpm; // zero means not entered (assumed when !enabled)
} PulseProfile;

typedef struct {
    uint32_t kcal_tenths, covered_sec;
    uint16_t mean_bpm, peak_bpm, readings;
} PulseSummary;

typedef struct {
    uint64_t next_ms, accepted_ms, covered_ms;
    uint64_t bpm_covered_ms, bpm_weighted_ms;
    uint32_t bpm_sum;
    uint16_t bpm, peak_bpm, readings;
    bool assumed;
    double kcal, kcal_per_min;
} RidePulse;

bool calories_ready(const PulseProfile *profile);
double calories_rate(const PulseProfile *profile, unsigned bpm);
bool heart_zone2_range(const PulseProfile *profile, HeartZoneRange *out);
HeartZone heart_zone2_classify(const PulseProfile *profile, unsigned bpm);
const char *heart_zone2_label(HeartZone zone);
void pulse_init_ride(RidePulse *ride, const PulseProfile *profile);
bool pulse_take_prompt(RidePulse *ride, uint64_t active_ms);
bool pulse_record(RidePulse *ride, const PulseProfile *profile, unsigned bpm, uint64_t active_ms);
bool pulse_current(const RidePulse *ride, uint64_t active_ms);
void pulse_advance(RidePulse *ride, uint64_t active_ms, uint64_t step_ms);
PulseSummary pulse_summary(const RidePulse *ride);
