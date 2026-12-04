/**
 * @file stretchspots.cpp
 * Round S11: stretch spots, the user's picks of 2D parts that leave the native layout (overlay.cpp) and are drawn
 * across the whole picture. The 2D stays native everywhere else (the user, 2026-12-03: no automatic stretch by game
 * state; the user picks the places).
 *
 * A spot is a screen of the game's UI and some of its top-level widgets, keyed by the game's own names: the
 * cUIScreen's hash name (its header's first word) and the cUIThing's hash name (GetHashValue32 of the name in the
 * screen file; uigroups.cpp notes both for every draw). Not by texture ids or boxes: the title's ice art uses the
 * main menu's backdrop texture (1562), and widgets move. The front end's states have no hash names of their own
 * (cUIState::mHashName 0), so the screen is the key. A part's draws are either sprites (textured) or fills
 * (untextured, or a few texels spread wide); each kind has its own way:
 *
 * - stretch (kGfxOverlayStretch): across the picture, as ui=stretch draws everything (X only).
 * - cover (kGfxOverlayCover): scaled uniformly to the picture's width, its bottom at the picture's bottom, the top
 *   cropped (`NAME:cover` in the list, for spots that allow it).
 * - spread (kGfxOverlaySpread): a sprite at its own size whose centre's x is spread across the picture (x -> 320 +
 *   (x - 320) * k, k the picture's width over its 4:3 width): what crosses the 4:3 screen crosses the window, in the
 *   same time.
 *
 * The setting `ui_stretch` lists the spots on (comma separated; empty or `none`: none). They apply with ui=native in
 * every ui_images mode (a spot's parts get no extend strips); `classic = 1` turns them all off. At 4:3 every way
 * draws as the native layout, byte for byte.
 *
 * Round S12, spot `femenu` (menuFrame): the front end's menu frame, which the main menu and its submenus share, has
 * rules of its own rather than parts: its pieces go to the window's edges whole (kGfxOverlayWarp with both knots at
 * an edge), or stretch from an edge to a far end that stays with the centred menu (one knot at each), and the
 * backdrop behind it is stretched as the title's. The frame's widgets are found at any depth of a screen's tree
 * (GfxUiMarkParts: some menus nest the frame in their art).
 */

#include <stdio.h>
#include <string.h>

#include "pcgraphicsman.h"
#include "../plat/hostlog.h"
#include "../plat/settings.h"

