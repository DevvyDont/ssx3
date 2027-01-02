// pc/net/spectate.cpp: an online race's spectating after the finish and its overhead nametags (round N3H;
// docs/online/RACE.md section 13, PLAYTEST.md section 13). Host build only; nothing runs outside a descriptor race.
//
// Spectating. Past the line the local rider gets the game's finish as before (its end-of-race camera, the HUD's finish
// message). 3 s (180 ticks) later a prompt offers L1 / R1 (round N3J: as the game's button pictures, Buttons); each
// press watches the next (R1) or previous (L1) rider still racing, in race order (humans and computers; the first
// press: R1 the leader, L1 the last). The camera's chase controller follows the watched rider
// (cCamera::switchChaseControllerTargetRider, then the player's chosen riding camera: switchCamera_EndPostRace), and so
// do the listener (the game's sounds are heard from the camera) and the world's streamed pages (around the camera:
// RESIDENCY.md section 4.3, presentation). The HUD's panel shows a watched
// human (cOVStateHUD1P::mRiderInfo[0].rider: its boost meter, place, points, trick texts and the course-progress
// widget all read the rider by that index); a watched computer leaves the panel the local rider's, as the panel
// reads the rider's cRiderMetrix and only the players have one. A watched rider that finishes passes the view to the
// next one still racing; when none is left the view goes back to the local rider's end-of-race camera, and the race
// ends as before (the results).
//
// Determinism. The simulation never reads the camera, the HUD or the listener (every machine already follows another
// rider). Both are inside the rollback set, though, so a restore puts back the rider they followed at the point. The
// choice is therefore kept by tick: a first run's press or pass-on is noted at its tick, and every run of a tick (the
// re-simulated ones too) sets the camera and the HUD to the rider noted for that tick, so a re-simulation repeats its
// first run's presentation (its BXrandom draws included: the sync test compares them).
//
// Nametags. Over every other human of the race (not the local player, not the watched rider), its player's name in the
// HUD's big stroked text (the mission texts' pop-out element, the font of KNOCKOUT, TIMES UP and MONSTER TRICK), in its
// player's colour (pc/net/colours.cpp): projected from its head (the drawn rider: pc/net/smooth's offset) through the
// camera drawn as cGame::render projects the world (the HUD's 4:3 layout, centred: Hor+ needs no factor), at
// 100% to 55% of their size by distance, fading out from 6,000 to 14,000 world units away, none behind the camera.
// Round N3J: from the wait at the barrier on (under the game's fades; round N3K: from the cut scene before it), the
// stroke in the race time's proportion at every size (Text), and the names the race's (the hub's account names,
// ssx3_online.bat's: the descriptor's name fields and "name" lines; P<n> only for a slot without one). They are drawn
// before the UI's states draw, outside their UI tags (so the native 2D layout keeps them centred, where the world is)
// and in the HUD's lowest layer, under its elements (kTagLayer). The setting net_nametags (default 1) turns them off.
// Round N3L: under a tag of their own (host/gfx/uigroups.cpp WorldMarks: kGfxOverlayWorld), so on a picture wider
// than 4:3 a tag past the 4:3 area's edge is drawn on to the picture's edge, at its own size, not cut at the area's.
// Round N3K: through the race-prep cut scene too, over every human's figure (the local player's included: the scene
// shows them all), anchored to the head bone of the skeleton the figure is drawn from (FigureAnchor); none over a
// figure the scene hides.
// Round N8: at fps other than native the pictures between two ticks draw the camera and the riders between them
// (docs/port/FRAMERATE.md), while the 2D is the newer tick's: a tag placed once a tick stood still for the pictures
// of a tick and then jumped (the user's "stuttery ... jagged"). Each tag's draws are now a world mark
// (GfxWorldMarkBegin: its anchor and its projection as a matrix), which the pacer moves in every picture to where
// the point between the two ticks' anchors projects through the camera between theirs, as the rider is drawn.
// Round K13: in a co-op career world the partner (pc/ctm/coophud.cpp PcCtmPartnerMarkRider) has a marker in place of
// its tag (PartnerMark): over the rider while it is in the picture, a world mark too, with the distance (the game's
// units) from further off; else near the picture's edge on its side with an arrow, gliding round (round COSCREEN:
// pc/net/edgemark.h); a parked partner's line "Lodge" or "Away", dimmed.
//
// Heats (round HT1). A match's heats run on in one race (pc/net/match.cpp): each heat restarts the event, so the
// finish, the choices and the latched presses are the heat's, cleared at its restart (PcNetSpectateHeatRestart) and
// whenever the heat under way differs from theirs; before, heat 1's finish stayed and heat 2 showed the prompt and
// took L1 / R1 (trick buttons) as spectate presses while the rider still rode (the user's 2-heat Jam, 2026-12-07).
//
// Round SP (fork issue #37): a switch to a rider far from the one watched (kFarApart: another zone of a Marathon run
// or a Free Ride, a far part of a course) fades. The old view is held while the picture fades to black (kFadeOutMs,
// in the game's transitions' layer: under the HUD and the prompt); at black the choice is noted at that tick (the
// camera jumps there), the black holds until the new place's streamed pages are in (cGameViewMan::isStreamReady and
// no stream pause, at least kBlackFrames pictures, at most kLoadMaxMs), then it fades in (kFadeInMs). Presses while a
// switch fades out move its target (no load: the camera has not moved); presses from the jump to kCooldownMs after the
// fade-in wait, the last one kept, and act when the cooldown ends, so rapid presses no longer start a load each. A
// switch to a rider near the watched one cuts at once, as before. The fade and the cooldown are this machine's
// presentation (wall clock, first runs); only the choice by tick reaches the camera, as before.
//
// Round SU (fork issues #57, #61, #62; docs/online/RACE.md section 15): the prompt sits 34 higher (kPromptY), clear of
// the watched rider's trick name and recover meter; watching a computer, the course-progress tracker shows that rider
// (hook net_tracker_rider: the panel stays the local rider's), no longer the local rider's finished 100%; the race
// clock drawn stretched there was the HUD's (its layer: host/drafts/cOVStateHUD1P_onRender2D.cpp).
//
// Round ANN: the PA's lines are left out from this machine's first switch to the race's end (PcNetSpectateStarted,
// pc/net/announcer.cpp): the PA's spots fire where the camera is and spoke of the local rider, at every switch.
//
// Tests: SSX3_NET_SPECTATE_TEST="T:b[,T:b...]" presses button b (l1, r1) on this machine's pad (PlatInputTestPress)
// at race tick T, or "f+N:b" N ticks after the local rider's finish; SSX3_NET_SPECTATE_FROM=T lets this machine
// spectate from race tick T as if its rider had finished there (its rider rides on: frames of any rider mid-race).
// Round SR: "T:N" (a digit) watches rider N from race tick T, once this machine spectates.
//
// Round RM1 (the user's 2026-12-21 list): the effects of a rider's own reset follow the rider shown. A reset (the
// reset button, an automatic one: out of bounds, a bad crash; cRider::checkForReset) fades the screen to white and
// back on its rider's view (cResetControl::gainFocus: the view's cTransitionMan, driven by the rider's FadePercent;
// only for a local rider with a view, cResetControl::shouldTransition). While this machine's view is on another rider
// W (spectating, the replay viewer), the local rider's resets faded W's picture and W's own resets showed nothing.
// Now, at the render only (the simulation, the transition manager's state and what it decides are untouched): the
// local rider's reset fade is not drawn while the view shows W (hook transition_alpha, PcNetSpectateTransitionAlpha),
// and W's reset draws the same white fade from W's own FadePercent (the transition's curve: in over the first half,
// out over the second) in the transitions' layer (8, under the HUD). The pad's rumble follows the rider shown too
// (PcRaceRouteRumble: a human's port; a computer has no pad, so none), as its sounds do (pc/net/watchsound.cpp, which
// also moves the world painter's music, mix and ambience triggers to W's place).
//
// Round RP1 (the replay viewer, pc/net/replayview.cpp; docs/online/REPLAYS.md 5.3): in a viewer the spectating runs
// from the race's first tick (no finish to wait for, no prompt's wait), the local slot's rider is one of the riders
// the presses go round (its own view, the game's camera: no finish camera while it rides), the presses come from the
// viewer (PcNetSpectatePress: the game itself gets no input there), the label names the rider shown, whoever it is,
// and the nametags show over every human but the one shown.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "be/beintnewrace.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "fe/ovstatehud.h"
#include "fe/textpictline.h"
#include "input/input.h"
#include "input/inputpad.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "replay/replay.h"
#include "render/font.h"
#include "render/graphicsman.h"
#include "render/ps2graphicsman.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "ui/uistatestack.h"
#include "visualfx/transitionman.h"
#include "pc_hook.h"

#include "../../host/plat/hostlog.h"
#include "../../host/plat/input.h"
#include "../../host/plat/settings.h"
#include "../ui/ui.h"
#include "colours.h"
#include "edgemark.h"
#include "format.h"
#include "match.h"
#include "podium.h"
#include "race.h"
#include "rollback.h"
#include "replayview.h"
#include "smooth.h"
#include "spectate.h"
#include "teams.h"
#include "teamui.h"
#include "viewer.h"
#include "../ctm/coophud.h"
#include "../ctm/coopsign.h"
#include "../ctm/ctm.h"
#include "../ctm/event.h"
#include "../ctm/world.h"

extern "C" const char* PcHubMarkOver(const char* name);     // pc/hub/hubach.cpp
extern "C" int PcNetClientRacing(void);                     // pc/net/netgame.cpp
extern "C" int PcHubAchRideWaits(void);                     // pc/hub/achnews.cpp
extern "C" void PcHubAchRideDraw(float left);

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's (as race.cpp)
extern "C" int atoi(const char* s);
int GetHashValue32(const char* name) __asm__("GetHashValue32__FPc");
signed char cBELibrary_getCharacterID(int index);       // be/belibrary: a race rider's character
extern "C" int cOVStateManager_pauseOverlayActive(void);
extern "C" float PcFovScale(float halfFov);              // pc/fov.cpp
extern "C" float PcNetTransitionAlpha(void);             // pc/net/prerace.cpp: the game's fade drawn this frame
extern "C" float PcNetMatchBlack(void);                  // pc/net/match.cpp: the heat transition's black (HS2)
extern "C" void PcNetDrawBlackUnderHud(float alpha);     // pc/net/prerace.cpp (round SP)
extern "C" void PcNetDrawFillUnderHud(float alpha, float r, float g, float b);  // pc/net/prerace.cpp (round RM1)
extern "C" int cGameViewMan_isStreamReady(void* viewMan) __asm__("isStreamReady__12cGameViewMan");
extern "C" unsigned long long HostMonotonicNs(void);     // host/plat/eekernel.c
void GfxWorldMarkBegin(const void* key, const float anchor[3], const float toLayout[4][4]);   // host/gfx/gfxdraw.h
void GfxWorldMarkEnd();
extern "C" void PcViewTraceInit(void);                  // pc/net/viewtrace.cpp (round SR, tests)
extern "C" void PcNetWatchReport(int rider);            // pc/net/netgame.cpp (round SV1: the riders' eye counts)
extern "C" int PcNetWatchers(void);                     // pc/net/netgame.cpp (round SV1: this rider's spectators)
extern "C" int cRenderToggles_m_DisableHUD;             // the debug menu's HUD toggle (thumbnail shots, free camera)

