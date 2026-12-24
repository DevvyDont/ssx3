#include "common.h"
#include "ealib/snd.h"
#include "sound/bankmonitor.h"
#include "sound/bankmanager.h"
#include "sound/soundsys.h"
#include "sound/streamsys.h"
#include "main/game.h"
#include "sound/ps2soundman.h"
#include "sound/crowdsys.h"
#include "sound/midisys.h"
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

#ifdef SKIP_ASM
class cBankMonitorInstance;
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern "C" void SNDSYS_entercritical();
extern "C" void SNDSYS_leavecritical();
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/midisys", cMidiSys_cMidiSys);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label

/**
 * Constructs a cMidiSys, the MIDI part of the audio system.
 *
 * Builds cBankSys first (and, in a complete cMidiSys, the shared virtual bases: g++ 2.95 does that and the vtable
 * fix-up itself), initialises the MIDI player (SNDmidiinit), allocates the 4-entry "MIDIBANKS" table and records the
 * instance in cMidiSys_instance.
 *
 * @param count      maximum number of banks
 * @param audioMode  the audio mode (eSOUNDDEF_MODE), passed to the base constructors
 */
cMidiSys::cMidiSys(int count, int audioMode)
    : cSoundSys(audioMode), cBankManager(count, audioMode), cBankSys(count, audioMode)
{
    SNDmidiinit();
    mMidiBanks = new ("MIDIBANKS", 0, 0) tMidiBank[4];
    cMidiSys_instance = this;
}
#endif

//100%
INCLUDE_ASM("sound/midisys", _$_8cMidiSys);
#ifdef SKIP_ASM
/**
 * Destroys the MIDI sound system: frees mMidiBanks, clears cMidiSys_instance (the instance the ctor stored) and shuts
 * the MIDI player down (SNDmidirestore).
 *
 * g++ 2.95 then runs the cBankSys base destructor and, for a complete object, destroys the virtual bases.
 */
cMidiSys::~cMidiSys()
{
    if (mMidiBanks) cMemMan_free(mMidiBanks);
    cMidiSys_instance = 0;
    SNDmidirestore();
}
#endif

//100%
INCLUDE_ASM("sound/midisys", cMidiSys_OpenMidiOpts);
#ifdef SKIP_ASM
/**
 * Opens a play-option level for a MIDI sequence: pushes a level with the defaults and records the bank and sequence.
 *
 * Same push as cCrowdSys_OpenObjectOpts (default channel, delay {100, 0, 90, 50}, mMapToMaxVol 0x7F, mCloseOnEnd 1); then
 * mMidiBanks[level] gets (@p bankIndex, @p midiData). cMidiSys_PlayMidi plays it. The crowd cheers and loops and cMidiSys_EchoCallback use it.
 *
 * @param bankIndex  the bank (cBankManager bank index)
 * @param midiData  the MIDI sequence data in that bank
 */
void cMidiSys::OpenMidiOpts(int bankIndex, int midiData)
{
    cBankManager* bankMgr = this;
    cBankMonitor& playOpts = *bankMgr;
    bankMgr->mInst++;
    playOpts.mCurrent[bankMgr->mInst] = bankMgr->mDefault;
    bankMgr->mPosition[bankMgr->mInst] = 0;
    playOpts.mPosStatic[bankMgr->mInst] = 0;
    playOpts.mBaseVol[bankMgr->mInst] = playOpts.mCurrent[bankMgr->mInst].vol;
    playOpts.mVolControl[bankMgr->mInst] = 0;
    playOpts.mCallback[bankMgr->mInst] = 0;
    playOpts.mPtr[bankMgr->mInst] = 0;
    playOpts.mViewport[bankMgr->mInst] = 0;
    playOpts.mVanish[bankMgr->mInst] = 0;
    playOpts.mRadius[bankMgr->mInst] = 0;
    playOpts.mDelay[bankMgr->mInst].mCount = 0;
    playOpts.mDelay[bankMgr->mInst].mTime = 100;
    playOpts.mDelay[bankMgr->mInst].mFeedback = 90;
    playOpts.mDelay[bankMgr->mInst].mLevel = 50;
    playOpts.mExternalVol[bankMgr->mInst] = 0;
    playOpts.mTwoPlayerPan[bankMgr->mInst] = 0;
    playOpts.mTwoPlayerSide[bankMgr->mInst] = 0;
    playOpts.mMapToMaxVol[bankMgr->mInst] = 0x7F;
    playOpts.mCloseOnEnd[bankMgr->mInst] = 1;
    mMidiBanks[this->mInst].mBank = bankIndex;
    mMidiBanks[this->mInst].mpData = (void*)midiData;
}
#endif

//100%
INCLUDE_ASM("sound/midisys", cMidiSys_PlayMidi);
#ifdef SKIP_ASM
extern "C" int SNDMIDI_play(void* ch, int id, int bank, int a3);

#define SND_86B8_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_86B8_MAX(a, b) ((a) > (b) ? (a) : (b))
#define SND_86B8_FMAX(a, b) ((a) >= (b) ? (a) : (b))

// On Tour: cBankInstance::GetStatus() / Handle(), cBankManager::BANK_Used(int) / BANK_Handle(int).
static inline int snd86B8Status(cBankInstance* e)
{
    return e->mBankStatus;
}
static inline int snd86B8InstHandle(cBankInstance* e)
{
    return e->mBankHandle;
}
static inline bool snd86B8Used(cBankManager* m, int id)
{
    return snd86B8Status(&m->mBank[id]) == 1;
}
static inline int snd86B8Handle(cBankManager* m, int id)
{
    if (snd86B8Used(m, id)) return snd86B8InstHandle(&m->mBank[id]);
    return -1;
}

