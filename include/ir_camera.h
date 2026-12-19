#pragma once
#include <switch.h>
#include "heartrate.h"

typedef struct {
    HeartReading reading;
    IrsIrCameraHandle handle;
    uint64_t started_ms;
    int64_t last_frame;
    bool initialized, running;
} IrCamera;

// Zero-initialize before first use. The last result remains visible after stop.
void ir_begin(IrCamera *camera, uint64_t now_ms);
void ir_poll(IrCamera *camera, uint64_t now_ms);
void ir_cancel(IrCamera *camera);
