/**
 * @file overlay.cpp
 * Round S10: the native 2D layout. Each 2D draw (layers 9 and up: the HUD, menus, text, fades) gets
 * sGfxDraw::mOverlay, how it sits on a picture wider than the game's 4:3 layout. The back end keeps the 2D's shape
 * (one uniform scale from 640 x 448 to the picture's height) and moves whole groups to the picture's edges.
 *
 * - Screen-wide fills (untextured, or a small texture spread across the screen: fades, dimmers, flashes, bars)
 *   cover the whole picture (kGfxOverlayFull). Screen-wide images (a large texture: loading screens, backdrops) keep
 *   their shape, centred (kGfxOverlayImage).
 * - The rest is grouped. Draws made under one top-level UI widget (uigroups.cpp: a child of a screen's root group)
 *   form one group. The other draws (a state's own drawing, as the race HUD's; draws outside the UI) form groups by
 *   geometry within their state: consecutive draws of one texture that touch (a string's glyphs), then groups whose
 *   boxes mostly overlap (a panel and its text).
 * - The race HUD's groups anchor to their nearest edge (eGfxOverlay Left / Right) or stay centred (AnchorsGroups).
 *   Everything else (menus, the MComm frame, pause, results, dialogs, popups, draws outside the UI) stays centred
 *   as a whole: its layout is the game's.
 * - A widget keeps the edge it was given while it stays on screen (its parts may slide or grow across the line).
 * - Round Q1: a HUD flyout (a trick's score flying to the total: hudmotion.cpp) is one group whose tag carries its
 *   flight. Its start and end get their own edges (its box moved back to the start, and on to the end, of its way)
 *   and the back end moves it between the two by the flight's progress: it leaves the centred score and lands on
 *   the anchored total, at the game's timing, at any aspect.
 * - Round U1: the race HUD's draws carry the layout entry (tHUDDef) they are placed from (hudmotion.cpp). An
 *   element's draws are one group, never merged with others, and its edge comes from the entry's x (ElementEdge),
 *   not from its box: the same every frame, however the element grows (a combo count of 10 and more), moves or
 *   passes another (the song widget sliding off over the trick name and the Uber hint).
 * - Round N3L: marks placed from the 3D world (the online nametags, under uigroups.cpp's world tag) form no group and
 *   take no edge: the 4:3 layout centred, where their world points are (kGfxOverlayWorld), drawn up to the picture's
 *   edges, as the world is, not cut at the 4:3 area's.
 * - Round AR1: draws projected from the 3D world (sGfxDraw::mProjected: particles, sprites, strips and lines queued
 *   under a perspective viewport) are not 2D in any layer. Their x already carry the Hor+ factor, so they stay in the
 *   3D space with the models they belong to: a front-end rider's hand flares (its attached emitters, drawn at the
 *   rider's layer + 1 or 22) sat at 3/4 of the hand's distance from the picture's centre at 16:9.
 */

#include <stdio.h>
#include <string.h>

#include "pcgraphicsman.h"
#include "../plat/hostlog.h"
#include "../plat/settings.h"

