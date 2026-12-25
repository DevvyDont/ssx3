#include "common.h"
#include "ealib/snd.h"
#include "sound/bankmonitor.h"
#include "sound/bankmanager.h"
#include "sound/soundsys.h"
#include "sound/streamsys.h"
#include "main/game.h"
#include "sound/ps2soundman.h"
#include "sound/crowdsys.h"
#include "sound/banksys.h"
#include "sound/ssxaudio.h"
#include "be/beintoption.h"
#include "be/beintnewrace.h"
#include "scripter/ssxscriptengine.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "ai/riderhandler.h"
#include "object/instancenode.h"
#include "be/beintaggression.h"
#include "be/beintplayer.h"
#include "replay/replay.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"

//100%
INCLUDE_ASM("sound/banksys", cBankSys_cBankSys);
#ifdef SKIP_ASM
class cBankMonitorInstance;

// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
#include "ai/ridermetrix.h"

/**
 * Constructs the cBankSys part of the audio system and allocates its bank and patch tables.
 *
 * In a complete cBankSys it also builds the shared virtual bases (cSoundSys, cBankManager); g++ 2.95 does that, and
 * the vtable fix-up of a not-in-charge construction, itself. Records the instance in gBankSys and allocates the
 * 4-entry "mBank" and "mPath" tables (one entry per play-option level).
 *
 * @param count      maximum number of banks (On Tour MaxBanks), passed to cBankManager
 * @param audioMode  the audio mode (On Tour eSOUNDDEF_MODE), passed to the base constructors
 */
cBankSys::cBankSys(int count, int audioMode) : cSoundSys(audioMode), cBankManager(count, audioMode)
{
    gBankSys = this;
    mBank = new ("mBank", 0, 0) int[4];
    mPatch = new ("mPath", 0, 0) int[4];
}
#endif

//100%
INCLUDE_ASM("sound/banksys", _$_8cBankSys);
#ifdef SKIP_ASM
/**
 * Destroys the bank SFX system: frees mBank and mPatch and clears gBankSys.
 *
 * g++ 2.95 restores the class's vtables first (the stack-copy fix-up when a derived class destroys it) and, for a
 * complete object, destroys the virtual bases cBankManager and cSoundSys afterwards.
 */
cBankSys::~cBankSys()
{
    if (mBank) cMemMan_free(mBank);
    if (mPatch) cMemMan_free(mPatch);
    gBankSys = 0;
}
#endif

//100%
INCLUDE_ASM("sound/banksys", Play2DCallback__8cBankSysP16cMonitorInstance);
#ifdef SKIP_ASM
// A timer's callback: the echo of a sound (SFX_End), or a sound that was given a delay (SFX_Play2D). The timer holds
// what to play.
int cBankSys::Play2DCallback(cMonitorInstance* timer)
{
    gBankSys->SFX_Begin(timer->mData1, timer->mData2);
    gBankSys->OPTS_VolControl((float*)timer->mPtr);
    gBankSys->OPTS_Vol(timer->mData3);
    gBankSys->SFX_End();
    return 1;
}
#endif
//100%
INCLUDE_ASM("sound/banksys", Play2DCallbackWithPitchMult__8cBankSysP16cMonitorInstance);
#ifdef SKIP_ASM
int cBankSys::Play2DCallbackWithPitchMult(cMonitorInstance* timer)
{
    gBankSys->SFX_Begin(timer->mData1, timer->mData2);
    gBankSys->OPTS_VolControl((float*)timer->mPtr);
    gBankSys->OPTS_Vol(timer->mData3);
    gBankSys->OPTS_PitchMult(timer->mData4);
    gBankSys->SFX_End();
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/banksys", SFX_End__8cBankSys);
#ifdef SKIP_ASM
extern "C" int SNDBANK_play(int bank, int id, void* ch);

// Plays the sound that SFX_Begin began, with the options set since, and returns its handle (negative when it can't
// play). A sound with a place starts silent, and its monitor sets the volume from the distance. Each echo is a timer
// that plays the sound again.
int cBankSys::SFX_End()
{
    int baseVol = OPTS_GetVol();
    if (OPTS_GetPos() != 0) {
        OPTS_Vol(0);
    } else if (OPTS_GetVolControl() != 0) {
        OPTS_ScaleVol(*OPTS_GetVolControl());
    }
    int inst = OPTS_Instance();
    SNDSYS_entercritical();
    int handle = SNDBANK_play(BANK_Handle(mBank[inst]), mPatch[inst], OPTS_Current());
    SNDSYS_leavecritical();
    if (handle >= 0 || !OPTS_GetCloseOnEnd()) {
        cBankMonitorInstance* sound = BANKMONITOR_Create(handle, baseVol, MONITOR_BANK);
        if (sound != 0) {
            sound->SetBank(BANK_Handle(mBank[inst]), mPatch[inst]);
        }
        cDelayOpts* echo = OPTS_GetDelay();
        if (echo->mCount > 0) {
            int time = 0;
            int volume = baseVol * echo->mLevel / 100;
            while (echo->mCount > 0) {
                echo->mCount--;
                time += echo->mTime;
                volume = volume * echo->mFeedback / 100;
                if (volume > 127) {
                    volume = 127;
                }
                if (volume < 0) {
                    volume = 0;
                }
                if (volume == 0) {
                    break;
                }
                MONITOR_Create(time, &cBankSys::Play2DCallback, OPTS_GetVolControl(), mBank[inst], mPatch[inst],
                               volume, 0);
            }
        }
    }
    OPTS_Close();
    return handle;
}
#endif
