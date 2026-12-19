#include "ir_camera.h"
#include <string.h>

enum {
    DISCOVERY_MS = 1500, PROBE_MS = 100, STARTUP_MS = 3000, STALL_MS = 2000,
    QUALITY_MS = 1000, IR_PIXELS = 20 * 15, IR_WORK_SIZE = 0x100000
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
    // Dim illumination, minimum gain, and short integration time for a fingertip.
    cfg.light_target = 2;
    cfg.gain = 1;
    cfg.exposure_time = 50000;    // ns
    return irsRunImageTransferProcessor(cam->handle, &cfg, IR_WORK_SIZE);
}

static void reset_stream(IrCamera *cam, uint64_t now) {
    cam->started_ms = cam->mode_ms = now;
    cam->reading = (HeartReading){.status = HR_STARTING};
    cam->last_frame = 0;
    cam->last_error = 0;
    cam->quality = IR_SETTLING;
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
    *cam = (IrCamera){.started_ms = now, .session_ms = now};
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
    // Each preview cell represents a 2 x 3 pixel block. Keep all 300
    // values in the floating-point mean to preserve sub-level changes.
    for (unsigned i = 0; i < 50; ++i) {
        unsigned base = (i / 10) * 60 + (i % 10) * 2;
        unsigned block = 0;
        for (unsigned y = 0; y < 3; ++y) {
            for (unsigned x = 0; x < 2; ++x) {
                unsigned pixel = image[base + y * 20 + x];
                block += pixel;
                if (pixel >= 250) ++clipped;
            }
        }
        cam->grid[i] = (uint8_t)(block / 6);
        sum += block;
    }
    cam->clipped_pct = clipped * 100 / IR_PIXELS;
    *level = (float)sum / IR_PIXELS;
    return true;
}

// Use a whole second of fresh frames, independent of the detector's
// resampled window. A constant nonzero stream can be just as unusable as zero.
static void check_light(IrCamera *cam, uint64_t now, float value) {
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
}

void ir_poll(IrCamera *cam, uint64_t now) {
    if (!cam || !cam->running) return;
    HeartReading *h = &cam->reading;
    if (now < cam->started_ms || now < cam->mode_ms ||
        now - cam->session_ms >= IR_SESSION_LIMIT_MS || now - cam->started_ms >= HR_TIMEOUT_MS) {
        finish(cam, HR_TIMEOUT, 0);
        return;
    }
    if (cam->mode == IR_DISCOVERY) { discover(cam, now); return; }
    float level = 0;
    bool fresh = read_image(cam, &level);
    if (fresh && level >= 0 && level <= 65535) {
        if (!h->samples) cam->started_ms = now; // Give the detector a full measurement window.
        cam->last_error = 0;
        check_light(cam, now, level);
        // Keep raw light and frame timing for positioning. Break the
        // estimate across unusable frames, including sustained motion.
        bool invalid = (cam->quality != IR_SETTLING && cam->quality != IR_VARYING) ||
                       level < 5 || level > 245 || cam->clipped_pct > 70;
        heart_feed(h, now, invalid ? 0 : level);
        if (invalid) {
            h->raw = level;
            h->count = 0;
            h->status = HR_WAIT;
        }
        if (h->status == HR_OK) finish(cam, HR_OK, 0);
        return;
    }
    uint64_t last = h->samples ? h->last_ms : cam->mode_ms;
    if (now < last || now - last < (h->samples ? STALL_MS : STARTUP_MS)) return;
    no_stream(cam, cam->last_error);
}