namespace {

/** A 2D draw's place in the frame's grouping. */
struct sItem {
    float mX0, mY0, mX1, mY1;   ///< its box in the 640 x 448 layout
    int mDraw;                  ///< its index in the list
    int mParent;                ///< union-find: an item of its group (itself: the group's root)
    float mDx0, mDy0, mDx1, mDy1;   ///< the draw's own box (mX0 .. at a root: its group's)
    int mFill;                  ///< untextured, or a few texels spread wide (kFillTexels, kFillStretch)
};

/** A widget's edge, remembered across frames (the sticky rule). */
struct sSticky {
    const void* mState;
    const void* mThing;
    int mFrame;                 ///< the last frame it was drawn
    unsigned char mClass;       ///< eGfxOverlay
};

enum {
    kFillTexels = 64,           ///< a textured draw showing fewer texels across, spread kFillStretch times or more,
    kFillStretch = 4,           ///< is a fill (a gradient, a colour); a sprite at its size is not (loading trees)
    kWideMargin = 8,            ///< a box from x <= 8 to x >= 632 spans the screen
    kMaxSticky = 256,
    kStickyFrames = 30          ///< frames a widget may be missing and keep its edge
};

sItem* sItems;
int sMaxItems;
sSticky sStickies[kMaxSticky];

/** Union-find: the root of item @p i. */
int Root(int i)
{
    while (sItems[i].mParent != i)
        i = sItems[i].mParent = sItems[sItems[i].mParent].mParent;
    return i;
}

/** Joins the groups of items @p a and @p b (the root keeps the lower index); the root's box grows. */
void Join(int a, int b)
{
    a = Root(a), b = Root(b);
    if (a == b)
        return;
    if (b < a) {
        int t = a;
        a = b, b = t;
    }
    sItems[b].mParent = a;
    sItem& r = sItems[a];
    const sItem& o = sItems[b];
    r.mX0 = o.mX0 < r.mX0 ? o.mX0 : r.mX0, r.mY0 = o.mY0 < r.mY0 ? o.mY0 : r.mY0;
    r.mX1 = o.mX1 > r.mX1 ? o.mX1 : r.mX1, r.mY1 = o.mY1 > r.mY1 ? o.mY1 : r.mY1;
}

/**
 * The nearest edge of a HUD group with box x @p x0 .. @p x1: left when it starts in the left third and its left
 * margin is under half its right one (the song widget at 20 .. 337: left whatever the title's length), right
 * likewise; else centred (the timer, the trick text, the boost bar).
 */
unsigned char EdgeOf(float x0, float x1)
{
    const float w = (float)kGfxScreenWidth;
    float left = x0, right = w - x1;
    if (x0 < w / 3.0f && left < right * 0.5f)
        return kGfxOverlayLeft;
    if (x1 > w * 2.0f / 3.0f && right < left * 0.5f)
        return kGfxOverlayRight;
    return kGfxOverlayCentre;
}

/**
 * Round U1: the edge of a HUD element whose layout entry is at x @p x (sGfxUiElement::mX) and whose group box is
 * @p r: the third of the layout the entry is in (left, centre, right). An entry of the 2P split screen's table drawn
 * in the other half of the screen is player 2's, mirrored (x -> 640 - x), so its edge is mirrored too.
 */
unsigned char ElementEdge(const sGfxUiElement& e, const sItem& r)
{
    const float w = (float)kGfxScreenWidth;
    float x = e.mX;
    if (e.mSplit && x != w * 0.5f && (x < w * 0.5f) != ((r.mX0 + r.mX1) * 0.5f < w * 0.5f))
        x = w - x;
    if (x < w / 3.0f)
        return kGfxOverlayLeft;
    if (x > w * 2.0f / 3.0f)
        return kGfxOverlayRight;
    return kGfxOverlayCentre;
}

/** 1 when tag @p t's draws are one group whatever their geometry: a widget's, a flyout's, or a HUD element's. */
int WholeGroup(const sGfxUiTag* t)
{
    return t && (t->mThing || t->mElement.mDef);
}

/**
 * The UI states whose groups anchor to their nearest edge (cUIState::mHashName): the race HUD (cOVStateHUD1P,
 * "hud" on the explicit list). Every other state (menus, the MComm frame, pause, results, dialogs) keeps its 4:3
 * layout whole, centred.
 */
int AnchorsGroups(const sGfxUiTag* t)
{
    static const unsigned int kHudStates[] = {0x6FB4u};
    for (unsigned int i = 0; t && i < sizeof kHudStates / sizeof kHudStates[0]; i++)
        if (t->mStateHash == kHudStates[i])
            return 1;
    return 0;
}

/**
 * 1 when group boxes @p p and @p q overlap over at least half the smaller one (a widget's text on its panel), not
 * when a passing element only crosses another (a trick name over a meter: the meter must not follow it).
 */
int MostlyOverlap(const sItem& p, const sItem& q)
{
    float ix = (p.mX1 < q.mX1 ? p.mX1 : q.mX1) - (p.mX0 > q.mX0 ? p.mX0 : q.mX0);
    float iy = (p.mY1 < q.mY1 ? p.mY1 : q.mY1) - (p.mY0 > q.mY0 ? p.mY0 : q.mY0);
    if (ix <= 0.0f || iy <= 0.0f)
        return 0;
    float ap = (p.mX1 - p.mX0) * (p.mY1 - p.mY0), aq = (q.mX1 - q.mX0) * (q.mY1 - q.mY0);
    return ix * iy >= 0.5f * (ap < aq ? ap : aq);
}

/** The edge widget (@p state, @p thing) was given within the last kStickyFrames before @p frame, or 0. */
unsigned char StickyFind(const void* state, const void* thing, int frame)
{
    for (int i = 0; i < kMaxSticky; i++) {
        const sSticky& s = sStickies[i];
        if (s.mThing == thing && s.mState == state)
            return frame - s.mFrame <= kStickyFrames ? s.mClass : 0;
    }
    return 0;
}

/** Notes edge @p c for widget (@p state, @p thing) at @p frame (reusing its slot, a stale one or the oldest). */
void StickyNote(const void* state, const void* thing, int frame, unsigned char c)
{
    int slot = -1, oldest = 0;
    for (int i = 0; i < kMaxSticky && slot < 0; i++) {
        const sSticky& s = sStickies[i];
        if (s.mThing == thing && s.mState == state)
            slot = i;
        else if (s.mFrame < sStickies[oldest].mFrame)
            oldest = i;
    }
    sSticky& s = sStickies[slot >= 0 ? slot : oldest];
    s.mState = state, s.mThing = thing, s.mFrame = frame, s.mClass = c;
}

const char* ClassName(int c)
{
    static const char* const kNames[] = {"none", "centre", "left", "right", "cover", "pending", "image", "extend-left",
                                         "extend-right", "stretch", "cover-spot", "spread", "warp", "world"};
    return c >= 0 && c < (int)(sizeof kNames / sizeof kNames[0]) ? kNames[c] : "?";
}

} // namespace

