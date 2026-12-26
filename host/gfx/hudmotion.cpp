/**
 * @file hudmotion.cpp
 * Round Q1: the race HUD's flyouts in the native 2D layout. A landed trick's score flies from the centred score to
 * the point total (anchored at the picture's right edge, overlay.cpp), the combo's and free roam's cash likewise:
 * cOVStateHUD1P::renderText1 draws the text between two HUD elements at the game's progress (the effect's
 * getAnimPercent, fixed in time), and renderTrickLevel draws its trick-level stars centred on that text. Grouped by
 * geometry, the flyout changed edge part way (from centred to right-anchored) and jumped by the anchor's offset.
 *
 * The host replaces both functions (host/replaced_functions.txt) with copies of the game's (both 100% matched C)
 * that note the flight in the draws' UI tag (uigroups.cpp GfxUiMotionBegin): the game's progress and the way from
 * the start element to the end one. The stars join the text's flight when they are centred on it (the HUD passes
 * the text's box centre). cPCGraphicsMan::classifyOverlay gives the flyout its start's and end's edges, and the back
 * end moves it between them by the progress, so it leaves the score where the score is and lands on the total.
 *
 * Round U1: the HUD's other draws are placed from its layout entries (tHUDDef: the 1P and 2P tables), each read
 * through tHUDDef::getPos before the element is drawn. The host replaces getPos too (a copy of the game's) to note
 * the entry the draws that follow are placed from (uigroups.cpp GfxUiHudElementSet): each HUD element is one group
 * with the edge its layout position gives (overlay.cpp), however its box grows, moves or overlaps others.
 */

// The game's declarations, seen as the game's host units see them (host_compile.py: -DSKIP_ASM -DHOST).
#define SKIP_ASM 1
#define HOST 1
#include "gfxdraw.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "common.h"
#include "vu0.h"
#include "render/font.h"
#include "render/ps2graphicsman.h"
#include "fe/ovstatehud.h"
#pragma clang diagnostic pop

extern tARGB kTrickColourLevel1;
extern tARGB kTrickColourLevel2;
extern tARGB kTrickColourLevel3;
extern tARGB kTrickColourLevel4;
extern tARGB kTrickColourLevel5;

namespace {

/** The last flyout renderText drew: its key, flight and box centre (renderTrickLevel's stars join it). */
struct sLastFlight {
    int mValid, mKey;
    float mBlend, mDx, mDy, mCx, mCy;
};
sLastFlight sLast;

/** |@p a - @p b| below a hundredth of a pixel. */
int Near(float a, float b)
{
    return a - b < 0.01f && b - a < 0.01f;
}

} // namespace

/**
 * Replaces the game's tHUDDef::getPos (fe/ovstatehud, 100% matched there): writes the element's layout position
 * (px, py as floats) into @p pos, and notes the element as the one the HUD's next draws are placed from.
 */
void tHUDDef::getPos(t2Vector& pos) const
{
    pos.x = px;
    pos.y = py;
    sGfxUiElement e;                    // host
    e.mDef = this, e.mX = px, e.mIndex = -1, e.mSplit = 0;
    if (this >= gHUD1P && this < gHUD1P + kHUD_Num)
        e.mIndex = (int)(this - gHUD1P);
    else if (this >= gHUD2P && this < gHUD2P + kHUD_Num)
        e.mIndex = (int)(this - gHUD2P), e.mSplit = 1;
    GfxUiHudElementSet(e);
}

/**
 * Replaces the game's cOVStateHUD1P::renderText between two elements (fe/ovstatehud, 100% matched there): the same
 * drawing, with its draws noted as a flyout's (GfxUiMotionBegin: @p animFrame, the way from the start box to the end
 * box).
 */
