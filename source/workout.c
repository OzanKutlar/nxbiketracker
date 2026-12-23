#include "workout.h"
#include <stdio.h>
#include <string.h>

static const char *const DEFAULT_EVENTS[WORKOUT_DEFAULT_EVENT_COUNT] = {
    "Dumbbell Bicep Curls - 2 sets of 10 reps (10kg each arm)",
    "Dumbbell Overhead Press - 2 sets of 10 reps (10kg each arm)",
    "Dumbbell Bent-Over Rows - 2 sets of 12 reps (10kg each arm)",
    "Pushups (or Incline Pushups) - 2 sets of 10 reps",
    "Hip Flexor & Quad Stretch - 30 sec each side",
    "Hamstring & Calf Stretch - 30 sec each side",
    "Chest, Upper Back & Shoulder Stretch - 45 sec",
    "Forearm Plank - 30-45 sec",
};

static const uint16_t FREQ_MIN_MINUTES[EVENT_FREQ_COUNT] = {15, 10, 7};
static const uint16_t FREQ_MAX_MINUTES[EVENT_FREQ_COUNT] = {20, 15, 10};

static uint16_t clamp_u16(uint16_t v, uint16_t lo, uint16_t hi) {
    if (v < lo) return lo;
    return v > hi ? hi : v;
}

static uint32_t clamp_u32(uint32_t v, uint32_t lo, uint32_t hi) {
    if (v < lo) return lo;
    return v > hi ? hi : v;
}

static uint32_t rng_next(WorkoutState *w) {
    uint32_t x = w->rng_state ? w->rng_state : 0x6D2B79F5u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    w->rng_state = x;
    return x;
}

static void queue_cue(WorkoutState *w, WorkoutCue cue) {
    if (!w || cue <= WORKOUT_CUE_NONE || cue >= WORKOUT_CUE_COUNT) return;
    w->cue_mask |= (uint8_t)(1u << cue);
}

void workout_settings_defaults(WorkoutSettings *s) {
    if (!s) return;
    s->mode = WORKOUT_MODE_ZONE2;
    s->main_min = 45;
    s->zone2_main_min = 45;
    s->intervals_main_min = 30;
    s->slow_half_min = 4;      // 2.0m
    s->fast_half_min = 6;      // 3.0m
    s->warmup_half_min = 10;   // 5.0m
    s->cooldown_half_min = 10; // 5.0m
    s->events_enabled = true;
    s->event_freq = EVENT_FREQ_BALANCED;
    s->sound_enabled = true;
    s->sound_volume = SOUND_VOL_HIGH;
    s->haptics_enabled = true;
    s->profile = (PulseProfile){0};
    s->daily_time_goal_min = 45;
    s->daily_kcal_goal = 300;
}

void workout_settings_clamp(WorkoutSettings *s) {
    if (!s) return;
    s->mode = (s->mode == WORKOUT_MODE_INTERVALS) ? WORKOUT_MODE_INTERVALS : WORKOUT_MODE_ZONE2;
    s->main_min = clamp_u16(s->main_min, 1, 360);
    if (s->zone2_main_min == 0u) s->zone2_main_min = (s->mode == WORKOUT_MODE_ZONE2) ? s->main_min : 45u;
    if (s->intervals_main_min == 0u) s->intervals_main_min = (s->mode == WORKOUT_MODE_INTERVALS) ? s->main_min : 30u;
    s->zone2_main_min = clamp_u16(s->zone2_main_min, 1, 360);
    s->intervals_main_min = clamp_u16(s->intervals_main_min, 1, 360);
    if (s->mode == WORKOUT_MODE_ZONE2) s->zone2_main_min = s->main_min;
    else s->intervals_main_min = s->main_min;
    s->slow_half_min = clamp_u16(s->slow_half_min, 1, 120);
    s->fast_half_min = clamp_u16(s->fast_half_min, 1, 120);
    s->warmup_half_min = clamp_u16(s->warmup_half_min, 0, 60);
    s->cooldown_half_min = clamp_u16(s->cooldown_half_min, 0, 60);
    if (s->event_freq >= EVENT_FREQ_COUNT) s->event_freq = EVENT_FREQ_BALANCED;
    if (s->sound_volume < SOUND_VOL_LOW || s->sound_volume > SOUND_VOL_HIGH) s->sound_volume = SOUND_VOL_HIGH;
    PulseProfile *p = &s->profile;
    if ((unsigned)p->formula > FORMULA_MALE) p->formula = FORMULA_UNSET;
    if (p->age < PROFILE_MIN_AGE || p->age > PROFILE_MAX_AGE) p->age = 0;
    if (p->kg < PROFILE_MIN_KG || p->kg > PROFILE_MAX_KG) p->kg = 0;
    if (p->default_bpm < PULSE_MIN_BPM || p->default_bpm > PULSE_MAX_BPM) p->default_bpm = 0;
    if (s->daily_time_goal_min == 0u) s->daily_time_goal_min = 45u;
    s->daily_time_goal_min = clamp_u16(s->daily_time_goal_min, 5, 360);
    if (s->daily_kcal_goal == 0u) s->daily_kcal_goal = 300u;
    s->daily_kcal_goal = clamp_u16(s->daily_kcal_goal, 50, 5000);
}

void workout_set_mode(WorkoutSettings *s, WorkoutMode mode) {
    if (!s) return;
    workout_settings_clamp(s);
    WorkoutMode target = (mode == WORKOUT_MODE_INTERVALS) ? WORKOUT_MODE_INTERVALS : WORKOUT_MODE_ZONE2;
    if (s->mode == WORKOUT_MODE_ZONE2) s->zone2_main_min = s->main_min;
    else s->intervals_main_min = s->main_min;
    if (target == s->mode) return;
    s->mode = target;
    s->main_min = (target == WORKOUT_MODE_INTERVALS) ? s->intervals_main_min : s->zone2_main_min;
    workout_settings_clamp(s);
}

