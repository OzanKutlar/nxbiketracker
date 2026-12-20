#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include <switch.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include "haptics.h"
#include "sound.h"
#include "storage.h"
#include "ui.h"
#include "workout.h"

#ifndef NXBIKETRACKER_VERSION
#define NXBIKETRACKER_VERSION "dev"
#endif

#ifndef NXBIKETRACKER_DATA_DIR
#define NXBIKETRACKER_DATA_DIR "sdmc:/switch/nxbiketracker"
#endif

enum {
    BATTERY_POLL_MS = 5000,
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
} ScreenControl;

typedef struct {
    const char *filename;
} SdFileCtx;

static u64 milliseconds(void) {
    return armTicksToNs(armGetSystemTick()) / 1000000ULL;
}

static uint64_t current_epoch_sec(void) {
    time_t now = time(NULL);
    return now > 0 ? (uint64_t)now : 0ULL;
}

static void ensure_data_dir(void) {
#ifdef __SWITCH__
    mkdir("sdmc:/switch", 0777);
#endif
    mkdir(NXBIKETRACKER_DATA_DIR, 0777);
}

static bool make_data_path(char *out, size_t cap, const char *name, const char *suffix) {
    int n = snprintf(out, cap, "%s/%s%s", NXBIKETRACKER_DATA_DIR, name, suffix ? suffix : "");
    return n > 0 && (size_t)n < cap;
}

static bool sd_read_exact(const char *path, uint8_t *buf, size_t cap, size_t *out_size) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    *out_size = fread(buf, 1, cap, f);
    int extra = fgetc(f);
    fclose(f);
    return extra == EOF;
}

static bool sd_read_cb(void *ctx, uint8_t *buf, size_t cap, size_t *out_size) {
    const SdFileCtx *fc = (const SdFileCtx *)ctx;
    char path[256], bak[272];
    if (!fc || !make_data_path(path, sizeof(path), fc->filename, "")) return false;
    if (sd_read_exact(path, buf, cap, out_size)) return true;
    if (!make_data_path(bak, sizeof(bak), fc->filename, ".bak")) return false;
    return sd_read_exact(bak, buf, cap, out_size);
}

static bool sd_write_cb(void *ctx, const uint8_t *buf, size_t size) {
    const SdFileCtx *fc = (const SdFileCtx *)ctx;
    char path[256], tmp[272], bak[272];
    if (!fc || !make_data_path(path, sizeof(path), fc->filename, "") ||
            !make_data_path(tmp, sizeof(tmp), fc->filename, ".tmp") ||
            !make_data_path(bak, sizeof(bak), fc->filename, ".bak")) {
        return false;
    }
    ensure_data_dir();
    FILE *f = fopen(tmp, "wb");
    if (!f) return false;
    size_t written = fwrite(buf, 1, size, f);
    int flush_rc = fflush(f);
    int close_rc = fclose(f);
    if (written != size || flush_rc != 0 || close_rc != 0) {
        remove(tmp);
        return false;
    }
    remove(bak);
    bool has_bak = (rename(path, bak) == 0);
    if (rename(tmp, path) != 0) {
        remove(tmp);
        if (has_bak) (void)rename(bak, path);
        return false;
    }
    return true;
}

static void backlight_set(ScreenControl *sc, bool turn_off) {
    if (sc->backlight_off == turn_off) return;
    sc->backlight_off = turn_off;
    if (!sc->lbl_ready) return;
    if (turn_off) (void)lblSwitchBacklightOff(0);
    else (void)lblSwitchBacklightOn(0);
}