void cOVStateHUD1P::renderText(cFont* pFont, const tHUDDef* pHUDDef, int hudElem0, int hudElem1, float animFrame,
                               const char* pText, int reflect, const t2Vector* pScale, const t2Vector* pOffset,
                               const tARGB* pColour, tRect* pRect, int pivotX, int pivotY)
{
    sGfxUiElement caller = GfxUiHudElementGet();    // host: the element reads below are the flight's, not the caller's
    t2Vector one(1.0f, 1.0f);
    tRect extent;
    t2Vector pos0;
    t2Vector scale0;
    t2Vector pos1;
    t2Vector scale1;
    t2Vector outPos0;
    t2Vector outPos1;
    t2Vector size0;
    t2Vector size1;
    pFont->setScale(one);
    pFont->textExtent(pText, &extent, false);
    pHUDDef[hudElem0].getPos(pos0);
    pHUDDef[hudElem0].getScale(scale0);
    if (pScale != 0) {
        scale0.x *= pScale->x;
        scale0.y *= pScale->y;
    }
    pHUDDef[hudElem1].getPos(pos1);
    pHUDDef[hudElem1].getScale(scale1);
    if (pScale != 0) {
        scale1.x *= pScale->x;
        scale1.y *= pScale->y;
    }
    size0.x = extent.W * scale0.x;
    size0.y = extent.H * scale0.y;
    size1.x = extent.W * scale1.x;
    size1.y = extent.H * scale1.y;
    char pivotX0 = pivotX == kPivotFromDef ? pHUDDef[hudElem0].pivotX : pivotX;
    char pivotY0 = pivotY == kPivotFromDef ? pHUDDef[hudElem0].pivotY : pivotY;
    char pivotX1 = pivotX == kPivotFromDef ? pHUDDef[hudElem1].pivotX : pivotX;
    char pivotY1 = pivotY == kPivotFromDef ? pHUDDef[hudElem1].pivotY : pivotY;
    calcElemPos(outPos0, pos0, size0, one, pivotX0, pivotY0, reflect);
    calcElemPos(outPos1, pos1, size1, one, pivotX1, pivotY1, reflect);
    t2Vector scale = (scale1 - scale0) * animFrame + scale0;
    t2Vector pos = (outPos1 - outPos0) * animFrame + outPos0;
    if (pOffset != 0) {
        pos.x += pOffset->x;
        pos.y += pOffset->y;
    }
    if (pRect != 0) {
        pRect->X = pos.x;
        pRect->Y = pos.y;
        pRect->W = extent.W * scale.x;
        pRect->H = extent.H * scale.y;
    }
    tARGB colour;
    if (pColour == 0) {
        t4Vector colour0;
        t4Vector colour1;
        pHUDDef[hudElem0].getColour(colour0);
        pHUDDef[hudElem1].getColour(colour1);
        colour1.w = 0.0f;
        t4Vector blend = (colour1 - colour0) * animFrame + colour0;
        colour = tARGB(blend.w, blend.x, blend.y, blend.z);
    } else {
        colour = *pColour;
        colour.A *= 1.0f - animFrame;
    }
    GrMan->SetDrawLayer((eGMDrawLayer)pHUDDef[kHUD_Time].layer);
    pFont->setColor(colour);
    pFont->setScale(scale);
    // the flight: the game's progress and the way from the start box to the end box (host)
    const t2Vector way = outPos1 - outPos0;
    sLast.mKey = GfxUiMotionBegin(-1, animFrame, way.x, way.y);
    sLast.mValid = 1, sLast.mBlend = animFrame, sLast.mDx = way.x, sLast.mDy = way.y;
    float w = extent.W * scale.x, h = extent.H * scale.y;
    sLast.mCx = pos.x + w * 0.5f, sLast.mCy = pos.y + h * 0.5f;
    pFont->text(pos.x, pos.y, pText);
    GfxUiMotionEnd();
    GfxUiHudElementSet(caller);
    pFont->setScale(one);
}

/**
 * Replaces the game's cOVStateHUD1P::renderTrickLevel (fe/all_in_one_fe, 100% matched there): the same row of @p level
 * trick-level stars. Centred on the last flyout's text (the HUD passes that box's centre as @p pCentre), the
 * stars fly with it (its flight's key).
 */
void cOVStateHUD1P::renderTrickLevel(const tHUDDef* pHUDDef, int level, int reflect, const t2Vector* pCentre,
                                     const t2Vector* pScale, float alpha)
{
    if (level > 0) {
        tARGB cols[5] = { kTrickColourLevel1, kTrickColourLevel2, kTrickColourLevel3, kTrickColourLevel4,
                          kTrickColourLevel5 };
        t2Vector elemPos;
        const tHUDDef& def = pHUDDef[kHUD_TrickLevel];
        t2Vector starPos;
        t2Vector size;
        t2Vector sc;
        t2Vector dim;
        tARGB col;
        float step;
        int i;
        def.getPos(elemPos);
        def.getSize(size, mpGenTexElem[kGenTex_TrickStar]);
        def.getScale(sc);
        if (pScale) {
            sc.x *= pScale->x;
            sc.y *= pScale->y;
        }
        if (pCentre == 0) {
            dim.x = size.x * level + (level - 1) * 2.0f;
            dim.y = size.y;
            calcElemPos(starPos, elemPos, dim, sc, def.pivotX, def.pivotY, reflect);
        } else {
            starPos = *pCentre;
            starPos.x -= (size.x * level + (level - 1) * 2.0f) * sc.x * 0.5f;
            starPos.y -= size.y * sc.y * 0.5f;
        }
        GrMan->SetDrawLayer((eGMDrawLayer)def.layer);
        step = (size.x + 2.0f) * sc.x;
        col = cols[level - 1];
        col.A *= alpha;
        int flying = pCentre && sLast.mValid && Near(pCentre->x, sLast.mCx) && Near(pCentre->y, sLast.mCy);    // host
        if (flying)
            GfxUiMotionBegin(sLast.mKey, sLast.mBlend, sLast.mDx, sLast.mDy);
        for (i = 0; i < level; i++) {
            renderBitmap(mpGenTexElem[kGenTex_TrickStar], starPos, size, sc, col);
            starPos.x += step;
        }
        if (flying)
            GfxUiMotionEnd();
    }
    sLast.mValid = 0;
}
