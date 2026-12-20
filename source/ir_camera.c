#include "ir_camera.h"
#include <string.h>

enum {
    DISCOVERY_MS = 1500, PROBE_MS = 100, STARTUP_MS = 3000, STALL_MS = 2000,
    QUALITY_MS = 500, IR_PIXELS = 20 * 15, IR_WORK_SIZE = 0x100000,
    IR_EXPOSURE_DEFAULT = 1, IR_EXPOSURE_COUNT = 4, IR_MAX_REVERSALS = 3,
};

typedef struct {
    u32 light_target;
    u32 gain;
    u64 exposure_time;
} IrExposureStep;

static const IrExposureStep EXPOSURE_STEPS[IR_EXPOSURE_COUNT] = {
    {2, 1, 20000},   // ultra-dim (reduces fingertip clipping)
    {2, 1, 50000},   // default dim
    {2, 2, 100000},  // medium boost
    {2, 4, 200000},  // high boost (rescues dark contact)
};

static Result stop_processor(IrCamera *cam) {
    if (!cam->processor_started) return 0;
    cam->processor_started = false;
    return irsStopImageProcessor(cam->handle);
}

static void finish(IrCamera *cam, HeartStatus status, Result error) {
    Result rc = stop_processor(cam);
    if (R_FAILED(rc) && R_SUCCEEDED(error)) {
        error = rc;
        if (status == HR_OK) status = HR_ERROR;
    }
    if (cam->initialized) irsExit();
    cam->initialized = cam->running = false;
    cam->reading.status = status;
    cam->reading.error = error;
    if (status != HR_OK) cam->reading.bpm = 0;
}

void ir_cancel(IrCamera *cam) {
    if (cam && cam->initialized) finish(cam, HR_CANCELLED, 0);
}

static bool right_style(HidNpadIdType id) {
    const u32 mask = HidNpadStyleTag_NpadHandheld | HidNpadStyleTag_NpadJoyDual |
                     HidNpadStyleTag_NpadJoyRight;
    return (hidGetNpadStyleSet(id) & mask) != 0;
}

static bool find_controller(IrCamera *cam) {
    // Input style identifies the physical controller. A camera status read
    // immediately after irsInitialize is not a prerequisite for starting it.
    for (int slot = -1; slot <= (int)HidNpadIdType_No8; ++slot) {
        HidNpadIdType id = slot < 0 ? HidNpadIdType_Handheld : (HidNpadIdType)slot;
        if (!right_style(id)) continue;
        cam->selected = true;
        cam->id = id;
        Result rc = irsGetIrCameraHandle(&cam->handle, id);
        if (R_SUCCEEDED(rc)) return true;
        cam->last_error = rc;
    }
    return false;
}

static void no_stream(IrCamera *cam, Result error) {
    HeartStatus status = cam->reading.samples ? HR_STALLED : HR_NO_FRAMES;
    IrsIrCameraStatus camera;
    Result rc = irsGetIrCameraStatus(cam->handle, &camera);
    if (!right_style(cam->id)) status = HR_DISCONNECTED;
    else if (R_SUCCEEDED(rc) && camera == IrsIrCameraStatus_Unsupported) status = HR_UNSUPPORTED;
    else if (R_FAILED(rc) && R_SUCCEEDED(error)) error = rc;
    finish(cam, status, error);
}

static Result run_image(IrCamera *cam) {
    IrsImageTransferProcessorConfig cfg;
    irsGetDefaultImageTransferProcessorConfig(&cfg);
    cfg.format = IrsImageTransferProcessorFormat_20x15;
    uint8_t idx = cam->exposure_idx < IR_EXPOSURE_COUNT ? cam->exposure_idx : IR_EXPOSURE_DEFAULT;
    cfg.light_target = EXPOSURE_STEPS[idx].light_target;
    cfg.gain = EXPOSURE_STEPS[idx].gain;
    cfg.exposure_time = EXPOSURE_STEPS[idx].exposure_time;
    return irsRunImageTransferProcessor(cam->handle, &cfg, IR_WORK_SIZE);
}

static void reset_stream(IrCamera *cam, uint64_t now) {
    cam->started_ms = cam->mode_ms = now;
    cam->reading = (HeartReading){.status = HR_STARTING};
    cam->last_frame = 0;
    cam->last_error = 0;
    cam->quality = IR_SETTLING;
    cam->bad_streak = cam->good_streak = 0;
    cam->fps = cam->window_frames = cam->clipped_pct = 0;
    memset(cam->grid, 0, sizeof(cam->grid));
}