/**
 * Round S10 (replaces S8's per-texture heuristic): sGfxDraw::mOverlay for each draw, in the order the game
 * submitted them (before the sort), by the rules in this file's header. SSX3_UI_LOG=N logs the groups every N frames.
 */
void cPCGraphicsMan::classifyOverlay()
{
    const float w = (float)kGfxScreenWidth, h = (float)kGfxScreenHeight;
    if (sMaxItems < mList.mNumDraws) {
        delete[] sItems;
        sMaxItems = mList.mNumDraws * 2;
        sItems = new sItem[sMaxItems];
    }
    int n = 0;
    for (int i = 0; i < mList.mNumDraws; i++) {
        sGfxDraw* d = &mList.mDraws[i];
        d->mOverlay = kGfxOverlayNone;
        d->mOverlayTo = kGfxOverlayNone, d->mOverlayMix = 0.0f;
        if (d->mPass >= 0 || d->mRecord >= 0 || d->mTarget >= 0 || d->mNumVertices <= 0
            || ((d->mSortState[2] & 0x3E0u) >> 5) < 9)
            continue;
        const sGfxUiTag* tag = GfxUiTag(d->mUiTag);
        if (tag && tag->mWorld) {               // round N3L: a mark placed from the 3D world: no group, no edge
            d->mOverlay = kGfxOverlayWorld;
            continue;
        }
        if (d->mProjected)                      // round AR1: projected from the world (an FE rider's hand flares):
            continue;                           // the 3D space, as the models it is attached to
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, u0 = 1e9f, u1 = -1e9f;
        for (int k = 0; k < d->mNumVertices; k++) {
            const sGfxVertex& v = mList.mVertices[d->mFirstVertex + k];
            float vw = v.mW > 1e-6f ? v.mW : 1e-6f;
            float px = (v.mX / vw + 1.0f) * (w * 0.5f);
            float py = (1.0f - v.mY / vw) * (h * 0.5f);
            x0 = px < x0 ? px : x0, x1 = px > x1 ? px : x1, y0 = py < y0 ? py : y0, y1 = py > y1 ? py : y1;
            u0 = v.mU < u0 ? v.mU : u0, u1 = v.mU > u1 ? v.mU : u1;
        }
        int tex = d->mState.mTexture;
        float texels = validTexture(tex) ? (u1 - u0) * mTextures[tex].mWidth : 0.0f;
        int fill = texels < kFillTexels && x1 - x0 >= kFillStretch * texels;
        if (x0 <= kWideMargin && x1 >= w - kWideMargin && (fill || y1 - y0 >= h * 0.8f)) {
            d->mOverlay = fill ? kGfxOverlayFull : kGfxOverlayImage;   // a fill covers the picture; an image: 4:3
            continue;
        }
        d->mOverlay = kGfxOverlayPending;
        sItem& it = sItems[n];
        it.mX0 = it.mDx0 = x0, it.mY0 = it.mDy0 = y0, it.mX1 = it.mDx1 = x1, it.mY1 = it.mDy1 = y1;
        it.mDraw = i, it.mParent = n, it.mFill = fill;
        n++;
    }
    // Group: one widget's (or HUD element's) draws; else consecutive touching draws of one texture (glyphs), then
    // overlapping boxes. A 2P split screen element's draws join on their half of the screen (one per player).
    for (int a = 1; a < n; a++) {
        const sGfxDraw& da = mList.mDraws[sItems[a].mDraw];
        const sGfxDraw& dp = mList.mDraws[sItems[a - 1].mDraw];
        const sGfxUiTag* ta = GfxUiTag(da.mUiTag);
        if (WholeGroup(ta)) {
            int split = !ta->mThing && ta->mElement.mSplit;
            int right = sItems[a].mDx0 + sItems[a].mDx1 > w;
            for (int b = a - 1; b >= 0; b--)
                if (mList.mDraws[sItems[b].mDraw].mUiTag == da.mUiTag
                    && (!split || (sItems[b].mDx0 + sItems[b].mDx1 > w) == right)) {
                    Join(a, b);
                    break;
                }
            continue;
        }
        if (dp.mUiTag != da.mUiTag || dp.mState.mTexture != da.mState.mTexture)
            continue;
        const sItem& r = sItems[Root(a - 1)];
        const sItem& it = sItems[a];
        float reach = (r.mY1 - r.mY0) > 8.0f ? (r.mY1 - r.mY0) : 8.0f;
        if (it.mX0 <= r.mX1 + reach && it.mX1 >= r.mX0 - reach && it.mY0 <= r.mY1 + 2.0f && it.mY1 >= r.mY0 - 2.0f)
            Join(a, a - 1);
    }
    for (int changed = 1; changed;) {           // overlapping groups of one state (not widgets: they are whole)
        changed = 0;
        for (int a = 0; a < n; a++) {
            const sGfxUiTag* ta = GfxUiTag(mList.mDraws[sItems[a].mDraw].mUiTag);
            if (Root(a) != a || WholeGroup(ta))
                continue;
            for (int b = a + 1; b < n; b++) {
                if (Root(b) != b)
                    continue;
                const sGfxUiTag* tb = GfxUiTag(mList.mDraws[sItems[b].mDraw].mUiTag);
                if (WholeGroup(tb) || (ta ? ta->mState : 0) != (tb ? tb->mState : 0))
                    continue;
                if (MostlyOverlap(sItems[a], sItems[b])) {
                    Join(a, b);
                    changed = 1;
                }
            }
        }
    }
    // Classify each group at its root, then its members.
    for (int a = 0; a < n; a++) {
        if (Root(a) != a)
            continue;
        const sItem& r = sItems[a];
        const sGfxUiTag* t = GfxUiTag(mList.mDraws[r.mDraw].mUiTag);
        unsigned char c = kGfxOverlayCentre, to = kGfxOverlayCentre;
        float mix = 0.0f;
        if (AnchorsGroups(t) && t->mMotion.mMotion) {   // a flyout: its edges at the start and the end of its way
            const sGfxUiMotion& m = t->mMotion;
            mix = m.mBlend < 0.0f ? 0.0f : (m.mBlend > 1.0f ? 1.0f : m.mBlend);
            c = EdgeOf(r.mX0 - mix * m.mDx, r.mX1 - mix * m.mDx);
            to = EdgeOf(r.mX0 + (1.0f - mix) * m.mDx, r.mX1 + (1.0f - mix) * m.mDx);
        } else if (AnchorsGroups(t) && t->mElement.mDef) {    // a HUD element: its layout entry's edge
            c = ElementEdge(t->mElement, r);
        } else if (AnchorsGroups(t)) {
            c = EdgeOf(r.mX0, r.mX1);
            if (t->mThing) {                    // a HUD widget keeps its edge while it stays up
                unsigned char was = StickyFind(t->mState, t->mThing, mFrameCount);
                c = was ? was : c;
                if (r.mX1 > r.mX0 && r.mX1 > 0.0f && r.mX0 < w)    // on screen, not a degenerate first box
                    StickyNote(t->mState, t->mThing, mFrameCount, c);
            }
        }
        sGfxDraw& rd = mList.mDraws[r.mDraw];
        rd.mOverlay = c, rd.mOverlayTo = to == c ? 0 : to, rd.mOverlayMix = to == c ? 0.0f : mix;
    }
    for (int a = 0; a < n; a++) {
        sGfxDraw& d = mList.mDraws[sItems[a].mDraw];
        const sGfxDraw& rd = mList.mDraws[sItems[Root(a)].mDraw];
        d.mOverlay = rd.mOverlay, d.mOverlayTo = rd.mOverlayTo, d.mOverlayMix = rd.mOverlayMix;
    }
    wideParts(n);
    stretchSpots();                             // round S11: the user's stretch spots (stretchspots.cpp)
    static int sExtend = -1;                    // ui=native with ui_images=extend
    static unsigned int sGen;                   // round O2: read again when the settings change
    if (sExtend < 0 || sGen != PlatSettingsGeneration()) {
        sGen = PlatSettingsGeneration();
        sExtend = !strcmp(PlatSetting("ui_images"), "extend") && strcmp(PlatSetting("ui"), "stretch")
                  && strcmp(PlatSetting("ui"), "43");
    }
    if (mUiLog > 0 && mFrameCount % mUiLog == 0)
        logOverlay(n);
    placePieces();                              // round S12: the menu frame's cut pieces in their places
    if (sExtend)
        extendEdges();
}

