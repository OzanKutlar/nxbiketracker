#include <switch.h>
#include "app.h"
#include "ui.h"
#include "workout.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *scenario;
static unsigned step, frames;
static u64 now_ns;
static bool lbl_active, psm_active, fb_active, fb_linear, touch_init;
static bool backlight_on = true;
static unsigned backlight_off_calls, backlight_on_calls;
static bool auto_sleep_disabled, playback_held;
static unsigned playback_starts, playback_stops, idle_reports, sleep_attempts;
static unsigned auto_sleep_disable_calls, auto_sleep_enable_calls;
static u32 *fb_pixels;
static bool last_frame_all_black;
static u32 last_frame_hash;

static bool audio_active, audio_started;
static unsigned audio_starts, audio_stops;
enum { MAX_AUDIO_QUEUE = 8, MAX_CUE_LOG = 32 };
static AudioOutBuffer *audio_queue[MAX_AUDIO_QUEUE];
static unsigned audio_queued, cue_count;
static char cue_log[MAX_CUE_LOG + 1];
static int cue_peaks[MAX_CUE_LOG];
static bool rumble_on;
static unsigned rumble_pulses, swkbd_calls;

static bool is(const char *name) { return strcmp(scenario, name) == 0; }

void randomGet(void *buffer, size_t size) {
    uint8_t *b = (uint8_t *)buffer;
    for (size_t i = 0; i < size; i++) b[i] = (uint8_t)(0x42u + i);
}

u64 armGetSystemTick(void) { return now_ns; }
u64 armTicksToNs(u64 ticks) { return ticks; }
void armDCacheFlush(void *buffer, size_t size) { assert(buffer && size > 0); }
Result svcSleepThread(s64 nanoseconds) { assert(nanoseconds > 0); return 0; }

int appletGetFocusState(void) {
    if (is("focus-loss-and-plus-guard") && (step == 5 || step == 6))
        return AppletFocusState_Background;
    return AppletFocusState_InFocus;
}
Result appletSetAutoSleepDisabled(bool disabled) {
    if (disabled && is("display-fallback") && ++sleep_attempts == 1) return 1;
    auto_sleep_disabled = disabled;
    if (disabled) auto_sleep_disable_calls++;
    else auto_sleep_enable_calls++;
    return 0;
}

Result appletSetMediaPlaybackState(bool active) {
    if (active) {
        assert(appletGetFocusState() == AppletFocusState_InFocus);
        ++playback_starts;
        if (is("display-fallback")) return 1;
    } else {
        assert(playback_held);
        ++playback_stops;
    }
    playback_held = active;
    return 0;
}

Result appletReportUserIsActive(void) {
    assert(appletGetFocusState() == AppletFocusState_InFocus);
    if (is("display-fallback")) assert(step == 2 || step == 4 || step == 6);
    if (is("screen-off-wake")) assert(step != 4 && step != 5);
    ++idle_reports;
    return 0;
}

bool appletMainLoop(void) {
    step++;
    if (!step) return true;
    if (is("dashboard")) { now_ns+=250000000; return step<29; }
    if (is("continue")) { now_ns+=250000000; return step<9; }
    if (is("quick-start")) { now_ns+=step==2 ? 610000000000ULL : 250000000ULL; return step<6; }
    if (is("display-fallback")) {
        now_ns += 5000000000ULL;
        return step < 8;
    }
    if (is("quest-cursor")) {
        now_ns += 200000000ULL;
        return step < 14;
    }
    if (is("list-swipe")) {
        now_ns += 40000000ULL;
        return step < 15;
    }
    if (is("pulse-isolation")) {
        now_ns += 100000000ULL;
        return step < 117;
    }
    if (is("pulse-success")) {
        now_ns += 100000000ULL;
        return step < 124;
    }
    if (is("assumed-hr-ride")) {
        now_ns += (step == 15) ? 180000000000ULL : 250000000ULL;
        return step < 18;
    }
    if (is("pulse-test") || is("pulse-touch")) {
        now_ns += 40000000ULL;
        return step < 15;
    }
    if (is("pulse-ride")) {
        now_ns += step == 9 ? 58000000000ULL : 500000000ULL;
        return step < 14;
    }
    if (is("setup-start-complete")) {
        if (step <= 4) now_ns += 100000000ULL;
        else if (step == 5) now_ns += 296000000000ULL; // 4m56s into 5m warm-up -> 4s left (ding!)
        else if (step == 6) now_ns += 1000000000ULL;   // 3s left (ding!)
        else if (step == 7) now_ns += 5000000000ULL;   // enters Zone 2 (phase change!)
        else now_ns += 100000000ULL;
        return step < 15;
    }
    if (is("pause-and-end-confirm")) {
        if (step == 6) now_ns += 6000000000ULL;        // 6s active while running
        else if (step == 8) now_ns += 5000000000ULL;   // 5s while paused (should not accrue)
        else if (step == 11) now_ns += 4500000000ULL;  // >4s timeout expires End confirm
        else now_ns += 500000000ULL;
        return step < 16;
    }
    if (is("side-quest-flow")) {
        if (step == 8) now_ns += 10000000000ULL;       // 10s into quest mini-timer
        else now_ns += 500000000ULL;
        return step < 17;
    }
    if (is("touch-setup-and-tracker")) {
        now_ns += 500000000ULL;
        return step < 18;
    }
    if (is("events-and-history-views")) {
        now_ns += 200000000ULL;
        return step < 12;
    }
    if (is("screen-off-wake")) {
        now_ns += 500000000ULL;
        return step < 10;
    }
    if (is("audio-error-silent") || is("audio-surround-6ch")) {
        now_ns += 500000000ULL;
        return step < 8;
    }
    if (is("focus-loss-and-plus-guard")) {
        if (step == 3) now_ns += 6000000000ULL;
        else if (step == 6) now_ns += 600000000000ULL;
        else now_ns += 500000000ULL;
        return step < 14;
    }
    if (is("touch-screenoff-and-stop-pulse")) {
        now_ns += 50000000ULL;
        return step < 8;
    }
    if (is("debounced-setup-save")) {
        if (step == 7) {
            FILE *f = fopen("test_data/settings.ini", "rb");
            assert(f != NULL);
            char buf[256] = {0};
            size_t n = fread(buf, 1, sizeof(buf) - 1, f);
            fclose(f);
            assert(n > 0 && strstr(buf, "main_min=47") != NULL);
            assert(frames < 6);
            return false;
        }
        now_ns += (step == 6) ? 600000000ULL : 100000000ULL;
        return true;
    }
    if (is("volume-preview-and-scaling")) {
        now_ns += 100000000ULL;
        return step < 10;
    }
    if (is("haptics-and-undo-skip")) {
        now_ns += 300000000ULL;
        return step < 10;
    }
    if (is("swkbd-edit-and-list-paging")) {
        now_ns += 100000000ULL;
        return step < 10;
    }
    if (is("touch-hold-repeat-and-mode-memory")) {
        now_ns += 150000000ULL;
        return step < 13;
    }
    if (is("assumed-hr-ride")) {
        assert(fake_ir_starts == 0);
        FILE *sf = fopen("test_data/settings.ini", "rb");
        assert(sf != NULL);
        char sbuf[512] = {0};
        size_t sn = fread(sbuf, 1, sizeof(sbuf) - 1, sf);
        fclose(sf);
        assert(sn > 0 && strstr(sbuf, "heartbeat=0") != NULL && strstr(sbuf, "default_bpm=121") != NULL);
        FILE *hf = fopen("test_data/history.csv", "rb");
        assert(hf != NULL);
        char hbuf[512] = {0};
        size_t hn = fread(hbuf, 1, sizeof(hbuf) - 1, hf);
        fclose(hf);
        assert(hn > 0 && strstr(hbuf, ",180,121,121,1") != NULL);
    }
    if (is("activity-grid-and-manual-log")) {
        now_ns += 200000000ULL;
        return step < 19;
    }
    now_ns += 250000000ULL;
    return step < 8;
}