extern cGraphicsMan* sSpecGrMan __asm__("GrMan");
extern sDrawState sSpecDefaultDrawState __asm__("sDrawState_s_defaultDrawState");
extern t4Matrix sSpecIdentity __asm__("t4mat_Identity");

namespace {

enum {
    kPromptTicks = 180,         ///< the prompt's wait after the local finish (3 s of race ticks)
    kHistory = 256,             ///< choices kept (a rollback reaches back a few dozen ticks)
    kElem = 0x3A,               ///< the HUD's pop-out text element (MISSION SUCCESS; pc/net/notice.cpp)
    kTimeElem = 0x1A,           ///< the race time's element: the stroke's reference (round N3J)
    kSkipElem = 77,             ///< the skip prompt's element ("Press @skip to skip": renderNISSkipMessage)
    /// the tags' layer: the HUD's lowest (the race time's), drawn before it: under the HUD's elements. Round N3J: not
    /// 9, as N3H had it: the stroke is drawn a layer lower, and the native 2D layout takes a draw below layer 9 for
    /// the world's (stretched to the picture's width, host/gfx/overlay.cpp), not the 4:3 layout centred, so the
    /// stroke left its text by more the further the tag was from the picture's middle (the user's "depending on the
    /// camera angle")
    kTagLayer = 10,
    kValueL1 = 12,              ///< cInputPad values (host/plat/input.c StateToValues)
    kValueR1 = 13,
    kButtonL1 = 1 << 10,        ///< PlatInputTestPress's button bits (input.c kButtonName)
    kButtonR1 = 1 << 11,
    kTests = 16,
};
/// Round SU (fork issue #57): the prompt's place in the HUD's 640 x 480 layout, centred: the label's bottom, the
/// buttons' middle. N3H's 402 / 418 sat in the watched rider's panel: the buttons over the recover meter's help line
/// (element 0x37, "RECOVER = @square", about 416-435; the meter 0x36 at 442-454) and on the trick's name (0x1D: its
/// bottom at 450, a line about 16 high, wrapping upwards: two lines reach 418). 34 higher clears both, with no other
/// element of a race's HUD between (the boost meter and the course-progress strip are at the sides).
const float kPromptY = 368.0f, kButtonsY = 384.0f;
/// Round SV1: the eye count's place (pc/ui's canvas, 1080 high): right of the race clock, on its line. The clock is
/// centred (about 59 game pixels each side of the centre, rows 20-35 of 448); under it the game puts its combo
/// ("2X COMBO", rows 45-75: a first try there sat on it), the corners hold the place, the points and the uber meter.
const float kEyeDx = 170.0f, kEyeY = 42.0f;
const float kNewsFoot = 848.0f / 1080.0f;   ///< round ACLIVE: under achnews.cpp's line (kRideTop, kRideH)
const float kHudIn = 19.0f;     ///< round ACLIVE: the HUD's left edge (45 units in), from pc/ui's safe area's (64)
const float kHeadUp = 150.0f;   ///< the tag's anchor above the rider's position (world z units; on frames)
const float kFigureUp = 30.0f;  ///< round N3K: the anchor above a cut-scene figure's head bone (world z units)
const float kTagScale = 0.42f;  ///< the tag's size at 100%, of the pop-out element's
const float kNear = 2500.0f, kFar = 14000.0f, kFadeFrom = 6000.0f;
/// round SP: riders further apart than this (world units) switch through a fade: the stream focus's radius is 45,000
/// (RESIDENCY.md section 1), so a view this far off brings pages the old one did not hold
const float kFarApart = 20000.0f;
const double kFadeOutMs = 150.0;    ///< round SP: the old view's fade to black
const double kFadeInMs = 250.0;     ///< the new view's fade from black
const double kLoadMaxMs = 2000.0;   ///< the longest hold at black for the new place's pages
const double kCooldownMs = 600.0;   ///< after a far switch's fade-in, presses wait this long
const int kBlackFrames = 3;         ///< pictures at black after the jump (its camera placed, its pages asked for)

const char* const kCharName[10] = {"MOBY", "KAORI", "ALLEGRA", "MAC", "ZOE", "GRIFF", "ELISE", "NATE", "PSYMON",
                                   "VIGGO"};

struct sChoice {
    int tick;
    int rider;                  ///< cAI::Riders index, -1: the local rider's own view
};

struct sTest {
    int tick;                   ///< race tick, or ticks after the finish (rel)
    int rel;
    unsigned int button;        ///< 0: round SR's "T:N", watch rider N (rider)
    int rider;
    int done;
};

struct {
    int lastTick;               ///< the last first-run tick seen (a lower one: a new race)
    int finishTick;             ///< the first-run tick the local rider was first seen past the line, -1
    int watched;                ///< the choice now (first runs), -1 none
    int press;                  ///< a latched L1 (-1) / R1 (+1) press not yet used
    int prevL1, prevR1;
    int lastFrame;
    sChoice hist[kHistory];
    int nHist;
    int applied;                ///< the rider the camera and HUD were last set to (-1: own), for the log
    int rumble;                 ///< round RM1: the slot whose rumble reaches the pad (PcRaceRouteRumble), -3 unset
    int hudHash;
    sTest tests[kTests];
    int nTests;
    int testsRead;
    int from;                   ///< SSX3_NET_SPECTATE_FROM (a test), 0 none
    int race;                   ///< the race (PcRaceNumber) the rest is for
    int heat;                   ///< round HT1: and its heat (PcNetMatchHeat)
    int pick;                   ///< round SR (tests): a "T:N" test's rider N + 1 not yet used (0: none)
    int leader;                 ///< round SV1: a live spectator's first view taken at the race's start (the leader)
    int reported;               ///< round SV1: the rider last told to the server (PcNetWatchReport), -2 none
} s = {-1, -1, -1, 0, 0, 0, -1, {}, 0, -2, -3, 0, {}, 0, 0, 0, 0, 0, 0, -2};

/** Round SP: a switch between riders far apart, this machine's presentation (first runs, wall clock). */
enum eFade { kFadeNone, kFadeOut, kFadeBlack, kFadeIn };
struct {
    int phase;                  ///< eFade
    int target;                 ///< the rider the fade-out leads to (-1: the local rider's own view)
    unsigned long long t0;      ///< the phase's start (HostMonotonicNs)
    int frame;                  ///< the jump's picture (the black's first)
    unsigned long long coolUntil;   ///< presses wait until then (0: none)
    int switches, faded;        ///< switches made, those through a fade (the log)
} sFade;

double MsSince(unsigned long long t)
{
    return (double)(HostMonotonicNs() - t) / 1e6;
}

/** The black's alpha this picture (0: no fade). */
float FadeAlpha()
{
    switch (sFade.phase) {
    case kFadeOut: {
        const double a = MsSince(sFade.t0) / kFadeOutMs;
        return a >= 1.0 ? 1.0f : (float)a;
    }
    case kFadeBlack:
        return 1.0f;
    case kFadeIn: {
        const double a = 1.0 - MsSince(sFade.t0) / kFadeInMs;
        return a <= 0.0 ? 0.0f : (float)a;
    }
    default:
        return 0.0f;
    }
}

void Reset()
{
    s.finishTick = -1;
    s.watched = -1;
    s.press = 0;
    s.nHist = 0;
    s.applied = -2;
    s.rumble = -3;
    s.leader = 0;
    s.reported = -2;
    for (int i = 0; i < s.nTests; i++)
        s.tests[i].done = 0;
    memset(&sFade, 0, sizeof sFade);
}

/**
 * Round SV1: this machine presents a race it does not ride: the replay viewer (RP1), or a live spectator (its local
 * slot only presented, pc/net/race PcRaceSpectator). Both spectate from the first tick, round every rider and name the
 * rider shown.
 */
bool Viewer()
{
    return PcReplayViewOn() || PcRaceSpectator();
}

/** Round HT1: the state is the race's and the heat's under way; a new race or heat starts it again. */
void Sync()
{
    const int heat = PcNetMatchHeat();
    if (PcRaceNumber() == s.race && heat == s.heat)
        return;
    if (PcRaceNumber() == s.race && (s.finishTick >= 0 || s.nHist))
        HostLog("spectate", "heat %d: the spectating of heat %d cleared (finish at race tick %d, %d choices)", heat,
                s.heat, s.finishTick, s.nHist);
    Reset();
    s.race = PcRaceNumber();
    s.heat = heat;
}

void ReadTests()
{
    s.testsRead = 1;
    PcViewTraceInit();          // round SR: SSX3_VIEW_TRACE's tick lines (tests; pc/net/viewtrace.cpp)
    const char* f = getenv("SSX3_NET_SPECTATE_FROM");
    s.from = f ? atoi(f) : 0;
    const char* t = getenv("SSX3_NET_SPECTATE_TEST");
    while (t && *t && s.nTests < kTests) {
        sTest& e = s.tests[s.nTests];
        e.rel = (t[0] == 'f' && t[1] == '+');
        if (e.rel)
            t += 2;
        e.tick = atoi(t);
        const char* c = strchr(t, ':');
        if (!c)
            break;
        e.button = !strncmp(c + 1, "l1", 2) ? kButtonL1 : kButtonR1;
        e.rider = c[1] >= '0' && c[1] <= '5' ? c[1] - '0' : -1;     // round SR: "T:N" watches rider N
        if (e.rider >= 0)
            e.button = 0;
        e.done = 0;
        s.nTests++;
        t = strchr(c, ',');
        t = t ? t + 1 : 0;
    }
    if (s.nTests || s.from > 0)
        HostLog("spectate", "test: %d presses (SSX3_NET_SPECTATE_TEST), spectating from race tick %d "
                "(SSX3_NET_SPECTATE_FROM; 0: the finish)", s.nTests, s.from);
}

/** The rider noted for race tick @p tick (-1: the local rider's own view). */
int ChoiceAt(int tick)
{
    for (int i = s.nHist - 1; i >= 0; i--)
        if (s.hist[i].tick <= tick)
            return s.hist[i].rider;
    return -1;
}

void Note(int tick, int rider)
{
    while (s.nHist && s.hist[s.nHist - 1].tick > tick)
        s.nHist--;                              // an older timeline's later choices (a reload replays ticks)
    if (s.nHist && s.hist[s.nHist - 1].tick == tick) {
        s.hist[s.nHist - 1].rider = rider;
        return;
    }
    if (s.nHist == kHistory) {
        memmove(s.hist, s.hist + 1, (kHistory - 1) * sizeof s.hist[0]);
        s.nHist--;
    }
    s.hist[s.nHist].tick = tick;
    s.hist[s.nHist].rider = rider;
    s.nHist++;
}

cRider* LocalRider(cAI* ai)
{
    int local = PcRaceLocalSlot();
    return local >= 0 && local < kPcRaceSlots ? (cRider*)ai->Players[local] : 0;
}

/** The slot of rider @p r when it is a human (cAI::Players index), else -1. */
int SlotOf(cAI* ai, const cRider* r)
{
    for (int k = 0; r && k < kPcRaceSlots; k++)
        if (ai->Players[k] && (const cRider*)ai->Players[k] == r)
            return k;
    return -1;
}

/** Round RP1: rider @p r's cAI::Riders index, -1 when none. */
int RiderIndex(cAI* ai, const cRider* r)
{
    for (int i = 0; r && i < ai->NumberOfRidersAllocated && i < kPcRaceSlots; i++)
        if (ai->Riders[i] == r)
            return i;
    return -1;
}

/** Rider @p i's label: its player's name (P<n> without one), or a computer's character. */
void Label(cAI* ai, int i, char* buf, int size)
{
    int slot = SlotOf(ai, ai->Riders[i]);
    char name[16] = "";
    if (slot >= 0) {
        if (!PcRaceSlotName(slot, name, sizeof name) || !name[0])
            snprintf(name, sizeof name, "P%d", slot + 1);
    } else if (PcTeamOf(i) >= 0) {
        PcTeamsRiderName(i, name, sizeof name);     // round DUOUI: a cheat character's own name too
    } else {
        int c = cBELibrary_getCharacterID(ai->Riders[i]->mAIIndex);
        snprintf(name, sizeof name, "%s", c >= 0 && c < 10 ? kCharName[c] : "CPU");
    }
    int n = 0;
    for (; name[n] && n < size - 1; n++)
        buf[n] = name[n] >= 'a' && name[n] <= 'z' ? (char)(name[n] - 32) : name[n];   // the big font's capitals
    buf[n] = 0;
    // round OM1a: a Showoff rider on the server's bot (score frozen); round OL4: any human the bot rides (late at
    // the go, dropped, reconnecting), in every event
    if (slot >= 0 && (PcNetFormatSlotAuto(slot) || PcNetSlotOnAuto(slot)) && n + 5 < size)
        memcpy(buf + n, " AUTO", 6);
}

int Racing(cAI* ai, int i, const cRider* me)
{
    const cRider* r = i >= 0 && i < ai->NumberOfRidersAllocated && i < kPcRaceSlots ? ai->Riders[i] : 0;
    return r && r != me && r->mFinishTime < 0.0f && !r->mDidNotFinish;
}

/**
 * The rider after (@p dir 1) or before (-1) rider @p from among those still racing, in race order (cRider::RaceRanking,
 * 0 the leader), wrapping; @p from not racing (none, or just finished): the first racing one behind its place (1), or
 * R1's leader / L1's last for none. -1 when no rider races.
 */
int Next(cAI* ai, const cRider* me, int from, int dir)
{
    int order[kPcRaceSlots], n = 0;
    for (int i = 0; i < kPcRaceSlots; i++)
        if (Racing(ai, i, Viewer() ? 0 : me))     // round RP1: a viewer's local rider is one of them (SV1: too)
            order[n++] = i;
    if (!n)
        return -1;
    for (int a = 1; a < n; a++)                 // by place
        for (int b = a; b > 0 && ai->Riders[order[b]]->RaceRanking < ai->Riders[order[b - 1]]->RaceRanking; b--) {
            int t = order[b];
            order[b] = order[b - 1];
            order[b - 1] = t;
        }
    for (int k = 0; k < n; k++)
        if (order[k] == from)
            return order[(k + dir + n) % n];
    if (from >= 0 && from < kPcRaceSlots && ai->Riders[from]) {
        int place = ai->Riders[from]->RaceRanking;
        for (int k = 0; k < n; k++)
            if (ai->Riders[order[k]]->RaceRanking > place)
                return order[k];
        return order[0];
    }
    return dir > 0 ? order[0] : order[n - 1];
}

/**
 * Round CTMPOL1 (CTM_PLAY2.md B4): in a co-op career event the partner is the one to watch: the rider index of another
 * human still racing, or -1 (none, or not such an event).
 */
int CoopPartner(cAI* ai, const cRider* me)
{
    if (!PcCtmCoop() || !PcCtmEventOn() || Viewer())
        return -1;
    for (int i = 0; i < kPcRaceSlots; i++)
        if (Racing(ai, i, me) && SlotOf(ai, ai->Riders[i]) >= 0)
            return i;
    return -1;
}

cOVStateHUD1P* Hud(cGame* game)
{
    if (!s.hudHash)
        s.hudHash = GetHashValue32("hud");
    return game->UI ? (cOVStateHUD1P*)game->UI->mStateStack.findState(s.hudHash) : 0;
}

/**
 * Round N3K: where rider @p r's figure is drawn in the race-prep cut scene (cRider::mIsInNIS): its head bone's world
 * position, kFigureUp above it. The scene's animation poses the figure (cRider::DoInSeqAnimUpdate builds the skeleton
 * from it: on Snow Jam the head stands about 145 units from the rider's place and 125 up) while the rider's
 * mPosition, mMatrix and RiderRoot stay at its start place, so the tag reads the skeleton the model is skinned from:
 * cAnimModel::SkelMatrices[cRider::mBoneHead], row 3 (as cAngerFX::render places its glow over a head). Read only.
 * @param p receives the anchor (world)
 * @return false for a figure the scene hides (mHiddenNIS: not drawn) or one without a skeleton
 */
bool FigureAnchor(const cRider* r, float p[3])
{
    const cAnimModel* model = r->mAnimModel;
    const int bone = r->mBoneHead;
    if (r->mHiddenNIS || !model || !model->SkelMatrices || bone < 0 || bone >= model->TotalBones)
        return false;
    const t4vect* head = &model->SkelMatrices[bone].row[3];
    p[0] = head->x;
    p[1] = head->y;
    p[2] = head->z + kFigureUp;
    return true;
}

/** Rider @p i of the view (-1: the local rider @p me, whose finish camera is near it). */
const cRider* ViewRider(cAI* ai, const cRider* me, int i)
{
    return i >= 0 && i < kPcRaceSlots && ai->Riders[i] ? ai->Riders[i] : me;
}

/** Round SP: the distance between the riders of views @p a and @p b (world units). */
float Apart(cAI* ai, const cRider* me, int a, int b)
{
    const cRider* ra = ViewRider(ai, me, a);
    const cRider* rb = ViewRider(ai, me, b);
    const float dx = ra->mPosition.x - rb->mPosition.x, dy = ra->mPosition.y - rb->mPosition.y;
    const float dz = ra->mPosition.z - rb->mPosition.z;
    return __builtin_sqrtf(dx * dx + dy * dy + dz * dz);
}

/** Round SP: presses wait (the black, the fade-in, the cooldown after it). */
bool Cooling()
{
    return sFade.phase == kFadeBlack || sFade.phase == kFadeIn
           || (sFade.coolUntil && HostMonotonicNs() < sFade.coolUntil);
}

/**
 * Round SP: the view's way from @p was to @p w on a tick's first run. A near rider: noted at once (the cut). A far one:
 * the fade-out starts, the view held; at black the choice is noted (the jump). A target changed back to the view
 * held turns the fade-out into a fade-in from where it is.
 */
void Switch(cAI* ai, cRider* me, int tick, int was, int w)
{
    if (sFade.phase == kFadeOut) {
        if (w == was) {                         // back to the view held: fade in from here
            const double a = FadeAlpha();
            sFade.phase = kFadeIn;
            sFade.t0 = HostMonotonicNs() - (unsigned long long)((1.0 - a) * kFadeInMs * 1e6);
            return;
        }
        sFade.target = w;
        if (FadeAlpha() < 1.0f)
            return;
        Note(tick, w);                          // black: the jump
        sFade.phase = kFadeBlack;
        sFade.t0 = HostMonotonicNs();
        sFade.frame = sSpecGrMan ? sSpecGrMan->getCurrentFrameCount() : 0;
        return;
    }
    if (w == was)
        return;
    sFade.switches++;
    const float apart = Apart(ai, me, was, w);
    if (sFade.phase != kFadeNone || apart <= kFarApart) {
        Note(tick, w);                          // near (or at black already: the black waits for this one's pages)
        if (sFade.phase == kFadeBlack) {
            sFade.t0 = HostMonotonicNs();
            sFade.frame = sSpecGrMan ? sSpecGrMan->getCurrentFrameCount() : 0;
        }
        return;
    }
    sFade.faded++;
    sFade.phase = kFadeOut;
    sFade.target = w;
    sFade.t0 = HostMonotonicNs();
    HostLog("spectate", "race tick %d: the view fades to %s %d (%.0f units away: another place's pages)", tick,
            w >= 0 ? "rider" : "the local rider's finish, rider", w >= 0 ? w : me->getAIIndex(), apart);
}

/**
 * Round SP: once a picture, the black's end (the new place's pages in, or kLoadMaxMs) and the fade-in's (the
 * cooldown's start).
 */
void Advance(cGame* game)
{
    static int sLast = -1;
    const int frame = sSpecGrMan ? sSpecGrMan->getCurrentFrameCount() : 0;
    if (frame == sLast || sFade.phase == kFadeNone || sFade.phase == kFadeOut)
        return;
    sLast = frame;
    if (sFade.phase == kFadeBlack) {
        const bool ready = game->ViewMan && cGameViewMan_isStreamReady(game->ViewMan) && !game->IsStreamPaused;
        const double ms = MsSince(sFade.t0);
        if ((!ready || frame - sFade.frame < kBlackFrames) && ms < kLoadMaxMs)
            return;
        HostLog("spectate", "the view's new place %s after %.0f ms at black (%d pictures)",
                ready ? "streamed in" : "not streamed in yet (the hold's limit)", ms, frame - sFade.frame);
        sFade.phase = kFadeIn;
        sFade.t0 = HostMonotonicNs();
    } else if (MsSince(sFade.t0) >= kFadeInMs) {
        sFade.phase = kFadeNone;
        sFade.coolUntil = HostMonotonicNs() + (unsigned long long)(kCooldownMs * 1e6);
    }
}

/**
 * Round CF: the HUD panel's centre message (tHUDRiderInfo::renderCenterAreaDisplay: 1 the finish message with its
 * rider's time or score, 2 the out-of-time one, 3-6 trick and event messages) for the rider shown. cOVStateHUD1P::
 * onUpdate sets it from the panel's rider before the tick, Apply's switch comes after it (tick_input), and onRender2D
 * draws the message with the rider the panel has then: on the frame of a switch from the local rider's finish to a
 * racing human, the finish message carried that one's time, cGameModeMan::uiFinalScores' "no time yet" (the table's
 * memset 9: 0x09090909 ticks, 701:47:31; the user's 0.7.0 race). A watched computer keeps the local rider's panel (it
 * has no cRiderMetrix), and the local rider's finish message showed over it. Now the finish message shows only while
 * the rider shown has finished, in its own panel (as onUpdate makes it: the message alone); a panel just switched
 * starts with no message (the next onUpdate makes the new rider's).
 * @param p       the panel
 * @param shown   the rider the view shows
 * @param own     the panel is @p shown's (a human's)
 * @param changed the panel's rider changed in this tick
 */
void PanelFinish(tHUDRiderInfo& p, const cRider* shown, bool own, bool changed)
{
    enum { kMsgNone = 0, kMsgFinish = 1, kMsgTimeUp = 2 };
    const unsigned int kOnlyCentre = 0xFFEFFFFFu;  // onUpdate's filter for a finished rider: its centre message alone
    if (own && shown->mFinishTime >= 0.0f && cBENewRaceInterface_newRace.cGameMode != kGAMEMODE_FREERIDE) {
        p.renderCenterAreaDisplay = shown->mDidNotFinish ? kMsgTimeUp : kMsgFinish;
        p.renderFilterMask = kOnlyCentre;
        p.renderAddMask = 0;
    } else if (changed || p.renderCenterAreaDisplay == kMsgFinish || p.renderCenterAreaDisplay == kMsgTimeUp) {
        p.renderCenterAreaDisplay = kMsgNone;
    }
}

/**
 * Sets the camera and the HUD to the rider noted for tick @p tick: the watched one, or back to the local rider's
 * end-of-race camera at the tick the watching ended. Each only when it differs (a restored point's own rider). Round
 * CF: the panel's finish message, the shown rider's only (PanelFinish), and none while the view fades out towards
 * another rider.
 */
void Apply(cGame* game, cAI* ai, cRider* me, int tick)
{
    int want = ChoiceAt(tick);
    if (want < 0 && ChoiceAt(tick - 1) < 0) {
        // Not watching, and not the tick it ended. A fade-out to another rider holds the local rider's view, but the
        // label names the other one already: no finish message over that fade
        cOVStateHUD1P* h = sFade.phase == kFadeOut && sFade.target >= 0 ? Hud(game) : 0;
        if (h && h->mRiderInfo[0].rider >= 0)
            PanelFinish(h->mRiderInfo[0], me, false, false);
        return;
    }
    cRider* to = want >= 0 && want < kPcRaceSlots && ai->Riders[want] ? ai->Riders[want] : me;
    cCamera* cam = game->ViewMan ? game->ViewMan->PlayerCamera[0] : 0;
    cChaseCameraController* chase = cam ? cam->ChaseController : 0;
    if (chase && chase->Target && chase->Target->Rider != to) {
        cam->switchChaseControllerTargetRider(to);
        if (to != me || (Viewer() && me->mFinishTime < 0.0f))
            chase->switchCamera_EndPostRace();  // the player's riding camera (from the end-of-race one; round RP1: a
                                                // viewer's local rider still riding too)
        else
            chase->switchCamera_EndRace();      // back to the finish's
    }
    // The HUD's panel follows a human only: it reads the rider's cRiderMetrix (points, trick texts, its effects) and
    // a computer has none (cRider::addRiderMetrix is the players'), so a computer's watcher keeps its own panel
    cOVStateHUD1P* h = Hud(game);
    int index = (SlotOf(ai, to) >= 0 ? to : me)->getAIIndex();
    const bool changed = h && h->mRiderInfo[0].rider >= 0 && h->mRiderInfo[0].rider != index;
    if (changed)
        h->mRiderInfo[0].rider = index;
    if (h && h->mRiderInfo[0].rider >= 0) {
        const int was = h->mRiderInfo[0].renderCenterAreaDisplay;
        PanelFinish(h->mRiderInfo[0], to, index == to->getAIIndex(), changed);
        const int now = h->mRiderInfo[0].renderCenterAreaDisplay;
        static int sSaidFor = -2;               // the watched rider whose cleared finish message was logged
        if (want < 0)
            sSaidFor = -2;
        if ((was == 1 || was == 2) && now == 0 && want != sSaidFor && !PcRollbackResimulating()) {
            sSaidFor = want;
            HostLog("spectate", "race tick %d: the HUD's finish message (%s) not shown over rider %d (the panel %s "
                    "rider %d, its final score 0x%08x)", tick, was == 1 ? "a time or score" : "out of time",
                    to->getAIIndex(), changed ? "switched to" : "kept on", index,
                    cGameModeMan::uiFinalScores[index]);
        }
    }
    int shown = to == me ? -1 : want;
    // round RM1: the pad's rumble follows the rider shown: a human's port, none for a computer (no pad)
    const int rumble = shown < 0 ? -2 : SlotOf(ai, to);
    if (rumble != s.rumble) {
        s.rumble = rumble;
        PcRaceRouteRumble(rumble);
    }
    if (shown != s.applied && !PcRollbackResimulating()) {
        char label[24] = "";
        if (shown >= 0)
            Label(ai, shown, label, sizeof label);
        HostLog("spectate", "race tick %d, frame %d: %s%s", tick, sSpecGrMan ? sSpecGrMan->getCurrentFrameCount() : -1,
                shown >= 0         ? "watching "
                : Viewer()         ? "back to the local rider"
                                   : "back to the local rider's finish",
                label);
        s.applied = shown;
    }
}

/** The HUD's draw state for a 2D draw of ours (onRender2D's: its 640 x 480 view), as pc/net/notice.cpp sets it. */
void Begin2D()
{
    cGraphicsMan* gm = sSpecGrMan;
    sDrawState*& top = gm->m_pCurrentDrawState;
    top[1] = top[0];
    top++;
    gm->PushViewport();
    gm->PushView();
    *top = sSpecDefaultDrawState;
    top->m_bitGroups[1] = (top->m_bitGroups[1] & ~(3u << 23 | 3u << 20 | 0xFFu << 12 | 0x1Fu << 2)) |
                          2u << 23 | 0x14u << 12 | 5u << 2;
    gm->SetView1(sSpecIdentity);
    gm->SetViewportWindow(0.0f, 0.0f, (float)gm->GetScreenWidth(), (float)gm->GetScreenHeight(), 1);
    gm->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 1, 0);
}

