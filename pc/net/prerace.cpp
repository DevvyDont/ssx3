// pc/net/prerace.cpp: the online race's way from the intro to the countdown (round N3G; docs/online/SESSION.md
// section 16). Host build only; inert offline and in races without the intro (desc.intro 0) or a local rider.
//
// The pre-race (the event's opening: the riders' fly-by, 419 ticks of AI states 2-3 on Snow Jam) runs on each machine
// during its load, before the load barrier, so the same number of ticks everywhere (round N3F: the pads are held
// neutral, the game never sees a press). Then each machine waits at the barrier (PreEvent, every frame held whole)
// until the server starts the race: until then the game drew a black screen (the intro's own fade out, cTransitionMan,
// stays where it was, its update held with the frame) for as long as the last machine took to load: the user's "3-7 s
// where it feels like the game is frozen" (ssx3_online.bat starts its bot 10 s after the player).
//
// What is seen now (presentation only; nothing here reaches the simulation):
//  - At the barrier the screen fades in on the start as the game holds it there (the views update on each held frame,
//    each machine its own) with "WAITING FOR PLAYERS" in the HUD's big text, until the release; the countdown follows.
//    Round N3I: the picture is the riding camera behind the local rider, the countdown's own, worked out on copies of
//    the camera objects from the rider's pose (WaitCamera) and stood in for the intro's last shot only while a frame
//    is drawn (hooks game_render_views / game_render_top); the countdown's camera then takes over in a 0.4 s blend.
//    The intro's held fade is not drawn from the barrier until it has run out after the release (hook
//    transition_alpha); a black quad of our own fades out instead (hook game_render_top).
//  - The intro's skip: the player's Cross (read beside the neutral hold: PlatInputNeutralPresses) fades the intro to
//    black over kFadeOutMs; then the rest of the pre-race runs unseen at up to 32 times real time (the vblank rate,
//    cNullGraphicsMan's discard: the catch-up's way) and the barrier's fade-in follows. Every tick of the pre-race
//    still runs: the count at the countdown is the same as without the skip (the harness's "pre-race together").
//  - Round FR (fork issue #12): a multi-rider Free Ride's opening (the location's start, kGFSM_TrackStart: the peak's
//    introduction, about 920 pre-race ticks; then EventStart's few) is skipped at once, with no fade (the loading
//    screen is the last picture shown): its pre-race runs unseen and fast from its first tick, the online loading
//    screen's crossfade (pc/hub/hubload.cpp) holds meanwhile and then dissolves into the start, with no black fade-in
//    under it.
//  - Round DS1: a career world (desc.intro 0) has an opening on a first visit only: the helicopter, 923 ticks of
//    riders simulated before race tick 0. It is shown, its skip is this one, and all its ticks run: the game's own
//    skip cut it at 416 on one PC of the 0.10.1 evening, and that session's start was a desync at tick 30.
//  - Round RJ (fork issue #17): a late join's pre-race (a rejoin's) runs behind the loading screen's SYNCING with its
//    catch-up (pc/net PcNetCatchUpCover): skipped at its first tick as a free ride's, so it runs fast.
#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "placementnew.h"

#include <stdio.h>
#include <string.h>

#include "camera/camera.h"
#include "camera/cameraalgolist.h"
#include "camera/race/directionchasealgo.h"
#include "camera/race/racecontroller.h"
#include "fe/ovstatehud.h"
#include "main/game.h"
#include "main/gamestate.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "render/2drender.h"
#include "render/graphicsman.h"
#include "scripter/nislist.h"
#include "scripter/ssxscriptengine.h"
#include "ui/uiengine.h"

#include "../../host/gfx/nullgraphicsman.h"
#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/input.h"
#include "freeride.h"
#include "nethub.h"
#include "race.h"
#include "replayview.h"
#include "spectate.h"
#include "../ctm/ctm.h"
#include "../freecam.h"
#include "../trails.h"
#include "../tracks/thumbs.h"
#include "../tracks/tracks.h"

