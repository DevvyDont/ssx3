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
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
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
INCLUDE_ASM("sound/midisys", MIDI_Begin__8cMidiSysiPv);
#ifdef SKIP_ASM
// The MIDI form of cBankSys::SFX_Begin: `data` is the sequence, played with a bank's sounds.
void cMidiSys::MIDI_Begin(int bank, void* data)
{
    OPTS_Open();
    mMidiBanks[OPTS_Instance()].mBank = bank;
    mMidiBanks[OPTS_Instance()].mpData = data;
}
#endif

//100%
INCLUDE_ASM("sound/midisys", MIDI_End__8cMidiSys);
#ifdef SKIP_ASM
extern "C" int SNDMIDI_play(void* ch, int id, int bank, int a3);

// The MIDI form of cBankSys::SFX_End. A sound with a place starts silent, and its monitor sets the volume from the
// distance; one with a radius starts when it is in range. Each echo is a timer that plays the sequence again.
int cMidiSys::MIDI_End()
{
    int baseVol = OPTS_GetVol();
    if (OPTS_GetPos() != 0) {
        OPTS_Vol(0);
    } else if (OPTS_GetVolControl() != 0) {
        OPTS_ScaleVol(*OPTS_GetVolControl());
    }
    int inst = OPTS_Instance();
    int handle = -1;
    int bank = BANK_Handle(mMidiBanks[inst].mBank);
    if (OPTS_GetRadius() == 0.0f && bank >= 0) {
        int data = (int)mMidiBanks[inst].mpData;
        SNDSYS_entercritical();
        handle = SNDMIDI_play(OPTS_Current(), data, bank, -1);
        SNDSYS_leavecritical();
    }
    cBankMonitorInstance* sound = BANKMONITOR_Create(handle, baseVol, MONITOR_MIDI);
    if (sound != 0) {
        sound->SetMIDI((int)mMidiBanks[inst].mpData, bank);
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
            MONITOR_Create(time, &cMidiSys::EchoCallback, OPTS_GetVolControl(), mMidiBanks[inst].mBank,
                           (int)mMidiBanks[inst].mpData, volume, 0);
        }
    }
    OPTS_Close();
    return handle;
}
#endif

//100%
INCLUDE_ASM("sound/midisys", EchoCallback__8cMidiSysP16cMonitorInstance);
#ifdef SKIP_ASM
int cMidiSys::EchoCallback(cMonitorInstance* echo)
{
    cMidiSys_instance->MIDI_Begin(echo->mData1, (void*)echo->mData2);
    cMidiSys_instance->OPTS_VolControl((float*)echo->mPtr);
    cMidiSys_instance->OPTS_Vol(echo->mData3);
    cMidiSys_instance->MIDI_End();
    return 1;
}
#endif
