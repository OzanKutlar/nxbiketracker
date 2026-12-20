#include "activity.h"
#include <string.h>
#include <time.h>

static bool is_leap_year(uint16_t year) {
    return (year % 4u == 0u && year % 100u != 0u) || (year % 400u == 0u);
}

uint8_t activity_days_in_month(uint16_t year, uint8_t month) {
    static const uint8_t DAYS[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1u || month > 12u) return 30u;
    if (month == 2u && is_leap_year(year)) return 29u;
    return DAYS[month - 1u];
}

bool activity_date_valid(ActivityDate d) {
    if (d.year < 1970u || d.year > 2099u) return false;
    if (d.month < 1u || d.month > 12u) return false;
    return d.day >= 1u && d.day <= activity_days_in_month(d.year, d.month);
}

// Howard Hinnant civil-from/to-days algorithms (days since 1970-01-01).
int32_t activity_date_to_days(ActivityDate d) {
    if (!activity_date_valid(d)) d = (ActivityDate){2025, 1, 1};
    int32_t y = (int32_t)d.year - (d.month <= 2u ? 1 : 0);
    int32_t era = (y >= 0 ? y : y - 399) / 400;
    uint32_t yoe = (uint32_t)(y - era * 400);
    uint32_t mp = (d.month > 2u) ? (uint32_t)(d.month - 3u) : (uint32_t)(d.month + 9u);
    uint32_t doy = (153u * mp + 2u) / 5u + (uint32_t)d.day - 1u;
    uint32_t doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return era * 146097 + (int32_t)doe - 719468;
}

ActivityDate activity_date_from_days(int32_t days) {
    int32_t z = days + 719468;
    int32_t era = (z >= 0 ? z : z - 146096) / 146097;
    uint32_t doe = (uint32_t)(z - era * 146097);
    uint32_t yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
    int32_t y = (int32_t)yoe + era * 400;
    uint32_t doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
    uint32_t mp = (5u * doy + 2u) / 153u;
    uint32_t d = doy - (153u * mp + 2u) / 5u + 1u;
    uint32_t m = mp < 10u ? mp + 3u : mp - 9u;
    y += (m <= 2u) ? 1 : 0;
    if (y < 1970) return (ActivityDate){1970, 1, 1};
    if (y > 2099) return (ActivityDate){2099, 12, 31};
    return (ActivityDate){(uint16_t)y, (uint8_t)m, (uint8_t)d};
}

ActivityDate activity_date_from_epoch(uint64_t epoch_sec) {
    if (epoch_sec == 0ULL) return (ActivityDate){2025, 1, 1};
    time_t t = (time_t)epoch_sec;
    const struct tm *tmv = localtime(&t);
    if (!tmv) return (ActivityDate){2025, 1, 1};
    int year = tmv->tm_year + 1900;
    int month = tmv->tm_mon + 1;
    int day = tmv->tm_mday;
    if (year < 1970) year = 1970;
    if (year > 2099) year = 2099;
    if (month < 1) month = 1;
    if (month > 12) month = 12;
    uint8_t max_d = activity_days_in_month((uint16_t)year, (uint8_t)month);
    if (day < 1) day = 1;
    if (day > (int)max_d) day = (int)max_d;
    return (ActivityDate){(uint16_t)year, (uint8_t)month, (uint8_t)day};
}

int activity_date_compare(ActivityDate a, ActivityDate b) {
    if (a.year != b.year) return a.year < b.year ? -1 : 1;
    if (a.month != b.month) return a.month < b.month ? -1 : 1;
    if (a.day != b.day) return a.day < b.day ? -1 : 1;
    return 0;
}

ActivityDate activity_date_add_days(ActivityDate d, int32_t delta) {
    return activity_date_from_days(activity_date_to_days(d) + delta);
}

uint8_t activity_day_of_week(ActivityDate d) {
    // 1970-01-01 was Thursday (index 3 when Mon=0..Sun=6).
    int32_t r = (activity_date_to_days(d) + 3) % 7;
    if (r < 0) r += 7;
    return (uint8_t)r;
}

bool activity_is_weekend(ActivityDate d) {
    uint8_t dow = activity_day_of_week(d);
    return dow >= 5u;
}

