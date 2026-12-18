// pc/net/frprompt.cpp: online Free Ride's finish-zone prompt (round FZ, fork issue #80; docs/online/MODES_ONLINE.md
// section 25). Host build only; draws nothing outside a descriptor free ride with finish zones on.
//
// With finish zones on, a rider who crosses a finish line is offered a reset to its start (pc/net/freeride.cpp: it
// rides on until its player presses the game's reset button). While the local rider is offered it, the HUD shows
// "Press <reset> to reset" as the game shows a button in a race: its text-and-picture line, in the NIS skip prompt's
// font, size, colour, layer and stroke (cOVStateHUD1P::renderNISSkipMessage, "Press @skip to skip": element 77, the FE
// font with ShadowOffset (2, 2)), as the spectate prompt's buttons (pc/net/spectate.cpp Buttons). <reset> is the
// button page's Select picture ("btsl", the grey bar). The line's pictures (gTextPictDB) have no Select: the line is
// laid out with the L1 tile ("@l1", the same 28 x 16 size), and that segment's picture is then the l1 record with the
// Select element's texture coordinates. The host redraws a button page picture as the device in use shows it
// (host/gfx/prompts.cpp: the strip's coordinates name the slot; docs/port/INPUT.md "Button prompts"): the DualShock's
// Select, an Xbox pad's View, a PS4's Share, a PS5's Create, a Switch's Minus, or the key bound to Select (Tab by
// default).
//
// Called after the HUD state's onRender2D (host/gfx/uigroups.cpp), as the spectate prompt, at that prompt's place (a
// free ride has no spectating: the game's finish never comes). Presentation only: it reads the simulation's offer for
// the local rider (PcNetFreeRideResetOffered), nothing else.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "fe/ovstatehud.h"
#include "fe/textpictline.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "render/font.h"
#include "render/graphicsman.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "ui/uitexturebank.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "freeride.h"
#include "race.h"

int GetHashValue32(const char* name) __asm__("GetHashValue32__FPc");
extern "C" void makeTextPictLineAscii(tTextPictLine* self, char* str, cFont* font, const t2Vector& scale);
extern "C" void drawTextPictLine(tTextPictLine* self, float* pos, float* scale, tARGB* color, int alignX, int alignY);
extern "C" int PcNetCardBegin(cOVStateHUD1P* h);    // pc/net/notice.cpp: the HUD's 2D pass (its 640 x 480 view)
extern "C" void PcNetCardEnd(void);
extern "C" int cRenderToggles_m_DisableHUD;          // the debug menu's HUD toggle (thumbnail shots, the free camera)
extern tHUDPictureDB gTextPictDB[];                  // the line pictures (cOVStateHUD1P::onCreateScreen fills them)
extern tHUDDef D_004768B0[];                         // the HUD's element table, one view (cOVStateHUD1P::onRender2D)
extern t2Vector sFrSkipScale __asm__("D_004A4F58");  // the skip prompt's line scale (cOVStateHUD1P::onCreateScreen)
extern cGraphicsMan* sFrGrMan __asm__("GrMan");

