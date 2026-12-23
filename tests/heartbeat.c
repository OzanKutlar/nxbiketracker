#include <assert.h>
#include <math.h>
#include <string.h>
#include "ir_camera.h"
#include "storage.h"

static u64 now_ms;
u64 armGetSystemTick(void) { return now_ms * 1000000ULL; }
u64 armTicksToNs(u64 ticks) { return ticks; }

static void test_signal(void) {
    const unsigned rates[] = {42, 48, 62, 75, 96, 120, 154, 180, 202};
    for (unsigned k = 0; k < sizeof(rates) / sizeof(rates[0]); k++) {
        HeartReading h = {0};
        // Uneven arrival times, drift and small high-frequency noise.
        for (unsigned t = 0; t < 13000; t += 25 + t % 13) {
            double phase = 6.283185307 * rates[k] * t / 60000.0;
            heart_feed(&h, t, (float)(90 + 0.0002 * t + sin(phase) + 0.07 * sin(9 * phase)));
        }
        assert(h.status == HR_OK && h.bpm + 3 >= rates[k] && h.bpm <= rates[k] + 3);
    }
    HeartReading too_fast = {0};
    for (unsigned t = 0; t < 14000; t += 40)
        heart_feed(&too_fast, t, 70 + (float)sin(6.283185307 * t / 240));
    assert(!too_fast.bpm);
    HeartReading flat = {0}, noise = {0}, dropout = {0};
    uint32_t seed = 33;
    for (unsigned t = 0; t < 15000; t += 40) {
        seed = seed * 1664525u + 1013904223u;
        heart_feed(&flat, t, 40);
        heart_feed(&noise, t, 90.0f + (seed >> 24) * 0.01f);
        heart_feed(&dropout, t, t % 3000 < 200 ? 0 : 80 + (float)sin(t / 100.0));
    }
    assert(!flat.bpm && !noise.bpm && !dropout.bpm);
    heart_feed(&flat, 16000, NAN);
    assert(!flat.count && !flat.bpm);
}

static IrCamera scan_until_done(unsigned mode, unsigned limit_ms) {
    IrCamera cam = {0};
    now_ms = 0;
    fake_ir_mode = mode;
    ir_begin(&cam, now_ms);
    for (; now_ms <= limit_ms && cam.running; now_ms += 40) ir_poll(&cam, now_ms);
    return cam;
}

static IrCamera scan(unsigned mode) {
    IrCamera cam = scan_until_done(mode, 30000);
    assert(!fake_ir_running && !fake_ir_open && !cam.running);
    return cam;
}

static void test_camera(void) {
    IrCamera cam = {0};
    for (unsigned mode = 0; mode <= FAKE_RUN_FAIL; ++mode) {
        cam = scan_until_done(mode, 25000);
        const HeartReading *h = &cam.reading;
        if (mode == FAKE_NO_SIGNAL) {
            assert(cam.running && fake_ir_running && fake_ir_open && !h->bpm);
            ir_cancel(&cam);
            assert(!cam.running && !fake_ir_running && !fake_ir_open && h->status == HR_CANCELLED);
            continue;
        }
        assert(!fake_ir_open && !fake_ir_running && !cam.running);
        if (mode == FAKE_OK) assert(h->status == HR_OK && h->bpm >= 118 && h->bpm <= 122);
        else assert(!h->bpm);
        if (mode == FAKE_MISSING) assert(h->status == HR_UNAVAILABLE);
        if (mode == FAKE_FROZEN) assert(h->samples == 1 && h->status == HR_STALLED);
        if (mode == FAKE_INIT_FAIL) assert(h->status == HR_ERROR && h->error == 0x100);
        if (mode == FAKE_DISCONNECT || mode == FAKE_RUN_FAIL) assert(h->status == HR_NO_FRAMES && h->error);
    }
    fake_ir_mode = FAKE_OK;
    ir_begin(&cam, 0);
    ir_begin(&cam, 20);
    ir_cancel(&cam);
    ir_cancel(&cam);
    assert(!fake_ir_open && !fake_ir_running && cam.reading.status == HR_CANCELLED);
}

