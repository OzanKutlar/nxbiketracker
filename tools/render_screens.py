"""Render all nxbiketracker UI screens to 1280x720 PPM images on the host."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]

HARNESS_C = r'''
#include <switch.h>
#include "ui.h"
#include "workout.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

NWindow *nwindowGetDefault(void) { return NULL; }
Result framebufferCreate(Framebuffer *fb, NWindow *win, u32 w, u32 h, u32 fmt, u32 n) {
    (void)fb; (void)win; (void)w; (void)h; (void)fmt; (void)n; return 1;
}
Result framebufferMakeLinear(Framebuffer *fb) { (void)fb; return 1; }
void framebufferClose(Framebuffer *fb) { (void)fb; }
void *framebufferBegin(Framebuffer *fb, u32 *s) { (void)fb; (void)s; return NULL; }
void framebufferEnd(Framebuffer *fb) { (void)fb; }

static void write_ppm(const char *dir, const char *name, const uint32_t *fb) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.ppm", dir, name);
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(1); }
    fprintf(f, "P6\n%d %d\n255\n", UI_WIDTH, UI_HEIGHT);
    uint8_t row[UI_WIDTH * 3];
    for (int y = 0; y < UI_HEIGHT; y++) {
        const uint32_t *src = fb + (size_t)y * UI_WIDTH;
        for (int x = 0; x < UI_WIDTH; x++) {
            uint32_t px = src[x];
            row[x * 3 + 0] = (uint8_t)(px & 0xFFu);
            row[x * 3 + 1] = (uint8_t)((px >> 8) & 0xFFu);
            row[x * 3 + 2] = (uint8_t)((px >> 16) & 0xFFu);
        }
        fwrite(row, 1, sizeof(row), f);
    }
    fclose(f);
}

static void snap(uint32_t *fb, const char *dir, const char *name, const UiViewModel *vm) {
    UiAnimator anim = {0};
    ui_render_to_buffer(fb, UI_WIDTH, UI_HEIGHT, UI_WIDTH, vm, &anim);
    write_ppm(dir, name, fb);
}

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    const char *dir = argv[1];
    uint32_t *fb = (uint32_t *)calloc((size_t)UI_WIDTH * UI_HEIGHT, sizeof(uint32_t));
    if (!fb) return 1;

    WorkoutState w;
    workout_init(&w, 42u);
    w.settings.profile = (PulseProfile){true, FORMULA_MALE, 34, 76};
    w.history.count = 3;
    w.history.lifetime = (LifetimeStats){14, 34200ULL, 21, 5820};
    w.history.items[0] = (RideHistoryItem){1760000000ULL, WORKOUT_MODE_ZONE2, 2700, true, 3, {4120, 2600, 124, 134, 42}};
    w.history.items[1] = (RideHistoryItem){1759900000ULL, WORKOUT_MODE_INTERVALS, 1800, true, 2, {3100, 1740, 142, 166, 28}};
    w.history.items[2] = (RideHistoryItem){1759800000ULL, WORKOUT_MODE_ZONE2, 1200, false, 1, {0}};

    IrCamera cam = {.selected = true, .id = HidNpadIdType_Handheld, .mode = IR_IMAGE, .fps = 25, .clipped_pct = 4};
    for (unsigned t = 0; t < 12000; t += 40) {
        double ph = 6.283185307 * 120.0 * t / 60000.0;
        heart_feed(&cam.reading, t, (float)(112.0 + 1.4 * sin(ph)));
    }
    for (int i = 0; i < 50; i++) cam.grid[i] = (uint8_t)(95 + (i % 7) * 14);

    ActivityLog act;
    activity_log_init(&act);
    ActivityDate today = activity_date_from_epoch(1760003600ULL);
    static const int offsets[] = {0, -1, -2, -4, -6, -8, -11, -14, -18, -22, -29, -35, -42, -56, -70, -84};
    static const uint16_t durs[] = {20, 45, 30, 60, 25, 50, 45, 35, 60, 20, 45, 55, 30, 45, 60, 40};
    static const uint32_t kcals[] = {1600, 3400, 2200, 4600, 1400, 3800, 3100, 2500, 4400, 1200, 3200, 4100, 2100, 3300, 4500, 2800};
    for (size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); i++) {
        ActivityDate d = activity_date_add_days(today, offsets[i]);
        activity_add_entry(&act, d, (uint8_t)(i % ACTIVITY_MODE_COUNT), durs[i], kcals[i], &today, NULL);
    }

    UiViewModel vm = {
        .workout = &w, .camera = &cam, .activity = &act, .setup_focus = SETUP_FOCUS_START,
        .activity_year = today.year, .activity_month = today.month, .selected_date = today,
        .draft_date = today, .draft_mode = ACTIVITY_MODE_ZONE2,
        .draft_duration_min = 45, .draft_kcal = 320,
        .draft_time_goal_min = 45, .draft_kcal_goal = 300,
        .now_ms = 5000, .now_epoch_sec = 1760003600ULL,
        .has_battery = true, .battery_pct = 86, .charging = false,
        .version = "1.0.0",
    };

    snap(fb, dir, "01_setup_zone2", &vm);
    vm.home_github_mode = true;
    vm.activity_metric = ACT_METRIC_KCAL;
    snap(fb, dir, "01b_home_github", &vm);
    vm.home_github_mode = false;
    vm.activity_metric = ACT_METRIC_TIME;
    vm.hist_modal = HIST_MODAL_DAY_DETAIL;
    snap(fb, dir, "01c_home_day_detail", &vm);
    vm.hist_modal = HIST_MODAL_MANUAL_ENTRY;
    snap(fb, dir, "01d_home_manual_entry", &vm);
    vm.hist_modal = HIST_MODAL_GOALS;
    snap(fb, dir, "01e_goals", &vm);
    vm.hist_modal = HIST_MODAL_NONE;
    workout_set_mode(&w.settings, WORKOUT_MODE_INTERVALS);
    snap(fb, dir, "02_setup_intervals", &vm);
    workout_set_mode(&w.settings, WORKOUT_MODE_ZONE2);

    w.screen = SCREEN_EVENTS;
    snap(fb, dir, "03_events", &vm);
    vm.can_restore_events = true;
    vm.event_cursor = 7;
    vm.events_scroll = 2;
    snap(fb, dir, "03b_events_last", &vm);
    vm.can_restore_events = false;
    vm.event_cursor = vm.events_scroll = 0;

    w.screen = SCREEN_HISTORY;
    vm.history_view = HIST_VIEW_LIST;
    snap(fb, dir, "04_history", &vm);
    RideHistory saved = w.history;
    w.history = (RideHistory){0};
    snap(fb, dir, "04a_empty", &vm);
    w.history = saved;

    vm.history_view = HIST_VIEW_MONTH;
    vm.activity_metric = ACT_METRIC_TIME;
    snap(fb, dir, "04b_activity_month", &vm);

    vm.history_view = HIST_VIEW_GITHUB;
    vm.activity_metric = ACT_METRIC_KCAL;
    snap(fb, dir, "04c_activity_github", &vm);

    vm.hist_modal = HIST_MODAL_DAY_DETAIL;
    snap(fb, dir, "04d_day_detail", &vm);

    vm.hist_modal = HIST_MODAL_MANUAL_ENTRY;
    snap(fb, dir, "04e_manual_entry", &vm);

    vm.hist_modal = HIST_MODAL_NONE;
    vm.history_view = HIST_VIEW_LIST;
    w.screen = SCREEN_HEARTBEAT;
    snap(fb, dir, "05_heartbeat", &vm);
    IrCamera offline = {0};
    vm.camera = &offline;
    snap(fb, dir, "05b_idle", &vm);
    offline.reading.status = HR_DISCONNECTED;
    snap(fb, dir, "05c_disconnected", &vm);
    vm.camera = &cam;

    workout_start(&w, 1000);
    workout_tick(&w, 1000 + 305000ULL, 1760003600ULL);
    pulse_record(&w.pulse, &w.settings.profile, 122, w.total_active_ms);
    workout_tick(&w, 1000 + 425000ULL, 1760003720ULL);
    w.pulse.next_ms = 480000;
    w.can_undo_skip = true;
    w.undo_skip_until_ms = 430000;
    vm.now_ms = 426000;
    snap(fb, dir, "06c_stale", &vm);
    w.can_undo_skip = false;
    pulse_record(&w.pulse, &w.settings.profile, 125, w.total_active_ms);
    snap(fb, dir, "06_tracker", &vm);
    w.is_paused = true;
    snap(fb, dir, "06d_paused", &vm);
    w.is_paused = false;
    WorkoutState long_ride = w;
    long_ride.settings.profile.enabled = false;
    long_ride.phases[1].duration_ms = 7200000;
    long_ride.total_planned_ms = 7800000;
    long_ride.phase_remaining_ms = 7075000;
    vm.workout = &long_ride;
    snap(fb, dir, "06e_hours", &vm);
    long_ride.phases[1].type = PHASE_FAST;
    long_ride.settings.mode = WORKOUT_MODE_INTERVALS;
    long_ride.phase_remaining_ms = 3200;
    long_ride.total_sets = 5;
    long_ride.phases[1].set_num = 4;
    long_ride.end_confirm_pending = true;
    snap(fb, dir, "06f_countdown", &vm);
    vm.workout = &w;

    IrCamera test = {.running = true, .mode = IR_IMAGE, .selected = true,
                     .id = HidNpadIdType_Handheld, .fps = 25, .started_ms = vm.now_ms};
    vm.camera = &test;
    RidePulse saved_pulse = w.pulse;
    w.pulse = (RidePulse){.next_ms = 480000};
    snap(fb, dir, "06g_placement", &vm);
    test.reading.samples = 30;
    test.reading.status = HR_WAIT;
    test.quality = IR_DARK;
    snap(fb, dir, "06h_dark", &vm);
    test.reading.raw = 253;
    test.quality = IR_CLIPPED;
    snap(fb, dir, "06i_bright", &vm);
    test.reading.raw = 104;
    test.quality = IR_MOTION;
    snap(fb, dir, "06j_motion", &vm);
    test.quality = IR_FLAT;
    snap(fb, dir, "06k_weak", &vm);
    test.quality = IR_SLOW;
    snap(fb, dir, "06l_slow", &vm);
    test.quality = IR_VARYING;
    test.reading.status = HR_COLLECT;
    snap(fb, dir, "06m_collect", &vm);
    vm.camera = &cam;
    w.pulse = saved_pulse;
    w.pulse.accepted_ms = w.total_active_ms - 60000;
    cam.running = true;
    cam.quality = IR_VARYING;
    cam.reading.status = HR_STEADY;
    snap(fb, dir, "06b_tracker_pulse", &vm);
    cam.running = false;
    cam.reading.status = HR_OK;
    w.pulse = saved_pulse;
    cam.reading.bpm = w.pulse.bpm;
    cam.reading.last_ms = vm.now_ms;
    snap(fb, dir, "06n_release", &vm);

    workout_open_event(&w, vm.now_ms);
    vm.now_ms += 2500;
    snap(fb, dir, "07_sidequest", &vm);

    workout_close_event(&w, true, vm.now_ms);
    workout_request_end(&w, vm.now_ms, 1760003800ULL);
    workout_request_end(&w, vm.now_ms + 100, 1760003800ULL);
    snap(fb, dir, "08_summary", &vm);
    w.settings.events_enabled = false;
    w.settings.profile.enabled = false;
    if (!workout_start(&w, vm.now_ms)) { free(fb); return 1; }
    vm.now_ms += w.total_planned_ms;
    workout_tick(&w,vm.now_ms,1760007100ULL);
    vm.now_epoch_sec = 1760007100ULL;
    snap(fb, dir, "08b_finished", &vm);

    static Fitness f;
    vm.fit=&f;
    vm.activity=NULL;
    vm.now_epoch_sec=1797760800ULL;
    today=activity_date_from_epoch(vm.now_epoch_sec);
    f.today=f.day=activity_date_to_days(today);
    f.year=today.year; f.month=today.month;
    f.range=1; f.book.goal=740;
    vm.activity_year=today.year; vm.activity_month=today.month; vm.selected_date=today;
    workout_return_to_setup(&w);
    vm.hist_modal=HIST_MODAL_NONE;
    snap(fb,dir,"09_first_run",&vm);
    for(int i=0;i<330;i++) {
        FitDay *d=fit_day(&f.book,f.today-i,true);
        if(i%5!=2) d->kg10=783+i/5+(i*7%9);
        if(i%4==1) {d->rest=1;continue;}
        if(i%7==4) continue;
        d->seconds=60*(16+i*17%56);
        d->kcal10=2*d->seconds/3;
        d->record=i%41==3;
        d->completed=d->rides=1;
    }
    FitDay *d=fit_day(&f.book,f.today,true);
    d->seconds=1980; d->kcal10=2360; d->mood=4; d->effort=3;
    strcpy(d->note,"Easy pace after work. Good energy.");
    fit_day(&f.book,f.today+1,true)->plan=35;
    workout_return_to_setup(&w);
    vm.hist_modal=HIST_MODAL_NONE;
    snap(fb,dir,"10_today",&vm);
    f.modal=DAY_EDITOR; f.draft=*fit_day(&f.book,f.today,false);
    snap(fb,dir,"11_journal",&vm);
    f.modal=NONE_OPEN; f.tab=FIT_CALENDAR;
    snap(fb,dir,"12_calendar",&vm);
    f.tab=FIT_PROGRESS;
    snap(fb,dir,"13_trend",&vm);
    f.report=FIT_WEEKS; snap(fb,dir,"14_weeks",&vm);
    f.report=FIT_MONTH; snap(fb,dir,"15_month",&vm);
    f.report=FIT_YEAR; snap(fb,dir,"16_year",&vm);
    f.tab=FIT_PROFILE;
    snap(fb,dir,"17_profile",&vm);
    f.saved.active=1234000; f.modal=RESUME_RIDE;
    snap(fb,dir,"18_restore",&vm);
    f.tab=FIT_RIDE; f.modal=0;
    w.settings.profile.enabled=true;
    w.settings.mode=WORKOUT_MODE_ZONE2;
    w.settings.main_min=35;
    w.settings.warmup_half_min=10;
    w.settings.cooldown_half_min=10;
    w.settings.events_enabled=false;
    snap(fb,dir,"19_ride",&vm);
    workout_start(&w,vm.now_ms);
    f.session.ghost=2210;
    for(int i=0;i<21;i++) {
        vm.now_ms+=60000;
        workout_tick(&w,vm.now_ms,vm.now_epoch_sec);
        pulse_take_prompt(&w.pulse,w.total_active_ms);
        if(i==14 || i==15) continue;
        pulse_record(&w.pulse,&w.settings.profile,98+i+((i*3)%11),w.total_active_ms);
        fit_reading(&f.session,&w);
    }
    vm.now_ms+=12000;
    workout_tick(&w,vm.now_ms,vm.now_epoch_sec);
    cam=(IrCamera){0}; vm.camera=&cam;
    f.banner_until=vm.now_ms+3000;
    strcpy(f.banner,"20 min   Strong consistency!");
    snap(fb,dir,"20_riding",&vm);
    cam.running=true; cam.quality=IR_VARYING;
    cam.reading=(HeartReading){.status=HR_STEADY,.raw=124,.count=198,.samples=240,.confirmations=2};
    snap(fb,dir,"21_capture",&vm);
    cam.running=false;
    cam.reading.status=HR_OK;
    f.modal=RIDE_TOOLS; snap(fb,dir,"22_tools",&vm);
    f.modal=RATE_RIDE; f.choice=2; snap(fb,dir,"23_effort",&vm);
    f.modal=0; f.minimal=true;
    snap(fb,dir,"24_focus",&vm);
    f.minimal=false; vm.now_ms+=1110000;
    workout_tick(&w,vm.now_ms,vm.now_epoch_sec);
    pulse_take_prompt(&w.pulse,w.total_active_ms);
    snap(fb,dir,"24b_extend",&vm);
    vm.now_ms+=230000;
    workout_tick(&w,vm.now_ms,vm.now_epoch_sec);
    pulse_record(&w.pulse,&w.settings.profile,111,w.total_active_ms);
    fit_reading(&f.session,&w);
    pulse_take_prompt(&w.pulse,w.total_active_ms);
    snap(fb,dir,"25_cooldown",&vm);
    vm.now_ms+=300000;
    workout_tick(&w,vm.now_ms,vm.now_epoch_sec);
    snap(fb,dir,"26_results",&vm);
    f.modal=REFLECT; f.choice=3; snap(fb,dir,"27_reflect",&vm);
    free(fb);
    return 0;
}
'''


def render_all(out_dir):
    out_path = Path(out_dir)
    out_path.mkdir(parents=True, exist_ok=True)
    cc = os.environ.get("CC") or shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
    if not cc:
        raise RuntimeError("Host C compiler not found (set CC or install clang/gcc)")
    with tempfile.TemporaryDirectory(prefix="nxbike-screens-") as tmp:
        tmp_dir = Path(tmp)
        src = tmp_dir / "render_screens.c"
        exe = tmp_dir / "render_screens"
        src.write_text(HARNESS_C, encoding="utf-8")
        cmd = [
            cc, "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror",
            "-I" + str(ROOT / "tests/fakes"),
            "-I" + str(ROOT / "include"),
            str(src),
            str(ROOT / "source/ui.c"),
            str(ROOT / "source/fitness.c"),
            str(ROOT / "source/ui_font_aa.c"),
            str(ROOT / "source/activity.c"),
            str(ROOT / "source/workout.c"),
            str(ROOT / "source/calories.c"),
            str(ROOT / "source/heartrate.c"),
            "-lm", "-o", str(exe),
        ]
        subprocess.run(cmd, check=True)
        subprocess.run([str(exe), str(out_path)], check=True, timeout=15)
    return sorted(out_path.glob("*.ppm"))


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", default=str(ROOT / "build/screenshots"),
                        help="Output directory for rendered 1280x720 PPM screens")
    args = parser.parse_args(argv)
    files = render_all(args.out)
    print(f"Rendered {len(files)} screens into {args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
