#ifndef INPUT_PS2PAD_H
#define INPUT_PS2PAD_H
#pragma interface

// cPS2PadDevice: one PS2 controller (a libpad port/slot): it opens the port, walks libpad's setup sequence (pad type,
// locked analogue mode, pressure mode, actuator alignment) one step per sample, reads the buttons / pressures / sticks
// into 24 values (sampleButtons) and drives the two vibration motors. cPadDevice_construct (the static
// cPadDevice::construct) makes one per port, at most two: `cMemMan_alloc(0x180, "PS2Pad", 0x4000000, 0)` +
// cPS2PadDevice_cPS2PadDevice(port i, slot 0), stored in cPadCache::PadDevices (input/padcache.h).
// EA's source: d:/ssx/code/source/input/ps2pad.cpp (preview assert path; the preview's class strings _vt$13cPS2PadDevice,
// "PS2Pad"). Retail code: unit input/inputparse (0x00326DF0..0x00327740, after cPadDevice_construct).
//
// Size 0x180: [R] the allocation in cPadDevice_construct. [O] On Tour's PSP counterpart cPSPPadDevice is 4 bytes (a
// vptr) - a different implementation, no member names to borrow.
// Base: cPadDevice (an interface: a vptr only; On Tour cPadDevice size 4; vtable cPadDevice_vtbl 0x0048E4B8, slots 1
// destructor cPadDevice__cPadDevice, 2 sampleButtons (pure: func_00411530), 3 numActuators (0), 4 setActuator (empty)).
// Its vptr is at 0: cPadDevice declares the virtuals and has no data. Vtable cPS2PadDevice_vtbl (0x0048E488, 4 slots:
// 1 the destructor _$_13cPS2PadDevice, 2 sampleButtons, 3 numActuators, 4 setActuator).
//
// A real polymorphic class over the empty interface cPadDevice (its vptr at 0x0, the data after it). Evidence tags:
//   [R] the constructor cPS2PadDevice_cPS2PadDevice (vptr, port 0x4, slot 0x8, memset(0xC, 0, 36), state words
//       0x48..0x5C) and the destructor _$_13cPS2PadDevice; the allocation size;
//   [P] tools/layout_xlate.py: the preview's slot-1/slot-2 bodies touch the same offsets (0x0..0x5C, +0x0 shift); the
//       preview has no cPS2PadDevice accessors, so it names nothing;
//   [U] how retail code uses the field (src/input/inputparse.cpp; the view sPad_326EB0 in cPS2PadDevice_sampleButtons
//       has the same member offsets; the field names below are from that use: libpad calls take port/slot, the setup
//       states, the motor values);
//   [O] none (see above).
// No member names are EA's.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h" /* __builtin_delete: the deleting destructors */

// cPadDevice: the pad interface. [O] On Tour class cPadDevice (0x4, the vptr only) declaring ~cPadDevice,
// sampleButtons (pure), numActuators, setActuator(int, float); [R] cPadDevice_vtbl 0x0048E4B8 has those four slots
// in that order (below); [U] cPadCache_purge deletes each device, cPadCache_cacheInput samples them, the pad cache's
// and the front end's vibration code call numActuators / setActuator. input/padcache.h forward-declares it
// (cPadCache::PadDevices).
// The destructor is inline: [R] cPS2PadDevice's destructor ends by storing cPadDevice_vtbl itself; retail's
// out-of-line copy cPadDevice__cPadDevice (slot 1 of cPadDevice_vtbl) stays a C function in input/inputparse.cpp.
struct cPadDevice {
    // 0x000: the vptr ([R] cPadDevice_vtbl / the derived device's vtable)
    static int construct(cPadDevice** inputPads, int n) __asm__("cPadDevice_construct");
    void clearAllVibrations() __asm__("cPadDevice_clearAllVibrations");

    virtual ~cPadDevice() {}                                                     // 1
    virtual int sampleButtons(float* values, int maxValues) = 0;                 // 2 ([O] cPSPPadDevice's parameters)
    virtual int numActuators() __asm__("cPadDevice_numActuators__FPv");         // 3 (0 here)
    virtual void setActuator(int act, float level) __asm__("cPadDevice_setActuator__FPv"); // 4 (empty here)