static void test_trace(void) {
    HeartReading weak = {0}, flat = {0};
    float wave[100];
    assert(!heart_wave(&weak, wave, 100));
    for (unsigned t = 0; t < 12000; t += 40) {
        if (t > 4000 && t < 4160) continue; // One delayed frame.
        heart_feed(&weak, t, (float)(150 + 0.001 * t + 0.06 * sin(6.283185307 * t / 800)));
        heart_feed(&flat, t, 87.03f);
        if (t == 600) assert(heart_wave(&weak, wave, 100) >= 6);
    }
    assert(weak.status == HR_OK && weak.bpm >= 74 && weak.bpm <= 76);
    assert(heart_wave(&weak, wave, 100) == 100);
    float high = 0, low = 0;
    for (unsigned i = 0; i < 100; ++i) {
        if (wave[i] > high) high = wave[i];
        if (wave[i] < low) low = wave[i];
    }
    assert(high > 0.03f && low < -0.03f && high < 0.1f && low > -0.1f);
    assert(heart_wave(&flat, wave, 100) == 100 && !flat.bpm);
    for (unsigned i = 0; i < 100; ++i) assert(wave[i] == 0);
}

static void test_noisy_signal(void) {
    const unsigned rates[] = {62, 75, 96, 120, 180, 202};
    for (unsigned i = 0; i < sizeof(rates) / sizeof(rates[0]); ++i) {
        unsigned accepted = 0;
        for (unsigned run = 0; run < 16; ++run) {
            HeartReading h = {0};
            uint32_t seed = run + 33;
            for (unsigned t = 0; t < 15000; t += 40) {
                seed = seed * 1664525u + 1013904223u;
                double noise = (double)(seed >> 16) / 32768.0 - 1;
                double phase = 6.283185307 * t * rates[i] / 60000.0;
                heart_feed(&h, t, (float)(100 + 0.0004 * t + 0.10 * (sin(phase) + noise)));
            }
            if (!h.bpm) continue;
            assert(h.bpm + 3 >= rates[i] && h.bpm <= rates[i] + 3);
            ++accepted;
        }
        assert(accepted >= 12);
    }
}

static void test_contact(void) {
    IrCamera cam = scan(FAKE_COVER);
    assert(cam.mode == IR_IMAGE);
    assert(cam.reading.status == HR_OK && cam.reading.bpm >= 118 && cam.reading.bpm <= 122);
    assert(cam.fps == 25 && !cam.clipped_pct && cam.grid[49] == 100);
    assert(cam.reading.samples > 120);

    // Continuous check keeps running without timing out when no pulse is present.
    cam = scan_until_done(FAKE_CONSTANT, 30000);
    assert(cam.running && cam.mode == IR_IMAGE && cam.quality == IR_FLAT);
    assert(!cam.reading.bpm && fabs(cam.reading.raw - 92.5) < 0.01);
    ir_cancel(&cam);
    assert(!cam.running && !fake_ir_open);

    cam = scan_until_done(FAKE_WHITE, 30000);
    assert(cam.running && !cam.reading.bpm && cam.quality == IR_CLIPPED);
    assert(cam.clipped_pct == 100 && cam.reading.raw == 255);
    for (unsigned i = 0; i < 50; ++i) assert(cam.grid[i] == 255);
    ir_cancel(&cam);

    cam = scan_until_done(FAKE_BLACK, 30000);
    assert(cam.running && cam.quality == IR_DARK && !cam.reading.bpm);
    ir_cancel(&cam);

    cam = scan_until_done(FAKE_NO_SIGNAL, 30000);
    assert(cam.running && cam.quality == IR_FLAT && !cam.reading.bpm);
    assert(cam.reading.raw == 100 && cam.mode == IR_IMAGE);
    ir_cancel(&cam);

    cam = scan_until_done(FAKE_NOISY_ROOM, 30000);
    assert(cam.running && cam.quality == IR_MOTION && !cam.reading.bpm);
    ir_cancel(&cam);

    cam = scan_until_done(FAKE_SLOW_FRAMES, 30000);
    assert(cam.running && cam.quality == IR_SLOW && cam.fps < 8 && !cam.reading.bpm);
    ir_cancel(&cam);

    cam = scan(FAKE_ADAPT_DARK);
    assert(cam.reading.status == HR_OK && cam.reading.bpm >= 118 && cam.reading.bpm <= 122);
    assert(cam.adjustments >= 1 && cam.exposure_idx > 1);
    cam = scan(FAKE_ADAPT_BRIGHT);
    assert(cam.reading.status == HR_OK && cam.reading.bpm >= 118 && cam.reading.bpm <= 122);
    assert(cam.adjustments == 1 && cam.exposure_idx == 0);
    cam = scan(FAKE_EDGE_CLIP);
    assert(cam.reading.status == HR_OK && cam.reading.bpm >= 118 && cam.reading.bpm <= 122);
    assert(cam.clipped_pct > 30 && cam.clipped_pct < 55);

    // Waiting 18s before placing finger must still detect BPM once finger lands.
    cam = scan_until_done(FAKE_DELAYED_FINGER, 35000);
    assert(!cam.running && !fake_ir_open && !fake_ir_running);
    assert(cam.reading.status == HR_OK && cam.reading.bpm >= 118 && cam.reading.bpm <= 122);
    assert(cam.exposure_idx <= 1);
}