namespace {

/** How a part's draws leave the native layout (0: they stay). */
enum eSpotWay {
    kWayNative = 0,
    kWayStretch = kGfxOverlayStretch,
    kWayCover = kGfxOverlayCover,
    kWaySpread = kGfxOverlaySpread
};

/** One part of a spot: a top-level widget of a screen (mThing 0: every widget of the screen). */
struct sSpotPart {
    unsigned int mScreen;       ///< the cUIScreen's hash name (sGfxUiTag::mScreenHash); 0 ends the list
    unsigned int mThing;        ///< the widget's hash name (sGfxUiTag::mThingHash); 0: any
    unsigned char mSprites;     ///< eSpotWay of its textured draws
    unsigned char mFills;       ///< eSpotWay of its fills
};

/** A spot: a name for ui_stretch and its parts. */
struct sSpot {
    const char* mName;
    int mCover;                 ///< 1: `NAME:cover` turns its stretched parts into covering ones
    const char* mWhat;          ///< for the log
    sSpotPart mParts[5];        ///< ended by a part with mScreen 0 (none: the spot has rules of its own)
};

/** The screens' and widgets' hash names (tHashName32_getHashValue of the names; unknown names: the hash alone). */
const unsigned int kScreenTitle = 0x03DB0B45u;      ///< "06title" (cFEStateTitle's screen)
const unsigned int kScreenSnowAnim = 0x056D8BBDu;   ///< "snowanim" (cFEStateBackground: the drifting snowflakes)
const unsigned int kScreenTransition = 0x05AFE15Eu; ///< "transition" (cFEStateTransition: the sweep between menus)
const unsigned int kThingBackground = 0x00000687u;  ///< "bg": the title's sky, two gradient fills
const unsigned int kThingIceLeft = 0x08FD646Eu;     ///< the title's ice art, left half (box -84 .. 412)
const unsigned int kThingIceRight = 0x0302644Eu;    ///< ... right half (316 .. 716)
// Round S12: the front end's menu frame, in "07main_men" (0x08065FDE) and the menus that share it.
const unsigned int kThingFrame = 0x0A7F2263u;       ///< the frame: the "3", the left bar, the corner, the bottom
                                                    ///< bar and its swoosh, the description panel (six draws)
const unsigned int kThingTopLine = 0x0B626874u;     ///< the top line: the title's dot, the line, its end, the logo
const unsigned int kThingLogo = 0x0ABA3A9Fu;        ///< "ssx3logo": the logo as a widget of its own
const unsigned int kThingThree = 0x0D27E835u;       ///< a "3" as a widget of its own ("09set_char")
const unsigned int kThingArt = 0x00006894u;         ///< "art": the ice-mountain art (in some menus, the frame too)
const unsigned int kThingArtRight = 0x0832D0CEu;    ///< the menus' ice art, right part (kThingIceLeft: left part)
const unsigned int kThingDashH = 0x05C5DE78u;       ///< "horizontal dash": the menu's rules (they stay with it)
const unsigned int kThingDashV = 0x0E75F658u;       ///< "vertical dash"

const sSpot kSpots[] = {
    {"title", 1, "the title's backdrop: the sky and both halves of the ice art",
     {{kScreenTitle, kThingBackground, kWayStretch, kWayStretch},
      {kScreenTitle, kThingIceLeft, kWayStretch, kWayStretch},
      {kScreenTitle, kThingIceRight, kWayStretch, kWayStretch}}},
    {"snow", 0, "the front end's flying snowflakes (snowanim, the menu transition's sweep and its white wipe)",
     {{kScreenSnowAnim, 0, kWaySpread, kWayStretch},
      {kScreenTransition, 0, kWaySpread, kWayStretch}}},
    {"femenu", 0, "the menus' frame at the window's edges (the \"3\", the bars, the panel, the top line, the logo, "
     "the title) and their ice-mountain backdrop stretched", {{0, 0, 0, 0}}},
};

/** The widgets whose draws note their name at any depth (GfxUiMarkParts): the menu frame's and the backdrop's. */
const unsigned int kMarked[] = {kThingFrame, kThingTopLine, kThingLogo, kThingThree, kThingArt, kThingBackground,
                                kThingIceLeft, kThingArtRight, kThingDashH, kThingDashV};

enum {
    kNumSpots = sizeof kSpots / sizeof kSpots[0],
    kFillTexels = 64,           ///< overlay.cpp's fill rule: fewer texels across, spread kFillStretch times or more
    kFillStretch = 4,
    kSpotFeMenu = 2             ///< kSpots' femenu
};

unsigned char sOn[kNumSpots];   ///< per spot: 0 off, 1 on, 2 on as cover
int sAny;                       ///< 1 when a spot is on
unsigned int sGen;              ///< the settings' generation read
unsigned int sWarned = ~0u;     ///< the generation an unknown name was logged for
int sRead;

/** The number at the start of @p text (0: none; as atoi, which the game's types keep out of this unit). */
int Number(const char* text)
{
    int n = 0;
    while (*text >= '0' && *text <= '9')
        n = n * 10 + (*text++ - '0');
    return n;
}

/** Reads ui_stretch (and ui, classic) into sOn; logs the spots on when they change. */
void ReadSpots()
{
    unsigned char on[kNumSpots] = {0};
    int classic = Number(PlatSetting("classic")) != 0;
    if (!classic && !strcmp(PlatSetting("ui"), "native")) {
        char buf[256];
        snprintf(buf, sizeof buf, "%s", PlatSetting("ui_stretch"));
        for (char* tok = buf; tok;) {
            char* next = strchr(tok, ',');
            if (next)
                *next++ = 0;
            while (*tok == ' ' || *tok == '\t')
                tok++;
            for (size_t n = strlen(tok); n && (tok[n - 1] == ' ' || tok[n - 1] == '\t');)
                tok[--n] = 0;
            char* way = strchr(tok, ':');
            if (way)
                *way++ = 0;
            int known = !*tok || !strcmp(tok, "none");
            for (int i = 0; i < kNumSpots; i++)
                if (!strcmp(tok, kSpots[i].mName)) {
                    on[i] = way && !strcmp(way, "cover") && kSpots[i].mCover ? 2 : 1;
                    known = 1;
                }
            if (!known && sGen != sWarned)
                HostLog("ui", "ui_stretch: no spot \"%s\" (spots: title, title:cover, snow, femenu)", tok);
            tok = next;
        }
        sWarned = sGen;
    }
    if (sRead && !memcmp(on, sOn, sizeof on))
        return;
    memcpy(sOn, on, sizeof on);
    GfxUiMarkParts(kMarked, on[kSpotFeMenu] ? (int)(sizeof kMarked / sizeof kMarked[0]) : 0);
    sAny = 0;
    for (int i = 0; i < kNumSpots; i++) {
        sAny |= on[i] != 0;
        if (on[i])
            HostLog("ui", "stretch spot %s%s: %s", kSpots[i].mName, on[i] == 2 ? " (cover)" : "", kSpots[i].mWhat);
    }
    if (!sAny)
        HostLog("ui", "stretch spots: none (ui_stretch \"%s\"%s)", PlatSetting("ui_stretch"),
                classic ? ", classic" : "");
    sRead = 1;
}

/** The way draws of tag @p t leave the native layout (eSpotWay), @p fill: a fill's way, else a sprite's. */
int WayOf(const sGfxUiTag* t, int fill)
{
    if (!t || !t->mScreenHash)
        return kWayNative;
    for (int i = 0; i < kNumSpots; i++) {
        if (!sOn[i])
            continue;
        for (const sSpotPart* p = kSpots[i].mParts; p->mScreen; p++) {
            if (p->mScreen != t->mScreenHash || (p->mThing && p->mThing != t->mThingHash))
                continue;
            int way = fill ? p->mFills : p->mSprites;
            return way == kWayStretch && sOn[i] == 2 ? kWayCover : way;
        }
    }
    return kWayNative;
}

} // namespace