void padConfigureInput(unsigned players, unsigned styles) {
    assert(players == 8 && styles == HidNpadStyleSet_NpadStandard);
}
void padInitializeDefault(PadState *pad) { (void)pad; }
void padUpdate(PadState *pad) { (void)pad; }

u64 padGetButtonsDown(const PadState *pad) {
    (void)pad;
    if(is("dashboard")) {
        const u64 keys[]={0,HidNpadButton_X,HidNpadButton_Right,HidNpadButton_Right,HidNpadButton_A,
            HidNpadButton_Y,HidNpadButton_Right,HidNpadButton_Right,HidNpadButton_ZR,
            HidNpadButton_R,HidNpadButton_R,HidNpadButton_Left,HidNpadButton_A,
            HidNpadButton_Right,HidNpadButton_Up,HidNpadButton_Up,HidNpadButton_A,
            HidNpadButton_ZR,HidNpadButton_R,HidNpadButton_Down,HidNpadButton_Down,
            HidNpadButton_Down,HidNpadButton_R,HidNpadButton_Down,HidNpadButton_Down,
            HidNpadButton_Down,HidNpadButton_A,HidNpadButton_B,HidNpadButton_Plus};
        return keys[step];
    }
    if(is("quick-start")) {
        const u64 keys[]={0,HidNpadButton_A,0,HidNpadButton_Down,HidNpadButton_Right,HidNpadButton_A};
        return keys[step];
    }
    if(is("continue")) {
        const u64 keys[]={0,HidNpadButton_A,HidNpadButton_A,HidNpadButton_B,HidNpadButton_B,
                          HidNpadButton_X,HidNpadButton_Right,HidNpadButton_A,HidNpadButton_B};
        return keys[step];
    }
    if(!step) return HidNpadButton_R; // Select Ride from Today before existing scenarios.
    if (is("display-fallback") && step == 2) return HidNpadButton_ZR;
    if (is("quest-cursor")) {
        if (step >= 2 && step <= 8) return HidNpadButton_Down;
        if (step == 9) return HidNpadButton_ZR;
        if (step == 10) return HidNpadButton_Minus;
        if (step == 11) return HidNpadButton_ZL;
        if (step == 12) return HidNpadButton_B;
    }
    if (is("pulse-isolation")) {
        if (step == 3) return HidNpadButton_A;
        if (step == 110) return HidNpadButton_B;
        if (step == 112) return HidNpadButton_ZR;
    }
    if (is("pulse-success")) {
        if (step == 3 || step == 5 || step == 7 || step == 9) return HidNpadButton_Right;
        if (step == 4 || step == 6 || step == 8) return HidNpadButton_Down;
        if (step == 10) return HidNpadButton_B;
        if (step == 11) return HidNpadButton_ZR;
        if (step == 120 || step == 122) return HidNpadButton_B;
    }
    if (is("pulse-test") || is("pulse-touch")) {
        if (step >= 2 && step <= 7) return HidNpadButton_Down;
        if (step == 8 || step == 9) return HidNpadButton_A;
        if (step == 11) return HidNpadButton_B;
        if (step == 13) return HidNpadButton_ZR;
    }
    if (is("pulse-ride")) {
        if (step == 6) return HidNpadButton_ZR;
        if (step == 7) return HidNpadButton_ZL;
        if (step == 12) return HidNpadButton_A;
    }
    if (is("assumed-hr-ride")) {
        if (step == 2 || step == 4 || step == 6 || step == 8) return HidNpadButton_Down;
        if (step == 3 || step == 5 || step == 7 || step == 9 || step == 10) return HidNpadButton_Right;
        if (step == 11 || step == 16 || step == 17) return HidNpadButton_B;
        if (step == 14) return HidNpadButton_ZR;
    }
    if (is("setup-start-complete")) {
        if (step == 2) return HidNpadButton_A; // Start Ride (default focus is START)
        if (step == 9 || step == 10) return HidNpadButton_R; // Confirm skip Zone 2 -> Cooldown
        if (step == 11 || step == 12) return HidNpadButton_R; // Confirm finish Cooldown -> Summary
    }
    if (is("pause-and-end-confirm")) {
        if (step == 2) return HidNpadButton_A; // Start Ride
        if (step == 7) return HidNpadButton_A; // Pause
        if (step == 9) return HidNpadButton_A; // Resume
        if (step == 10) return HidNpadButton_B; // End confirm #1 (will expire at step 11)
        if (step == 12) return HidNpadButton_B; // End confirm #1 again
        if (step == 13) return HidNpadButton_B; // End confirm #2 -> Summary
    }
    if (is("side-quest-flow")) {
        if (step == 2) return HidNpadButton_A; // Start Ride
        if (step == 3 || step == 4) return HidNpadButton_R; // Confirm skip Warm-up -> Zone 2
        if (step == 5) return HidNpadButton_Y; // Side-Quest Now
        if (step == 6) return HidNpadButton_R; // Reroll
        if (step == 7) return HidNpadButton_Y; // Start Mini-Timer
        if (step == 9) return HidNpadButton_X; // Reset Mini-Timer
        if (step == 10) return HidNpadButton_A; // Done - Resume
        if (step == 11 || step == 12) return HidNpadButton_R; // Confirm skip Zone 2 -> Cooldown
        if (step == 13 || step == 14) return HidNpadButton_R; // Confirm finish -> Summary
    }
    if (is("events-and-history-views")) {
        // Default focus is START (7). Down -> 8 (Events toggle), 9 (Freq), 10 (Customize Events).
        if (step == 2 || step == 3 || step == 4) return HidNpadButton_Down;
        if (step == 5) return HidNpadButton_A; // Open Events view
        if (step == 6) return HidNpadButton_X; // Reset defaults
        if (step == 7) return HidNpadButton_B; // Back to Setup
        if (step == 8 || step == 9) return HidNpadButton_Down; // -> 11 (Sound), 12 (History)
        if (step == 10) return HidNpadButton_A; // Open History view
    }
    if (is("screen-off-wake")) {
        if (step == 2) return HidNpadButton_A; // Start Ride
        if (step == 4) return HidNpadButton_X; // Screen Off
        if (step == 6) return HidNpadButton_B; // Any button wakes screen without triggering End
    }
    if (is("audio-error-silent") || is("audio-surround-6ch")) {
        if (step == 2) return HidNpadButton_A; // Start Ride
        if (step == 4 || step == 5) return HidNpadButton_R; // Confirm skip phase
    }
    if (is("focus-loss-and-plus-guard")) {
        if (step == 2) return HidNpadButton_A; // Start Ride
        if (step == 8) return HidNpadButton_A; // Resume after auto-pause
        if (step == 9 || step == 10) return HidNpadButton_Plus; // Guarded + confirm exit
    }
    if (is("touch-screenoff-and-stop-pulse")) {
        if (step == 2) return HidNpadButton_A; // Start IR test
        if (step == 4) return HidNpadButton_B; // Back to Setup
        if (step == 5) return HidNpadButton_ZR; // Start Ride
        if (step == 7) return HidNpadButton_A; // Wake screen without pausing
    }
    if (is("haptics-and-undo-skip")) {
        if (step == 2) return HidNpadButton_ZR;    // Start Ride
        if (step == 3 || step == 4) return HidNpadButton_R; // Confirm skip Warm-up -> Zone 2
        if (step == 6) return HidNpadButton_Minus; // Undo skip -> back to Warm-up
    }
    if (is("swkbd-edit-and-list-paging")) {
        if (step == 2) return HidNpadButton_A;     // Add event via swkbd (8 -> 9, auto-scrolls to 3)
        if (step == 6) return HidNpadButton_L;     // Page up (2 -> 0)
        if (step == 7) return HidNpadButton_R;     // Page down (0 -> 2)
        if (step == 8) return HidNpadButton_B;     // Back to Setup
    }
    if (is("activity-grid-and-manual-log")) {
        // Home screen launches in Monthly view by default!
        if (step == 2) return HidNpadButton_X;     // Home: Month -> GitHub
        if (step == 3) return HidNpadButton_Y;     // Home: Time -> Kcal
        if (step == 4) return HidNpadButton_X;     // Home: GitHub -> Month
        if (step == 6) return HidNpadButton_Y;     // Day Detail (on Home): Quick log 45m / 300 kcal
        if (step == 7) return HidNpadButton_A;     // Open Manual Entry
        if (step == 8) return HidNpadButton_Right; // Duration 45 -> 46
        if (step == 9) return HidNpadButton_Down;  // Focus -> Calories
        if (step == 10) return HidNpadButton_Right;// Calories 300 -> 310
        if (step == 11) return HidNpadButton_A;    // Save manual entry
        if (step == 12) return HidNpadButton_B;    // Close Day Detail (back to Home)
        if (step == 14) return HidNpadButton_Right;// Goals modal: Time goal 45 -> 50
        if (step == 15) return HidNpadButton_A;    // Save Goals
        if (step == 17) return HidNpadButton_B;    // Recent Rides -> Back to Home
    }
    return 0;
}