void workout_events_defaults(EventList *list) {
    if (!list) return;
    memset(list, 0, sizeof(*list));
    list->count = WORKOUT_DEFAULT_EVENT_COUNT;
    for (uint16_t i = 0; i < WORKOUT_DEFAULT_EVENT_COUNT; i++) {
        snprintf(list->items[i], sizeof(list->items[i]), "%s", DEFAULT_EVENTS[i]);
    }
}

void workout_init(WorkoutState *w, uint32_t rng_seed) {
    if (!w) return;
    memset(w, 0, sizeof(*w));
    workout_settings_defaults(&w->settings);
    workout_events_defaults(&w->event_pool);
    w->screen = SCREEN_SETUP;
    w->last_ding_second = -1;
    w->last_event_idx = -1;
    w->rng_state = rng_seed ? rng_seed : 0xA511E9B3u;
    w->quest_timer.default_ms = 30000u;
    w->quest_timer.remaining_ms = 30000u;
    w->quest_timer.last_tick_second = -1;
}

const char *workout_phase_label(PhaseType type) {
    switch (type) {
    case PHASE_WARMUP: return "Warm-up";
    case PHASE_ZONE2: return "Zone 2 Steady";
    case PHASE_SLOW: return "Easy Phase";
    case PHASE_FAST: return "Brisk Phase";
    case PHASE_COOLDOWN: return "Cooldown";
    default: return "Zone 2 Steady";
    }
}

const char *workout_phase_cue(PhaseType type) {
    switch (type) {
    case PHASE_WARMUP: return "Light resistance * 70-80 RPM * Lubricate knees";
    case PHASE_ZONE2: return "Light-med resistance * 80-90 RPM * Full sentences (Talk Test)";
    case PHASE_SLOW: return "Light resistance * 75-85 RPM * Catch breath smoothly";
    case PHASE_FAST: return "Moderate resistance * 85-95 RPM * Spin fast, don't grind!";
    case PHASE_COOLDOWN: return "Very light resistance * 65-75 RPM * Flush legs & protect knees";
    default: return "Steady aerobic pace";
    }
}

const char *workout_freq_label(uint8_t freq) {
    switch (freq) {
    case EVENT_FREQ_LIGHT: return "Light";
    case EVENT_FREQ_FREQUENT: return "Frequent";
    case EVENT_FREQ_BALANCED:
    default: return "Balanced";
    }
}

const char *workout_freq_window_text(uint8_t freq) {
    switch (freq) {
    case EVENT_FREQ_LIGHT: return "Every 15-20 min";
    case EVENT_FREQ_FREQUENT: return "Every 7-10 min";
    case EVENT_FREQ_BALANCED:
    default: return "Every 10-15 min";
    }
}

const char *workout_volume_label(bool enabled, uint8_t volume) {
    if (!enabled) return "Off";
    switch (volume) {
    case SOUND_VOL_LOW: return "Low";
    case SOUND_VOL_MED: return "Med";
    case SOUND_VOL_HIGH:
    default: return "High";
    }
}

void workout_format_duration(uint64_t total_secs, bool force_hours, char *out, size_t cap) {
    if (!out || cap == 0) return;
    uint64_t h = total_secs / 3600ULL;
    uint64_t m = (total_secs % 3600ULL) / 60ULL;
    uint64_t s = total_secs % 60ULL;
    if (force_hours || h > 0ULL) {
        snprintf(out, cap, "%02llu:%02llu:%02llu",
                 (unsigned long long)h, (unsigned long long)m, (unsigned long long)s);
    } else {
        snprintf(out, cap, "%02llu:%02llu", (unsigned long long)m, (unsigned long long)s);
    }
}

void workout_format_half_min(uint16_t half_min, char *out, size_t cap) {
    if (!out || cap == 0) return;
    unsigned whole = (unsigned)(half_min / 2u);
    if ((half_min & 1u) != 0u) snprintf(out, cap, "%u.5m", whole);
    else snprintf(out, cap, "%um", whole);
}

bool workout_build_schedule(const WorkoutSettings *s, WorkoutPhase *phases, uint16_t max_phases,
                            uint16_t *out_count, uint16_t *out_sets, uint64_t *out_total_ms) {
    if (!s || !phases || max_phases == 0 || !out_count || !out_sets || !out_total_ms) return false;
    WorkoutSettings cfg = *s;
    workout_settings_clamp(&cfg);

    uint16_t count = 0;
    uint16_t sets = 1;
    uint64_t total_ms = 0;

    uint64_t warmup_ms = (uint64_t)cfg.warmup_half_min * 30000ULL;
    uint64_t cooldown_ms = (uint64_t)cfg.cooldown_half_min * 30000ULL;
    uint64_t main_ms = (uint64_t)cfg.main_min * 60000ULL;
    uint64_t slow_ms = (uint64_t)cfg.slow_half_min * 30000ULL;
    uint64_t fast_ms = (uint64_t)cfg.fast_half_min * 30000ULL;

    if (warmup_ms > 0ULL && count < max_phases) {
        phases[count++] = (WorkoutPhase){.type = PHASE_WARMUP, .duration_ms = warmup_ms, .set_num = 0};
        total_ms += warmup_ms;
    }

    if (cfg.mode == WORKOUT_MODE_ZONE2) {
        if (count < max_phases) {
            phases[count++] = (WorkoutPhase){.type = PHASE_ZONE2, .duration_ms = main_ms, .set_num = 1};
            total_ms += main_ms;
        }
    } else {
        uint64_t set_ms = slow_ms + fast_ms;
        uint64_t raw_sets = (set_ms > 0ULL) ? ((main_ms + set_ms - 1ULL) / set_ms) : 1ULL;
        if (raw_sets < 1ULL) raw_sets = 1ULL;
        if (raw_sets > WORKOUT_MAX_SETS) raw_sets = WORKOUT_MAX_SETS;
        sets = (uint16_t)raw_sets;
        for (uint16_t i = 1; i <= sets; i++) {
            if (slow_ms > 0ULL && count < max_phases) {
                phases[count++] = (WorkoutPhase){.type = PHASE_SLOW, .duration_ms = slow_ms, .set_num = i};
                total_ms += slow_ms;
            }
            if (fast_ms > 0ULL && count < max_phases) {
                phases[count++] = (WorkoutPhase){.type = PHASE_FAST, .duration_ms = fast_ms, .set_num = i};
                total_ms += fast_ms;
            }
        }
    }

    if (cooldown_ms > 0ULL && count < max_phases) {
        phases[count++] = (WorkoutPhase){.type = PHASE_COOLDOWN, .duration_ms = cooldown_ms, .set_num = 0};
        total_ms += cooldown_ms;
    }

    *out_count = count;
    *out_sets = sets;
    *out_total_ms = total_ms;
    return count > 0;
}