void End2D()
{
    cGraphicsMan* gm = sSpecGrMan;
    gm->m_pCurrentDrawState--;
    gm->PopViewport();
    gm->PopView();
}

void Wide(const char* a, unsigned short* w, int n)
{
    int i = 0;
    for (; a[i] && i < n - 1; i++)
        w[i] = (unsigned short)(unsigned char)a[i];
    w[i] = 0;
}

/**
 * Text @p a in the pop-out element's font at (@p x, @p y) of the 640 x 480 layout, centred, its bottom there.
 *
 * Round N3J: stroked as the race time is. The HUD font's stroke is its drop shadow: cFont::text1 draws the text first
 * in black at ShadowOffset, one layer under, and that offset is in layout units, not scaled with the text (the HUD
 * leaves it at (2, 2): measured). The race time (element 0x1A, scale 1) is drawn at that offset; the pop-out element is
 * 1.1 and these texts are 0.23 to 0.55 of it, so at (2, 2) their stroke stood off the letters, by 2 to 4 times the
 * time's proportion (the further the nametag, the smaller its text and the wider the gap). The offset is therefore
 * scaled for each draw by its text's size over the time's, so every size keeps the time's proportion, and put back.
 */
void Text(cOVStateHUD1P* h, const char* a, float x, float y, float scale, const unsigned char rgb[3], float alpha,
          int layer)
{
    tHUDDef def[1];
    def[0] = gHUD1P[kElem];
    def[0].px = (short)x;                      // the element's own place: its edge in the native 2D layout
    def[0].py = (short)y;
    if (layer >= 0)
        def[0].layer = (char)layer;
    unsigned short w[40];
    Wide(a, w, 40);
    tARGB colour;
    def[0].getColour(colour);
    colour.R = rgb[0] / 255.0f;
    colour.G = rgb[1] / 255.0f;
    colour.B = rgb[2] / 255.0f;
    colour.A *= alpha;
    const t2Vector sc(scale, scale), at(x - (float)def[0].px, y - (float)def[0].py);
    t2Vector size, time;
    def[0].getScale(size);
    gHUD1P[kTimeElem].getScale(time);
    cFont* font = h->mpHUDFont;
    const t2Vector was = font->ShadowOffset;
    font->ShadowOffset.x = was.x * (time.x > 0.0f ? size.x * scale / time.x : scale);
    font->ShadowOffset.y = was.y * (time.y > 0.0f ? size.y * scale / time.y : scale);
    h->renderText(font, def, 0, w, 0, &sc, &at, &colour, 0, 0, 1);
    font->ShadowOffset = was;
}

