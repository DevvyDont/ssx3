// pc/net/notice.cpp: the online race's "RECONNECTING..." (round N3E; docs/online/SESSION.md section 14) and the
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
#include "render/font.h"
#include "render/graphicsman.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "util/locale.h"

int GetHashValue32(const char* name) __asm__("GetHashValue32__FPc");
extern "C" int PcNetReconnectNotice(float* age);                 // pc/net/netgame.cpp
extern "C" int PcNetOwnLinkLost(void);
extern "C" int PcCtmCoopConnection(void);                      // pc/ctm/coophud.cpp: a co-op career's card says it

extern cGraphicsMan* sNetGrMan __asm__("GrMan");
extern sDrawState sNetDefaultDrawState __asm__("sDrawState_s_defaultDrawState");
extern t4Matrix sNetIdentity __asm__("t4mat_Identity");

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
void BigText(cOVStateHUD1P* h, const unsigned short* text, tARGB colour, float scale, float dim)
{
    cGame* game = SSXApp ? SSXApp->Game : 0;
    if (!game || !game->ViewMan || !sNetGrMan || !h->mpHUDFont)
        return;
    const tHUDDef* defs = game->ViewMan->m_uiNumView == 1 ? gHUD1P : gHUD2P;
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
    gm->SetView1(sNetIdentity);
    gm->SetViewportWindow(0.0f, 0.0f, (float)gm->GetScreenWidth(), (float)gm->GetScreenHeight(), 1);
    gm->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 1, 0);
    if (dim > 0.0f) {
        const t2Vector pos(-320.0f, -240.0f), size(1280.0f, 960.0f), one(1.0f, 1.0f);
        const tARGB argb(dim, 0.0f, 0.0f, 0.0f);                    // the picture dimmed
        h->renderQuad(pos, size, one, argb);
    }
    const t2Vector scales(scale, scale);
    h->renderText(h->mpHUDFont, defs, kElem, text, 0, &scales, 0, &colour, 0, cOVStateHUD1P::kPivotFromDef,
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
    (game->ViewMan->m_uiNumView == 1 ? gHUD1P : gHUD2P)[kElem].getColour(colour);
    colour.R = r;
    colour.G = g;
    colour.B = b;
    colour.A *= a;
    BigText(h, Text(h, id, fallback, buf, 48), colour, 1.0f, 0.0f);
}

/**
 * Round HB (fork issue #82, pc/net/dropin.cpp): the start's countdown digit over a frame whose HUD is hidden (the
 * helicopter's drop: a NIS plays), as the HUD draws it in the gate's countdown (cOVStateHUD1P::onRender2D: its
 * countdown element for the second, cOVStateHUD1P::mpCountdownElements[n] at element 8 + n, grown from 0.4 to 1.0 and
 * faded in and out within the second). @p ticksLeft: the countdown's ticks left, 1-180.
 */
