#include "common.h"
#include "sound/bankmanager.h"
#include "vtable.h"
#include "sound/controller.h"
#include "sound/bankmonitor.h"
#include "sound/streamsys.h"
#include "sound/soundsys.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"
#include "sound/crowdsys.h"
#include "sound/musicsys.h"
#include "sound/speechsys.h"

//100%
INCLUDE_ASM("sound/controller", cController_cController);
#ifdef SKIP_ASM
/**
 * Constructs the sound controller: the crowd, music and speech systems over the shared virtual bases.
 *
 * In a complete cController g++ 2.95 first builds the virtual bases cSoundSys (+0x5728), cBankManager (+0x5730) and
 * cStreamSys (+0x6200); a not-in-charge construction (cSSXAudio's) gets the vtable fix-up instead. Then execFlag is
 * cleared.
 *
 * @param maxBanks    the maximum number of banks
 * @param maxStreams  the maximum number of streams
 * @param audioMode   the audio mode passed to the bases
 */
cController::cController(int maxBanks, int maxStreams, int audioMode)
    : cSoundSys(audioMode), cBankManager(maxBanks, audioMode), cStreamSys(maxBanks, maxStreams, audioMode),
      cCrowdSys(maxBanks, maxStreams, audioMode), cMusicSys(maxBanks, maxStreams, audioMode),
      cSpeechSys(maxBanks, maxStreams, audioMode)
{
    execFlag = 0;
}
#endif

//100%
INCLUDE_ASM("sound/controller", _$_11cController);
#ifdef SKIP_ASM
extern "C" void cBankManager__cBankManager(void* self, int flags) __asm__("_$_12cBankManager");
extern "C" void cCrowdSys__cCrowdSys(void* self, int flags) __asm__("_$_9cCrowdSys");
extern "C" void cStreamSys__cStreamSys(void* self, int flags) __asm__("_$_10cStreamSys");
extern "C" void cSoundSys__cSoundSys(void* self, int flags) __asm__("_$_9cSoundSys");
extern "C" void cSpeechSys__cSpeechSys(char* self, int flags) __asm__("_$_10cSpeechSys");
extern "C" void cMusicSys__cMusicSys(char* self, int flags) __asm__("_$_9cMusicSys");

struct sSsVEntryB478 {
    short delta;
    short index;
    void* fn;
};
struct sSsVtblAB478 {
    sSsVEntryB478 e[4];
} __attribute__((aligned(8)));
struct sSsVtblBB478 {
    sSsVEntryB478 e[8];
} __attribute__((aligned(8)));
struct sSsVtblCB478 {
    sSsVEntryB478 e[7];
} __attribute__((aligned(8)));
extern const sSsVtblAB478 cController_cSoundSys_vtbl;
extern const sSsVtblBB478 cController_cBankMonitor_vtbl;
extern const sSsVtblCB478 cController_cBankManager_vtbl;

// cController's vtable and virtual-base pointers are implicit in the real class; the hand-written dtor reaches them at
// their retail offsets: the cMusicSys part at +0x118 (its vptr at +0x5558), the cSpeechSys part at +0x5560 (vptr
// +0x571C), and the shared cBankManager through the cMusicSys path (**(this + 0x118); its vptr at +0x1D4, the
// cBankMonitor vptr at +0xAB0, the cSoundSys virtual-base pointer at +0x1D8).
#define BM_B478 (**(char***)((char*)self + 0x118))
#define SOUNDSYS_B478 (*(char**)(BM_B478 + 0x1D8))