static void append_str(char *dst, size_t cap, size_t *pos, const char *src) {
    if (!dst || !pos || !src || *pos >= cap) return;
    int n = snprintf(dst + *pos, cap - *pos, "%s", src);
    if (n > 0) {
        size_t adv = (size_t)n;
        *pos = (*pos + adv < cap) ? (*pos + adv) : (cap - 1);
    }
}

void workout_compute_preview(const WorkoutSettings *s, WorkoutPreview *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!s) return;
    WorkoutSettings cfg = *s;
    workout_settings_clamp(&cfg);

    uint64_t warmup_ms = (uint64_t)cfg.warmup_half_min * 30000ULL;
    uint64_t cooldown_ms = (uint64_t)cfg.cooldown_half_min * 30000ULL;
    uint64_t main_ms = (uint64_t)cfg.main_min * 60000ULL;
    uint16_t phase_count = (uint16_t)((cfg.warmup_half_min > 0u ? 1u : 0u) +
                                      (cfg.cooldown_half_min > 0u ? 1u : 0u));
    uint16_t sets = 1u;
    uint16_t actual_main_half = (uint16_t)(cfg.main_min * 2u);
    bool rounded = false;
    bool capped = false;
    if (cfg.mode == WORKOUT_MODE_ZONE2) {
        phase_count += 1u;
    } else {
        uint64_t set_half = (uint64_t)cfg.slow_half_min + (uint64_t)cfg.fast_half_min;
        uint64_t set_ms = set_half * 30000ULL;
        uint64_t raw_sets = set_ms > 0ULL ? ((main_ms + set_ms - 1ULL) / set_ms) : 1ULL;
        if (raw_sets < 1ULL) raw_sets = 1ULL;
        if (raw_sets > WORKOUT_MAX_SETS) {
            capped = true;
            raw_sets = WORKOUT_MAX_SETS;
        }
        sets = (uint16_t)raw_sets;
        actual_main_half = (uint16_t)(sets * set_half);
        rounded = !capped && (actual_main_half != (uint16_t)(cfg.main_min * 2u));
        phase_count = (uint16_t)(phase_count + sets * 2u);
    }
    uint64_t total_ms = warmup_ms + (uint64_t)actual_main_half * 30000ULL + cooldown_ms;
    uint16_t total_half = (uint16_t)((total_ms + 15000ULL) / 30000ULL);

    out->sets = sets;
    out->phase_count = phase_count;
    out->total_ms = total_ms;
    out->rounded = rounded;
    out->capped = capped;

    char total_str[20], warm[16], main_str[16], cool[16];
    workout_format_half_min(total_half, total_str, sizeof(total_str));
    workout_format_half_min(cfg.warmup_half_min, warm, sizeof(warm));
    workout_format_half_min(actual_main_half, main_str, sizeof(main_str));
    workout_format_half_min(cfg.cooldown_half_min, cool, sizeof(cool));
    if (cfg.mode == WORKOUT_MODE_INTERVALS) {
        const char *note = capped ? " (max 100)" : (rounded ? " (rounded)" : "");
        snprintf(out->headline, sizeof(out->headline), "Total Ride   %s   *   %u %s%s",
                 total_str, (unsigned)sets, sets == 1u ? "set" : "sets", note);
    } else {
        snprintf(out->headline, sizeof(out->headline), "Total Ride   %s", total_str);
    }
    snprintf(out->breakdown, sizeof(out->breakdown), "%s%s%s %s%s%s%s",
             cfg.warmup_half_min ? warm : "",
             cfg.warmup_half_min ? " warm-up  +  " : "",
             main_str, cfg.mode == WORKOUT_MODE_INTERVALS ? "intervals" : "Zone 2",
             cfg.cooldown_half_min ? "  +  " : "",
             cfg.cooldown_half_min ? cool : "",
             cfg.cooldown_half_min ? " cooldown" : "");
}