u64 padGetButtons(const PadState *pad) { (void)pad; return 0; }

void hidInitializeTouchScreen(void) { assert(!touch_init); touch_init = true; }

static size_t emit_touch(HidTouchScreenState *states, size_t count, u32 x, u32 y) {
    if (!states || count == 0) return 0;
    memset(states, 0, sizeof(*states));
    states[0].count = 1;
    states[0].touches[0].x = x;
    states[0].touches[0].y = y;
    return 1;
}

size_t hidGetTouchScreenStates(HidTouchScreenState *states, size_t count) {
    assert(touch_init);
    if (is("quest-cursor") && step == 1) return emit_touch(states,count,470,410);
    if (is("list-swipe")) {
        if (step == 1) return emit_touch(states, count, 470, 410);
        if (step == 3) return emit_touch(states, count, 700, 430);
        if (step == 4) return emit_touch(states, count, 700, 355);
        if (step == 5) return emit_touch(states, count, 700, 190);
        if (step == 6) return emit_touch(states, count, 700, 610);
        if (step == 8) return emit_touch(states, count, 200, 170);
        if (step == 9) return emit_touch(states, count, 1100, 600);
        if (step == 12) return emit_touch(states, count, 1100, 600);
    }
    if (is("pulse-touch") && step == 10) return emit_touch(states, count, 460, 600);
    if ((is("pulse-success") || is("pulse-isolation")) && step == 1) return emit_touch(states, count, 300, 452);
    if (is("assumed-hr-ride")) {
        if (step == 1) return emit_touch(states, count, 300, 452);
        if (step == 12 || step == 13) return emit_touch(states, count, 360, 452);
    }
    if (is("pulse-ride")) {
        if (step == 1) return emit_touch(states, count, 300, 452);
        if (step == 3) return emit_touch(states, count, 590, 186);
        if (step == 5) return emit_touch(states, count, 1100, 600);
    }
    if (is("touch-screenoff-and-stop-pulse")) {
        if (step == 1) return emit_touch(states, count, 300, 452); // Open Heartbeat
        if (step == 3) return emit_touch(states, count, 800, 600); // Tap Stop test
        if (step == 6) return emit_touch(states, count, 80, 35);   // Tap Screen Off pill
    }
    if (is("debounced-setup-save")) {
        if (step == 2 || step == 4) return emit_touch(states, count, 540, 190); // Tap main_min +
    }
    if (is("volume-preview-and-scaling")) {
        if (step == 2 || step == 4 || step == 6 || step == 8)
            return emit_touch(states, count, 185, 452); // Tap Sound right half: High->Off->Low->Med->High
    }
    if (is("activity-grid-and-manual-log")) {
        if (step == 5) return emit_touch(states, count, 900, 586);  // Tap Day Details right on Home Screen
        if (step == 13) return emit_touch(states, count, 1165, 146);// Tap Goals right on Home Screen
        if (step == 16) return emit_touch(states, count, 1100, 586);// Tap Recent Rides right on Home Screen
    }
    if (is("swkbd-edit-and-list-paging")) {
        if (step == 1) return emit_touch(states, count, 470, 410);  // Open Events
        if (step == 3) return emit_touch(states, count, 1080, 170); // Tap Edit on row 0
        if (step == 5) return emit_touch(states, count, 1160, 170); // Tap Del on row 0 (9 -> 8)
    }
    if (is("touch-hold-repeat-and-mode-memory")) {
        if (step >= 2 && step <= 6) return emit_touch(states, count, 540, 190); // Hold main_min + (600ms -> repeats)
        if (step == 8) return emit_touch(states, count, 420, 85);   // Tap Intervals tab (switches to 30m)
        if (step == 10) return emit_touch(states, count, 150, 85);  // Tap Zone 2 tab (restores remembered duration)
    }
    if (is("touch-setup-and-tracker")) {
        if (step == 2) return emit_touch(states, count, 420, 85);   // Tap Intervals tab
        if (step == 4) return emit_touch(states, count, 100, 132);  // Tap 30m preset
        if (step == 6) return emit_touch(states, count, 300, 595);  // Tap START FIT_RIDE
        if (step == 8) return emit_touch(states, count, 160, 540);  // Tap PAUSE
        if (step == 10) return emit_touch(states, count, 860, 540); // Tap SOUND mute
        if (step == 12) return emit_touch(states, count, 1100, 540);// Tap END FIT_RIDE #1
        if (step == 14) return emit_touch(states, count, 1100, 540);// Tap END FIT_RIDE #2
        if (step == 16) return emit_touch(states, count, 640, 585); // Tap NEW FIT_RIDE
    }
    return 0;
}