// Request 20x15 dim grayscale frames and average all pixels in RAM.
static void begin_image(IrCamera *cam, uint64_t now) {
    Result rc = stop_processor(cam);
    if (R_FAILED(rc)) { finish(cam, HR_ERROR, rc); return; }
    cam->mode = IR_IMAGE;
    reset_stream(cam, now);
    rc = run_image(cam);
    if (R_FAILED(rc)) {
        // Startup can fail while the controller is waking. Give the
        // service a bounded chance to become ready on subsequent UI ticks.
        if (now - cam->session_ms < DISCOVERY_MS) {
            cam->last_error = rc;
            cam->mode = IR_DISCOVERY;
            cam->next_probe_ms = now + 250;
        } else no_stream(cam, rc);
        return;
    }
    cam->processor_started = true;
}

static void discover(IrCamera *cam, uint64_t now) {
    if (now < cam->next_probe_ms) return;
    if (!find_controller(cam)) {
        if (now - cam->started_ms >= DISCOVERY_MS)
            finish(cam, cam->selected ? HR_ERROR : HR_UNAVAILABLE, cam->last_error);
        else cam->next_probe_ms = now + PROBE_MS;
        return;
    }
    // Older system versions can lack this optional query. Only act on
    // a confirmed update requirement. Do not launch the update applet.
    bool update = false;
    Result rc = irsCheckFirmwareUpdateNecessity(cam->handle, &update);
    if (R_SUCCEEDED(rc) && update) { finish(cam, HR_FIRMWARE, 0); return; }
    begin_image(cam, now);
}

void ir_begin(IrCamera *cam, uint64_t now) {
    if (!cam) return;
    ir_cancel(cam);
    *cam = (IrCamera){.started_ms = now, .session_ms = now, .exposure_idx = IR_EXPOSURE_DEFAULT};
    Result rc = irsInitialize();
    if (R_FAILED(rc)) { finish(cam, HR_ERROR, rc); return; }
    cam->initialized = cam->running = true;
    cam->reading.status = HR_LOOKING;
    discover(cam, now);
}

static bool read_image(IrCamera *cam, float *level) {
    IrsImageTransferProcessorState frame = {0};
    u8 image[IR_PIXELS] = {0};
    Result rc = irsGetImageTransferProcessorState(cam->handle, image, sizeof(image), &frame);
    if (R_FAILED(rc)) { cam->last_error = rc; return false; }
    if (cam->reading.samples && frame.sampling_number <= cam->last_frame) return false;
    cam->last_frame = frame.sampling_number;
    unsigned sum = 0, clipped = 0;
    unsigned usable_sum = 0, usable_count = 0;
    unsigned roi_sum = 0, roi_count = 0;
    // Each preview cell represents a 2 x 3 pixel block. Keep all 300 pixels
    // in the mean when unclipped; otherwise exclude saturated/dark edge leaks
    // and prefer the central 16 x 11 ROI.
    for (unsigned i = 0; i < 50; ++i) {
        unsigned bx = (i % 10) * 2;
        unsigned by = (i / 10) * 3;
        unsigned base = by * 20 + bx;
        unsigned block = 0;
        for (unsigned y = 0; y < 3; ++y) {
            unsigned py = by + y;
            for (unsigned x = 0; x < 2; ++x) {
                unsigned px = bx + x;
                unsigned pixel = image[base + y * 20 + x];
                block += pixel;
                if (pixel >= 250) {
                    ++clipped;
                } else if (pixel >= 5) {
                    usable_sum += pixel;
                    ++usable_count;
                    if (px >= 2 && px < 18 && py >= 2 && py < 13) {
                        roi_sum += pixel;
                        ++roi_count;
                    }
                }
            }
        }
        cam->grid[i] = (uint8_t)(block / 6);
        sum += block;
    }
    cam->clipped_pct = clipped * 100 / IR_PIXELS;
    if (usable_count == IR_PIXELS) *level = (float)sum / IR_PIXELS;
    else if (roi_count >= 32) *level = (float)roi_sum / (float)roi_count;
    else if (usable_count >= 32) *level = (float)usable_sum / (float)usable_count;
    else *level = (float)sum / IR_PIXELS;
    return true;
}