/**
 * Round S11: the stretch spots on (ui_stretch) take their parts' 2D draws out of the native layout: each gets
 * kGfxOverlayStretch, kGfxOverlayCover or kGfxOverlaySpread (with its centre's x / 640 in mOverlayMix), whatever
 * class overlay.cpp gave it (centred, a screen-wide fill or image). Runs after the grouping and before extendEdges,
 * which then adds no strips to them.
 */
void cPCGraphicsMan::stretchSpots()
{
    if (!sRead || sGen != PlatSettingsGeneration()) {
        sGen = PlatSettingsGeneration();
        ReadSpots();
    }
    if (!sAny)
        return;
    if (sOn[kSpotFeMenu])
        menuFrame();
    const float w = (float)kGfxScreenWidth;
    for (int i = 0; i < mList.mNumDraws; i++) {
        sGfxDraw& d = mList.mDraws[i];
        const sGfxUiTag* t = GfxUiTag(d.mUiTag);
        if (d.mOverlay == kGfxOverlayNone || !t || !t->mScreenHash || d.mNumVertices <= 0)
            continue;
        float x0 = 1e9f, x1 = -1e9f, u0 = 1e9f, u1 = -1e9f;
        for (int k = 0; k < d.mNumVertices; k++) {
            const sGfxVertex& v = mList.mVertices[d.mFirstVertex + k];
            float vw = v.mW > 1e-6f ? v.mW : 1e-6f;
            float px = (v.mX / vw + 1.0f) * (w * 0.5f);
            x0 = px < x0 ? px : x0, x1 = px > x1 ? px : x1;
            u0 = v.mU < u0 ? v.mU : u0, u1 = v.mU > u1 ? v.mU : u1;
        }
        int tex = d.mState.mTexture;
        float texels = validTexture(tex) ? (u1 - u0) * mTextures[tex].mWidth : 0.0f;
        int fill = texels < kFillTexels && x1 - x0 >= kFillStretch * texels;
        int way = WayOf(t, fill);
        if (way == kWayNative)
            continue;
        d.mOverlay = (unsigned char)way;
        d.mOverlayTo = kGfxOverlayNone;
        d.mOverlayMix = way == kWaySpread ? (x0 + x1) * 0.5f / w : 0.0f;
    }
}