extern "C" void cGameViewMan_updateAll(void* p) __asm__("updateAll__12cGameViewMan");
extern "C" char* getenv(const char* name);  // not <stdlib.h> / <math.h>: their ulong clashes with common.h's
extern "C" float sqrtf(float x);
extern "C" unsigned int BXrandom[6];            // bx/bxrandom.cpp: the presentation's generator (cBxPseudoRng)
extern "C" void PcNetMatchRenderTop(struct cGame* game);       // pc/net/match.cpp
extern "C" void PcNetMatchStandingsDraw(struct cGame* game);   // pc/net/match.cpp (round HS2)
extern "C" void PcHubLoadRenderViews(struct cGame* game);      // pc/hub/hubload.cpp
extern "C" void PcHubLoadRenderTop(struct cGame* game);        // pc/hub/hubload.cpp (round LS: the crossfade)
extern "C" void PcHubLoadTransition(float* alpha);              // pc/hub/hubload.cpp (round LS: the crossfade)
extern "C" int PcHubLoadCovering(void);                         // pc/hub/hubload.cpp (round FR)
extern "C" int PcNetMatchCardShown(void);                       // pc/net/match.cpp (round HT1)
extern "C" void PcNetDrawBigText(struct cOVStateHUD1P* h, const char* id, const char* fallback, float r, float g,
                                 float b, float a);           // pc/net/notice.cpp
extern c2DRender* sPreG2D __asm__("G2D");
extern cGraphicsMan* sPreGrMan __asm__("GrMan");
extern sDrawState sPreDefaultDrawState __asm__("sDrawState_s_defaultDrawState");
extern t4Matrix sPreIdentity __asm__("t4mat_Identity");
int GetHashValue32(const char* name) __asm__("GetHashValue32__FPc");

