#pragma once
// Minimal libnx boundary for running the real app and sound engine in host tests.
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef int32_t s32;
typedef uint32_t u32;
typedef int64_t s64;
typedef uint64_t u64;
typedef u32 Result;

#define R_SUCCEEDED(rc) ((rc) == 0)
#define R_FAILED(rc) ((rc) != 0)
#define MAKERESULT(module, error) ((Result)((module) * 100 + (error)))

enum { Module_Libnx = 2, LibnxError_IoError = 1 };
enum { PIXEL_FORMAT_RGBA_8888 = 1 };
enum { AppletFocusState_InFocus = 1, AppletFocusState_Background = 3 };

enum {
    HidNpadStyleSet_NpadStandard = 1,
    HidNpadButton_A = 1u << 0,
    HidNpadButton_B = 1u << 1,
    HidNpadButton_X = 1u << 2,
    HidNpadButton_Y = 1u << 3,
    HidNpadButton_L = 1u << 6,
    HidNpadButton_R = 1u << 7,
    HidNpadButton_ZL = 1u << 8,
    HidNpadButton_ZR = 1u << 9,
    HidNpadButton_Plus = 1u << 10,
    HidNpadButton_Minus = 1u << 11,
    HidNpadButton_Left = 1u << 12,
    HidNpadButton_Up = 1u << 13,
    HidNpadButton_Right = 1u << 14,
    HidNpadButton_Down = 1u << 15,
    HidNpadButton_AnyLeft = HidNpadButton_Left,
    HidNpadButton_AnyUp = HidNpadButton_Up,
    HidNpadButton_AnyRight = HidNpadButton_Right,
    HidNpadButton_AnyDown = HidNpadButton_Down,
};

typedef struct NWindow NWindow;
typedef struct { u32 width, height, stride; u32 *buf; } Framebuffer;
typedef struct { unsigned unused; } PadState;
typedef struct { u32 x, y; } HidTouchState;
typedef struct { s32 count; HidTouchState touches[16]; } HidTouchScreenState;

typedef enum {
    PsmChargerType_Unconnected = 0,
    PsmChargerType_EnoughPower = 1,
    PsmChargerType_LowPower = 2,
} PsmChargerType;

typedef enum {
    PcmFormat_Invalid = 0,
    PcmFormat_Int8 = 1,
    PcmFormat_Int16 = 2,
} PcmFormat;

typedef struct AudioOutBuffer AudioOutBuffer;
struct AudioOutBuffer {
    AudioOutBuffer *next;
    void *buffer;
    u64 buffer_size, data_size, data_offset;
};

void randomGet(void *buffer, size_t size);
u64 armGetSystemTick(void);
u64 armTicksToNs(u64 ticks);
void armDCacheFlush(void *buffer, size_t size);
Result svcSleepThread(s64 nanoseconds);

NWindow *nwindowGetDefault(void);
Result framebufferCreate(Framebuffer *fb, NWindow *win, u32 width, u32 height, u32 format, u32 num_fbs);
Result framebufferMakeLinear(Framebuffer *fb);
void framebufferClose(Framebuffer *fb);
void *framebufferBegin(Framebuffer *fb, u32 *out_stride);
void framebufferEnd(Framebuffer *fb);

Result lblInitialize(void);
void lblExit(void);
Result lblSwitchBacklightOn(u64 fade_time);
Result lblSwitchBacklightOff(u64 fade_time);

Result psmInitialize(void);
void psmExit(void);
Result psmGetBatteryChargePercentage(u32 *out);
Result psmGetChargerType(PsmChargerType *out);

Result audoutInitialize(void);
void audoutExit(void);
Result audoutStartAudioOut(void);
Result audoutStopAudioOut(void);
u32 audoutGetSampleRate(void);
u32 audoutGetChannelCount(void);
PcmFormat audoutGetPcmFormat(void);
Result audoutAppendAudioOutBuffer(AudioOutBuffer *buffer);
Result audoutGetReleasedAudioOutBuffer(AudioOutBuffer **buffer, u32 *num_buffers);

void padConfigureInput(unsigned players, unsigned styles);
void padInitializeDefault(PadState *pad);
void padUpdate(PadState *pad);
u64 padGetButtonsDown(const PadState *pad);
u64 padGetButtons(const PadState *pad);
void hidInitializeTouchScreen(void);
size_t hidGetTouchScreenStates(HidTouchScreenState *states, size_t count);