NWindow *nwindowGetDefault(void) { return (NWindow *)0x1; }
Result framebufferCreate(Framebuffer *fb, NWindow *win, u32 width, u32 height, u32 format, u32 num_fbs) {
    assert(fb && win && width == UI_WIDTH && height == UI_HEIGHT && format == PIXEL_FORMAT_RGBA_8888 && num_fbs >= 2);
    fb_pixels = calloc((size_t)width * height, sizeof(u32));
    assert(fb_pixels != NULL);
    fb->width = width;
    fb->height = height;
    fb->stride = width * 4;
    fb->buf = fb_pixels;
    fb_active = true;
    fb_linear = false;
    return 0;
}
Result framebufferMakeLinear(Framebuffer *fb) {
    assert(fb_active && fb && fb->buf == fb_pixels);
    fb_linear = true;
    return 0;
}
void framebufferClose(Framebuffer *fb) {
    assert(fb_active && fb && fb->buf == fb_pixels);
    free(fb_pixels);
    fb_pixels = NULL;
    fb->buf = NULL;
    fb_active = false;
    fb_linear = false;
}
void *framebufferBegin(Framebuffer *fb, u32 *out_stride) {
    assert(fb_active && fb_linear && fb && fb->buf && out_stride);
    *out_stride = fb->stride;
    return fb->buf;
}
void framebufferEnd(Framebuffer *fb) {
    assert(fb_active && fb && fb->buf);
    bool all_black = true;
    u32 hash = 2166136261u;
    size_t count = (size_t)fb->width * fb->height;
    for (size_t i = 0; i < count; i++) {
        u32 px = fb->buf[i];
        if (px & 0x00FFFFFFu) all_black = false;
        if ((i & 31u) == 0) hash = (hash ^ px) * 16777619u;
    }
    last_frame_all_black = all_black;
    last_frame_hash = hash;
    frames++;
}

Result lblInitialize(void) { assert(!lbl_active); lbl_active = true; backlight_on = true; return 0; }
void lblExit(void) { assert(lbl_active); lbl_active = false; }
Result lblSwitchBacklightOff(u64 fade_time) {
    (void)fade_time; assert(lbl_active); backlight_on = false; backlight_off_calls++; return 0;
}
Result lblSwitchBacklightOn(u64 fade_time) {
    (void)fade_time;
    assert(lbl_active);
    if (is("screen-off-wake") && step == 6) return 1;
    backlight_on = true;
    backlight_on_calls++;
    if (is("screen-off-wake")) assert(step == 7);
    return 0;
}

Result psmInitialize(void) { assert(!psm_active); psm_active = true; return 0; }
void psmExit(void) { assert(psm_active); psm_active = false; }
Result psmGetBatteryChargePercentage(u32 *out) { assert(psm_active && out); *out = 84; return 0; }
Result psmGetChargerType(PsmChargerType *out) { assert(psm_active && out); *out = PsmChargerType_Unconnected; return 0; }

Result audoutInitialize(void) {
    assert(!audio_active);
    if (is("audio-error-silent")) return 0x1234;
    audio_active = true;
    return 0;
}
void audoutExit(void) { assert(audio_active && !audio_started); audio_active = false; audio_queued = 0; }
Result audoutStartAudioOut(void) { assert(audio_active && !audio_started); audio_started = true; audio_starts++; return 0; }
Result audoutStopAudioOut(void) { assert(audio_started); audio_started = false; audio_stops++; return 0; }
u32 audoutGetSampleRate(void) { assert(audio_active); return 48000; }
u32 audoutGetChannelCount(void) { assert(audio_active); return is("audio-surround-6ch") ? 6u : 2u; }
PcmFormat audoutGetPcmFormat(void) { assert(audio_active); return PcmFormat_Int16; }

Result audoutAppendAudioOutBuffer(AudioOutBuffer *buffer) {
    assert(audio_started && buffer && buffer->buffer);
    assert((uintptr_t)buffer->buffer % 0x1000 == 0 && buffer->buffer_size % 0x1000 == 0);
    assert(audio_queued < MAX_AUDIO_QUEUE);
    unsigned ch = audoutGetChannelCount();
    unsigned frames_n = (unsigned)(buffer->data_size / (ch * sizeof(int16_t)));
    assert(buffer->data_size == (u64)frames_n * ch * sizeof(int16_t));
    const int16_t *pcm = (const int16_t *)buffer->buffer;
    int peak = 0;
    for (unsigned f = 0; f < frames_n; f++) {
        int16_t fl = pcm[f * ch];
        if (ch >= 2u) assert(fl == pcm[f * ch + 1]);
        int mag = fl < 0 ? -(int)fl : (int)fl;
        if (mag > peak) peak = mag;
        for (unsigned c = 2u; c < ch; c++) assert(pcm[f * ch + c] == 0);
    }
    if (ch > 2u) assert(peak >= 10000);
    char tag = '?';
    if (frames_n == 48000u * 350u / 1000u) tag = 'D';      // Ding
    else if (frames_n == 48000u * 160u / 1000u) tag = 'T'; // Soft tick
    else if (frames_n == 48000u * 740u / 1000u) tag = 'P'; // Phase change
    else if (frames_n == 48000u * 880u / 1000u) tag = 'E'; // Event chime
    else if (frames_n == 48000u * 920u / 1000u) tag = 'C'; // Complete
    if (cue_count < MAX_CUE_LOG) {
        cue_log[cue_count] = tag;
        cue_peaks[cue_count] = peak;
    }
    cue_count++;
    audio_queue[audio_queued++] = buffer;
    return 0;
}

Result hidInitializeVibrationDevices(HidVibrationDeviceHandle *handles, size_t total_handles,
                                     HidNpadIdType id, u32 style_tag) {
    (void)id;
    (void)style_tag;
    for (size_t i = 0; i < total_handles; i++) handles[i].id = (u32)(i + 1u);
    return 0;
}

Result hidSendVibrationValue(HidVibrationDeviceHandle handle, const HidVibrationValue *value) {
    assert(handle.id > 0u && value != NULL);
    assert(value->freq_low > 0.0f && value->freq_high > 0.0f);
    bool active = value->amp_low > 0.0f || value->amp_high > 0.0f;
    if (active && !rumble_on) rumble_pulses++;
    rumble_on = active;
    return 0;
}

