#pragma once
#include <switch.h>
#include "heartrate.h"

enum { IR_SESSION_LIMIT_MS = 25000 };

typedef enum { IR_DISCOVERY, IR_MOMENTS, IR_IMAGE } IrMode;
typedef enum { IR_DIM, IR_NEAR, IR_NORMAL } IrExposure;
typedef enum { IR_SETTLING, IR_VARYING, IR_FLAT, IR_CLIPPED, IR_DARK, IR_SLOW, IR_MOTION } IrQuality;

typedef struct {
    HeartReading reading;
    IrsIrCameraHandle handle;
    HidNpadIdType id;
    IrMode mode;
    IrExposure exposure;
    IrQuality quality;
    uint64_t session_ms, window_ms;
    unsigned window_frames, fps, adjustments, clipped_pct;
    float low, high;
    bool direct, fixed_exposure;
    // 10 x 5 preview of block averages, never written to storage.
    uint8_t grid[50];
    uint64_t started_ms, mode_ms, next_probe_ms, last_frame;
    Result last_error;
    bool initialized, running, selected, processor_started;
} IrCamera;

// Zero-initialize before first use. The last result remains visible after stop.
void ir_begin(IrCamera *camera, uint64_t now_ms);
void ir_begin_closeup(IrCamera *camera, uint64_t now_ms);
void ir_poll(IrCamera *camera, uint64_t now_ms);
void ir_cancel(IrCamera *camera);