namespace {

/** Round S12: a draw of the menu frame (menuFrame): its box in the layout and the edge each of its ends goes to. */
struct sFramePart {
    int mDraw;
    unsigned int mScreen;
    float mX0, mY0, mX1, mY1;
    int mFill;                  ///< a fill (else a sprite)
    int mRigid;                 ///< moved whole: a sprite, or a narrow fill clear of the edges
    int mLogo;                  ///< the logo (a sprite of the top line, or "ssx3logo")
    float mMix;                 ///< kGfxWarpSpread: the centre x / 640 of the part it keeps its place with
    unsigned char mEdge[2];     ///< eGfxWarpEdge of its left and right ends
};

enum {
    kMaxFrameScreens = 8,
    kMaxFrameParts = 64,
    kNarrow = 80,               ///< a fill narrower than this along an edge is a bar: moved whole, not stretched
    kAbut = 4,                  ///< a part within this of an anchored one's end continues it
    kBridgeAt = 12,             ///< a sprite continuing an anchored part: the column this far in is stretched
    kTitleX0 = 60,              ///< the title slot (the screen's name, right of the top line's dot at x 54 .. 58):
    kTitleX1 = 400,             ///< text drawn within x 60 .. 400, y 34 .. 66 of the layout
    kTitleY0 = 34,
    kTitleY1 = 66,
    kThreeWide = 120            ///< an unmarked sprite this wide running off the top of a frame screen is a "3"
};

sFramePart sParts[kMaxFrameParts];
int* sParent;                   ///< sliceDraw's new draws: the draw each follows
int sMaxParent;
int sPiecesFrom;                ///< menuFrame: the first piece's place in the list (0: none this frame)

/** The edge of a part centred at @p cx: the left or right third's, else the centred layout's. */
unsigned char ThirdEdge(float cx)
{
    const float third = kGfxScreenWidth / 3.0f;
    return cx < third ? kGfxWarpLeft : cx > 2.0f * third ? kGfxWarpRight : kGfxWarpCentre;
}

/** 1 when part @p q's box meets x @p x0 .. @p x1 (give or take kAbut) on rows @p y0 .. @p y1. */
int Overlap(const sFramePart& q, float x0, float x1, float y0, float y1)
{
    return q.mX0 - kAbut <= x1 && q.mX1 + kAbut >= x0 && q.mY0 < y1 && q.mY1 > y0;
}

/** The rigid part of @p p's screen, off the centred layout, at @p p's end @p x on its rows (an index), or -1. */
int RigidAt(const sFramePart* parts, int numParts, const sFramePart& p, float x)
{
    for (int b = 0; b < numParts; b++) {
        const sFramePart& q = parts[b];
        if (&q != &p && q.mRigid && q.mScreen == p.mScreen && q.mEdge[0] != kGfxWarpCentre
            && Overlap(q, x, x, p.mY0, p.mY1))
            return b;
    }
    return -1;
}

/**
 * The vertices @p v (@p n, an axis-aligned quad's triangles, box x @p x0 .. @p x1) cut to the columns @p xl ..
 * @p xr, into @p out: each vertex moves to its side's column, with the colour and texture coordinates of the quad
 * there (interpolated along its row).
 */
void SliceQuad(const sGfxVertex* v, int n, float x0, float x1, float xl, float xr, sGfxVertex* out)
{
    const float w = (float)kGfxScreenWidth, h = (float)kGfxScreenHeight;
    for (int k = 0; k < n; k++) {
        const sGfxVertex& a = v[k];
        float aw = a.mW > 1e-6f ? a.mW : 1e-6f;
        float ax = (a.mX / aw + 1.0f) * (w * 0.5f), ay = (1.0f - a.mY / aw) * (h * 0.5f);
        int atLeft = ax - x0 < x1 - ax;
        int best = -1;                          // the vertex across the quad on the same row
        float bestDy = 1e9f;
        for (int m = 0; m < n; m++) {
            const sGfxVertex& b = v[m];
            float bw = b.mW > 1e-6f ? b.mW : 1e-6f;
            float bx = (b.mX / bw + 1.0f) * (w * 0.5f), by = (1.0f - b.mY / bw) * (h * 0.5f);
            float dy = by > ay ? by - ay : ay - by;
            if ((bx - x0 < x1 - bx) != atLeft && dy < bestDy)
                best = m, bestDy = dy;
        }
        const sGfxVertex& l = atLeft || best < 0 ? a : v[best];
        const sGfxVertex& r = atLeft && best >= 0 ? v[best] : a;
        float x = atLeft ? xl : xr, t = (x - x0) / (x1 - x0);
        sGfxVertex& o = out[k];
        o = a;
        o.mU = l.mU + t * (r.mU - l.mU);
        o.mV = l.mV + t * (r.mV - l.mV);
        o.mR = (unsigned char)(l.mR + t * (r.mR - l.mR) + 0.5f);
        o.mG = (unsigned char)(l.mG + t * (r.mG - l.mG) + 0.5f);
        o.mB = (unsigned char)(l.mB + t * (r.mB - l.mB) + 0.5f);
        o.mA = (unsigned char)(l.mA + t * (r.mA - l.mA) + 0.5f);
        o.mX = (x / (w * 0.5f) - 1.0f) * aw;
    }
}

/**
 * Sets draw @p d's way: the knots @p xa (at edge @p ea) and @p xb (at @p eb); @p mix: kGfxWarpSpread's centre
 * x / 640; both centred: as it was.
 */
void SetWarp(sGfxDraw& d, float xa, unsigned char ea, float xb, unsigned char eb, float mix)
{
    if (ea == kGfxWarpCentre && eb == kGfxWarpCentre)
        return;
    d.mOverlay = kGfxOverlayWarp;
    d.mOverlayTo = kGfxOverlayNone, d.mOverlayMix = mix;
    d.mWarpX[0] = xa, d.mWarpX[1] = xb > xa + 1.0f ? xb : xa + 1.0f;
    d.mWarpEdge[0] = ea, d.mWarpEdge[1] = eb;
}

} // namespace