void workout_format_preview(const WorkoutSettings *s, char *out, size_t cap) {
    if (!s || !out || cap == 0) return;
    WorkoutSettings cfg = *s;
    workout_settings_clamp(&cfg);
    WorkoutPreview p;
    workout_compute_preview(&cfg, &p);

    uint16_t total_half_min = (uint16_t)((p.total_ms + 15000ULL) / 30000ULL);
    char total_str[16], part_str[16], set_buf[48];
    workout_format_half_min(total_half_min, total_str, sizeof(total_str));

    size_t pos = 0;
    out[0] = '\0';
    append_str(out, cap, &pos, "Total Ride: ");
    append_str(out, cap, &pos, total_str);
    append_str(out, cap, &pos, " (");

    bool need_plus = false;
    if (cfg.warmup_half_min > 0u) {
        workout_format_half_min(cfg.warmup_half_min, part_str, sizeof(part_str));
        append_str(out, cap, &pos, part_str);
        append_str(out, cap, &pos, " warm-up");
        need_plus = true;
    }
    if (need_plus) append_str(out, cap, &pos, " + ");
    if (cfg.mode == WORKOUT_MODE_ZONE2) {
        snprintf(part_str, sizeof(part_str), "%um", (unsigned)cfg.main_min);
        append_str(out, cap, &pos, part_str);
        append_str(out, cap, &pos, " Zone 2");
    } else {
        uint16_t actual_half = (uint16_t)(p.sets * (cfg.slow_half_min + cfg.fast_half_min));
        workout_format_half_min(actual_half, part_str, sizeof(part_str));
        snprintf(set_buf, sizeof(set_buf), "%s intervals (%u %s)",
                 part_str, (unsigned)p.sets, p.sets == 1u ? "set" : "sets");
        append_str(out, cap, &pos, set_buf);
    }
    if (cfg.cooldown_half_min > 0u) {
        workout_format_half_min(cfg.cooldown_half_min, part_str, sizeof(part_str));
        append_str(out, cap, &pos, " + ");
        append_str(out, cap, &pos, part_str);
        append_str(out, cap, &pos, " cooldown");
    }
    append_str(out, cap, &pos, ")");
    if (p.capped) append_str(out, cap, &pos, " * capped at 100 sets");
    else if (p.rounded) append_str(out, cap, &pos, " * rounded to full sets");
}

static bool is_ascii_digit(char ch) { return ch >= '0' && ch <= '9'; }
static bool is_ascii_alpha(char ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
}
static char to_lower_ascii(char ch) {
    return (ch >= 'A' && ch <= 'Z') ? (char)(ch + ('a' - 'A')) : ch;
}

static bool word_matches_ci(const char *s, size_t len, const char *target) {
    size_t tlen = strlen(target);
    if (len != tlen) return false;
    for (size_t i = 0; i < len; i++) {
        if (to_lower_ascii(s[i]) != target[i]) return false;
    }
    return true;
}

static size_t parse_decimal_hundredths(const char *text, size_t len, size_t start, uint32_t *out_hundredths) {
    size_t j = start;
    uint32_t whole = 0;
    while (j < len && is_ascii_digit(text[j])) {
        if (whole < 10000u) whole = whole * 10u + (uint32_t)(text[j] - '0');
        j++;
    }
    uint32_t frac = 0;
    if (j + 1 < len && text[j] == '.' && is_ascii_digit(text[j + 1])) {
        j++;
        frac = (uint32_t)(text[j++] - '0') * 10u;
        if (j < len && is_ascii_digit(text[j])) {
            frac += (uint32_t)(text[j++] - '0');
            while (j < len && is_ascii_digit(text[j])) j++;
        }
    }
    if (out_hundredths) *out_hundredths = whole * 100u + frac;
    return j;
}

static bool is_sec_unit(const char *unit, size_t ulen) {
    return word_matches_ci(unit, ulen, "sec") || word_matches_ci(unit, ulen, "secs") ||
           word_matches_ci(unit, ulen, "second") || word_matches_ci(unit, ulen, "seconds") ||
           word_matches_ci(unit, ulen, "s");
}

static bool is_min_unit(const char *unit, size_t ulen) {
    return word_matches_ci(unit, ulen, "min") || word_matches_ci(unit, ulen, "mins") ||
           word_matches_ci(unit, ulen, "minute") || word_matches_ci(unit, ulen, "minutes") ||
           word_matches_ci(unit, ulen, "m");
}

// Recognizes: "30-45 sec", "45s", "1.5 min", "2 minutes", "1m 30s", "1 min 30 sec".
void workout_parse_quest_duration(const char *text, uint32_t *out_secs, bool *out_detected) {
    if (out_secs) *out_secs = 30u;
    if (out_detected) *out_detected = false;
    if (!text) return;

    bool found_min = false;
    uint32_t min_secs = 60u;
    size_t len = strlen(text);
    if (len > WORKOUT_EVENT_TEXT_MAX) len = WORKOUT_EVENT_TEXT_MAX;

    for (size_t i = 0; i < len; i++) {
        if (!is_ascii_digit(text[i])) continue;
        if (i > 0 && text[i - 1] == '.') continue;
        uint32_t first_h = 0;
        size_t j = parse_decimal_hundredths(text, len, i, &first_h);
        // Skip optional range like "-45" or "-2.5" (ASCII hyphen).
        size_t k = j;
        while (k < len && text[k] == ' ') k++;
        if (k < len && text[k] == '-') {
            size_t m = k + 1;
            while (m < len && text[m] == ' ') m++;
            if (m < len && is_ascii_digit(text[m])) {
                j = parse_decimal_hundredths(text, len, m, NULL);
            }
        }
        while (j < len && text[j] == ' ') j++;
        size_t ustart = j;
        while (j < len && is_ascii_alpha(text[j])) j++;
        size_t ulen = j - ustart;
        if (ulen > 0) {
            const char *unit = text + ustart;
            if (is_sec_unit(unit, ulen)) {
                uint32_t secs = (first_h + 50u) / 100u;
                if (out_secs) *out_secs = clamp_u32(secs, 5u, 600u);
                if (out_detected) *out_detected = true;
                return;
            }
            if (is_min_unit(unit, ulen)) {
                uint32_t total = (first_h * 60u + 50u) / 100u;
                size_t s = j;
                while (s < len && text[s] == ' ') s++;
                if (s < len && is_ascii_digit(text[s])) {
                    uint32_t extra_h = 0;
                    size_t s2 = parse_decimal_hundredths(text, len, s, &extra_h);
                    while (s2 < len && text[s2] == ' ') s2++;
                    size_t su = s2;
                    while (s2 < len && is_ascii_alpha(text[s2])) s2++;
                    if (s2 > su && is_sec_unit(text + su, s2 - su)) {
                        total += (extra_h + 50u) / 100u;
                        if (out_secs) *out_secs = clamp_u32(total, 5u, 600u);
                        if (out_detected) *out_detected = true;
                        return;
                    }
                }
                if (!found_min) {
                    found_min = true;
                    min_secs = clamp_u32(total, 5u, 600u);
                }
            }
        }
        i = (j > i) ? (j - 1) : i;
    }
    if (found_min) {
        if (out_secs) *out_secs = min_secs;
        if (out_detected) *out_detected = true;
    }
}