Result swkbdCreate(SwkbdConfig *c, s32 reply_types) {
    (void)reply_types;
    assert(c != NULL);
    memset(c, 0, sizeof(*c));
    return 0;
}
void swkbdConfigMakePresetDefault(SwkbdConfig *c) { assert(c != NULL); }
void swkbdConfigSetHeaderText(SwkbdConfig *c, const char *str) { if (c) c->header = str; }
void swkbdConfigSetGuideText(SwkbdConfig *c, const char *str) { if (c) c->guide = str; }
void swkbdConfigSetInitialText(SwkbdConfig *c, const char *str) { if (c) c->initial = str; }
void swkbdConfigSetStringLenMax(SwkbdConfig *c, u32 value) { if (c) c->max_len = value; }
Result swkbdShow(SwkbdConfig *c, char *outstr, size_t outstr_size) {
    assert(c != NULL && outstr != NULL && outstr_size > 16);
    swkbd_calls++;
    if (swkbd_calls == 1)
        snprintf(outstr, outstr_size, "Plank \xE2\x80\x94 1.5 min");
    else
        snprintf(outstr, outstr_size, "Edited Stretch - 45 sec");
    return 0;
}
void swkbdClose(SwkbdConfig *c) { assert(c != NULL); }

Result audoutGetReleasedAudioOutBuffer(AudioOutBuffer **buffer, u32 *num_buffers) {
    assert(audio_active && buffer && num_buffers);
    if (audio_queued == 0) { *buffer = NULL; *num_buffers = 0; return 0; }
    *buffer = audio_queue[0];
    memmove(audio_queue, audio_queue + 1, (audio_queued - 1) * sizeof(audio_queue[0]));
    audio_queued--;
    *num_buffers = 1;
    return 0;
}

void workout_ui_test_record(const UiViewModel *vm, bool is_black) {
    if(!step && !is("setup-start-complete")) return;
    if (is_black) {
        printf("BLACK black=%d bl=%d hash=%08x\n", last_frame_all_black ? 1 : 0,
               backlight_on ? 1 : 0, (unsigned)last_frame_hash);
    } else if (vm && vm->workout) {
        const WorkoutState *w = vm->workout;
        const WorkoutPhase *p = workout_current_phase(w);
        const Fitness *f=vm->fit;
        if(is("dashboard")) {
            if(step==4) assert(fit_weight(&f->book,f->today)==701);
            if(step==8) assert(fit_find(&f->book,f->today+1)->plan==10);
            if(step==10) assert(f->tab==FIT_CALENDAR);
            if(step==17) {
                const FitDay *past=fit_find(&f->book,f->today-1);
                assert(past && past->kg10==700 && strstr(past->note,"Plank"));
            }
            if(step==21) assert(f->report==FIT_YEAR && f->tab==FIT_PROGRESS);
            if(step==27) assert(f->tab==FIT_TODAY && (f->book.flags&HIDE_KG));
        }
        if(is("quick-start")) {
            if(step==2) assert(f->session.last_ten==1 && w->total_active_ms==610000);
            if(step==5) assert(f->session.checks==1 && f->session.effort[0].value==4);
        }
        if(is("continue")) {
            if(step==1) assert(w->is_paused && w->total_active_ms>=610000 && f->session.checks==1);
            if(step==4) assert(w->history.count==1 && w->screen==SCREEN_SUMMARY);
            if(step==7) {
                assert(f->book.feedback[1].mood==4 && f->book.feedback[1].effort[0].value==4);
                assert(fit_find(&f->book,f->today)->rides==1);
            }
            if(step==8) assert(f->tab==FIT_TODAY && !f->modal);
        }
        if (is("quest-cursor")) {
            if (step == 8) assert(vm->event_cursor == 7 && vm->events_scroll == 2);
            if (step == 9) assert(!strcmp(w->event_pool.items[7],"Plank - 1.5 min"));
            if (step == 10) assert(vm->can_restore_events && w->event_pool.count == 7 && vm->event_cursor == 6);
            if (step == 11) assert(!vm->can_restore_events && w->event_pool.count == 8 &&
                                   !strcmp(w->event_pool.items[7],"Plank - 1.5 min"));
        }
        if (is("list-swipe")) {
            if (step < 12) assert(w->screen == SCREEN_EVENTS);
            else assert(w->screen == SCREEN_SETUP);
            if (step == 4) assert(vm->events_scroll == 1);
            if (step == 5) assert(vm->events_scroll == 2);
            if (step >= 6) assert(vm->events_scroll == 0);
        }
        if (is("pulse-touch") && (step == 9 || step == 10)) {
            assert(vm->camera->mode == IR_IMAGE);
        }
        if (is("pulse-isolation")) {
            if (step == 109) assert(vm->camera->reading.status == HR_OK && vm->camera->reading.bpm);
            if (step >= 110) assert(!vm->camera->reading.samples && !vm->camera->reading.bpm);
            assert(!w->pulse.readings && !w->pulse.covered_ms && w->pulse.kcal == 0);
        }
        if (is("pulse-success") && w->screen == SCREEN_SUMMARY) {
            assert(w->history.count == 1 && w->history.items[0].pulse.readings == 1);
            assert(w->history.items[0].pulse.kcal_tenths > 0);
        }
        if (is("assumed-hr-ride") && w->screen == SCREEN_SUMMARY) {
            assert(w->pulse.assumed && w->pulse.bpm == 121 && w->pulse.readings == 1);
            assert(w->history.count == 1 && w->history.items[0].pulse.readings == 1);
            assert(w->history.items[0].pulse.mean_bpm == 121 && w->history.items[0].pulse.kcal_tenths > 0);
        }
        if (is("focus-loss-and-plus-guard")) {
            if (step == 7) assert(w->is_paused && w->total_active_ms == 6500ULL);
            if (step == 9) assert(w->screen == SCREEN_TRACKER && w->is_running);
        }
        if (is("debounced-setup-save") && step == 4) {
            FILE *f = fopen("test_data/settings.ini", "rb");
            assert(f == NULL);
        }
        if (is("swkbd-edit-and-list-paging")) {
            if (step == 2) {
                assert(w->event_pool.count == 9 && vm->events_scroll == 3);
                assert(strcmp(w->event_pool.items[8], "Plank - 1.5 min") == 0);
            }
            if (step == 3) assert(strcmp(w->event_pool.items[3], "Edited Stretch - 45 sec") == 0);
            if (step == 5) assert(w->event_pool.count == 8 && vm->events_scroll == 2);
            if (step == 6) assert(vm->events_scroll == 0);
            if (step == 7) assert(vm->events_scroll == 2);
        }
        if (is("haptics-and-undo-skip")) {
            if (step == 3) assert(w->phase_index == 0 && w->skip_confirm_pending && !w->can_undo_skip);
            if (step == 4) assert(w->phase_index == 1 && w->can_undo_skip && !w->skip_confirm_pending);
            if (step == 6) assert(w->phase_index == 0 && !w->can_undo_skip);
        }
        printf("UI scr=%d mode=%d main=%u run=%d pause=%d evt=%d endc=%d snd=%d ph=%u/%u ptype=%d act=%llu prem=%llu qdone=%u qtmr=%u hist=%u nat=%d starts=%u ir=%d checks=%u hash=%08x\n",
               (int)w->screen, (int)w->settings.mode, (unsigned)w->settings.main_min,
               w->is_running ? 1 : 0, w->is_paused ? 1 : 0, w->is_event_active ? 1 : 0,
               w->end_confirm_pending ? 1 : 0, w->settings.sound_enabled ? 1 : 0,
               (unsigned)w->phase_index, (unsigned)w->phase_count,
               p ? (int)p->type : -1,
               (unsigned long long)(w->total_active_ms / 1000ULL),
               (unsigned long long)((w->phase_remaining_ms + 999ULL) / 1000ULL),
               (unsigned)w->completed_event_count,
               (unsigned)((w->quest_timer.remaining_ms + 999u) / 1000u),
               (unsigned)w->history.count,
               w->completed_naturally ? 1 : 0,
               fake_ir_starts, fake_ir_running ? 1 : 0, (unsigned)w->pulse.readings,
               (unsigned)last_frame_hash);
    }
    putchar('\x1e');
}

