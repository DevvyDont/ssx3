// Host platform layer: plat/gfx, FrustumIntersector's lists on the host (round GB1; docs/port/RENDERER3D.md "GB1
// results", docs/port/LIMITS.md). Never compiled by the PS2 build.
//
// FrustumIntersector (src/main/ssxapp.cpp, include/main/gamerender.h) gathers one view's visible world into fixed
// arrays: on the PS2 cells 512 inside / 512 crossing, instances 2048 / 1024, patches 2048 / 512, fog volumes 128 / 64,
// light halos 256 / 128; on the host 4 times those (gamerender.h). Retail appends with no capacity check. Here:
//  - GfxFrustumListFull: the bound. Every append asks FrustumListRoom first (gamerender.h); a full list files nothing
//    more for that view, and the first time per list is logged.
//  - GfxFrustumListsDone: the test switch SSX3_FRUSTUM_STATS=1 (off by default) logs each list's peak demand (the
//    entries filed plus those a full list turned away) whenever one rises; and the rollback records the view's lit
//    instances (round RX, pc/net/rollback.cpp PcRollbackFrustumDone).
#ifndef SKIP_ASM
#define SKIP_ASM 1
#endif
#ifndef HOST
#define HOST 1
#endif
#include <stdio.h>
#include <string.h>

#include "gfxdraw.h"
#include "../plat/hostlog.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "main/gamerender.h"
#pragma clang diagnostic pop

// round RX: a first run's view walked: its lit instances, for its re-simulations' skipped walks (pc/net/rollback.cpp)
extern "C" void PcRollbackFrustumDone(const FrustumIntersector* fi);

namespace {

const char* const kListNames[kFrustumListCount] = {
    "cellsinside", "cellscrossing", "instancesinside", "instancescrossing", "patchesinside",
    "patchescrossing", "fogvolumesinside", "fogvolumescrossing", "lighthalosinside", "lighthaloscrossing"};

int sDropped[kFrustumListCount];    ///< this view's objects a full list turned away
int sLogged[kFrustumListCount];     ///< the full list was logged
int sStats = -1;                    ///< SSX3_FRUSTUM_STATS: -1 unread, 0 off, 1 on
int sPeak[kFrustumListCount];       ///< the stats' peak demand per list
int sViews;                         ///< the stats' views queried
int sLastLog = -1000000;            ///< the stats' view count at its last line
int sPending;                       ///< a peak rose since the last line

/** The stats' minimum views between two lines (a rising peak is logged at most this often). */
const int kLogEvery = 120;

/** The lists' entry counts and capacities in FrustumListId order. */
void ListCounts(const FrustumIntersector* fi, int count[kFrustumListCount], int capacity[kFrustumListCount])
{
    count[kFrustumCellsInside] = fi->numcellsinside;
    capacity[kFrustumCellsInside] = FRUSTUM_CAPACITY(fi->cellsinside);
    count[kFrustumCellsCrossing] = fi->numcellscrossing;
    capacity[kFrustumCellsCrossing] = FRUSTUM_CAPACITY(fi->cellscrossing);
    count[kFrustumInstancesInside] = fi->numinstancesinside;
    capacity[kFrustumInstancesInside] = FRUSTUM_CAPACITY(fi->instancesinside);
    count[kFrustumInstancesCrossing] = fi->numinstancescrossing;
    capacity[kFrustumInstancesCrossing] = FRUSTUM_CAPACITY(fi->instancescrossing);
    count[kFrustumPatchesInside] = fi->numpatchesinside;
    capacity[kFrustumPatchesInside] = FRUSTUM_CAPACITY(fi->patchesinside);
    count[kFrustumPatchesCrossing] = fi->numpatchescrossing;
    capacity[kFrustumPatchesCrossing] = FRUSTUM_CAPACITY(fi->patchescrossing);
    count[kFrustumFogVolumesInside] = fi->numfogvolumesinside;
    capacity[kFrustumFogVolumesInside] = FRUSTUM_CAPACITY(fi->fogvolumesinside);
    count[kFrustumFogVolumesCrossing] = fi->numfogvolumescrossing;
    capacity[kFrustumFogVolumesCrossing] = FRUSTUM_CAPACITY(fi->fogvolumescrossing);
    count[kFrustumLightHalosInside] = fi->numlighthalosinside;
    capacity[kFrustumLightHalosInside] = FRUSTUM_CAPACITY(fi->lighthalosinside);
    count[kFrustumLightHalosCrossing] = fi->numlighthaloscrossing;
    capacity[kFrustumLightHalosCrossing] = FRUSTUM_CAPACITY(fi->lighthaloscrossing);
}

} // namespace

/**
 * A full list (FrustumListRoom, gamerender.h): counts the object turned away and logs the list the first time.
 * @param list  the FrustumListId
 * @param capacity  its capacity
 * @return 0 (no room)
 */
extern "C" int GfxFrustumListFull(int list, int capacity)
{
    if (list < 0 || list >= kFrustumListCount)
        return 0;
    sDropped[list]++;
    if (!sLogged[list]) {
        sLogged[list] = 1;
        HostLog("frustum", "%s is full (%d entries): the view's further objects for it are not drawn (round GB1, "
                "include/main/gamerender.h); logged once", kListNames[list], capacity);
    }
    return 0;
}

/**
 * The end of one view's query (FrustumIntersector's constructor): under SSX3_FRUSTUM_STATS=1 the lists' peak demand,
 * logged as "[frustum] peaks after N views: name demand/capacity ..." when one rose (at most every kLogEvery views).
 * @param fi  the finished query
 */
extern "C" void GfxFrustumListsDone(const FrustumIntersector* fi)
{
    if (sStats < 0) {
        const char* v = GfxGetEnv("SSX3_FRUSTUM_STATS");
        sStats = v && strcmp(v, "0") != 0;
    }
    if (sStats) {
        int count[kFrustumListCount], capacity[kFrustumListCount];
        ListCounts(fi, count, capacity);
        sViews++;
        for (int i = 0; i < kFrustumListCount; i++) {
            int demand = count[i] + sDropped[i];
            if (demand > sPeak[i])
                sPeak[i] = demand, sPending = 1;
        }
        if (sPending && sViews - sLastLog >= kLogEvery) {
            char line[512];
            int n = 0;
            for (int i = 0; i < kFrustumListCount && n < (int)sizeof line - 40; i++)
                n += snprintf(line + n, sizeof line - n, " %s %d/%d", kListNames[i], sPeak[i], capacity[i]);
            HostLog("frustum", "peaks after %d views:%s", sViews, line);
            sLastLog = sViews;
            sPending = 0;
        }
    }
    memset(sDropped, 0, sizeof sDropped);
    PcRollbackFrustumDone(fi);
}