extern "C" void PcNetDrawCountdown(cOVStateHUD1P* h, int ticksLeft)
{
    cGame* game = SSXApp ? SSXApp->Game : 0;
    if (!h || !game || !game->ViewMan || !sNetGrMan || ticksLeft <= 0)
        return;
    int num = ticksLeft / 60;
    const int tick = ticksLeft % 60;
    if (tick)
        num++;
    cTextureElement* elem = num >= 1 && num <= 3 ? h->mpCountdownElements[num] : 0;
    if (!elem)
        return;
    const tHUDDef* defs = game->ViewMan->m_uiNumView == 1 ? gHUD1P : gHUD2P;
    const tHUDDef& def = defs[8 + num];
    const float pct = (float)tick * (1.0f / 60.0f);
    float alpha = 1.0f;
    if (pct < 0.1f)
        alpha = pct * 10.0f;
    else if (pct > 0.6f)
        alpha = 1.0f - (pct - 0.6f) * 1.6666666f;
    t2Vector start, size, scale, pos;
    def.getPos(start);
    def.getSize(size, elem);
    def.getScale(scale);
    const float grow = pct * 0.6f + 0.4f;
    size.x *= grow;
    size.y *= grow;
    cGraphicsMan* gm = sNetGrMan;
    sDrawState*& top = gm->m_pCurrentDrawState;
    top[1] = top[0];
    top++;
    gm->PushViewport();
    gm->PushView();
    *top = sNetDefaultDrawState;
    top->m_bitGroups[1] = (top->m_bitGroups[1] & ~(3u << 23 | 3u << 20 | 0xFFu << 12 | 0x1Fu << 2)) |
                          2u << 23 | 0x14u << 12 | 5u << 2;    // onRender2D's draw state, as BigText
    top->m_bitGroups[2] = (top->m_bitGroups[2] & ~0x3E0u) | (((unsigned int)def.layer << 5) & 0x3E0u);
    gm->SetView1(sNetIdentity);
    gm->SetViewportWindow(0.0f, 0.0f, (float)gm->GetScreenWidth(), (float)gm->GetScreenHeight(), 1);
    gm->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 1, 0);
    h->calcElemPos(pos, start, size, scale, def.pivotX, def.pivotY, 0);
    tARGB colour;
    def.getColour(colour);
    colour.A = alpha;
    h->renderBitmap(elem, pos, size, scale, colour);
    top--;
    gm->PopViewport();
    gm->PopView();
}

// ---- round HT1: the between-heats card's drawing (pc/net/match.cpp) ---------------------------------------------

namespace {

enum {
    kSkipElem = 77,                 ///< the NIS skip prompt's element (the FE font: renderNISSkipMessage)
    kTimeElem = 0x1A                ///< the race time's element: the HUD font's stroke proportion (spectate.cpp)
};

} // namespace

/**
 * Round HT1: begins the between-heats card's 2D pass: the draw state onRender2D sets (its 640 x 480 view), as BigText.
 * @return 1 when the card may be drawn (the HUD's fonts are loaded), 0 otherwise (nothing pushed)
 */
extern "C" int PcNetCardBegin(cOVStateHUD1P* h)
{
    cGame* game = SSXApp ? SSXApp->Game : 0;
    if (!h || !h->mpHUDFont || !h->mpFEFont || !game || !game->ViewMan || !sNetGrMan)
        return 0;
    cGraphicsMan* gm = sNetGrMan;
    sDrawState*& top = gm->m_pCurrentDrawState;
    top[1] = top[0];
    top++;
    gm->PushViewport();
    gm->PushView();
    *top = sNetDefaultDrawState;
    top->m_bitGroups[1] = (top->m_bitGroups[1] & ~(3u << 23 | 3u << 20 | 0xFFu << 12 | 0x1Fu << 2)) |
                          2u << 23 | 0x14u << 12 | 5u << 2;
    gm->SetView1(sNetIdentity);
    gm->SetViewportWindow(0.0f, 0.0f, (float)gm->GetScreenWidth(), (float)gm->GetScreenHeight(), 1);
    gm->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 1, 0);
    return 1;
}

/** Round HT1: ends the card's 2D pass (after PcNetCardBegin returned 1). */
extern "C" void PcNetCardEnd(void)
{
    cGraphicsMan* gm = sNetGrMan;
    gm->m_pCurrentDrawState--;
    gm->PopViewport();
    gm->PopView();
}

/**
 * Round HT1: a filled box of the card at (@p x, @p y) (its top left, the 640 x 480 view), @p w x @p ht, colour @p argb
 * (alpha, red, green, blue), in the pop-out text's layer: drawn before the card's texts, under them. A box across the
 * whole view is a screen-wide fill: the native 2D layout spreads it over the whole picture (host/gfx/overlay.cpp).
 */
extern "C" void PcNetCardQuad(cOVStateHUD1P* h, float x, float y, float w, float ht, const float argb[4])
{
    sDrawState* top = sNetGrMan->m_pCurrentDrawState;
    top->m_bitGroups[2] = (top->m_bitGroups[2] & ~0x3E0u) | (((unsigned int)gHUD1P[kElem].layer << 5) & 0x3E0u);
    const t2Vector pos(x, y), size(w, ht), one(1.0f, 1.0f);
    const tARGB c(argb[0], argb[1], argb[2], argb[3]);
    h->renderQuad(pos, size, one, c);
}

