#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include "app.h"
#include <switch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "activity.h"
#include "haptics.h"
#include "sd_io.h"
#include "sound.h"
#include "storage.h"
#include "ui.h"
#include "workout.h"

#ifndef NXBIKETRACKER_VERSION
#define NXBIKETRACKER_VERSION "dev"
#endif

enum {
    BATTERY_POLL_MS = 5000,
    DISPLAY_REFRESH_MS = 10000,
    FRAME_ACTIVE_MS = 16,
    FRAME_IDLE_MS = 32,
    REPEAT_DELAY_MS = 320,
    REPEAT_RATE_MS = 70,
    REPEAT_ACCEL_TICKS = 10,
    TOAST_DURATION_MS = 3000,
    SETTINGS_SAVE_DEBOUNCE_MS = 500,
};

typedef struct {
    bool lbl_ready;
    bool off;
    bool backlight_off;
    uint64_t retry_backlight_ms;
    bool sleep_blocked, display_held, warned;
    bool last_ride, last_visible;
    uint64_t next_refresh_ms;
} ScreenControl;

typedef struct {
    WorkoutScreen screen;
    unsigned first;
    int y, stride;
} ListDrag;

typedef struct {
    UiContext ui;
    Fitness fit;
    StorageIo book_io, resume_io;
    SdFileCtx book_ctx, resume_ctx;
    ScreenControl screen;
    WorkoutState workout;
    IrCamera camera;
    ActivityLog activity;
    SdFileCtx settings_ctx, events_ctx, history_ctx, activity_ctx;
    StorageIo settings_io, events_io, history_io, activity_io;
    ListDrag drag;
    unsigned setup_focus, profile_focus;
    unsigned events_scroll, event_cursor, history_scroll, summary_scroll;
    EventList previous_events;
    bool can_restore_events;
    bool home_github_mode;
    HistoryViewMode history_view;
    ActivityMetric activity_metric;
    uint16_t activity_year;
    uint8_t activity_month;
    ActivityDate selected_date;
    HistoryModal hist_modal;
    HistoryModal modal_return;
    unsigned day_detail_scroll;
    unsigned modal_focus;
    uint32_t edit_entry_id;
    ActivityDate draft_date;
    uint8_t draft_mode;
    uint16_t draft_duration_min;
    uint16_t draft_kcal;
    uint16_t draft_time_goal_min;
    uint16_t draft_kcal_goal;
    char modal_error[96];
    bool screen_off, touch_down;
    bool profile_dirty, settings_dirty, exit_confirm_pending, was_focused;
    bool psm_ready, sound_ready, haptics_ready;
    bool has_battery, charging;
    uint8_t battery_pct;
    int repeat_dir, scroll_repeat_dir;
    unsigned repeat_count, touch_repeat_count;
    UiHit touch_hold_hit;
    unsigned touch_hold_arg;
    uint64_t repeat_at_ms, scroll_repeat_at_ms, touch_repeat_at_ms;
    uint64_t settings_save_at_ms, exit_confirm_until_ms, next_battery_poll, toast_until_ms;
    char toast[96];
} App;

static u64 milliseconds(void) {
    return armTicksToNs(armGetSystemTick()) / 1000000ULL;
}

static uint64_t current_epoch_sec(void) {
    time_t now = time(NULL);
    return now > 0 ? (uint64_t)now : 0ULL;
}

static void backlight_set(ScreenControl *sc, bool turn_off) {
    if (!sc->lbl_ready || sc->backlight_off == turn_off) return;
    uint64_t now = milliseconds();
    if (now < sc->retry_backlight_ms) return;
    Result rc = turn_off ? lblSwitchBacklightOff(0) : lblSwitchBacklightOn(0);
    if (R_SUCCEEDED(rc)) {
        sc->backlight_off = turn_off;
        sc->retry_backlight_ms = 0;
    } else {
        sc->retry_backlight_ms = now + 500;
    }
}

static void app_set_toast(App *app, uint64_t now_ms, const char *msg) {
    snprintf(app->toast, sizeof(app->toast), "%s", msg ? msg : "");
    app->toast_until_ms = now_ms + TOAST_DURATION_MS;
}

// Sleep and dimming are separate. Keep the clock alive during deliberate
// screen-off, but only protect a visible display in the foreground.
static void update_display(App *app, uint64_t now, bool focused, bool exiting) {
    ScreenControl *sc = &app->screen;
    bool ride = !exiting && focused && app->workout.is_running;
    bool visible = !exiting && focused &&
        ((ride && !app->screen_off) ||
         (app->workout.screen == SCREEN_HEARTBEAT && app->camera.running));
    bool changed = ride != sc->last_ride || visible != sc->last_visible;
    if (!exiting && !changed && now < sc->next_refresh_ms) return;
    sc->last_ride = ride;
    sc->last_visible = visible;
    sc->next_refresh_ms = now + DISPLAY_REFRESH_MS;

    // Cache only successful calls. Retry rejected requests on the next refresh.
    if (ride != sc->sleep_blocked && R_SUCCEEDED(appletSetAutoSleepDisabled(ride)))
        sc->sleep_blocked = ride;
    if (visible != sc->display_held && R_SUCCEEDED(appletSetMediaPlaybackState(visible)))
        sc->display_held = visible;

    // Refresh the idle timer immediately on wake and periodically while riding.
    // This also covers applet modes that reject the playback state request.
    bool protected = !visible || R_SUCCEEDED(appletReportUserIsActive()) || sc->display_held;
    if (!protected && !sc->warned)
        app_set_toast(app, now, "Screen may dim. Keep-awake request failed.");
    sc->warned = !protected;
}

static bool setup_focus_enabled(const WorkoutState *w, unsigned focus) {
    if (w->settings.mode != WORKOUT_MODE_INTERVALS &&
            (focus == SETUP_FOCUS_EASY_MIN || focus == SETUP_FOCUS_BRISK_MIN)) {
        return false;
    }
    if (!w->settings.events_enabled &&
            (focus == SETUP_FOCUS_EVENT_FREQ || focus == SETUP_FOCUS_EVENTS_VIEW)) {
        return false;
    }
    return true;
}

static unsigned step_setup_focus(const WorkoutState *w, unsigned current, int dir) {
    unsigned idx = current % SETUP_FOCUS_COUNT;
    for (unsigned guard = 0; guard < SETUP_FOCUS_COUNT; guard++) {
        idx = (dir > 0) ? ((idx + 1u) % SETUP_FOCUS_COUNT)
                        : ((idx + SETUP_FOCUS_COUNT - 1u) % SETUP_FOCUS_COUNT);
        if (setup_focus_enabled(w, idx)) return idx;
    }
    return SETUP_FOCUS_START;
}

static bool adjust_u16_clamped(uint16_t *val, int delta, uint16_t lo, uint16_t hi) {
    int next = (int)(*val) + delta;
    if (next < (int)lo) next = (int)lo;
    if (next > (int)hi) next = (int)hi;
    if ((uint16_t)next == *val) return false;
    *val = (uint16_t)next;
    return true;
}

static bool adjust_stepper_row(WorkoutSettings *s, unsigned row, int delta) {
    bool ok = false;
    switch (row) {
    case 0:
        ok = adjust_u16_clamped(&s->main_min, delta, 1, 360);
        if (ok) {
            if (s->mode == WORKOUT_MODE_ZONE2) s->zone2_main_min = s->main_min;
            else s->intervals_main_min = s->main_min;
        }
        return ok;
    case 1:
        if (s->mode != WORKOUT_MODE_INTERVALS) return false;
        return adjust_u16_clamped(&s->slow_half_min, delta, 1, 120);
    case 2:
        if (s->mode != WORKOUT_MODE_INTERVALS) return false;
        return adjust_u16_clamped(&s->fast_half_min, delta, 1, 120);
    case 3: return adjust_u16_clamped(&s->warmup_half_min, delta, 0, 60);
    case 4: return adjust_u16_clamped(&s->cooldown_half_min, delta, 0, 60);
    default: return false;
    }
}

static int stepper_accel_delta(unsigned row, int dir, unsigned ticks) {
    if (ticks < REPEAT_ACCEL_TICKS) return dir;
    return dir * (row == 0u ? 5 : 2);
}

static bool cycle_preset(WorkoutSettings *s, int dir) {
    static const uint16_t presets[4] = {30, 45, 60, 90};
    int cur = -1;
    for (int i = 0; i < 4; i++) {
        if (s->main_min == presets[i]) { cur = i; break; }
    }
    int next = (cur < 0) ? (dir > 0 ? 1 : 0) : ((cur + (dir > 0 ? 1 : 3)) % 4);
    s->main_min = presets[next];
    return true;
}

static void cycle_quest_preset(WorkoutState *w, int dir) {
    static const uint32_t presets[3] = {30, 45, 60};
    int cur = 0;
    for (int i = 0; i < 3; i++) {
        if (w->quest_timer.default_ms == presets[i] * 1000u) { cur = i; break; }
    }
    int next = (cur + (dir > 0 ? 1 : 2)) % 3;
    workout_quest_timer_set_secs(w, presets[next], false);
}

static void drain_cues(WorkoutState *w, uint64_t now_ms) {
    for (unsigned guard = 0; guard < WORKOUT_CUE_COUNT; guard++) {
        WorkoutCue cue = workout_take_cue(w);
        if (cue == WORKOUT_CUE_NONE) break;
        if (w->settings.sound_enabled) sound_play(cue, now_ms);
        if (w->settings.haptics_enabled) haptics_play(cue, now_ms);
    }
}

static void app_mark_settings_dirty(App *app, uint64_t now_ms) {
    app->settings_dirty = true;
    app->settings_save_at_ms = now_ms + SETTINGS_SAVE_DEBOUNCE_MS;
}

static void app_flush_settings(App *app, uint64_t now_ms) {
    if (!app->settings_dirty) return;
    app->settings_dirty = false;
    if (!storage_settings_save(&app->workout.settings, &app->settings_io))
        app_set_toast(app, now_ms, "Settings not saved - check SD card");
}

static bool app_save_events(App *app, uint64_t now_ms) {
    if (storage_events_save(&app->workout.event_pool, &app->events_io)) return true;
    app_set_toast(app, now_ms, "Events not saved - check SD card");
    return false;
}