namespace {

enum {
    kCross = 0x4000,                ///< the PS2 button word's Cross: the intro's "press X to skip"
    kFadeOutMs = 350,               ///< the skip's fade to black
    kFadeInMs = 700,                ///< the barrier's fade in
    kTextInMs = 400,                ///< the waiting text's fade in, after the picture's
    kAfterMs = 4000,                ///< after the release, the intro's fade stays undrawn this long (it has run out)
    kBlendMs = 400                  ///< the wait's camera blends into the countdown's own over this long
};
const double kFastRate = 32.0;      ///< the skipped pre-race's tick rate (HostSetVblankRate's most)

enum Skip { kNone, kFading, kFast, kDone };

struct State {
    int on;                         ///< a descriptor race with the intro and a local rider (PcPreRaceBegin)
    int world;                      ///< round DS1: a career world: on once its opening plays (a first visit's)
    Skip skip;
    int autoSkip;                   ///< round FR: the skip was a free ride's own (no press, no fade)
    unsigned long long skipNs;      ///< the skip's press
    unsigned long long fastNs;      ///< the fast-forward's start
    int fastTicks;                  ///< the pre-race's ticks at the skip (logged)
    int wasDiscarding;              ///< cNullGraphicsMan's discard before the fast-forward (a recovery's freeze)
    int waiting;                    ///< held at the barrier
    unsigned long long waitNs;      ///< the first held frame
    unsigned long long releaseNs;   ///< the barrier's release (0: not yet)
} s;

/** Round N3J: the transition alpha drawn (PcHook_transition_alpha) and the frame it was drawn in. */
struct {
    int frame;
    float alpha;
} sFade = {-1, 0.0f};

double MsSince(unsigned long long ns)
{
    return (double)(HostMonotonicNs() - ns) / 1e6;
}

float Clamp01(float v)
{
    return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}

/** The fast-forward's end (the barrier reached, or the race left): the rate and the pictures as before. */
void EndFast(const char* why)
{
    if (s.skip != kFast)
        return;
    s.skip = kDone;
    HostSetVblankRate(1.0);
    cNullGraphicsMan::setDiscard(s.wasDiscarding);
    HostLog("race", "intro skipped: the rest of the pre-race ran unseen in %.0f ms (%s)", MsSince(s.fastNs), why);
}

/**
 * The black quad over the whole picture (cFadeScreen::drawFade's draw, any alpha), in 2D layer @p layer (0-31: the
 * draw state's layer bits; 31, the top, over everything; round SP: 8, the game's transitions' layer, under the HUD).
 */
void DrawFill(float alpha, int layer, float r, float g, float b)
{
    if (alpha <= 0.0f || !sPreG2D || !sPreGrMan)
        return;
    cGraphicsMan* gm = sPreGrMan;
    gm->m_pCurrentDrawState[1] = gm->m_pCurrentDrawState[0];
    gm->m_pCurrentDrawState++;
    *gm->m_pCurrentDrawState = sPreDefaultDrawState;
    gm->SetViewportOrthographic(-1.0f, -1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0, 0);
    gm->SetView1(sPreIdentity);
    gm->m_pCurrentDrawState->m_bitGroups[2] = (gm->m_pCurrentDrawState->m_bitGroups[2] & ~0x3E0u)
                                              | (((unsigned int)layer << 5) & 0x3E0u);
    gm->m_pCurrentDrawState->m_bitGroups[1] = (gm->m_pCurrentDrawState->m_bitGroups[1] & ~0x1800000) | 0x1000000;
    gm->m_pCurrentDrawState->m_bitGroups[1] &= ~0x300000;
    gm->m_pCurrentDrawState->m_bitGroups[1] &= ~0xFF000;
    sPreG2D->drawRect(t2Vector(-1.0f, -1.0f), t2Vector(1.0f, 1.0f), tARGB(Clamp01(alpha), r, g, b), 0.0f);
    gm->m_pCurrentDrawState--;
}

void DrawBlack(float alpha, int layer = 31)
{
    DrawFill(alpha, layer, 0.0f, 0.0f, 0.0f);
}

/** The real camera's fields the wait's camera stands in for during a held frame's render (Swap / Unswap). */
struct sCamFields {
    cCameraController* controller;
    tPose pose;
    t4Matrix camMat;
    t4Vector direction;
    float view, nearZ, farZ;
};

// The wait's camera is worked out on copies (WaitCamera): the chase algorithm, its controller and list, and the
// camera. Placement copies, never destroyed (their destructors would free what the originals own).
unsigned char sAlgoBuf[sizeof(cDEFAULT_3ChaseAlgorithm)] __attribute__((aligned(16)));
unsigned char sCtlBuf[sizeof(cChaseCameraController)] __attribute__((aligned(16)));
unsigned char sListBuf[sizeof(cCameraAlgoList)] __attribute__((aligned(16)));
unsigned char sCamBuf[sizeof(cCamera)] __attribute__((aligned(16)));
unsigned char sNodeBuf[sizeof(cCameraAlgoListNode)] __attribute__((aligned(16)));

struct {
    int on;                         ///< SSX3_WAIT_CAMERA (default 1; 0: the game's own picture, N3G's), -1 unread
    int swapped;                    ///< the real camera holds the wait's camera (until Unswap)
    cCamera* cam;
    sCamFields saved;               ///< its own fields
    sCamFields wait;                ///< the wait's camera, this frame
    int frames;                     ///< frames drawn with the wait's camera; -1 after the blend (done this race)
    unsigned long long takeoverNs;  ///< the countdown's camera took over (0: not yet): the blend's start
} sView = {-1, 0, 0, {}, {}, 0, 0};

void ReadFields(const cCamera* c, sCamFields* f)
{
    f->controller = c->Controller;
    f->pose = c->Pose;
    f->camMat = c->CamMat;
    f->direction = c->Direction;
    f->view = c->View;
    f->nearZ = c->Near;
    f->farZ = c->Far;
}

void WriteFields(cCamera* c, const sCamFields* f)
{
    c->Controller = f->controller;
    c->Pose = f->pose;
    c->CamMat = f->camMat;
    c->Direction = f->direction;
    c->View = f->view;
    c->Near = f->nearZ;
    c->Far = f->farZ;
}

/**
 * The wait's camera: the countdown's riding camera, from the local rider's pose as the race camera works it out
 * (within a few units of the countdown's first picture: Blend), on copies: the chase
 * controller's riding algorithm (DEFAULT_3, the PS2's only riding camera: pc/fov.cpp) copied, snapped to its target
 * (cLookAtChaseAlgorithm::snapCurrent, as cScriptObjCamera::OnEndObjectUse hands the view back to the chase camera)
 * and updated once (updateAlgorithm, the countdown's first tick), then cCamera::updateCamMat on a copy of the camera
 * whose controller is a copy holding only that algorithm (the pose, the ground test, the shake, the matrix and the
 * lens). The real camera, controller, algorithm and BXrandom (the shake's draws) are untouched; the copies share the
 * target (cRiderCameraTarget: getters only). cRenderStateMan's view state follows the copy's position, as each real
 * camera update sets it (presentation; the countdown's own update sets it again).
 * @return 1 with @p out filled, 0 when the camera is not the expected one (the game's own picture stays)
 */
int WaitCamera(cGame* game, sCamFields* out)
{
    cGameViewMan* vm = game->ViewMan;
    cCamera* cam = vm && vm->m_uiNumView == 1 ? vm->PlayerCamera[0] : 0;
    cChaseCameraController* chase = cam ? cam->ChaseController : 0;
    if (!chase || !chase->Target || !chase->Target->Rider || !chase->AlgorithmList)
        return 0;
    cCameraAlgoListNode* head = chase->AlgorithmList->Head;
    if (!head || head->Next || !head->Algorithm ||
        head->Algorithm->AlgorithmType != CAMERA_ALGORITHM_CHASE_DEFAULT_3)
        return 0;
    unsigned int bx[6];
    for (int i = 0; i < 6; i++)
        bx[i] = BXrandom[i];
    cDEFAULT_3ChaseAlgorithm* algo =
        new (sAlgoBuf) cDEFAULT_3ChaseAlgorithm(*static_cast<cDEFAULT_3ChaseAlgorithm*>(head->Algorithm));
    algo->snapCurrent();
    algo->updateAlgorithm(false);
    cCameraAlgoListNode& node = *new (sNodeBuf) cCameraAlgoListNode(*head);
    node.Algorithm = algo;
    node.Weight = node.SmoothWeight = node.BlendRate = 1.0f;
    node.Prev = node.Next = 0;
    node.m_deleteAlgorithmOnDestruction = false;
    cCameraAlgoList* list = new (sListBuf) cCameraAlgoList(*chase->AlgorithmList);
    list->Head = &node;
    list->Length = 1;
    cChaseCameraController* ctl = new (sCtlBuf) cChaseCameraController(*chase);
    ctl->AlgorithmList = list;
    cCamera* c = new (sCamBuf) cCamera(*cam);
    c->Controller = ctl;
    c->ChaseController = ctl;
    c->snapResultAlgorithm();
    c->updateCamMat();
    ReadFields(c, out);
    out->controller = cam->ChaseController;      // the riding camera's lens (pc/fov.cpp RidingWeight)
    for (int i = 0; i < 6; i++)
        BXrandom[i] = bx[i];
    return 1;
}

/** Puts the real camera's own fields back after a held frame's render (or a frame that never rendered). */
void Unswap()
{
    if (!sView.swapped)
        return;
    WriteFields(sView.cam, &sView.saved);
    sView.swapped = 0;
}

/** A held frame: the real camera shows the wait's camera for its render (Unswap after it). */
void Swap(cGame* game)
{
    Unswap();
    if (!WaitCamera(game, &sView.wait))
        return;
    sView.cam = game->ViewMan->PlayerCamera[0];
    ReadFields(sView.cam, &sView.saved);
    WriteFields(sView.cam, &sView.wait);
    sView.swapped = 1;
    if (!sView.frames++)
        HostLog("race", "waiting for players: the camera behind the local rider (the countdown's first)");
}

/**
 * The countdown's first frames: the camera drawn goes from the wait's camera to the countdown's own (the game's, as
 * this frame's update left it) over kBlendMs, eased (position lerped, rotation and lens blended), so the start has no
 * cut where the two differ: the AI's restart at PreEvent's end (cAI::restart, every rider re-initialised) comes
 * before the countdown's camera is built, so its first picture is a few units from the one worked out at the barrier.
 */
void Blend(cGame* game, float k)
{
    cCamera* cam = game->ViewMan->PlayerCamera[0];
    if (!cam)
        return;
    k = k * k * (3.0f - 2.0f * k);
    sCamFields now, mix;
    ReadFields(cam, &now);
    mix = now;
    const tPose& a = sView.wait.pose;
    mix.pose.P.x = a.P.x + (now.pose.P.x - a.P.x) * k;
    mix.pose.P.y = a.P.y + (now.pose.P.y - a.P.y) * k;
    mix.pose.P.z = a.P.z + (now.pose.P.z - a.P.z) * k;
    float d = a.Q.x * now.pose.Q.x + a.Q.y * now.pose.Q.y + a.Q.z * now.pose.Q.z + a.Q.w * now.pose.Q.w;
    float sgn = d < 0.0f ? -1.0f : 1.0f;    // the shorter way round
    t4Vector q;
    q.x = a.Q.x + (sgn * now.pose.Q.x - a.Q.x) * k;
    q.y = a.Q.y + (sgn * now.pose.Q.y - a.Q.y) * k;
    q.z = a.Q.z + (sgn * now.pose.Q.z - a.Q.z) * k;
    q.w = a.Q.w + (sgn * now.pose.Q.w - a.Q.w) * k;
    float n = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (n <= 0.0f)
        return;
    q.x /= n, q.y /= n, q.z /= n, q.w /= n;
    mix.pose.Q = q;
    mix.view = sView.wait.view + (now.view - sView.wait.view) * k;
    cCamera* c = new (sCamBuf) cCamera(*cam);    // the matrix from the pose, as the game builds it
    c->Pose = mix.pose;
    c->cSimpleCamera::updateCamMat();
    mix.camMat = c->CamMat;
    mix.direction.x = c->CamMat.row[0].z, mix.direction.y = c->CamMat.row[1].z;
    mix.direction.z = c->CamMat.row[2].z, mix.direction.w = 0.0f;
    sView.cam = cam;
    sView.saved = now;
    WriteFields(cam, &mix);
    sView.swapped = 1;
}

} // namespace

