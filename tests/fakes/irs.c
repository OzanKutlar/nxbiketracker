#include <switch.h>
#include <assert.h>

unsigned fake_ir_mode, fake_ir_starts;
bool fake_ir_open, fake_ir_running;

static u64 clock_ms(void) {
    return armTicksToNs(armGetSystemTick()) / 1000000;
}

u32 hidGetNpadStyleSet(HidNpadIdType id) {
    if (fake_ir_mode == FAKE_MISSING) return 0;
    if (fake_ir_mode == FAKE_DELAYED_PAD && clock_ms() < 600) return 0;
    if (fake_ir_mode == FAKE_LOST && clock_ms() >= 400) return 0;
    if (fake_ir_mode == FAKE_PAIRED)
        return id == HidNpadIdType_No1 ? HidNpadStyleTag_NpadJoyDual : 0;
    if (fake_ir_mode == FAKE_PLAYER_TWO) {
        if (id == HidNpadIdType_No1) return HidNpadStyleTag_NpadFullKey;
        return id == HidNpadIdType_No2 ? HidNpadStyleTag_NpadJoyRight : 0;
    }
    return id == HidNpadIdType_Handheld ? HidNpadStyleTag_NpadHandheld : 0;
}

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
    // Reproduce a stale status before activation even for attached controllers.
    if (fake_ir_mode == FAKE_UNSUPPORTED) *out = IrsIrCameraStatus_Unsupported;
    else *out = !fake_ir_running || !hidGetNpadStyleSet(handle.id)
        ? IrsIrCameraStatus_Unconnected : IrsIrCameraStatus_Available;
    return 0;
}

Result irsCheckFirmwareUpdateNecessity(IrsIrCameraHandle handle, bool *out) {
    assert(fake_ir_open && hidGetNpadStyleSet(handle.id) && out);
    *out = fake_ir_mode == FAKE_FW;
    return 0;
}

static float light(void) {
    unsigned t = (unsigned)(clock_ms() % 500);
    return 100.0f + (float)(t > 250 ? 500 - t : t) / 125;
}

static float room_light(void) {
    // Repeatable unsteady light, independent of the fixture's pulse.
    u32 t = (u32)clock_ms();
    u32 word = (t ^ (t << 13)) * 2654435761u;
    return 25.0f + (word >> 25);
}

void irsGetDefaultImageTransferProcessorConfig(IrsImageTransferProcessorConfig *out) {
    *out = (IrsImageTransferProcessorConfig){.gain = 8, .exposure_time = 300000};
}

Result irsRunImageTransferProcessor(IrsIrCameraHandle handle, const IrsImageTransferProcessorConfig *config,
                                    size_t size) {
    assert(fake_ir_open && !fake_ir_running && hidGetNpadStyleSet(handle.id));
    assert(config && config->format == IrsImageTransferProcessorFormat_20x15 && !(size % 4096));
    assert(config->light_target == 2 && config->gain == 1 && config->exposure_time == 50000);
    if (fake_ir_mode == FAKE_WAKING && clock_ms() < 750) return 0x203;
    if (fake_ir_mode == FAKE_RUN_FAIL || fake_ir_mode == FAKE_UNSUPPORTED) return 0x202;
    ++fake_ir_starts;
    fake_ir_running = true;
    return 0;
}

Result irsGetImageTransferProcessorState(IrsIrCameraHandle handle, void *buffer, size_t size,
                                        IrsImageTransferProcessorState *out) {
    assert(fake_ir_running && size == 300 && out && buffer);
    if (!hidGetNpadStyleSet(handle.id) || fake_ir_mode == FAKE_DISCONNECT || fake_ir_mode == FAKE_NO_FRAMES)
        return 0x303;
    if (fake_ir_mode == FAKE_SLOW && clock_ms() < 2400) return 0x301;
    out->sampling_number = fake_ir_mode == FAKE_FROZEN ? 3 : clock_ms() / 20;
    float level = light();
    if (fake_ir_mode == FAKE_WHITE) level = 255;
    if (fake_ir_mode == FAKE_BLACK) level = 0;
    if (fake_ir_mode == FAKE_NO_SIGNAL) level = 100;
    if (fake_ir_mode == FAKE_CONSTANT) level = 92.5f;
    if (fake_ir_mode == FAKE_NOISY_ROOM) level = room_light();
    if (fake_ir_mode == FAKE_SLOW_FRAMES) out->sampling_number = clock_ms() / 160;
    if (fake_ir_mode == FAKE_COVER)
        level = clock_ms() < 800 ? room_light() : 100 + (light() - 100) * 0.1f;
    unsigned total = (unsigned)(level * size);
    for (unsigned i = 0; i < size; ++i) ((u8 *)buffer)[i] = (u8)(total / size + (i < total % size));
    return 0;
}

Result irsStopImageProcessor(IrsIrCameraHandle handle) {
    (void)handle;
    assert(fake_ir_running);
    fake_ir_running = false;
    return 0;
}