/**
 * Round N3J: the spectate buttons as the game shows a button in the race: a text-and-picture line, "@l2 / @r1" (the
 * HUD's pictures of gTextPictDB: the button page's L1 and R1 tiles), in the skip prompt's font, size, colour, layer
 * and stroke (cOVStateHUD1P::renderNISSkipMessage: element 77, the FE font with ShadowOffset (2, 2)), centred on
 * (@p x, @p y). The picture "l2" is the page's element bsl2, which shows L1 (EA's page names its two left tiles the
 * other way round: host/gfx/prompts.cpp kSlotR1; "l1", bsl1, shows L2, as the game's own UBER TRICK = @l1 hint does).
 * The host draws a page picture as the device in use shows it (host/gfx/prompts.cpp, docs/port/INPUT.md "Button
 * prompts"): the pad's own icons, or the keys bound to L1 / R1 on the keyboard.
 */
void Buttons(cOVStateHUD1P* h, float x, float y)
{
    cFont* font = h->mpFEFont;
    if (!font)
        return;
    tTextPictLine line;
    char text[] = "@l2 / @r1";
    makeTextPictLineAscii(&line, text, font, kSkipTextScaleBase);
    const tHUDDef* e = &gHUD1P[kSkipElem];
    t2Vector scale;
    e->getScale(scale);
    tARGB colour;
    e->getColour(colour);
    const t2Vector was = font->ShadowOffset;
    font->ShadowOffset.x = 2.0f;
    font->ShadowOffset.y = 2.0f;
    sDrawState* ds = sSpecGrMan->m_pCurrentDrawState;
    ds->m_bitGroups[2] = (ds->m_bitGroups[2] & ~0x3E0u) | (((unsigned)e->layer << 5) & 0x3E0u);
    drawTextPictLine(&line, t2Vector(x, y), scale, colour, 0, 0);
    font->ShadowOffset = was;
}

