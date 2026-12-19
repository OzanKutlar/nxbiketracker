#include "ir_camera.h"

enum {
    DISCOVERY_MS = 1500, PROBE_MS = 100, STARTUP_MS = 3000, STALL_MS = 2000,
    IR_PIXELS = 20 * 15, IR_WORK_SIZE = 0x100000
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

// Only one processor owns the handle at a time. If the statistics stream
// cannot start, request the smallest grayscale frames and average in RAM.
static void begin_image(IrCamera *cam, uint64_t now) {
    Result rc = stop_processor(cam);
    if (R_FAILED(rc)) { finish(cam, HR_ERROR, rc); return; }
    cam->mode = IR_IMAGE;
    cam->mode_ms = now;
    cam->reading = (HeartReading){.status = HR_STARTING};
    cam->last_frame = 0;
    cam->last_error = 0;
    IrsImageTransferProcessorConfig config;
    irsGetDefaultImageTransferProcessorConfig(&config);
    config.format = IrsImageTransferProcessorFormat_20x15;
    config.light_target = 0;
    rc = irsRunImageTransferProcessor(cam->handle, &config, IR_WORK_SIZE);
    if (R_FAILED(rc)) {
        // Both start calls can fail while the controller is waking. Give the
        // service a bounded chance to become ready on subsequent UI ticks.
        if (now - cam->started_ms < DISCOVERY_MS) {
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
    cam->mode = IR_MOMENTS;
    cam->mode_ms = now;
    cam->last_error = 0;
    cam->reading.status = HR_STARTING;
    IrsMomentProcessorConfig config;
    irsGetMomentProcessorDefaultConfig(&config);
    config.preprocess = 0;
    config.preprocess_intensity_threshold = 0;
    config.light_target = 0;
    rc = irsRunMomentProcessor(cam->handle, &config);
    if (R_FAILED(rc)) { begin_image(cam, now); return; }
    cam->processor_started = true;
}

void ir_begin(IrCamera *cam, uint64_t now) {
    if (!cam) return;
    ir_cancel(cam);
    *cam = (IrCamera){.started_ms = now};
    Result rc = irsInitialize();
    if (R_FAILED(rc)) { finish(cam, HR_ERROR, rc); return; }
    cam->initialized = cam->running = true;
    cam->reading.status = HR_LOOKING;
    discover(cam, now);
}

static bool read_moment(IrCamera *cam, float *level) {
    IrsMomentProcessorState frame = {0};
    s32 count = 0;
    Result rc = irsGetMomentProcessorStates(cam->handle, &frame, 1, &count);
    if (R_FAILED(rc)) { cam->last_error = rc; return false; }
    if (count != 1 || frame.sampling_number < 0) return false;
    uint64_t number = (uint64_t)frame.sampling_number;
    if (cam->reading.samples && number <= cam->last_frame) return false;
    cam->last_frame = number;
    float sum = 0;
    const unsigned regions = sizeof(frame.statistic) / sizeof(frame.statistic[0]);
    for (unsigned i = 0; i < regions; ++i) sum += frame.statistic[i].average_intensity;
    *level = sum / regions;
    return true;
}

static bool read_image(IrCamera *cam, float *level) {
    IrsImageTransferProcessorState frame = {0};
    u8 image[IR_PIXELS] = {0};
    Result rc = irsGetImageTransferProcessorState(cam->handle, image, sizeof(image), &frame);
    if (R_FAILED(rc)) { cam->last_error = rc; return false; }
    if (cam->reading.samples && frame.sampling_number <= cam->last_frame) return false;
    cam->last_frame = frame.sampling_number;
    unsigned sum = 0;
    for (unsigned i = 0; i < IR_PIXELS; ++i) sum += image[i];
    *level = (float)sum / IR_PIXELS;
    return true;
}

void ir_poll(IrCamera *cam, uint64_t now) {
    if (!cam || !cam->running) return;
    HeartReading *h = &cam->reading;
    if (now < cam->started_ms || now - cam->started_ms >= HR_TIMEOUT_MS) {
        finish(cam, HR_TIMEOUT, 0);
        return;
    }
    if (cam->mode == IR_DISCOVERY) { discover(cam, now); return; }
    float level = 0;
    bool fresh = cam->mode == IR_MOMENTS ? read_moment(cam, &level) : read_image(cam, &level);
    if (fresh && level >= 0 && level <= 65535) {
        if (!h->samples) cam->started_ms = now; // Give the detector a full measurement window.
        cam->last_error = 0;
        if (level > 0) cam->has_light = true;
        heart_feed(h, now, level);
        if (h->status == HR_OK) finish(cam, HR_OK, 0);
        else if (cam->mode == IR_MOMENTS && !cam->has_light && now - cam->mode_ms >= STARTUP_MS)
            begin_image(cam, now);
        return;
    }
    uint64_t last = h->samples ? h->last_ms : cam->mode_ms;
    if (now < last || now - last < (h->samples ? STALL_MS : STARTUP_MS)) return;
    if (cam->mode == IR_MOMENTS && h->samples <= 1 && right_style(cam->id))
        begin_image(cam, now);
    else no_stream(cam, cam->last_error);
}