void activity_step_month(uint16_t *year, uint8_t *month, int delta) {
    if (!year || !month) return;
    int total = ((int)(*year) - 1970) * 12 + ((int)(*month) - 1) + delta;
    if (total < 0) total = 0;
    int max_total = (2099 - 1970) * 12 + 11;
    if (total > max_total) total = max_total;
    *year = (uint16_t)(1970 + total / 12);
    *month = (uint8_t)(1 + total % 12);
}

const char *activity_month_name(uint8_t month) {
    static const char *const NAMES[12] = {
        "January", "February", "March", "April", "May", "June",
        "July", "August", "September", "October", "November", "December"
    };
    return (month >= 1u && month <= 12u) ? NAMES[month - 1u] : "January";
}

const char *activity_month_short(uint8_t month) {
    static const char *const SHORT[12] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    return (month >= 1u && month <= 12u) ? SHORT[month - 1u] : "Jan";
}

const char *activity_weekday_short(uint8_t dow) {
    static const char *const DAYS[7] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    return dow < 7u ? DAYS[dow] : "Mon";
}

const char *activity_mode_label(uint8_t mode) {
    switch (mode) {
    case ACTIVITY_MODE_ZONE2: return "Zone 2 Steady";
    case ACTIVITY_MODE_INTERVALS: return "Intervals";
    case ACTIVITY_MODE_OTHER:
    default: return "Other Ride";
    }
}

const char *activity_error_message(ActivityError err) {
    switch (err) {
    case ACTIVITY_OK: return "";
    case ACTIVITY_ERR_INVALID_DATE: return "Invalid calendar date.";
    case ACTIVITY_ERR_FUTURE_DATE: return "Cannot log entries in the future.";
    case ACTIVITY_ERR_INVALID_DURATION: return "Duration must be 1 to 360 minutes.";
    case ACTIVITY_ERR_INVALID_KCAL: return "Calories must be 0 to 5000 kcal.";
    case ACTIVITY_ERR_LIST_FULL: return "Log is full (max 128 entries). Delete an old entry first.";
    case ACTIVITY_ERR_NOT_FOUND: return "Entry not found.";
    default: return "Could not save entry.";
    }
}

ActivityDate activity_grid_start(uint16_t year, uint8_t month) {
    if (year < 1970u || year > 2099u) year = 2025u;
    if (month < 1u || month > 12u) month = 1u;
    ActivityDate month_end = {year, month, activity_days_in_month(year, month)};
    uint8_t end_dow = activity_day_of_week(month_end);
    int32_t days_until_sunday = (int32_t)(6u - end_dow);
    int32_t grid_end_days = activity_date_to_days(month_end) + days_until_sunday;
    return activity_date_from_days(grid_end_days - (ACTIVITY_GRID_DAYS - 1));
}

uint8_t activity_month_rows(uint16_t year, uint8_t month) {
    if (year < 1970u || year > 2099u) year = 2025u;
    if (month < 1u || month > 12u) month = 1u;
    uint8_t first_dow = activity_day_of_week((ActivityDate){year, month, 1});
    uint8_t dim = activity_days_in_month(year, month);
    uint8_t rows = (uint8_t)((first_dow + dim + 6u) / 7u);
    if (rows < 4u) rows = 4u;
    if (rows > 6u) rows = 6u;
    return rows;
}

uint8_t activity_first_month_col(ActivityDate grid_start, uint16_t year, uint8_t month) {
    if (year < 1970u || year > 2099u) year = 2025u;
    if (month < 1u || month > 12u) month = 1u;
    int32_t diff = activity_date_to_days((ActivityDate){year, month, 1}) - activity_date_to_days(grid_start);
    if (diff < 0) return 0u;
    int32_t col = diff / 7;
    if (col >= ACTIVITY_GRID_WEEKS) col = ACTIVITY_GRID_WEEKS - 1;
    return (uint8_t)col;
}

void activity_log_init(ActivityLog *log) {
    if (!log) return;
    memset(log, 0, sizeof(*log));
    log->next_id = 1u;
}

static ActivityError validate_entry_fields(ActivityDate date, uint16_t duration_min,
                                           uint32_t kcal_tenths, const ActivityDate *today) {
    if (!activity_date_valid(date)) return ACTIVITY_ERR_INVALID_DATE;
    if (today && activity_date_valid(*today) && activity_date_compare(date, *today) > 0) {
        return ACTIVITY_ERR_FUTURE_DATE;
    }
    if (duration_min < 1u || duration_min > ACTIVITY_MAX_DURATION_MIN) {
        return ACTIVITY_ERR_INVALID_DURATION;
    }
    if (kcal_tenths > ACTIVITY_MAX_KCAL_TENTHS) {
        return ACTIVITY_ERR_INVALID_KCAL;
    }
    return ACTIVITY_OK;
}