static bool app_save_activity(App *app, uint64_t now_ms) {
    if (storage_activity_save(&app->activity, &app->activity_io)) return true;
    app_set_toast(app, now_ms, "Activity log not saved - check SD card");
    return false;
}

static UiViewModel make_view_model(const App *app, uint64_t now_ms, uint64_t epoch_sec) {
    UiViewModel vm = {
        .workout = &app->workout, .fit=&app->fit,
        .camera = &app->camera,
        .activity = &app->activity,
        .profile_focus = app->profile_focus,
        .setup_focus = app->setup_focus,
        .events_scroll = app->events_scroll,
        .event_cursor = app->event_cursor,
        .can_restore_events = app->can_restore_events,
        .history_scroll = app->history_scroll,
        .summary_scroll = app->summary_scroll,
        .home_github_mode = app->home_github_mode,
        .history_view = app->history_view,
        .activity_metric = app->activity_metric,
        .activity_year = app->activity_year,
        .activity_month = app->activity_month,
        .selected_date = app->selected_date,
        .hist_modal = app->hist_modal,
        .day_detail_scroll = app->day_detail_scroll,
        .modal_focus = app->modal_focus,
        .edit_entry_id = app->edit_entry_id,
        .draft_date = app->draft_date,
        .draft_mode = app->draft_mode,
        .draft_duration_min = app->draft_duration_min,
        .draft_kcal = app->draft_kcal,
        .draft_time_goal_min = app->draft_time_goal_min,
        .draft_kcal_goal = app->draft_kcal_goal,
        .now_ms = now_ms,
        .now_epoch_sec = epoch_sec,
        .has_battery = app->has_battery,
        .battery_pct = app->battery_pct,
        .charging = app->charging,
    };
    snprintf(vm.modal_error, sizeof(vm.modal_error), "%s", app->modal_error);
    snprintf(vm.status_toast, sizeof(vm.status_toast), "%s", app->toast);
    snprintf(vm.version, sizeof(vm.version), "%s", NXBIKETRACKER_VERSION);
    return vm;
}

static void open_history_screen(App *app, uint64_t epoch_sec) {
    ActivityDate today = activity_date_from_epoch(epoch_sec);
    app->setup_focus = SETUP_FOCUS_HISTORY_VIEW;
    app->history_scroll = 0;
    app->history_view = HIST_VIEW_LIST;
    app->hist_modal = HIST_MODAL_NONE;
    app->day_detail_scroll = 0;
    app->modal_error[0] = '\0';
    app->activity_year = today.year;
    app->activity_month = today.month;
    app->selected_date = today;
    app->workout.clear_history_pending = false;
    app->workout.screen = SCREEN_HISTORY;
}

static void open_day_detail_modal(App *app, ActivityDate date) {
    if (activity_date_valid(date)) app->selected_date = date;
    app->day_detail_scroll = 0;
    app->modal_error[0] = '\0';
    app->hist_modal = HIST_MODAL_DAY_DETAIL;
}

static void open_manual_entry_modal(App *app, ActivityDate initial_date, uint32_t edit_id, uint64_t epoch_sec) {
    ActivityDate today = activity_date_from_epoch(epoch_sec);
    app->modal_return = (app->hist_modal == HIST_MODAL_DAY_DETAIL) ? HIST_MODAL_DAY_DETAIL : HIST_MODAL_NONE;
    app->modal_focus = MANUAL_ROW_DURATION;
    app->modal_error[0] = '\0';
    app->edit_entry_id = edit_id;
    if (edit_id > 0u) {
        const ActivityEntry *e = activity_find_entry(&app->activity, edit_id);
        if (e) {
            app->draft_date = e->date;
            app->draft_mode = e->mode;
            app->draft_duration_min = e->duration_min;
            app->draft_kcal = (uint16_t)((e->kcal_tenths + 5u) / 10u);
            app->hist_modal = HIST_MODAL_MANUAL_ENTRY;
            return;
        }
        app->edit_entry_id = 0u;
    }
    ActivityDate safe = activity_date_valid(initial_date) ? initial_date : today;
    if (epoch_sec > 0ULL && activity_date_compare(safe, today) > 0) safe = today;
    app->draft_date = safe;
    app->draft_mode = (uint8_t)app->workout.settings.mode;
    app->draft_duration_min = app->workout.settings.daily_time_goal_min;
    app->draft_kcal = app->workout.settings.daily_kcal_goal;
    app->hist_modal = HIST_MODAL_MANUAL_ENTRY;
}

static void open_goals_modal(App *app) {
    app->modal_focus = GOALS_ROW_TIME;
    app->modal_error[0] = '\0';
    app->draft_time_goal_min = app->workout.settings.daily_time_goal_min;
    app->draft_kcal_goal = app->workout.settings.daily_kcal_goal;
    app->hist_modal = HIST_MODAL_GOALS;
}

static void adjust_manual_field(App *app, unsigned row, int delta, uint64_t epoch_sec) {
    app->modal_focus = row < MANUAL_ROWS ? row : 0u;
    app->modal_error[0] = '\0';
    switch (app->modal_focus) {
    case MANUAL_ROW_DATE: {
        ActivityDate next = activity_date_add_days(app->draft_date, delta);
        if (epoch_sec > 0ULL) {
            ActivityDate today = activity_date_from_epoch(epoch_sec);
            if (activity_date_compare(next, today) > 0) next = today;
        }
        app->draft_date = next;
        break;
    }
    case MANUAL_ROW_MODE: {
        int dir = delta >= 0 ? 1 : -1;
        app->draft_mode = (uint8_t)(((int)app->draft_mode + dir + ACTIVITY_MODE_COUNT) % ACTIVITY_MODE_COUNT);
        break;
    }
    case MANUAL_ROW_DURATION:
        (void)adjust_u16_clamped(&app->draft_duration_min, delta, 1, ACTIVITY_MAX_DURATION_MIN);
        break;
    case MANUAL_ROW_KCAL:
        (void)adjust_u16_clamped(&app->draft_kcal, delta * 10, 0, 5000);
        break;
    default: break;
    }
}

static void adjust_goals_field(App *app, unsigned row, int delta) {
    app->modal_focus = row < GOALS_ROWS ? row : 0u;
    if (app->modal_focus == GOALS_ROW_TIME) {
        (void)adjust_u16_clamped(&app->draft_time_goal_min, delta * 5,
                                 ACTIVITY_MIN_TIME_GOAL_MIN, ACTIVITY_MAX_TIME_GOAL_MIN);
    } else {
        (void)adjust_u16_clamped(&app->draft_kcal_goal, delta * 25,
                                 ACTIVITY_MIN_KCAL_GOAL, ACTIVITY_MAX_KCAL_GOAL);
    }
}

static bool save_manual_entry(App *app, uint64_t now_ms, uint64_t epoch_sec) {
    ActivityDate today = activity_date_from_epoch(epoch_sec);
    const ActivityDate *today_ptr = epoch_sec > 0ULL ? &today : NULL;
    uint32_t kcal_tenths = (uint32_t)app->draft_kcal * 10u;
    ActivityError err = ACTIVITY_OK;
    if (app->edit_entry_id > 0u) {
        err = activity_update_entry(&app->activity, app->edit_entry_id, app->draft_date,
                                    app->draft_mode, app->draft_duration_min, kcal_tenths, today_ptr);
    } else {
        err = activity_add_entry(&app->activity, app->draft_date, app->draft_mode,
                                 app->draft_duration_min, kcal_tenths, today_ptr, NULL);
    }
    if (err != ACTIVITY_OK) {
        snprintf(app->modal_error, sizeof(app->modal_error), "%s", activity_error_message(err));
        return false;
    }
    app->selected_date = app->draft_date;
    app->activity_year = app->draft_date.year;
    app->activity_month = app->draft_date.month;
    bool was_edit = app->edit_entry_id > 0u;
    app->edit_entry_id = 0u;
    app->modal_error[0] = '\0';
    app->hist_modal = HIST_MODAL_DAY_DETAIL;
    if (app_save_activity(app, now_ms)) {
        app_set_toast(app, now_ms, was_edit ? "Updated entry" : "Logged calorie & time entry");
    }
    return true;
}

static void quick_log_selected_day(App *app, uint64_t now_ms, uint64_t epoch_sec) {
    ActivityDate today = activity_date_from_epoch(epoch_sec);
    const ActivityDate *today_ptr = epoch_sec > 0ULL ? &today : NULL;
    const WorkoutSettings *s = &app->workout.settings;
    ActivityError err = activity_add_entry(&app->activity, app->selected_date, (uint8_t)s->mode,
                                           s->daily_time_goal_min, (uint32_t)s->daily_kcal_goal * 10u,
                                           today_ptr, NULL);
    if (err != ACTIVITY_OK) {
        app_set_toast(app, now_ms, activity_error_message(err));
        return;
    }
    if (app_save_activity(app, now_ms)) {
        char msg[80];
        snprintf(msg, sizeof(msg), "Logged %um / %u kcal",
                 (unsigned)s->daily_time_goal_min, (unsigned)s->daily_kcal_goal);
        app_set_toast(app, now_ms, msg);
    }
}

static void move_selected_day(App *app, int32_t delta_days) {
    ActivityDate next = activity_date_add_days(app->selected_date, delta_days);
    app->selected_date = next;
    bool is_month = (app->workout.screen == SCREEN_SETUP) ? !app->home_github_mode : (app->history_view == HIST_VIEW_MONTH);
    if (is_month) {
        app->activity_year = next.year;
        app->activity_month = next.month;
    } else {
        ActivityDate gs = activity_grid_start(app->activity_year, app->activity_month);
        ActivityDate me = {app->activity_year, app->activity_month,
                           activity_days_in_month(app->activity_year, app->activity_month)};
        if (activity_date_compare(next, gs) < 0 || activity_date_compare(next, me) > 0) {
            app->activity_year = next.year;
            app->activity_month = next.month;
        }
    }
}

static void clear_camera(IrCamera *cam) {
    ir_cancel(cam);
    *cam = (IrCamera){0};
}

static void open_heartbeat(App *app) {
    clear_camera(&app->camera);
    app->setup_focus = SETUP_FOCUS_HEARTBEAT;
    app->profile_focus = PROFILE_CHECKS;
    app->workout.screen = SCREEN_HEARTBEAT;
}