static uint32_t guide_pixels(const uint32_t *fb) {
    uint32_t hash = 0;
    for (unsigned y = 380; y < 480; ++y)
        for (unsigned x = 430; x < 1040; ++x)
            hash = hash * 31u + fb[y*UI_WIDTH+x];
    return hash;
}

static void test_thumb_guide(void) {
    WorkoutState w;
    workout_init(&w,1);
    w.settings.profile.enabled = true;
    assert(workout_start(&w, 1000));
    IrCamera cam = {.running = true, .mode = IR_IMAGE, .reading = {.status = HR_WAIT}};
    UiViewModel vm = {.workout = &w, .camera = &cam, .now_ms = 1000};
    uint32_t *fb = calloc(UI_WIDTH*UI_HEIGHT,sizeof(*fb));
    assert(fb);
    static const IrQuality states[] = {
        IR_SETTLING, IR_DARK, IR_CLIPPED, IR_MOTION, IR_FLAT, IR_SLOW, IR_VARYING
    };
    enum { N = sizeof(states)/sizeof(states[0]) };
    uint32_t seen[N];
    for (unsigned i = 0; i < N; ++i) {
        cam.quality = states[i];
        cam.reading.samples = i;
        cam.reading.raw = 100;
        ui_render_to_buffer(fb,UI_WIDTH,UI_HEIGHT,UI_WIDTH,&vm,NULL);
        seen[i] = guide_pixels(fb);
        for (unsigned j = 0; j < i; ++j) assert(seen[i] != seen[j]);
        assert(ui_hit_test(&vm,650,611,NULL) == UI_HIT_RIDE_PULSE);
    }
    cam.reading.status = HR_STEADY;
    ui_render_to_buffer(fb,UI_WIDTH,UI_HEIGHT,UI_WIDTH,&vm,NULL);
    uint32_t locking = guide_pixels(fb);
    assert(locking != seen[N-1] && w.pulse.readings == 0);
    cam.running = false;
    cam.reading.status = HR_OK;
    cam.reading.bpm = 120;
    cam.reading.last_ms = vm.now_ms;
    assert(pulse_record(&w.pulse,&w.settings.profile,120,w.total_active_ms));
    ui_render_to_buffer(fb,UI_WIDTH,UI_HEIGHT,UI_WIDTH,&vm,NULL);
    uint32_t release = guide_pixels(fb);
    assert(release != locking);
    vm.now_ms += 4100;
    ui_render_to_buffer(fb,UI_WIDTH,UI_HEIGHT,UI_WIDTH,&vm,NULL);
    assert(guide_pixels(fb) != release && w.pulse.readings == 1);
    assert(w.total_active_ms == 0 && !w.is_paused);
    free(fb);
    puts("guide OK");
}

static void test_motion(void) {
    enum { STRIDE = UI_WIDTH + 11 };
    u32 *pixels = calloc(STRIDE * UI_HEIGHT, sizeof(u32));
    assert(pixels);
    WorkoutState w;
    workout_init(&w, 1);
    UiViewModel vm = {.workout = &w, .setup_focus = SETUP_FOCUS_START, .now_ms = 100};
    UiAnimator anim = {0};
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(!anim.busy && anim.tab.value == 0 && anim.focus[SETUP_FOCUS_START].value == 1);
    vm.setup_focus = SETUP_FOCUS_MODE;
    w.settings.mode = WORKOUT_MODE_INTERVALS;
    vm.now_ms = 120;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.busy && anim.tab.value == 0);
    vm.now_ms = 215;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.tab.value > 0.49f && anim.tab.value < 0.51f);
    float partial = anim.tab.value;
    w.settings.mode = WORKOUT_MODE_ZONE2;
    vm.now_ms += 10;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.tab.value == partial);
    vm.now_ms += 200;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(!anim.busy && anim.tab.value == 0);
    assert(workout_start(&w, vm.now_ms));
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.busy);
    vm.now_ms += 500;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(!anim.busy && anim.red.value == 24 && anim.green.value == 56 && anim.blue.value == 100);
    workout_skip_phase(&w, vm.now_ms, 0);
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    vm.now_ms += 125;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.progress.value > 0 && anim.progress.value < anim.progress.target);
    uint64_t remaining = w.phase_remaining_ms;
    vm.now_ms += 1200;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(!anim.busy && anim.red.value == 16 && anim.green.value == 66 && anim.blue.value == 82);
    assert(anim.progress.value == anim.progress.target);
    assert(w.phase_remaining_ms == remaining);
    w.screen = SCREEN_EVENTS;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    vm.events_scroll = 1;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    vm.now_ms += 90;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.scroll.value > 0 && anim.scroll.value < 1);
    vm.now_ms = 0;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.scroll.value == 1 && !anim.busy);
    // Verify smooth pulse waveform fade-in (flatline -> wave) and fade-out (-> BPM text) on Tracker
    IrCamera cam = {.running = true, .selected = true, .mode = IR_IMAGE, .fps = 25, .quality = IR_DARK};
    w.settings.profile = (PulseProfile){.enabled = true, .formula = FORMULA_MALE, .age = 34, .kg = 76};
    assert(workout_start(&w, 100));
    vm.camera = &cam;
    vm.now_ms = 100;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.busy && anim.pulse.value == 0.0f && anim.pulse.target == 1.0f);
    vm.now_ms = 475;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.busy && anim.pulse.value > 0.45f && anim.pulse.value < 0.55f);
    vm.now_ms = 860;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.pulse.value == 1.0f);

    cam.quality = IR_VARYING;
    for (unsigned t = 0; t < 12000; t += 40) {
        float v = 100.0f + ((t % 520) < 260 ? 1.2f : -1.2f);
        heart_feed(&cam.reading, t, v);
    }
    cam.running = false;
    cam.reading.status = HR_OK;
    cam.reading.bpm = 115;
    pulse_record(&w.pulse, &w.settings.profile, 115, 10000);
    vm.now_ms = 1000;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.busy && anim.pulse.target == 0.0f);
    vm.now_ms = 1325;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.busy && anim.pulse.value > 0.45f && anim.pulse.value < 0.55f);
    vm.now_ms = 1700;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.pulse.value == 0.0f);

    // Verify screen-enter lift & background fade on returning to Setup, then grid/metric/selection/modal/toast animations
    w.screen = SCREEN_SETUP;
    vm.home_github_mode = false;
    vm.activity_year = 2025;
    vm.activity_month = 10;
    vm.selected_date = (ActivityDate){2025, 10, 8};
    vm.now_ms = 2000;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.busy && anim.screen_enter.value == 0.0f && anim.grid_morph.value == 0.0f);
    vm.now_ms = 2120;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.screen_enter.value > 0.5f && anim.screen_enter.value < 1.0f);
    vm.now_ms = 2550;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(!anim.busy && anim.screen_enter.value == 1.0f && anim.grid_morph.value == 0.0f);

    // Verify Month (default) <-> GitHub contribution grid morph + sliding view pill
    vm.home_github_mode = true;
    vm.now_ms = 2566;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.busy && anim.grid_morph.target == 1.0f && anim.home_vtab.target == 1.0f);
    vm.now_ms = 2806;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.grid_morph.value > 0.45f && anim.grid_morph.value < 0.55f);
    assert(anim.home_vtab.value == 1.0f);
    vm.now_ms = 3100;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(!anim.busy && anim.grid_morph.value == 1.0f && anim.has_sel_pos);

    // Verify smooth Time <-> Kcal metric cross-fade + gliding selection halo + modal + toast fade
    float old_sx = anim.sel_x.value, old_sy = anim.sel_y.value;
    vm.activity_metric = ACT_METRIC_KCAL;
    vm.selected_date = (ActivityDate){2025, 10, 15};
    snprintf(vm.status_toast, sizeof(vm.status_toast), "Saved daily goals");
    vm.now_ms = 3116;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.busy && anim.act_metric.target == 1.0f && anim.toast_anim.target == 1.0f);
    vm.now_ms = 3200;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.sel_x.value != old_sx || anim.sel_y.value != old_sy);
    assert(anim.toast_anim.value > 0.2f && anim.toast_anim.value < 1.0f);
    vm.now_ms = 3420;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(!anim.busy && anim.act_metric.value == 1.0f && anim.toast_anim.value == 1.0f);
    vm.status_toast[0] = '\0';
    vm.hist_modal = HIST_MODAL_DAY_DETAIL;
    vm.now_ms = 3440;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.busy && anim.modal_anim.value == 0.0f && anim.last_toast[0] != '\0');
    vm.now_ms = 3560;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.modal_anim.value > 0.4f && anim.toast_anim.value < 0.8f);
    vm.now_ms = 3720;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(!anim.busy && anim.modal_anim.value == 1.0f && anim.toast_anim.value == 0.0f && anim.last_toast[0] == '\0');
    vm.hist_modal = HIST_MODAL_NONE;
    vm.home_github_mode = false;
    vm.activity_metric = ACT_METRIC_TIME;

    // Verify 3-way History tab slider
    w.screen = SCREEN_HISTORY;
    vm.history_view = HIST_VIEW_LIST;
    vm.now_ms = 3740;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.hist_tab.value == 0.0f);
    vm.history_view = HIST_VIEW_GITHUB;
    vm.now_ms = 3760;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    vm.now_ms = 3870;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.hist_tab.value > 0.5f && anim.hist_tab.value < 2.0f);
    vm.now_ms = 4020;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(!anim.busy && anim.hist_tab.value == 2.0f);
    vm.history_view = HIST_VIEW_LIST;

    // Render Heartbeat screen with populated waveform to exercise single-pass AA trace
    cam.running = true;
    w.screen = SCREEN_HEARTBEAT;
    vm.now_ms = 4000;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    for (int y = 0; y < UI_HEIGHT; ++y)
        for (int x = UI_WIDTH; x < STRIDE; ++x) assert(pixels[y * STRIDE + x] == 0);
    w.screen = SCREEN_SUMMARY;
    vm.now_ms += 20;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.busy && anim.results.value == 0);
    vm.now_ms += 400;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(anim.busy && anim.results.value > 0 && anim.results.value < 1);
    vm.now_ms += 400;
    ui_render_to_buffer(pixels, UI_WIDTH, UI_HEIGHT, STRIDE, &vm, &anim);
    assert(!anim.busy && anim.results.value == 1);
    free(pixels);
    puts("motion OK");
}

