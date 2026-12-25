// pc/tracks/freeride.cpp: Free Ride as a standalone single event (round FR1; docs/tracks/FREERIDE.md). Host build
// only.
//
// SSX 3 has free ride only inside Conquer the Mountain: kGAMEMODE_FREERIDE / kGAMEEVENT_FREERIDE on the career's game
// path, ridden down a peak with its collectibles and money, ended by the peak's transport sequence. Track Packs' Free
// Ride (pc/tracks/packs.cpp) starts that mode on the single-event path (kGAMEPATH_SINGLEEVENT) on an imported track, so
// it showed the career's HUD, its music never left the race song's intro (the gate a free ride skips is the race
// music's cue) and its finish waited for a transport that never comes (cGFFinishlineState goes on by itself only on
// the career's path; cOVStateManager_triggerFinishOverlay opens no finish overlay for free ride).
//
// A standalone free ride stays SSX 3's free ride while it is ridden (one rider, no gate, no rules, free ride's world
// and start) and is presented as SSX 3's own one-rider points event, the points challenge (kGAMEMODE_PNTSCHALLENGE,
// the peaks' backcountry "score points" events): its HUD, its finish overlay and its results screen, which the game
// already has and runs for a single rider. No new screen:
//  - hook freeride_hud (cOVStateHUD1P::onUpdate): the HUD reads the points challenge's row (points top right, the
//    clock, no radar, no collectibles or money) and game mode (the clock runs; the panels end at the finish line). The
//    free ride handler sets no point target and no time limit, so there is no goal and the clock counts up.
//  - hook freeride_start (cGFGateState::gainFocus, the gate it skips): the run's start gets the race music's countdown
//    cues: beep 1's song start when none plays (a restart) and the gate drop's (the song resumes and leaves its
//    intro), without the countdown's sounds (cSSXAudio::CountdownBeep, CountdownGateDrop).
//  - hook track_finish (pc/tracks/results.cpp, cGameModeMan::raceFinish): the rider's points become its final score
//    and its place the first, as the points handler does (the free ride handler keeps none); the run's time is kept.
//  - hook freeride_overlay (cOVStateManager_triggerFinishOverlay, cOVStateManager_gotoOverlay's post-event case): the
//    finish opens the points events' finish overlay (kOVSTATE_BASSSP_QUAL_FINISHOV), the post-event route takes the
//    points challenge's results (kOVSTATE_PEAKCHAL_RESULTS); both then run as SSX 3's.
//  - hook freeride_screen (their onCreateScreen): the finish overlay without a run number or place; the results read
//    "Free Ride", the track, the time and the points, with Restart and Quit (Go To Map leads to other locations).
//  - hook track_pause_menu (pc/tracks/location.cpp): the single events' pause menu (with Restart).
// Restart and Quit are the game's own (the results' Restart replays the event; Quit leaves the game module, and the
// front end opens Track Packs again: pc/fe/trackpacks.cpp). The game mode and event never change: everything that
// tests kGAMEMODE_FREERIDE while riding behaves as in a free ride.
//
// A standalone free ride is kGAMEMODE_FREERIDE on a path other than the career's (kGAMEPATH_WORLDCIRCUIT) while a
// Track Packs free-ride pick holds location 22. Conquer the Mountain's free ride (the career's path) and every retail
// route never match it: nothing here acts there. A retail peak's standalone run (later) adds its own source to
// PcFreeRideStandalone.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/ridermetrix.h"
#include "be/be.h"
#include "be/beintnewrace.h"
#include "fe/ovstate.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/ssxapp.h"
#include "sound/ssxaudio.h"
#include "ui/uiscreen.h"
#include "ui/uistate.h"
#include "ui/uitext.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "pc_hook.h"
#include "../net/freeride.h"
#include "packs.h"
#include "tracks.h"

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cSSXAudio* cAudioInterface_bxAudio() __asm__("bxAudio__15cAudioInterface");
extern "C" int cSSXAudio_ReplayMode(void* self) __asm__("ReplayMode__9cSSXAudio");
extern "C" void cUIState_hideObjSafe(void* self, char* name) __asm__("hideObjSafe__8cUIStatePc");
extern "C" char* formatMinutesSeconds(int seconds);
extern char* cOVState_overlayOptionTextIDs[];   // the overlay option texts' ids, by option
extern int cGameModeMan_iRanking[];
extern int cGameModeMan_iCharRank[];