/**
 * Round S12: draw @p index (an axis-aligned quad, box x cuts[0] .. cuts[@p pieces]) becomes @p pieces draws, piece
 * k from cuts[k] to cuts[k + 1] with its knots there at edges @p edges[2k], [2k + 1] (SetWarp). The new draws are
 * appended (menuFrame puts each after the draw it was cut from).
 */
void cPCGraphicsMan::sliceDraw(int index, const float* cuts, const unsigned char* edges, int pieces)
{
    sGfxDraw d = mList.mDraws[index];
    sGfxVertex v[6];
    if (d.mNumVertices != 6)
        return;
    memcpy(v, mList.mVertices + d.mFirstVertex, sizeof v);
    float x0 = cuts[0], x1 = cuts[pieces];
    for (int k = 0; k < pieces; k++) {
        sGfxVertex* out = mList.mVertices + mList.mDraws[index].mFirstVertex;
        if (k) {
            if (mList.mNumDraws >= sMaxParent) {
                int* p = new int[mList.mNumDraws * 2 + 64];
                if (sParent)
                    memcpy(p, sParent, sizeof(int) * sMaxParent);
                delete[] sParent;
                sParent = p, sMaxParent = mList.mNumDraws * 2 + 64;
            }
            out = GfxDrawListAdd(&mList, d.mState, d.mNumVertices, d.mSortState, d.mSortView);
            if (!out)
                return;
            sGfxDraw& s = mList.mDraws[mList.mNumDraws - 1];
            s = d;
            s.mFirstVertex = (int)(out - mList.mVertices);
            sParent[mList.mNumDraws - 1] = index;
        }
        SliceQuad(v, 6, x0, x1, cuts[k], cuts[k + 1], out);
        sGfxDraw& s = k ? mList.mDraws[mList.mNumDraws - 1] : mList.mDraws[index];
        SetWarp(s, cuts[k], edges[2 * k], cuts[k + 1], edges[2 * k + 1], 0.0f);
    }
}