/** A descriptor race on screen with a local rider: from its first tick, or (@p preRace) from its load on. */
bool RaceShown(cGame*& game, cAI*& ai, bool preRace = false)
{
    cGame* g = SSXApp ? SSXApp->Game : 0;   // a local, not the out-parameter: its fields read by their class
    cAI* a = g ? g->AI : 0;
    game = g;
    ai = a;
    return a && sSpecGrMan && PcRaceActive() && PcRaceLocalSlot() >= 0 && (preRace || PcRaceTick() >= 0) &&
           !PcRaceFinished() && g->ViewMan && g->ViewMan->m_uiNumView == 1;
}

/**
 * Round PO: the race's podium plays on this machine (pc/net/podium.cpp; after the race, so RaceShown no longer
 * holds): its figures' tags. One view, a race's own (a spectator's too).
 */
bool PodiumShown(cGame*& game, cAI*& ai)
{
    cGame* g = SSXApp ? SSXApp->Game : 0;
    cAI* a = g ? g->AI : 0;
    game = g;
    ai = a;
    return a && sSpecGrMan && PcRaceActive() && PcNetPodiumOn() && g->ViewMan && g->ViewMan->m_uiNumView == 1;
}

/** Round RM1: rider @p r's reset fade (FadePercent; cResetControl), 0 while it is not resetting. */
float ResetFade(const cRider* r)
{
    cRider* rider = const_cast<cRider*>(r);
    if (!rider || !rider->mRiderHandler || rider->getControlState() != CS_Reset)
        return 0.0f;
    const float p = static_cast<cResetControl*>(rider->mRiderHandler)->FadePercent;
    // cTransitionMan::render's curve for gainFocus's transition (in 0.5, hold 0, out 0.5, the time p): in, then out
    const float a = p < 0.5f ? p / 0.5f : 1.0f - (p - 0.5f) / 0.5f;
    return a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a;
}

/** Round RM1: the rider the view shows when it is not the local rider @p me (the choice of race tick @p tick), or 0. */
cRider* ShownOther(cAI* ai, cRider* me, int tick)
{
    const int want = ChoiceAt(tick);
    cRider* w = want >= 0 && want < kPcRaceSlots && want < ai->NumberOfRidersAllocated ? ai->Riders[want] : 0;
    return w && w != me ? w : 0;
}

/** Rider @p ri's tag: its team's colour where the event has teams (round DUOUI), else its player's (@p slot; a
 *  computer's white). */
void TagColour(int ri, int slot, unsigned char rgb[3])
{
    const int team = PcTeamOf(ri);
    rgb[0] = rgb[1] = rgb[2] = 255;
    if (team >= 0)
        PcTeamsColour(team, PcNetViewRider(), rgb);
    else if (slot >= 0)
        PcNetSlotColour(slot, rgb);
}

/** An arrow head pointing along (@p dx, @p dy) with its middle at (@p x, @p y): black, @p rgb inside it. */
void ArrowHead(float x, float y, float dx, float dy, float size, const unsigned char rgb[3], float alpha)
{
    static const float kShape[4][2] = {{-0.75f, -0.85f}, {1.0f, 0.0f}, {-0.35f, 0.0f}, {-0.75f, 0.85f}};
    sDrawState* ds = sSpecGrMan->m_pCurrentDrawState;
    for (int inner = 0; inner < 2; inner++) {
        tBxVertex v[4];
        memset(v, 0, sizeof v);
        const float s = inner ? size : size * 1.45f;
        for (int i = 0; i < 4; i++) {
            const float a = kShape[i][0] * s, b = kShape[i][1] * s;
            v[i].p.x = x + a * dx - b * dy;
            v[i].p.y = y + a * dy + b * dx;
            v[i].p.w = v[i].one = 1.0f;
            v[i].a = (unsigned char)(alpha * 128.0f);
            if (inner)
                v[i].r = rgb[0], v[i].g = rgb[1], v[i].b = rgb[2];
        }
        ds->m_bitGroups[2] = (ds->m_bitGroups[2] & ~0x3E0u) | ((unsigned)kTagLayer << 5 & 0x3E0u);
        sSpecGrMan->SetTexture(sTextureState::kNoTexture, 0);
        sSpecGrMan->RenderTriStrip(4, v, 0);
    }
}

/** A convex polygon (or a strip's order of it) of a name mark: @p n points of a 64 x 64 square. */
struct MarkPart {
    unsigned char rgb[3];
    unsigned char n;
    float p[10][2];
};
const MarkPart kLightning[] = {
    {{255, 201, 40}, 5, {{39, 3}, {46, 3}, {10, 36}, {35, 24}, {28, 36}}},
    {{255, 201, 40}, 4, {{35, 24}, {54, 24}, {28, 36}, {21, 61}}},
    {{255, 240, 160}, 4, {{39, 3}, {46, 3}, {10, 36}, {19, 36}}}};
const MarkPart kPaw[] = {
    {{200, 238, 255}, 8, {{27, 31}, {37, 31}, {17, 41}, {47, 41}, {13, 51}, {51, 51}, {18, 59}, {46, 59}}},
    {{244, 252, 255}, 6, {{9, 21}, {14, 21}, {5, 29}, {18, 29}, {10, 38}, {15, 38}}},
    {{244, 252, 255}, 6, {{22, 6}, {27, 6}, {17, 15}, {31, 15}, {22, 25}, {28, 25}}},
    {{244, 252, 255}, 6, {{37, 6}, {42, 6}, {33, 15}, {47, 15}, {36, 25}, {42, 25}}},
    {{244, 252, 255}, 6, {{50, 21}, {55, 21}, {46, 29}, {59, 29}, {49, 38}, {54, 38}}}};
const MarkPart kTwoUp[] = {
    {{255, 122, 42}, 6, {{38, 8}, {48, 8}, {33, 17}, {53, 17}, {38, 27}, {48, 27}}},
    {{255, 122, 42}, 6, {{36, 30}, {50, 30}, {30, 37}, {56, 37}, {28, 50}, {58, 50}}},
    {{184, 240, 60}, 6, {{16, 8}, {26, 8}, {11, 17}, {31, 17}, {16, 27}, {26, 27}}},
    {{184, 240, 60}, 6, {{14, 30}, {28, 30}, {8, 37}, {34, 37}, {6, 50}, {36, 50}}},
    {{244, 252, 255}, 4, {{6, 54}, {58, 54}, {11, 60}, {53, 60}}}};
const MarkPart kSignature[] = {
    {{255, 182, 46}, 7, {{58, 6}, {44, 5}, {61, 21}, {28, 23}, {45, 41}, {22, 43}, {25, 46}}},
    {{255, 106, 34}, 5, {{44, 5}, {58, 6}, {38, 11}, {61, 21}, {56, 27}}},
    {{244, 252, 255}, 8, {{5, 47}, {5, 52}, {15, 42}, {17, 47}, {18, 54}, {19, 59}, {58, 52}, {58, 57}}}};

/**
 * Round ACGAME: rider @p name's mark (pc/hub/hubach.cpp) after the name over them, as strips of the game's renderer:
 * they move with the world mark, which pc/ui's pictures don't. The shapes: tools/pc/brand/make_rewards.py mark(),
 * simpler, with the same dark edge.
 */
void NameMark(const char* name, float x, float y, float size, float alpha)
{
    const char* id = PcHubMarkOver(name);
    const MarkPart* part = 0;
    int n = 0;
    if (!strcmp(id, "lightning"))
        part = kLightning, n = sizeof kLightning / sizeof kLightning[0];
    else if (!strcmp(id, "paw-print"))
        part = kPaw, n = sizeof kPaw / sizeof kPaw[0];
    else if (!strcmp(id, "two-up"))
        part = kTwoUp, n = sizeof kTwoUp / sizeof kTwoUp[0];
    else if (!strcmp(id, "signature"))
        part = kSignature, n = sizeof kSignature / sizeof kSignature[0];
    static const float kEdge[5][2] = {{-1.0f, -1.0f}, {1.0f, -1.0f}, {-1.0f, 1.0f}, {1.0f, 1.0f}, {0.0f, 0.0f}};
    sDrawState* ds = sSpecGrMan->m_pCurrentDrawState;
    const float k = size / 64.0f;
    for (int pass = 0; pass < 5; pass++)            // the dark edge, four times round, then the mark
        for (int i = 0; i < n; i++) {
            tBxVertex v[10];
            memset(v, 0, sizeof v);
            for (int j = 0; j < part[i].n; j++) {
                v[j].p.x = x + k * part[i].p[j][0] + kEdge[pass][0];
                v[j].p.y = y + k * part[i].p[j][1] + kEdge[pass][1];
                v[j].p.w = v[j].one = 1.0f;
                v[j].a = (unsigned char)(alpha * (pass < 4 ? 100.0f : 128.0f));
                v[j].r = pass < 4 ? 0 : part[i].rgb[0];
                v[j].g = pass < 4 ? 16 : part[i].rgb[1];
                v[j].b = pass < 4 ? 40 : part[i].rgb[2];
            }
            ds->m_bitGroups[2] = (ds->m_bitGroups[2] & ~0x3E0u) | ((unsigned)kTagLayer << 5 & 0x3E0u);
            sSpecGrMan->SetTexture(sTextureState::kNoTexture, 0);
            sSpecGrMan->RenderTriStrip(part[i].n, v, 0);
        }
}

/** The mark of the human on slot @p slot after their label @p label, drawn at (@p x, @p y). */
void LabelMark(cOVStateHUD1P* h, int slot, const char* label, float x, float y, float scale, float alpha)
{
    char name[16] = "";
    if (slot < 0 || !PcRaceSlotName(slot, name, sizeof name) || !PcHubMarkOver(name)[0])
        return;
    t2Vector size;
    tRect ext;
    gHUD1P[kElem].getScale(size);
    h->mpHUDFont->setScale(t2Vector(1.0f, 1.0f));
    h->mpHUDFont->textExtent(label, &ext, false);
    const float s = 24.0f * scale;
    NameMark(name, x + 0.5f * ext.W * size.x * scale + 0.12f * s, y - 1.03f * s, s, alpha);  // (the letters' middle)
}

/** A tag's text with a dark edge all round (the HUD's shadow lies at one side: lost on bright snow). */
void Outlined(cOVStateHUD1P* h, const char* a, float x, float y, float scale, const unsigned char rgb[3], float alpha,
              float edge = 1.0f)
{
    static const float kAt[4][2] = {{-1.0f, -1.0f}, {1.0f, -1.0f}, {-1.0f, 1.0f}, {1.0f, 1.0f}};
    const unsigned char dark[3] = {0, 16, 40};
    for (int i = 0; i < 4; i++)
        Text(h, a, x + edge * kAt[i][0], y + edge * kAt[i][1], scale, dark, alpha * 0.7f, kTagLayer);
    Text(h, a, x, y, scale, rgb, alpha, kTagLayer);
}

