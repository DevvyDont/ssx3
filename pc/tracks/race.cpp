// pc/tracks/race.cpp: race logic for imported tracks that SSX 3 has no native form for (track import round T3A;
// notes/tracks/COMPILER.md 8, PLAN.md 4.3 and 4.5). Host build only.
//
// 1. Reset volumes. A compiled world may carry a behaviour member, data/worlds/<world>.beh (tools/tracks/compile.py),
//    next to its .sdb / .ssb. It lists oriented boxes: a rider whose position is inside one resets, as SSX 3's own
//    reset surfaces do (cRider::checkForReset, here with eAR_Scripted: the scripts' reset kind). Only what has no
//    native form comes here: a reset patch is the patch flag 0x02 (m_sSurfaceFlags, the game's own), but SSX 3's
//    surface table has no reset surface (IsResetSurface is 0 in all its rows) for a collision object to use, and a
//    trigger with no collision (Tricky's ResetZone planes) needs a world script. So Tricky's reset objects (the
//    ResetZones, the rivers, the reset crowd stands: COMPILER.md 8) are volumes.
//    - It is part of the simulation. It keeps no state: every AI tick (hook tick_input, before cAI::update, also on
//      a tick rollback re-simulates) it reads the riders' positions and motion states, and a rider already resetting
//      (motion state 3) or past the finish line is left alone. The test is float32 dot products only.
//    - The member is read once, when the dev selector picks the world (PcTracksDevGameStart); a world without one
//      (retail, T0-T2 worlds) has no volumes and the tick does nothing.
// 2. The development autopilot, SSX3_TRACK_AUTOPILOT=1 (a test switch, not a setting; COMPILER.md 8): the local human's
//    pad comes from pc/net's input bot (PcNetGlueBot: the stick toward the AI path ahead, tuck, a jump when slow) in a
//    descriptor race (SSX3_RACE: the bot's values become the device pad that pc/net/race.cpp samples). Off by default;
//    it never runs in a retail path.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "input/inputpad.h"
#include "main/game.h"
#include "main/ssxapp.h"

#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "../net/rollback.h"
#include "tracks.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int PcNetGlueBot(struct cGame* game, int rider, float* v);   // pc/net/netglue.cpp

namespace {

/** One reset volume: an oriented box, centre and three half-extent vectors (cm, world space). */
struct ResetVolume {
    float centre[3];
    float axis[3][3];
    float axisLen2[3];      ///< axis[k] . axis[k]: the point is inside when |d . axis[k]| <= this for all k
};

enum {
    kMaxVolumes = 512,      ///< more than any Tricky world's reset objects (Garibaldi 128)
    kBehVersion = 1,
    kRiderResetting = 3     ///< cRider motion state 3: the reset (cRider::checkForReset sets it)
};

struct RaceState {
    int count;
    ResetVolume vol[kMaxVolumes];
    int resets;             ///< resets the volumes started since the world was picked (the log line)
    int autopilot;          ///< SSX3_TRACK_AUTOPILOT, read once
    int autopilotRead;
} sRace;

unsigned int Be32(const unsigned char* p)
{
    return (unsigned int)p[0] << 24 | (unsigned int)p[1] << 16 | (unsigned int)p[2] << 8 | p[3];
}

unsigned int Le32(const unsigned char* p)
{
    return (unsigned int)p[0] | (unsigned int)p[1] << 8 | (unsigned int)p[2] << 16 | (unsigned int)p[3] << 24;
}

float LeF(const unsigned char* p)
{
    unsigned int u = Le32(p);
    float f;
    memcpy(&f, &u, 4);
    return f;
}

int SameName(const char* a, const char* b)
{
    for (; *a && *b; a++, b++) {
        char x = *a >= 'A' && *a <= 'Z' ? (char)(*a + 32) : *a, y = *b >= 'A' && *b <= 'Z' ? (char)(*b + 32) : *b;
        if (x != y)
            return 0;
    }
    return *a == *b;
}

/**
 * Finds member @p want in the BIGF big @p path (through the overlay): its offset and size. @return 1 when found.
 */
int FindMember(const char* path, const char* want, unsigned int* off, unsigned int* len)
{
    static unsigned char dir[0x800];
    unsigned int size = 0;
    if (PlatOverlayReadPath(path, 0, dir, 16, &size) != 16 || memcmp(dir, "BIGF", 4) != 0)
        return 0;
    unsigned int count = Be32(dir + 8), hsize = Be32(dir + 12);
    if (hsize < 16 || hsize > sizeof dir || PlatOverlayReadPath(path, 0, dir, hsize, 0) != (long)hsize)
        return 0;
    for (unsigned int i = 0, o = 16; i < count && o + 8 < hsize; i++) {
        unsigned int at = o + 8, end = at;
        while (end < hsize && dir[end])
            end++;
        if (end >= hsize)
            return 0;
        if (SameName((const char*)dir + at, want)) {
            *off = Be32(dir + o);
            *len = Be32(dir + o + 4);
            return *off <= size && *len <= size - *off;
        }
        o = end + 1;
    }
    return 0;
}

} // namespace