static uint8_t clamp_mode(uint8_t mode) {
    return mode < ACTIVITY_MODE_COUNT ? mode : ACTIVITY_MODE_ZONE2;
}

ActivityError activity_add_entry(ActivityLog *log, ActivityDate date, uint8_t mode,
                                 uint16_t duration_min, uint32_t kcal_tenths,
                                 const ActivityDate *today, uint32_t *out_id) {
    if (!log) return ACTIVITY_ERR_INVALID_DATE;
    ActivityError err = validate_entry_fields(date, duration_min, kcal_tenths, today);
    if (err != ACTIVITY_OK) return err;
    if (log->count >= ACTIVITY_MAX_ENTRIES) return ACTIVITY_ERR_LIST_FULL;
    if (log->next_id == 0u) log->next_id = 1u;
    uint32_t id = log->next_id++;
    if (log->next_id == 0u) log->next_id = 1u;
    log->items[log->count++] = (ActivityEntry){
        .id = id,
        .date = date,
        .mode = clamp_mode(mode),
        .duration_min = duration_min,
        .kcal_tenths = kcal_tenths,
    };
    if (out_id) *out_id = id;
    return ACTIVITY_OK;
}

ActivityError activity_update_entry(ActivityLog *log, uint32_t id, ActivityDate date, uint8_t mode,
                                    uint16_t duration_min, uint32_t kcal_tenths,
                                    const ActivityDate *today) {
    if (!log || id == 0u) return ACTIVITY_ERR_NOT_FOUND;
    ActivityError err = validate_entry_fields(date, duration_min, kcal_tenths, today);
    if (err != ACTIVITY_OK) return err;
    uint16_t count = log->count > ACTIVITY_MAX_ENTRIES ? ACTIVITY_MAX_ENTRIES : log->count;
    for (uint16_t i = 0; i < count; i++) {
        if (log->items[i].id == id) {
            log->items[i].date = date;
            log->items[i].mode = clamp_mode(mode);
            log->items[i].duration_min = duration_min;
            log->items[i].kcal_tenths = kcal_tenths;
            return ACTIVITY_OK;
        }
    }
    return ACTIVITY_ERR_NOT_FOUND;
}

bool activity_delete_entry(ActivityLog *log, uint32_t id) {
    if (!log || id == 0u) return false;
    uint16_t count = log->count > ACTIVITY_MAX_ENTRIES ? ACTIVITY_MAX_ENTRIES : log->count;
    for (uint16_t i = 0; i < count; i++) {
        if (log->items[i].id == id) {
            for (uint16_t j = i + 1u; j < count; j++) {
                log->items[j - 1u] = log->items[j];
            }
            log->count = (uint16_t)(count - 1u);
            return true;
        }
    }
    return false;
}

const ActivityEntry *activity_find_entry(const ActivityLog *log, uint32_t id) {
    if (!log || id == 0u) return NULL;
    uint16_t count = log->count > ACTIVITY_MAX_ENTRIES ? ACTIVITY_MAX_ENTRIES : log->count;
    for (uint16_t i = 0; i < count; i++) {
        if (log->items[i].id == id) return &log->items[i];
    }
    return NULL;
}

uint8_t activity_intensity_level(uint64_t value, uint64_t goal) {
    if (value == 0ULL) return 0u;
    if (goal == 0ULL || value >= goal) return 3u;
    if (value * 2ULL >= goal) return 2u;
    return 1u;
}

static void finalize_day_record(ActivityDayRecord *rec, uint64_t time_goal_sec, uint64_t kcal_goal_tenths) {
    rec->is_weekend = activity_is_weekend(rec->date);
    rec->time_level = activity_intensity_level(rec->total_sec, time_goal_sec);
    rec->kcal_level = activity_intensity_level(rec->total_kcal_tenths, kcal_goal_tenths);
    rec->time_goal_met = time_goal_sec > 0ULL && rec->total_sec >= time_goal_sec;
    rec->kcal_goal_met = kcal_goal_tenths > 0ULL && rec->total_kcal_tenths >= kcal_goal_tenths;
}

static uint32_t sat_add_u32(uint32_t a, uint32_t b) {
    return (UINT32_MAX - a < b) ? UINT32_MAX : (a + b);
}

