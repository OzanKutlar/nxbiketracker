#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "calories.h"

#define WORKOUT_MAX_PHASES 204
#define WORKOUT_MAX_PHASE_STEPS 200
#define WORKOUT_MAX_DELTA_MS (4ULL * 60ULL * 60ULL * 1000ULL)
#define WORKOUT_MAX_EVENTS 32
#define WORKOUT_EVENT_TEXT_MAX 128
#define WORKOUT_MAX_COMPLETED_EVENTS 64
#define WORKOUT_MAX_HISTORY 50
#define WORKOUT_SEVEN_DAYS_SEC (7ULL * 24ULL * 60ULL * 60ULL)
#define WORKOUT_CONFIRM_TIMEOUT_MS 4000ULL
#define WORKOUT_UNDO_SKIP_MS 8000ULL
#define WORKOUT_DEFAULT_EVENT_COUNT 8
#define WORKOUT_MIN_HISTORY_SEC 5u
#define WORKOUT_MAX_SETS 100u

typedef enum {
    WORKOUT_MODE_ZONE2 = 0,
    WORKOUT_MODE_INTERVALS = 1,
} WorkoutMode;

typedef enum {
    EVENT_FREQ_LIGHT = 0,
    EVENT_FREQ_BALANCED = 1,
    EVENT_FREQ_FREQUENT = 2,
    EVENT_FREQ_COUNT = 3,
} EventFreq;

typedef enum {
    PHASE_WARMUP = 0,
    PHASE_ZONE2 = 1,
    PHASE_SLOW = 2,
    PHASE_FAST = 3,
    PHASE_COOLDOWN = 4,
    PHASE_TYPE_COUNT = 5,
} PhaseType;

enum {
    SOUND_VOL_LOW = 1,
    SOUND_VOL_MED = 2,
    SOUND_VOL_HIGH = 3,
};

typedef enum {
    WORKOUT_CUE_NONE = 0,
    WORKOUT_CUE_DING = 1,
    WORKOUT_CUE_SOFT_TICK = 2,
    WORKOUT_CUE_PHASE_CHANGE = 3,
    WORKOUT_CUE_EVENT_CHIME = 4,
    WORKOUT_CUE_COMPLETE = 5,
    WORKOUT_CUE_COUNT = 6,
} WorkoutCue;

typedef enum {
    SCREEN_SETUP = 0,
    SCREEN_EVENTS = 1,
    SCREEN_HISTORY = 2,
    SCREEN_TRACKER = 3,
    SCREEN_SUMMARY = 4,
    SCREEN_HEARTBEAT = 5,
} WorkoutScreen;

typedef struct {
    WorkoutMode mode;
    uint16_t main_min;         // 1..360 minutes (active mode duration)
    uint16_t zone2_main_min;   // remembered Zone 2 duration
    uint16_t intervals_main_min; // remembered Intervals duration
    uint16_t slow_half_min;    // 1..120 (0.5..60.0 minutes)
    uint16_t fast_half_min;    // 1..120 (0.5..60.0 minutes)
    uint16_t warmup_half_min;  // 0..60 (0.0..30.0 minutes)
    uint16_t cooldown_half_min;// 0..60 (0.0..30.0 minutes)
    bool events_enabled;
    uint8_t event_freq;        // EventFreq
    bool sound_enabled;
    uint8_t sound_volume;      // SOUND_VOL_LOW..SOUND_VOL_HIGH
    bool haptics_enabled;
    PulseProfile profile;
    uint16_t daily_time_goal_min; // 5..360 minutes (default 45)
    uint16_t daily_kcal_goal;     // 50..5000 kcal (default 300)
} WorkoutSettings;

typedef struct {
    uint16_t sets;
    uint16_t phase_count;
    uint64_t total_ms;
    bool rounded;
    bool capped;
    char headline[96];
    char breakdown[104];
} WorkoutPreview;

typedef struct {
    PhaseType type;
    uint64_t duration_ms;
    uint16_t set_num;
} WorkoutPhase;

typedef struct {
    uint16_t count;
    char items[WORKOUT_MAX_EVENTS][WORKOUT_EVENT_TEXT_MAX];
} EventList;

typedef struct {
    uint64_t timestamp_sec;
    WorkoutMode mode;
    uint32_t active_sec;
    bool completed_naturally;
    uint16_t quests_completed;
    PulseSummary pulse;
} RideHistoryItem;

typedef struct {
    uint32_t total_rides;
    uint64_t total_active_sec;
    uint32_t total_quests;
    uint32_t total_kcal_tenths;
} LifetimeStats;

typedef struct {
    uint16_t count;
    RideHistoryItem items[WORKOUT_MAX_HISTORY];
    LifetimeStats lifetime;
} RideHistory;

