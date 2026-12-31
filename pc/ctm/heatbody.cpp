// pc/ctm/heatbody.cpp: a career event's computer riders wear their own bodies in every heat (round HEATBODY,
// 2026-12-31; pc/ctm/heatbody.h). Host build only.
//
// Each heat of a career Race has its own line-up. Offline cGFNextHeatState purges the computer riders and makes the
// next heat's (prepareToPurgeComputerRiders, a few drawn frames, cleanupAfterRace, initAIRiders). Online the next heat
// goes through cGame::restart (pc/net/race.cpp HeatRestart says why), which keeps every rider: the names, the voices
// and the levels were the new character's, the model the first heat's. Here the same purge runs in the restart's load,
// before the game's first update of it, on every machine (the server too):
//  - only when a character or a cheat character changed: the same heat again keeps its riders;
//  - all the computer riders, as offline: cAI's own functions make them in one order, so every machine draws the same
//    random numbers for them (the wait draws none);
//  - the players' riders are not touched; no rollback ring runs there (the restart's fence; no ring before the gate);
//  - an event without computer riders has two actors for the podium (Freestyle: the final's two best), which a Restart
//    Event's new line-up changes: the same for them.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/computer.h"
#include "ai/rider.h"
#include "animation/animmodel.h"
#include "animation/mdfarchive.h"
#include "be/beintnewrace.h"
#include "be/belibrary.h"
#include "bx/memory.h"
#include "main/game.h"
#include "main/ssxapp.h"

#include "../../host/gfx/nullgraphicsman.h"
#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"
#include "ctm.h"
#include "heatbody.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int cMemMan_totalUnused(void);
signed char cBELibrary_getCharacterID(int index);       // be/belibrary

namespace {

enum {
    kBodies = 6,
    kHoldFrames = 12,       ///< the longest wait: a catch-up draws few pictures, a server none
    kLoadNs = 12000000      ///< a frame's loading steps
};

struct {
    int character[kBodies], cheat[kBodies];     ///< by race rider, before the restart
    int computers, actors;                      ///< which are due
    int held;
    int loading;                                ///< made again, their files being loaded
    int frames, steps;                          ///< the load's (the log's)
    unsigned long long busyNs;
} sDue;
unsigned long long sRestartNs;      ///< the last heat restart (0: none since the segment's start; the log's)

/** SSX3_CTM_HEAT_BODIES=0 (a test): heat 1's bodies stay, as before this round. */
int On()
{
    const char* e = getenv("SSX3_CTM_HEAT_BODIES");
    return !(e && *e == '0');
}

/**
 * Their files: cAI::loadRiders is one step of one rider, which the event's start makes once a frame; here as many as
 * a frame has time for, the file threads run in between. A rider is about 5 steps, 40 small reads of the disc.
 * The game's updates wait: the riders are set up in their order, between the same two updates on every machine.
 * @return 1 while there is more to load, else 0
 */
int Load(cAI* ai)
{
    const unsigned long long from = HostMonotonicNs();
    sDue.frames++;
    while (!ai->isAILoadedAndReady()) {
        if (HostMonotonicNs() - from > kLoadNs) {
            sDue.busyNs += HostMonotonicNs() - from;
            return 1;
        }
        ai->loadRiders();
        HostYieldEeThreads();
        sDue.steps++;
    }
    sDue.busyNs += HostMonotonicNs() - from;
    HostLog("ctm", "the heat's riders: loaded in %d steps over %d frames (%.0f ms at work, %.0f ms after the restart)",
            sDue.steps, sDue.frames, sDue.busyNs / 1e6, (HostMonotonicNs() - sRestartNs) / 1e6);
    memset(&sDue, 0, sizeof sDue);
    return 0;
}

} // namespace

extern "C" void PcCtmBodiesReset(void)
{
    memset(&sDue, 0, sizeof sDue);
    sRestartNs = 0;
}

extern "C" void PcCtmBodiesBefore(struct cGame* game)
{
    PcCtmBodiesReset();
    sRestartNs = HostMonotonicNs();
    for (int i = 0; i < game->AI->NumberOfRidersAllocated && i < kBodies; i++) {
        sDue.character[i] = cBELibrary_getCharacterID(i);
        sDue.cheat[i] = cBELibrary::getCheatCharacterID(i);
    }
}