void activity_resolve_range(ActivityDate start, uint16_t count, const RideHistory *history,
                            const ActivityLog *log, uint16_t daily_time_goal_min,
                            uint16_t daily_kcal_goal, ActivityDayRecord *out_records) {
    if (!out_records || count == 0u) return;
    uint16_t n = count > ACTIVITY_GRID_DAYS ? ACTIVITY_GRID_DAYS : count;
    int32_t start_day = activity_date_to_days(start);
    for (uint16_t i = 0; i < n; i++) {
        memset(&out_records[i], 0, sizeof(out_records[i]));
        out_records[i].date = activity_date_from_days(start_day + (int32_t)i);
    }

    if (history) {
        uint16_t hc = history->count > WORKOUT_MAX_HISTORY ? WORKOUT_MAX_HISTORY : history->count;
        for (uint16_t i = 0; i < hc; i++) {
            const RideHistoryItem *it = &history->items[i];
            if (it->timestamp_sec == 0ULL) continue;
            int32_t idx = activity_date_to_days(activity_date_from_epoch(it->timestamp_sec)) - start_day;
            if (idx >= 0 && idx < (int32_t)n) {
                ActivityDayRecord *rec = &out_records[idx];
                rec->total_sec = sat_add_u32(rec->total_sec, it->active_sec);
                rec->total_kcal_tenths = sat_add_u32(rec->total_kcal_tenths, it->pulse.kcal_tenths);
                if (rec->ride_count < UINT16_MAX) rec->ride_count++;
            }
        }
    }

    if (log) {
        uint16_t lc = log->count > ACTIVITY_MAX_ENTRIES ? ACTIVITY_MAX_ENTRIES : log->count;
        for (uint16_t i = 0; i < lc; i++) {
            const ActivityEntry *e = &log->items[i];
            int32_t idx = activity_date_to_days(e->date) - start_day;
            if (idx >= 0 && idx < (int32_t)n) {
                ActivityDayRecord *rec = &out_records[idx];
                rec->total_sec = sat_add_u32(rec->total_sec, (uint32_t)e->duration_min * 60u);
                rec->total_kcal_tenths = sat_add_u32(rec->total_kcal_tenths, e->kcal_tenths);
                if (rec->manual_count < UINT16_MAX) rec->manual_count++;
            }
        }
    }

    uint64_t time_goal_sec = (uint64_t)(daily_time_goal_min ? daily_time_goal_min : ACTIVITY_DEFAULT_TIME_GOAL_MIN) * 60ULL;
    uint64_t kcal_goal_tenths = (uint64_t)(daily_kcal_goal ? daily_kcal_goal : ACTIVITY_DEFAULT_KCAL_GOAL) * 10ULL;
    for (uint16_t i = 0; i < n; i++) {
        finalize_day_record(&out_records[i], time_goal_sec, kcal_goal_tenths);
    }
}

void activity_resolve_day(ActivityDate date, const RideHistory *history, const ActivityLog *log,
                          uint16_t daily_time_goal_min, uint16_t daily_kcal_goal,
                          ActivityDayRecord *out) {
    if (!out) return;
    activity_resolve_range(date, 1u, history, log, daily_time_goal_min, daily_kcal_goal, out);
}

void activity_resolve_month(uint16_t year, uint8_t month, const RideHistory *history,
                            const ActivityLog *log, uint16_t daily_time_goal_min,
                            uint16_t daily_kcal_goal, ActivityMonthSummary *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (year < 1970u || year > 2099u) year = 2025u;
    if (month < 1u || month > 12u) month = 1u;
    uint8_t dim = activity_days_in_month(year, month);
    ActivityDayRecord days[31];
    activity_resolve_range((ActivityDate){year, month, 1}, dim, history, log,
                           daily_time_goal_min, daily_kcal_goal, days);
    out->year = year;
    out->month = month;
    out->days_in_month = dim;
    for (uint8_t i = 0; i < dim; i++) {
        if (days[i].total_sec > 0u || days[i].total_kcal_tenths > 0u) out->active_days++;
        if (days[i].time_goal_met) out->time_goal_days++;
        if (days[i].kcal_goal_met) out->kcal_goal_days++;
        out->total_sec += days[i].total_sec;
        out->total_kcal_tenths = sat_add_u32(out->total_kcal_tenths, days[i].total_kcal_tenths);
    }
}