    // A DualShock's motor count: [U] cPS2PadDevice_numActuators returns 2 (cPadDevice's own returns 0); setActuator's
    // motors 0 and 1 (name ours).
    enum { kDualShockActuators = 2 };
};
RETAIL_VTABLE_ALIAS("_vt$10cPadDevice", "cPadDevice_vtbl")

CHECK_SIZE(cPadDevice, 0x4);

// libpad's pad states (scePadGetState). [R] scePadStateIntToStr's name table (seg/seg_2FE810): 0 DISCONNECT,
// 2 FINDCTP1, 5 EXECCMD, 6 STABLE, 7 ERROR; the enumerator names are ours, from those strings.
enum ePadState {
    kPadStateDisconnect = 0,
    kPadStateFindCTP1 = 2,
    kPadStateExecCmd = 5,
    kPadStateStable = 6,
    kPadStateError = 7
};

// libpad's request states (scePadGetReqState). [R] scePadReqIntToStr's name table: 0 COMPLETE, 1 FAILED, 2 BUSY
// (enumerator names ours, from those strings).
enum ePadReqState {
    kPadReqComplete = 0,
    kPadReqFailed = 1,
    kPadReqBusy = 2
};

// What libpad's port-open and command calls (func_003FF708, scePadSetMainMode, scePadEnterPressMode,
// scePadSetActAlign) return when they succeeded, and scePadInfoPressMode when the pad has pressure-sensitive buttons
// (name ours). [U] sampleButtons moves on only on 1; seg/seg_2FE810: the senders return 0 when the port is not open,
// scePadInfoPressMode returns whether the button mask is 0x3FFFF.
enum { kPadCallOk = 1 };

// Controller ids (scePadInfoMode term 1, the current id; term 2, the current extended id) that sampleButtons accepts
// (names ours). [U] sampleButtons reads a pad whose id is 4 with no extended id straight away, sets mAnalog for
// extended id 7 and puts a pad with extended id 4 or 7 into locked analogue mode first.
enum ePadId {
    kPadIdDigital = 4,
    kPadIdAnalog = 7
};

struct cPS2PadDevice : cPadDevice {
    // sampleButtons' setup steps (mPhase), one per sample (names ours). [U] sampleButtons: open the port, wait for a
    // stable pad and read its type, lock analogue mode and wait for it, try pressure mode (query, enter, wait), align
    // the actuators (query, align, wait), then read the pad every sample; a lost pad goes back to kPhaseGetType.
    enum ePhase {
        kPhaseOpen = 0,
        kPhaseGetType = 1,
        kPhaseSetMode = 2,
        kPhaseWaitMode = 3,
        kPhaseCheckPressure = 4,
        kPhaseEnterPressure = 5,
        kPhaseWaitPressure = 6,
        kPhaseCheckActuators = 7,
        kPhaseAlignActuators = 8,
        kPhaseWaitActuators = 9,
        kPhaseRead = 10
    };
    // The two DualShock motors setActuator drives (names ours). [U] setActuator turns 1's level into on / off
    // (mActSmall) and any other into a speed of 50..255 (mActBig); the front end's rumble test passes 0 and 1.
    enum eActuator {
        kActuatorBig = 0,
        kActuatorSmall = 1
    };