static void adjust_profile(App *app, unsigned row, int delta) {
    PulseProfile *p = &app->workout.settings.profile;
    if (row >= PROFILE_ROWS || (row==PROFILE_KG && (app->fit.book.flags&HIDE_KG))) return;
    app->profile_focus = row;
    switch (row) {
    case PROFILE_CHECKS: p->enabled = !p->enabled; break;
    case PROFILE_FORMULA: p->formula = (CalorieFormula)(((int)p->formula + delta + 3) % 3); break;
    case PROFILE_AGE:
        if (!p->age) p->age = 30;
        else if (delta < 0 && p->age == PROFILE_MIN_AGE) p->age = 0;
        else adjust_u16_clamped(&p->age, delta, PROFILE_MIN_AGE, PROFILE_MAX_AGE);
        break;
    case PROFILE_KG:
        if (!p->kg) p->kg = 70;
        else if (delta < 0 && p->kg == PROFILE_MIN_KG) p->kg = 0;
        else adjust_u16_clamped(&p->kg, delta, PROFILE_MIN_KG, PROFILE_MAX_KG);
        break;
    case PROFILE_DEFAULT_HR:
        if (!p->default_bpm) p->default_bpm = 120;
        else if (delta < 0 && p->default_bpm <= PULSE_MIN_BPM) p->default_bpm = 0;
        else adjust_u16_clamped(&p->default_bpm, delta, PULSE_MIN_BPM, PULSE_MAX_BPM);
        break;
    }
    app->profile_dirty = true;
}

static void app_persist_profile(App *app, uint64_t now_ms) {
    if (!app->profile_dirty) return;
    app->profile_dirty = false;
    app->settings_dirty = false;
    if (!storage_settings_save(&app->workout.settings, &app->settings_io))
        app_set_toast(app, now_ms, "Profile not saved - check SD card");
}

static void step_sound_level(WorkoutSettings *s, int dir) {
    int level = s->sound_enabled ? (int)s->sound_volume : 0;
    level = (level + (dir > 0 ? 1 : 3)) % 4;
    if (level == 0) {
        s->sound_enabled = false;
    } else {
        s->sound_enabled = true;
        s->sound_volume = (uint8_t)level;
    }
    sound_set_volume(s->sound_volume);
}

static void pulse_sound(const WorkoutState *w, WorkoutCue cue, uint64_t now) {
    if (w->settings.sound_enabled) sound_play(cue, now);
    if (w->settings.haptics_enabled) haptics_play(cue, now);
}

static bool prompt_event_keyboard(const char *header, const char *initial, char *out, size_t cap) {
    if (!out || cap < 2) return false;
    SwkbdConfig kbd;
    if (R_FAILED(swkbdCreate(&kbd, 0))) return false;
    swkbdConfigMakePresetDefault(&kbd);
    swkbdConfigSetHeaderText(&kbd, header ? header : "Side-Quest");
    swkbdConfigSetGuideText(&kbd, cap==80 ? "Energy, sleep or a thought from today" : "e.g. Forearm Plank - 45 sec");
    if (initial && initial[0]) swkbdConfigSetInitialText(&kbd, initial);
    swkbdConfigSetStringLenMax(&kbd, cap - 1);
    char raw[WORKOUT_EVENT_TEXT_MAX];
    memset(raw, 0, sizeof(raw));
    Result rc = swkbdShow(&kbd, raw, sizeof(raw));
    swkbdClose(&kbd);
    if (R_FAILED(rc)) return false;
    return storage_event_sanitize((const uint8_t *)raw, strlen(raw), out, cap) > 0;
}

static void menu_tick(const WorkoutSettings *settings, uint64_t now_ms) {
    if (settings->sound_enabled) sound_play(WORKOUT_CUE_SOFT_TICK, now_ms);
    if (settings->haptics_enabled) haptics_play(WORKOUT_CUE_SOFT_TICK, now_ms);
}

static bool move_event_cursor(App *app, int delta) {
    unsigned count = app->workout.event_pool.count;
    if (!count) return false;
    int next = (int)app->event_cursor + delta;
    if (next < 0) next = 0;
    if ((unsigned)next >= count) next = (int)count-1;
    if ((unsigned)next == app->event_cursor) return false;
    app->event_cursor = (unsigned)next;
    if (app->event_cursor < app->events_scroll)
        app->events_scroll = app->event_cursor;
    else if (app->event_cursor >= app->events_scroll + UI_LIST_ROWS)
        app->events_scroll = app->event_cursor + 1u - UI_LIST_ROWS;
    // Shoulder buttons move a full page, even when the last page is short.
    if (delta >= UI_LIST_ROWS || delta <= -UI_LIST_ROWS) {
        unsigned end = count > UI_LIST_ROWS ? count - UI_LIST_ROWS : 0u;
        app->events_scroll = app->event_cursor < end ? app->event_cursor : end;
    }
    return true;
}

static bool scroll_list_by(App *app, int delta) {
    const WorkoutState *w = &app->workout;
    unsigned *scroll = NULL;
    unsigned count = 0, visible = UI_LIST_ROWS;
    if (w->screen == SCREEN_EVENTS) return move_event_cursor(app, delta);
    if (w->screen == SCREEN_HISTORY) {
        scroll = &app->history_scroll;
        count = w->history.count;
    } else if (w->screen == SCREEN_SUMMARY) {
        scroll = &app->summary_scroll;
        count = w->completed_event_count;
        visible = UI_SUMMARY_ROWS;
    } else return false;
    unsigned max_scroll = count > visible ? count - visible : 0u;
    int next = (int)(*scroll) + delta;
    if (next < 0) next = 0;
    if ((unsigned)next > max_scroll) next = (int)max_scroll;
    if ((unsigned)next == *scroll) return false;
    *scroll = (unsigned)next;
    return true;
}

static void pulse_feedback(App *app, uint64_t now) {
    const HeartReading *h = &app->camera.reading;
    bool ok = h->status == HR_OK;
    if (ok && app->workout.screen == SCREEN_TRACKER) {
        ok = pulse_record(&app->workout.pulse, &app->workout.settings.profile,
                          h->bpm, app->workout.total_active_ms);
        if(ok) fit_reading(&app->fit.session,&app->workout);
    }
    pulse_sound(&app->workout, ok ? WORKOUT_CUE_DING : WORKOUT_CUE_SOFT_TICK, now);
}

static void begin_check(App *app, uint64_t now) {
    ir_begin(&app->camera, now);
    if (app->camera.running) pulse_sound(&app->workout, WORKOUT_CUE_EVENT_CHIME, now);
    else pulse_feedback(app, now);
}

static void app_update_heartbeat(App *app, uint64_t now, bool focused) {
    WorkoutState *w = &app->workout;
    IrCamera *cam = &app->camera;
    bool ride = w->screen == SCREEN_TRACKER && w->settings.profile.enabled &&
                w->is_running && !w->is_paused && !w->is_event_active;
    if (!focused || (!ride && w->screen != SCREEN_HEARTBEAT)) {
        ir_cancel(cam);
        return;
    }
    if (ride && pulse_take_prompt(&w->pulse, w->total_active_ms)) {
        app->screen_off = false;
        if (!cam->running) begin_check(app, now);
    }
    if (app->screen_off) ir_cancel(cam);
    if (cam->running) {
        ir_poll(cam, now);
        if (!cam->running) pulse_feedback(app, now);
    }
}

static void start_ride_action(App *app, uint64_t now_ms) {
    if(app->fit.retry_history) { app_set_toast(app,now_ms,"Waiting for previous ride to save"); return; }
    workout_settings_clamp(&app->workout.settings);
    app->settings_dirty = true;
    app_flush_settings(app, now_ms);
    (void)app_save_events(app, now_ms);
    if (workout_start(&app->workout, now_ms)) {
        fit_start(&app->fit,&app->workout);
        clear_camera(&app->camera);
        app->summary_scroll = 0;
    }
}

static bool handle_setup_adjust(App *app, int delta, uint64_t now_ms) {
    WorkoutSettings *s = &app->workout.settings;
    unsigned f = app->setup_focus;
    bool changed = false;
    int dir = delta >= 0 ? 1 : -1;
    if (f == SETUP_FOCUS_MODE) {
        workout_set_mode(s, s->mode == WORKOUT_MODE_ZONE2 ? WORKOUT_MODE_INTERVALS : WORKOUT_MODE_ZONE2);
        changed = true;
    } else if (f == SETUP_FOCUS_PRESETS) {
        changed = cycle_preset(s, dir);
        if (changed) workout_settings_clamp(s);
    } else if (f >= SETUP_FOCUS_MAIN_MIN && f <= SETUP_FOCUS_COOLDOWN) {
        changed = adjust_stepper_row(s, f - SETUP_FOCUS_MAIN_MIN, delta);
    } else if (f == SETUP_FOCUS_EVENTS_TOGGLE) {
        s->events_enabled = !s->events_enabled;
        changed = true;
    } else if (f == SETUP_FOCUS_EVENT_FREQ && s->events_enabled) {
        s->event_freq = (uint8_t)((s->event_freq + (dir > 0 ? 1u : (EVENT_FREQ_COUNT - 1u))) % EVENT_FREQ_COUNT);
        changed = true;
    } else if (f == SETUP_FOCUS_SOUND) {
        step_sound_level(s, dir);
        if (s->sound_enabled) sound_play(WORKOUT_CUE_SOFT_TICK, now_ms);
        changed = true;
    } else if (f == SETUP_FOCUS_HEARTBEAT) {
        s->profile.enabled = !s->profile.enabled;
        changed = true;
    } else if (f == SETUP_FOCUS_HAPTICS) {
        s->haptics_enabled = !s->haptics_enabled;
        if (s->haptics_enabled) haptics_play(WORKOUT_CUE_SOFT_TICK, now_ms);
        changed = true;
    } else if (f == SETUP_FOCUS_ACTIVITY_GRID) {
        move_selected_day(app, dir * (app->home_github_mode ? 7 : 1));
        return true;
    }
    if (changed) app_mark_settings_dirty(app, now_ms);
    return changed;
}