/**
 * Plays the MIDI sequence of the current play-option level, registers its voice and its echoes, and pops the level.
 *
 * A positioned sound starts at volume 0 (the monitor sets it); otherwise the base volume is scaled by the vol control
 * (clamped 0..127). When the level has no 3D radius (mRadius 0) and the bank is loaded, SNDMIDI_play starts the
 * sequence now (in a sound-driver critical section). The voice goes to cBankMonitor_BANKMONITOR_Create(.., type 2) and
 * cBankMonitorInstance_SetMIDI records the sequence and bank on it. Each delay echo (count, step, decay % and first-echo %) adds a
 * monitor (cMonitor_MONITOR_Create, callback cMidiSys_EchoCallback) at the accumulated delay and decayed volume, until
 * the volume reaches 0. Pops the level (cur--).
 *
 * @return the voice handle, or -1
 */
int cMidiSys::PlayMidi()
{
    cBankManager* bankMgr = this;
    cBankMonitor& playOpts = *bankMgr;
    int BaseVol = playOpts.mBaseVol[playOpts.mInst];
    if (bankMgr->mPosition[bankMgr->mInst] != 0) {
        playOpts.mBaseVol[bankMgr->mInst] = 0;
        playOpts.mCurrent[bankMgr->mInst].vol = SND_86B8_MAX(0,
                SND_86B8_MIN(playOpts.mBaseVol[playOpts.mInst], 0x7F));
    } else if (playOpts.mVolControl[playOpts.mInst] != 0) {
        float gain = *(float*)playOpts.mVolControl[playOpts.mInst];
        playOpts.mBaseVol[bankMgr->mInst] =
                (int)SND_86B8_FMAX(SND_86B8_MIN((float)playOpts.mBaseVol[playOpts.mInst] * gain, 127.0f), 0.0f);
        playOpts.mCurrent[playOpts.mInst].vol = SND_86B8_MAX(0, SND_86B8_MIN(playOpts.mBaseVol[playOpts.mInst],
                0x7F));
    }
    int Inst = this->mInst;
    int Handle = -1;
    int bank = snd86B8Handle(this, mMidiBanks[Inst].mBank);
    cBankMonitor& levelOpts = *this;
    if (levelOpts.mRadius[levelOpts.mInst] == 0.0f && bank >= 0) {
        int sound = (int)mMidiBanks[Inst].mpData;
        SNDSYS_entercritical();
        Handle = SNDMIDI_play(&this->mCurrent[this->mInst],
                sound, bank, -1);
        SNDSYS_leavecritical();
    }
    cBankMonitor& monitor = *this;
    cBankMonitorInstance* Mon = monitor.BANKMONITOR_Create(Handle, BaseVol, MONITOR_MIDI);
    if (Mon != 0) {
        Mon->SetMIDI((int)mMidiBanks[Inst].mpData, bank);
    }
    cDelayOpts* Delay = &this->mDelay[this->mInst];
    if (Delay->mCount > 0) {
        int DelayTime = 0;
        int Vol = BaseVol * Delay->mLevel / 100;
        while (Delay->mCount > 0) {
            Delay->mCount--;
            DelayTime += Delay->mTime;
            Vol = Vol * Delay->mFeedback / 100;
            if (Vol > 0x7F) Vol = 0x7F;
            if (Vol < 0) Vol = 0;
            if (Vol == 0) break;
            cBankMonitor& opts = *this;
            opts.MONITOR_Create(DelayTime, &cMidiSys::EchoCallback, opts.mVolControl[opts.mInst],
                    mMidiBanks[Inst].mBank, (int)mMidiBanks[Inst].mpData, Vol, 0);
        }
    }
    this->mInst--;
    return Handle;
}
#endif

//100%
INCLUDE_ASM("sound/midisys", cMidiSys_EchoCallback);
#ifdef SKIP_ASM
/**
 * Monitor callback for a MIDI echo: plays the monitor's sequence again at its volume through cMidiSys_instance.
 *
 * Opens a level (cMidiSys_OpenMidiOpts) with the bank (+0x1C) and sequence (+0x20) of the monitor instance, sets the vol
 * control (+0x18) and the volume (+0x24, clamped to 0x7F and 0) and plays it (cMidiSys_PlayMidi). cMidiSys_PlayMidi
 * installs it for each echo.
 *
 * @param obj  the monitor instance
 * @return 1
 */
int cMidiSys::EchoCallback(cMonitorInstance* obj)
{
    cMidiSys_instance->OpenMidiOpts(obj->mData1, obj->mData2);
    cBankManager& ctlMgr = *cMidiSys_instance;
    ctlMgr.mVolControl[ctlMgr.mInst] = (float*)obj->mPtr;
    cBankManager& volMgr = *cMidiSys_instance;
    cBankMonitor& playOpts = volMgr;
    playOpts.mBaseVol[volMgr.mInst] = obj->mData3;
#define SND_X (playOpts.mBaseVol[playOpts.mInst])
#define SND_MIN127 (SND_X < 0x7F ? SND_X : 0x7F)
    playOpts.mCurrent[volMgr.mInst].vol = SND_MIN127 < 0 ? 0 : SND_MIN127;
    cMidiSys_instance->PlayMidi();
    return 1;
}
#endif