const WorkoutPhase *workout_current_phase(const WorkoutState *w) {
    if (!w || w->phase_index >= w->phase_count) return NULL;
    return &w->phases[w->phase_index];
}

uint64_t workout_remaining_ms(const WorkoutState *w) {
    if (!w || !w->is_running || w->phase_index >= w->phase_count) return 0ULL;
    uint64_t ms = w->phase_remaining_ms;
    for (uint16_t i = (uint16_t)(w->phase_index + 1u); i < w->phase_count; i++) {
        ms += w->phases[i].duration_ms;
    }
    return ms;
}

bool workout_is_main_phase(PhaseType type) {
    return type == PHASE_ZONE2 || type == PHASE_SLOW || type == PHASE_FAST;
}

static bool can_auto_trigger_event(const WorkoutState *w, const WorkoutPhase *phase) {
    if (!w || !w->session_events_enabled || !phase) return false;
    if (phase->type == PHASE_FAST) return false;
    return workout_is_main_phase(phase->type);
}

static uint64_t remaining_main_workout_ms(const WorkoutState *w) {
    uint64_t ms = 0;
    const WorkoutPhase *cur = workout_current_phase(w);
    if (cur && workout_is_main_phase(cur->type)) ms += w->phase_remaining_ms;
    for (uint16_t i = (uint16_t)(w->phase_index + 1u); i < w->phase_count; i++) {
        if (workout_is_main_phase(w->phases[i].type)) ms += w->phases[i].duration_ms;
    }
    return ms;
}

bool workout_can_manual_trigger_event(const WorkoutState *w) {
    if (!w || !w->is_running || w->is_paused || w->is_event_active || !w->session_events_enabled)
        return false;
    const WorkoutPhase *cur = workout_current_phase(w);
    return cur != NULL && workout_is_main_phase(cur->type);
}

static void schedule_next_event(WorkoutState *w) {
    uint8_t freq = w->session_event_freq < EVENT_FREQ_COUNT ? w->session_event_freq : EVENT_FREQ_BALANCED;
    uint64_t min_ms = (uint64_t)FREQ_MIN_MINUTES[freq] * 60000ULL;
    uint64_t max_ms = (uint64_t)FREQ_MAX_MINUTES[freq] * 60000ULL;
    uint64_t span = (max_ms > min_ms) ? (max_ms - min_ms) : 1ULL;
    uint64_t offset = (uint64_t)rng_next(w) % span;
    w->next_event_in_ms = (int64_t)(min_ms + offset);
}

static void refill_event_deck(WorkoutState *w) {
    if (w->event_pool.count == 0u) workout_events_defaults(&w->event_pool);
    uint16_t n = w->event_pool.count;
    if (n > WORKOUT_MAX_EVENTS) n = WORKOUT_MAX_EVENTS;
    for (uint16_t i = 0; i < n; i++) w->event_deck[i] = i;
    for (uint16_t i = n; i > 1u; i--) {
        uint16_t j = (uint16_t)(rng_next(w) % (uint32_t)i);
        uint16_t tmp = w->event_deck[i - 1u];
        w->event_deck[i - 1u] = w->event_deck[j];
        w->event_deck[j] = tmp;
    }
    if (n > 1u && (int16_t)w->event_deck[n - 1u] == w->last_event_idx) {
        uint16_t tmp = w->event_deck[n - 1u];
        w->event_deck[n - 1u] = w->event_deck[n - 2u];
        w->event_deck[n - 2u] = tmp;
    }
    w->event_deck_len = n;
}

static const char *draw_random_event(WorkoutState *w) {
    if (w->event_deck_len == 0u) refill_event_deck(w);
    if (w->event_deck_len == 0u) return DEFAULT_EVENTS[0];
    uint16_t idx = w->event_deck[--w->event_deck_len];
    if (idx >= w->event_pool.count) idx = 0;
    w->last_event_idx = (int16_t)idx;
    return w->event_pool.items[idx];
}

static void apply_active_event(WorkoutState *w, const char *text) {
    snprintf(w->current_event_text, sizeof(w->current_event_text), "%s", text ? text : DEFAULT_EVENTS[0]);
    uint32_t secs = 30u;
    bool detected = false;
    workout_parse_quest_duration(w->current_event_text, &secs, &detected);
    workout_quest_timer_set_secs(w, secs, detected);
}

