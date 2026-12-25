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

extern "C" float cFont_textExtent(void* self, const char* str, void* out, int n, float sx, float sy);
extern "C" void cFont_text(void* self, float x, float y, const char* str) __asm__("text__5cFontffPCc");
extern tARGB kTrickColourLevel1;
extern tARGB kTrickColourLevel2;
extern tARGB kTrickColourLevel3;
extern tARGB kTrickColourLevel4;
extern tARGB kTrickColourLevel5;
extern "C" void tHUDDef_getPos(void*, void*);
extern "C" void tHUDDef_getSize(void*, void*, int);
void tHUDDef_getScale(void*, void*) __asm__("tHUDDef_getScale__FPvT0");
extern "C" void cOVStateHUD1P_calcElemPos(void*, void*, void*, void*, void*, int, int, int);
extern "C" void cOVStateHUD1P_renderBitmap(void*, int, void*, void*, void*, void*);
extern const tHUDDef D_004768B0[];  // the 1P HUD's layout (onRender2D's pHUDDef with one view)
extern const tHUDDef D_004773F0[];  // the 2P split screen's (player 2's elements mirrored: x -> 640 - x)

namespace {

/** The last flyout renderText1 drew: its key, flight and box centre (renderTrickLevel's stars join it). */
struct sLastFlight {
    int mValid, mKey;
    float mBlend, mDx, mDy, mCx, mCy;
};
sLastFlight sLast;

/** A tARGB from its four channels (ovstatehud.cpp's tARGBInit). */
tARGB Argb(float a, float r, float g, float b)
{
    tARGB c;
    c.A = a, c.R = r, c.G = g, c.B = b;
    return c;
}

enum {
    kHudDefs = 80               ///< entries in each layout table (0xB40 bytes apart)
};

/** |@p a - @p b| below a hundredth of a pixel. */
int Near(float a, float b)
{
    return a - b < 0.01f && b - a < 0.01f;
}

} // namespace

/**
 * Replaces the game's tHUDDef::getPos (fe/ovstatehud, 100% matched there): writes the element's layout position
 * (px, py as floats) into @p outPos, and notes the element as the one the HUD's next draws are placed from.
 */
void tHUDDef::getPos(void* outPos)
{
    short* in = (short*)this;
    float* out = (float*)outPos;
    out[0] = in[0];
    out[1] = in[1];
    sGfxUiElement e;                    // host
    e.mDef = this, e.mX = in[0], e.mIndex = -1, e.mSplit = 0;
    if (this >= D_004768B0 && this < D_004768B0 + kHudDefs)
        e.mIndex = (int)(this - D_004768B0);
    else if (this >= D_004773F0 && this < D_004773F0 + kHudDefs)
        e.mIndex = (int)(this - D_004773F0), e.mSplit = 1;
    GfxUiHudElementSet(e);
}

/**
 * Replaces the game's cOVStateHUD1P::renderText1 (fe/ovstatehud, 100% matched there): the same drawing (text blended
 * between HUD elements @p idx1 and @p idx2 by @p blend: position, scale, colour), with its draws noted as a flyout's
 * (GfxUiMotionBegin: @p blend, the way from the start box to the end box).
 */