typedef struct {
    uint32_t default_ms;
    uint32_t remaining_ms;
    bool is_running;
    bool detected;
    uint64_t last_tick_ms;
    int last_tick_second;
} QuestTimer;

typedef struct {
    WorkoutSettings settings;
    EventList event_pool;
    RideHistory history;
    WorkoutScreen screen;
    bool is_running;
    bool is_paused;
    bool is_event_active;
    bool completed_naturally;
    bool end_confirm_pending;
    uint64_t end_confirm_until_ms;
    bool skip_confirm_pending;
    uint64_t skip_confirm_until_ms;
    bool clear_history_pending;
    uint64_t clear_history_until_ms;
    uint64_t last_tick_ms;
    int last_ding_second;
    WorkoutPhase phases[WORKOUT_MAX_PHASES];
    uint16_t phase_count;
    uint16_t phase_index;
    uint16_t total_sets;
    uint64_t phase_remaining_ms;
    uint64_t total_planned_ms;
    uint64_t total_active_ms;
    bool can_undo_skip;
    uint16_t undo_phase_index;
    uint64_t undo_phase_remaining_ms;
    uint64_t undo_skip_until_ms;
    RidePulse pulse;
    bool session_events_enabled;
    uint8_t session_event_freq;
    uint16_t event_deck[WORKOUT_MAX_EVENTS];
    uint16_t event_deck_len;
    int16_t last_event_idx;
    char current_event_text[WORKOUT_EVENT_TEXT_MAX];
    int64_t next_event_in_ms;
    uint16_t completed_event_count;
    char completed_events[WORKOUT_MAX_COMPLETED_EVENTS][WORKOUT_EVENT_TEXT_MAX];
    QuestTimer quest_timer;
    uint64_t event_opened_ms;
    uint32_t rng_state;
    uint8_t cue_mask;
    bool history_dirty;
    bool woke_screen_req;
} WorkoutState;

void workout_settings_defaults(WorkoutSettings *s);
void workout_settings_clamp(WorkoutSettings *s);
void workout_set_mode(WorkoutSettings *s, WorkoutMode mode);
void workout_events_defaults(EventList *list);
void workout_init(WorkoutState *w, uint32_t rng_seed);

const char *workout_phase_label(PhaseType type);
const char *workout_phase_cue(PhaseType type);
const char *workout_freq_label(uint8_t freq);
const char *workout_freq_window_text(uint8_t freq);
const char *workout_volume_label(bool enabled, uint8_t volume);

void workout_format_duration(uint64_t total_secs, bool force_hours, char *out, size_t cap);
void workout_format_half_min(uint16_t half_min, char *out, size_t cap);
void workout_compute_preview(const WorkoutSettings *s, WorkoutPreview *out);
void workout_format_preview(const WorkoutSettings *s, char *out, size_t cap);

bool workout_build_schedule(const WorkoutSettings *s, WorkoutPhase *phases, uint16_t max_phases,
                            uint16_t *out_count, uint16_t *out_sets, uint64_t *out_total_ms);
void workout_parse_quest_duration(const char *text, uint32_t *out_secs, bool *out_detected);

const WorkoutPhase *workout_current_phase(const WorkoutState *w);
uint64_t workout_remaining_ms(const WorkoutState *w);
bool workout_is_main_phase(PhaseType type);
bool workout_can_manual_trigger_event(const WorkoutState *w);

bool workout_start(WorkoutState *w, uint64_t now_ms);
void workout_tick(WorkoutState *w, uint64_t now_ms, uint64_t epoch_sec);
void workout_toggle_pause(WorkoutState *w, uint64_t now_ms);
void workout_skip_phase(WorkoutState *w, uint64_t now_ms, uint64_t epoch_sec);
bool workout_request_skip(WorkoutState *w, uint64_t now_ms, uint64_t epoch_sec);
bool workout_undo_skip(WorkoutState *w, uint64_t now_ms);
bool workout_request_end(WorkoutState *w, uint64_t now_ms, uint64_t epoch_sec);
void workout_save_interrupted(WorkoutState *w, uint64_t epoch_sec);
void workout_open_event(WorkoutState *w, uint64_t now_ms);
void workout_reroll_event(WorkoutState *w, uint64_t now_ms);
void workout_close_event(WorkoutState *w, bool completed, uint64_t now_ms);

void workout_quest_timer_set_secs(WorkoutState *w, uint32_t secs, bool detected);
void workout_quest_timer_toggle(WorkoutState *w, uint64_t now_ms);
void workout_quest_timer_reset(WorkoutState *w);

void workout_weekly_stats(const RideHistory *h, uint64_t now_epoch_sec,
                          uint32_t *out_rides, uint32_t *out_minutes);
bool workout_request_clear_history(WorkoutState *w, uint64_t now_ms);
void workout_return_to_setup(WorkoutState *w);
WorkoutCue workout_take_cue(WorkoutState *w);