static bool app_handle_touch_hit(App *app, UiHit hit, unsigned arg, uint64_t now_ms, uint64_t epoch_sec) {
    WorkoutState *w = &app->workout;
    WorkoutSettings *s = &w->settings;
    switch (hit) {
    case UI_HIT_MODE_ZONE2:
        workout_set_mode(s, WORKOUT_MODE_ZONE2);
        app->setup_focus = SETUP_FOCUS_MODE;
        app_mark_settings_dirty(app, now_ms);
        return true;
    case UI_HIT_MODE_INTERVALS:
        workout_set_mode(s, WORKOUT_MODE_INTERVALS);
        app->setup_focus = SETUP_FOCUS_MODE;
        app_mark_settings_dirty(app, now_ms);
        return true;
    case UI_HIT_PRESET_30: s->main_min = 30; workout_settings_clamp(s); app->setup_focus = SETUP_FOCUS_PRESETS; app_mark_settings_dirty(app, now_ms); return true;
    case UI_HIT_PRESET_45: s->main_min = 45; workout_settings_clamp(s); app->setup_focus = SETUP_FOCUS_PRESETS; app_mark_settings_dirty(app, now_ms); return true;
    case UI_HIT_PRESET_60: s->main_min = 60; workout_settings_clamp(s); app->setup_focus = SETUP_FOCUS_PRESETS; app_mark_settings_dirty(app, now_ms); return true;
    case UI_HIT_PRESET_90: s->main_min = 90; workout_settings_clamp(s); app->setup_focus = SETUP_FOCUS_PRESETS; app_mark_settings_dirty(app, now_ms); return true;
    case UI_HIT_STEP_MINUS:
        if (adjust_stepper_row(s, arg, -1)) {
            app->setup_focus = SETUP_FOCUS_MAIN_MIN + arg;
            app_mark_settings_dirty(app, now_ms);
            return true;
        }
        return false;
    case UI_HIT_STEP_PLUS:
        if (adjust_stepper_row(s, arg, 1)) {
            app->setup_focus = SETUP_FOCUS_MAIN_MIN + arg;
            app_mark_settings_dirty(app, now_ms);
            return true;
        }
        return false;
    case UI_HIT_START_RIDE:
        start_ride_action(app, now_ms);
        return true;
    case UI_HIT_TOGGLE_EVENTS:
        s->events_enabled = !s->events_enabled;
        app->setup_focus = SETUP_FOCUS_EVENTS_TOGGLE;
        app_mark_settings_dirty(app, now_ms);
        return true;
    case UI_HIT_CYCLE_FREQ:
        if (!s->events_enabled) return false;
        s->event_freq = (uint8_t)((s->event_freq + 1u) % EVENT_FREQ_COUNT);
        app->setup_focus = SETUP_FOCUS_EVENT_FREQ;
        app_mark_settings_dirty(app, now_ms);
        return true;
    case UI_HIT_OPEN_EVENTS:
        if (!s->events_enabled) return false;
        app->setup_focus = SETUP_FOCUS_EVENTS_VIEW;
        app->event_cursor = app->events_scroll = 0;
        w->screen = SCREEN_EVENTS;
        return true;
    case UI_HIT_TOGGLE_SOUND:
        s->sound_enabled = !s->sound_enabled;
        sound_set_volume(s->sound_volume);
        if (s->sound_enabled) sound_play(WORKOUT_CUE_SOFT_TICK, now_ms);
        app->setup_focus = SETUP_FOCUS_SOUND;
        app_mark_settings_dirty(app, now_ms);
        return true;
    case UI_HIT_CYCLE_SOUND_VOL:
        step_sound_level(s, 1);
        if (s->sound_enabled) sound_play(WORKOUT_CUE_SOFT_TICK, now_ms);
        app->setup_focus = SETUP_FOCUS_SOUND;
        app_mark_settings_dirty(app, now_ms);
        return true;
    case UI_HIT_TOGGLE_HAPTICS:
        s->haptics_enabled = !s->haptics_enabled;
        if (s->haptics_enabled) haptics_play(WORKOUT_CUE_SOFT_TICK, now_ms);
        app->setup_focus = SETUP_FOCUS_HAPTICS;
        app_mark_settings_dirty(app, now_ms);
        return true;
    case UI_HIT_HEARTBEAT:
        open_heartbeat(app);
        return true;
    case UI_HIT_TOGGLE_HEARTBEAT:
        s->profile.enabled = !s->profile.enabled;
        app->setup_focus = SETUP_FOCUS_HEARTBEAT;
        app_mark_settings_dirty(app, now_ms);
        return true;
    case UI_HIT_TEST_PULSE:
        begin_check(app, now_ms);
        return true;
    case UI_HIT_STOP_PULSE:
        ir_cancel(&app->camera);
        return true;
    case UI_HIT_PROFILE_MINUS:
    case UI_HIT_PROFILE_PLUS:
        adjust_profile(app, arg, hit == UI_HIT_PROFILE_PLUS ? 1 : -1);
        return true;
    case UI_HIT_RIDE_PULSE:
        if (!w->is_running || w->is_paused || w->is_event_active || !s->profile.enabled) return false;
        if (app->camera.running) ir_cancel(&app->camera);
        else begin_check(app, now_ms);
        return true;
    case UI_HIT_OPEN_HISTORY:
        open_history_screen(app, epoch_sec);
        return true;
    case UI_HIT_HIST_TAB_LIST:
        app->history_view = HIST_VIEW_LIST;
        app->hist_modal = HIST_MODAL_NONE;
        return true;
    case UI_HIT_HIST_TAB_MONTH:
        if (w->screen == SCREEN_SETUP) app->home_github_mode = false;
        else app->history_view = HIST_VIEW_MONTH;
        app->hist_modal = HIST_MODAL_NONE;
        return true;
    case UI_HIT_HIST_TAB_GITHUB:
        if (w->screen == SCREEN_SETUP) app->home_github_mode = true;
        else app->history_view = HIST_VIEW_GITHUB;
        app->hist_modal = HIST_MODAL_NONE;
        return true;
    case UI_HIT_ACT_PREV_MONTH:
        activity_step_month(&app->activity_year, &app->activity_month, -1);
        app->selected_date = (ActivityDate){app->activity_year, app->activity_month, 1};
        return true;
    case UI_HIT_ACT_NEXT_MONTH:
        activity_step_month(&app->activity_year, &app->activity_month, 1);
        app->selected_date = (ActivityDate){app->activity_year, app->activity_month, 1};
        return true;
    case UI_HIT_ACT_TODAY_MONTH: {
        ActivityDate today = activity_date_from_epoch(epoch_sec);
        app->activity_year = today.year;
        app->activity_month = today.month;
        app->selected_date = today;
        return true;
    }
    case UI_HIT_ACT_METRIC_TIME:
        app->activity_metric = ACT_METRIC_TIME;
        return true;
    case UI_HIT_ACT_METRIC_KCAL:
        app->activity_metric = ACT_METRIC_KCAL;
        return true;
    case UI_HIT_ACT_CELL: {
        ActivityDate gs = activity_grid_start(app->activity_year, app->activity_month);
        ActivityDate tapped = activity_date_add_days(gs, (int32_t)arg);
        open_day_detail_modal(app, tapped);
        return true;
    }
    case UI_HIT_ACT_LOG_ENTRY:
        open_manual_entry_modal(app, app->selected_date, 0u, epoch_sec);
        return true;
    case UI_HIT_ACT_DAY_DETAILS:
        open_day_detail_modal(app, app->selected_date);
        return true;
    case UI_HIT_ACT_GOALS:
        open_goals_modal(app);
        return true;
    case UI_HIT_ACT_TOGGLE_GRID:
        if (w->screen == SCREEN_SETUP) app->home_github_mode = !app->home_github_mode;
        else app->history_view = (app->history_view == HIST_VIEW_GITHUB) ? HIST_VIEW_MONTH : HIST_VIEW_GITHUB;
        return true;
    case UI_HIT_DAY_ADD:
        open_manual_entry_modal(app, app->selected_date, 0u, epoch_sec);
        return true;
    case UI_HIT_DAY_QUICK_LOG:
        quick_log_selected_day(app, now_ms, epoch_sec);
        return true;
    case UI_HIT_DAY_EDIT:
        open_manual_entry_modal(app, app->selected_date, arg, epoch_sec);
        return true;
    case UI_HIT_DAY_DELETE:
        if (activity_delete_entry(&app->activity, arg)) {
            if (app_save_activity(app, now_ms)) app_set_toast(app, now_ms, "Deleted entry");
            return true;
        }
        return false;
    case UI_HIT_DAY_CLOSE:
        app->hist_modal = HIST_MODAL_NONE;
        return true;
    case UI_HIT_MANUAL_MINUS:
        adjust_manual_field(app, arg, -1, epoch_sec);
        return true;
    case UI_HIT_MANUAL_PLUS:
        adjust_manual_field(app, arg, 1, epoch_sec);
        return true;
    case UI_HIT_MANUAL_DUR_30:
        app->draft_duration_min = 30; app->modal_error[0] = '\0'; return true;
    case UI_HIT_MANUAL_DUR_45:
        app->draft_duration_min = 45; app->modal_error[0] = '\0'; return true;
    case UI_HIT_MANUAL_DUR_60:
        app->draft_duration_min = 60; app->modal_error[0] = '\0'; return true;
    case UI_HIT_MANUAL_KCAL_150:
        app->draft_kcal = 150; app->modal_error[0] = '\0'; return true;
    case UI_HIT_MANUAL_KCAL_300:
        app->draft_kcal = 300; app->modal_error[0] = '\0'; return true;
    case UI_HIT_MANUAL_KCAL_450:
        app->draft_kcal = 450; app->modal_error[0] = '\0'; return true;
    case UI_HIT_MANUAL_SAVE:
        (void)save_manual_entry(app, now_ms, epoch_sec);
        return true;
    case UI_HIT_MANUAL_CANCEL:
        app->modal_error[0] = '\0';
        app->hist_modal = app->modal_return;
        return true;
    case UI_HIT_GOALS_MINUS:
        adjust_goals_field(app, arg, -1);
        return true;
    case UI_HIT_GOALS_PLUS:
        adjust_goals_field(app, arg, 1);
        return true;
    case UI_HIT_GOALS_SAVE:
        s->daily_time_goal_min = app->draft_time_goal_min;
        s->daily_kcal_goal = app->draft_kcal_goal;
        workout_settings_clamp(s);
        app->settings_dirty = true;
        app_flush_settings(app, now_ms);
        app->hist_modal = HIST_MODAL_NONE;
        app_set_toast(app, now_ms, "Saved daily goals");
        return true;
    case UI_HIT_GOALS_CANCEL:
        app->hist_modal = HIST_MODAL_NONE;
        return true;
    case UI_HIT_EVENTS_UNDO:
        if (!app->can_restore_events || w->screen != SCREEN_EVENTS) return false;
        w->event_pool = app->previous_events;
        app->can_restore_events = false;
        app->event_cursor = app->events_scroll = 0;
        if (app_save_events(app,now_ms)) app_set_toast(app,now_ms,"Quest list restored");
        return true;
    case UI_HIT_EVENTS_RELOAD:
        app->can_restore_events = false;
        if (storage_events_load(&w->event_pool, &app->events_io)) {
            app_set_toast(app, now_ms, "Reloaded events.txt");
        } else {
            app_set_toast(app, now_ms, "Using default events");
        }
        app->event_cursor = app->events_scroll = 0;
        return true;
    case UI_HIT_EVENTS_RESET:
        app->previous_events = w->event_pool;
        app->can_restore_events = true;
        workout_events_defaults(&w->event_pool);
        app->event_cursor = app->events_scroll = 0;
        if (app_save_events(app, now_ms))
            app_set_toast(app, now_ms, "Reset to 8 default events");
        return true;
    case UI_HIT_EVENTS_ADD: {
        if (w->event_pool.count >= WORKOUT_MAX_EVENTS) {
            app_set_toast(app, now_ms, "Event list full (max 32)");
            return true;
        }
        char text[WORKOUT_EVENT_TEXT_MAX];
        if (prompt_event_keyboard("Add Side-Quest", "", text, sizeof(text))) {
            snprintf(w->event_pool.items[w->event_pool.count], sizeof(w->event_pool.items[0]), "%s", text);
            w->event_pool.count++;
            app->event_cursor = w->event_pool.count - 1u;
            app->can_restore_events = false;
            if (w->event_pool.count > UI_LIST_ROWS)
                app->events_scroll = (unsigned)(w->event_pool.count - UI_LIST_ROWS);
            if (app_save_events(app, now_ms))
                app_set_toast(app, now_ms, "Added side-quest");
            return true;
        }
        return false;
    }
    case UI_HIT_EVENTS_EDIT: {
        if (arg >= w->event_pool.count) return false;
        char text[WORKOUT_EVENT_TEXT_MAX];
        app->event_cursor = arg;
        if (prompt_event_keyboard("Edit Side-Quest", w->event_pool.items[arg], text, sizeof(text))) {
            app->can_restore_events = false;
            snprintf(w->event_pool.items[arg], sizeof(w->event_pool.items[0]), "%s", text);
            if (app_save_events(app, now_ms))
                app_set_toast(app, now_ms, "Updated side-quest");
            return true;
        }
        return false;
    }
    case UI_HIT_EVENTS_DELETE: {
        if (w->event_pool.count <= 1u || arg >= w->event_pool.count) return false;
        app->previous_events = w->event_pool;
        app->can_restore_events = true;
        for (unsigned i = arg + 1u; i < w->event_pool.count; i++) {
            memcpy(w->event_pool.items[i - 1u], w->event_pool.items[i], sizeof(w->event_pool.items[0]));
        }
        w->event_pool.count--;
        app->event_cursor = arg < w->event_pool.count ? arg : w->event_pool.count - 1u;
        if (app->events_scroll > 0u && app->events_scroll + UI_LIST_ROWS > w->event_pool.count)
            app->events_scroll = w->event_pool.count > UI_LIST_ROWS ? (unsigned)(w->event_pool.count - UI_LIST_ROWS) : 0u;
        if (app_save_events(app, now_ms))
            app_set_toast(app, now_ms, "Deleted side-quest");
        return true;
    }
    case UI_HIT_SUBVIEW_BACK:
        if (w->screen == SCREEN_HEARTBEAT) {
            clear_camera(&app->camera);
            app_persist_profile(app, now_ms);
        }
        app->hist_modal = HIST_MODAL_NONE;
        w->clear_history_pending = false;
        w->screen = SCREEN_SETUP;
        return true;
    case UI_HIT_HISTORY_CLEAR:
        if (workout_request_clear_history(w, now_ms)) app->history_scroll = 0;
        return true;
    case UI_HIT_TRACKER_PAUSE:
        workout_toggle_pause(w, now_ms);
        return true;
    case UI_HIT_TRACKER_SKIP: {
        const WorkoutPhase *prev = workout_current_phase(w);
        const char *label = prev ? workout_phase_label(prev->type) : "phase";
        if (!workout_request_skip(w, now_ms, epoch_sec)) {
            if (app->camera.running)
                app_set_toast(app, now_ms, "Checking pulse - press R again to skip phase");
            return true;
        }
        if (w->can_undo_skip) {
            char msg[96];
            snprintf(msg, sizeof(msg), "Skipped %s - press - to undo", label);
            app_set_toast(app, now_ms, msg);
        }
        return true;
    }
    case UI_HIT_TRACKER_UNDO_SKIP:
        if (workout_undo_skip(w, now_ms)) {
            app_set_toast(app, now_ms, "Restored skipped phase");
            return true;
        }
        return false;
    case UI_HIT_TRACKER_EVENT:
        if (workout_can_manual_trigger_event(w)) {
            workout_open_event(w, now_ms);
            return true;
        }
        return false;
    case UI_HIT_TRACKER_MUTE:
        s->sound_enabled = !s->sound_enabled;
        if (s->sound_enabled) sound_play(WORKOUT_CUE_SOFT_TICK, now_ms);
        app_mark_settings_dirty(app, now_ms);
        return true;
    case UI_HIT_TRACKER_END:
        (void)workout_request_end(w, now_ms, epoch_sec);
        return true;
    case UI_HIT_TRACKER_SCREEN_OFF:
        app->screen_off = true;
        return true;
    case UI_HIT_QUEST_TIMER_TOGGLE:
        workout_quest_timer_toggle(w, now_ms);
        return true;
    case UI_HIT_QUEST_TIMER_RESET:
        workout_quest_timer_reset(w);
        return true;
    case UI_HIT_QUEST_PRESET_30:
        workout_quest_timer_set_secs(w, 30u, false);
        return true;
    case UI_HIT_QUEST_PRESET_45:
        workout_quest_timer_set_secs(w, 45u, false);
        return true;
    case UI_HIT_QUEST_PRESET_60:
        workout_quest_timer_set_secs(w, 60u, false);
        return true;
    case UI_HIT_QUEST_DONE:
        workout_close_event(w, true, now_ms);
        return true;
    case UI_HIT_QUEST_REROLL:
        workout_reroll_event(w, now_ms);
        return true;
    case UI_HIT_QUEST_SKIP:
        workout_close_event(w, false, now_ms);
        return true;
    case UI_HIT_SUMMARY_NEW_RIDE:
        workout_return_to_setup(w);
        return true;
    default:
        return false;
    }
}