static void test_ui_targets(void) {
    WorkoutState w;
    workout_init(&w, 2);
    UiViewModel vm = {.workout = &w};
    unsigned row = 0;
    w.screen = SCREEN_EVENTS;
    assert(ui_hit_test(&vm,870,600,NULL) == UI_HIT_NONE);
    vm.can_restore_events = true;
    assert(ui_hit_test(&vm,870,600,NULL) == UI_HIT_EVENTS_UNDO);
    vm.can_restore_events = false;
    w.screen = SCREEN_SETUP;
    assert(ui_hit_test(&vm, 540, 190, &row) == UI_HIT_STEP_PLUS && row == 0);
    assert(ui_hit_test(&vm, 540, 225, &row) == UI_HIT_NONE);
    assert(ui_hit_test(&vm, 540, 265, &row) == UI_HIT_STEP_PLUS && row == 3);
    w.settings.mode = WORKOUT_MODE_INTERVALS;
    assert(ui_hit_test(&vm, 540, 220, &row) == UI_HIT_STEP_PLUS && row == 1);
    assert(ui_hit_test(&vm, 540, 265, &row) == UI_HIT_STEP_PLUS && row == 2);
    w.settings.events_enabled = false;
    assert(ui_hit_test(&vm, 300, 410, NULL) == UI_HIT_NONE);
    assert(ui_hit_test(&vm, 470, 410, NULL) == UI_HIT_NONE);
    assert(ui_hit_test(&vm, 90, 452, NULL) == UI_HIT_TOGGLE_SOUND);
    assert(ui_hit_test(&vm, 185, 452, NULL) == UI_HIT_CYCLE_SOUND_VOL);
    assert(ui_hit_test(&vm, 300, 452, NULL) == UI_HIT_HEARTBEAT);
    assert(ui_hit_test(&vm, 360, 452, NULL) == UI_HIT_TOGGLE_HEARTBEAT);
    assert(ui_hit_test(&vm, 470, 452, NULL) == UI_HIT_TOGGLE_HAPTICS);
    // Live Home Screen activity grid controls (Monthly default)
    vm.activity_year = 2025; vm.activity_month = 10;
    assert(ui_hit_test(&vm, 995, 92, NULL) == UI_HIT_HIST_TAB_GITHUB);
    assert(ui_hit_test(&vm, 1175, 92, NULL) == UI_HIT_ACT_METRIC_KCAL);
    assert(ui_hit_test(&vm, 880, 235, &row) == UI_HIT_ACT_CELL);
    assert(ui_hit_test(&vm, 700, 586, NULL) == UI_HIT_ACT_LOG_ENTRY);
    assert(ui_hit_test(&vm, 900, 586, NULL) == UI_HIT_ACT_DAY_DETAILS);
    assert(ui_hit_test(&vm, 1100, 586, NULL) == UI_HIT_OPEN_HISTORY);
    w.settings.events_enabled = true;
    assert(workout_start(&w, 0));
    assert(ui_hit_test(&vm, 80, 35, NULL) == UI_HIT_TRACKER_SCREEN_OFF);
    assert(ui_hit_test(&vm, 580, 545, NULL) == UI_HIT_TRACKER_SKIP);
    workout_skip_phase(&w, 0, 0);
    assert(ui_hit_test(&vm, 580, 545, NULL) == UI_HIT_TRACKER_EVENT);
    workout_open_event(&w, 1);
    assert(ui_hit_test(&vm, 80, 35, NULL) == UI_HIT_NONE);
    assert(ui_hit_test(&vm, 1100, 545, NULL) == UI_HIT_NONE);
    assert(ui_hit_test(&vm, 640, 470, NULL) == UI_HIT_QUEST_PRESET_45);
    w.screen = SCREEN_HISTORY;
    assert(ui_list_stride(&w, 200, 350) == 0);
    w.history.count = 12;
    assert(ui_list_stride(&w, 200, 350) > 0 && !ui_list_stride(&w, 200, 600));
    assert(ui_hit_test(&vm, 1020, 98, NULL) == UI_HIT_HIST_TAB_MONTH);
    assert(ui_hit_test(&vm, 1150, 98, NULL) == UI_HIT_HIST_TAB_GITHUB);
    vm.history_view = HIST_VIEW_MONTH;
    vm.activity_year = 2025; vm.activity_month = 10;
    assert(ui_hit_test(&vm, 120, 230, NULL) == UI_HIT_ACT_METRIC_TIME);
    assert(ui_hit_test(&vm, 300, 230, NULL) == UI_HIT_ACT_METRIC_KCAL);
    assert(ui_hit_test(&vm, 750, 210, &row) == UI_HIT_ACT_CELL);
    vm.hist_modal = HIST_MODAL_DAY_DETAIL;
    assert(ui_hit_test(&vm, 350, 590, NULL) == UI_HIT_DAY_ADD);
    assert(ui_hit_test(&vm, 900, 590, NULL) == UI_HIT_DAY_CLOSE);
    vm.hist_modal = HIST_MODAL_MANUAL_ENTRY;
    assert(ui_hit_test(&vm, 955, 290, &row) == UI_HIT_MANUAL_PLUS && row == MANUAL_ROW_DURATION);
    assert(ui_hit_test(&vm, 860, 575, NULL) == UI_HIT_MANUAL_SAVE);
    vm.hist_modal = HIST_MODAL_GOALS;
    assert(ui_hit_test(&vm, 915, 285, &row) == UI_HIT_GOALS_PLUS && row == GOALS_ROW_TIME);
    assert(ui_hit_test(&vm, 820, 480, NULL) == UI_HIT_GOALS_SAVE);
    vm.hist_modal = HIST_MODAL_NONE;
    vm.history_view = HIST_VIEW_LIST;
    w.screen = SCREEN_HEARTBEAT;
    assert(ui_hit_test(&vm, 80, 600, NULL) == UI_HIT_TEST_PULSE);
    assert(ui_hit_test(&vm, 580, 600, NULL) == UI_HIT_TEST_PULSE);
    assert(ui_hit_test(&vm, 1100, 600, NULL) == UI_HIT_SUBVIEW_BACK);
    assert(ui_hit_test(&vm, 150, 185, &row) == UI_HIT_PROFILE_PLUS && row == PROFILE_CHECKS);
    assert(ui_hit_test(&vm, 500, 245, &row) == UI_HIT_PROFILE_PLUS && row == PROFILE_FORMULA);
    assert(ui_hit_test(&vm, 590, 375, &row) == UI_HIT_PROFILE_PLUS && row == PROFILE_DEFAULT_HR);
    assert(ui_hit_test(&vm, 800, 600, NULL) == UI_HIT_NONE);
    IrCamera cam = {.running = true};
    vm.camera = &cam;
    assert(ui_hit_test(&vm, 800, 600, NULL) == UI_HIT_STOP_PULSE);
    vm.camera = NULL;
    w.screen = SCREEN_SUMMARY;
    w.completed_event_count = 8;
    assert(ui_list_stride(&w, 600, 425) > 0 && !ui_list_stride(&w, 600, 585));
    puts("targets OK");
}