PcEdgeMark sMark;               ///< round COSCREEN: the co-op partner's marker (this machine's, never rolled back)

/** SSX3_MARK_LOG=1 (a test): the marker's place in every frame. */
void MarkLog(const PcEdgeMarkOut& o, float dt, float dist)
{
    static int on = -1;
    if (on < 0) {
        const char* e = getenv("SSX3_MARK_LOG");
        on = e && *e == '1';
    }
    if (on)
        HostLog("mark", "tick %d dt %.4f %s %.2f %.2f angle %.1f step %.2f of %.2f blend %.2f dist %.0f", PcRaceTick(),
                dt, sMark.edge ? "edge" : "over", o.x, o.y, sMark.angle * 57.29578f, o.step, kPcEdgeMarkSpeed * dt,
                o.edge, dist);
}

/**
 * The co-op partner's marker (@p ri; round K13; round COSCREEN its motion: pc/net/edgemark.h): its name over the rider
 * while it is in the picture (@p c its camera point, @p x, @p y its layout point), with the distance from further off;
 * else name, distance and an arrow near the picture's edge. The distance is in the HUD's white (its team's colour was
 * lost on bright snow). @p away its park.
 */
void PartnerMark(cOVStateHUD1P* h, cAI* ai, int ri, const cRider* r, const cRider* me, const float c[3], float x,
                 float y, const float p[3], const float toLayout[4][4], int away, float fade)
{
    const float kSize = 0.5f;                                           // (the whole marker's, of round COSCREEN's)
    const float kEdgeScale = kSize * 0.66f, kFarScale = kSize * 0.6f, kLine = 27.0f;    // (a line's height at scale 1)
    const float kArrow = kSize * 11.0f, kArrowSize = kSize * 8.0f;      // (the arrow under the last line, its size)
    static unsigned long long last;
    float dist = c[2];
    if (me) {
        const float dx = r->mPosition.x - me->mPosition.x, dy = r->mPosition.y - me->mPosition.y;
        const float dz = r->mPosition.z - me->mPosition.z;
        dist = __builtin_sqrtf(dx * dx + dy * dy + dz * dz);
    }
    char label[24], line[24];
    Label(ai, ri, label, sizeof label);
    if (away)
        snprintf(line, sizeof line, "%s", away == kPcCtmParkLodge ? "Lodge" : "Away");
    else
        PcCtmDistanceText(dist, line, sizeof line);
    t2Vector size;
    tRect ext;
    gHUD1P[kElem].getScale(size);
    h->mpHUDFont->setScale(t2Vector(1.0f, 1.0f));
    h->mpHUDFont->textExtent(label, &ext, false);
    const float wide = 0.5f * ext.W * size.x * kEdgeScale;
    PcEdgeMarkIn in;
    memcpy(in.cam, c, sizeof in.cam);
    in.x = x, in.y = y;
    in.near = 100.0f;
    in.halfW = 320.0f * PcUiWidth() / 1440.0f;          // (pc/ui's canvas is 1080 high)
    in.halfW = in.halfW < 320.0f ? 320.0f : in.halfW;
    in.textW = wide < kSize * 24.0f ? kSize * 24.0f : wide;
    in.textH = kLine * kEdgeScale;
    in.under = kArrow + kArrowSize;
    in.sign = PcCtmSignBottom();
    in.card = PcCardUp() || (h->mRenderFlags & cOVStateHUD1P::kRenderFlag_BigRadio && h->mBigRadioAnimFrame > 0.0f);
    const unsigned long long now = HostMonotonicNs();
    const float dt = last ? (float)((double)(now - last) / 1e9) : 1.0f;
    last = now;
    PcEdgeMarkOut o;
    PcEdgeMarkStep(&sMark, in, dt, &o);
    MarkLog(o, dt, dist);
    unsigned char rgb[3];
    const unsigned char white[3] = {255, 255, 255};
    TagColour(ri, SlotOf(ai, r), rgb);
    PcTeamsLight(rgb);
    // over the rider: a tag's size near by, and from the tags' fading distance on larger again, with the distance
    float far = (c[2] - kFadeFrom) / (kFar - kFadeFrom);
    far = away || far > 1.0f ? 1.0f : far < 0.0f ? 0.0f : far;
    const float tag = kSize * kTagScale;                // (no smaller with the distance: it would not read)
    const float over = tag + (kFarScale - tag) * far, scale = over + (kEdgeScale - over) * o.edge;
    const float two = far + (1.0f - far) * o.edge, alpha = (away ? 0.75f : 0.95f) * fade * o.shown;
    // (from the point up: the arrow, the distance, the name; at the edge the two lines round the middle, the arrow
    // under them: always as far from the last line)
    const float up = (kArrow + kArrowSize + kLine * scale * far) * (1.0f - o.edge);
    // between two ticks the pictures move it: over the rider with the rider and the camera, at the edge evenly from
    // the last place to this one (a point one unit ahead of a camera that looks along z)
    const float at[3] = {o.x, o.y, 1.0f};
    const float flat[4][4] = {{1.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f}, {}};
    if (sMark.edge)
        GfxWorldMarkBegin(&sMark, at, flat);
    else
        GfxWorldMarkBegin(&sMark, p, toLayout);
    const float kEdge = 0.6f;                           // (the dark edge: thinner round small letters)
    Outlined(h, label, o.x, o.y - up, scale, rgb, alpha, kEdge);
    LabelMark(h, SlotOf(ai, r), label, o.x, o.y - up, scale, alpha);
    if (two > 0.0f)
        Outlined(h, line, o.x, o.y - up + kLine * scale, scale, white, alpha * two, kEdge);
    ArrowHead(o.x, o.y - up + kLine * scale * two + kArrow, o.dirX, o.dirY, kArrowSize, rgb, alpha);
    GfxWorldMarkEnd();
}

} // namespace

extern "C" void PcNetSpectateInput(struct cGame* game)
{
    if (!game || !PcRaceActive() || PcRaceLocalSlot() < 0 || PcRollbackResimulating() || !sSpecGrMan)
        return;
    int frame = sSpecGrMan->getCurrentFrameCount();
    if (frame == s.lastFrame)
        return;
    s.lastFrame = frame;
    Sync();
    if (!s.testsRead)
        ReadTests();
    int tick = PcRaceTick();
    for (int i = 0; i < s.nTests; i++) {
        sTest& e = s.tests[i];
        if (e.done || (e.rel && s.finishTick < 0))
            continue;
        if (tick >= (e.rel ? s.finishTick + e.tick : e.tick)) {
            e.done = 1;
            if (!e.button) {                    // round SR: watch rider N (at the next choice)
                s.pick = e.rider + 1;
                HostLog("spectate", "test: watch rider %d at race tick %d", e.rider, tick);
                continue;
            }
            PlatInputTestPress(0, e.button, 6);
            HostLog("spectate", "test: %s pressed at race tick %d", e.button == kButtonL1 ? "L1" : "R1", tick);
        }
    }
    const cInputPad* dev = SSXApp ? SSXApp->InputPads[0] : 0;     // this machine's pad, as preUpdate left it
    int l1 = dev && dev->NumButtons > kValueR1 && dev->Buttons[kValueL1].Value > 0.5f;
    int r1 = dev && dev->NumButtons > kValueR1 && dev->Buttons[kValueR1].Value > 0.5f;
    if (!cOVStateManager_pauseOverlayActive()) {
        if (r1 && !s.prevR1)
            s.press = 1;
        else if (l1 && !s.prevL1)
            s.press = -1;
    }
    s.prevL1 = l1;
    s.prevR1 = r1;
    Advance(game);
}

extern "C" void PcNetSpectateTick(struct cGame* game)
{
    if (!game || !game->AI || !PcRaceActive() || PcRaceLocalSlot() < 0 || PcRaceFinished())
        return;
    int tick = PcRaceTick();
    cAI* ai = game->AI;
    cRider* me = LocalRider(ai);
    if (tick < 0 || !me)
        return;
    Sync();                                     // a new race or heat (a reload keeps both and the choices by tick)
    if (!PcRollbackResimulating() && tick != s.lastTick) {
        s.lastTick = tick;
        const int view = Viewer();      // round RP1: a replay viewer watches from the first tick (SV1: a spectator)
        const int wait = view ? 0 : kPromptTicks;
        if (s.finishTick < 0 && (view || me->mFinishTime >= 0.0f || (s.from > 0 && tick >= s.from))) {
            s.finishTick = tick;
            HostLog("spectate", "race tick %d: the local rider is %s; L1 / R1 from race tick %d", tick,
                    view ? "a replay's (the viewer)" : me->mFinishTime >= 0.0f ? "past the line"
                    : "riding (SSX3_NET_SPECTATE_FROM)", tick + wait);
        }
        // From the choice in force before this tick (a reload's first runs replay older ticks: the history holds)
        const int was = ChoiceAt(tick - 1);
        int w = sFade.phase == kFadeOut ? sFade.target : was;  // round SP: a fade-out leads on to its target
        if (w >= 0 && !Racing(ai, w, me))
            // it finished: the next one still racing, or none (a co-op event: the partner or none, never on to a
            // computer: the partner's finish ends the heat, so a computer's view flashed up before the next one)
            w = PcCtmCoop() && PcCtmEventOn() && !view ? CoopPartner(ai, me) : Next(ai, me, w, 1);
        const bool cooling = Cooling();         // round SP: the press waits (kept) until the cooldown's end
        if (PcRaceSpectator() && !s.leader && ai->CurrentAIState == AIS_Race) {
            // round SV1: a live spectator shows its presented slot until the race's start, then the leader (unless
            // a press or a pick of its own came first)
            s.leader = 1;
            const int l = Next(ai, me, -1, 1);
            const bool take = w < 0 && !s.press && !s.pick && l >= 0 && ai->Riders[l] != me;
            if (take)
                w = l;
            HostLog("spectate", "race tick %d: the race's start: the leader is rider %d (%s)", tick, l,
                    take ? "shown" : w >= 0 || s.press || s.pick ? "the spectator chose" : "the presented one");
        }
        if (s.finishTick >= 0 && tick >= s.finishTick + wait && s.press && !cooling)
        {
            const int mate = w < 0 ? CoopPartner(ai, me) : -1;     // (a co-op event's first press: the partner)
            if (mate >= 0)
                w = mate;
            else if (w >= 0 || view || !PcCtmCoop() || !PcCtmEventOn())     // (the partner in too: the heat is about to
                w = Next(ai, me, w < 0 && view ? RiderIndex(ai, me) : w, s.press);  // end, the own view stays; a
        }                                                                           // viewer: from its own rider)
        if (view && w >= 0 && ai->Riders[w] == me)
            w = -1;                             // round RP1: the local rider is its own view
        if (s.finishTick >= 0 && s.pick > 0 && Racing(ai, s.pick - 1, me) && !cooling)
            w = s.pick - 1;                     // round SR: a "T:N" test (round SP: it waits as a press does)
        else if (s.finishTick >= 0 && s.pick > 0 && view && Racing(ai, s.pick - 1, 0) && !cooling)
            w = -1;                             // round SV1: a viewer's own (presented) rider: its own view
        if (!cooling)
            s.press = s.pick = 0;
        s.watched = w;
        Switch(ai, me, tick, was, w);
        if (PcRaceSpectator()) {
            // round SV1: the rider shown, for the riders' eye counts (WATCH; presentation only)
            const int c = ChoiceAt(tick), shown = c >= 0 ? c : RiderIndex(ai, me);
            if (shown != s.reported) {
                s.reported = shown;
                PcNetWatchReport(shown);
            }
        }
    }
    Apply(game, ai, me, tick);
}