#include "fitness_app.inc"

static bool app_handle_pad_input(App *app, u64 down, uint64_t now_ms, uint64_t epoch_sec) {
    WorkoutState *w = &app->workout;
    if (down == 0) return false;
    if (app->screen_off) {
        app->screen_off = false;
        return true;
    }
    if(fitness_input(app,down,now_ms,epoch_sec)) return true;
    if ((w->screen == SCREEN_SETUP || w->screen == SCREEN_HISTORY) && app->hist_modal != HIST_MODAL_NONE) {
        if (app->hist_modal == HIST_MODAL_DAY_DETAIL) {
            if (down & HidNpadButton_B) return app_handle_touch_hit(app, UI_HIT_DAY_CLOSE, 0, now_ms, epoch_sec);
            if (down & HidNpadButton_A) return app_handle_touch_hit(app, UI_HIT_DAY_ADD, 0, now_ms, epoch_sec);
            if (down & HidNpadButton_Y) return app_handle_touch_hit(app, UI_HIT_DAY_QUICK_LOG, 0, now_ms, epoch_sec);
            if (down & HidNpadButton_AnyUp) {
                if (app->day_detail_scroll > 0u) { app->day_detail_scroll--; return true; }
                return false;
            }
            if (down & HidNpadButton_AnyDown) {
                app->day_detail_scroll++;
                return true;
            }
            return false;
        }
        if (app->hist_modal == HIST_MODAL_MANUAL_ENTRY) {
            if (down & HidNpadButton_B) return app_handle_touch_hit(app, UI_HIT_MANUAL_CANCEL, 0, now_ms, epoch_sec);
            if (down & HidNpadButton_A) return app_handle_touch_hit(app, UI_HIT_MANUAL_SAVE, 0, now_ms, epoch_sec);
            if (down & (HidNpadButton_AnyUp | HidNpadButton_AnyDown)) {
                app->repeat_dir = 0;
                app->repeat_count = 0;
                int dir = (down & HidNpadButton_AnyDown) ? 1 : -1;
                app->modal_focus = (unsigned)(((int)app->modal_focus + dir + MANUAL_ROWS) % MANUAL_ROWS);
                return true;
            }
            if (down & (HidNpadButton_AnyLeft | HidNpadButton_AnyRight)) {
                int dir = (down & HidNpadButton_AnyRight) ? 1 : -1;
                adjust_manual_field(app, app->modal_focus, dir, epoch_sec);
                if (app->modal_focus != MANUAL_ROW_MODE) {
                    app->repeat_dir = dir;
                    app->repeat_count = 0;
                    app->repeat_at_ms = now_ms + REPEAT_DELAY_MS;
                }
                return true;
            }
            return false;
        }
        if (app->hist_modal == HIST_MODAL_GOALS) {
            if (down & HidNpadButton_B) return app_handle_touch_hit(app, UI_HIT_GOALS_CANCEL, 0, now_ms, epoch_sec);
            if (down & HidNpadButton_A) return app_handle_touch_hit(app, UI_HIT_GOALS_SAVE, 0, now_ms, epoch_sec);
            if (down & (HidNpadButton_AnyUp | HidNpadButton_AnyDown)) {
                app->repeat_dir = 0;
                app->repeat_count = 0;
                app->modal_focus = (app->modal_focus + 1u) % GOALS_ROWS;
                return true;
            }
            if (down & (HidNpadButton_AnyLeft | HidNpadButton_AnyRight)) {
                int dir = (down & HidNpadButton_AnyRight) ? 1 : -1;
                adjust_goals_field(app, app->modal_focus, dir);
                app->repeat_dir = dir;
                app->repeat_count = 0;
                app->repeat_at_ms = now_ms + REPEAT_DELAY_MS;
                return true;
            }
            return false;
        }
    }
    if (w->screen == SCREEN_SETUP) {
        if (down & HidNpadButton_X) return app_handle_touch_hit(app, UI_HIT_ACT_TOGGLE_GRID, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_Y) {
            app->activity_metric = (app->activity_metric == ACT_METRIC_TIME) ? ACT_METRIC_KCAL : ACT_METRIC_TIME;
            return true;
        }
        if (down & HidNpadButton_ZL) return app_handle_touch_hit(app, UI_HIT_ACT_LOG_ENTRY, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_AnyUp) {
            app->setup_focus = step_setup_focus(w, app->setup_focus, -1);
            return true;
        }
        if (down & HidNpadButton_AnyDown) {
            app->setup_focus = step_setup_focus(w, app->setup_focus, 1);
            return true;
        }
        if (down & HidNpadButton_ZR) {
            start_ride_action(app, now_ms);
            return true;
        }
        if (down & (HidNpadButton_AnyLeft | HidNpadButton_AnyRight)) {
            int dir = (down & HidNpadButton_AnyRight) ? 1 : -1;
            bool ch = handle_setup_adjust(app, dir, now_ms);
            if (app->setup_focus >= SETUP_FOCUS_MAIN_MIN && app->setup_focus <= SETUP_FOCUS_COOLDOWN) {
                app->repeat_dir = dir;
                app->repeat_count = 0;
                app->repeat_at_ms = now_ms + REPEAT_DELAY_MS;
            }
            return ch;
        }
        if (down & HidNpadButton_A) {
            if (app->setup_focus == SETUP_FOCUS_START) { start_ride_action(app, now_ms); return true; }
            if (app->setup_focus == SETUP_FOCUS_EVENTS_VIEW) { app->event_cursor = app->events_scroll = 0; w->screen = SCREEN_EVENTS; return true; }
            if (app->setup_focus == SETUP_FOCUS_HEARTBEAT) { open_heartbeat(app); return true; }
            if (app->setup_focus == SETUP_FOCUS_HISTORY_VIEW) {
                open_history_screen(app, epoch_sec);
                return true;
            }
            if (app->setup_focus == SETUP_FOCUS_ACTIVITY_GRID) {
                open_day_detail_modal(app, app->selected_date);
                return true;
            }
            if (app->setup_focus == SETUP_FOCUS_SOUND)
                return app_handle_touch_hit(app, UI_HIT_TOGGLE_SOUND, 0, now_ms, epoch_sec);
            return handle_setup_adjust(app, 1, now_ms);
        }
        return false;
    }
    if (w->screen == SCREEN_HEARTBEAT) {
        if (down & HidNpadButton_B) return app_handle_touch_hit(app, UI_HIT_SUBVIEW_BACK, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_A) return app_handle_touch_hit(app, UI_HIT_TEST_PULSE, 0, now_ms, epoch_sec);
        if ((down & HidNpadButton_X) && app->camera.running)
            return app_handle_touch_hit(app, UI_HIT_STOP_PULSE, 0, now_ms, epoch_sec);
        unsigned row = app->profile_focus;
        if (down & (HidNpadButton_AnyUp | HidNpadButton_AnyDown)) {
            app->repeat_dir = 0;
            app->repeat_count = 0;
            app->profile_focus = (row + ((down & HidNpadButton_AnyUp) ? PROFILE_ROWS - 1 : 1)) % PROFILE_ROWS;
            return true;
        }
        if (down & (HidNpadButton_AnyLeft | HidNpadButton_AnyRight)) {
            int dir = (down & HidNpadButton_AnyRight) ? 1 : -1;
            adjust_profile(app, row, dir);
            if (row >= PROFILE_AGE) {
                app->repeat_dir = dir;
                app->repeat_count = 0;
                app->repeat_at_ms = now_ms + REPEAT_DELAY_MS;
            }
            return true;
        }
        return false;
    }
    if (w->screen == SCREEN_EVENTS) {
        if (down & HidNpadButton_B) { w->screen = SCREEN_SETUP; return true; }
        if (down & HidNpadButton_A) return app_handle_touch_hit(app, UI_HIT_EVENTS_ADD, 0, now_ms, epoch_sec);
        if (down & (HidNpadButton_ZL|HidNpadButton_AnyLeft)) return app_handle_touch_hit(app, UI_HIT_EVENTS_UNDO, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_ZR) return app_handle_touch_hit(app, UI_HIT_EVENTS_EDIT, app->event_cursor, now_ms, epoch_sec);
        if (down & HidNpadButton_Minus) return app_handle_touch_hit(app, UI_HIT_EVENTS_DELETE, app->event_cursor, now_ms, epoch_sec);
        if (down & HidNpadButton_Y) return app_handle_touch_hit(app, UI_HIT_EVENTS_RELOAD, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_X) return app_handle_touch_hit(app, UI_HIT_EVENTS_RESET, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_L) return scroll_list_by(app, -(int)UI_LIST_ROWS);
        if (down & HidNpadButton_R) return scroll_list_by(app, (int)UI_LIST_ROWS);
        if (down & (HidNpadButton_AnyUp | HidNpadButton_AnyDown)) {
            int dir = (down & HidNpadButton_AnyDown) ? 1 : -1;
            app->scroll_repeat_dir = dir;
            app->scroll_repeat_at_ms = now_ms + REPEAT_DELAY_MS;
            return scroll_list_by(app, dir);
        }
        return false;
    }
    if (w->screen == SCREEN_HISTORY) {
        if (down & HidNpadButton_B) {
            w->clear_history_pending = false;
            w->screen = SCREEN_SETUP;
            return true;
        }
        if (down & HidNpadButton_ZL) return app_handle_touch_hit(app, UI_HIT_ACT_LOG_ENTRY, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_ZR) return app_handle_touch_hit(app, UI_HIT_ACT_GOALS, 0, now_ms, epoch_sec);
        if (app->history_view == HIST_VIEW_LIST) {
            if (down & HidNpadButton_X) return app_handle_touch_hit(app, UI_HIT_HIST_TAB_MONTH, 0, now_ms, epoch_sec);
            if (down & HidNpadButton_Y) return app_handle_touch_hit(app, UI_HIT_HISTORY_CLEAR, 0, now_ms, epoch_sec);
            if (down & HidNpadButton_L) return scroll_list_by(app, -(int)UI_LIST_ROWS);
            if (down & HidNpadButton_R) return scroll_list_by(app, (int)UI_LIST_ROWS);
            if (down & (HidNpadButton_AnyUp | HidNpadButton_AnyDown)) {
                int dir = (down & HidNpadButton_AnyDown) ? 1 : -1;
                app->scroll_repeat_dir = dir;
                app->scroll_repeat_at_ms = now_ms + REPEAT_DELAY_MS;
                return scroll_list_by(app, dir);
            }
            return false;
        }
        // Month / GitHub grid controls
        if (down & HidNpadButton_A) return app_handle_touch_hit(app, UI_HIT_ACT_DAY_DETAILS, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_X) return app_handle_touch_hit(app, UI_HIT_ACT_TOGGLE_GRID, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_Y) {
            app->activity_metric = (app->activity_metric == ACT_METRIC_TIME) ? ACT_METRIC_KCAL : ACT_METRIC_TIME;
            return true;
        }
        if (down & HidNpadButton_Minus) return app_handle_touch_hit(app, UI_HIT_HIST_TAB_LIST, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_L) return app_handle_touch_hit(app, UI_HIT_ACT_PREV_MONTH, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_R) return app_handle_touch_hit(app, UI_HIT_ACT_NEXT_MONTH, 0, now_ms, epoch_sec);
        int32_t d_step = 0;
        if (app->history_view == HIST_VIEW_MONTH) {
            if (down & HidNpadButton_AnyLeft) d_step = -1;
            else if (down & HidNpadButton_AnyRight) d_step = 1;
            else if (down & HidNpadButton_AnyUp) d_step = -7;
            else if (down & HidNpadButton_AnyDown) d_step = 7;
        } else {
            if (down & HidNpadButton_AnyLeft) d_step = -7;
            else if (down & HidNpadButton_AnyRight) d_step = 7;
            else if (down & HidNpadButton_AnyUp) d_step = -1;
            else if (down & HidNpadButton_AnyDown) d_step = 1;
        }
        if (d_step != 0) {
            move_selected_day(app, d_step);
            return true;
        }
        return false;
    }
    if (w->screen == SCREEN_TRACKER) {
        if (w->is_event_active) {
            if (down & HidNpadButton_A) { workout_close_event(w, true, now_ms); return true; }
            if (down & HidNpadButton_B) { workout_close_event(w, false, now_ms); return true; }
            if (down & HidNpadButton_R) { workout_reroll_event(w, now_ms); return true; }
            if (down & HidNpadButton_Y) { workout_quest_timer_toggle(w, now_ms); return true; }
            if (down & HidNpadButton_X) { workout_quest_timer_reset(w); return true; }
            if (down & HidNpadButton_AnyLeft) { cycle_quest_preset(w, -1); return true; }
            if (down & HidNpadButton_AnyRight) { cycle_quest_preset(w, 1); return true; }
            return false;
        }
        if (down & HidNpadButton_ZL) return app_handle_touch_hit(app, UI_HIT_RIDE_PULSE, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_A) { workout_toggle_pause(w, now_ms); return true; }
        if (down & HidNpadButton_R) return app_handle_touch_hit(app, UI_HIT_TRACKER_SKIP, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_Minus) return app_handle_touch_hit(app, UI_HIT_TRACKER_UNDO_SKIP, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_Y) {
            if (workout_can_manual_trigger_event(w)) { workout_open_event(w, now_ms); return true; }
            return false;
        }
        if (down & HidNpadButton_L) {
            w->settings.sound_enabled = !w->settings.sound_enabled;
            if (w->settings.sound_enabled) sound_play(WORKOUT_CUE_SOFT_TICK, now_ms);
            app_mark_settings_dirty(app, now_ms);
            return true;
        }
        if (down & HidNpadButton_X) { app->screen_off = true; return true; }
        if (down & HidNpadButton_B) { (void)workout_request_end(w, now_ms, epoch_sec); return true; }
        return false;
    }
    if (w->screen == SCREEN_SUMMARY) {
        if (down & (HidNpadButton_A | HidNpadButton_B)) { workout_return_to_setup(w); return true; }
        if (down & HidNpadButton_L) return scroll_list_by(app, -(int)UI_SUMMARY_ROWS);
        if (down & HidNpadButton_R) return scroll_list_by(app, (int)UI_SUMMARY_ROWS);
        if (down & (HidNpadButton_AnyUp | HidNpadButton_AnyDown)) {
            int dir = (down & HidNpadButton_AnyDown) ? 1 : -1;
            app->scroll_repeat_dir = dir;
            app->scroll_repeat_at_ms = now_ms + REPEAT_DELAY_MS;
            return scroll_list_by(app, dir);
        }
    }
    return false;
}