/**
 * Round S12, spot femenu: the front end's menu frame on a picture wider than 4:3. The menus that share it (the main
 * menu and its submenus: the screens with the frame widget, kThingFrame, at any depth) keep their content centred;
 * the frame goes to the window's edges:
 * - its sprites (the "3", the corner, the logo) move whole to the edge of the third they are in (the middle third:
 *   centred); a wide sprite of an unmarked widget running off the top in an outer third is a "3" too (Sound
 *   Options' "3" has a widget of its own);
 * - its fills along an edge: narrow ones (the left bar, the top line's end) move whole; wide ones (the description
 *   panel, the bottom bar's strip) reach from that edge to their far end, which stays centred;
 * - a centred part that continues an anchored one (abutting it on the same rows) follows it at that end: the top
 *   line runs to the logo (a fill: stretched); the bottom bar (a sprite: its swoosh stays with the button help) keeps
 *   its start beside the corner and a column of its own stretched between (sliceDraw);
 * - the screen's title (text in the title slot, by the dot) moves with the left edge;
 * - the backdrop ("bg", "art") is stretched across the window, as the title's.
 * At 4:3 nothing changes (the native layout, byte for byte).
 */
void cPCGraphicsMan::menuFrame()
{
    const float w = (float)kGfxScreenWidth, h = (float)kGfxScreenHeight;
    if (GfxDisplayAspect() < 4.0f / 3.0f + 1e-3f)
        return;
    unsigned int screens[kMaxFrameScreens];
    int numScreens = 0, numParts = 0, numDraws = mList.mNumDraws;
    for (int i = 0; i < numDraws; i++) {
        const sGfxUiTag* t = GfxUiTag(mList.mDraws[i].mUiTag);
        if (mList.mDraws[i].mUiPart != kThingFrame || !t || !t->mScreenHash)
            continue;
        int k = 0;
        while (k < numScreens && screens[k] != t->mScreenHash)
            k++;
        if (k == numScreens && numScreens < kMaxFrameScreens)
            screens[numScreens++] = t->mScreenHash;
    }
    if (!numScreens)
        return;
    for (int i = 0; i < numDraws; i++) {
        sGfxDraw& d = mList.mDraws[i];
        const sGfxUiTag* t = GfxUiTag(d.mUiTag);
        if ((d.mOverlay != kGfxOverlayCentre && d.mOverlay != kGfxOverlayImage && d.mOverlay != kGfxOverlayFull)
            || !t || !t->mScreenHash
            || t->mScreenHash == kScreenSnowAnim || t->mScreenHash == kScreenTransition || d.mNumVertices <= 0)
            continue;
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, u0 = 1e9f, u1 = -1e9f;
        for (int k = 0; k < d.mNumVertices; k++) {
            const sGfxVertex& v = mList.mVertices[d.mFirstVertex + k];
            float vw = v.mW > 1e-6f ? v.mW : 1e-6f;
            float px = (v.mX / vw + 1.0f) * (w * 0.5f), py = (1.0f - v.mY / vw) * (h * 0.5f);
            x0 = px < x0 ? px : x0, x1 = px > x1 ? px : x1, y0 = py < y0 ? py : y0, y1 = py > y1 ? py : y1;
            u0 = v.mU < u0 ? v.mU : u0, u1 = v.mU > u1 ? v.mU : u1;
        }
        int tex = d.mState.mTexture;
        float texels = validTexture(tex) ? (u1 - u0) * mTextures[tex].mWidth : 0.0f;
        int fill = texels < kFillTexels && x1 - x0 >= kFillStretch * texels;
        int inFrame = 0;
        for (int k = 0; k < numScreens; k++)
            inFrame |= screens[k] == t->mScreenHash;
        unsigned int part = inFrame ? d.mUiPart : 0u;
        if (inFrame && !part && !fill && y0 < 0.0f && x1 - x0 >= kThreeWide && d.mOverlay < kGfxOverlayStretch
            && ThirdEdge((x0 + x1) * 0.5f) != kGfxWarpCentre)
            part = kThingThree;                 // a "3" of its own widget, running off the top (Sound Options')
        if (part == kThingBackground || part == kThingArt || part == kThingIceLeft || part == kThingArtRight) {
            if (fill || y1 - y0 >= h * 0.4f) {  // the backdrop (its fills and its art), as the title's
                d.mOverlay = kGfxOverlayStretch;
                d.mOverlayTo = kGfxOverlayNone, d.mOverlayMix = 0.0f;
            }
            continue;
        }
        if (part == kThingFrame || part == kThingTopLine || part == kThingLogo || part == kThingThree) {
            if (numParts == kMaxFrameParts)
                continue;
            sFramePart& p = sParts[numParts++];
            p.mDraw = i, p.mScreen = t->mScreenHash, p.mFill = fill, p.mMix = 0.0f;
            p.mX0 = x0, p.mY0 = y0, p.mX1 = x1, p.mY1 = y1;
            p.mRigid = !fill || (x1 - x0 < kNarrow && x0 > 1.5f && x1 < w - 1.5f);
            p.mLogo = !fill && (part == kThingTopLine || part == kThingLogo);
            p.mEdge[0] = p.mEdge[1] = p.mRigid ? ThirdEdge((x0 + x1) * 0.5f) : kGfxWarpCentre;
            continue;
        }
        if (part || fill || d.mOverlay == kGfxOverlayFull || x0 < kTitleX0 || x1 > kTitleX1 || y0 < kTitleY0
            || y1 > kTitleY1)
            continue;
        SetWarp(d, x0, kGfxWarpLeft, x1, kGfxWarpLeft, 0.0f);   // the screen's title, beside the dot
    }
    for (int a = 0; a < numParts; a++) {        // the logo keeps its place on the stretched backdrop ...
        sFramePart& p = sParts[a];
        if (!p.mLogo || p.mEdge[0] != kGfxWarpRight)
            continue;
        int onThree = 0;                        // ... unless it lies on a "3" at the right edge
        for (int b = 0; b < numParts; b++)
            onThree |= b != a && sParts[b].mScreen == p.mScreen && !sParts[b].mFill && !sParts[b].mLogo
                       && sParts[b].mEdge[0] == kGfxWarpRight && Overlap(sParts[b], p.mX0, p.mX1, p.mY0, p.mY1);
        if (!onThree)
            p.mEdge[0] = p.mEdge[1] = kGfxWarpSpread, p.mMix = (p.mX0 + p.mX1) * 0.5f / w;
    }
    for (int a = 0; a < numParts; a++) {        // a fill's ends: at the edge it touches, else with a rigid part there
        sFramePart& p = sParts[a];
        if (p.mRigid)
            continue;
        int touchL = p.mX0 <= 1.5f, touchR = p.mX1 >= w - 1.5f, narrow = p.mX1 - p.mX0 < kNarrow;
        for (int end = 0; end < 2; end++) {
            float x = end ? p.mX1 : p.mX0;
            int b = touchL && !end ? -1 : touchR && end ? -1 : RigidAt(sParts, numParts, p, x);
            unsigned char e = touchL && !end ? kGfxWarpLeft : touchR && end ? kGfxWarpRight
                            : b >= 0 ? sParts[b].mEdge[0] : narrow && touchL ? kGfxWarpLeft
                            : narrow && touchR ? kGfxWarpRight : kGfxWarpCentre;
            p.mEdge[end] = e;
            if (b >= 0 && e == kGfxWarpSpread)
                p.mMix = sParts[b].mMix;
        }
    }
    for (int a = 0; a < numParts; a++) {        // a centred sprite continuing an anchored one: bridged (below)
        sFramePart& p = sParts[a];
        if (p.mFill || p.mEdge[0] != kGfxWarpCentre || p.mEdge[1] != kGfxWarpCentre)
            continue;
        for (int b = 0; b < numParts; b++) {
            const sFramePart& q = sParts[b];
            if (b == a || q.mScreen != p.mScreen || q.mFill || q.mEdge[0] != q.mEdge[1] || q.mY0 >= p.mY1
                || q.mY1 <= p.mY0)
                continue;
            if (q.mEdge[0] == kGfxWarpLeft && p.mX0 >= q.mX1 - kAbut && p.mX0 <= q.mX1 + kAbut)
                p.mEdge[0] = kGfxWarpLeft;
            if (q.mEdge[1] == kGfxWarpRight && p.mX1 >= q.mX0 - kAbut && p.mX1 <= q.mX0 + kAbut)
                p.mEdge[1] = kGfxWarpRight;
        }
    }
    for (int a = 0; a < numParts; a++) {
        const sFramePart& p = sParts[a];
        int bridge = !p.mFill && p.mEdge[0] != p.mEdge[1] && p.mX1 - p.mX0 > 4 * kBridgeAt
                     && (p.mEdge[0] == kGfxWarpCentre || p.mEdge[1] == kGfxWarpCentre);
        if (bridge && p.mEdge[1] == kGfxWarpCentre) {           // its start with the anchored part, then a column
            float cuts[4] = {p.mX0, p.mX0 + kBridgeAt, p.mX0 + kBridgeAt + 1.0f, p.mX1};
            unsigned char edges[6] = {kGfxWarpLeft, kGfxWarpLeft, kGfxWarpLeft, kGfxWarpCentre, kGfxWarpCentre,
                                      kGfxWarpCentre};
            sliceDraw(p.mDraw, cuts, edges, 3);
        } else if (bridge && p.mEdge[0] == kGfxWarpCentre) {    // ... the same toward the right edge
            float cuts[4] = {p.mX0, p.mX1 - kBridgeAt - 1.0f, p.mX1 - kBridgeAt, p.mX1};
            unsigned char edges[6] = {kGfxWarpCentre, kGfxWarpCentre, kGfxWarpCentre, kGfxWarpRight, kGfxWarpRight,
                                      kGfxWarpRight};
            sliceDraw(p.mDraw, cuts, edges, 3);
        } else if (p.mEdge[0] == kGfxWarpCentre && p.mEdge[1] == kGfxWarpCentre) {
            if (mList.mDraws[p.mDraw].mOverlay == kGfxOverlayFull)  // a piece of a screen-wide set (wideParts)
                mList.mDraws[p.mDraw].mOverlay = kGfxOverlayCentre;
        } else      // (sliceDraw may move the list: the draw is looked up after it)
            SetWarp(mList.mDraws[p.mDraw], p.mX0, p.mEdge[0], p.mX1, p.mEdge[1], p.mMix);
    }
    sPiecesFrom = mList.mNumDraws > numDraws ? numDraws : 0;
}

/**
 * Round S12: the pieces menuFrame cut (appended at the list's end) move to just after the draws they were cut from,
 * in the PS2's order. Runs after the 2D log (overlay.cpp's items still name the draws by their places).
 */
void cPCGraphicsMan::placePieces()
{
    int numDraws = sPiecesFrom;
    sPiecesFrom = 0;
    if (!numDraws || mList.mNumDraws <= numDraws)
        return;
    static sGfxDraw* sOrder;                    // the draws again, each piece after the draw it was cut from
    static int sMaxOrder;
    if (sMaxOrder < mList.mNumDraws) {
        delete[] sOrder;
        sMaxOrder = mList.mNumDraws * 2;
        sOrder = new sGfxDraw[sMaxOrder];
    }
    int o = 0;
    for (int i = 0; i < numDraws; i++) {
        sOrder[o++] = mList.mDraws[i];
        for (int k = numDraws; k < mList.mNumDraws; k++)
            if (sParent[k] == i)
                sOrder[o++] = mList.mDraws[k];
    }
    memcpy(mList.mDraws, sOrder, sizeof(sGfxDraw) * o);
}