int main(int argc, char **argv) {
    assert(argc == 2);
    scenario = argv[1];
    if (is("guide")) { test_thumb_guide(); return 0; }
    if (is("motion")) { test_motion(); return 0; }
    if (is("targets")) { test_ui_targets(); return 0; }
    step=~0u;
    int rc = app_run();
    assert(!lbl_active && !psm_active && !fb_active);
    assert(!fake_ir_open && !fake_ir_running);
    assert(!audio_active && !audio_started);
    assert(!rumble_on);
    assert(backlight_on);
    assert(!auto_sleep_disabled && !playback_held);
    if (is("display-fallback")) {
        assert(playback_starts == 3 && playback_stops == 0 && idle_reports == 3);
        assert(sleep_attempts == 2 && auto_sleep_enable_calls == 1);
    } else {
        assert(playback_starts == playback_stops);
    }
    if (is("focus-loss-and-plus-guard") || is("screen-off-wake"))
        assert(playback_starts == 2 && idle_reports >= 2);
    if (is("pulse-isolation")) assert(playback_starts >= 2);
    if (is("side-quest-flow") || is("pause-and-end-confirm")) assert(playback_starts == 1);
    if (is("pulse-success")) assert(fake_ir_starts == 1);
    assert(frames > 0);
    if (is("screen-off-wake") || is("touch-screenoff-and-stop-pulse"))
        assert(backlight_off_calls == 1 && backlight_on_calls == 1);
    if (is("setup-start-complete")) assert(auto_sleep_disable_calls == 1 && auto_sleep_enable_calls == 1);
    if (is("focus-loss-and-plus-guard")) {
        assert(step == 10);
        FILE *f = fopen("test_data/resume.bin","rb");
        FitCheckpoint p;
        assert(f && fread(&p,1,sizeof(p),f)==sizeof(p));
        fclose(f);
        assert(p.active/1000==7);
        assert(!fopen("test_data/history.csv","rb"));
    }
    if (is("volume-preview-and-scaling")) {
        assert(cue_count == 3);
        assert(cue_peaks[0] >= 2500 && cue_peaks[0] < cue_peaks[1]);
        assert(cue_peaks[1] < cue_peaks[2] && cue_peaks[2] >= 10500);
    }
    if (is("haptics-and-undo-skip")) assert(rumble_pulses >= 2);
    if (is("swkbd-edit-and-list-paging")) assert(swkbd_calls == 2);
    if (is("activity-grid-and-manual-log")) {
        FILE *af = fopen("test_data/activity.csv", "rb");
        assert(af != NULL);
        char abuf[512] = {0};
        size_t an = fread(abuf, 1, sizeof(abuf) - 1, af);
        fclose(af);
        assert(an > 0 && strstr(abuf, "version=1") != NULL);
        assert(strstr(abuf, ",45,3000") != NULL && strstr(abuf, ",46,3100") != NULL);
        FILE *sf = fopen("test_data/settings.ini", "rb");
        assert(sf != NULL);
        char sbuf[512] = {0};
        size_t sn = fread(sbuf, 1, sizeof(sbuf) - 1, sf);
        fclose(sf);
        assert(sn > 0 && strstr(sbuf, "daily_time_goal_min=50") != NULL);
    }
    printf("CUES n=%u seq=%s\n", cue_count, cue_log);
    putchar('\x1e');
    return rc;
}