static void drag_list(App *app, int y) {
    const WorkoutState *w = &app->workout;
    ListDrag *drag = &app->drag;
    if (!drag->stride || drag->screen != w->screen) return;
    unsigned *scroll;
    int limit;
    if (w->screen == SCREEN_EVENTS) {
        scroll = &app->events_scroll;
        limit = (int)w->event_pool.count - UI_LIST_ROWS;
    } else if (w->screen == SCREEN_HISTORY) {
        scroll = &app->history_scroll;
        limit = (int)w->history.count - UI_LIST_ROWS;
    } else if (w->screen == SCREEN_SUMMARY) {
        scroll = &app->summary_scroll;
        limit = (int)w->completed_event_count - UI_SUMMARY_ROWS;
    } else return;
    int delta = drag->y - y;
    int bias = delta < 0 ? -drag->stride / 2 : drag->stride / 2;
    int row = (int)drag->first + (delta + bias) / drag->stride;
    *scroll = limit <= 0 || row <= 0 ? 0 : (unsigned)(row > limit ? limit : row);
    if (w->screen == SCREEN_EVENTS) app->event_cursor = *scroll;
}

static void app_poll_repeats(App *app, const PadState *pad, uint64_t now_ms, uint64_t epoch_sec, bool focused) {
    WorkoutState *w = &app->workout;
    if (app->repeat_dir != 0) {
        bool profile = w->screen == SCREEN_HEARTBEAT && app->profile_focus >= PROFILE_AGE;
        bool setup = w->screen == SCREEN_SETUP && app->setup_focus >= SETUP_FOCUS_MAIN_MIN &&
                     app->setup_focus <= SETUP_FOCUS_COOLDOWN;
        bool modal_screen = w->screen == SCREEN_SETUP || w->screen == SCREEN_HISTORY;
        bool manual = modal_screen && app->hist_modal == HIST_MODAL_MANUAL_ENTRY &&
                      app->modal_focus != MANUAL_ROW_MODE;
        bool goals = modal_screen && app->hist_modal == HIST_MODAL_GOALS;
        u64 held = (focused && !app->screen_off && (profile || setup || manual || goals)) ? padGetButtons(pad) : 0;
        bool still = (app->repeat_dir > 0 && (held & HidNpadButton_AnyRight)) ||
                     (app->repeat_dir < 0 && (held & HidNpadButton_AnyLeft));
        if (!still) {
            app->repeat_dir = 0;
            app->repeat_count = 0;
        } else if (now_ms >= app->repeat_at_ms) {
            app->repeat_count++;
            if (profile) {
                int step = app->repeat_dir * (app->repeat_count >= REPEAT_ACCEL_TICKS ? 5 : 1);
                adjust_profile(app, app->profile_focus, step);
            } else if (manual) {
                int mult = (app->modal_focus == MANUAL_ROW_DATE) ? 1 : (app->repeat_count >= REPEAT_ACCEL_TICKS ? 5 : 1);
                adjust_manual_field(app, app->modal_focus, app->repeat_dir * mult, epoch_sec);
            } else if (goals) {
                int mult = app->repeat_count >= REPEAT_ACCEL_TICKS ? 2 : 1;
                adjust_goals_field(app, app->modal_focus, app->repeat_dir * mult);
            } else {
                int step = stepper_accel_delta(app->setup_focus - SETUP_FOCUS_MAIN_MIN,
                                               app->repeat_dir, app->repeat_count);
                (void)handle_setup_adjust(app, step, now_ms);
            }
            app->repeat_at_ms = now_ms + REPEAT_RATE_MS;
        }
    }
    if (app->scroll_repeat_dir != 0) {
        bool in_list = w->screen == SCREEN_EVENTS ||
                       (w->screen == SCREEN_HISTORY && app->history_view == HIST_VIEW_LIST && app->hist_modal == HIST_MODAL_NONE) ||
                       w->screen == SCREEN_SUMMARY;
        u64 held = (focused && !app->screen_off && in_list) ? padGetButtons(pad) : 0;
        bool still = (app->scroll_repeat_dir > 0 && (held & HidNpadButton_AnyDown)) ||
                     (app->scroll_repeat_dir < 0 && (held & HidNpadButton_AnyUp));
        if (!still) {
            app->scroll_repeat_dir = 0;
        } else if (now_ms >= app->scroll_repeat_at_ms) {
            (void)scroll_list_by(app, app->scroll_repeat_dir);
            app->scroll_repeat_at_ms = now_ms + REPEAT_RATE_MS;
        }
    }
}

