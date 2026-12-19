#include <switch.h>
#include <assert.h>

unsigned fake_ir_mode, fake_ir_starts;
bool fake_ir_open, fake_ir_running;

Result irsInitialize(void) {
    assert(!fake_ir_open);
    if (fake_ir_mode == FAKE_INIT_FAIL) return 0x100;
    fake_ir_open = true;
    return 0;
}

void irsExit(void) {
    assert(fake_ir_open && !fake_ir_running);
    fake_ir_open = false;
}

Result irsGetIrCameraHandle(IrsIrCameraHandle *out, HidNpadIdType id) {
    assert(fake_ir_open && out);
    out->id = id;
    return 0;
}

Result irsGetIrCameraStatus(IrsIrCameraHandle handle, IrsIrCameraStatus *out) {
    assert(fake_ir_open && out);
    *out = fake_ir_mode == FAKE_MISSING || handle.id != HidNpadIdType_Handheld
        ? IrsIrCameraStatus_Unconnected : IrsIrCameraStatus_Available;
    return 0;
}

void irsGetMomentProcessorDefaultConfig(IrsMomentProcessorConfig *out) {
    *out = (IrsMomentProcessorConfig){0};
}

Result irsRunMomentProcessor(IrsIrCameraHandle handle, const IrsMomentProcessorConfig *config) {
    assert(fake_ir_open && !fake_ir_running && handle.id == HidNpadIdType_Handheld && config);
    if (fake_ir_mode == FAKE_RUN_FAIL) return 0x200;
    ++fake_ir_starts;
    fake_ir_running = true;
    return 0;
}

Result irsGetMomentProcessorStates(IrsIrCameraHandle handle, IrsMomentProcessorState *state,
                                  s32 count, s32 *out) {
    assert(fake_ir_running && handle.id == HidNpadIdType_Handheld && count == 1);
    if (fake_ir_mode == FAKE_DISCONNECT) return 0x300;
    *out = 1;
    u64 ms = armTicksToNs(armGetSystemTick()) / 1000000;
    state->sampling_number = fake_ir_mode == FAKE_FROZEN ? 7 : (s64)(ms / 20);
    unsigned t = (unsigned)(ms % 500);
    float intensity = 100.0f;
    if (fake_ir_mode != FAKE_NO_SIGNAL) intensity += (float)(t > 250 ? 500 - t : t) / 125;
    for (int i = 0; i < 48; i++) state->statistic[i].average_intensity = intensity;
    return 0;
}

Result irsStopImageProcessor(IrsIrCameraHandle handle) {
    assert(fake_ir_running && handle.id == HidNpadIdType_Handheld);
    fake_ir_running = false;
    return 0;
}
