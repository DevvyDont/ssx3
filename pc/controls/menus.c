// pc/controls/menus.c: round C2, the menus' layout and the held-across-switch idle (menus.h; docs/port/CONTROLS.md 3,
// 12). Host build only.
//
// Determinism: both filters depend only on the line, its side data, the context evaluated at this consume and their
// own state, and they run where every consume-time filter runs (before cInputPad, the replay's record and the online
// client's read; never in a re-simulated tick). An online race's pad is gameplay context throughout (the pause menu is
// a menu: the rider gets neutral input there anyway, pc/net/pause.cpp).
#include "menus.h"

#include "../classic.h"
#include "../../host/plat/hostlog.h"

#include <stdlib.h>
#include <string.h>

static PcMenuIdle sIdle[kPlatInputPlayers];
static int sTrace = -1;             // SSX3_CONTROLS_TRACE (state.cpp's switch): the idle's starts and ends logged

unsigned PcMenuIdleStep(PcMenuIdle* s, int context, float* values, int count)
{
    const int n = count < kPcMenuIdleValues ? count : kPcMenuIdleValues;
    unsigned zeroed = 0;
    int v;
    if (!s->started) {
        s->started = 1;
        s->context = context;
    } else if (context != s->context) {
        s->context = context;
        s->idle = 0;
        for (v = 0; v < n; v++)
            if (values[v] > 0.0f)
                s->idle |= 1u << v;
    }
    for (v = 0; v < n; v++) {
        if (!((s->idle >> v) & 1))
            continue;
        if (values[v] > 0.0f) {
            values[v] = 0.0f;
            zeroed |= 1u << v;
        } else {
            s->idle &= ~(1u << v);
        }
    }
    return zeroed;
}

void PcControlsMenus(PcPadLine* pl)
{
    const int n = pl->count < kPlatInputValues ? pl->count : kPlatInputValues;
    if (pl->context != kPlatContextMenu || !pl->side || PcClassic())
        return;
    memcpy(pl->values, pl->side->menu, n * sizeof *pl->values);
}

void PcControlsMenusIdle(PcPadLine* pl)
{
    PcMenuIdle* s;
    unsigned was;
    if (pl->pad < 0 || pl->pad >= kPlatInputPlayers || PcClassic())
        return;
    s = &sIdle[pl->pad];
    was = s->idle;
    PcMenuIdleStep(s, pl->context, pl->values, pl->count);
    if (sTrace < 0) {
        const char* e = getenv("SSX3_CONTROLS_TRACE");
        sTrace = e && *e && *e != '0';
    }
    if (sTrace && s->idle != was) {
        if (s->idle & ~was)
            HostLog("controls", "line %u p%d: into %s: buttons %04x held across the switch, idle until released",
                    pl->line, pl->pad + 1, pl->context == kPlatContextMenu ? "menu" : "gameplay", s->idle);
        else
            HostLog("controls", "line %u p%d: buttons %04x released (idle %04x)", pl->line, pl->pad + 1,
                    was & ~s->idle, s->idle);
    }
}
