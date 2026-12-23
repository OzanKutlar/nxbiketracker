#include "calories.h"

bool calories_ready(const PulseProfile *p) {
    return p && (p->formula == FORMULA_MALE || p->formula == FORMULA_FEMALE)
        && p->age >= PROFILE_MIN_AGE && p->age <= PROFILE_MAX_AGE
        && p->kg >= PROFILE_MIN_KG && p->kg <= PROFILE_MAX_KG;
}

// Keytel et al., J Sports Sci 2005, Table V, without VO2max.
// The model predicts total exercise kJ/min. Convert to kcal/min once.
double calories_rate(const PulseProfile *p, unsigned bpm) {
    if (!calories_ready(p) || bpm < PULSE_MIN_BPM || bpm > PULSE_MAX_BPM) return 0;
    double kj = p->formula == FORMULA_MALE
        ? -55.0969 + 0.6309 * bpm + 0.1988 * p->kg + 0.2017 * p->age
        : -20.4022 + 0.4472 * bpm - 0.1263 * p->kg + 0.0740 * p->age;
    return kj > 0 ? kj / 4.184 : 0;
}

// Tanaka et al. (2001) estimated max HR = 208 - 0.7 * age; Zone 2 = 60-70%.
bool heart_zone2_range(const PulseProfile *p, HeartZoneRange *out) {
    if (!p || p->age < PROFILE_MIN_AGE || p->age > PROFILE_MAX_AGE) return false;
    double hr_max = 208.0 - 0.7 * (double)p->age;
    uint16_t lo = (uint16_t)(hr_max * 0.60 + 0.5);
    uint16_t hi = (uint16_t)(hr_max * 0.70 + 0.5);
    if (lo < PULSE_MIN_BPM) lo = PULSE_MIN_BPM;
    if (hi > PULSE_MAX_BPM) hi = PULSE_MAX_BPM;
    if (out) {
        out->low_bpm = lo;
        out->high_bpm = hi;
    }
    return true;
}

HeartZone heart_zone2_classify(const PulseProfile *p, unsigned bpm) {
    HeartZoneRange r;
    if (!heart_zone2_range(p, &r) || bpm < PULSE_MIN_BPM || bpm > PULSE_MAX_BPM)
        return HR_ZONE_UNKNOWN;
    if (bpm < r.low_bpm) return HR_ZONE_BELOW;
    if (bpm > r.high_bpm) return HR_ZONE_ABOVE;
    return HR_ZONE_TARGET;
}

const char *heart_zone2_label(HeartZone zone) {
    switch (zone) {
    case HR_ZONE_BELOW: return "Below Zone 2";
    case HR_ZONE_TARGET: return "In Zone 2";
    case HR_ZONE_ABOVE: return "Above Zone 2";
    default: return "";
    }
}

void pulse_init_ride(RidePulse *r, const PulseProfile *p) {
    if (!r) return;
    *r = (RidePulse){0};
    if (p && !p->enabled && p->default_bpm >= PULSE_MIN_BPM && p->default_bpm <= PULSE_MAX_BPM) {
        r->assumed = true;
        r->bpm = p->default_bpm;
        r->peak_bpm = p->default_bpm;
        r->bpm_sum = p->default_bpm;
        r->readings = 1;
        r->kcal_per_min = calories_rate(p, p->default_bpm);
    }
}

bool pulse_take_prompt(RidePulse *r, uint64_t ms) {
    if (!r || ms < r->next_ms) return false;
    // Anchor to ride time. Collapse missed intervals into a single request.
    r->next_ms = ms - ms % PULSE_INTERVAL_MS + PULSE_INTERVAL_MS;
    return true;
}

bool pulse_record(RidePulse *r, const PulseProfile *p, unsigned bpm, uint64_t ms) {
    if (!r || !p || !p->enabled || bpm < PULSE_MIN_BPM || bpm > PULSE_MAX_BPM ||
        r->readings == UINT16_MAX || (r->readings && ms <= r->accepted_ms)) return false;
    r->assumed = false;
    r->accepted_ms = ms;
    r->bpm = (uint16_t)bpm;
    if (bpm > r->peak_bpm) r->peak_bpm = (uint16_t)bpm;
    r->bpm_sum += bpm;
    r->readings++;
    r->kcal_per_min = calories_rate(p, bpm);
    return true;
}

bool pulse_current(const RidePulse *r, uint64_t ms) {
    if (!r || !r->readings) return false;
    if (r->assumed) return true;
    return ms >= r->accepted_ms && ms - r->accepted_ms < PULSE_VALID_MS;
}

void pulse_advance(RidePulse *r, uint64_t ms, uint64_t step_ms) {
    if (!pulse_current(r, ms) || step_ms == 0) return;
    uint64_t covered = step_ms;
    if (!r->assumed) {
        uint64_t left = PULSE_VALID_MS - (ms - r->accepted_ms);
        if (left < covered) covered = left;
    }
    r->bpm_covered_ms += covered;
    r->bpm_weighted_ms += (uint64_t)r->bpm * covered;
    if (r->kcal_per_min > 0) {
        r->covered_ms += covered;
        r->kcal += r->kcal_per_min * (double)covered / 60000.0;
    }
}

PulseSummary pulse_summary(const RidePulse *r) {
    if (!r || !r->readings) return (PulseSummary){0};
    uint16_t mean = r->bpm_covered_ms > 0
        ? (uint16_t)((r->bpm_weighted_ms + r->bpm_covered_ms / 2ULL) / r->bpm_covered_ms)
        : (uint16_t)((r->bpm_sum + r->readings / 2u) / r->readings);
    return (PulseSummary){
        .kcal_tenths = (uint32_t)(r->kcal * 10.0 + 0.5),
        .covered_sec = (uint32_t)(r->covered_ms / 1000),
        .mean_bpm = mean,
        .peak_bpm = r->peak_bpm, .readings = r->readings,
    };
}