namespace {

/**
 * The strip continuing a backdrop quad @p d (vertices @p v, box x @p x0 .. @p x1) beyond the screen's @p left or
 * right edge, into @p out. The strip's own 640-wide space is the side bar (kGfxOverlayExtendLeft / Right): the
 * quad's left vertices go to its x 0, its right ones to x 640 (a pixel beyond each), rows unchanged; each
 * takes the colour and texture coordinates of the quad's column at the screen's edge (interpolated along its row):
 * that column, drawn across the bar.
 */
void EdgeStrip(const sGfxDraw& d, const sGfxVertex* v, float x0, float x1, int left, sGfxVertex* out)
{
    const float w = (float)kGfxScreenWidth, h = (float)kGfxScreenHeight;
    float edge = left ? (x0 > 0.0f ? x0 : 0.0f) + 0.5f : (x1 < w ? x1 : w) - 0.5f;
    float t = (edge - x0) / (x1 - x0);
    for (int k = 0; k < d.mNumVertices; k++) {
        const sGfxVertex& a = v[k];
        float aw = a.mW > 1e-6f ? a.mW : 1e-6f;
        float ax = (a.mX / aw + 1.0f) * (w * 0.5f), ay = (1.0f - a.mY / aw) * (h * 0.5f);
        int atLeft = ax - x0 < x1 - ax;
        int best = -1;                          // the vertex across the quad on the same row
        float bestDy = 1e9f;
        for (int m = 0; m < d.mNumVertices; m++) {
            const sGfxVertex& b = v[m];
            float bw = b.mW > 1e-6f ? b.mW : 1e-6f;
            float bx = (b.mX / bw + 1.0f) * (w * 0.5f), by = (1.0f - b.mY / bw) * (h * 0.5f);
            float dy = by > ay ? by - ay : ay - by;
            if ((bx - x0 < x1 - bx) != atLeft && dy < bestDy)
                best = m, bestDy = dy;
        }
        const sGfxVertex& l = atLeft || best < 0 ? a : v[best];
        const sGfxVertex& r = atLeft && best >= 0 ? v[best] : a;
        sGfxVertex& o = out[k];
        o = a;
        o.mU = l.mU + t * (r.mU - l.mU);
        o.mV = l.mV + t * (r.mV - l.mV);
        o.mR = (unsigned char)(l.mR + t * (r.mR - l.mR) + 0.5f);
        o.mG = (unsigned char)(l.mG + t * (r.mG - l.mG) + 0.5f);
        o.mB = (unsigned char)(l.mB + t * (r.mB - l.mB) + 0.5f);
        o.mA = (unsigned char)(l.mA + t * (r.mA - l.mA) + 0.5f);
        float px = atLeft ? -1.0f : w + 1.0f;   // a pixel past the bar's ends (its scissor stops it there): no
        o.mX = (px / (w * 0.5f) - 1.0f) * aw;   // half-covered pixel where the strip meets the 4:3 picture
    }
}

} // namespace