/**
 * A descriptor race's load (pc/net/race.cpp, PcRaceLoad / race_fe): the presentation starts over.
 * @param on    1 with the intro (desc.intro) and a local rider
 * @param world a career world with a local rider: on from the first frame of an opening (PcPreRaceLoadFrame)
 */
extern "C" void PcPreRaceBegin(int on, int world)
{
    EndFast("a new load");
    Unswap();
    sView.frames = 0;
    sView.takeoverNs = 0;
    memset(&s, 0, sizeof s);
    s.on = on;
    s.world = world;
    PlatInputNeutralPresses();      // a press before the race's load skips nothing
}

/**
 * Each frame of the load (race_hold, before the barrier): the intro's skip. A press counts while the event's opening
 * plays (EventStart, its pre-race ticking: @p preTicks > 0; round IS: or the track start's NIS, the backcountry's
 * helicopter arrival); after kFadeOutMs of fading the rest runs fast. Round FR: a free ride's opening (TrackStart,
 * then EventStart) is skipped at its first pre-race tick, with no press or fade.
 * @param game     the game module
 * @param preTicks the pre-race's ticks so far
 */
extern "C" void PcPreRaceLoadFrame(struct cGame* game, int preTicks)
{
    unsigned int presses = PlatInputNeutralPresses();
    if (!(s.on || s.world) || !game)
        return;
    const bool nis = ScriptEngine && ScriptEngine->mPlayingNISList != keNISList_Num;
    if (!s.on && nis && preTicks > 0 && game->mCurrentStateID == kGFSM_TrackStart) {
        s.on = 1;                       // round DS1: a first visit's opening
        HostLog("race", "a career world's opening plays (pre-race tick %d)", preTicks);
    }
    if (!s.on)
        return;
    const bool opening = (preTicks > 0 && game->mCurrentStateID == kGFSM_EventStart)
                         || (nis && game->mCurrentStateID == kGFSM_TrackStart);
    // Round FR: a free ride's opening is the location's start (kGFSM_TrackStart: the peak's introduction, about 920
    // pre-race ticks), then EventStart's few ticks
    if (s.skip == kNone && preTicks > 0 && PcNetFreeRideOn() && !s.world
        && (game->mCurrentStateID == kGFSM_TrackStart || game->mCurrentStateID == kGFSM_EventStart)) {
        s.skip = kFading;               // round FR: a free ride's opening (the peak's introduction) is not shown
        s.autoSkip = 1;
        s.fastTicks = preTicks;
        HostLog("race", "intro skipped (a free ride's) at pre-race tick %d", preTicks);
    }
    int coverPct;
    if (s.skip == kNone && preTicks > 0 && PcNetCatchUpCover(&coverPct)) {
        s.skip = kFading;               // round RJ: a late join's pre-race runs behind the loading screen, fast
        s.autoSkip = 1;
        s.fastTicks = preTicks;
        HostLog("race", "intro skipped (a late join's, behind the loading screen) at pre-race tick %d", preTicks);
    }
    if (s.skip == kNone && (presses & kCross) && opening) {
        s.skip = kFading;
        s.skipNs = HostMonotonicNs();
        s.fastTicks = preTicks;
        HostLog("race", "intro skipped by the player at pre-race tick %d: fading out", preTicks);
    }
    if (s.skip == kFading && (s.autoSkip || MsSince(s.skipNs) >= kFadeOutMs)) {
        s.skip = kFast;
        s.fastNs = HostMonotonicNs();
        s.wasDiscarding = cNullGraphicsMan::discarding();
        cNullGraphicsMan::setDiscard(1);
        HostSetVblankRate(kFastRate);
    }
}