namespace {

enum { kSkipElem = 77 };        ///< the NIS skip prompt's element ("Press @skip to skip": renderNISSkipMessage)

/// the line's middle in the HUD's 640 x 480 layout: the spectate prompt's buttons' (pc/net/spectate.cpp kButtonsY,
/// round SU: clear of the trick's name and the recover meter's help line)
const float kPromptX = 320.0f, kPromptY = 384.0f;

/// The button page's Select element (host/gfx/prompts.cpp kSlotRect: page texels of the 256 x 256 page)
const float kSelectRect[4] = {103.5f, 128.5f, 121.5f, 138.5f};

/**
 * The Select picture: the line's l1 record (the button page's texture, the L1 tile's size) with the Select element's
 * texture coordinates (the HUD's texture bank's "btsl", as onCreateScreen reads the line's own; else its rectangle on
 * the page). @return 0 when the HUD has no l1 record yet
 */
tHUDPictureDB* SelectPicture(cOVStateHUD1P* h)
{
    static tHUDPictureDB pict;
    static int logged;
    const unsigned int l1 = (unsigned int)GetHashValue32("l1");
    const tHUDPictureDB* src = 0;
    for (const tHUDPictureDB* p = gTextPictDB; p->ident; p++)
        if (p->ident == l1)
            src = p;
    if (!src || src->texID < 0)
        return 0;
    pict = *src;
    const cTextureElement* e = h->mpEngine ? h->mpEngine->mTextureBank.getElementByHashname(GetHashValue32("btsl")) : 0;
    if (e && e->mSourceShape == src->texID) {
        pict.uv0[0] = e->mLeft, pict.uv0[1] = e->mTop;
        pict.uv1[0] = e->mRight, pict.uv1[1] = e->mBottom;
    } else {
        pict.uv0[0] = kSelectRect[0] / 256.0f, pict.uv0[1] = kSelectRect[1] / 256.0f;
        pict.uv1[0] = kSelectRect[2] / 256.0f, pict.uv1[1] = kSelectRect[3] / 256.0f;
    }
    if (!logged) {
        logged = 1;
        HostLog("freeroam", "the finish zone's prompt: Select from %s (%.4f, %.4f)-(%.4f, %.4f); l1's (%.4f, %.4f)-"
                "(%.4f, %.4f), %.0f x %.0f", e && e->mSourceShape == src->texID ? "the HUD's btsl" : "the page's rect",
                pict.uv0[0], pict.uv0[1], pict.uv1[0], pict.uv1[1], src->uv0[0], src->uv0[1], src->uv1[0],
                src->uv1[1], src->size[0], src->size[1]);
    }
    return &pict;
}

} // namespace

/**
 * After a UI state's onRender2D (host/gfx/uigroups.cpp): over the HUD, the finish zone's "Press <reset> to reset" while
 * the local rider is offered the reset.
 * @param state the state just drawn
 */
extern "C" void PcNetFreeRidePromptRender(struct cUIState* state)
{
    static int hud;
    const int slot = PcRaceOwnSlot();      // round SV1: a spectator's presented slot is not offered anything
    if (!state || slot < 0 || cRenderToggles_m_DisableHUD || !PcNetFreeRideResetOffered(slot))
        return;
    if (!hud)
        hud = GetHashValue32("hud");
    cGame* game = SSXApp ? SSXApp->Game : 0;
    if (state->mHashName != hud || !game || !game->ViewMan || game->ViewMan->m_uiNumView != 1 || !sFrGrMan)
        return;
    cOVStateHUD1P* h = (cOVStateHUD1P*)state;
    tHUDPictureDB* select = SelectPicture(h);
    if (!select || !PcNetCardBegin(h))
        return;
    cFont* font = h->mpFEFont;
    tTextPictLine line;
    char text[] = "Press @l1 to reset";
    makeTextPictLineAscii(&line, text, font, sFrSkipScale);
    if (line.numElems >= 2)
        line.elems[1].pPicture = select;            // (the same size as l1's: the layout stands)
    tHUDDef* e = &D_004768B0[kSkipElem];
    float scale[2], pos[2] = {kPromptX, kPromptY};
    e->getScale(scale);
    tARGB colour;
    e->getColour(colour);
    const t2Vector was = font->ShadowOffset;
    font->ShadowOffset.x = 2.0f;
    font->ShadowOffset.y = 2.0f;
    sDrawState* ds = sFrGrMan->m_pCurrentDrawState;
    ds->m_bitGroups[2] = (ds->m_bitGroups[2] & ~0x3E0u) | (((unsigned)e->layer << 5) & 0x3E0u);
    drawTextPictLine(&line, pos, scale, &colour, 0, 0);
    font->ShadowOffset = was;
    PcNetCardEnd();
}
