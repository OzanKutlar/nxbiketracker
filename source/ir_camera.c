#include "ir_camera.h"

static void finish(IrCamera *cam, HeartStatus status, Result error) {
    if (cam->running) {
        Result rc = irsStopImageProcessor(cam->handle);
        if (R_FAILED(rc) && R_SUCCEEDED(error)) {
            error = rc;
            status = HR_ERROR;
        }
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

static bool find_camera(IrCamera *cam) {
    const HidNpadIdType ids[] = {HidNpadIdType_No1, HidNpadIdType_Handheld};
    Result error = 0;
    for (unsigned i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i) {
        Result rc = irsGetIrCameraHandle(&cam->handle, ids[i]);
        if (R_FAILED(rc)) { error = rc; continue; }
        IrsIrCameraStatus status;
        rc = irsGetIrCameraStatus(cam->handle, &status);
        if (R_FAILED(rc)) { error = rc; continue; }
        if (status == IrsIrCameraStatus_Available) return true;
    }
    finish(cam, HR_UNAVAILABLE, error);
    return false;
}

void ir_begin(IrCamera *cam, uint64_t now) {
    if (!cam) return;
    ir_cancel(cam);
    *cam = (IrCamera){.started_ms = now, .last_frame = -1};
    Result rc = irsInitialize();
    if (R_FAILED(rc)) { finish(cam, HR_ERROR, rc); return; }
    cam->initialized = true;
    if (!find_camera(cam)) return;
    IrsMomentProcessorConfig config;
    irsGetMomentProcessorDefaultConfig(&config);
    config.preprocess = 0;
    config.preprocess_intensity_threshold = 0;
    config.light_target = 0;
    rc = irsRunMomentProcessor(cam->handle, &config);
    if (R_FAILED(rc)) { finish(cam, HR_ERROR, rc); return; }
    cam->running = true;
    cam->reading.status = HR_WAIT;
}

void ir_poll(IrCamera *cam, uint64_t now) {
    if (!cam || !cam->running) return;
    HeartReading *h = &cam->reading;
    if (now < cam->started_ms || now - cam->started_ms >= HR_TIMEOUT_MS) {
        finish(cam, HR_TIMEOUT, 0);
        return;
    }
    IrsMomentProcessorState frame = {0};
    s32 count = 0;
    Result rc = irsGetMomentProcessorStates(cam->handle, &frame, 1, &count);
    if (R_FAILED(rc)) {
        // The processor can take a few frames to start.
        if (!h->samples && now - cam->started_ms < 1000) return;
        finish(cam, HR_ERROR, rc);
        return;
    }
    if (count != 1 || frame.sampling_number <= cam->last_frame) {
        uint64_t last = h->samples ? h->last_ms : cam->started_ms;
        if (now >= last && now - last >= 2000) finish(cam, HR_UNAVAILABLE, 0);
        return;
    }
    cam->last_frame = frame.sampling_number;
    // Only brightness statistics are used. No images are retained.
    float sum = 0;
    const unsigned regions = sizeof(frame.statistic) / sizeof(frame.statistic[0]);
    for (unsigned i = 0; i < regions; ++i) sum += frame.statistic[i].average_intensity;
    heart_feed(h, now, sum / regions);
    if (h->status == HR_OK) finish(cam, HR_OK, 0);
}
