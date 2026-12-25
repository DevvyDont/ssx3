#include "common.h"
#include "input/ps2pad.h"
#include "input/inputparse.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "sce/libpad.h"

#ifdef SKIP_ASM
extern "C" void clearAllVibrations__10cPadDevice(cPadDevice* inputPad);
#endif

//100%
INCLUDE_ASM("input/ps2pad", clearAllVibrations__10cPadDevice);
#ifdef SKIP_ASM
/**
 * Stops a pad device's vibration: sets every actuator to 0.
 *
 * Calls the device's setActuator with level 0.0 for each of its numActuators() actuators. Called by
 * cPadCache::clearAllVibrations and updatePadVibration.
 */
void cPadDevice::clearAllVibrations()
{
    int i;
    for (i = 0; i < numActuators(); i++) {
        setActuator(i, 0.0f);
    }
}
#endif

//100%
INCLUDE_ASM("input/ps2pad", construct__10cPadDevicePP10cPadDevicei);
#ifdef SKIP_ASM
/**
 * Creates the PS2 pad devices: one per controller port, at most two.
 *
 * Clamps @p n to 2 and fills @p inputPads[i] with a cPS2PadDevice for port i, slot 0 (0x180 bytes tagged "PS2Pad").
 *
 * @param inputPads  the array to fill (On Tour pads)
 * @param n  its capacity (On Tour maxpads)
 * @return the number of devices created
 */