/**
 * Reads world @p world's behaviour member from the big at overlay path @p path (PcTracksDevGameStart, once the world
 * is picked). A world without one has no volumes; a malformed one stops the game (HostFatal), as the selector does.
 * Layout (little-endian; COMPILER.md 8): "PCTB", u32 version 1, u32 volume count, then per volume f32 centre[3] and
 * f32 axis[3][3] (half extents, cm).
 */
extern "C" void PcTracksRaceLoad(const char* world, const char* path)
{
    char want[48];
    unsigned int off = 0, len = 0;
    sRace.count = 0;
    sRace.resets = 0;
    snprintf(want, sizeof want, "data/worlds/%s.beh", world);
    if (!FindMember(path, want, &off, &len)) {
        HostLog("tracks", "%s: no behaviour member (no reset volumes)", world);
        return;
    }
    static unsigned char buf[12 + kMaxVolumes * 48];
    if (len < 12 || len > sizeof buf || PlatOverlayReadPath(path, off, buf, len, 0) != (long)len ||
        memcmp(buf, "PCTB", 4) != 0 || Le32(buf + 4) != kBehVersion)
        HostFatal("tracks", "%s: %s is not a version-%d behaviour member: recompile the track "
                  "(tools/tracks/compile.py)",
                  world, want, kBehVersion);
    unsigned int n = Le32(buf + 8);
    if (n > kMaxVolumes || len != 12 + 48 * n)
        HostFatal("tracks", "%s: %s: %u volumes in %u bytes", world, want, n, len);
    for (unsigned int i = 0; i < n; i++) {
        const unsigned char* p = buf + 12 + 48 * i;
        ResetVolume& v = sRace.vol[i];
        for (int k = 0; k < 3; k++)
            v.centre[k] = LeF(p + 4 * k);
        for (int a = 0; a < 3; a++) {
            for (int k = 0; k < 3; k++)
                v.axis[a][k] = LeF(p + 12 + 12 * a + 4 * k);
            v.axisLen2[a] = v.axis[a][0] * v.axis[a][0] + v.axis[a][1] * v.axis[a][1] + v.axis[a][2] * v.axis[a][2];
        }
    }
    sRace.count = (int)n;
    HostLog("tracks", "%s: %d reset volume(s)", world, sRace.count);
}

/** Leaving the track (PcTracksLeave): no volumes until the next world is picked. */
extern "C" void PcTracksRaceClear(void)
{
    if (sRace.count || sRace.resets)
        HostLog("tracks", "reset volumes: %d reset(s) this visit", sRace.resets);
    sRace.count = 0;
    sRace.resets = 0;
}

namespace {

/** Whether position @p p (cm) is inside volume @p v. */
int Inside(const ResetVolume& v, const float* p)
{
    float d[3] = {p[0] - v.centre[0], p[1] - v.centre[1], p[2] - v.centre[2]};
    for (int a = 0; a < 3; a++) {
        float t = d[0] * v.axis[a][0] + d[1] * v.axis[a][1] + d[2] * v.axis[a][2];
        if (t > v.axisLen2[a] || -t > v.axisLen2[a])
            return 0;
    }
    return 1;
}

/** The autopilot: the local human's pad from the input bot, as the device pad (SSX3_TRACK_AUTOPILOT=1). */
void Autopilot(cGame* game)
{
    if (!sRace.autopilotRead) {
        const char* e = getenv("SSX3_TRACK_AUTOPILOT");
        sRace.autopilot = e && !strcmp(e, "1");
        sRace.autopilotRead = 1;
        if (sRace.autopilot)
            HostLog("tracks", "SSX3_TRACK_AUTOPILOT: the input bot drives player 1 (a test switch)");
    }
    cInputPad* dev = SSXApp ? SSXApp->InputPads[0] : 0;
    if (!sRace.autopilot || !dev || !game->AI || !game->AI->Players[0])
        return;
    float v[24];
    if (!PcNetGlueBot(game, static_cast<cRider*>(game->AI->Players[0])->mAIIndex, v))
        return;
    for (int k = 0; k < 24 && k < dev->NumButtons; k++)
        dev->Buttons[k].Value = v[k];
}

} // namespace

/**
 * Hook tick_input (cGame::update, each AI tick before cAI::update; pc/hooks.cpp runs it first): the autopilot, then
 * the reset volumes for every rider.
 */
extern "C" void PcTracksTickInput(struct cGame* game)
{
    if (!game)
        return;
    PcTracksStatsTick(game);
    Autopilot(game);
    cAI* ai = game->AI;
    if (!sRace.count || !ai || !PcTracksActive())
        return;
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6; i++) {
        cRider* r = ai->Riders[i];
        if (!r || r->mFinishTime >= 0.0f || r->getMotionState() == kRiderResetting)
            continue;
        const float p[3] = {r->mPosition.x, r->mPosition.y, r->mPosition.z};
        for (int k = 0; k < sRace.count; k++) {
            if (!Inside(sRace.vol[k], p))
                continue;
            if (r->checkForReset(0, eAR_Scripted) && !PcRollbackResimulating()) {
                sRace.resets++;     // the log only: a re-simulated tick resets again, silently
                HostLog("tracks", "rider %d in reset volume %d at (%.0f, %.0f, %.0f): reset", r->mAIIndex, k, p[0],
                        p[1], p[2]);
            }
            break;
        }
    }
}