/**
 * Round S10, ui_images=extend: backdrops that reach a screen edge are continued across the picture's side bars by
 * their edge column (EdgeStrip), so a menu's gradient or a frame's backdrop has no seam at the 4:3 edge. A
 * backdrop: a screen-wide image, a fill, or a textured quad at least half the screen's height, outside the HUD,
 * reaching x <= 8 (the left side) or x >= 632 (the right), an axis-aligned quad with the full-screen scissor. Each
 * strip is inserted right after its quad (the PS2 sort keeps the order within a bucket).
 */
void cPCGraphicsMan::extendEdges()
{
    const float w = (float)kGfxScreenWidth, h = (float)kGfxScreenHeight;
    int numDraws = mList.mNumDraws, added = 0;
    for (int i = 0; i < numDraws; i++) {
        sGfxDraw d = mList.mDraws[i];
        if ((d.mOverlay != kGfxOverlayImage && d.mOverlay != kGfxOverlayCentre) || AnchorsGroups(GfxUiTag(d.mUiTag))
            || d.mNumVertices % 3 || d.mState.mScissor[0] > 0 || d.mState.mScissor[2] < kGfxScreenWidth - 1)
            continue;
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, u0 = 1e9f, u1 = -1e9f;
        for (int k = 0; k < d.mNumVertices; k++) {
            const sGfxVertex& v = mList.mVertices[d.mFirstVertex + k];
            float vw = v.mW > 1e-6f ? v.mW : 1e-6f;
            float px = (v.mX / vw + 1.0f) * (w * 0.5f), py = (1.0f - v.mY / vw) * (h * 0.5f);
            x0 = px < x0 ? px : x0, x1 = px > x1 ? px : x1, y0 = py < y0 ? py : y0, y1 = py > y1 ? py : y1;
            u0 = v.mU < u0 ? v.mU : u0, u1 = v.mU > u1 ? v.mU : u1;
        }
        int quad = x1 - x0 > 1.0f;
        for (int k = 0; k < d.mNumVertices && quad; k++) {     // every vertex on the box's left or right side
            const sGfxVertex& v = mList.mVertices[d.mFirstVertex + k];
            float vw = v.mW > 1e-6f ? v.mW : 1e-6f;
            float px = (v.mX / vw + 1.0f) * (w * 0.5f);
            quad = (px - x0 < 0.5f && px - x0 > -0.5f) || (px - x1 < 0.5f && px - x1 > -0.5f);
        }
        int tex = d.mState.mTexture;
        float texels = validTexture(tex) ? (u1 - u0) * mTextures[tex].mWidth : 0.0f;
        int fill = texels < kFillTexels && x1 - x0 >= kFillStretch * texels;
        if (!quad || !(d.mOverlay == kGfxOverlayImage || fill || y1 - y0 >= h * 0.5f))
            continue;
        for (int side = 0; side < 2; side++) {
            if (side == 0 ? x0 > kWideMargin : x1 < w - kWideMargin)
                continue;
            sGfxVertex* out = GfxDrawListAdd(&mList, d.mState, d.mNumVertices, d.mSortState, d.mSortView);
            if (!out)
                return;
            EdgeStrip(d, mList.mVertices + d.mFirstVertex, x0, x1, side == 0, out);
            sGfxDraw& s = mList.mDraws[mList.mNumDraws - 1];
            s.mOverlay = side == 0 ? kGfxOverlayExtendLeft : kGfxOverlayExtendRight;
            s.mUiTag = i;                       // (until the reorder below: the draw it follows)
            added++;
        }
    }
    if (!added)
        return;
    static sGfxDraw* sOrder;                    // the draws again, each strip after its quad
    static int sMaxOrder;
    if (sMaxOrder < mList.mNumDraws) {
        delete[] sOrder;
        sMaxOrder = mList.mNumDraws * 2;
        sOrder = new sGfxDraw[sMaxOrder];
    }
    int o = 0, next = numDraws;
    for (int i = 0; i < numDraws; i++) {
        sOrder[o++] = mList.mDraws[i];
        while (next < mList.mNumDraws && mList.mDraws[next].mUiTag == i) {
            sOrder[o] = mList.mDraws[next++];
            sOrder[o++].mUiTag = mList.mDraws[i].mUiTag;
        }
    }
    memcpy(mList.mDraws, sOrder, sizeof(sGfxDraw) * o);
}