/**
 * Each held frame at the barrier (race_hold; the frame's update is skipped whole): the fast-forward ends, and the
 * views update (presentation: never hashed), so the fade-in shows the start.
 * @param game the game module
 */
extern "C" void PcPreRaceHeldFrame(struct cGame* game)
{
    if (!s.on || !game)
        return;
    if (!s.waiting) {
        EndFast("at the barrier");
        s.waiting = 1;
        s.waitNs = HostMonotonicNs();
        HostLog("race", "waiting for players: the start shown");
    }
    Unswap();
    if (game->ViewMan)
        cGameViewMan_updateAll(game->ViewMan);
}

/** The barrier's release (race_hold, the start): the countdown is next; the text goes. */
extern "C" void PcPreRaceRelease(void)
{
    EndFast("released");
    Unswap();
    if (!s.on || s.releaseNs)
        return;
    s.waiting = 0;
    s.releaseNs = HostMonotonicNs();
}

/**
 * Round FR: the skipped pre-race runs unseen now (its frames discarded): pc/hub/hubload.cpp's crossfade keeps the
 * loading screen whole meanwhile (a rollback's re-simulated frame, also discarded, is not this).
 * @return nonzero during the fast-forward
 */
extern "C" int PcPreRaceFastForward(void)
{
    return s.on && s.skip == kFast;
}