namespace {

/** The points challenge: the game mode and event a standalone free ride is presented as. */
const int kShownMode = kGAMEMODE_PNTSCHALLENGE;
const int kShownEvent = kGAMEEVENT_POINTS_PEAK1;
/** The overlay options the results keep (cOVStateManager_gotoNextOverlay's ids for kOVSTATE_PEAKCHAL_RESULTS). */
enum { kOptionRestart = 5, kOptionQuit = 8 };
/** The music states of the race song (cSSXAudio::CountdownGateDrop): playing on, and its first start. */
enum { kMusicGateDrop = 0, kMusicRaceStart = 37 };

struct {
    int finishTick;     ///< cAI::EventTimerTick at the rider's finish (the run's time), or -1
    int finishPoints;   ///< its points at the finish
    int musicState;     ///< the log only: the music state last logged (-2: none yet)
} s = {-1, 0, -2};

cUIText* Text(cUIState* state, const char* name)
{
    return state->mpScreen ? (cUIText*)state->mpScreen->getObjectByHashName(GetHashValue32(name)) : 0;
}

/** The text of game string @p id ("kT_...") into @p text. */
void SetTextId(cUIState* state, const char* name, const char* id)
{
    if (cUIText* t = Text(state, name))
        t->setUnicodeStringByID(GetHashValue32(id));
}

void SetAscii(cUIState* state, const char* name, const char* text)
{
    if (cUIText* t = Text(state, name))
        t->setAsciiString(text);
}

/** The points events' finish overlay: no run number (a free ride is one run) and no place (one rider). */
void FinishOverlay(cUIState* state)
{
    static const char* const kHide[] = {"firstrun", "secondrun", "thirdrun", "finalrun", "place1", "place2",
                                        "place3", "place4", "place5", "place6"};
    for (unsigned i = 0; i < sizeof kHide / sizeof kHide[0]; i++)
        cUIState_hideObjSafe(state, (char*)kHide[i]);
    HostLog("freeride", "finish overlay: %d points", s.finishPoints);
}

/**
 * The points challenge's results as the free ride's: "Free Ride" and the track, the time and the points, no target
 * and no challenge line; Restart and Quit (in place of Go To Map, Restart, Quit).
 */
void Results(cUIState* state)
{
    SetTextId(state, "title1", "kT_CMNStateFreeRide");
    const PcPackTrack* t = PcPacksPicked(0);
    SetAscii(state, "title2", t ? t->title : "");
    SetTextId(state, "label_target_timescore", "kT_OVRCMNYourTimeColon");
    SetAscii(state, "target_timescore", formatMinutesSeconds(s.finishTick > 0 ? s.finishTick / 60 : 0));
    SetTextId(state, "label_timescore", "kT_CMNYourScore");
    char points[16];
    snprintf(points, sizeof points, "%d", s.finishPoints);
    SetAscii(state, "timescore", points);
    cUIState_hideObjSafe(state, (char*)"helptext");
    const int ids[3] = {kOptionRestart, kOptionQuit, -1};
    for (int i = 0; i < 3; i++) {
        char name[16];
        snprintf(name, sizeof name, "overlayOpt%d", i);
        cUIText* b = Text(state, name);
        if (!b)
            continue;
        if (ids[i] < 0) {
            b->setVisible(0);
            b->setStatic(1);
            continue;
        }
        b->setUnicodeStringByID(GetHashValue32(cOVState_overlayOptionTextIDs[ids[i]]));
        b->mMiscData = ids[i];
    }
    HostLog("freeride", "results: \"%s\", time %s, %d points; Restart, Quit", t ? t->title : "?",
            formatMinutesSeconds(s.finishTick > 0 ? s.finishTick / 60 : 0), s.finishPoints);
}

} // namespace

extern "C" int PcFreeRideStandalone(void)
{
    if (cBENewRaceInterface_newRace.cGameMode != kGAMEMODE_FREERIDE ||
        cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_WORLDCIRCUIT)
        return 0;
    int mode = -1;
    return PcPacksPicked(&mode) != 0 && mode == kPcModeFreeRide;
}

extern "C" int PcFreeRideFinish(int rider, unsigned int* score)
{
    if (!PcFreeRideStandalone() || !SSXApp || !SSXApp->Game || !SSXApp->Game->AI)
        return 0;
    cAI* ai = SSXApp->Game->AI;
    cRider* r = rider >= 0 && rider < 6 ? ai->Riders[rider] : 0;
    if (!r || !r->mMetrix)
        return 0;
    const int dnf = r->mDidNotFinish != 0;
    cGameModeMan::uiFinalScores[rider] = dnf ? 0 : (unsigned int)r->mMetrix->Totals.TotalPoints;
    cGameModeMan::bDidNotFinish[rider] = dnf;
    cGameModeMan_iRanking[rider] = 0;
    cGameModeMan_iCharRank[0] = rider;
    SSXApp->GameModeMan->bAreResultsLocked = 1;
    SSXApp->GameModeMan->bIsEventDone = 1;
    s.finishTick = ai->EventTimerTick;
    s.finishPoints = (int)cGameModeMan::uiFinalScores[rider];
    *score = cGameModeMan::uiFinalScores[rider];
    HostLog("freeride", "rider %d finished: race tick %d, %d points%s", rider, s.finishTick, s.finishPoints,
            dnf ? " (did not finish)" : "");
    return 1;
}