/**
 * A widget drawn in several screen-wide parts: its fills (a two-quad gradient, a backdrop colour) whose boxes
 * together span the screen cover the picture (kGfxOverlayFull); its textured parts that together span the screen and
 * most of its height are a screen-wide image (kGfxOverlayImage: the MComm frame's backdrop).
 */
void cPCGraphicsMan::wideParts(int numItems)
{
    const float w = (float)kGfxScreenWidth, h = (float)kGfxScreenHeight;
    for (int a = 0; a < numItems; a++) {
        const sGfxUiTag* t = GfxUiTag(mList.mDraws[sItems[a].mDraw].mUiTag);
        if (Root(a) != a || !t || !t->mThing)
            continue;
        float f[4] = {1e9f, 1e9f, -1e9f, -1e9f}, m[4] = {1e9f, 1e9f, -1e9f, -1e9f};
        for (int b = a; b < numItems; b++) {
            const sItem& it = sItems[b];
            if (Root(b) != a)
                continue;
            float* box = it.mFill ? f : m;
            box[0] = it.mDx0 < box[0] ? it.mDx0 : box[0], box[1] = it.mDy0 < box[1] ? it.mDy0 : box[1];
            box[2] = it.mDx1 > box[2] ? it.mDx1 : box[2], box[3] = it.mDy1 > box[3] ? it.mDy1 : box[3];
        }
        int fills = f[0] <= kWideMargin && f[2] >= w - kWideMargin;
        int image = m[0] <= kWideMargin && m[2] >= w - kWideMargin && m[3] - m[1] >= h * 0.8f;
        for (int b = a; b < numItems && (fills || image); b++) {
            if (Root(b) != a)
                continue;
            sGfxDraw& d = mList.mDraws[sItems[b].mDraw];
            if (sItems[b].mFill ? fills : image)
                d.mOverlay = sItems[b].mFill ? kGfxOverlayFull : kGfxOverlayImage;
        }
    }
}

