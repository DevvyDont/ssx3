// pc/net/notice.cpp: the online race's "RECONNECTING..." (round N3E; notes/online/SESSION.md section 14) and the
// big text of round N3G's "WAITING FOR PLAYERS" (pc/net/prerace.cpp, section 16). Host build only; draws nothing
// offline.
//
// While the session recovers (a lost link's hold, a catch-up after a drop or a rejoin, a desync's reload) the picture
// stays on the last frame shown before it (pc/net/netgame.cpp drops the game's pictures: no fast-forward is seen),
// dimmed, with a red notice in the HUD's own big text: the mission texts' pop-out element (HUD element 0x3A, the one
// "MISSION SUCCESS" uses; T5C's lap texts use it too: pc/tracks/race.cpp), its font and position, in the red of the
// HUD's warnings. The text comes from the game's text system (cUILocaleInterface::getStringByHash), the PC's table
// (pc/text.cpp: kT_PCNetReconnecting, kT_PCNetReconnected), with the English text as the fallback. When play
// resumes, "RECONNECTED" pops out once (1.5 s, the element's 0.4 -> 1 scale, fading over its last 0.4), undimmed.
//
// Called by host/gfx's cUIStateStack::render2D after each state's onRender2D (uigroups.cpp), as pc/tracks' lap texts
// are: after the HUD's ("hud", cOVStateHUD1P), so its draws anchor as the HUD's. Presentation only.
#define SKIP_ASM 1
#define HOST 1
#include "fe/ovstatehud.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "render/graphicsman.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "util/locale.h"

int GetHashValue32(const char* name) __asm__("GetHashValue32__FPc");
extern "C" int PcNetReconnectNotice(float* age);                 // pc/net/netgame.cpp

extern cGraphicsMan* sNetGrMan __asm__("GrMan");
extern sDrawState sNetDefaultDrawState __asm__("sDrawState_s_defaultDrawState");
extern t4Matrix sNetIdentity __asm__("t4mat_Identity");
extern tHUDDef D_004768B0[];    // the HUD's element tables: one view, split screen (cOVStateHUD1P::onRender2D)
extern tHUDDef D_004773F0[];

namespace {

enum { kElem = 0x3A };              ///< the mission texts' pop-out (onRender2D's event state 0x3A)
const float kReconnectedSeconds = 1.5f;

/** The text of @p id from the game's text system, or @p fallback (ASCII) when it has none (pc_text off). */
const unsigned short* Text(cOVStateHUD1P* h, const char* id, const char* fallback, unsigned short* buf, int n)
{
    cUILocaleInterface* loc = h->mpEngine ? h->mpEngine->mpLocaleInterface : 0;
    const unsigned short* t = loc ? loc->getStringByHash((unsigned int)GetHashValue32(id)) : 0;
    if (t && t[0] && !(t[0] == ' ' && !t[1]))
        return t;
    int i = 0;
    for (; fallback[i] && i < n - 1; i++)
        buf[i] = (unsigned short)(unsigned char)fallback[i];
    buf[i] = 0;
    return buf;
}

/**
 * Draws @p text in the HUD's big text (element kElem: its font, place and layer) with @p colour and @p scale, the
 * picture first dimmed by @p dim (0: not). The draw state is set as onRender2D sets its own (its 640 x 480 view), as
 * pc/tracks' lap texts do.
 */
void BigText(cOVStateHUD1P* h, const unsigned short* text, tARGB colour, float scale, float dim, float dy = 0.0f)
{
    cGame* game = SSXApp ? SSXApp->Game : 0;
    if (!game || !game->ViewMan || !sNetGrMan || !h->mpHUDFont)
        return;
    tHUDDef* defs = game->ViewMan->m_uiNumView == 1 ? D_004768B0 : D_004773F0;
    cGraphicsMan* gm = sNetGrMan;
    sDrawState*& top = gm->m_pCurrentDrawState;
    top[1] = top[0];
    top++;
    gm->PushViewport();
    gm->PushView();
    *top = sNetDefaultDrawState;
    // onRender2D's draw state (its bit-field view of m_bitGroups[1]: 2 at bit 23, 0 at 20, 0x14 at 12, 5 at 2) and
    // the element's layer (m_bitGroups[2] bits 5-9, as its setDrawLayer)
    top->m_bitGroups[1] = (top->m_bitGroups[1] & ~(3u << 23 | 3u << 20 | 0xFFu << 12 | 0x1Fu << 2)) |
                          2u << 23 | 0x14u << 12 | 5u << 2;
    top->m_bitGroups[2] = (top->m_bitGroups[2] & ~0x3E0u) | (((unsigned int)defs[kElem].layer << 5) & 0x3E0u);
    t4Matrix view = sNetIdentity;
    view.row[3].y += dy;                // round OL1a: a line of the between-heats card, moved down by dy (640 x 480)
    gm->SetView1(view);
    gm->SetViewportWindow(0.0f, 0.0f, (float)gm->GetScreenWidth(), (float)gm->GetScreenHeight(), 1);
    gm->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 1, 0);
    if (dim > 0.0f) {
        float pos[2] = {-320.0f, -240.0f}, size[2] = {1280.0f, 960.0f}, one[2] = {1.0f, 1.0f};
        float argb[4] = {dim, 0.0f, 0.0f, 0.0f};                    // A, R, G, B: the picture dimmed
        h->renderQuad(pos, size, one, argb);
    }
    float scales[2] = {scale, scale};
    h->renderText2(h->mpHUDFont, defs, kElem, text, 0, scales, 0, &colour, 0, cOVStateHUD1P::kPivotFromDef,
                   cOVStateHUD1P::kPivotFromDef);
    top--;
    gm->PopViewport();
    gm->PopView();
}

} // namespace