extern "C" void PcNetSpectatePress(int dir)
{
    if (dir)
        s.press = dir > 0 ? 1 : -1;             // (latched as a device press is, used at the next tick)
}

extern "C" int PcNetSpectateWatched(void)
{
    cGame* game;
    cAI* ai;
    if (!RaceShown(game, ai))
        return -1;
    Sync();
    return ChoiceAt(PcRaceTick());
}

extern "C" int PcNetSpectateStarted(void)
{
    cGame* game;
    cAI* ai;
    if (!RaceShown(game, ai))
        return 0;
    Sync();
    const int tick = PcRaceTick();
    for (int i = 0; i < s.nHist && s.hist[i].tick <= tick; i++)
        if (s.hist[i].rider >= 0)
            return 1;
    return 0;
}

extern "C" int PcNetSpectateFrom(void)
{
    if (!PcRaceActive() || PcRaceLocalSlot() < 0)
        return -1;
    Sync();
    return s.finishTick;
}

extern "C" void PcNetSpectateHeatRestart(struct cGame* game)
{
    cAI* ai = game ? game->AI : 0;
    cRider* me = ai && PcRaceLocalSlot() >= 0 ? LocalRider(ai) : 0;
    cCamera* cam = me && game->ViewMan ? game->ViewMan->PlayerCamera[0] : 0;
    cChaseCameraController* chase = cam ? cam->ChaseController : 0;
    const int watching = chase && chase->Target && chase->Target->Rider != me;
    if (watching)
        cam->switchChaseControllerTargetRider(me);  // the restart's camera (cCamera::onRestart) snaps to it
    cOVStateHUD1P* h = me ? Hud(game) : 0;
    if (h && h->mRiderInfo[0].rider != me->getAIIndex())
        h->mRiderInfo[0].rider = me->getAIIndex();
    HostLog("spectate", "heat %d's restart: the spectating cleared (finish at race tick %d, %d choices%s)",
            PcNetMatchHeat(), s.finishTick, s.nHist, watching ? "; the camera back on the local rider" : "");
    Reset();
    s.race = PcRaceNumber();
    s.heat = PcNetMatchHeat();
}

/**
 * Hook net_tracker_rider (cOVStateHUD1P::onRender2D, before a panel's course-progress tracker draws; round SU, fork
 * issue #62). A watched computer leaves the HUD's panel the local rider's (Apply: a computer has no cRiderMetrix), and
 * the tracker drew the panel's rider: the local rider, past the line, at 100%. While this machine watches a computer
 * the tracker shows that rider instead: its progress, and the strip around its place with its mark the viewer's (as a
 * watched human's own panel shows it). Presentation only: the tracker's slots are updated for every rider either way.
 * @param panel the HUD panel (0: the one view's)
 * @param rider the rider the tracker shows (the panel's), replaced by the watched one
 */
extern "C" void PcHook_net_tracker_rider(int panel, struct cRider** rider)
{
    cGame* game;
    cAI* ai;
    if (panel != 0 || !rider || !*rider || !RaceShown(game, ai))
        return;
    Sync();
    const int watched = ChoiceAt(PcRaceTick());
    if (watched >= 0 && watched < kPcRaceSlots && ai->Riders[watched])
        *rider = ai->Riders[watched];
}

/**
 * Hook net_panel_flags (cOVStateHUD1P::onRender2D, a panel's render flags just worked out; round SV1). A watched
 * computer leaves the HUD's panel the presented rider's (Apply: a computer has no cRiderMetrix): for a live spectator
 * that is a stranger's place, points, speed, boost and meters, so they are hidden while it watches a computer. The
 * race clock and the course-progress tracker (net_tracker_rider: the watched rider's) are drawn outside these flags
 * and stay. Presentation only.
 * @param panel the HUD panel (0: the one view's)
 * @param flags the panel's render flags (cleared)
 */
extern "C" void PcHook_net_panel_flags(int panel, int* flags)
{
    cGame* game;
    cAI* ai;
    if (panel != 0 || !flags || !PcRaceSpectator() || !RaceShown(game, ai))
        return;
    Sync();
    const int watched = ChoiceAt(PcRaceTick());
    if (watched >= 0 && watched < kPcRaceSlots && ai->Riders[watched] && SlotOf(ai, ai->Riders[watched]) < 0)
        *flags = 0;
}

extern "C" void PcNetHudUnder(struct cUIState* state)
{
    cGame* game;
    cAI* ai;
    if (!state)
        return;
    const bool podium = PodiumShown(game, ai);  // round PO: the podium after the race (its cast's figures)
    if (!podium && !RaceShown(game, ai, true))
        return;
    // Round N3J: once a frame, before the first state drawn (the HUD state is hidden during the wait at the barrier:
    // the tags draw with its font all the same), so under every state's draws
    static int sFrame = -1;
    const int frame = sSpecGrMan->getCurrentFrameCount();
    if (frame == sFrame)
        return;
    sFrame = frame;
    static int sOn = -1;
    if (sOn < 0) {
        sOn = PlatSettingInt("net_nametags", 1) != 0;
        HostLog("spectate", "nametags %s (net_nametags)", sOn ? "on" : "off");
    }
    cOVStateHUD1P* h = Hud(game);
    cCamera* cam = game->ViewMan->PlayerCamera[0];
    // Round N3J: from the intro on (the user: "this is a good time to show off whos who"): the wait at the barrier
    // (pc/net/prerace.cpp's camera, swapped in for this render), the countdown and the race; under the game's own fades
    // (its transitions draw in layer 8, under these tags: the tags fade with them). Round N3K: and through the
    // race-prep cut scene, over the figures as its animation poses them (FigureAnchor)
    const bool shown = podium || (ai->CurrentAIState >= AIS_PreRace && ai->CurrentAIState <= AIS_EndRace);
    const float fade = (1.0f - PcNetTransitionAlpha()) * (1.0f - FadeAlpha())  // round SP: and a switch's fade;
                       * (1.0f - PcNetMatchBlack());    // round HS2: and the heat transition's black (under the UI)
    if (!sOn || !shown || fade <= 0.0f || !h || !h->mpHUDFont || !cam || PcCtmCoopTableUp())    // (a tag showed through
        return;
    cRider* me = LocalRider(ai);
    int watched = PcRaceTick() >= 0 && !podium ? ChoiceAt(PcRaceTick()) : -1;
    // Round PO (fork issue #75): a pre-race cut scene with one rider in it (a trick course's approach and start shot,
    // the backcountry's drop: the script's Player0 role, rider 0, slot 0's) leaves the others at their places, out of
    // the scene; the local player's own tag showed only over a figure in the scene, so only slot 0's machine (the
    // lobby's host) had its own. In the pre-race every human's tag shows, the local player's too.
    const bool preRace = ai->CurrentAIState == AIS_PreRace;
    const t4Matrix& m = cam->CamMat;            // world -> camera (row vectors): x right, y up, z ahead
    float tanFov = __builtin_tanf(cam->View);
    if (tanFov <= 0.0f)
        return;
    // cGame::render's projection in the HUD's 4:3 layout (pc/fov's factor; the Hor+ factor left out, as the native
    // 2D layout maps the 4:3 layout centred: the same point of the picture); y from 448 lines to the HUD's 480
    float k = 320.0f / tanFov * PcFovScale(cam->View);
    // Round N3J: and the TV format's aspect adjustments, as SetViewportPerspective takes them (a cut scene's
    // letterbox: x 0.75, y 0.63 with cutscene_letterbox = 1; the anamorphic x goes with the Hor+ factor, left out)
    float kx = k, ky = k;
    const tTVDisplayFormat* tv = sSpecGrMan->GetTVDisplayFormat();
    if (tv && tv->mDisplayFormat >= GM_FULLSCREEN && tv->mDisplayFormat <= GM_ANIMORPHIC) {
        if (tv->mDisplayFormat != GM_ANIMORPHIC)
            kx *= tv->mfXAspectAdjust;
        ky *= tv->mfYAspectAdjust;
    }
    // Round N8: the same projection as a matrix, world -> the 640 x 480 layout (x w, y w, -, w) with w the depth c[2]
    // (row vectors, as m): the pacer's world mark (GfxWorldMarkBegin) moves each tag with it between the ticks
    const float yk = ky * (448.0f * 1.3333334f / 640.0f), yl = 480.0f / 448.0f;
    float toLayout[4][4];
    for (int i = 0; i < 4; i++) {
        const t4vect& row = m.row[i];
        toLayout[i][0] = 320.0f * row.z + kx * row.x;
        toLayout[i][1] = yl * (224.0f * row.z - yk * row.y);
        toLayout[i][2] = 0.0f;
        toLayout[i][3] = row.z;
    }
    bool begun = false;
    int away = 0;
    const int mark = podium ? -1 : PcCtmPartnerMarkRider(&away);   // round K13: a co-op world's partner (its marker)
    if (mark >= 0 && cOVStateManager_pauseOverlayActive())
        return;                             // round K15: not over the career's pause menu and map
    const int riders = ai->NumberOfRidersAllocated < kPcRaceSlots ? ai->NumberOfRidersAllocated : kPcRaceSlots;
    for (int ri = 0; ri < riders; ri++) {
        cRider* r = ai->Riders[ri];
        const int slot = SlotOf(ai, r);
        // Round N3K: in the race-prep cut scene (cRider::mIsInNIS) every human's figure, the local player's too (the
        // scene shows them side by side: who is who); from then on every other human's. Round PO: the podium's
        // figures, every rider in it (a computer's tag its character's name)
        const bool figure = r && r->mIsInNIS;
        // round RP1: a viewer's local rider is a rider like the others: its tag shows while another is watched
        const bool own = r == me && (!Viewer() || watched < 0);
        const bool tagged = slot >= 0 || (PcTeamOf(ri) >= 0 && PcTeams()->teams > 1);  // (a team's computers too)
        if (!r || (podium ? !figure : !tagged || (own && !figure && !preRace)) || ri == watched)
            continue;
        float d[3] = {0.0f, 0.0f, 0.0f};
        PcSmoothDrawnOffset(ri, d);
        float p[3] = {r->mPosition.x, r->mPosition.y, r->mPosition.z + kHeadUp};
        if (figure && !FigureAnchor(r, p))
            continue;
        for (int e = 0; e < 3; e++)
            p[e] += d[e];
        float c[3];
        for (int e = 0; e < 3; e++)
            c[e] = p[0] * (&m.row[0].x)[e] + p[1] * (&m.row[1].x)[e] + p[2] * (&m.row[2].x)[e] + (&m.row[3].x)[e];
        if (ri == mark && !preRace) {           // round K13: the partner's marker, its tag too
                                                // (round K16: not over a first visit's opening: "1.8 MI" beside it)
            const float z = c[2] < 1.0f ? 1.0f : c[2];
            const float mx = 320.0f + kx * c[0] / z;
            const float my = (224.0f - ky * (448.0f * 1.3333334f / 640.0f) * c[1] / z) * (480.0f / 448.0f);
            if (!begun)
                Begin2D();
            begun = true;
            PartnerMark(h, ai, ri, r, me, c, mx, my, p, toLayout, away, fade);
            continue;
        }
        if (c[2] < 100.0f || c[2] > kFar)
            continue;
        float x = 320.0f + kx * c[0] / c[2];
        float y = (224.0f - ky * (448.0f * 1.3333334f / 640.0f) * c[1] / c[2]) * (480.0f / 448.0f);
        if (x < -400.0f || x > 1040.0f || y < -40.0f || y > 520.0f)
            continue;
        float near = c[2] < kNear ? 1.0f : kNear / c[2];
        float scale = kTagScale * (near < 0.55f ? 0.55f : near);
        float alpha = (c[2] <= kFadeFrom ? 1.0f : (kFar - c[2]) / (kFar - kFadeFrom)) * fade;
        char label[24];
        Label(ai, ri, label, sizeof label);
        unsigned char rgb[3];                       // round PO: a computer's tag white
        TagColour(ri, slot, rgb);
        if (slot < 0 && !podium)
            scale *= 0.9f;
        // round COSCREEN: one's own partner in a co-op event: lighter, larger, with a dark edge, as the marker's
        const bool partner = PcCtmOn() && PcCtmCoop() && ri != PcNetViewRider() && PcTeamsSame(ri, PcNetViewRider());
        if (partner) {
            PcTeamsLight(rgb);
            scale = 1.25f * (scale < 0.75f * kTagScale ? 0.75f * kTagScale : scale);
        }
        if (!begun) {
            Begin2D();
            begun = true;
        }
        GfxWorldMarkBegin(r, p, toLayout);     // round N8: moved with its rider in the pictures between ticks
        if (partner)
            Outlined(h, label, x, y, scale, rgb, alpha);
        else
            Text(h, label, x, y, scale, rgb, alpha, kTagLayer);
        LabelMark(h, slot, label, x, y, scale, alpha);
        GfxWorldMarkEnd();
    }
    if (begun)
        End2D();
}