/** SSX3_UI_LOG: one line per 2D group (its tag, box, draws and class) and per screen-wide draw. */
void cPCGraphicsMan::logOverlay(int numItems)
{
    HostLog("ui", "frame %d: %d 2D draws", mFrameCount, numItems);
    for (int i = 0; i < mList.mNumDraws; i++) {
        const sGfxDraw& d = mList.mDraws[i];
        const sGfxUiTag* t = GfxUiTag(d.mUiTag);
        if (d.mProjected && d.mRecord < 0 && ((d.mSortState[2] & 0x3E0u) >> 5) >= 9)   // round AR1: 3D in a 2D layer
            HostLog("ui", "  projected draw %d layer %u tex %d verts %d screen %08x thing %08x", i,
                    (d.mSortState[2] & 0x3E0u) >> 5, d.mState.mTexture, d.mNumVertices, t ? t->mScreenHash : 0u,
                    t ? t->mThingHash : 0u);
        if (d.mOverlay == kGfxOverlayFull || d.mOverlay == kGfxOverlayImage || d.mOverlay >= kGfxOverlayStretch)
            HostLog("ui", "  wide draw %d %s tex %d %dx%d screen %08x thing %08x", i, ClassName(d.mOverlay),
                    d.mState.mTexture, validTexture(d.mState.mTexture) ? mTextures[d.mState.mTexture].mWidth : 0,
                    validTexture(d.mState.mTexture) ? mTextures[d.mState.mTexture].mHeight : 0,
                    t ? t->mScreenHash : 0u, t ? t->mThingHash : 0u);
    }
    for (int a = 0; a < numItems; a++) {
        if (Root(a) != a)
            continue;
        int count = 0, wide = 0;
        for (int b = a; b < numItems; b++)
            if (Root(b) == a) {
                count++;
                wide += mList.mDraws[sItems[b].mDraw].mOverlay >= kGfxOverlayFull;
            }
        const sItem& r = sItems[a];
        const sGfxDraw& d = mList.mDraws[r.mDraw];
        const sGfxUiTag* t = GfxUiTag(d.mUiTag);
        char elem[32] = "";
        if (t && t->mElement.mDef && !t->mMotion.mMotion)
            snprintf(elem, sizeof elem, " elem %s%02x x %.0f", t->mElement.mSplit ? "2p:" : "", t->mElement.mIndex,
                     t->mElement.mX);
        HostLog("ui", "  group %s state %08x%s screen %08x thing %08x box %.0f,%.0f-%.0f,%.0f draws %d (%d wide) "
                "tex %d%s%s%s", ClassName(d.mOverlay), t ? t->mStateHash : 0u, t && t->mExplicit ? "e" : " ",
                t ? t->mScreenHash : 0u, t ? t->mThingHash : 0u, r.mX0, r.mY0, r.mX1, r.mY1, count, wide,
                d.mState.mTexture, t && t->mMotion.mMotion ? " flyout to " : "",
                t && t->mMotion.mMotion ? ClassName(d.mOverlayTo) : "", elem);
        if (t && t->mMotion.mMotion)
            HostLog("ui", "    flight %.3f of (%.0f, %.0f), mix %.3f", t->mMotion.mBlend, t->mMotion.mDx,
                    t->mMotion.mDy, d.mOverlayMix);
        for (int b = a; b < numItems && GfxGetEnv("SSX3_UI_LOG_DRAWS"); b++)    // its draws, in submission order
            if (Root(b) == a)
                HostLog("ui", "    draw %d box %.0f,%.0f-%.0f,%.0f tex %d%s part %08x %s", sItems[b].mDraw,
                        sItems[b].mDx0, sItems[b].mDy0, sItems[b].mDx1, sItems[b].mDy1,
                        mList.mDraws[sItems[b].mDraw].mState.mTexture, sItems[b].mFill ? " fill" : "",
                        mList.mDraws[sItems[b].mDraw].mUiPart, ClassName(mList.mDraws[sItems[b].mDraw].mOverlay));
        if (GfxGetEnv("SSX3_UI_LOG_DRAWS") && GfxGetEnv("SSX3_UI_LOG_DRAWS")[0] == '2')    // round S13: vertices
            for (int b = a; b < numItems; b++) {
                const sGfxDraw& d = mList.mDraws[sItems[b].mDraw];
                if (Root(b) != a || d.mNumVertices > 12)
                    continue;
                char line[400];
                int n = 0;
                for (int k = 0; k < d.mNumVertices && n < (int)sizeof line - 40; k++) {
                    const sGfxVertex& v = mList.mVertices[d.mFirstVertex + k];
                    float vw = v.mW > 1e-6f ? v.mW : 1e-6f;
                    n += snprintf(line + n, sizeof line - n, " (%.1f,%.1f %.3f,%.3f)",
                                  (v.mX / vw + 1.0f) * (kGfxScreenWidth * 0.5f),
                                  (1.0f - v.mY / vw) * (kGfxScreenHeight * 0.5f), v.mU, v.mV);
                }
                HostLog("ui", "      verts %d:%s", sItems[b].mDraw, line);
            }
    }
}