static void set_toast(char *toast, size_t cap, uint64_t *until_ms, uint64_t now_ms, const char *msg) {
    snprintf(toast, cap, "%s", msg ? msg : "");
    *until_ms = now_ms + TOAST_DURATION_MS;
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

typedef struct {
    WorkoutState *w;
    const StorageIo *settings_io;
    IrCamera *camera;
    unsigned *profile_focus;
    bool *profile_dirty;
    bool *settings_dirty;
    uint64_t *settings_save_at_ms;
    const StorageIo *events_io;
    const StorageIo *history_io;
    unsigned *setup_focus;
    unsigned *events_scroll;
    unsigned *history_scroll;
    unsigned *summary_scroll;
    bool *screen_off;
    char *toast;
    size_t toast_cap;
    uint64_t *toast_until_ms;
} AppActions;

static void mark_settings_dirty(const AppActions *a, uint64_t now_ms) {
    *a->settings_dirty = true;
    *a->settings_save_at_ms = now_ms + SETTINGS_SAVE_DEBOUNCE_MS;
}

static void flush_settings(const AppActions *a, uint64_t now_ms) {
    if (!*a->settings_dirty) return;
    *a->settings_dirty = false;
    if (!storage_settings_save(&a->w->settings, a->settings_io))
        set_toast(a->toast, a->toast_cap, a->toast_until_ms, now_ms,
                  "Settings not saved - check SD card");
}

static bool save_events(const AppActions *a, uint64_t now_ms) {
    if (storage_events_save(&a->w->event_pool, a->events_io)) return true;
    set_toast(a->toast, a->toast_cap, a->toast_until_ms, now_ms,
              "Events not saved - check SD card");
    return false;
}

static void clear_camera(IrCamera *cam) {
    ir_cancel(cam);
    *cam = (IrCamera){0};
}

static void open_heartbeat(const AppActions *a) {
    clear_camera(a->camera);
    *a->setup_focus = SETUP_FOCUS_HEARTBEAT;
    *a->profile_focus = PROFILE_CHECKS;
    a->w->screen = SCREEN_HEARTBEAT;
}

static void adjust_profile(const AppActions *a, unsigned row, int dir) {
    PulseProfile *p = &a->w->settings.profile;
    if (row >= PROFILE_ROWS) return;
    *a->profile_focus = row;
    switch (row) {
    case PROFILE_CHECKS: p->enabled = !p->enabled; break;
    case PROFILE_FORMULA: p->formula = (CalorieFormula)(((int)p->formula + dir + 3) % 3); break;
    case PROFILE_AGE:
        if (!p->age) p->age = 30;
        else if (dir < 0 && p->age == PROFILE_MIN_AGE) p->age = 0;
        else adjust_u16_clamped(&p->age, dir, PROFILE_MIN_AGE, PROFILE_MAX_AGE);
        break;
    case PROFILE_KG:
        if (!p->kg) p->kg = 70;
        else if (dir < 0 && p->kg == PROFILE_MIN_KG) p->kg = 0;
        else adjust_u16_clamped(&p->kg, dir, PROFILE_MIN_KG, PROFILE_MAX_KG);
        break;
    }
    *a->profile_dirty = true;
}

// Save once when leaving. Auto-repeat must not stall IR on SD writes.
static void persist_profile(const AppActions *a, uint64_t now) {
    if (!*a->profile_dirty) return;
    *a->profile_dirty = false;
    *a->settings_dirty = false;
    if (!storage_settings_save(&a->w->settings, a->settings_io))
        set_toast(a->toast, a->toast_cap, a->toast_until_ms, now, "Profile not saved - check SD card");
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
    swkbdConfigSetGuideText(&kbd, "e.g. Forearm Plank - 45 sec");
    if (initial && initial[0]) swkbdConfigSetInitialText(&kbd, initial);
    swkbdConfigSetStringLenMax(&kbd, WORKOUT_EVENT_TEXT_MAX - 1);
    char raw[WORKOUT_EVENT_TEXT_MAX];
    memset(raw, 0, sizeof(raw));
    Result rc = swkbdShow(&kbd, raw, sizeof(raw));
    swkbdClose(&kbd);
    if (R_FAILED(rc)) return false;
    return storage_event_sanitize((const uint8_t *)raw, strlen(raw), out, cap) > 0;
}

static bool scroll_list_by(const AppActions *a, int delta) {
    const WorkoutState *w = a->w;
    unsigned *scroll = NULL;
    unsigned count = 0, visible = UI_LIST_ROWS;
    if (w->screen == SCREEN_EVENTS) {
        scroll = a->events_scroll;
        count = w->event_pool.count;
    } else if (w->screen == SCREEN_HISTORY) {
        scroll = a->history_scroll;
        count = w->history.count;
    } else if (w->screen == SCREEN_SUMMARY) {
        scroll = a->summary_scroll;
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

static void pulse_feedback(const AppActions *a, uint64_t now) {
    const HeartReading *h = &a->camera->reading;
    bool ok = h->status == HR_OK;
    if (ok && a->w->screen == SCREEN_TRACKER) {
        ok = pulse_record(&a->w->pulse, &a->w->settings.profile, h->bpm, a->w->total_active_ms);
    }
    pulse_sound(a->w, ok ? WORKOUT_CUE_DING : WORKOUT_CUE_SOFT_TICK, now);
}

static void begin_check(const AppActions *a, uint64_t now) {
    ir_begin(a->camera, now);
    if (a->camera->running) pulse_sound(a->w, WORKOUT_CUE_EVENT_CHIME, now);
    else pulse_feedback(a, now);
}

static void update_heartbeat(const AppActions *a, uint64_t now, bool focused) {
    WorkoutState *w = a->w;
    IrCamera *cam = a->camera;
    bool ride = w->screen == SCREEN_TRACKER && w->settings.profile.enabled &&
                w->is_running && !w->is_paused && !w->is_event_active;
    if (!focused || (!ride && w->screen != SCREEN_HEARTBEAT)) {
        ir_cancel(cam);
        return;
    }
    if (ride && pulse_take_prompt(&w->pulse, w->total_active_ms)) {
        *a->screen_off = false;
        if (!cam->running) begin_check(a, now);
    }
    if (*a->screen_off) ir_cancel(cam);
    if (cam->running) {
        ir_poll(cam, now);
        if (!cam->running) pulse_feedback(a, now);
    }
}

static void start_ride_action(const AppActions *a, uint64_t now_ms) {
    *a->settings_dirty = true;
    flush_settings(a, now_ms);
    (void)save_events(a, now_ms);
    if (workout_start(a->w, now_ms)) {
        clear_camera(a->camera);
        *a->summary_scroll = 0;
    }
}

static bool handle_setup_adjust(const AppActions *a, int delta, uint64_t now_ms) {
    WorkoutSettings *s = &a->w->settings;
    unsigned f = *a->setup_focus;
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
    } else if (f == SETUP_FOCUS_HAPTICS) {
        s->haptics_enabled = !s->haptics_enabled;
        if (s->haptics_enabled) haptics_play(WORKOUT_CUE_SOFT_TICK, now_ms);
        changed = true;
    }
    if (changed) mark_settings_dirty(a, now_ms);
    return changed;
}

static bool handle_touch_hit(const AppActions *a, UiHit hit, unsigned arg, uint64_t now_ms, uint64_t epoch_sec) {
    WorkoutState *w = a->w;
    WorkoutSettings *s = &w->settings;
    switch (hit) {
    case UI_HIT_MODE_ZONE2:
        workout_set_mode(s, WORKOUT_MODE_ZONE2);
        *a->setup_focus = SETUP_FOCUS_MODE;
        mark_settings_dirty(a, now_ms);
        return true;
    case UI_HIT_MODE_INTERVALS:
        workout_set_mode(s, WORKOUT_MODE_INTERVALS);
        *a->setup_focus = SETUP_FOCUS_MODE;
        mark_settings_dirty(a, now_ms);
        return true;
    case UI_HIT_PRESET_30: s->main_min = 30; workout_settings_clamp(s); *a->setup_focus = SETUP_FOCUS_PRESETS; mark_settings_dirty(a, now_ms); return true;
    case UI_HIT_PRESET_45: s->main_min = 45; workout_settings_clamp(s); *a->setup_focus = SETUP_FOCUS_PRESETS; mark_settings_dirty(a, now_ms); return true;
    case UI_HIT_PRESET_60: s->main_min = 60; workout_settings_clamp(s); *a->setup_focus = SETUP_FOCUS_PRESETS; mark_settings_dirty(a, now_ms); return true;
    case UI_HIT_PRESET_90: s->main_min = 90; workout_settings_clamp(s); *a->setup_focus = SETUP_FOCUS_PRESETS; mark_settings_dirty(a, now_ms); return true;
    case UI_HIT_STEP_MINUS:
        if (adjust_stepper_row(s, arg, -1)) {
            *a->setup_focus = SETUP_FOCUS_MAIN_MIN + arg;
            mark_settings_dirty(a, now_ms);
            return true;
        }
        return false;
    case UI_HIT_STEP_PLUS:
        if (adjust_stepper_row(s, arg, 1)) {
            *a->setup_focus = SETUP_FOCUS_MAIN_MIN + arg;
            mark_settings_dirty(a, now_ms);
            return true;
        }
        return false;
    case UI_HIT_START_RIDE:
        start_ride_action(a, now_ms);
        return true;
    case UI_HIT_TOGGLE_EVENTS:
        s->events_enabled = !s->events_enabled;
        *a->setup_focus = SETUP_FOCUS_EVENTS_TOGGLE;
        mark_settings_dirty(a, now_ms);
        return true;
    case UI_HIT_CYCLE_FREQ:
        if (!s->events_enabled) return false;
        s->event_freq = (uint8_t)((s->event_freq + 1u) % EVENT_FREQ_COUNT);
        *a->setup_focus = SETUP_FOCUS_EVENT_FREQ;
        mark_settings_dirty(a, now_ms);
        return true;
    case UI_HIT_OPEN_EVENTS:
        if (!s->events_enabled) return false;
        *a->setup_focus = SETUP_FOCUS_EVENTS_VIEW;
        *a->events_scroll = 0;
        w->screen = SCREEN_EVENTS;
        return true;
    case UI_HIT_TOGGLE_SOUND:
        s->sound_enabled = !s->sound_enabled;
        sound_set_volume(s->sound_volume);
        if (s->sound_enabled) sound_play(WORKOUT_CUE_SOFT_TICK, now_ms);
        *a->setup_focus = SETUP_FOCUS_SOUND;
        mark_settings_dirty(a, now_ms);
        return true;
    case UI_HIT_CYCLE_SOUND_VOL:
        step_sound_level(s, 1);
        if (s->sound_enabled) sound_play(WORKOUT_CUE_SOFT_TICK, now_ms);
        *a->setup_focus = SETUP_FOCUS_SOUND;
        mark_settings_dirty(a, now_ms);
        return true;
    case UI_HIT_TOGGLE_HAPTICS:
        s->haptics_enabled = !s->haptics_enabled;
        if (s->haptics_enabled) haptics_play(WORKOUT_CUE_SOFT_TICK, now_ms);
        *a->setup_focus = SETUP_FOCUS_HAPTICS;
        mark_settings_dirty(a, now_ms);
        return true;
    case UI_HIT_HEARTBEAT:
        open_heartbeat(a);
        return true;
    case UI_HIT_TEST_PULSE:
        begin_check(a, now_ms);
        return true;
    case UI_HIT_STOP_PULSE:
        ir_cancel(a->camera);
        return true;
    case UI_HIT_PROFILE_MINUS:
    case UI_HIT_PROFILE_PLUS:
        adjust_profile(a, arg, hit == UI_HIT_PROFILE_PLUS ? 1 : -1);
        return true;
    case UI_HIT_RIDE_PULSE:
        if (!w->is_running || w->is_paused || w->is_event_active || !s->profile.enabled) return false;
        if (a->camera->running) ir_cancel(a->camera);
        else begin_check(a, now_ms);
        return true;
    case UI_HIT_OPEN_HISTORY:
        *a->setup_focus = SETUP_FOCUS_HISTORY_VIEW;
        *a->history_scroll = 0;
        w->clear_history_pending = false;
        w->screen = SCREEN_HISTORY;
        return true;
    case UI_HIT_EVENTS_RELOAD:
        if (storage_events_load(&w->event_pool, a->events_io)) {
            set_toast(a->toast, a->toast_cap, a->toast_until_ms, now_ms, "Reloaded events.txt");
        } else {
            set_toast(a->toast, a->toast_cap, a->toast_until_ms, now_ms, "Using default events");
        }
        *a->events_scroll = 0;
        return true;
    case UI_HIT_EVENTS_RESET:
        workout_events_defaults(&w->event_pool);
        *a->events_scroll = 0;
        if (save_events(a, now_ms))
            set_toast(a->toast, a->toast_cap, a->toast_until_ms, now_ms, "Reset to 8 default events");
        return true;
    case UI_HIT_EVENTS_ADD: {
        if (w->event_pool.count >= WORKOUT_MAX_EVENTS) {
            set_toast(a->toast, a->toast_cap, a->toast_until_ms, now_ms, "Event list full (max 32)");
            return true;
        }
        char text[WORKOUT_EVENT_TEXT_MAX];
        if (prompt_event_keyboard("Add Side-Quest", "", text, sizeof(text))) {
            snprintf(w->event_pool.items[w->event_pool.count], sizeof(w->event_pool.items[0]), "%s", text);
            w->event_pool.count++;
            if (w->event_pool.count > UI_LIST_ROWS)
                *a->events_scroll = (unsigned)(w->event_pool.count - UI_LIST_ROWS);
            if (save_events(a, now_ms))
                set_toast(a->toast, a->toast_cap, a->toast_until_ms, now_ms, "Added side-quest");
            return true;
        }
        return false;
    }
    case UI_HIT_EVENTS_EDIT: {
        if (arg >= w->event_pool.count) return false;
        char text[WORKOUT_EVENT_TEXT_MAX];
        if (prompt_event_keyboard("Edit Side-Quest", w->event_pool.items[arg], text, sizeof(text))) {
            snprintf(w->event_pool.items[arg], sizeof(w->event_pool.items[0]), "%s", text);
            if (save_events(a, now_ms))
                set_toast(a->toast, a->toast_cap, a->toast_until_ms, now_ms, "Updated side-quest");
            return true;
        }
        return false;
    }
    case UI_HIT_EVENTS_DELETE: {
        if (w->event_pool.count <= 1u || arg >= w->event_pool.count) return false;
        for (unsigned i = arg + 1u; i < w->event_pool.count; i++) {
            memcpy(w->event_pool.items[i - 1u], w->event_pool.items[i], sizeof(w->event_pool.items[0]));
        }
        w->event_pool.count--;
        if (*a->events_scroll > 0u && *a->events_scroll + UI_LIST_ROWS > w->event_pool.count)
            *a->events_scroll = w->event_pool.count > UI_LIST_ROWS ? (unsigned)(w->event_pool.count - UI_LIST_ROWS) : 0u;
        if (save_events(a, now_ms))
            set_toast(a->toast, a->toast_cap, a->toast_until_ms, now_ms, "Deleted side-quest");
        return true;
    }
    case UI_HIT_SUBVIEW_BACK:
        if (w->screen == SCREEN_HEARTBEAT) {
            clear_camera(a->camera);
            persist_profile(a, now_ms);
        }
        w->clear_history_pending = false;
        w->screen = SCREEN_SETUP;
        return true;
    case UI_HIT_HISTORY_CLEAR:
        if (workout_request_clear_history(w, now_ms)) *a->history_scroll = 0;
        return true;
    case UI_HIT_TRACKER_PAUSE:
        workout_toggle_pause(w, now_ms);
        return true;
    case UI_HIT_TRACKER_SKIP: {
        const WorkoutPhase *prev = workout_current_phase(w);
        const char *label = prev ? workout_phase_label(prev->type) : "phase";
        workout_skip_phase(w, now_ms, epoch_sec);
        if (w->can_undo_skip) {
            char msg[96];
            snprintf(msg, sizeof(msg), "Skipped %s - press - to undo", label);
            set_toast(a->toast, a->toast_cap, a->toast_until_ms, now_ms, msg);
        }
        return true;
    }
    case UI_HIT_TRACKER_UNDO_SKIP:
        if (workout_undo_skip(w, now_ms)) {
            set_toast(a->toast, a->toast_cap, a->toast_until_ms, now_ms, "Restored skipped phase");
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
        mark_settings_dirty(a, now_ms);
        return true;
    case UI_HIT_TRACKER_END:
        (void)workout_request_end(w, now_ms, epoch_sec);
        return true;
    case UI_HIT_TRACKER_SCREEN_OFF:
        *a->screen_off = true;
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

static bool handle_pad_input(const AppActions *a, u64 down, uint64_t now_ms, uint64_t epoch_sec,
                             int *repeat_dir, uint64_t *repeat_at_ms, unsigned *repeat_count,
                             int *scroll_repeat_dir, uint64_t *scroll_repeat_at_ms) {
    WorkoutState *w = a->w;
    if (down == 0) return false;
    if (*a->screen_off) {
        *a->screen_off = false;
        return true;
    }

    if (w->screen == SCREEN_SETUP) {
        if (down & HidNpadButton_AnyUp) {
            *a->setup_focus = step_setup_focus(w, *a->setup_focus, -1);
            return true;
        }
        if (down & HidNpadButton_AnyDown) {
            *a->setup_focus = step_setup_focus(w, *a->setup_focus, 1);
            return true;
        }
        if (down & (HidNpadButton_L | HidNpadButton_R)) {
            workout_set_mode(&w->settings,
                             w->settings.mode == WORKOUT_MODE_ZONE2
                                 ? WORKOUT_MODE_INTERVALS
                                 : WORKOUT_MODE_ZONE2);
            if (!setup_focus_enabled(w, *a->setup_focus)) *a->setup_focus = SETUP_FOCUS_MODE;
            mark_settings_dirty(a, now_ms);
            return true;
        }
        if (down & HidNpadButton_ZR) {
            start_ride_action(a, now_ms);
            return true;
        }
        if (down & (HidNpadButton_AnyLeft | HidNpadButton_AnyRight)) {
            int dir = (down & HidNpadButton_AnyRight) ? 1 : -1;
            bool ch = handle_setup_adjust(a, dir, now_ms);
            if (*a->setup_focus >= SETUP_FOCUS_MAIN_MIN && *a->setup_focus <= SETUP_FOCUS_COOLDOWN) {
                *repeat_dir = dir;
                *repeat_count = 0;
                *repeat_at_ms = now_ms + REPEAT_DELAY_MS;
            }
            return ch;
        }
        if (down & HidNpadButton_A) {
            if (*a->setup_focus == SETUP_FOCUS_START) {
                start_ride_action(a, now_ms);
                return true;
            }
            if (*a->setup_focus == SETUP_FOCUS_EVENTS_VIEW) {
                *a->events_scroll = 0;
                w->screen = SCREEN_EVENTS;
                return true;
            }
            if (*a->setup_focus == SETUP_FOCUS_HEARTBEAT) {
                open_heartbeat(a);
                return true;
            }
            if (*a->setup_focus == SETUP_FOCUS_HISTORY_VIEW) {
                *a->history_scroll = 0;
                w->clear_history_pending = false;
                w->screen = SCREEN_HISTORY;
                return true;
            }
            if (*a->setup_focus == SETUP_FOCUS_SOUND) {
                return handle_touch_hit(a, UI_HIT_TOGGLE_SOUND, 0, now_ms, epoch_sec);
            }
            return handle_setup_adjust(a, 1, now_ms);
        }
        return false;
    }

    if (w->screen == SCREEN_HEARTBEAT) {
        if (down & HidNpadButton_B) return handle_touch_hit(a, UI_HIT_SUBVIEW_BACK, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_A) return handle_touch_hit(a, UI_HIT_TEST_PULSE, 0, now_ms, epoch_sec);
        if ((down & HidNpadButton_X) && a->camera->running)
            return handle_touch_hit(a, UI_HIT_STOP_PULSE, 0, now_ms, epoch_sec);
        unsigned row = *a->profile_focus;
        if (down & (HidNpadButton_AnyUp | HidNpadButton_AnyDown)) {
            *repeat_dir = 0;
            *a->profile_focus = (row + ((down & HidNpadButton_AnyUp) ? PROFILE_ROWS - 1 : 1)) % PROFILE_ROWS;
            return true;
        }
        if (down & (HidNpadButton_AnyLeft | HidNpadButton_AnyRight)) {
            int dir = (down & HidNpadButton_AnyRight) ? 1 : -1;
            adjust_profile(a, row, dir);
            if (row >= PROFILE_AGE) {
                *repeat_dir = dir;
                *repeat_count = 0;
                *repeat_at_ms = now_ms + REPEAT_DELAY_MS;
            }
            return true;
        }
        return false;
    }

    if (w->screen == SCREEN_EVENTS) {
        if (down & HidNpadButton_B) { w->screen = SCREEN_SETUP; return true; }
        if (down & HidNpadButton_A) return handle_touch_hit(a, UI_HIT_EVENTS_ADD, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_ZR) return handle_touch_hit(a, UI_HIT_EVENTS_EDIT, *a->events_scroll, now_ms, epoch_sec);
        if (down & HidNpadButton_Minus) return handle_touch_hit(a, UI_HIT_EVENTS_DELETE, *a->events_scroll, now_ms, epoch_sec);
        if (down & HidNpadButton_Y) return handle_touch_hit(a, UI_HIT_EVENTS_RELOAD, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_X) return handle_touch_hit(a, UI_HIT_EVENTS_RESET, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_L) return scroll_list_by(a, -(int)UI_LIST_ROWS);
        if (down & HidNpadButton_R) return scroll_list_by(a, (int)UI_LIST_ROWS);
        if (down & (HidNpadButton_AnyUp | HidNpadButton_AnyDown)) {
            int dir = (down & HidNpadButton_AnyDown) ? 1 : -1;
            *scroll_repeat_dir = dir;
            *scroll_repeat_at_ms = now_ms + REPEAT_DELAY_MS;
            return scroll_list_by(a, dir);
        }
        return false;
    }

    if (w->screen == SCREEN_HISTORY) {
        if (down & HidNpadButton_B) {
            w->clear_history_pending = false;
            w->screen = SCREEN_SETUP;
            return true;
        }
        if (down & HidNpadButton_Y) return handle_touch_hit(a, UI_HIT_HISTORY_CLEAR, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_L) return scroll_list_by(a, -(int)UI_LIST_ROWS);
        if (down & HidNpadButton_R) return scroll_list_by(a, (int)UI_LIST_ROWS);
        if (down & (HidNpadButton_AnyUp | HidNpadButton_AnyDown)) {
            int dir = (down & HidNpadButton_AnyDown) ? 1 : -1;
            *scroll_repeat_dir = dir;
            *scroll_repeat_at_ms = now_ms + REPEAT_DELAY_MS;
            return scroll_list_by(a, dir);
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
        if (down & HidNpadButton_ZL) return handle_touch_hit(a, UI_HIT_RIDE_PULSE, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_A) { workout_toggle_pause(w, now_ms); return true; }
        if (down & HidNpadButton_R) return handle_touch_hit(a, UI_HIT_TRACKER_SKIP, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_Minus) return handle_touch_hit(a, UI_HIT_TRACKER_UNDO_SKIP, 0, now_ms, epoch_sec);
        if (down & HidNpadButton_Y) {
            if (workout_can_manual_trigger_event(w)) { workout_open_event(w, now_ms); return true; }
            return false;
        }
        if (down & HidNpadButton_L) {
            w->settings.sound_enabled = !w->settings.sound_enabled;
            if (w->settings.sound_enabled) sound_play(WORKOUT_CUE_SOFT_TICK, now_ms);
            mark_settings_dirty(a, now_ms);
            return true;
        }
        if (down & HidNpadButton_X) {
            *a->screen_off = true;
            return true;
        }
        if (down & HidNpadButton_B) {
            (void)workout_request_end(w, now_ms, epoch_sec);
            return true;
        }
        return false;
    }

    if (w->screen == SCREEN_SUMMARY) {
        if (down & (HidNpadButton_A | HidNpadButton_B)) {
            workout_return_to_setup(w);
            return true;
        }
        if (down & HidNpadButton_L) return scroll_list_by(a, -(int)UI_SUMMARY_ROWS);
        if (down & HidNpadButton_R) return scroll_list_by(a, (int)UI_SUMMARY_ROWS);
        if (down & (HidNpadButton_AnyUp | HidNpadButton_AnyDown)) {
            int dir = (down & HidNpadButton_AnyDown) ? 1 : -1;
            *scroll_repeat_dir = dir;
            *scroll_repeat_at_ms = now_ms + REPEAT_DELAY_MS;
            return scroll_list_by(a, dir);
        }
    }
    return false;
}

typedef struct {
    WorkoutScreen screen;
    unsigned first;
    int y, stride;
} ListDrag;

static void drag_list(ListDrag *drag, const AppActions *a, int y) {
    const WorkoutState *w = a->w;
    if (!drag->stride || drag->screen != w->screen) return;
    unsigned *scroll;
    int limit;
    if (w->screen == SCREEN_EVENTS) {
        scroll = a->events_scroll;
        limit = w->event_pool.count - UI_LIST_ROWS;
    } else if (w->screen == SCREEN_HISTORY) {
        scroll = a->history_scroll;
        limit = w->history.count - UI_LIST_ROWS;
    } else if (w->screen == SCREEN_SUMMARY) {
        scroll = a->summary_scroll;
        limit = w->completed_event_count - UI_SUMMARY_ROWS;
    } else return;
    int delta = drag->y - y;
    int bias = delta < 0 ? -drag->stride / 2 : drag->stride / 2;
    int row = (int)drag->first + (delta + bias) / drag->stride;
    *scroll = limit <= 0 || row <= 0 ? 0 : (unsigned)(row > limit ? limit : row);
}

int main(void) {
    UiContext ui = {0};
    ScreenControl screen = {0};
    // Expose additional Joy-Cons to IR discovery. The default pad still
    // receives menu input from player one and handheld mode only.
    padConfigureInput(8, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);
    hidInitializeTouchScreen();

    Result rc = ui_init(&ui);
    if (R_FAILED(rc)) return 0;
    screen.lbl_ready = R_SUCCEEDED(lblInitialize());
    bool psm_ready = R_SUCCEEDED(psmInitialize());
    bool sound_ready = sound_init();
    bool haptics_ready = haptics_init();

    uint32_t seed = 0;
    randomGet(&seed, sizeof(seed));
    WorkoutState workout;
    workout_init(&workout, seed);

    SdFileCtx settings_ctx = {"settings.ini"};
    SdFileCtx events_ctx = {"events.txt"};
    SdFileCtx history_ctx = {"history.csv"};
    StorageIo settings_io = {.read = sd_read_cb, .write = sd_write_cb, .ctx = &settings_ctx};
    StorageIo events_io = {.read = sd_read_cb, .write = sd_write_cb, .ctx = &events_ctx};
    StorageIo history_io = {.read = sd_read_cb, .write = sd_write_cb, .ctx = &history_ctx};

    (void)storage_settings_load(&workout.settings, &settings_io);
    sound_set_volume(workout.settings.sound_volume);
    (void)storage_events_load(&workout.event_pool, &events_io);
    (void)storage_history_load(&workout.history, &history_io);

    unsigned setup_focus = SETUP_FOCUS_START;
    unsigned events_scroll = 0, history_scroll = 0, summary_scroll = 0;
    bool screen_off = false;
    bool auto_sleep_disabled = false;
    bool touch_down = false;
    ListDrag drag = {0};
    int repeat_dir = 0;
    uint64_t repeat_at_ms = 0;
    unsigned repeat_count = 0;
    int scroll_repeat_dir = 0;
    uint64_t scroll_repeat_at_ms = 0;
    UiHit touch_hold_hit = UI_HIT_NONE;
    unsigned touch_hold_arg = 0;
    uint64_t touch_repeat_at_ms = 0;
    unsigned touch_repeat_count = 0;
    uint64_t next_battery_poll = 0;
    bool has_battery = false, charging = false;
    uint8_t battery_pct = 0;
    char toast[96] = "";
    uint64_t toast_until_ms = 0;

    IrCamera camera = {0};
    unsigned profile_focus = 0;
    bool profile_dirty = false;
    bool settings_dirty = false;
    uint64_t settings_save_at_ms = 0;
    bool exit_confirm_pending = false;
    uint64_t exit_confirm_until_ms = 0;
    bool was_focused = true;
    AppActions actions = {
        .camera = &camera, .profile_focus = &profile_focus,
        .profile_dirty = &profile_dirty,
        .settings_dirty = &settings_dirty, .settings_save_at_ms = &settings_save_at_ms,
        .w = &workout, .settings_io = &settings_io, .events_io = &events_io, .history_io = &history_io,
        .setup_focus = &setup_focus, .events_scroll = &events_scroll,
        .history_scroll = &history_scroll, .summary_scroll = &summary_scroll,
        .screen_off = &screen_off, .toast = toast, .toast_cap = sizeof(toast),
        .toast_until_ms = &toast_until_ms,
    };

    while (appletMainLoop()) {
        uint64_t now_ms = milliseconds();
        uint64_t epoch_sec = current_epoch_sec();
        padUpdate(&pad);
        bool focused = (appletGetFocusState() == AppletFocusState_InFocus);

        if (was_focused && !focused) {
            screen_off = false;
            exit_confirm_pending = false;
            if (workout.is_running) {
                if (!workout.is_paused && !workout.is_event_active) {
                    workout_toggle_pause(&workout, now_ms);
                    set_toast(toast, sizeof(toast), &toast_until_ms, now_ms,
                              "Ride paused while away - press A to resume");
                }
                if (workout.is_event_active && workout.quest_timer.is_running) {
                    workout.quest_timer.is_running = false;
                }
            }
        } else if (!was_focused && focused) {
            ui_invalidate(&ui);
            if (toast[0] != '\0') toast_until_ms = now_ms + TOAST_DURATION_MS;
        }
        was_focused = focused;

        if (exit_confirm_pending && (!workout.is_running || now_ms >= exit_confirm_until_ms)) {
            exit_confirm_pending = false;
            exit_confirm_until_ms = 0;
        }

        u64 down = focused ? padGetButtonsDown(&pad) : 0;
        if (down & HidNpadButton_Plus) {
            if (!workout.is_running) {
                screen_off = false;
                break;
            }
            if (screen_off) {
                screen_off = false;
                down &= ~(u64)HidNpadButton_Plus;
            } else if (!exit_confirm_pending) {
                exit_confirm_pending = true;
                exit_confirm_until_ms = now_ms + WORKOUT_CONFIRM_TIMEOUT_MS;
                set_toast(toast, sizeof(toast), &toast_until_ms, now_ms,
                          "Ride active - press + again to exit");
                down &= ~(u64)HidNpadButton_Plus;
            } else {
                workout_save_interrupted(&workout, epoch_sec);
                if (workout.history_dirty) {
                    workout.history_dirty = false;
                    (void)storage_history_save(&workout.history, &history_io);
                }
                screen_off = false;
                break;
            }
        }

        (void)handle_pad_input(&actions, down, now_ms, epoch_sec,
                               &repeat_dir, &repeat_at_ms, &repeat_count,
                               &scroll_repeat_dir, &scroll_repeat_at_ms);

        // Repeat only numerical controls with acceleration after holding >1s.
        if (repeat_dir != 0) {
            bool profile = workout.screen == SCREEN_HEARTBEAT && profile_focus >= PROFILE_AGE;
            bool setup = workout.screen == SCREEN_SETUP && setup_focus >= SETUP_FOCUS_MAIN_MIN &&
                         setup_focus <= SETUP_FOCUS_COOLDOWN;
            u64 held = (focused && !screen_off && (profile || setup)) ? padGetButtons(&pad) : 0;
            bool still = (repeat_dir > 0 && (held & HidNpadButton_AnyRight)) ||
                         (repeat_dir < 0 && (held & HidNpadButton_AnyLeft));
            if (!still) {
                repeat_dir = 0;
                repeat_count = 0;
            } else if (now_ms >= repeat_at_ms) {
                repeat_count++;
                if (profile) {
                    int step = repeat_dir * (repeat_count >= REPEAT_ACCEL_TICKS ? 5 : 1);
                    adjust_profile(&actions, profile_focus, step);
                } else {
                    int step = stepper_accel_delta(setup_focus - SETUP_FOCUS_MAIN_MIN, repeat_dir, repeat_count);
                    (void)handle_setup_adjust(&actions, step, now_ms);
                }
                repeat_at_ms = now_ms + REPEAT_RATE_MS;
            }
        }

        // Repeat list scrolling while holding Up/Down.
        if (scroll_repeat_dir != 0) {
            bool in_list = workout.screen == SCREEN_EVENTS || workout.screen == SCREEN_HISTORY ||
                           workout.screen == SCREEN_SUMMARY;
            u64 held = (focused && !screen_off && in_list) ? padGetButtons(&pad) : 0;
            bool still = (scroll_repeat_dir > 0 && (held & HidNpadButton_AnyDown)) ||
                         (scroll_repeat_dir < 0 && (held & HidNpadButton_AnyUp));
            if (!still) {
                scroll_repeat_dir = 0;
            } else if (now_ms >= scroll_repeat_at_ms) {
                (void)scroll_list_by(&actions, scroll_repeat_dir);
                scroll_repeat_at_ms = now_ms + REPEAT_RATE_MS;
            }
        }

        // Touch input (tap-on-press, swipe scrolling, and stepper hold-to-repeat)
        if (focused) {
            HidTouchScreenState tst = {0};
            bool has_touch = (hidGetTouchScreenStates(&tst, 1) > 0 && tst.count > 0);
            if (has_touch && !touch_down) {
                touch_down = true;
                touch_hold_hit = UI_HIT_NONE;
                drag.stride = 0;
                if (screen_off) {
                    screen_off = false;
                } else {
                    int tx = tst.touches[0].x < (u32)UI_WIDTH ? (int)tst.touches[0].x : UI_WIDTH - 1;
                    int ty = tst.touches[0].y < (u32)UI_HEIGHT ? (int)tst.touches[0].y : UI_HEIGHT - 1;
                    UiViewModel hit_vm = {.workout = &workout, .camera = &camera,
                                          .setup_focus = setup_focus, .events_scroll = events_scroll};
                    unsigned arg = 0;
                    UiHit hit = ui_hit_test(&hit_vm, tx, ty, &arg);
                    if (hit != UI_HIT_NONE) {
                        (void)handle_touch_hit(&actions, hit, arg, now_ms, epoch_sec);
                        bool repeatable = hit == UI_HIT_STEP_MINUS || hit == UI_HIT_STEP_PLUS ||
                                          ((hit == UI_HIT_PROFILE_MINUS || hit == UI_HIT_PROFILE_PLUS) &&
                                           arg >= PROFILE_AGE);
                        if (repeatable) {
                            touch_hold_hit = hit;
                            touch_hold_arg = arg;
                            touch_repeat_count = 0;
                            touch_repeat_at_ms = now_ms + REPEAT_DELAY_MS;
                        }
                    } else {
                        drag.screen = workout.screen;
                        drag.first = workout.screen == SCREEN_EVENTS ? events_scroll :
                                     workout.screen == SCREEN_HISTORY ? history_scroll : summary_scroll;
                        drag.y = ty;
                        drag.stride = ui_list_stride(&workout, tx, ty);
                    }
                }
            } else if (has_touch && !screen_off && tst.touches[0].y < UI_HEIGHT) {
                if (touch_hold_hit != UI_HIT_NONE) {
                    int tx = tst.touches[0].x < (u32)UI_WIDTH ? (int)tst.touches[0].x : UI_WIDTH - 1;
                    int ty = (int)tst.touches[0].y;
                    UiViewModel hit_vm = {.workout = &workout, .camera = &camera,
                                          .setup_focus = setup_focus, .events_scroll = events_scroll};
                    unsigned cur_arg = 0;
                    UiHit cur_hit = ui_hit_test(&hit_vm, tx, ty, &cur_arg);
                    if (cur_hit != touch_hold_hit || cur_arg != touch_hold_arg) {
                        touch_hold_hit = UI_HIT_NONE;
                    } else if (now_ms >= touch_repeat_at_ms) {
                        touch_repeat_count++;
                        int dir = (touch_hold_hit == UI_HIT_STEP_PLUS || touch_hold_hit == UI_HIT_PROFILE_PLUS) ? 1 : -1;
                        if (touch_hold_hit == UI_HIT_STEP_MINUS || touch_hold_hit == UI_HIT_STEP_PLUS) {
                            int delta = stepper_accel_delta(touch_hold_arg, dir, touch_repeat_count);
                            if (adjust_stepper_row(&workout.settings, touch_hold_arg, delta))
                                mark_settings_dirty(&actions, now_ms);
                        } else {
                            int delta = dir * (touch_repeat_count >= REPEAT_ACCEL_TICKS ? 5 : 1);
                            adjust_profile(&actions, touch_hold_arg, delta);
                        }
                        touch_repeat_at_ms = now_ms + REPEAT_RATE_MS;
                    }
                } else {
                    drag_list(&drag, &actions, (int)tst.touches[0].y);
                }
            } else if (!has_touch) {
                touch_down = false;
                touch_hold_hit = UI_HIT_NONE;
            }
        } else {
            touch_down = false;
            touch_hold_hit = UI_HIT_NONE;
        }

        workout_tick(&workout, now_ms, epoch_sec);
        update_heartbeat(&actions, now_ms, focused);
        if (workout.woke_screen_req) {
            workout.woke_screen_req = false;
            screen_off = false;
        }
        if (workout.history_dirty) {
            workout.history_dirty = false;
            if (!storage_history_save(&workout.history, &history_io))
                set_toast(toast, sizeof(toast), &toast_until_ms, now_ms, "Could not save ride history");
        }
        drain_cues(&workout, now_ms);
        sound_tick(now_ms);
        haptics_tick(now_ms);
        if (settings_dirty && now_ms >= settings_save_at_ms && repeat_dir == 0 && touch_hold_hit == UI_HIT_NONE &&
                !camera.running && workout.screen != SCREEN_HEARTBEAT) {
            flush_settings(&actions, now_ms);
        }

        if (toast[0] != '\0' && now_ms >= toast_until_ms) toast[0] = '\0';

        // Keep console awake only while a ride is actively running.
        bool want_no_sleep = workout.is_running;
        if (want_no_sleep != auto_sleep_disabled) {
            (void)appletSetAutoSleepDisabled(want_no_sleep);
            auto_sleep_disabled = want_no_sleep;
        }

        if (psm_ready && now_ms >= next_battery_poll) {
            u32 pct = 0;
            PsmChargerType ctype = PsmChargerType_Unconnected;
            Result pct_rc = psmGetBatteryChargePercentage(&pct);
            Result chg_rc = psmGetChargerType(&ctype);
            has_battery = R_SUCCEEDED(pct_rc);
            battery_pct = has_battery ? (uint8_t)(pct > 100u ? 100u : pct) : 0u;
            charging = has_battery && R_SUCCEEDED(chg_rc) && ctype != PsmChargerType_Unconnected;
            next_battery_poll = now_ms + BATTERY_POLL_MS;
        }

        if (focused) {
            if (screen_off) {
                if (!screen.off) {
                    screen.off = true;
                    ui_draw_black(&ui);
                }
                backlight_set(&screen, true);
            } else {
                if (screen.off) {
                    screen.off = false;
                    backlight_set(&screen, false);
                }
                UiViewModel vm = {
                    .workout = &workout,
                    .camera = &camera, .profile_focus = profile_focus,
                    .setup_focus = setup_focus,
                    .events_scroll = events_scroll,
                    .history_scroll = history_scroll,
                    .summary_scroll = summary_scroll,
                    .now_ms = now_ms,
                    .now_epoch_sec = epoch_sec,
                    .has_battery = has_battery,
                    .battery_pct = battery_pct,
                    .charging = charging,
                };
                snprintf(vm.status_toast, sizeof(vm.status_toast), "%s", toast);
                snprintf(vm.version, sizeof(vm.version), "%s", NXBIKETRACKER_VERSION);
                ui_draw(&ui, &vm);
            }
        } else {
            if (screen.off || screen.backlight_off) {
                screen.off = false;
                backlight_set(&screen, false);
            }
        }

        // Rendering and framebuffer presentation consume part of the
        // frame budget. Keep the existing short camera polling delay.
        s64 sleep_ms = FRAME_IDLE_MS;
        if (focused && !screen_off) {
            if (camera.running) sleep_ms = 3;
            else if (ui.anim.busy || workout.is_running) {
                uint64_t after_draw = milliseconds();
                uint64_t spent = after_draw >= now_ms ? after_draw - now_ms : 0;
                sleep_ms = spent < FRAME_ACTIVE_MS ? FRAME_ACTIVE_MS - (s64)spent : 1;
            }
        }
        svcSleepThread(sleep_ms * 1000000LL);
    }

    ir_cancel(&camera);
    backlight_set(&screen, false);
    if (workout.is_running) {
        workout_save_interrupted(&workout, current_epoch_sec());
        if (workout.history_dirty) {
            workout.history_dirty = false;
            (void)storage_history_save(&workout.history, &history_io);
        }
    }
    persist_profile(&actions, milliseconds());
    flush_settings(&actions, milliseconds());
    if (auto_sleep_disabled) (void)appletSetAutoSleepDisabled(false);
    if (haptics_ready) haptics_exit();
    if (sound_ready) sound_exit();
    if (psm_ready) psmExit();
    if (screen.lbl_ready) lblExit();
    ui_exit(&ui);
    return 0;
}