namespace {
int sEyeHud;                    ///< round SV1: the HUD state drew since the last game_render_top
} // namespace

/**
 * Round ACLIVE: whether this frame may show what was earned in the ride (pc/hub/achnews.cpp): the own rider's, its HUD
 * drawn, riding: not in the countdown, past the line, paused, under a fade or with a card that reaches up to its line.
 */
static bool RideNews(const cGame* game, cAI* ai)
{
    const cRider* me = LocalRider(ai);
    return me && ai->hasRaceStarted() && me->mFinishTime < 0.0f && s.finishTick < 0 && PcNetClientRacing()
           && !cOVStateManager_pauseOverlayActive() && PcCardTop() > kNewsFoot && !PcTableUp() && !PcNetMatchCardShown()
           && !ShownOther(ai, LocalRider(ai), PcRaceTick()) && PcNetTransitionAlpha() <= 0.0f
           && !(game->Replay && game->Replay->isPlayback()) && PcHubAchRideWaits();
}

extern "C" void PcNetWatchersDraw(void)
{
    const int hud = sEyeHud;
    sEyeHud = 0;
    cGame* game;
    cAI* ai;
    const bool own = hud && !PcRaceSpectator() && !PcReplayViewOn() && RaceShown(game, ai);
    const int n = own ? PcNetWatchers() : 0;
    static int shown = -1;
    if (hud && n != shown && (n > 0 || shown > 0)) {
        if (n > 0)
            HostLog("spectate", "race tick %d: the HUD's eye count: %d watching", PcRaceTick(), n);
        else
            HostLog("spectate", "race tick %d: the HUD's eye count: hidden (nobody watching)", PcRaceTick());
    }
    if (hud)
        shown = n;
    const bool news = own && !cRenderToggles_m_DisableHUD && RideNews(game, ai);
    if (news && n <= 0) {
        PcUiBegin();
        PcHubAchRideDraw(PcUiSafe().x - kHudIn);
        PcUiEnd();
    }
    if (n <= 0 || cRenderToggles_m_DisableHUD)
        return;
    // a dark chip (it reads over snow) with an eye (a ringed pill and its iris) and the count, right of the race
    // clock (kEyeDx from the centre, as the HUD's own clock is centred)
    char num[8];
    snprintf(num, sizeof num, "%d", n);
    PcUiBegin();
    const float ts = 34.0f, tw = PcUiTextWidth(ts, num), h = 48.0f, w = 14.0f + 46.0f + 10.0f + tw + 16.0f;
    const PcUiRect chip = {0.5f * PcUiWidth() + kEyeDx, kEyeY, w, h};
    PcUiBox(chip, 0x99000000u, 0x99000000u, false, h * 0.5f, 0, 0.0f);
    const PcUiRect eye = {chip.x + 14.0f, chip.y + 12.0f, 46.0f, 24.0f};
    PcUiBox(eye, 0, 0, false, 12.0f, kPcUiWhite, 3.5f);
    PcUiCircle(eye.x + 23.0f, eye.y + 12.0f, 7.5f, kPcUiWhite, 0, 0.0f);
    PcUiText(eye.x + 46.0f + 10.0f, chip.y + 0.5f * (h - ts), ts, kPcUiWhite, num, kPcUiBold);
    if (news)
        PcHubAchRideDraw(PcUiSafe().x - kHudIn);
    PcUiEnd();
}

extern "C" void PcNetSpectateRender(struct cUIState* state)
{
    cGame* game;
    cAI* ai;
    if (!state || !RaceShown(game, ai))
        return;
    if (state == Hud(game))
        sEyeHud = 1;                            // round SV1: the HUD drew this frame (PcNetWatchersDraw's eye count)
    Sync();                                     // (a heat's restart: no prompt before its own finish)
    if (s.finishTick < 0)
        return;
    cOVStateHUD1P* h = Hud(game);
    if (!h || state != h)
        return;                                 // drawn over the HUD state only
    Advance(game);                              // round SP: a switch's fade (also when no tick runs: a stream pause)
    PcNetDrawBlackUnderHud(FadeAlpha());
    cRider* me = LocalRider(ai);
    int tick = PcRaceTick();
    if (cRider* w = me ? ShownOther(ai, me, tick) : 0) {
        // round RM1: the rider shown resets: its white fade, as the game draws a local rider's (cResetControl)
        static int sLogged = -1;
        const float a = ResetFade(w);
        if (a > 0.0f && sLogged != w->getAIIndex()) {
            sLogged = w->getAIIndex();
            HostLog("spectate", "race tick %d: rider %d (shown) resets: its white fade drawn", tick, sLogged);
        } else if (a <= 0.0f && sLogged == w->getAIIndex()) {
            sLogged = -1;
        }
        PcNetDrawFillUnderHud(a, 1.0f, 1.0f, 1.0f);
    }
    if (!h->mpHUDFont || !me || tick < s.finishTick + (Viewer() ? 0 : kPromptTicks))
        return;
    if (PcTableUp())
        return;                                 // round DUOUI: a team event's standings are over the picture
    // round SP: a fade-out names the rider it leads to (the view still the old one)
    int watched = sFade.phase == kFadeOut ? sFade.target : ChoiceAt(tick);
    if (watched < 0 && Next(ai, me, -1, 1) < 0)
        return;                                 // nobody left to watch
    unsigned char rgb[3] = {255, 255, 255};
    char line[48];
    if (Viewer()) {                             // round RP1: the viewer names the rider shown, its own one too
        const int shown = watched >= 0 ? watched : RiderIndex(ai, me);
        if (shown < 0)
            return;
        char label[24];
        Label(ai, shown, label, sizeof label);
        // round SV1: a live spectator's line says so ("SPECTATING <NAME>"); the replay viewer's is the name (its
        // own REPLAY chip says the rest)
        snprintf(line, sizeof line, PcRaceSpectator() ? "SPECTATING %s" : "%s", label);
        int slot = SlotOf(ai, ai->Riders[shown]);
        if (slot >= 0)
            PcNetSlotColour(slot, rgb);
    } else if (watched >= 0) {
        char label[24];
        Label(ai, watched, label, sizeof label);
        TagColour(watched, SlotOf(ai, ai->Riders[watched]), rgb);
        snprintf(line, sizeof line, "SPECTATING %s", label);
    } else {
        snprintf(line, sizeof line, "SPECTATE");
    }
    Begin2D();
    Text(h, line, 320.0f, kPromptY, 0.5f, rgb, 1.0f, -1);
    Buttons(h, 320.0f, kButtonsY);
    End2D();
}

/**
 * Round RM1 (pc/net/prerace.cpp's hook transition_alpha: cTransitionMan::render, the alpha it draws): while the view
 * shows another rider, the local rider's own reset fade (the transition its cResetControl::gainFocus started, driven
 * by its FadePercent) is not drawn; its state and what it decides are untouched. The rider shown's reset draws its own
 * (PcNetSpectateRender).
 */
extern "C" void PcNetSpectateTransitionAlpha(struct cTransitionMan* tm, float* alpha)
{
    cGame* game;
    cAI* ai;
    if (!tm || !alpha || *alpha <= 0.0f || !RaceShown(game, ai))
        return;
    cRider* me = LocalRider(ai);
    if (!me || !me->mRiderHandler || !ShownOther(ai, me, PcRaceTick()))
        return;
    if (tm->mExternalTimePercentage != &static_cast<cResetControl*>(me->mRiderHandler)->FadePercent)
        return;                                 // another transition (a script's, a teleport's): drawn as before
    static int sLastTick = -1000;
    const int tick = PcRaceTick();
    if (tick < sLastTick || tick > sLastTick + 120)     // (once a reset: its fade lasts 40 ticks)
        HostLog("spectate", "race tick %d: the local rider %d resets: its white fade not drawn (the view shows another "
                "rider)", tick, me->getAIIndex());
    sLastTick = tick;
    *alpha = 0.0f;
}