static void app_poll_touch(App *app, uint64_t now_ms, uint64_t epoch_sec, bool focused) {
    if (!focused) {
        app->touch_down = false;
        app->touch_hold_hit = UI_HIT_NONE;
        return;
    }
    HidTouchScreenState tst = {0};
    bool has_touch = (hidGetTouchScreenStates(&tst, 1) > 0 && tst.count > 0);
    WorkoutState *w = &app->workout;
    if (has_touch && !app->touch_down) {
        app->touch_down = true;
        app->touch_hold_hit = UI_HIT_NONE;
        app->drag.stride = 0;
        if (app->screen_off) {
            app->screen_off = false;
            return;
        }
        int tx = tst.touches[0].x < (u32)UI_WIDTH ? (int)tst.touches[0].x : UI_WIDTH - 1;
        int ty = tst.touches[0].y < (u32)UI_HEIGHT ? (int)tst.touches[0].y : UI_HEIGHT - 1;
        if(fitness_touch(app,tx,ty,now_ms,epoch_sec)) return;
        UiViewModel hit_vm = make_view_model(app, now_ms, epoch_sec);
        unsigned arg = 0;
        UiHit hit = ui_hit_test(&hit_vm, tx, ty, &arg);
        if (hit != UI_HIT_NONE) {
            (void)app_handle_touch_hit(app, hit, arg, now_ms, epoch_sec);
            bool repeatable = hit == UI_HIT_STEP_MINUS || hit == UI_HIT_STEP_PLUS ||
                              ((hit == UI_HIT_PROFILE_MINUS || hit == UI_HIT_PROFILE_PLUS) && arg >= PROFILE_AGE) ||
                              ((hit == UI_HIT_MANUAL_MINUS || hit == UI_HIT_MANUAL_PLUS) && arg != MANUAL_ROW_MODE) ||
                              hit == UI_HIT_GOALS_MINUS || hit == UI_HIT_GOALS_PLUS;
            if (repeatable) {
                app->touch_hold_hit = hit;
                app->touch_hold_arg = arg;
                app->touch_repeat_count = 0;
                app->touch_repeat_at_ms = now_ms + REPEAT_DELAY_MS;
            }
        } else {
            bool can_drag = w->screen != SCREEN_HISTORY ||
                            (app->history_view == HIST_VIEW_LIST && app->hist_modal == HIST_MODAL_NONE);
            if (can_drag) {
                app->drag.screen = w->screen;
                app->drag.first = w->screen == SCREEN_EVENTS ? app->events_scroll :
                                  w->screen == SCREEN_HISTORY ? app->history_scroll : app->summary_scroll;
                app->drag.y = ty;
                app->drag.stride = ui_list_stride(w, tx, ty);
            }
        }
    } else if (has_touch && !app->screen_off && tst.touches[0].y < UI_HEIGHT) {
        if (app->touch_hold_hit != UI_HIT_NONE) {
            int tx = tst.touches[0].x < (u32)UI_WIDTH ? (int)tst.touches[0].x : UI_WIDTH - 1;
            int ty = (int)tst.touches[0].y;
            UiViewModel hit_vm = make_view_model(app, now_ms, epoch_sec);
            unsigned cur_arg = 0;
            UiHit cur_hit = ui_hit_test(&hit_vm, tx, ty, &cur_arg);
            if (cur_hit != app->touch_hold_hit || cur_arg != app->touch_hold_arg) {
                app->touch_hold_hit = UI_HIT_NONE;
            } else if (now_ms >= app->touch_repeat_at_ms) {
                app->touch_repeat_count++;
                int dir = (app->touch_hold_hit == UI_HIT_STEP_PLUS || app->touch_hold_hit == UI_HIT_PROFILE_PLUS ||
                           app->touch_hold_hit == UI_HIT_MANUAL_PLUS || app->touch_hold_hit == UI_HIT_GOALS_PLUS) ? 1 : -1;
                if (app->touch_hold_hit == UI_HIT_STEP_MINUS || app->touch_hold_hit == UI_HIT_STEP_PLUS) {
                    int delta = stepper_accel_delta(app->touch_hold_arg, dir, app->touch_repeat_count);
                    if (adjust_stepper_row(&w->settings, app->touch_hold_arg, delta))
                        app_mark_settings_dirty(app, now_ms);
                } else if (app->touch_hold_hit == UI_HIT_MANUAL_MINUS || app->touch_hold_hit == UI_HIT_MANUAL_PLUS) {
                    int mult = (app->touch_hold_arg == MANUAL_ROW_DATE) ? 1 : (app->touch_repeat_count >= REPEAT_ACCEL_TICKS ? 5 : 1);
                    adjust_manual_field(app, app->touch_hold_arg, dir * mult, epoch_sec);
                } else if (app->touch_hold_hit == UI_HIT_GOALS_MINUS || app->touch_hold_hit == UI_HIT_GOALS_PLUS) {
                    int mult = app->touch_repeat_count >= REPEAT_ACCEL_TICKS ? 2 : 1;
                    adjust_goals_field(app, app->touch_hold_arg, dir * mult);
                } else {
                    int delta = dir * (app->touch_repeat_count >= REPEAT_ACCEL_TICKS ? 5 : 1);
                    adjust_profile(app, app->touch_hold_arg, delta);
                }
                app->touch_repeat_at_ms = now_ms + REPEAT_RATE_MS;
            }
        } else {
            drag_list(app, (int)tst.touches[0].y);
        }
    } else if (!has_touch) {
        app->touch_down = false;
        app->touch_hold_hit = UI_HIT_NONE;
    }
}

