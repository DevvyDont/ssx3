// pc/tracks/freestyle.cpp: Freestyle (SSX Tricky's Showoff) as a standalone single event on an imported track (round
// T5F; notes/tracks/FREESTYLE.md). Host build only.
//
// Track Packs' Freestyle (pc/tracks/packs.cpp) starts SSX 3's slopestyle, kGAMEMODE_SLOPESTYLE / kGAMEEVENT_SLOPESTYLE,
// on the single-event path on an imported track's freestyle world (`_S`: Showoff's objects, paths, lanes, time gates;
// tools/tracks compile.py mode_view). It runs as SSX 3's own slopestyle event: its gate and countdown, its HUD (the
// points and the time left), its trick scoring, its checkpoints (a time bonus each: Tricky's time gates), its finish
// overlay and results with Restart and Quit. Tricky's rules where SSX 3's differ (the user's D11 and the evidence in
// FREESTYLE.md 1):
//  - hook freestyle_rules (cGMBigAirHandler::init, at its end): solo, as Tricky's Showoff. SSX 3's single-event
//    slopestyle races one computer and ranks the rider against five simulated scores; here no computer is loaded and
//    no score is simulated (iNumberAI, iSimAI 0: the load's computer count is their difference), so the results list
//    the rider alone. The time limit is Showoff's clock of the track (Tricky's course table, carried by the world's
//    behaviour member: PcTracksShowoffClock), not location 0's slopestyle limit; a track with no clock (Untracked: 0)
//    is untimed (bIsTimedEvent 0), and the run ends at the finish line.
//  - hook freestyle_timeout (cRider::updateFinishTest): SSX 3 makes a rider whose time ran out did-not-finish (score
//    0); Tricky's clock at 0 runs the finish for every rider (0x1138b0 -> 0x11da40) and the points stand. The run ends
//    there as a finish.
// The gems (pc/tracks/race.cpp Pickups) and Megaplex's laps (LapsOn) run in any world that has them. Restart and Quit
// are the game's; after Quit the front end opens Track Packs on the track's modes (pc/fe/trackpacks.cpp).
//
// A standalone Freestyle is kGAMEMODE_SLOPESTYLE on a path other than the career's while a Track Packs freestyle pick
// holds location 22. Retail slopestyle events never match it.
#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/ridermetrix.h"
#include "be/beintnewrace.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/ssxapp.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../net/rollback.h"
#include "pc_hook.h"
#include "packs.h"
#include "tracks.h"

extern "C" void cUIState_hideObjSafe(void* self, char* name);
extern char str_gold[];         // the results' medal icons and help text (cOVState_FINAL_STANDINGS)
extern char str_silver[];
extern char str_bronze[];
extern char str_helptext_b[];

namespace {
/** The HUD's flag for the standings panel (cOVStateHUD1P::onUpdate: the top three against uiFinalScores). */
const int kHudStandings = 0x10;
} // namespace

extern "C" int PcFreestyleStandalone(void)
{
    if (cBENewRaceInterface_newRace.cGameMode != kGAMEMODE_SLOPESTYLE ||
        cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_WORLDCIRCUIT)
        return 0;
    int mode = -1;
    return PcPacksPicked(&mode) != 0 && mode == kPcModeFreestyle;
}

/**
 * Hook freestyle_rules (cGMBigAirHandler::init, at its end; it runs at each heat's start, a restart's too): a
 * standalone Freestyle is solo and timed by Showoff's clock (the file comment).
 * @param gm  the game-mode manager the handler set up
 */
extern "C" void PcHook_freestyle_rules(struct cGameModeMan* gm)
{
    if (!gm || !PcFreestyleStandalone())
        return;
    const int cs = PcTracksShowoffClock();         // 1/100 s
    gm->iNumberAI = 0;
    gm->iSimAI = 0;
    gm->uiTimeLimit = (unsigned int)(cs * 60 / 100);   // AI ticks (60 a second), as getTimeLimit's seconds * 60
    gm->bIsTimedEvent = cs > 0;
    cGameModeMan::uiFinalScores[0] = 0;
    gm->sortScores(1);
    HostLog("freestyle", "solo, heat %d: %s", gm->iHeatNum,
            cs > 0 ? "timed by Showoff's clock" : "untimed (the track has no Showoff clock)");
    if (cs > 0)
        HostLog("freestyle", "time limit %d.%02d s (%u ticks)", cs / 100, cs % 100, gm->uiTimeLimit);
}

