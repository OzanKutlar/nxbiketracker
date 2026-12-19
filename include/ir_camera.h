#pragma once
#include <switch.h>
#include "heartrate.h"

typedef enum { IR_DISCOVERY, IR_MOMENTS, IR_IMAGE } IrMode;

typedef struct {
    HeartReading reading;
    IrsIrCameraHandle handle;
    HidNpadIdType id;
    IrMode mode;
    uint64_t started_ms, mode_ms, next_probe_ms, last_frame;
    Result last_error;
    bool initialized, running, selected, processor_started, has_light;
} IrCamera;

// Zero-initialize before first use. The last result remains visible after stop.
void ir_begin(IrCamera *camera, uint64_t now_ms);
void ir_poll(IrCamera *camera, uint64_t now_ms);
void ir_cancel(IrCamera *camera);