// Evaluate fresh frames every 500 ms for fast recovery from transient motion.
static void check_light(IrCamera *cam, uint64_t now, float value) {
    // Reset quality window right away when a finger lands from dark or clipped states.
    if ((cam->quality == IR_DARK && value >= 5.0f) ||
            (cam->quality == IR_CLIPPED && value < 235.0f)) {
        cam->window_frames = 0;
        cam->quality = IR_SETTLING;
        cam->bad_streak = 0;
    }
    if (!cam->window_frames) {
        cam->window_ms = now;
        cam->low = cam->high = value;
    }
    if (value < cam->low) cam->low = value;
    if (value > cam->high) cam->high = value;
    ++cam->window_frames;
    uint64_t elapsed = now - cam->window_ms;
    if (elapsed < QUALITY_MS) return;
    cam->fps = (unsigned)(((cam->window_frames - 1) * 1000ULL + elapsed / 2) / elapsed);
    cam->window_frames = 0;
    bool dark = cam->high < 5;
    bool bright = cam->low > 235 || (cam->clipped_pct > 55 && cam->low > 145);
    bool flat = cam->high - cam->low <= cam->high * 0.00005f;
    if (dark) cam->quality = IR_DARK;
    else if (bright) cam->quality = IR_CLIPPED;
    else if (flat) cam->quality = IR_FLAT;
    else if (cam->fps < 8) cam->quality = IR_SLOW;
    else if (cam->high - cam->low > 0.16f * cam->high) cam->quality = IR_MOTION;
    else cam->quality = IR_VARYING;
    if (cam->quality == IR_VARYING) {
        cam->bad_streak = 0;
        if (cam->good_streak < 255) cam->good_streak++;
        if (cam->good_streak >= 4) {
            cam->reversals = 0;
            cam->last_adapt_dir = 0;
        }
    } else if (cam->quality == IR_DARK || cam->quality == IR_CLIPPED) {
        cam->bad_streak++;
        cam->good_streak = 0;
    } else {
        cam->bad_streak = cam->good_streak = 0;
    }
}

static bool adapt_exposure(IrCamera *cam, uint64_t now, int dir) {
    if (cam->last_adapt_dir != 0 && cam->last_adapt_dir != dir) {
        if (cam->reversals >= IR_MAX_REVERSALS) return false;
        cam->reversals++;
    }
    int next = (int)cam->exposure_idx + dir;
    if (next < 0 || next >= IR_EXPOSURE_COUNT) return false;
    cam->exposure_idx = (uint8_t)next;
    cam->last_adapt_dir = (int8_t)dir;
    cam->adjustments++;
    begin_image(cam, now);
    return true;
}

void ir_poll(IrCamera *cam, uint64_t now) {
    if (!cam || !cam->running) return;
    HeartReading *h = &cam->reading;
    if (now < cam->started_ms || now < cam->mode_ms) return;
    if (cam->mode == IR_DISCOVERY) { discover(cam, now); return; }
    float level = 0;
    bool fresh = read_image(cam, &level);
    if (fresh && level >= 0 && level <= 65535) {
        if (!h->samples) cam->started_ms = now;
        cam->last_error = 0;
        check_light(cam, now, level);
        if (cam->bad_streak >= 2) {
            int dir = cam->quality == IR_DARK ? 1 : (cam->quality == IR_CLIPPED ? -1 : 0);
            if (dir && adapt_exposure(cam, now, dir)) return;
        }
        // Keep raw light and frame timing for positioning. Break the
        // estimate across unusable frames, including sustained motion.
        bool invalid = (cam->quality != IR_SETTLING && cam->quality != IR_VARYING) ||
                       level < 5 || level > 245 || cam->clipped_pct > 70;
        heart_feed(h, now, invalid ? 0 : level);
        if (invalid) {
            h->raw = level;
            h->head = h->count = h->confirmations = h->since_check = h->candidate = 0;
            h->status = HR_WAIT;
        }
        if (h->status == HR_OK) finish(cam, HR_OK, 0);
        return;
    }
    uint64_t last = h->samples ? h->last_ms : cam->mode_ms;
    if (now < last || now - last < (h->samples ? STALL_MS : STARTUP_MS)) return;
    no_stream(cam, cam->last_error);
}