int cPadDevice::construct(cPadDevice** inputPads, int n)
{
    int i;
    if (n > 2) {
        n = 2;
    }
    for (i = 0; i < n; i++) {
        inputPads[i] = new ("PS2Pad", 0x4000000, 0) cPS2PadDevice(i, 0);
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("input/ps2pad", __13cPS2PadDeviceii);
#ifdef SKIP_ASM
/**
 * Constructs a PS2 pad device for a controller port and slot.
 *
 * Stores @p port (mPort) and @p slot (mSlot), zeroes the 36 bytes of mReserved and the sampling state words
 * mPhase..mActuator (+0x48..+0x5C; state 0: the port is opened on the next sample). Called by cPadDevice::construct.
 *
 * @param port  the controller port
 * @param slot  the multitap slot
 */
cPS2PadDevice::cPS2PadDevice(int port, int slot)
{
    mPort = port;
    mSlot = slot;
    memset(mReserved, 0, 36);
    mPressure = 0;
    mAnalog = 0;
    mModeSet = 0;
    mActuator = 0;
    mPhase = 0;
    mRetry = 0;
}
#endif

//100%
INCLUDE_ASM("input/ps2pad", _$_13cPS2PadDevice);
#ifdef SKIP_ASM
/**
 * Destroys a PS2 pad device: closes its controller port (scePadPortClose with mPort and mSlot). Slot 1 of
 * cPS2PadDevice_vtbl; the inline ~cPadDevice then stores cPadDevice_vtbl.
 */
cPS2PadDevice::~cPS2PadDevice()
{
    scePadPortClose(mPort, mSlot);
}
#endif

//100%
INCLUDE_ASM("input/ps2pad", sampleButtons__13cPS2PadDevicePfi);
#ifdef SKIP_ASM
static inline float Analog_326EB0(int v)
{
    if (v < 0)
        v = 0;
    return v * (1.0f / 255.0f);
}

/**
 * Samples a PS2 controller into button values, stepping the pad's connection state machine once per call.
 *
 * Opens the port when needed and follows the usual libpad setup sequence over the state word +0x48: wait for a stable
 * pad, read its type (digital or analogue), switch an analogue pad to locked analogue mode, enter pressure-sensitive
 * mode (+0x54 set when that works), align the actuators (+0x5C) and finally read (kPhaseRead). A lost or reset pad
 * goes back to kPhaseGetType.
 *
 * Once a read succeeds it fills 24 values in @p out: Select, Start, L3 and R3 as 0 or 1; then the d-pad (right, left,
 * up, down), triangle, circle, cross, square, L1, R1, L2 and R2, as pressure / 255 in pressure mode, else 0 or 1; then
 * the four analogue stick axes (+0x58 set; else zeros) split into eight half-axis values 0..1, with a dead zone of
 * about 48 steps either side of the centre. In kPhaseRead it also sends changed motor levels (+0x30, +0x38) with
 * scePadSetActDirect. Slot 2 of cPS2PadDevice_vtbl; cPadCache::cacheInput calls it for every pad.
 *
 * @param out  receives up to 24 button values
 * @return 24 when the pad was read, otherwise 0
 */
int cPS2PadDevice::sampleButtons(float* out, int)
{
    unsigned char data[32];
    int ok = 0;
    int ret;
    if (mPhase == cPS2PadDevice::kPhaseOpen) {
        int result = func_003FF708(mPort, mSlot, mPadBuf);
        if (result == kPadCallOk) {
            mPhase = result;
            mModeSet = 0;
            mActSmall = 0;
            mLastSmall = -1;
            mActBig = 0;
            mLastBig = -1;
        }
    }
    int state = scePadGetState(mPort, mSlot);
    if (state == kPadStateDisconnect || state == kPadStateError) {
        mPhase = cPS2PadDevice::kPhaseGetType;
        mModeSet = 0;
    }
    switch (mPhase) {
    case cPS2PadDevice::kPhaseGetType:
        if (state == kPadStateStable || state == kPadStateFindCTP1) {
            mPressure = 0;
            mAnalog = 0;
            mActuator = 0;
            int id = scePadInfoMode(mPort, mSlot, 1, 0);
            if (id != 0) {
                int ext = scePadInfoMode(mPort, mSlot, 2, 0);
                switch (ext) {
                case 0:
                    if (id == kPadIdDigital)
                        mPhase = cPS2PadDevice::kPhaseRead;
                    break;
                case kPadIdDigital:
                    mPhase = cPS2PadDevice::kPhaseSetMode;
                    break;
                case kPadIdAnalog:
                    mAnalog = 1;
                    mPhase = cPS2PadDevice::kPhaseSetMode;
                    break;
                }
            }
        }
        break;
    case cPS2PadDevice::kPhaseSetMode:
        if (mAnalog == 0 || mModeSet == 0) {
            int result = scePadSetMainMode(mPort, mSlot, 1, 3);
            if (result == kPadCallOk) {
                mModeSet = result;
                mPhase = cPS2PadDevice::kPhaseWaitMode;
            }
        } else {
            mPhase = cPS2PadDevice::kPhaseCheckPressure;
        }
        break;
    case cPS2PadDevice::kPhaseWaitMode:
        if (scePadGetState(mPort, mSlot) != kPadStateExecCmd)
            mPhase = cPS2PadDevice::kPhaseGetType;
        break;
    case cPS2PadDevice::kPhaseCheckPressure:
        if (scePadInfoPressMode(mPort, mSlot) == kPadCallOk)
            mPhase = cPS2PadDevice::kPhaseEnterPressure;
        else
            mPhase = cPS2PadDevice::kPhaseCheckActuators;
        break;
    case cPS2PadDevice::kPhaseEnterPressure:
        if (scePadEnterPressMode(mPort, mSlot) == kPadCallOk) {
            mRetry = 0;
            mPhase = cPS2PadDevice::kPhaseWaitPressure;
        }
        break;
    case cPS2PadDevice::kPhaseWaitPressure: {
        int result = scePadGetReqState(mPort, mSlot);
        if (result == kPadReqFailed) {
            mPhase = cPS2PadDevice::kPhaseGetType;
            mModeSet = 0;
        } else if (result == kPadReqComplete) {
            if (++mRetry >= 5) {
                mPressure = 1;
                mPhase = cPS2PadDevice::kPhaseCheckActuators;
            }
        } else {
            mRetry = 0;
        }
        break;
    }
    case cPS2PadDevice::kPhaseCheckActuators:
        if (scePadInfoAct(mPort, mSlot, -1, 0) != 0)
            mPhase = cPS2PadDevice::kPhaseAlignActuators;
        else
            mPhase = cPS2PadDevice::kPhaseRead;
        break;
    case cPS2PadDevice::kPhaseAlignActuators:
        if (scePadSetActAlign(mPort, mSlot, &cPS2PadDevice::actAlign) == kPadCallOk) {
            mRetry = 0;
            mPhase = cPS2PadDevice::kPhaseWaitActuators;
        }
        break;
    case cPS2PadDevice::kPhaseWaitActuators: {
        int result = scePadGetReqState(mPort, mSlot);
        if (result == kPadReqFailed) {
            mPhase = cPS2PadDevice::kPhaseGetType;
            mModeSet = 0;
        } else if (result == kPadReqComplete) {
            if (++mRetry >= 5) {
                mActuator = 1;
                mPhase = cPS2PadDevice::kPhaseRead;
            }
        } else {
            mRetry = 0;
        }
        break;
    }
    case cPS2PadDevice::kPhaseRead:
        if (scePadRead(mPort, mSlot, data) == 0 || data[0] != 0) {
            mPhase = cPS2PadDevice::kPhaseGetType;
            mModeSet = 0;
        } else {
            ok = 1;
        }
        break;
    }
    ret = 0;
    if (ok) {
        ret = 0x18;
        out[0] = !(data[2] & 0x01) ? 1.0f : 0.0f;
        out[1] = !(data[2] & 0x08) ? 1.0f : 0.0f;
        out[2] = !(data[2] & 0x02) ? 1.0f : 0.0f;
        out[3] = !(data[2] & 0x04) ? 1.0f : 0.0f;
        if (mPressure != 0) {
            out[4] = data[8] * (1.0f / 255.0f);
            out[5] = data[9] * (1.0f / 255.0f);
            out[6] = data[10] * (1.0f / 255.0f);
            out[7] = data[11] * (1.0f / 255.0f);
            out[8] = data[12] * (1.0f / 255.0f);
            out[9] = data[13] * (1.0f / 255.0f);
            out[10] = data[14] * (1.0f / 255.0f);
            out[11] = data[15] * (1.0f / 255.0f);
            out[12] = data[16] * (1.0f / 255.0f);
            out[13] = data[17] * (1.0f / 255.0f);
            out[14] = data[18] * (1.0f / 255.0f);
            out[15] = data[19] * (1.0f / 255.0f);
        } else {
            out[4] = !(data[2] & 0x20) ? 1.0f : 0.0f;
            out[5] = !(data[2] & 0x80) ? 1.0f : 0.0f;
            out[6] = !(data[2] & 0x10) ? 1.0f : 0.0f;
            out[7] = !(data[2] & 0x40) ? 1.0f : 0.0f;
            out[8] = !(data[3] & 0x10) ? 1.0f : 0.0f;
            out[9] = !(data[3] & 0x20) ? 1.0f : 0.0f;
            out[10] = !(data[3] & 0x40) ? 1.0f : 0.0f;
            out[11] = !(data[3] & 0x80) ? 1.0f : 0.0f;
            out[12] = !(data[3] & 0x04) ? 1.0f : 0.0f;
            out[13] = !(data[3] & 0x08) ? 1.0f : 0.0f;
            out[14] = !(data[3] & 0x01) ? 1.0f : 0.0f;
            out[15] = !(data[3] & 0x02) ? 1.0f : 0.0f;
        }
        if (mAnalog != 0) {
            out[16] = Analog_326EB0(((79 - data[4]) * 0xFF) / 79);
            out[17] = Analog_326EB0(((data[4] - 176) * 0xFF) / 79);
            out[18] = Analog_326EB0(((79 - data[5]) * 0xFF) / 79);
            out[19] = Analog_326EB0(((data[5] - 176) * 0xFF) / 79);
            out[20] = Analog_326EB0(((79 - data[6]) * 0xFF) / 79);
            out[21] = Analog_326EB0(((data[6] - 176) * 0xFF) / 79);
            out[22] = Analog_326EB0(((79 - data[7]) * 0xFF) / 79);
            out[23] = Analog_326EB0(((data[7] - 176) * 0xFF) / 79);
        } else {
            out[16] = 0.0f;
            out[17] = 0.0f;
            out[18] = 0.0f;
            out[19] = 0.0f;
            out[20] = 0.0f;
            out[21] = 0.0f;
            out[22] = 0.0f;
            out[23] = 0.0f;
        }
    }
    if (mPhase == cPS2PadDevice::kPhaseRead
        && (mActSmall != mLastSmall || mActBig != mLastBig)) {
        mActDirect[0] = mActSmall;
        mActDirect[1] = mActBig;
        mLastSmall = mActSmall;
        mLastBig = mActBig;
        scePadSetActDirect(mPort, mSlot, mActDirect);
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("input/ps2pad", numActuators__13cPS2PadDevice);
#ifdef SKIP_ASM
/**
 * Returns 2: a PS2 pad has two vibration actuators.
 *
 * Slot 3 of cPS2PadDevice_vtbl, overriding cPadDevice::numActuators (0).
 *
 * @return 2
 */
int cPS2PadDevice::numActuators()
{
    return 0x2;
}
#endif

//100%
INCLUDE_ASM("input/ps2pad", setActuator__13cPS2PadDeviceif);
#ifdef SKIP_ASM
static inline int clamp_327740(int v, int lo, int hi)
{
    if (v >= lo) {
        if (v > hi) {
            v = hi;
        }
    } else {
        v = lo;
    }
    return v;
}

/**
 * Sets one of a PS2 pad's vibration motors.
 *
 * kActuatorSmall (1) is the on/off motor: +0x30 = (@p level != 0). Any other actuator sets the variable motor:
 * +0x38 = level x
 * 205 + 50 clamped to 50..255, or 0 when @p level is 0. cPS2PadDevice::sampleButtons sends changed values to the pad. Slot 4 of
 * cPS2PadDevice_vtbl.
 *
 * @param mode  the actuator index (On Tour act)
 * @param level  the strength, 0..1 (On Tour frequency)
 */
void cPS2PadDevice::setActuator(int mode, float level)
{
    if (mode == kActuatorSmall) {
        mActSmall = level != 0.0f;
        return;
    }
    int* motorOut = (int*)(&mActBig);
    int speed;
    if (level != 0.0f) {
        int rawSpeed = (int)(level * 205.0f + 50.0f);
        speed = clamp_327740(rawSpeed, 50, 255);
    } else {
        speed = 0;
    }
    *motorOut = speed;
}
#endif

//100%
INCLUDE_ASM("input/ps2pad", cPadDevice__cPadDevice);
#ifdef SKIP_ASM
/**
 * Destroys a pad device: restores cPadDevice's vtable pointer, then frees the object when asked to. Retail's
 * out-of-line copy of the inline ~cPadDevice (input/ps2pad.h; slot 1 of cPadDevice_vtbl).
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cPadDevice__cPadDevice(cPadDevice* self, int flags)
{
    self->cPadDevice::~cPadDevice();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("input/ps2pad", numActuators__10cPadDevice);
#ifdef SKIP_ASM
/**
 * Base-class default: a pad device has no vibration actuators.
 *
 * @return 0
 */
int cPadDevice::numActuators()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("input/ps2pad", setActuator__10cPadDeviceif);
#ifdef SKIP_ASM
/**
 * Base-class default for driving a vibration actuator: does nothing.
 *
 * On Tour's version only fails an assert, which retail compiles out.
 */
void cPadDevice::setActuator(int, float)
{
}
#endif