#if RETAIL_VTABLES
/**
 * Destroys the sound controller and its crowd, music and speech systems (and the shared virtual bases when complete).
 *
 * PORT: hand-written g++ 2.95 virtual-base destruction: retail computes the cMusicSys and cSpeechSys sub-object
 * addresses before the vtable stores, which g++'s own ~cController() does not (it computes them at the calls). It
 * installs the cController vtables in the three vptrs and in the shared virtual bases (reached through the cMusicSys
 * path), with this-adjusted stack copies when not in charge, runs the base destructors (cSpeechSys, cMusicSys,
 * cCrowdSys, then cStreamSys, cBankManager and cSoundSys when bit 1 of @p flags is set) and deletes the object when
 * bit 0 is set.
 *
 * @param flags  g++ 2.95 destructor flags; bit 0 deletes the object, bit 1 destroys the virtual bases
 */
extern "C" void cController_destroy(cController* self, int flags) __asm__("_$_11cController");
extern "C" void cController_destroy(cController* self, int flags)
{
    char* mon = (char*)self + 0x118;
    char* bank = (char*)self + 0x5560;
    VPTR_AT(self, CONTROLLER_MUSICSYS_VPTR) = cMusicSys_vtbl;
    VPTR_AT(self, CONTROLLER_SPEECHSYS_VPTR) = cSpeechSys_vtbl;
    VPTR_AT(self, BANKSYS_VPTR) = cCrowdSys_vtbl;
    VPTR_OF(cSoundSys, SOUNDSYS_B478) = (void**)&cController_cSoundSys_vtbl;
    VPTR_AT(BM_B478, BANKMANAGER_MONITOR_VPTR) = (void**)&cController_cBankMonitor_vtbl;
    VPTR_AT(BM_B478, BANKMANAGER_VPTR) = (void**)&cController_cBankManager_vtbl;
    if (flags == 0) {
        sSsVtblAB478 soundSysVtbl = cController_cSoundSys_vtbl;
        VPTR_OF(cSoundSys, SOUNDSYS_B478) = (void**)&soundSysVtbl;
        char* base1 = SOUNDSYS_B478 - 0x5728;
        int soundSysAdjust = ((char*)self) - base1;
        soundSysVtbl.e[1].delta = cController_cSoundSys_vtbl.e[1].delta + soundSysAdjust;
        sSsVtblBB478 bankMonitorVtbl = cController_cBankMonitor_vtbl;
        VPTR_AT(BM_B478, BANKMANAGER_MONITOR_VPTR) = (void**)&bankMonitorVtbl;
        char* base2 = BM_B478 - 0x5730;
        int bankMgrAdjust = ((char*)self) - base2;
        bankMonitorVtbl.e[1].delta = cController_cBankMonitor_vtbl.e[1].delta + bankMgrAdjust;
        bankMonitorVtbl.e[5].delta = cController_cBankMonitor_vtbl.e[5].delta + bankMgrAdjust;
        sSsVtblCB478 bankMgrVtbl = cController_cBankManager_vtbl;
        VPTR_AT(BM_B478, BANKMANAGER_VPTR) = (void**)&bankMgrVtbl;
        bankMgrVtbl.e[1].delta = cController_cBankManager_vtbl.e[1].delta + bankMgrAdjust;
    }
    cSpeechSys__cSpeechSys(bank, 0);
    cMusicSys__cMusicSys(mon, 0);
    cCrowdSys__cCrowdSys(((char*)self), 0);
    if (flags & 2) {
        cStreamSys__cStreamSys(*(char**)((char*)self + 0x118), 0);
        cBankManager__cBankManager(BM_B478, 0);
        cSoundSys__cSoundSys(SOUNDSYS_B478, 0);
    }
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#else
/**
 * Destroys the sound controller: nothing of its own to free.
 *
 * C++ then destroys its speech, music and crowd systems and, in a complete object, the shared virtual bases
 * (cStreamSys, cBankManager, cSoundSys), in that order.
 */
cController::~cController()
{
}
#endif /* RETAIL_VTABLES */
#undef SOUNDSYS_B478
#undef BM_B478
#endif

//100%
INCLUDE_ASM("sound/controller", cBankMonitorInstance_Update);
#ifdef SKIP_ASM
extern "C" int cBankMonitorInstance_IsFree(cBankMonitorInstance* self);
extern "C" void cBankMonitorInstance_Update3D(cBankMonitorInstance* voice, cBankMonitor* bm, float v);

/**
 * Updates one bank-monitor instance for a frame.
 *
 * Only when the instance is in use (cBankMonitorInstance_IsFree returns 0) and @p time is positive: calls the
 * member-function callback mCallback on the controller (if set), then cBankMonitorInstance_Update3D with the
 * controller's bank monitor (the shared cBankManager's BankMonitor, or 0 without a controller).
 *
 * @param controller  the controller (On Tour cController* Monitor)
 * @param time   elapsed time (On Tour Time)
 */
void cBankMonitorInstance::Update(cController* controller, float time)
{
    if (IsFree() == 0 && time > 0.0f) {
        if (mCallback) {
            (controller->*mCallback)(this, time);
        }
        this->Update3D(controller, time);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/controller", cController_BANKMONITOR_Update);
#ifdef SKIP_ASM
/**
 * Updates all 64 bank-monitor instances.
 *
 * Uses a time of 0 when the bank monitor's pause flag (mBankMonitorPaused) is set, then calls
 * cBankMonitorInstance_Update for each instance of mBankMonitorInstance.
 *
 * @param time  elapsed time (On Tour Time)
 */
void cController::BANKMONITOR_Update(float time)
{
    if (mBankMonitorPaused != 0) {
        time = 0.0f;
    }
    for (int i = 0; i < 64; i++) {
        mBankMonitorInstance[i].Update(this, time);
    }
}
#endif

//100%
INCLUDE_ASM("sound/controller", cMonitorInstance_Update);
#ifdef SKIP_ASM
/**
 * Updates one monitor instance by 10 ms: when active and its count drops below 5, calls its callback on the controller
 * (pointer to member); a nonzero result resets the instance (cMonitorInstance_Reset), else the count is re-armed by the
 * period.
 *
 * @param monitor  the controller whose member the callback is
 */
void cMonitorInstance::Update(cController* monitor)
{
    if (mEnabled) {
        if ((mCountdown -= 10) < 5) {
            if ((monitor->*mCallback)(this)) {
                Reset();
            } else {
                mCountdown += mCountReset;
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/controller", cController_MONITOR_Update);
#ifdef SKIP_ASM
/**
 * Updates the monitors unless paused: cMonitor_MONITOR_Update and then each of the 48 monitor instances
 * (cMonitorInstance_Update).
 *
 * It fills slot 1 of cSSXAudio's cBankMonitor vtable (D_00483640), where cBankMonitor has cMonitor_MONITOR_Update.
 */
void cController::MONITOR_Update()
{
    cBankManager* bankManager = this;
    cBankMonitor& bm = *bankManager;
    if (bankManager->mPaused == 0) {
        bm.cMonitor::MONITOR_Update();
        for (int i = 0; i < 48; i++) {
            mMonitorInstance[i].Update(this);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/controller", cController_Update);
#ifdef SKIP_ASM
/**
 * Updates the sound controller each frame: async loads, crowd, bank monitor, music, speech and streams.
 *
 * Runs cAsyncSys_ASYNCSYS_Update, cCrowdSys_Update (crowd), the bank monitor's vtable slot 5 (BANKMONITOR_Update) with
 * @p frameTime, cMusicSys_UpdateSong (music), cSpeechSys_Update (speech) and cStreamSys_STREAM_Update (streams). cSSXAudio_Update calls it.
 *
 * @param frameTime  the frame time
 */
void cController::Update(float frameTime)
{
    cMusicSys* sys = this;
    ASYNCSYS_Update();
    cCrowdSys::Update();
    cBankManager* bankMan = this;
    bankMan->BANKMONITOR_Update(frameTime);
    sys->UpdateSong();
    cSpeechSys::Update();
    sys->STREAM_Update();
}
#endif