int app_run(void) {
    App *app = (App *)calloc(1, sizeof(*app));
    if (!app) return 0;

    // Expose additional Joy-Cons to IR discovery. The default pad still
    // receives menu input from player one and handheld mode only.
    padConfigureInput(8, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);
    hidInitializeTouchScreen();

    if (R_FAILED(ui_init(&app->ui))) {
        free(app);
        return 0;
    }
    app->screen.lbl_ready = R_SUCCEEDED(lblInitialize());
    app->psm_ready = R_SUCCEEDED(psmInitialize());
    app->sound_ready = sound_init();
    app->haptics_ready = haptics_init();

    uint32_t seed = 0;
    randomGet(&seed, sizeof(seed));
    workout_init(&app->workout, seed);

    activity_log_init(&app->activity);
    app->settings_io = sd_io_make(&app->settings_ctx, "settings.ini");
    app->events_io = sd_io_make(&app->events_ctx, "events.txt");
    app->history_io = sd_io_make(&app->history_ctx, "history.csv");
    app->activity_io = sd_io_make(&app->activity_ctx, "activity.csv");

    (void)storage_settings_load(&app->workout.settings, &app->settings_io);
    sound_set_volume(app->workout.settings.sound_volume);
    (void)storage_events_load(&app->workout.event_pool, &app->events_io);
    bool loaded_history=storage_history_load(&app->workout.history, &app->history_io);
    (void)storage_activity_load(&app->activity, &app->activity_io);
    {
        ActivityDate init_day = activity_date_from_epoch(current_epoch_sec());
        app->activity_year = init_day.year;
        app->activity_month = init_day.month;
        app->selected_date = init_day;
    }

    app->setup_focus = SETUP_FOCUS_START;
    app->book_io=sd_io_make(&app->book_ctx,"fitness.bin");
    app->resume_io=sd_io_make(&app->resume_ctx,"resume.bin");
    Fitness *f=&app->fit;
    f->today=f->day=activity_date_to_days(app->selected_date);
    f->month=app->selected_date.month;
    f->year=app->selected_date.year;
    f->range=1;
    f->locked=!fit_load(&f->book,&app->book_io);
    unsigned watermark=f->book.imported;
    // Never interpret a missing or older CSV as an explicit Clear History.
    if(watermark && (!loaded_history || app->workout.history.lifetime.total_rides<watermark)) {
        app->workout.history.lifetime.total_rides=watermark;
        app_set_toast(app,milliseconds(),"Incomplete ride history. Daily archive preserved.");
    }
    fit_sync(&f->book,&app->workout.history);
    if(f->locked) app_set_toast(app,milliseconds(),"Invalid journal. Check fitness.bin and its backup.");
    else if(watermark!=f->book.imported) journal_write(app,milliseconds());
    if(fit_read_checkpoint(&f->saved,&app->workout,&app->resume_io)) f->modal=RESUME_RIDE;
    app->was_focused = true;

    while (appletMainLoop()) {
        uint64_t now_ms = milliseconds();
        uint64_t epoch_sec = current_epoch_sec();
        padUpdate(&pad);
        bool focused = (appletGetFocusState() == AppletFocusState_InFocus);

        if (app->was_focused && !focused) {
            f->next_save=0;
            app->screen_off = false;
            app->exit_confirm_pending = false;
            if (app->workout.is_running) {
                if (!app->workout.is_paused && !app->workout.is_event_active) {
                    workout_toggle_pause(&app->workout, now_ms);
                    app_set_toast(app, now_ms, "Ride paused while away - press A to resume");
                }
                if (app->workout.is_event_active && app->workout.quest_timer.is_running) {
                    app->workout.quest_timer.is_running = false;
                }
            }
        } else if (!app->was_focused && focused) {
            ui_invalidate(&app->ui);
            if (app->toast[0] != '\0') app->toast_until_ms = now_ms + TOAST_DURATION_MS;
        }
        app->was_focused = focused;

        if (app->exit_confirm_pending &&
                (!app->workout.is_running || now_ms >= app->exit_confirm_until_ms)) {
            app->exit_confirm_pending = false;
            app->exit_confirm_until_ms = 0;
        }

        u64 down = focused ? padGetButtonsDown(&pad) : 0;
        if (down & HidNpadButton_Plus) {
            if (!app->workout.is_running) {
                app->screen_off = false;
                break;
            }
            if (app->screen_off) {
                app->screen_off = false;
                down &= ~(u64)HidNpadButton_Plus;
            } else if (!app->exit_confirm_pending) {
                app->exit_confirm_pending = true;
                app->exit_confirm_until_ms = now_ms + WORKOUT_CONFIRM_TIMEOUT_MS;
                app_set_toast(app, now_ms, "Ride active - press + again to exit");
                down &= ~(u64)HidNpadButton_Plus;
            } else {
                if(!fit_checkpoint(&app->workout,&f->session,epoch_sec,&app->resume_io)) {
                    app_set_toast(app,now_ms,"Could not save. End the ride or check SD card.");
                    app->exit_confirm_pending=false;
                    continue;
                }
                app->screen_off = false;
                break;
            }
        }

        WorkoutScreen before = app->workout.screen;
        bool moved = app_handle_pad_input(app, down, now_ms, epoch_sec);
        if (moved && (down & (HidNpadButton_AnyUp | HidNpadButton_AnyDown)) &&
            app->workout.screen == before && before != SCREEN_TRACKER &&
            !app->camera.running && !app->screen_off)
            menu_tick(&app->workout.settings,now_ms);
        if(f->repeat_dir) {
            u64 held=focused ? padGetButtons(&pad) : 0;
            if(!(held & (f->repeat_dir>0 ? HidNpadButton_AnyRight : HidNpadButton_AnyLeft))) f->repeat_dir=0;
            else if(now_ms>=f->repeat_at) {
                adjust_journal(app,f->repeat_dir*(++f->repeats>10 && !f->field ? 10 : 1));
                f->repeat_at=now_ms+80;
            }
        }
        app_poll_repeats(app, &pad, now_ms, epoch_sec, focused);
        app_poll_touch(app, now_ms, epoch_sec, focused);

        workout_tick(&app->workout, now_ms, epoch_sec);
        app_update_heartbeat(app, now_ms, focused);
        if (app->workout.woke_screen_req) {
            app->workout.woke_screen_req = false;
            app->screen_off = false;
        }
        fitness_tick(app,now_ms,epoch_sec,focused);
        drain_cues(&app->workout, now_ms);
        sound_tick(now_ms);
        haptics_tick(now_ms);
        if (app->settings_dirty && now_ms >= app->settings_save_at_ms && app->repeat_dir == 0 &&
                app->touch_hold_hit == UI_HIT_NONE && !app->camera.running &&
                app->workout.screen != SCREEN_HEARTBEAT) {
            app_flush_settings(app, now_ms);
        }

        if (app->toast[0] != '\0' && now_ms >= app->toast_until_ms) app->toast[0] = '\0';

        update_display(app, now_ms, focused, false);

        if (app->psm_ready && now_ms >= app->next_battery_poll) {
            u32 pct = 0;
            PsmChargerType ctype = PsmChargerType_Unconnected;
            Result pct_rc = psmGetBatteryChargePercentage(&pct);
            Result chg_rc = psmGetChargerType(&ctype);
            app->has_battery = R_SUCCEEDED(pct_rc);
            app->battery_pct = app->has_battery ? (uint8_t)(pct > 100u ? 100u : pct) : 0u;
            app->charging = app->has_battery && R_SUCCEEDED(chg_rc) && ctype != PsmChargerType_Unconnected;
            app->next_battery_poll = now_ms + BATTERY_POLL_MS;
        }

        if (focused) {
            if (app->screen_off) {
                if (!app->screen.off) {
                    app->screen.off = true;
                    ui_draw_black(&app->ui);
                }
                backlight_set(&app->screen, true);
            } else {
                app->screen.off = false;
                backlight_set(&app->screen, false);
                UiViewModel vm = make_view_model(app, now_ms, epoch_sec);
                (void)ui_draw(&app->ui, &vm);
            }
        } else {
            if (app->screen.off || app->screen.backlight_off) {
                app->screen.off = false;
                backlight_set(&app->screen, false);
            }
        }

        s64 sleep_ms = FRAME_IDLE_MS;
        if (focused && !app->screen_off) {
            if (app->camera.running) sleep_ms = 8;
            else if (app->ui.anim.busy || app->workout.is_running) {
                uint64_t after_draw = milliseconds();
                uint64_t spent = after_draw >= now_ms ? after_draw - now_ms : 0;
                sleep_ms = spent < FRAME_ACTIVE_MS ? FRAME_ACTIVE_MS - (s64)spent : 1;
            }
        }
        svcSleepThread(sleep_ms * 1000000LL);
    }

    ir_cancel(&app->camera);
    app->screen.retry_backlight_ms = 0;
    backlight_set(&app->screen, false);
    if(app->workout.is_running) fit_checkpoint(&app->workout,&f->session,current_epoch_sec(),&app->resume_io);
    if(f->dirty || app->workout.history_dirty) {
        f->retry_at=0;
        fitness_tick(app,milliseconds(),current_epoch_sec(),false);
    }
    app_persist_profile(app, milliseconds());
    app_flush_settings(app, milliseconds());
    update_display(app, milliseconds(), false, true);
    if (app->screen.display_held || app->screen.sleep_blocked)
        update_display(app, milliseconds(), false, true);
    if (app->haptics_ready) haptics_exit();
    if (app->sound_ready) sound_exit();
    if (app->psm_ready) psmExit();
    if (app->screen.lbl_ready) lblExit();
    ui_exit(&app->ui);
    free(app);
    return 0;
}