    // 0x000: cPadDevice's vptr ([R] ctor / dtor cPS2PadDevice_vtbl, then the dtor stores cPadDevice_vtbl)
    int mPort;                      // 0x004 [R] ctor's port argument; [U] first argument of every libpad call (open
                                    //       func_003FF708, state scePadGetState, read scePadRead, close scePadPortClose ...)
    int mSlot;                      // 0x008 [R] ctor's slot argument (0); [U] second argument of the libpad calls
    char mReserved[0x24];           // 0x00C [R] the ctor zeroes 36 bytes (memset(this + 0xC, 0, 36)); never read
                                    //       or written otherwise (name ours, for that: no use names it)
    int mActSmall;                  // 0x030 [U] setActuator(1, level): level != 0; sampleButtons sends it as the small
                                    //       motor's byte (actDirect[0], an lbu of the low byte) when it changed; open = 0
    int mLastSmall;                 // 0x034 [U] sampleButtons: the last value sent (open = -1)
    int mActBig;                    // 0x038 [U] setActuator(other, level): level * 205 + 50 clamped to 50..255, or 0;
                                    //       sent as actDirect[1] (lbu of the low byte); open = 0
    int mLastBig;                   // 0x03C [U] sampleButtons: the last value sent (open = -1)
    unsigned char mActDirect[8];    // 0x040 [U] sampleButtons stores [0] / [1] (sb) and passes &mActDirect to
                                    //       scePadSetActDirect (libpad's actuator-direct call: a 6-byte table; 8 with the
                                    //       padding to 0x48)
    int mPhase;                     // 0x048 [R] ctor 0 (open the port on the next sample); [U] sampleButtons' setup state
                                    //       ePhase, kPhaseOpen .. kPhaseRead
    int mRetry;                     // 0x04C [R] ctor 0; [U] sampleButtons counts failed pressure / actuator requests to 5
    int mModeSet;                   // 0x050 [R] ctor 0; [U] set once the analogue mode lock was accepted
    int mPressure;                  // 0x054 [R] ctor 0; [U] 1 = pressure-sensitive mode: the 12 buttons are value / 255
    int mAnalog;                    // 0x058 [R] ctor 0; [U] 1 = an analogue pad: the sticks are read
    int mActuator;                  // 0x05C [R] ctor 0; [U] sampleButtons sets 1 after the actuator alignment
    char unk_060[0x20];             // 0x060 never accessed (likely padding that aligns the DMA buffer below)
    unsigned char mPadBuf[0x100];   // 0x080 [U] sampleButtons passes this + 0x80 to the port-open call func_003FF708
                                    //       (libpad's 256-byte DMA buffer); the 0x180 allocation ends with it

    cPS2PadDevice(int port, int slot) __asm__("cPS2PadDevice_cPS2PadDevice");
    virtual ~cPS2PadDevice();
    virtual int sampleButtons(float* out, int maxValues) __asm__("cPS2PadDevice_sampleButtons");
    virtual int numActuators() __asm__("cPS2PadDevice_numActuators__FPv");
    virtual void setActuator(int mode, float level) __asm__("cPS2PadDevice_setActuator");

    static unsigned char actAlign __asm__("cPS2PadDevice_actAlign");
};
RETAIL_VTABLE_ALIAS("_vt$13cPS2PadDevice", "cPS2PadDevice_vtbl")

CHECK_OFFSET(cPS2PadDevice, mPort, 0x004);
CHECK_OFFSET(cPS2PadDevice, mSlot, 0x008);
CHECK_OFFSET(cPS2PadDevice, mReserved, 0x00C);
CHECK_OFFSET(cPS2PadDevice, mActSmall, 0x030);
CHECK_OFFSET(cPS2PadDevice, mLastSmall, 0x034);
CHECK_OFFSET(cPS2PadDevice, mActBig, 0x038);
CHECK_OFFSET(cPS2PadDevice, mLastBig, 0x03C);
CHECK_OFFSET(cPS2PadDevice, mActDirect, 0x040);
CHECK_OFFSET(cPS2PadDevice, mPhase, 0x048);
CHECK_OFFSET(cPS2PadDevice, mRetry, 0x04C);
CHECK_OFFSET(cPS2PadDevice, mModeSet, 0x050);
CHECK_OFFSET(cPS2PadDevice, mPressure, 0x054);
CHECK_OFFSET(cPS2PadDevice, mAnalog, 0x058);
CHECK_OFFSET(cPS2PadDevice, mActuator, 0x05C);
CHECK_OFFSET(cPS2PadDevice, unk_060, 0x060);
CHECK_OFFSET(cPS2PadDevice, mPadBuf, 0x080);
CHECK_SIZE(cPS2PadDevice, 0x180);

extern void* cPadDevice_vtbl[];

#endif /* INPUT_PS2PAD_H */
