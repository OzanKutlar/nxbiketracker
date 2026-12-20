#include "haptics.h"
#include <switch.h>
#include <string.h>

enum {
    HAPTICS_MAX_HANDLES = 5,
};

typedef struct {
    HidVibrationDeviceHandle handle;
    HidNpadIdType id;
    u32 style;
    bool ready;
} HapticsSlot;

static HapticsSlot g_slots[HAPTICS_MAX_HANDLES];
static unsigned g_slot_count;
static bool g_haptics_ready;
static bool g_vibrating;
static uint64_t g_stop_at_ms;

static void register_handles(HidNpadIdType id, u32 style, size_t count) {
    if (count == 0 || count > 2 || g_slot_count + count > HAPTICS_MAX_HANDLES) return;
    HidVibrationDeviceHandle handles[2];
    memset(handles, 0, sizeof(handles));
    if (R_FAILED(hidInitializeVibrationDevices(handles, count, id, style))) return;
    for (size_t i = 0; i < count; i++) {
        g_slots[g_slot_count++] = (HapticsSlot){
            .handle = handles[i],
            .id = id,
            .style = style,
            .ready = true,
        };
    }
}

static void send_to_active(const HidVibrationValue *val, bool all_slots) {
    for (unsigned i = 0; i < g_slot_count; i++) {
        if (!g_slots[i].ready) continue;
        if (!all_slots && (hidGetNpadStyleSet(g_slots[i].id) & g_slots[i].style) == 0u) continue;
        (void)hidSendVibrationValue(g_slots[i].handle, val);
    }
}

static void stop_all(void) {
    static const HidVibrationValue stop_val = {
        .amp_low = 0.0f, .freq_low = 160.0f,
        .amp_high = 0.0f, .freq_high = 320.0f,
    };
    send_to_active(&stop_val, true);
    g_vibrating = false;
    g_stop_at_ms = 0;
}

bool haptics_init(void) {
    if (g_haptics_ready) return true;
    memset(g_slots, 0, sizeof(g_slots));
    g_slot_count = 0;
    g_vibrating = false;
    g_stop_at_ms = 0;
    register_handles(HidNpadIdType_Handheld, HidNpadStyleTag_NpadHandheld, 2);
    register_handles(HidNpadIdType_No1, HidNpadStyleTag_NpadJoyDual, 2);
    register_handles(HidNpadIdType_No1, HidNpadStyleTag_NpadFullKey, 1);
    g_haptics_ready = (g_slot_count > 0);
    return g_haptics_ready;
}

void haptics_exit(void) {
    if (!g_haptics_ready) return;
    stop_all();
    memset(g_slots, 0, sizeof(g_slots));
    g_slot_count = 0;
    g_haptics_ready = false;
}

bool haptics_active(void) { return g_haptics_ready; }

void haptics_play(WorkoutCue cue, uint64_t now_ms) {
    if (!g_haptics_ready || cue <= WORKOUT_CUE_NONE || cue >= WORKOUT_CUE_COUNT) return;
    HidVibrationValue val = {0.0f, 160.0f, 0.0f, 320.0f};
    uint64_t dur_ms = 0;
    switch (cue) {
    case WORKOUT_CUE_SOFT_TICK:
        val = (HidVibrationValue){0.09f, 175.0f, 0.17f, 350.0f};
        dur_ms = 32;
        break;
    case WORKOUT_CUE_DING:
        val = (HidVibrationValue){0.28f, 175.0f, 0.42f, 340.0f};
        dur_ms = 90;
        break;
    case WORKOUT_CUE_PHASE_CHANGE:
        val = (HidVibrationValue){0.55f, 160.0f, 0.65f, 320.0f};
        dur_ms = 180;
        break;
    case WORKOUT_CUE_EVENT_CHIME:
        val = (HidVibrationValue){0.65f, 185.0f, 0.78f, 360.0f};
        dur_ms = 240;
        break;
    case WORKOUT_CUE_COMPLETE:
        val = (HidVibrationValue){0.75f, 160.0f, 0.85f, 320.0f};
        dur_ms = 340;
        break;
    default:
        return;
    }
    send_to_active(&val, false);
    g_vibrating = true;
    g_stop_at_ms = now_ms + dur_ms;
}

void haptics_tick(uint64_t now_ms) {
    if (!g_haptics_ready || !g_vibrating) return;
    if (now_ms >= g_stop_at_ms) stop_all();
}