/** Round COOPLOAD: how long this machine has waited at the barrier for the other players, in ms (0: it does not). */
extern "C" int PcPreRaceWaitMs(void)
{
    return s.on && s.waiting ? 1 + (int)MsSince(s.waitNs) : 0;
}

/** The race left or ended (race.cpp's leave, abort): the rate and the pictures as before. */
extern "C" void PcPreRaceEnd(void)
{
    EndFast("the race was left");
    Unswap();
    s.on = 0;
}

/**
 * game_render_views (cGame::render, before the views are drawn): from the barrier until the countdown's own camera
 * takes over, the wait's camera stands in for the camera's for this render (WaitCamera, Swap; game_render_top puts
 * the camera's own fields back). After the release the game stays in PreEvent for a frame with the intro's camera
 * still current: that frame shows the wait's camera too, so the countdown's first picture follows it with no cut.
 * Round HS2: first, between a match's heats, the heat standings' online columns (pc/net/match.cpp).
 * Round HB2: then a drop-in start's held frames (pc/net/dropin.cpp: no UI, the paused frames' camera).
 * @param game the game module
 */
extern "C" void PcHook_game_render_views(struct cGame* game)
{
    PcTracksCameraRender(game);     // round T5F14: the eye's catch-up after a snap (pc/tracks/tubecam.cpp)
    PcThumbCamRender(game);         // round TH: a thumbnail camera stands in (pc/tracks/thumbcam.cpp)
    PcNetMatchStandingsDraw(game);  // round HS2: the heat standings' online columns, before the UI is drawn
    PcHubLoadRenderViews(game);     // round K13b: no UI under the loading screen's dissolve (pc/hub/hubload.cpp)
    PcNetDropInRenderViews(game);   // round HB2: a drop-in's held riders: no UI, the paused frames' camera (dropin.cpp)
    if (!s.on || !game || !game->ViewMan)
        return;
    if (sView.on < 0) {
        const char* e = getenv("SSX3_WAIT_CAMERA");
        sView.on = !(e && *e == '0');
    }
    cCamera* cam = game->ViewMan->PlayerCamera[0];
    bool before = s.waiting || (s.releaseNs && game->mCurrentStateID == kGFSM_PreEvent && cam &&
                                cam->Controller != cam->ChaseController);
    if (sView.on && before && sView.frames >= 0 && !sView.takeoverNs) {
        Swap(game);
        return;
    }
    if (!s.releaseNs || sView.frames <= 0)
        return;
    if (!sView.takeoverNs) {
        sView.takeoverNs = HostMonotonicNs();
        const t4Vector& a = sView.wait.pose.P;
        const t4Vector& b = cam ? cam->Pose.P : a;
        HostLog("race", "the countdown's camera takes over from the wait's after %d frames (%.1f units apart): "
                "blended over %d ms", sView.frames, sqrtf((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y) +
                (b.z - a.z) * (b.z - a.z)), kBlendMs);
    }
    double t = MsSince(sView.takeoverNs) / kBlendMs;
    if (t < 1.0)
        Blend(game, (float)t);
    else
        sView.frames = -1;          // done for this race
}

