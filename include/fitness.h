#pragma once
#include "storage.h"

// Dates use the same local civil day numbers as activity.c. Weight is in 0.1 kg.
enum { FIT_DAYS=8192, FIT_POINTS=512, FIT_CHECKS=128 };
enum { FIT_TODAY, FIT_RIDE, FIT_CALENDAR, FIT_PROGRESS, FIT_PROFILE, FIT_TAB_COUNT };
enum { FIT_TREND, FIT_WEEKS, FIT_MONTH, FIT_YEAR, FIT_REPORTS };
enum { NONE_OPEN, DAY_EDITOR, WEIGHT_TARGET, RESUME_RIDE, RIDE_TOOLS, RATE_RIDE, REFLECT };
enum { HIDE_KG=1, STILL_SKY=2, NO_PROMPTS=4 };
typedef struct {
    uint32_t at;
    uint16_t value;
} FitPoint;
typedef struct {
    int32_t day;
    uint32_t seconds, kcal10, longest;
    uint16_t rides, completed, kg10, plan;
    uint8_t rest, record, mood, effort;
    char note[80];
} FitDay;
typedef struct {
    uint32_t checksum, magic, count, imported;
    uint16_t goal, flags;
    struct {
        uint32_t number, seconds;
        int32_t day;
        uint16_t before, after, checks, mood;
        FitPoint effort[FIT_CHECKS];
    } feedback[WORKOUT_MAX_HISTORY];
    FitDay days[FIT_DAYS];
} FitJournal;
typedef struct {
    FitPoint pulse[FIT_POINTS], effort[FIT_CHECKS];
    uint16_t pulses, checks, before, after;
    uint32_t main_at, cool_at, cool_step;
    uint32_t last_ten, ghost, best, week, best_week;
    uint32_t half, record, week_record, extended, next_prompt, prompt_until;
} FitSession;
typedef struct {
    uint32_t checksum, magic, imported, phase, completed;
    uint64_t remaining, active, epoch;
    RidePulse pulse;
    FitSession session;
    char events[WORKOUT_MAX_COMPLETED_EVENTS][WORKOUT_EVENT_TEXT_MAX];
    uint32_t signature;
    uint32_t event_ms, event_default, detected;
    int64_t next_event;
    char active_event[WORKOUT_EVENT_TEXT_MAX];
} FitCheckpoint;
typedef struct {
    FitJournal book;
    FitSession session;
    FitCheckpoint saved;
    int day, today, tab, row, modal, field, report, range, month, year, choice;
    FitDay draft;
    uint16_t value;
    unsigned revision;
    bool minimal, live, locked, discard, dirty, retry_history;
    uint64_t next_save, repeat_at, finish_ms, retry_at;
    int repeat_dir, repeats;
    char banner[96];
    uint64_t banner_until;
} Fitness;
typedef struct {
    uint64_t seconds, kcal10;
    unsigned sessions, days, weights, sum, peak;
    int most;
} FitStats;
FitDay *fit_day(FitJournal *b,int day,bool create);
const FitDay *fit_find(const FitJournal *b,int day);
FitDay fit_total(const FitJournal *b,const ActivityLog *log,int day);
FitStats fit_stats(const FitJournal *b,const ActivityLog *log,int day,int n);
int fit_weight(const FitJournal *b,int day);
int fit_average(const FitJournal *b,int day);
bool fit_load(FitJournal *b,const StorageIo *io);
bool fit_save(FitJournal *b,const StorageIo *io);
bool fit_sync(FitJournal *b,const RideHistory *h);
void fit_start(Fitness *f,const WorkoutState *w);
void fit_reading(FitSession *s,const WorkoutState *w);
bool fit_extend(WorkoutState *w,FitSession *s,unsigned minutes);
bool fit_offer(const WorkoutState *w,const FitSession *s);
bool fit_notify(Fitness *f,const WorkoutState *w,uint64_t now);
bool fit_checkpoint(const WorkoutState *w,const FitSession *s,uint64_t epoch,const StorageIo *io);
bool fit_read_checkpoint(FitCheckpoint *p,const WorkoutState *w,const StorageIo *io);
bool fit_resume(WorkoutState *w,FitSession *s,const FitCheckpoint *p,uint64_t now);
bool fit_forget(const StorageIo *io);