extern "C" void PcFreeRideTick(struct cGame* game)
{
    if (!game || !PcPacksPicked(0))
        return;
    cSSXAudio* audio = cAudioInterface_bxAudio();
    if (!audio)
        return;
    const cMusicSys* music = audio;
    const int state = music->mSongPlaying ? music->mMusicState : -1;
    if (state != s.musicState)
        HostLog("music", "state %d (song %s) at AI tick %d", state, music->mSongPlaying ? "playing" : "none",
                game->AI ? game->AI->AITick : -1);
    s.musicState = state;
}

/**
 * Hook freeride_hud (cOVStateHUD1P::onUpdate, as it reads the race's event and game mode): a standalone free ride's
 * HUD is the points challenge's (the file comment).
 * @param event  the event whose HUD flags row the HUD takes, replaced
 * @param mode   the game mode the HUD tests, replaced
 */
extern "C" void PcHook_freeride_hud(int* event, int* mode)
{
    if (!PcFreeRideStandalone())
        return;
    *event = kShownEvent;
    *mode = kShownMode;
}

/**
 * Hook freeride_start (cGFGateState::gainFocus, the gate that free ride and the peak challenges skip): a standalone
 * free ride's run, and an online Free Ride's (pc/net/freeride.cpp; round FR, fork issue #16: its song stayed in its
 * intro too), start with the race music's countdown cues, without the countdown:
 *  - beep 1's (cSSXAudio::CountdownBeep(1)): with no song playing (a restart: the finish ended the last one) or a peak
 *    theme or character tune, a race song is picked and started paused (cSSXAudio::StartLocationMusic);
 *  - the gate drop's (cSSXAudio::CountdownGateDrop): the song resumes and leaves its intro (music state 36): the music
 *    state is reset, then 0, or 37 on the race music's first start.
 * The beeps, the gate's sounds and the DJ's intro belong to the gate and are left out. A replay changes nothing.
 * @param mode  the race's game mode
 */
extern "C" void PcHook_freeride_start(int mode)
{
    const int standalone = PcFreeRideStandalone();
    if (mode != kGAMEMODE_FREERIDE || !(standalone || PcNetFreeRideOn()))
        return;
    if (standalone) {
        s.finishTick = -1;
        s.finishPoints = 0;
    }
    cSSXAudio* audio = cAudioInterface_bxAudio();
    if (!audio || cSSXAudio_ReplayMode(audio))
        return;
    cMusicSys* music = audio;
    const int tag = music->GetSongTag();
    if (audio->mRaceMusicOn && (!music->mSongPlaying || tag == kSONGTAG_CharTune || tag == kSONGTAG_Peak1 ||
                                tag == kSONGTAG_Peak2 || tag == kSONGTAG_Peak3)) {
        audio->PickRandomSong();
        audio->StartLocationMusic(0, 0, kPEAKBIT_FromLocation, 0);
        music->PauseSong();
    }
    music->ResumeSong();
    audio->ResetLastMusicState();
    if (audio->mRaceMusicOn) {
        audio->SetMusicState(kMusicGateDrop);
    } else {
        audio->mRaceMusicOn = 1;
        audio->SetMusicState(kMusicRaceStart);
    }
    HostLog("freeride", "the run starts: music state %d (song %s)", audio->mMusicState,
            audio->mSongPlaying ? "playing" : "none");
}

/**
 * Hook freeride_overlay (cOVStateManager_triggerFinishOverlay; cOVStateManager_gotoOverlay, kGFSM_PostEvent): a
 * standalone free ride's finish overlay and results are chosen as the points challenge's.
 * @param mode   the game mode the choice reads, replaced
 * @param event  the event it reads, replaced (null where it reads none)
 */
extern "C" void PcHook_freeride_overlay(int* mode, int* event)
{
    if (!PcFreeRideStandalone())
        return;
    *mode = kShownMode;
    if (event)
        *event = kShownEvent;
}

/**
 * Hook freeride_screen (cOVState_BASSSP_QUAL_FINISHOV::onCreateScreen, cOVState_PEAKCHAL_RESULTS::onCreateScreen, at
 * their end): a standalone free ride's finish overlay and results (the file comment).
 * @param state  the overlay
 */
extern "C" void PcHook_freeride_screen(struct cUIState* state)
{
    if (!state || !PcFreeRideStandalone())
        return;
    const int id = static_cast<cOVState*>(state)->mOVID;
    if (id == kOVSTATE_BASSSP_QUAL_FINISHOV)
        FinishOverlay(state);
    else if (id == kOVSTATE_PEAKCHAL_RESULTS)
        Results(state);
}