static void record_ride_in_history(WorkoutState *w, bool completed_naturally, uint64_t epoch_sec) {
    uint32_t active_sec = (uint32_t)(w->total_active_ms / 1000ULL);
    if (active_sec < WORKOUT_MIN_HISTORY_SEC) return;
    RideHistory *h = &w->history;
    if (h->count >= WORKOUT_MAX_HISTORY) h->count = WORKOUT_MAX_HISTORY - 1u;
    if (h->count > 0u) {
        memmove(&h->items[1], &h->items[0], (size_t)h->count * sizeof(h->items[0]));
    }
    PulseSummary ps = pulse_summary(&w->pulse);
    h->items[0] = (RideHistoryItem){
        .timestamp_sec = epoch_sec,
        .mode = w->settings.mode,
        .active_sec = active_sec,
        .completed_naturally = completed_naturally,
        .quests_completed = w->completed_event_count,
        .pulse = ps,
    };
    h->count++;
    if (h->lifetime.total_rides < UINT32_MAX) h->lifetime.total_rides++;
    h->lifetime.total_active_sec += active_sec;
    if (h->lifetime.total_quests <= UINT32_MAX - w->completed_event_count)
        h->lifetime.total_quests += w->completed_event_count;
    if (h->lifetime.total_kcal_tenths <= UINT32_MAX - ps.kcal_tenths)
        h->lifetime.total_kcal_tenths += ps.kcal_tenths;
    w->history_dirty = true;
}

static void finish_workout(WorkoutState *w, bool completed_naturally, uint64_t epoch_sec) {
    w->is_running = false;
    w->is_paused = false;
    w->is_event_active = false;
    w->quest_timer.is_running = false;
    w->end_confirm_pending = false;
    w->end_confirm_until_ms = 0;
    w->skip_confirm_pending = false;
    w->skip_confirm_until_ms = 0;
    w->can_undo_skip = false;
    w->completed_naturally = completed_naturally;
    w->screen = SCREEN_SUMMARY;
    w->woke_screen_req = true;
    record_ride_in_history(w, completed_naturally, epoch_sec);
    if (completed_naturally) queue_cue(w, WORKOUT_CUE_COMPLETE);
}

void workout_save_interrupted(WorkoutState *w, uint64_t epoch_sec) {
    if (!w || !w->is_running) return;
    w->is_running = false;
    w->is_paused = false;
    w->is_event_active = false;
    w->quest_timer.is_running = false;
    w->end_confirm_pending = false;
    w->end_confirm_until_ms = 0;
    w->skip_confirm_pending = false;
    w->skip_confirm_until_ms = 0;
    record_ride_in_history(w, false, epoch_sec);
}

bool workout_start(WorkoutState *w, uint64_t now_ms) {
    if (!w) return false;
    workout_settings_clamp(&w->settings);
    if (!workout_build_schedule(&w->settings, w->phases, WORKOUT_MAX_PHASES,
                                &w->phase_count, &w->total_sets, &w->total_planned_ms)) {
        return false;
    }
    w->phase_index = 0;
    w->phase_remaining_ms = w->phases[0].duration_ms;
    w->total_active_ms = 0;
    pulse_init_ride(&w->pulse, &w->settings.profile);
    w->last_ding_second = -1;
    w->is_running = true;
    w->is_paused = false;
    w->is_event_active = false;
    w->completed_naturally = false;
    w->end_confirm_pending = false;
    w->end_confirm_until_ms = 0;
    w->skip_confirm_pending = false;
    w->skip_confirm_until_ms = 0;
    w->can_undo_skip = false;
    w->undo_skip_until_ms = 0;
    w->session_events_enabled = w->settings.events_enabled;
    w->session_event_freq = w->settings.event_freq;
    w->event_deck_len = 0;
    w->last_event_idx = -1;
    w->current_event_text[0] = '\0';
    w->completed_event_count = 0;
    w->quest_timer.is_running = false;
    w->last_tick_ms = now_ms;
    w->screen = SCREEN_TRACKER;
    schedule_next_event(w);
    return true;
}

void workout_open_event(WorkoutState *w, uint64_t now_ms) {
    if (!w || !w->is_running || w->is_event_active) return;
    w->is_event_active = true;
    w->event_opened_ms = now_ms;
    w->end_confirm_pending = false;
    w->skip_confirm_pending = false;
    w->skip_confirm_until_ms = 0;
    w->woke_screen_req = true;
    apply_active_event(w, draw_random_event(w));
    queue_cue(w, WORKOUT_CUE_EVENT_CHIME);
}

void workout_reroll_event(WorkoutState *w, uint64_t now_ms) {
    if (!w || !w->is_event_active) return;
    (void)now_ms;
    apply_active_event(w, draw_random_event(w));
    queue_cue(w, WORKOUT_CUE_SOFT_TICK);
}

void workout_close_event(WorkoutState *w, bool completed, uint64_t now_ms) {
    if (!w || !w->is_event_active) return;
    w->quest_timer.is_running = false;
    if (completed && w->current_event_text[0] != '\0' &&
            w->completed_event_count < WORKOUT_MAX_COMPLETED_EVENTS) {
        snprintf(w->completed_events[w->completed_event_count],
                 sizeof(w->completed_events[0]), "%s", w->current_event_text);
        w->completed_event_count++;
    }
    w->is_event_active = false;
    w->current_event_text[0] = '\0';
    schedule_next_event(w);
    w->last_tick_ms = now_ms;
}

void workout_quest_timer_set_secs(WorkoutState *w, uint32_t secs, bool detected) {
    if (!w) return;
    uint32_t clamped = clamp_u32(secs, 5u, 600u);
    w->quest_timer.is_running = false;
    w->quest_timer.default_ms = clamped * 1000u;
    w->quest_timer.remaining_ms = clamped * 1000u;
    w->quest_timer.detected = detected;
    w->quest_timer.last_tick_second = -1;
}

void workout_quest_timer_toggle(WorkoutState *w, uint64_t now_ms) {
    if (!w || !w->is_event_active) return;
    QuestTimer *qt = &w->quest_timer;
    if (qt->is_running) {
        qt->is_running = false;
        return;
    }
    if (qt->remaining_ms == 0u) {
        qt->remaining_ms = qt->default_ms;
        qt->last_tick_second = -1;
    }
    qt->is_running = true;
    qt->last_tick_ms = now_ms;
}