/**
 * transition_alpha (cTransitionMan::render, the alpha it draws): from the barrier until kAfterMs after the release,
 * the intro's held fade is not drawn (DrawBlack's fade replaces it); its state, and what it decides, are untouched.
 * @param tm    the view's transition manager (unused)
 * @param alpha the alpha it draws, in and out
 */
extern "C" void PcHook_transition_alpha(struct cTransitionMan* tm, float* alpha)
{
    if (s.on && alpha && (s.waiting || (s.releaseNs && MsSince(s.releaseNs) < kAfterMs)))
        *alpha = 0.0f;
    PcNetSpectateTransitionAlpha(tm, alpha);    // round RM1: the local rider's reset fade not over another rider
    PcHubLoadTransition(alpha);     // round LS: the intro's fade from black not drawn under the loading's crossfade
    if (alpha && sPreGrMan) {                   // round N3J: what is drawn, for PcNetTransitionAlpha
        sFade.frame = sPreGrMan->getCurrentFrameCount();
        sFade.alpha = *alpha;
    }
}

/**
 * Round SP (fork issue #37; pc/net/spectate.cpp's switch between riders far apart): a black quad over the whole
 * picture at @p alpha in the game's transitions' layer (8: under the HUD and the spectate prompt). The caller's
 * viewport and view are kept.
 */
extern "C" void PcNetDrawBlackUnderHud(float alpha)
{
    if (alpha <= 0.0f || !sPreGrMan)
        return;
    sPreGrMan->PushViewport();
    sPreGrMan->PushView();
    DrawBlack(alpha, 8);
    sPreGrMan->PopViewport();
    sPreGrMan->PopView();
}

/**
 * Round RM1 (pc/net/spectate.cpp: the reset fade of the rider shown): a quad of colour @p r @p g @p b (0-1) over the
 * whole picture at @p alpha in the transitions' layer (8: under the HUD), as PcNetDrawBlackUnderHud.
 */
