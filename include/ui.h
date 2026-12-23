#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <switch.h>
#include "activity.h"
#include "fitness.h"
#include "workout.h"
#include "ir_camera.h"

#define UI_WIDTH 1280
#define UI_HEIGHT 720

typedef enum {
    SETUP_FOCUS_MODE = 0,
    SETUP_FOCUS_PRESETS = 1,
    SETUP_FOCUS_MAIN_MIN = 2,
    SETUP_FOCUS_EASY_MIN = 3,
    SETUP_FOCUS_BRISK_MIN = 4,
    SETUP_FOCUS_WARMUP = 5,
    SETUP_FOCUS_COOLDOWN = 6,
    SETUP_FOCUS_START = 7,
    SETUP_FOCUS_EVENTS_TOGGLE = 8,
    SETUP_FOCUS_EVENT_FREQ = 9,
    SETUP_FOCUS_EVENTS_VIEW = 10,
    SETUP_FOCUS_SOUND = 11,
    SETUP_FOCUS_HISTORY_VIEW = 12,
    SETUP_FOCUS_HEARTBEAT = 13,
    SETUP_FOCUS_HAPTICS = 14,
    SETUP_FOCUS_ACTIVITY_GRID = 15,
    SETUP_FOCUS_COUNT = 16,
} SetupFocusItem;

typedef enum {
    UI_HIT_NONE = 0,
    UI_HIT_MODE_ZONE2,
    UI_HIT_MODE_INTERVALS,
    UI_HIT_PRESET_30,
    UI_HIT_PRESET_45,
    UI_HIT_PRESET_60,
    UI_HIT_PRESET_90,
    UI_HIT_STEP_MINUS,
    UI_HIT_STEP_PLUS,
    UI_HIT_START_RIDE,
    UI_HIT_TOGGLE_EVENTS,
    UI_HIT_CYCLE_FREQ,
    UI_HIT_OPEN_EVENTS,
    UI_HIT_TOGGLE_SOUND,
    UI_HIT_CYCLE_SOUND_VOL,
    UI_HIT_TOGGLE_HAPTICS,
    UI_HIT_OPEN_HISTORY,
    UI_HIT_EVENTS_RELOAD,
    UI_HIT_EVENTS_RESET,
    UI_HIT_EVENTS_ADD,
    UI_HIT_EVENTS_UNDO,
    UI_HIT_EVENTS_EDIT,
    UI_HIT_EVENTS_DELETE,
    UI_HIT_SUBVIEW_BACK,
    UI_HIT_HISTORY_CLEAR,
    UI_HIT_TRACKER_PAUSE,
    UI_HIT_TRACKER_SKIP,
    UI_HIT_TRACKER_UNDO_SKIP,
    UI_HIT_TRACKER_EVENT,
    UI_HIT_TRACKER_MUTE,
    UI_HIT_TRACKER_END,
    UI_HIT_TRACKER_SCREEN_OFF,
    UI_HIT_QUEST_TIMER_TOGGLE,
    UI_HIT_QUEST_TIMER_RESET,
    UI_HIT_QUEST_PRESET_30,
    UI_HIT_QUEST_PRESET_45,
    UI_HIT_QUEST_PRESET_60,
    UI_HIT_QUEST_DONE,
    UI_HIT_QUEST_REROLL,
    UI_HIT_QUEST_SKIP,
    UI_HIT_SUMMARY_NEW_RIDE,
    UI_HIT_HEARTBEAT,
    UI_HIT_TOGGLE_HEARTBEAT,
    UI_HIT_TEST_PULSE,
    UI_HIT_STOP_PULSE,
    UI_HIT_PROFILE_MINUS,
    UI_HIT_PROFILE_PLUS,
    UI_HIT_RIDE_PULSE,
    UI_HIT_HIST_TAB_LIST,
    UI_HIT_HIST_TAB_MONTH,
    UI_HIT_HIST_TAB_GITHUB,
    UI_HIT_ACT_PREV_MONTH,
    UI_HIT_ACT_NEXT_MONTH,
    UI_HIT_ACT_TODAY_MONTH,
    UI_HIT_ACT_METRIC_TIME,
    UI_HIT_ACT_METRIC_KCAL,
    UI_HIT_ACT_CELL,
    UI_HIT_ACT_LOG_ENTRY,
    UI_HIT_ACT_DAY_DETAILS,
    UI_HIT_ACT_GOALS,
    UI_HIT_ACT_TOGGLE_GRID,
    UI_HIT_DAY_ADD,
    UI_HIT_DAY_QUICK_LOG,
    UI_HIT_DAY_EDIT,
    UI_HIT_DAY_DELETE,
    UI_HIT_DAY_CLOSE,
    UI_HIT_MANUAL_MINUS,
    UI_HIT_MANUAL_PLUS,
    UI_HIT_MANUAL_DUR_30,
    UI_HIT_MANUAL_DUR_45,
    UI_HIT_MANUAL_DUR_60,
    UI_HIT_MANUAL_KCAL_150,
    UI_HIT_MANUAL_KCAL_300,
    UI_HIT_MANUAL_KCAL_450,
    UI_HIT_MANUAL_SAVE,
    UI_HIT_MANUAL_CANCEL,
    UI_HIT_GOALS_MINUS,
    UI_HIT_GOALS_PLUS,
    UI_HIT_GOALS_SAVE,
    UI_HIT_GOALS_CANCEL,
} UiHit;

