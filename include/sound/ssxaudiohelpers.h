#ifndef SOUND_SSXAUDIOHELPERS_H
#define SOUND_SSXAUDIOHELPERS_H

// Small inline helpers of cSSXAudio's four files (sound/ssx*.cpp). Their names are ours.

#include "pc_hook.h"
#include "ai/rider.h"
#include "be/be.h"
#include "be/beinterface.h"
#include "be/beintnewrace.h"
#include "be/beintoption.h"
#include "ealib/snd.h"
#include "main/game.h"
#include "main/ssxappdtor.h"
#include "replay/replay.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"

// ealib's archive files (ealib/realfile/syncfile.c). They open and close at once; the handle is 0 when there is no
// such file.
extern "C" int FILESYS_addbigsync(const char* name, int allocFlags, int priority, int* handle);
extern "C" int FILESYS_delbigsync(int handle, int priority);

// How far away a sound is heard, in metres.
#define BOARD_RADIUS 100.0f
#define LAND_RADIUS 30.0f
#define WORLD_RADIUS 300.0f

static inline int IsSoundOver(const int& handle)
{
    SNDSYS_entercritical();
    int over = SNDover(handle) != 0;
    SNDSYS_leavecritical();
    return over;
}

static inline cBENewRaceInterface* NewRace()
{
    return (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
}

// What is played (an eBEGamePath), the race's kind (an eBEGameMode) and the event (an eBEGameEvent).
static inline int GamePath() { return cBENewRaceInterface_newRace.cGamePath; }
static inline int GameMode() { return cBENewRaceInterface_newRace.cGameMode; }
static inline int GameEvent() { return cBENewRaceInterface_newRace.cGameEvent; }

// Where the race is (an eBELocationID).
static inline int CurrentLocation()
{
    return ((cBENewRaceInterface*)cAudioInterface::getBE()->getInterface(kInt_Newrace))->getLocation()->locationID;
}

// Whether the player wants to hear the DJ: iUseDJSpeech, read as retail does, from a signed word.
static inline int IsDJSpeechWanted()
{
    cBE::getBE()->getInterface(kInt_Option);
    tBEOptionDB options = cBEOptionInterface::mOption;
    return (*(int*)&options >> 17) & 1;
}

// Whether two riders share the screen. A replay has one view, whatever was raced.
static inline void CheckSplitScreen(cSSXAudio* audio, int& splitScreen)
{
    cBE::getBE()->getInterface(kInt_Newrace);
    if (GamePath() == kGAMEPATH_MULTIPLAYER) {
        splitScreen = audio->ReplayMode() == 0;
    }
}

static inline bool IsPaused()
{
    return (cPauseState_Flags & 1) || cAudioInterface::getGame()->Replay->isPauseAI();
}

static inline t4Vector GetOffset(const t4Matrix& transform)
{
    return transform.row[3];
}

// Is this rider the player who hears his own sounds?
// PC: spectating, that is the watched rider (pc/net).
#define IS_LISTENER(rider) ((rider)->isLocalHuman() != PC_HOOK_HANDLED(snd_player, rider, __func__))

// The rider the sound follows: the best placed player on this machine.
// PC: spectating, the watched rider.
static inline cRider* HeardRider(cSSXAudio* audio)
{
    cRider* rider = audio->GetFocusRider(kFocusLeadingHuman);
    PC_HOOK(snd_focus_rider, &rider);
    return rider;
}

// The rider's own view.
// PC: spectating, the watched rider's.
static inline int ViewOf(cRider* rider)
{
    int view = rider->getViewIndex();
    PC_HOOK(snd_player_view, rider, &view);
    return view;
}

#endif // SOUND_SSXAUDIOHELPERS_H