extern "C" void PcNetDrawFillUnderHud(float alpha, float r, float g, float b)
{
    if (alpha <= 0.0f || !sPreGrMan)
        return;
    sPreGrMan->PushViewport();
    sPreGrMan->PushView();
    DrawFill(alpha, 8, r, g, b);
    sPreGrMan->PopViewport();
    sPreGrMan->PopView();
}

/**
 * Round N3J (pc/net/spectate.cpp's nametags): the alpha of the game's transition drawn this frame (its fades to and
 * from black, through cTransitionMan::render: layer 8, under the HUD), 0 when none is drawn.
 */
extern "C" float PcNetTransitionAlpha(void)
{
    return sPreGrMan && sFade.frame == sPreGrMan->getCurrentFrameCount() ? sFade.alpha : 0.0f;
}

/**
 * game_render_top (cGame::render, after the UI, before the frame is closed): the skip's fade to black, the barrier's
 * fade in and its "WAITING FOR PLAYERS".
 * @param game the game module
 */
extern "C" void PcHook_game_render_top(struct cGame* game)
{
    PcThumbCamRestore(game);        // round TH: the game's camera back (pc/tracks/thumbcam.cpp)
    PcThumbsDrawPreview();          // round TH: the last thumbnail shot, for a few seconds (pc/tracks/thumbs.cpp)
    PcFreeCamDraw();                // round FCAM: the free camera's overlay (pc/freecam.cpp)
    PcReplayViewDraw();             // round RP1: the replay viewer's overlay (pc/net/replayview.cpp)
    PcTrailTestDraw();              // round ACTRAIL: a test's picture of the trails' previews (pc/trails.cpp)
    PcNetWatchersDraw();            // round SV1: the HUD's eye count (pc/net/spectate.cpp)
    PcTracksCameraRestore();        // round T5F14: the camera's own eye back (pc/tracks/tubecam.cpp)
    PcHubLoadRenderTop(game);       // round LS: the online loading screen dissolving over the race's first frames
    PcNetDropInRenderTop(game);     // round HB2: what PcNetDropInRenderViews changed, put back (dropin.cpp)
    if (!s.on || !game || PcNetMatchCardShown()) {
        if (s.on && game)           // round HB5: a later heat's drop-in 3-2-1 as the card or its black fades out
            PcNetDropInDraw(game);  // (the HUD's digits drawn there before; dropin.cpp)
        PcNetMatchRenderTop(game);  // round OL1a / HT1: the between-heats card (pc/net/match.cpp): it says what the
        if (s.on && game)           // next heat waits for, over its own backdrop (no fade or WAITING FOR PLAYERS)
            Unswap();
        return;
    }
    float black = 0.0f;
    if (s.skip == kFading)
        black = (float)(MsSince(s.skipNs) / kFadeOutMs);
    else if (s.skip == kFast)
        black = 1.0f;
    if (s.waiting)
        black = 1.0f - (float)(MsSince(s.waitNs) / kFadeInMs);
    if (s.autoSkip && PcHubLoadCovering())
        black = 0.0f;               // round FR: the loading screen dissolves into the start itself
    DrawBlack(black);
    PcNetDropInDraw(game);          // round HB: the drop-in's 3-2-1 over the helicopter's drop (pc/net/dropin.cpp)
    if (s.waiting && game->UI && !PcCtmCoop()) {   // (round COOPLOAD: in co-op the card names the partner, coophud.cpp)
        static int hud;
        if (!hud)
            hud = GetHashValue32("hud");
        cOVStateHUD1P* h = (cOVStateHUD1P*)game->UI->mStateStack.findState(hud);
        float a = Clamp01((float)((MsSince(s.waitNs) - kFadeInMs * 0.5) / kTextInMs));
        if (h && a > 0.0f)
            PcNetDrawBigText(h, "kT_PCNetWaiting", "WAITING FOR PLAYERS", 1.0f, 1.0f, 1.0f, a);
    }
    Unswap();                       // the frame is drawn: the camera's own fields back before the next update
}
