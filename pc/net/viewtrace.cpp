// pc/net/viewtrace.cpp: round SR's test trace of what the pictures show of the riders (tools/online/view_test.py;
// notes/online/PLAYTEST.md section 43). Host build only; off unless SSX3_VIEW_TRACE names a file.
//
// The pacer (host/gfx/framepace.cpp ViewTracePicture) writes one line per picture: the characters' view and each
// character's mean screen and world position, as the back end draws them (native, or between two ticks at fps other
// than native). This file adds each tick's line at its frame end (GfxPaceSetTraceTag): the race tick, the rider the
// camera watches and every rider's simulated position with its drawn offset (pc/net/smooth's), so the test knows which
// character is which rider and which race tick each picture shows. Presentation only: nothing here writes game state.
#include <stdio.h>

#define SKIP_ASM 1
#define HOST 1
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "main/game.h"
#include "main/ssxapp.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's (as race.cpp)

#include "../../host/gfx/framepace.h"
#include "race.h"
#include "rollback.h"
#include "smooth.h"
#include "spectate.h"

namespace {

/**
 * The tick's line: `R tick W watched L local` and per rider `r i x y z dx dy dz` (mPosition, then the drawn offset
 * PcSmoothDrawnOffset: where it is drawn minus where it is simulated). @return its length (0: no race on screen)
 */
int Tag(char* buf, int size)
{
    cGame* g = SSXApp ? SSXApp->Game : 0;
    cAI* ai = g ? g->AI : 0;
    if (!ai || !PcRaceActive() || PcRaceTick() < 0 || PcRollbackResimulating())
        return 0;
    int n = snprintf(buf, size, "R %d W %d L %d", PcRaceTick(), PcNetSpectateWatched(), PcRaceLocalSlot());
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6 && n < size; i++) {
        cRider* r = ai->Riders[i];
        if (!r)
            continue;
        float d[3];
        PcSmoothDrawnOffset(i, d);
        n += snprintf(buf + n, size - n, " r %d %.2f %.2f %.2f %.2f %.2f %.2f", i, r->mPosition.x, r->mPosition.y,
                      r->mPosition.z, d[0], d[1], d[2]);
    }
    return n < size ? n : 0;
}

}  // namespace

/** Round SR: installs the tick's line when SSX3_VIEW_TRACE is set (pc/net/spectate.cpp, at its tests' reading). */
extern "C" void PcViewTraceInit(void)
{
    const char* e = getenv("SSX3_VIEW_TRACE");
    if (e && *e)
        GfxPaceSetTraceTag(Tag);
}
