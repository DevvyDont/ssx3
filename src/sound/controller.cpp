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
cController::~cController()
{
}
#endif

//100%
INCLUDE_ASM("sound/controller", Update__20cBankMonitorInstanceP11cControllerf);
#ifdef SKIP_ASM
/**
 * Updates one bank-monitor instance for a frame.
 *
 * Only when the instance is in use (cBankMonitorInstance::IsFree returns 0) and @p time is positive: calls the
 * member-function callback mCallback on the controller (if set), then cBankMonitorInstance::Update3D with the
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
INCLUDE_ASM("sound/controller", BANKMONITOR_Update__11cControllerf);
#ifdef SKIP_ASM
/**
 * Updates all 64 bank-monitor instances.
 *
 * Uses a time of 0 when the bank monitor's pause flag (mBankMonitorPaused) is set, then calls
 * cBankMonitorInstance::Update for each instance of mBankMonitorInstance.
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
INCLUDE_ASM("sound/controller", Update__16cMonitorInstanceP11cController);
#ifdef SKIP_ASM
/**
 * Updates one monitor instance by 10 ms: when active and its count drops below 5, calls its callback on the controller
 * (pointer to member); a nonzero result resets the instance (cMonitorInstance::Reset), else the count is re-armed by
 * the period.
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
INCLUDE_ASM("sound/controller", MONITOR_Update__11cController);
#ifdef SKIP_ASM
/**
 * Updates the monitors unless paused: cMonitor::MONITOR_Update and then each of the 48 monitor instances
 * (cMonitorInstance::Update).
 *
 * It fills slot 1 of cSSXAudio's cBankMonitor vtable (D_00483640), where cBankMonitor has cMonitor::MONITOR_Update.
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
INCLUDE_ASM("sound/controller", Update__11cControllerf);
#ifdef SKIP_ASM
/**
 * Updates the sound controller each frame: async loads, crowd, bank monitor, music, speech and streams.
 *
 * Runs cAsyncSys::ASYNCSYS_Update, cCrowdSys::Update (crowd), the bank monitor's vtable slot 5 (BANKMONITOR_Update)
 * with
 * @p frameTime, cMusicSys::UpdateSong (music), cSpeechSys::Update (speech) and cStreamSys::STREAM_Update (streams). cSSXAudio::Update calls it.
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