void workout_quest_timer_reset(WorkoutState *w) {
    if (!w) return;
    w->quest_timer.is_running = false;
    w->quest_timer.remaining_ms = w->quest_timer.default_ms;
    w->quest_timer.last_tick_second = -1;
}

static void tick_quest_timer(WorkoutState *w, uint64_t now_ms) {
    QuestTimer *qt = &w->quest_timer;
    if (!qt->is_running) return;
    uint64_t delta = (now_ms >= qt->last_tick_ms) ? (now_ms - qt->last_tick_ms) : 0ULL;
    if (delta > 60000ULL) delta = 60000ULL;
    qt->last_tick_ms = now_ms;
    if (delta >= qt->remaining_ms) {
        qt->remaining_ms = 0u;
        qt->is_running = false;
        qt->last_tick_second = -1;
        queue_cue(w, WORKOUT_CUE_EVENT_CHIME);
    } else {
        qt->remaining_ms -= (uint32_t)delta;
        uint32_t secs_left = (qt->remaining_ms + 999u) / 1000u;
        if (secs_left >= 1u && secs_left <= 3u && (int)secs_left != qt->last_tick_second) {
            qt->last_tick_second = (int)secs_left;
            queue_cue(w, WORKOUT_CUE_SOFT_TICK);
        }
    }
}

static void advance_timer(WorkoutState *w, uint64_t delta_ms, uint64_t now_ms, uint64_t epoch_sec) {
    uint64_t remaining = delta_ms;
    uint64_t min_end_buf = (w->total_planned_ms >= 5ULL * 60000ULL) ? (2ULL * 60000ULL) : 15000ULL;

    for (unsigned step = 0; remaining > 0ULL && step < WORKOUT_MAX_PHASE_STEPS; step++) {
        const WorkoutPhase *phase = workout_current_phase(w);
        if (!phase) {
            finish_workout(w, true, epoch_sec);
            return;
        }

        uint64_t step_ms = remaining < w->phase_remaining_ms ? remaining : w->phase_remaining_ms;
        if (can_auto_trigger_event(w, phase) && w->next_event_in_ms > 0 &&
                step_ms > (uint64_t)w->next_event_in_ms) {
            step_ms = (uint64_t)w->next_event_in_ms;
        }

        pulse_advance(&w->pulse, w->total_active_ms, step_ms);
        w->total_active_ms += step_ms;
        w->phase_remaining_ms -= step_ms;
        remaining -= step_ms;

        if (w->session_events_enabled && workout_is_main_phase(phase->type)) {
            w->next_event_in_ms -= (int64_t)step_ms;
        }

        if (w->phase_remaining_ms == 0ULL) {
            w->phase_index++;
            w->last_ding_second = -1;
            w->can_undo_skip = false;
            if (w->phase_index >= w->phase_count) {
                finish_workout(w, true, epoch_sec);
                return;
            }
            w->phase_remaining_ms = w->phases[w->phase_index].duration_ms;
            w->woke_screen_req = true;
            queue_cue(w, WORKOUT_CUE_PHASE_CHANGE);
        }

        const WorkoutPhase *active = workout_current_phase(w);
        if (can_auto_trigger_event(w, active) && w->next_event_in_ms <= 0 &&
                remaining_main_workout_ms(w) > min_end_buf) {
            workout_open_event(w, now_ms);
            return;
        }
    }

    uint64_t secs_left = (w->phase_remaining_ms + 999ULL) / 1000ULL;
    if (secs_left >= 1ULL && secs_left <= 5ULL && (int)secs_left != w->last_ding_second) {
        w->last_ding_second = (int)secs_left;
        queue_cue(w, WORKOUT_CUE_DING);
    }
}

void workout_tick(WorkoutState *w, uint64_t now_ms, uint64_t epoch_sec) {
    if (!w) return;
    if (w->end_confirm_pending && now_ms >= w->end_confirm_until_ms) {
        w->end_confirm_pending = false;
        w->end_confirm_until_ms = 0;
    }
    if (w->skip_confirm_pending && now_ms >= w->skip_confirm_until_ms) {
        w->skip_confirm_pending = false;
        w->skip_confirm_until_ms = 0;
    }
    if (w->clear_history_pending && now_ms >= w->clear_history_until_ms) {
        w->clear_history_pending = false;
        w->clear_history_until_ms = 0;
    }
    if (w->can_undo_skip && (!w->is_running || now_ms >= w->undo_skip_until_ms)) {
        w->can_undo_skip = false;
        w->undo_skip_until_ms = 0;
    }
    if (!w->is_running) return;
    if (w->is_event_active) {
        w->last_tick_ms = now_ms;
        tick_quest_timer(w, now_ms);
        return;
    }
    if (w->is_paused) {
        w->last_tick_ms = now_ms;
        return;
    }
    uint64_t raw_delta = (now_ms >= w->last_tick_ms) ? (now_ms - w->last_tick_ms) : 0ULL;
    w->last_tick_ms = now_ms;
    uint64_t safe_delta = raw_delta > WORKOUT_MAX_DELTA_MS ? WORKOUT_MAX_DELTA_MS : raw_delta;
    if (safe_delta > 0ULL) advance_timer(w, safe_delta, now_ms, epoch_sec);
}

void workout_toggle_pause(WorkoutState *w, uint64_t now_ms) {
    if (!w || !w->is_running || w->is_event_active) return;
    w->is_paused = !w->is_paused;
    w->skip_confirm_pending = false;
    w->skip_confirm_until_ms = 0;
    w->last_tick_ms = now_ms;
}