/**
 * Hook freestyle_timeout (cRider::updateFinishTest, the time limit just passed and @p rider marked did-not-finish,
 * before its finish event): in a standalone Freestyle the run ends as Tricky's does when its clock reaches 0, a
 * finish whose points stand (0x1138b0 runs the finish routine 0x11da40 for every rider).
 * @param rider  the rider whose time ran out
 */
extern "C" void PcHook_freestyle_timeout(struct cRider* rider)
{
    if (!rider || !PcFreestyleStandalone())
        return;
    rider->mDidNotFinish = 0;
    if (!PcRollbackResimulating())
        HostLog("freestyle", "rider %d: time is up at race tick %d: the run ends with its points", rider->mAIIndex,
                SSXApp && SSXApp->Game && SSXApp->Game->AI ? SSXApp->Game->AI->EventTimerTick : -1);
}

/**
 * Hook freestyle_hud (cOVStateHUD1P::onUpdate, its flags just taken from the event's row): a standalone Freestyle's
 * HUD has no standings panel (flag 0x10: the rider's place against the other scores; there are none).
 * @param flags  the HUD's flags, changed
 */
extern "C" void PcHook_freestyle_hud(int* flags)
{
    if (flags && PcFreestyleStandalone())
        *flags &= ~kHudStandings;
}

/**
 * Hook freestyle_results (cOVState_FINAL_STANDINGS::onGainTransition, the rider rows' count just chosen): a standalone
 * Freestyle lists its rider alone (the other rows are hidden as for a smaller field).
 * @param count  the rows shown, changed
 */
extern "C" void PcHook_freestyle_results(int* count)
{
    if (count && PcFreestyleStandalone())
        *count = 1;
}

/**
 * Hook freestyle_results_medal (cOVState_FINAL_STANDINGS::onGainTransition, the medal and the help text just set): a
 * solo run always ranks first, so SSX 3's medal for it means nothing; the medal and its text are hidden (the medal
 * rule is the user's decision: FREESTYLE.md 3).
 * @param state  the results overlay
 */
extern "C" void PcHook_freestyle_results_medal(struct cUIState* state)
{
    if (!state || !PcFreestyleStandalone())
        return;
    char* const hide[] = {str_gold, str_silver, str_bronze, str_helptext_b};
    for (unsigned i = 0; i < sizeof hide / sizeof hide[0]; i++)
        cUIState_hideObjSafe(state, hide[i]);
    HostLog("freestyle", "results: %u points, the rider alone, no medal", cGameModeMan::uiFinalScores[0]);
}

/**
 * Each AI tick (hook tick_input, through PcTracksTickInput): the log only. In a standalone Freestyle, a change of the
 * time limit (a checkpoint's bonus: cGMBigAirHandler::riderCheckpointHit) is logged with the race tick and the
 * rider's points. Writes no game state.
 */
extern "C" void PcFreestyleTick(struct cGame* game)
{
    static unsigned int limit = 0;
    if (!game || !game->AI || !SSXApp || !SSXApp->GameModeMan || !PcFreestyleStandalone() ||
        PcRollbackResimulating())
        return;
    const cGameModeMan* gm = SSXApp->GameModeMan;
    const cRider* r = game->AI->Riders[0];
    if (gm->uiTimeLimit != limit && limit != 0 && gm->uiTimeLimit > limit && game->AI->EventTimerTick > 0)
        HostLog("freestyle", "checkpoint at race tick %d: +%u s, time limit %u s, %d points", game->AI->EventTimerTick,
                (gm->uiTimeLimit - limit) / 60, gm->uiTimeLimit / 60,
                r && r->mMetrix ? r->mMetrix->Totals.TotalPoints : -1);
    limit = gm->uiTimeLimit;
}
