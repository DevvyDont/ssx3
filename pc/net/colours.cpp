// pc/net/colours.cpp: the online players' colours (round N3H; docs/online/RACE.md section 13). Host build only.
//
// Slots P1-P6 have fixed colours, the same on every machine. P2 keeps the game's own colour of another human: the
// green fill of the course-progress widget's human icon (cHUDRadar's icon 3, a texture: (80, 224, 16) as drawn).
// The game has no colour per player (its split screen draws the other human green on both halves) and its viewer
// icon is red, so no slot is red. The rest are picked apart in hue and lightness (blue, orange, pink, yellow, cyan
// beside the green: the Okabe-Ito set's hues, brightened to read on snow and at night) and are drawn stroked or
// outlined in black, so a colour-blind player still tells them by lightness and by the name beside them.
//
// The course-progress widget (cHUDRadar::renderTracker, src/fe/hudradar.cpp; hook net_radar) in a descriptor
// race: another human's icon is the computers' (black fill, white outline) with its fill painted in the player's
// colour, its arrow (a rider above or below the strip) the white arrow tinted in the player's colour. The viewer's
// icon (red) and the computers' (black and white) stay the game's. Presentation only: the draws, nothing else.
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "render/2drender.h"
#include "render/graphicsman.h"

#include "../../host/plat/hostlog.h"
#include "colours.h"
#include "race.h"
#include "teams.h"
#include "viewer.h"

extern cGraphicsMan* sColGrMan __asm__("GrMan");

namespace {

/** P1 .. P6 (0..255 RGB). */
const unsigned char kSlotColour[kPcRaceSlots][3] = {
    {70, 160, 255},     // P1 blue
    {80, 224, 16},      // P2 the game's green (the human icon's fill)
    {255, 150, 0},      // P3 orange
    {235, 110, 200},    // P4 pink
    {245, 230, 60},     // P5 yellow
    {0, 215, 215},      // P6 cyan
};

/**
 * The fill of the computers' icon (cHUDRadar icon 2, a chevron: black fill, white outline) as fractions of its quad
 * (x from the left, y from the top), measured on frames: the apex, the bottom left corner, the notch, the bottom
 * right corner. A triangle strip (left half, right half); inset a little, so the white outline stays whole.
 */
const float kFill[4][2] = {{0.16f, 0.84f}, {0.5f, 0.68f}, {0.5f, 0.16f}, {0.84f, 0.84f}};

/** The slot of rider @p rider (cAI::Riders index) when it is a human of a descriptor race, else -1. */
int HumanSlot(int rider)
{
    cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    if (!ai || rider < 0 || rider >= kPcRaceSlots || !ai->Riders[rider] || !PcRaceActive())
        return -1;
    for (int k = 0; k < kPcRaceSlots; k++) {
        cRider* p = ai->Players[k];             // the cRider base
        if (p && p == ai->Riders[rider])
            return k;
    }
    return -1;
}

} // namespace

extern "C" void PcNetSlotColour(int slot, unsigned char rgb[3])
{
    static const unsigned char kWhite[3] = {255, 255, 255};
    memcpy(rgb, slot >= 0 && slot < kPcRaceSlots ? kSlotColour[slot] : kWhite, 3);
}

/**
 * net_radar (cHUDRadar::renderTracker): another human's marks in its player's colour in a descriptor race.
 * @param phase  0: rider @p rider's arrow (above or below the strip) was just drawn from @p verts with the draw state
 *               as it is: a human's is drawn again over it, tinted; 1: the icon of rider @p rider is chosen (*icon: 1
 *               the viewer, 2 a computer, 3 a human): a human's becomes the computer's; 2: that icon was just drawn
 *               from @p verts: a human's fill is painted over it (untextured)
 * @param rider  the rider (cAI::Riders index)
 * @param viewer the rider the widget follows
 * @param icon   phase 1: the icon (may be changed); else null
 * @param verts  phases 0 and 2: the quad as drawn (4 vertices: top left, top right, bottom left, bottom right)
 */
extern "C" void PcHook_net_radar(int phase, int rider, int viewer, int* icon, struct tBxVertex* verts)
{
    if (rider == viewer)
        return;
    int slot = HumanSlot(rider);
    const int team = PcTeamOf(rider);           // round DUOUI: where the event has teams, by team (computers too)
    if ((slot < 0 && team < 0) || !sColGrMan)
        return;
    if (phase == 1) {
        if (icon && *icon == 3)
            *icon = 2;
        return;
    }
    if (!verts)
        return;
    unsigned char c[3];
    if (team >= 0)
        PcTeamsColour(team, PcNetViewRider(), c);
    else
        PcNetSlotColour(slot, c);
    // round COSCREEN: one's own partner's marks over the others' (they lay under a computer's at the same place)
    const bool partner = team >= 0 && team == PcTeamOf(viewer);
    unsigned int& layer = sColGrMan->m_pCurrentDrawState->m_bitGroups[2];
    const unsigned int was2 = layer;
    if (partner)
        layer = (layer & ~0x3E0u) | (phase == 0 ? 12u : 15u) << 5;
    struct Back {
        unsigned int &at, was;
        ~Back() { at = was; }
    } back = {layer, was2};
    tBxVertex q[4];
    memcpy(q, verts, sizeof q);
    if (phase == 0) {                           // the white arrow times the colour (0x80: the texture's own)
        for (int i = 0; i < 4; i++)
            q[i].r = c[0] * 128u / 255u, q[i].g = c[1] * 128u / 255u, q[i].b = c[2] * 128u / 255u;
        sColGrMan->RenderTriStrip(4, q, 0);
        return;
    }
    if (phase != 2)
        return;
    if (partner)                                // (the picture again, above the computers' layer)
        sColGrMan->RenderTriStrip(4, verts, 0);
    static int sLogged;
    if (!sLogged++)
        HostLog("net", "radar: a human's icon at (%.1f, %.1f) .. (%.1f, %.1f), painted P%d", verts[0].p.x,
                verts[0].p.y, verts[3].p.x, verts[3].p.y, slot + 1);
    const float x0 = verts[0].p.x, y0 = verts[0].p.y, w = verts[3].p.x - x0, h = verts[3].p.y - y0;
    // An icon at the strip's end is cut (its height and uvs shortened, renderTracker): the fill's shape is the whole
    // icon's, so a cut one keeps the computers' black (the whole icon's shape: the tallest seen, width for width).
    static float sShape;
    if (w <= 0.0f || h <= 0.0f)
        return;
    if (h / w > sShape)
        sShape = h / w;
    if (h / w < sShape * 0.97f)
        return;
    for (int i = 0; i < 4; i++) {
        q[i].p.x = x0 + w * kFill[i][0];
        q[i].p.y = y0 + h * kFill[i][1];
        q[i].r = c[0], q[i].g = c[1], q[i].b = c[2];        // untextured: 0..255
        q[i].u = q[i].v = 0.0f;
    }
    short* tex = sColGrMan->m_pCurrentDrawState->m_textureState.m_texid;
    short was = *tex;
    *tex = -1;
    sColGrMan->RenderTriStrip(4, q, 0);
    *tex = was;
}