static void test_discovery(void) {
    const unsigned modes[] = {FAKE_OK, FAKE_PAIRED, FAKE_PLAYER_TWO, FAKE_DELAYED_PAD, FAKE_SLOW, FAKE_WAKING};
    for (unsigned i = 0; i < sizeof(modes) / sizeof(modes[0]); ++i) {
        unsigned mode = modes[i];
        IrCamera cam = scan(mode);
        assert(cam.reading.status == HR_OK && cam.reading.samples > 120 && !cam.reading.error);
        assert(cam.mode == IR_IMAGE);
        assert(cam.id == (mode == FAKE_PLAYER_TWO ? HidNpadIdType_No2 :
                          mode == FAKE_PAIRED ? HidNpadIdType_No1 : HidNpadIdType_Handheld));
    }
    assert(scan(FAKE_FW).reading.status == HR_FIRMWARE);
    assert(scan(FAKE_UNSUPPORTED).reading.status == HR_UNSUPPORTED);
    assert(scan(FAKE_LOST).reading.status == HR_DISCONNECTED);
    assert(scan(FAKE_MISSING).reading.status == HR_UNAVAILABLE);
}

static void test_startup(void) {
    IrCamera cam = scan(FAKE_NO_FRAMES);
    assert(cam.mode == IR_IMAGE && cam.reading.status == HR_NO_FRAMES && cam.reading.error == 0x303);
    assert(cam.selected && !cam.reading.samples && !cam.reading.bpm);
    cam = scan(FAKE_RUN_FAIL);
    assert(cam.reading.status == HR_NO_FRAMES && cam.reading.error == 0x202);
    fake_ir_mode = FAKE_MISSING;
    ir_begin(&cam, 0);
    assert(cam.running && !cam.processor_started);
    ir_cancel(&cam);
    assert(!fake_ir_open && !fake_ir_running);
    fake_ir_mode = FAKE_OK;
    ir_begin(&cam, 0);
    assert(cam.running && cam.mode == IR_IMAGE && cam.processor_started);
    ir_cancel(&cam);
    assert(!fake_ir_open && !fake_ir_running);
}