void cOVStateHUD1P::renderText1(float blend, cFont* font, tHUDDef* defs, int idx1, int idx2, const char* str,
                                int reflect, float* scaleMul, float* posOff, tARGB* color, float* rect, int align,
                                int flags)
{
    float scale[2];
    float extent[4];
    float pos1[4];
    float esc1[2];
    float pos2[4];
    float esc2[2];
    sGfxUiElement caller = GfxUiHudElementGet();    // host: the element reads below are the flight's, not the caller's
    float out1[2];
    float out2[2];
    float size1[2];
    float size2[2];
    float resEsc[2];
    float resPos[2];
    float dEsc[2];
    scale[0] = 1.0f;
    scale[1] = 1.0f;
    font->Scale.x = font->BaseScale.x;
    font->Scale.y = font->BaseScale.y;
    cFont_textExtent(font, str, extent, 0, font->Scale.x, font->Scale.y);
    tHUDDef* startDef = &defs[idx1];
    startDef->getPos(pos1);
    startDef->getScale(esc1);
    if (scaleMul != 0) {
        esc1[0] *= scaleMul[0];
        esc1[1] *= scaleMul[1];
    }
    tHUDDef* endDef = &defs[idx2];
    endDef->getPos(pos2);
    endDef->getScale(esc2);
    if (scaleMul != 0) {
        esc2[0] *= scaleMul[0];
        esc2[1] *= scaleMul[1];
    }
    size1[0] = extent[2] * esc1[0];
    size1[1] = extent[3] * esc1[1];
    size2[0] = extent[2] * esc2[0];
    size2[1] = extent[3] * esc2[1];
    int ax1 = (align == kPivotFromDef) ? (startDef->pivotX) : (signed char)align;
    int ay1 = (flags == kPivotFromDef) ? (defs[idx1].pivotY) : (signed char)flags;
    int ax2 = (align == kPivotFromDef) ? (defs[idx2].pivotX) : (signed char)align;
    int ay2 = (flags == kPivotFromDef) ? (defs[idx2].pivotY) : (signed char)flags;
    calcElemPos(out1, pos1, size1, scale, ax1, ay1, reflect);
    calcElemPos(out2, pos2, size2, scale, ax2, ay2, reflect);
    dEsc[0] = esc2[0] - esc1[0];
    dEsc[1] = esc2[1] - esc1[1];
    {
        float dOut[2];
        dOut[0] = out2[0] - out1[0];
        dOut[1] = out2[1] - out1[1];
        resPos[0] = dOut[0] * blend + out1[0];
        resPos[1] = dOut[1] * blend + out1[1];
        resEsc[0] = dEsc[0] * blend + esc1[0];
        resEsc[1] = dEsc[1] * blend + esc1[1];
    }
    if (posOff != 0) {
        resPos[0] = resPos[0] + posOff[0];
        resPos[1] = resPos[1] + posOff[1];
    }
    if (rect != 0) {
        rect[0] = resPos[0];
        rect[1] = resPos[1];
        rect[2] = extent[2] * resEsc[0];
        rect[3] = extent[3] * resEsc[1];
    }
    tARGB col;
    if (color == 0) {
        t4Vector startColour;
        t4Vector endColour;
        defs[idx1].getColour(startColour);
        defs[idx2].getColour(endColour);
        endColour.w = 0.0f;
        t4Vector blendedColour = Vec4Add(Vec4Scale(Vec4Sub(endColour, startColour), blend), startColour);
        col = Argb(blendedColour.w, blendedColour.x, blendedColour.y, blendedColour.z);
    } else {
        col = *color;
        col.A = col.A * (1.0f - blend);
    }
    sDrawState* rs = GrMan->m_pCurrentDrawState;
    rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x3E0) | ((defs[26].layer << 5) & 0x3E0);
    font->Color = col;
    float baseScaleX = font->BaseScale.x;
    float blendScaleX = resEsc[0];
    float blendScaleY = resEsc[1];
    float baseScaleY = font->BaseScale.y;
    font->Scale.y = baseScaleY * blendScaleY;
    font->Scale.x = baseScaleX * blendScaleX;
    // the flight: the game's progress and the way from the start box to the end box (host)
    sLast.mKey = GfxUiMotionBegin(-1, blend, out2[0] - out1[0], out2[1] - out1[1]);
    sLast.mValid = 1, sLast.mBlend = blend, sLast.mDx = out2[0] - out1[0], sLast.mDy = out2[1] - out1[1];
    float w = extent[2] * resEsc[0], h = extent[3] * resEsc[1];
    sLast.mCx = resPos[0] + w * 0.5f, sLast.mCy = resPos[1] + h * 0.5f;
    cFont_text(font, resPos[0], resPos[1], str);
    GfxUiMotionEnd();
    GfxUiHudElementSet(caller);
    font->Scale.x = font->BaseScale.x * scale[0];
    font->Scale.y = font->BaseScale.y * scale[1];
}

/**
 * Replaces the game's cOVStateHUD1P::renderTrickLevel (fe/all_in_one_fe, 100% matched there): the same row of @p n
 * trick-level stars. Centred on the last renderText1 flyout's text (the HUD passes that box's centre as @p pos), the
 * stars fly with it (its flight's key).
 */
void cOVStateHUD1P::renderTrickLevel(char* obj, int n, int x, t2Vector* pos, t2Vector* scale, float alpha)
{
    if (n > 0) {
        tARGB cols[5] = { kTrickColourLevel1, kTrickColourLevel2, kTrickColourLevel3, kTrickColourLevel4,
                          kTrickColourLevel5 };
        tARGB elemPos;
        t2Vector starPos;
        t2Vector size;
        t2Vector sc;
        t2Vector dim;
        tARGB col;
        float step;
        int i;
        tHUDDef_getPos(obj + 0x240, &elemPos);
        tHUDDef_getSize(obj + 0x240, &size, (int)mpGenTexElem[3]);
        tHUDDef_getScale(obj + 0x240, &sc);
        if (scale) {
            sc.x *= scale->x;
            sc.y *= scale->y;
        }
        if (pos == 0) {
            dim.x = size.x * n + (n - 1) * 2.0f;
            dim.y = size.y;
            cOVStateHUD1P_calcElemPos(((char*)this), &starPos, &elemPos, &dim, &sc, obj[608], obj[609], x);
        } else {
            starPos = *pos;
            starPos.x -= (size.x * n + (n - 1) * 2.0f) * sc.x * 0.5f;
            starPos.y -= size.y * sc.y * 0.5f;
        }
        int* w = (int*)(&GrMan->m_pCurrentDrawState->m_bitGroups[2]);
        *w = (*w & ~0x3E0) | ((obj[610] << 5) & 0x3E0);
        step = (size.x + 2.0f) * sc.x;
        col = cols[n - 1];
        col.A *= alpha;
        int flying = pos && sLast.mValid && Near(pos->x, sLast.mCx) && Near(pos->y, sLast.mCy);    // host
        if (flying)
            GfxUiMotionBegin(sLast.mKey, sLast.mBlend, sLast.mDx, sLast.mDy);
        for (i = 0; i < n; i++) {
            cOVStateHUD1P_renderBitmap(((char*)this), (int)mpGenTexElem[3], &starPos, &size, &sc, &col);
            starPos.x += step;
        }
        if (flying)
            GfxUiMotionEnd();
    }
    sLast.mValid = 0;
}