/**
 * Round HS: a screen-wide fill of colour @p argb under every 2D draw: the game's own fades' layer (8, cTransitionMan's:
 * above the 3D, below the HUD and the UI, whatever the draw order), so the heat standings stay over it. Between
 * PcNetCardBegin and PcNetCardEnd.
 */
extern "C" void PcNetCardUnderFill(cOVStateHUD1P* h, const float argb[4])
{
    sDrawState* top = sNetGrMan->m_pCurrentDrawState;
    top->m_bitGroups[2] = (top->m_bitGroups[2] & ~0x3E0u) | (8u << 5);
    const t2Vector pos(0.0f, -16.0f), size(640.0f, 512.0f), one(1.0f, 1.0f);
    const tARGB c(argb[0], argb[1], argb[2], argb[3]);
    h->renderQuad(pos, size, one, c);
}

/**
 * Round HT1: a text of the card. @p fe 0: the HUD's big stroked text (the pop-out element 0x3A: KNOCKOUT, TIMES UP),
 * its size times @p scale; 1: the front end's font at the skip prompt's size (element 77) times @p scale. Placed at
 * (@p x, @p y) of the 640 x 480 view, @p align -1 its left edge there, 0 its middle, 1 its right edge; vertically
 * centred. Colour @p argb (alpha, red, green, blue). The stroke (the font's drop shadow, in layout units) is kept in
 * the race time's proportion at every size, as the nametags' (pc/net/spectate.cpp Text).
 */
extern "C" void PcNetCardText(cOVStateHUD1P* h, int fe, const char* text, float x, float y, int align, float scale,
                              const float argb[4])
{
    if (!text || !text[0])
        return;
    tHUDDef def = gHUD1P[fe ? kSkipElem : kElem];
    def.px = (short)x;
    def.py = (short)y;
    def.pivotX = (char)(align < 0 ? -1 : align > 0 ? 1 : 0);
    def.pivotY = 0;
    unsigned short w[64];
    int i = 0;
    for (; text[i] && i < 63; i++)
        w[i] = (unsigned short)(unsigned char)text[i];
    w[i] = 0;
    tARGB colour;
    def.getColour(colour);
    colour.A = argb[0];
    colour.R = argb[1];
    colour.G = argb[2];
    colour.B = argb[3];
    cFont* font = fe ? h->mpFEFont : h->mpHUDFont;
    t2Vector size, time;
    def.getScale(size);
    gHUD1P[kTimeElem].getScale(time);
    const t2Vector was = font->ShadowOffset;
    font->ShadowOffset.x = fe ? 2.0f * scale : was.x * (time.x > 0.0f ? size.x * scale / time.x : scale);
    font->ShadowOffset.y = fe ? 2.0f * scale : was.y * (time.y > 0.0f ? size.y * scale / time.y : scale);
    const t2Vector sc(scale, scale);
    h->renderText(font, &def, 0, w, 0, &sc, 0, &colour, 0, cOVStateHUD1P::kPivotFromDef,
                  cOVStateHUD1P::kPivotFromDef);
    font->ShadowOffset = was;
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
    const tHUDDef* defs = game->ViewMan->m_uiNumView == 1 ? gHUD1P : gHUD2P;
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
        text = PcNetOwnLinkLost() ? Text(h, "kT_PCNetYourConnection", "YOUR CONNECTION", buf, 32)   // round CTMDROP1
                                  : Text(h, "kT_PCNetReconnecting", "RECONNECTING...", buf, 32);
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
    if (PcCtmCoopConnection()) {                // round DUOUI: there the card says it: the picture dimmed only
        if (dim <= 0.0f)
            return;
        buf[0] = 0;
        text = buf;
    }
    BigText(h, text, colour, scale, dim);
}