static void test_ride(void) {
    WorkoutState w;
    workout_init(&w, 1);
    PulseProfile *p = &w.settings.profile;
    assert(!p->enabled && calories_rate(p, 120) == 0);
    *p = (PulseProfile){true, FORMULA_FEMALE, 30, 70};
    assert(fabs(calories_rate(p, 120) - 6.367304) < 0.00001);
    p->formula = FORMULA_MALE;
    double rate = calories_rate(p, 120);
    assert(fabs(rate - 9.698399) < 0.00001);
    assert(workout_start(&w, 0));
    RidePulse *r = &w.pulse;
    assert(pulse_take_prompt(r, 0) && !pulse_take_prompt(r, 59999));
    workout_tick(&w, 10000, 1);
    assert(!r->covered_ms && !r->readings);
    assert(pulse_record(r, p, 120, w.total_active_ms));
    workout_tick(&w, 60000, 60);
    assert(pulse_take_prompt(r, w.total_active_ms) && !pulse_take_prompt(r, 60000));
    workout_toggle_pause(&w, 60000);
    workout_tick(&w, 120000, 120);
    workout_toggle_pause(&w, 120000);
    workout_open_event(&w, 120000);
    workout_tick(&w, 180000, 180);
    workout_close_event(&w, false, 180000);
    workout_tick(&w, 190000, 190);
    assert(r->covered_ms == 60000 && fabs(r->kcal - rate) < 0.00001);
    assert(!pulse_record(r, p, 300, w.total_active_ms));
    assert(pulse_record(r, p, 150, w.total_active_ms));
    workout_tick(&w, 340000, 340);
    assert(!pulse_current(r, w.total_active_ms) && r->covered_ms == 180000);
    assert(fabs(r->kcal - rate - 2 * calories_rate(p, 150)) < 0.00001);
    assert(pulse_take_prompt(r, w.total_active_ms) && r->next_ms == 240000);
    assert(!workout_request_end(&w, 340000, 340));
    assert(workout_request_end(&w, 340100, 340));
    PulseSummary s = w.history.items[0].pulse;
    // Time-weighted average: 60s @ 120 BPM + 120s @ 150 BPM -> 140 BPM
    assert(s.mean_bpm == 140 && s.peak_bpm == 150 && s.readings == 2 && s.covered_sec == 180);

    // Zone 2 target range (Tanaka 60-70%) & classification
    HeartZoneRange z2 = {0};
    PulseProfile no_age = {.enabled = true};
    assert(!heart_zone2_range(&no_age, &z2));
    assert(heart_zone2_classify(&no_age, 120) == HR_ZONE_UNKNOWN);
    assert(heart_zone2_range(p, &z2) && z2.low_bpm == 112 && z2.high_bpm == 131);
    assert(heart_zone2_classify(p, 100) == HR_ZONE_BELOW);
    assert(heart_zone2_classify(p, 120) == HR_ZONE_TARGET);
    assert(heart_zone2_classify(p, 145) == HR_ZONE_ABOVE);

    // Time-weighted BPM still works without a calorie profile, and falls back when duration is 0
    RidePulse bp_only = {0};
    PulseProfile age_only = {.enabled = true, .age = 40};
    assert(pulse_record(&bp_only, &age_only, 100, 0));
    assert(pulse_summary(&bp_only).mean_bpm == 100);
    pulse_advance(&bp_only, 0, 10000);
    assert(pulse_record(&bp_only, &age_only, 140, 10000));
    pulse_advance(&bp_only, 10000, 30000);
    assert(pulse_summary(&bp_only).mean_bpm == 130 && pulse_summary(&bp_only).covered_sec == 0);
    assert(workout_start(&w, 350000) && !r->readings && !r->covered_ms && !r->next_ms);
    w.settings.main_min = 1;
    w.settings.warmup_half_min = w.settings.cooldown_half_min = 0;
    assert(workout_start(&w, 400000) && pulse_record(r, p, 120, 0));
    workout_tick(&w, 480000, 480);
    assert(w.screen == SCREEN_SUMMARY && w.history.items[0].pulse.covered_sec == 60);

    // Assumed default HR when sensor is closed (enabled = false) spans entire ride (>2 min)
    *p = (PulseProfile){.enabled = false, .formula = FORMULA_MALE, .age = 30, .kg = 70, .default_bpm = 120};
    w.settings.main_min = 4;
    w.settings.events_enabled = false;
    assert(workout_start(&w, 500000));
    assert(r->assumed && r->readings == 1 && r->bpm == 120 && !pulse_record(r, p, 140, 1000));
    workout_tick(&w, 500000 + 180000, 680);
    assert(pulse_current(r, w.total_active_ms) && r->covered_ms == 180000);
    workout_toggle_pause(&w, 500000 + 180000);
    workout_tick(&w, 500000 + 240000, 740);
    assert(r->covered_ms == 180000);
    workout_toggle_pause(&w, 500000 + 240000);
    workout_tick(&w, 500000 + 300000, 800);
    assert(w.screen == SCREEN_SUMMARY);
    PulseSummary assumed_s = w.history.items[0].pulse;
    assert(assumed_s.readings == 1 && assumed_s.mean_bpm == 120 && assumed_s.peak_bpm == 120);
    assert(assumed_s.covered_sec == 240 && fabs((double)assumed_s.kcal_tenths / 10.0 - 4.0 * rate) < 0.15);
}

