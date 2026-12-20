#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "workout.h"

enum {
    ACTIVITY_MAX_ENTRIES = 128,
    ACTIVITY_GRID_WEEKS = 16,
    ACTIVITY_GRID_DAYS = 112,
    ACTIVITY_DEFAULT_TIME_GOAL_MIN = 45,
    ACTIVITY_DEFAULT_KCAL_GOAL = 300,
    ACTIVITY_MIN_TIME_GOAL_MIN = 5,
    ACTIVITY_MAX_TIME_GOAL_MIN = 360,
    ACTIVITY_MIN_KCAL_GOAL = 50,
    ACTIVITY_MAX_KCAL_GOAL = 5000,
    ACTIVITY_MAX_DURATION_MIN = 360,
    ACTIVITY_MAX_KCAL_TENTHS = 50000,
};

typedef enum {
    ACTIVITY_MODE_ZONE2 = 0,
    ACTIVITY_MODE_INTERVALS = 1,
    ACTIVITY_MODE_OTHER = 2,
    ACTIVITY_MODE_COUNT = 3,
} ActivityMode;

typedef struct {
    uint16_t year;  // 1970..2099
    uint8_t month;  // 1..12
    uint8_t day;    // 1..31
} ActivityDate;

typedef struct {
    uint32_t id;
    ActivityDate date;
    uint8_t mode;          // ActivityMode
    uint16_t duration_min; // 1..360
    uint32_t kcal_tenths;  // 0..50000 (0.0..5000.0 kcal)
} ActivityEntry;

typedef struct {
    uint16_t count;
    uint32_t next_id;
    ActivityEntry items[ACTIVITY_MAX_ENTRIES];
} ActivityLog;

typedef struct {
    ActivityDate date;
    uint32_t total_sec;
    uint32_t total_kcal_tenths;
    uint16_t ride_count;
    uint16_t manual_count;
    uint8_t time_level; // 0..3
    uint8_t kcal_level; // 0..3
    bool is_weekend;
    bool time_goal_met;
    bool kcal_goal_met;
} ActivityDayRecord;

typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t days_in_month;
    uint8_t active_days;
    uint8_t time_goal_days;
    uint8_t kcal_goal_days;
    uint64_t total_sec;
    uint32_t total_kcal_tenths;
} ActivityMonthSummary;

typedef enum {
    ACTIVITY_OK = 0,
    ACTIVITY_ERR_INVALID_DATE = 1,
    ACTIVITY_ERR_FUTURE_DATE = 2,
    ACTIVITY_ERR_INVALID_DURATION = 3,
    ACTIVITY_ERR_INVALID_KCAL = 4,
    ACTIVITY_ERR_LIST_FULL = 5,
    ACTIVITY_ERR_NOT_FOUND = 6,
} ActivityError;

bool activity_date_valid(ActivityDate d);
int32_t activity_date_to_days(ActivityDate d);
ActivityDate activity_date_from_days(int32_t days);
ActivityDate activity_date_from_epoch(uint64_t epoch_sec);
int activity_date_compare(ActivityDate a, ActivityDate b);
ActivityDate activity_date_add_days(ActivityDate d, int32_t delta);
uint8_t activity_days_in_month(uint16_t year, uint8_t month);
uint8_t activity_day_of_week(ActivityDate d); // 0=Mon .. 6=Sun
bool activity_is_weekend(ActivityDate d);
void activity_step_month(uint16_t *year, uint8_t *month, int delta);

const char *activity_month_name(uint8_t month);
const char *activity_month_short(uint8_t month);
const char *activity_weekday_short(uint8_t dow);
const char *activity_mode_label(uint8_t mode);
const char *activity_error_message(ActivityError err);

ActivityDate activity_grid_start(uint16_t year, uint8_t month);
uint8_t activity_month_rows(uint16_t year, uint8_t month);
uint8_t activity_first_month_col(ActivityDate grid_start, uint16_t year, uint8_t month);

void activity_log_init(ActivityLog *log);
ActivityError activity_add_entry(ActivityLog *log, ActivityDate date, uint8_t mode,
                                 uint16_t duration_min, uint32_t kcal_tenths,
                                 const ActivityDate *today, uint32_t *out_id);
ActivityError activity_update_entry(ActivityLog *log, uint32_t id, ActivityDate date, uint8_t mode,
                                    uint16_t duration_min, uint32_t kcal_tenths,
                                    const ActivityDate *today);
bool activity_delete_entry(ActivityLog *log, uint32_t id);
const ActivityEntry *activity_find_entry(const ActivityLog *log, uint32_t id);

uint8_t activity_intensity_level(uint64_t value, uint64_t goal);
void activity_resolve_day(ActivityDate date, const RideHistory *history, const ActivityLog *log,
                          uint16_t daily_time_goal_min, uint16_t daily_kcal_goal,
                          ActivityDayRecord *out);
void activity_resolve_range(ActivityDate start, uint16_t count, const RideHistory *history,
                            const ActivityLog *log, uint16_t daily_time_goal_min,
                            uint16_t daily_kcal_goal, ActivityDayRecord *out_records);
void activity_resolve_month(uint16_t year, uint8_t month, const RideHistory *history,
                            const ActivityLog *log, uint16_t daily_time_goal_min,
                            uint16_t daily_kcal_goal, ActivityMonthSummary *out);