typedef enum { HidNpadIdType_No1, HidNpadIdType_No2, HidNpadIdType_No8 = 7,
               HidNpadIdType_Handheld = 0x20 } HidNpadIdType;
enum { HidNpadStyleTag_NpadFullKey = 1, HidNpadStyleTag_NpadHandheld = 2,
       HidNpadStyleTag_NpadJoyDual = 4, HidNpadStyleTag_NpadJoyRight = 16 };

typedef struct { u32 id; } HidVibrationDeviceHandle;
typedef struct { float amp_low, freq_low, amp_high, freq_high; } HidVibrationValue;
Result hidInitializeVibrationDevices(HidVibrationDeviceHandle *handles, size_t total_handles,
                                     HidNpadIdType id, u32 style_tag);
Result hidSendVibrationValue(HidVibrationDeviceHandle handle, const HidVibrationValue *value);

typedef struct { u32 max_len; const char *header; const char *guide; const char *initial; } SwkbdConfig;
Result swkbdCreate(SwkbdConfig *c, s32 reply_types);
void swkbdConfigMakePresetDefault(SwkbdConfig *c);
void swkbdConfigSetHeaderText(SwkbdConfig *c, const char *str);
void swkbdConfigSetGuideText(SwkbdConfig *c, const char *str);
void swkbdConfigSetInitialText(SwkbdConfig *c, const char *str);
void swkbdConfigSetStringLenMax(SwkbdConfig *c, u32 value);
Result swkbdShow(SwkbdConfig *c, char *outstr, size_t outstr_size);
void swkbdClose(SwkbdConfig *c);

int appletGetFocusState(void);
bool appletMainLoop(void);
Result appletSetAutoSleepDisabled(bool disabled);
Result appletSetMediaPlaybackState(bool active);
Result appletReportUserIsActive(void);

// Only the IR calls used by ir_camera.c. Device simulation is test-only.
u32 hidGetNpadStyleSet(HidNpadIdType id);
typedef struct { unsigned id; } IrsIrCameraHandle;
typedef enum { IrsIrCameraStatus_Available, IrsIrCameraStatus_Unsupported,
               IrsIrCameraStatus_Unconnected } IrsIrCameraStatus;
Result irsInitialize(void);
void irsExit(void);
Result irsGetIrCameraHandle(IrsIrCameraHandle *out, HidNpadIdType id);
Result irsGetIrCameraStatus(IrsIrCameraHandle handle, IrsIrCameraStatus *out);
Result irsCheckFirmwareUpdateNecessity(IrsIrCameraHandle handle, bool *out);
enum { IrsImageTransferProcessorFormat_20x15 = 4 };
typedef struct { u64 exposure_time; u32 format, light_target, gain; } IrsImageTransferProcessorConfig;
typedef struct { u64 sampling_number; } IrsImageTransferProcessorState;
void irsGetDefaultImageTransferProcessorConfig(IrsImageTransferProcessorConfig *out);
Result irsRunImageTransferProcessor(IrsIrCameraHandle handle, const IrsImageTransferProcessorConfig *config, size_t size);
Result irsGetImageTransferProcessorState(IrsIrCameraHandle handle, void *buffer, size_t size, IrsImageTransferProcessorState *out);
Result irsStopImageProcessor(IrsIrCameraHandle handle);

enum { FAKE_OK, FAKE_MISSING, FAKE_FROZEN, FAKE_NO_SIGNAL, FAKE_DISCONNECT, FAKE_INIT_FAIL, FAKE_RUN_FAIL,
       FAKE_PAIRED, FAKE_PLAYER_TWO, FAKE_SLOW, FAKE_NO_FRAMES,
       FAKE_FW, FAKE_UNSUPPORTED, FAKE_DELAYED_PAD, FAKE_LOST, FAKE_WAKING, FAKE_COVER, FAKE_WHITE,
       FAKE_BLACK, FAKE_CONSTANT, FAKE_SLOW_FRAMES, FAKE_NOISY_ROOM,
       FAKE_ADAPT_DARK, FAKE_ADAPT_BRIGHT, FAKE_EDGE_CLIP, FAKE_DELAYED_FINGER };
extern unsigned fake_ir_mode, fake_ir_starts;
extern bool fake_ir_open, fake_ir_running;