extern "C" void PcCtmBodiesAfter(struct cGame* game)
{
    cAI* ai = game->AI;
    if (!On())
        return;
    for (int i = 0; i < ai->NumberOfComputersAllocated; i++) {
        const int r = ai->Computers[i]->mAIIndex;
        if (cBELibrary_getCharacterID(r) != sDue.character[r] || cBELibrary::getCheatCharacterID(r) != sDue.cheat[r])
            sDue.computers = 1;
    }
    for (int i = 0; i < ai->NumberOfActorsAllocated && i < 2; i++)
        if (ai->PodiumActorList[i] != sDue.character[ai->Actors[i]->mAIIndex])
            sDue.actors = 1;
    if (sDue.computers)
        ai->prepareToPurgeComputerRiders();
    if (sDue.actors)
        ai->prepareToPurgeComputerActors();
}

extern "C" int PcCtmBodiesHold(struct cGame* game)
{
    cAI* ai = game->AI;
    if (sDue.loading)
        return Load(ai);
    if (!sDue.computers && !sDue.actors)
        return 0;
    if (((sDue.computers && !ai->isReadyToPurgeComputerRiders())
         || (sDue.actors && !ai->isReadyToPurgeComputerActors())) && ++sDue.held < kHoldFrames)
        return 1;
    const int computers = ai->NumberOfComputersAllocated, actors = ai->NumberOfActorsAllocated;
    if (sDue.computers) {
        ai->cleanupAfterRace();
        ai->initAIRiders();
    }
    if (sDue.actors) {
        ai->cleanupActors();
        ai->initAIActors(actors);
    }
    HostLog("ctm", "the heat's riders: %d computer riders and %d podium actors made again for their new characters "
            "(%d frames held, %.0f ms after the restart)", sDue.computers ? computers : 0, sDue.actors ? actors : 0,
            sDue.held, (HostMonotonicNs() - sRestartNs) / 1e6);
    sDue.loading = 1;
    return Load(ai);
}

extern "C" void PcCtmBodiesLog(struct cGame* game)
{
    cAI* ai = game->AI;
    if (!ai->NumberOfComputersAllocated && !ai->NumberOfActorsAllocated)
        HostLog("ctm", "body: no computer riders");
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < kBodies; i++) {
        cRider* r = ai->Riders[i];
        if (!r || !r->isComputer() || !r->mAnimModel)
            continue;
        // the model itself, not what it should be: the size and counts of its parts (their names are the same for all)
        int parts = 0;
        unsigned int print = 2166136261u;
        for (int p = 0; p < r->mAnimModel->NumModelParts; p++) {
            for (int lod = 0; lod < tModelPartRef::kNumLODs; lod++) {
                const tModelPartVariant* v = r->mAnimModel->ModelRefs[p].ModelLOD[lod].Variants;
                const tMdfModelHeader* h = v ? v->Header : 0;
                if (!h)
                    continue;
                parts++;
                const int w[] = {p, lod, h->mDataSize, h->mNumBlendedMatrices, h->mNumMatrixBlocks, h->mNumMeshes,
                                 h->mNumBones};
                for (unsigned int k = 0; k < sizeof w / sizeof w[0]; k++)
                    print = (print ^ (unsigned int)w[k]) * 16777619u;
            }
        }
        HostLog("ctm", "body: rider %d%s (character %d, cheat %d): model %08x of %d parts", i,
                r->mIsActor ? ", a podium actor" : "", (int)cBELibrary_getCharacterID(i),
                cBELibrary::getCheatCharacterID(i), print, parts);
    }
    // what a purge that leaked would show, heat after heat
    const cNullGraphicsMan* gfx =
        static_cast<cNullGraphicsMan*>(static_cast<cGraphicsMan*>(cGraphicsMan_TheGraphicsMan));
    HostLog("ctm", "body: the restart's load took %.0f ms; the game's heap: %u KB in use; %d textures",
            sRestartNs ? (HostMonotonicNs() - sRestartNs) / 1e6 : 0.0,
            (cMemMan_m_heapSize - (unsigned int)cMemMan_totalUnused()) / 1024, gfx->texturesInUse());
}