/**
 * Round N3G (pc/net/prerace.cpp: "WAITING FOR PLAYERS" at the barrier, drawn over the frame): text @p id (the PC's
 * table; @p fallback when it has none) in the HUD's big text, in colour (@p r, @p g, @p b) at alpha @p a times the
 * element's. @p h is the HUD's state, visible or not (its font and its element table).
 */
extern "C" void PcNetDrawBigText(cOVStateHUD1P* h, const char* id, const char* fallback, float r, float g, float b,
                                 float a)
{
    if (!h)
        return;
    unsigned short buf[48];
    tARGB colour;
    cGame* game = SSXApp ? SSXApp->Game : 0;
    if (!game || !game->ViewMan)
        return;
    (game->ViewMan->m_uiNumView == 1 ? D_004768B0 : D_004773F0)[kElem].getColour(colour);
    colour.R = r;
    colour.G = g;
    colour.B = b;
    colour.A *= a;
    BigText(h, Text(h, id, fallback, buf, 48), colour, 1.0f, 0.0f);
}

/**
 * Round OL1a (pc/net/match.cpp: the between-heats card, drawn over the frozen picture): ASCII @p text in the HUD's big
 * text at @p scale, in colour (@p r, @p g, @p b) at alpha @p a times the element's, moved @p dy down (the 640 x 480
 * view), the picture first dimmed by @p dim (0: not).
 */
extern "C" void PcNetDrawCardText(cOVStateHUD1P* h, const char* text, float r, float g, float b, float a, float scale,
                                  float dy, float dim)
{
    if (!h || !text)
        return;
    unsigned short buf[64];
    int i = 0;
    for (; text[i] && i < 63; i++)
        buf[i] = (unsigned short)(unsigned char)text[i];
    buf[i] = 0;
    tARGB colour;
    cGame* game = SSXApp ? SSXApp->Game : 0;
    if (!game || !game->ViewMan)
        return;
    (game->ViewMan->m_uiNumView == 1 ? D_004768B0 : D_004773F0)[kElem].getColour(colour);
    colour.R = r;
    colour.G = g;
    colour.B = b;
    colour.A *= a;
    BigText(h, buf, colour, scale, dim, dy);
}

/**
 * After the HUD's onRender2D: the notice of an online race's recovery (PcNetReconnectNotice: 1 "RECONNECTING..."
 * over the dimmed picture, 2 "RECONNECTED" popping out once).
 * @param state the state just drawn
 */
extern "C" void PcNetHudRender(struct cUIState* state)
{
    static int hud;
    float age = 0.0f;
    int kind = PcNetReconnectNotice(&age);
    if (!kind || !state)
        return;
    if (!hud)
        hud = GetHashValue32("hud");
    cGame* game = SSXApp ? SSXApp->Game : 0;
    if (state->mHashName != hud || !game || !game->ViewMan || !sNetGrMan)
        return;
    cOVStateHUD1P* h = (cOVStateHUD1P*)state;
    if (!h->mpHUDFont)
        return;
    tHUDDef* defs = game->ViewMan->m_uiNumView == 1 ? D_004768B0 : D_004773F0;
    unsigned short buf[32];
    tARGB colour;
    defs[kElem].getColour(colour);
    colour.R = 1.0f;                // the HUD's warning red
    colour.G = 0.16f;
    colour.B = 0.12f;
    float scale = 1.0f, dim = 0.0f;
    const unsigned short* text;
    if (kind == 1) {
        dim = 0.55f;
        text = Text(h, "kT_PCNetReconnecting", "RECONNECTING...", buf, 32);
        float u = age - (float)(int)age;                            // a slow pulse while it is drawn
        colour.A *= 0.8f + 0.2f * (u < 0.5f ? u * 2.0f : 2.0f - u * 2.0f);
    } else {
        float u = age / kReconnectedSeconds;
        if (u >= 1.0f)
            u = 1.0f;
        scale = u * 0.6f + 0.4f;
        if (u > 0.6f)
            colour.A *= 1.0f - (u - 0.6f) * 2.5f;
        text = Text(h, "kT_PCNetReconnected", "RECONNECTED", buf, 32);
    }
    BigText(h, text, colour, scale, dim);
}
