// pc/net/viewer.cpp: what one machine shows in an online race (round MW, 2026-12-09; docs/online/MODES_ONLINE.md
// section 18.6; fork issues #28, #31). Host build only; nothing changes outside a descriptor race (PcRaceActive).
//
// Every machine runs the same world scripts (the simulation); some of what they do only changes what a player sees or
// hears. The game's rule for that is one shared screen (one rider, or two in split screen); online each machine shows
// one rider: its own, or the one it watches (pc/net/spectate.cpp). Here:
//  - The career's story movie (hook story_movie): a peak's first-time intro (cGFTrackStartState_preloadUpdate, on the
//    career's path at locations 14-16 when the boot profile has not been there: every online run from a peak's top)
//    leaves its video (categories 29-31: peak 3's EBC3ws.mpc) out of the NIS list. The intro's in-engine opening
//    (script categories 0 and 1, or 16 and 17: the drop from the helicopter) stays.
//  - Lightning (hook world_flash): a world script's Lightning (DRA4's and EBA3's) flashes the screen and brings the
//    thunder (DoLightningFlash) for any human rider; online only on the machines that show that rider. The script's
//    AIRandom draw before it is the simulation's and stays; the flash is the screen tint's state (cScreenTint), which
//    the simulation never reads.
//  - The sky (pc/net/freeride.cpp, hooks sky_swap and sky_view) draws the sky of PcNetViewRider's rider.
// Already per machine (unchanged): fog, the screen tint, the weather and the world painter's lighting follow each
// view's camera (cVisualEffectsMan::commonUpdate); the camera shake goes to the local riders' cameras
// (CameraShakeFunc: by the local rider's distance, also while this machine watches another rider); world sounds play
// at their instances (heard from the camera); the audio world painter (ambience, music triggers, mix) runs for the
// local rider (cSSXAudio::UpdateAudioWorldPainter: view 0 or 1; another machine's rider has view -2), at the watched
// rider's place while this machine watches another one (round RM1: pc/net/watchsound.cpp PcNetWatchSoundPainter).

#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "main/game.h"
#include "main/ssxapp.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "pc_hook.h"
#include "race.h"
#include "rollback.h"
#include "spectate.h"
#include "viewer.h"

extern "C" int PcNetViewRider(void)
{
    cGame* game = SSXApp ? SSXApp->Game : 0;
    const cAI* ai = game ? game->AI : 0;
    if (!ai || !PcRaceActive())
        return -1;
    const int watched = PcNetSpectateWatched();
    if (watched >= 0)
        return watched;
    const int slot = PcRaceLocalSlot();
    const cRider* r = slot >= 0 && slot < kPcRaceSlots ? ai->Players[slot] : 0;     // a cPlayer is a cRider
    return r ? r->mAIIndex : -1;
}

/**
 * Hook story_movie (cGFTrackStartState_preloadUpdate, a peak's first-time intro): no career story movie online (fork
 * issue #28: the machines with movies on played peak 3's at the start of an All Peaks race).
 * @param location  the peak's location (14-16)
 * @return 1 (handled: no video) in a descriptor race, else 0
 */
extern "C" int PcHook_story_movie(int location)
{
    if (!PcRaceActive())
        return 0;
    HostLog("race", "location %d's career story movie left out of the intro (online)", location);
    return 1;
}

/**
 * Hook world_flash (LightningFunc, its rider a human): online, the flash and its thunder only where that rider is
 * shown (fork issue #31: Intimidator's thunder on every screen).
 * @param being  the script's rider (cWScriptMan::Being, a cAI::Riders index)
 * @return 1 (handled: no flash here) in a descriptor race when this machine shows another rider, else 0
 */
extern "C" int PcHook_world_flash(int being)
{
    if (!PcRaceActive())
        return 0;
    const int shown = PcNetViewRider();
    if (!PcRollbackResimulating()) {
        const cGame* game = SSXApp ? SSXApp->Game : 0;
        HostLog("race", "AI tick %d: rider %d's lightning: %s (this machine shows rider %d)",
                game && game->AI ? game->AI->AITick : -1, being, being == shown ? "shown" : "not shown", shown);
    }
    return being != shown;
}