typedef enum {
    HIST_VIEW_LIST = 0,
    HIST_VIEW_MONTH = 1,
    HIST_VIEW_GITHUB = 2,
} HistoryViewMode;

typedef enum {
    ACT_METRIC_TIME = 0,
    ACT_METRIC_KCAL = 1,
} ActivityMetric;

typedef enum {
    HIST_MODAL_NONE = 0,
    HIST_MODAL_DAY_DETAIL = 1,
    HIST_MODAL_MANUAL_ENTRY = 2,
    HIST_MODAL_GOALS = 3,
} HistoryModal;

enum { PROFILE_CHECKS, PROFILE_FORMULA, PROFILE_AGE, PROFILE_KG, PROFILE_DEFAULT_HR, PROFILE_ROWS };
enum { MANUAL_ROW_DATE, MANUAL_ROW_MODE, MANUAL_ROW_DURATION, MANUAL_ROW_KCAL, MANUAL_ROWS };
enum { GOALS_ROW_TIME, GOALS_ROW_KCAL, GOALS_ROWS };

typedef struct {
    const WorkoutState *workout;
    const Fitness *fit;
    const IrCamera *camera;
    const ActivityLog *activity;
    unsigned profile_focus;
    unsigned setup_focus;
    unsigned events_scroll, event_cursor;
    bool can_restore_events;
    unsigned history_scroll;
    unsigned summary_scroll;
    bool home_github_mode;
    HistoryViewMode history_view;
    ActivityMetric activity_metric;
    uint16_t activity_year;
    uint8_t activity_month;
    ActivityDate selected_date;
    HistoryModal hist_modal;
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
    uint64_t now_ms;
    uint64_t now_epoch_sec;
    bool has_battery;
    uint8_t battery_pct;
    bool charging;
    char status_toast[96];
    char version[24];
} UiViewModel;

enum { UI_LIST_ROWS = 6, UI_SUMMARY_ROWS = 5, UI_DAY_DETAIL_ROWS = 4 };

typedef struct {
    float start, value, target;
    uint64_t changed_ms;
} UiTransition;

typedef struct {
    bool valid;
    WorkoutMode mode;
    uint16_t main_min, slow_half_min, fast_half_min, warmup_half_min, cooldown_half_min;
    WorkoutPreview preview;
} UiPreviewCache;

typedef struct {
    bool initialized, busy;
    WorkoutScreen screen;
    HistoryViewMode last_hist_view;
    HistoryModal last_modal;
    bool last_event_active;
    bool last_paused;
    uint16_t last_phase_index;
    bool has_sel_pos;
    uint64_t last_ms;
    UiTransition red, green, blue, tab, events, sound, haptics, heartbeat, scroll, progress, pulse, grid_morph;
    UiTransition screen_enter, modal_anim, toast_anim, results;
    UiTransition home_vtab, home_mtab, hist_tab, act_metric, month_bar;
    UiTransition sel_x, sel_y, phase_pop, quest_bar;
    UiTransition focus[SETUP_FOCUS_COUNT], preset[4];
    char last_toast[96];
    UiPreviewCache preview_cache;
} UiAnimator;

typedef struct {
    Framebuffer fb;
    uint32_t *backbuf;
    bool initialized;
    bool has_frame;
    uint64_t last_frame_hash;
    UiAnimator anim;
} UiContext;

Result ui_init(UiContext *ui);
void ui_exit(UiContext *ui);
void ui_invalidate(UiContext *ui);
bool ui_draw(UiContext *ui, const UiViewModel *vm);
void ui_draw_black(UiContext *ui);
void ui_render_to_buffer(uint32_t *fb, uint32_t width, uint32_t height, uint32_t stride_px,
                         const UiViewModel *vm, UiAnimator *anim);
// Row height for a swipe starting in a visible scrollable list, otherwise zero.
int ui_list_stride(const WorkoutState *w, int x, int y);
UiHit ui_hit_test(const UiViewModel *vm, int x, int y, unsigned *arg_out);