static void test_storage(void) {
    RideHistory h, out;
    WorkoutSettings s, restored;
    const char old[] = "version=1\n1700000000,0,600,1,0\n";
    assert(storage_history_deserialize(&h, (const uint8_t *)old, sizeof(old) - 1));
    assert(h.count == 1 && !h.items[0].pulse.readings);
    const char old_settings[] = "version=1\nmain_min=30\n";
    assert(storage_settings_deserialize(&s, (const uint8_t *)old_settings, sizeof(old_settings) - 1));
    assert(!s.profile.enabled && !calories_ready(&s.profile));
    s.profile = (PulseProfile){true, FORMULA_MALE, 38, 82, 132};
    uint8_t buf[STORAGE_HISTORY_BUF_SIZE];
    size_t n = 0;
    assert(storage_settings_serialize(&s, buf, STORAGE_SETTINGS_BUF_SIZE, &n));
    assert(storage_settings_deserialize(&restored, buf, n));
    assert(restored.profile.enabled && restored.profile.kg == 82 && restored.profile.age == 38);
    assert(restored.profile.formula == FORMULA_MALE && restored.profile.default_bpm == 132);
    const char *bad_def = "version=1\ndefault_bpm=15\n";
    assert(!storage_settings_deserialize(&restored, (const uint8_t *)bad_def, strlen(bad_def)));
    h.count = WORKOUT_MAX_HISTORY;
    h.items[0].pulse = (PulseSummary){950, 582, 134, 157, 10};
    for (int i = 1; i < WORKOUT_MAX_HISTORY; ++i) h.items[i] = h.items[0];
    assert(storage_history_serialize(&h, buf, sizeof(buf), &n));
    assert(storage_history_deserialize(&out, buf, n));
    assert(out.count == WORKOUT_MAX_HISTORY && out.items[49].pulse.kcal_tenths == 950);
    assert(out.items[0].pulse.mean_bpm == 134 && out.items[0].pulse.covered_sec == 582);
}

int main(int argc, char **argv) {
    assert(argc == 2);
    if (!strcmp(argv[1], "signal")) test_signal();
    else if (!strcmp(argv[1], "camera")) test_camera();
    else if (!strcmp(argv[1], "trace")) test_trace();
    else if (!strcmp(argv[1], "noisy")) test_noisy_signal();
    else if (!strcmp(argv[1], "contact")) test_contact();
    else if (!strcmp(argv[1], "discovery")) test_discovery();
    else if (!strcmp(argv[1], "startup")) test_startup();
    else if (!strcmp(argv[1], "ride")) test_ride();
    else if (!strcmp(argv[1], "storage")) test_storage();
    else return 2;
    return 0;
}