void workout_skip_phase(WorkoutState *w, uint64_t now_ms, uint64_t epoch_sec) {
    if (!w || !w->is_running || w->is_event_active) return;
    w->skip_confirm_pending = false;
    w->skip_confirm_until_ms = 0;
    w->end_confirm_pending = false;
    w->end_confirm_until_ms = 0;
    uint16_t prev_idx = w->phase_index;
    uint64_t prev_rem = w->phase_remaining_ms;
    w->phase_index++;
    w->last_ding_second = -1;
    if (w->phase_index >= w->phase_count) {
        finish_workout(w, true, epoch_sec);
        return;
    }
    w->can_undo_skip = true;
    w->undo_phase_index = prev_idx;
    w->undo_phase_remaining_ms = prev_rem;
    w->undo_skip_until_ms = now_ms + WORKOUT_UNDO_SKIP_MS;
    w->phase_remaining_ms = w->phases[w->phase_index].duration_ms;
    w->last_tick_ms = now_ms;
    queue_cue(w, WORKOUT_CUE_PHASE_CHANGE);
}

bool workout_request_skip(WorkoutState *w, uint64_t now_ms, uint64_t epoch_sec) {
    if (!w || !w->is_running || w->is_event_active) return false;
    if (!w->skip_confirm_pending) {
        w->skip_confirm_pending = true;
        w->skip_confirm_until_ms = now_ms + WORKOUT_CONFIRM_TIMEOUT_MS;
        w->end_confirm_pending = false;
        w->end_confirm_until_ms = 0;
        return false;
    }
    workout_skip_phase(w, now_ms, epoch_sec);
    return true;
}

bool workout_undo_skip(WorkoutState *w, uint64_t now_ms) {
    if (!w || !w->is_running || w->is_event_active || !w->can_undo_skip) return false;
    if (now_ms >= w->undo_skip_until_ms || w->undo_phase_index >= w->phase_count) {
        w->can_undo_skip = false;
        return false;
    }
    w->phase_index = w->undo_phase_index;
    w->phase_remaining_ms = w->undo_phase_remaining_ms;
    w->last_ding_second = -1;
    w->can_undo_skip = false;
    w->undo_skip_until_ms = 0;
    w->last_tick_ms = now_ms;
    queue_cue(w, WORKOUT_CUE_SOFT_TICK);
    return true;
}

bool workout_request_end(WorkoutState *w, uint64_t now_ms, uint64_t epoch_sec) {
    if (!w || !w->is_running || w->is_event_active) return false;
    if (!w->end_confirm_pending) {
        w->end_confirm_pending = true;
        w->end_confirm_until_ms = now_ms + WORKOUT_CONFIRM_TIMEOUT_MS;
        w->skip_confirm_pending = false;
        w->skip_confirm_until_ms = 0;
        return false;
    }
    finish_workout(w, false, epoch_sec);
    return true;
}

void workout_weekly_stats(const RideHistory *h, uint64_t now_epoch_sec,
                          uint32_t *out_rides, uint32_t *out_minutes) {
    if (out_rides) *out_rides = 0;
    if (out_minutes) *out_minutes = 0;
    if (!h || now_epoch_sec < WORKOUT_SEVEN_DAYS_SEC) return;
    uint64_t cutoff = now_epoch_sec - WORKOUT_SEVEN_DAYS_SEC;
    uint64_t upper = now_epoch_sec + 86400ULL;
    uint32_t rides = 0;
    uint64_t total_sec = 0;
    uint16_t count = h->count > WORKOUT_MAX_HISTORY ? WORKOUT_MAX_HISTORY : h->count;
    for (uint16_t i = 0; i < count; i++) {
        uint64_t ts = h->items[i].timestamp_sec;
        if (ts >= cutoff && ts <= upper) {
            rides++;
            total_sec += h->items[i].active_sec;
        }
    }
    if (out_rides) *out_rides = rides;
    if (out_minutes) *out_minutes = (uint32_t)((total_sec + 30ULL) / 60ULL);
}

bool workout_request_clear_history(WorkoutState *w, uint64_t now_ms) {
    if (!w || w->history.count == 0u) return false;
    if (!w->clear_history_pending) {
        w->clear_history_pending = true;
        w->clear_history_until_ms = now_ms + WORKOUT_CONFIRM_TIMEOUT_MS;
        return false;
    }
    w->clear_history_pending = false;
    w->clear_history_until_ms = 0;
    w->history.count = 0;
    w->history.lifetime = (LifetimeStats){0};
    w->history_dirty = true;
    return true;
}

void workout_return_to_setup(WorkoutState *w) {
    if (!w) return;
    w->is_running = false;
    w->is_paused = false;
    w->is_event_active = false;
    w->end_confirm_pending = false;
    w->skip_confirm_pending = false;
    w->clear_history_pending = false;
    w->screen = SCREEN_SETUP;
}

WorkoutCue workout_take_cue(WorkoutState *w) {
    if (!w || w->cue_mask == 0u) return WORKOUT_CUE_NONE;
    static const WorkoutCue priority[] = {
        WORKOUT_CUE_COMPLETE,
        WORKOUT_CUE_EVENT_CHIME,
        WORKOUT_CUE_PHASE_CHANGE,
        WORKOUT_CUE_DING,
        WORKOUT_CUE_SOFT_TICK,
    };
    for (size_t i = 0; i < sizeof(priority) / sizeof(priority[0]); i++) {
        uint8_t bit = (uint8_t)(1u << priority[i]);
        if ((w->cue_mask & bit) != 0u) {
            w->cue_mask &= (uint8_t)~bit;
            return priority[i];
        }
    }
    w->cue_mask = 0;
    return WORKOUT_CUE_NONE;
}
