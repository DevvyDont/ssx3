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
 *
 * Round S13, spot `pause` (pauseFrame): the MComm frame (the race's pause menu, its pages and the career MComm) at the
 * window's edges. Its bars are cut at seams in their plain columns: each side of a seam goes to its edge at its own
 * shape and the seam's one column is stretched across the gap (seamDraw); the readout and the ice mountain go to the
 * right edge whole; the snowflakes spread; the page (the menu and its panel, the description, the button help) stays
 * centred with its panel running to the left edge, or with `pause:edges` hangs from the window's left edge whole.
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
    const char* mAlt;           ///< `NAME:ALT` (0: none): title's "cover" (its stretched parts cover), pause's "edges"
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
// Round S13: the MComm frame, the screen of explicit state 0x29, drawn under every MComm page (pause, career).
const unsigned int kScreenMComm = 0x0CEE25E5u;      ///< the frame's screen
const unsigned int kScreenMCommSnow = 0x08D850C1u;  ///< its drifting snowflakes (20 sprites of texture 1599)
const unsigned int kThingMCommBars = 0x000076A1u;   ///< the bars (texture 1605: the top edge, the top bar with the
                                                    ///< readout's housing, the bottom bar; 3 pieces each) and the
                                                    ///< readout's signal bars (texture 1599)
const unsigned int kThingMCommPanel = 0x0B5245F4u;  ///< the bottom panel: a light fill and a dark one (the diagonal)
const unsigned int kThingMCommReadout = 0x093E3FD4u;    ///< the readout's target icon and temperature
// its "bg" (kThingBackground): the gradient fill, the ice mountain (kThingIceLeft, texture 1603, x 319 .. 815) and
// the "MCOMM" watermark (0x03A64367, texture 1604)

const sSpot kSpots[] = {
    {"title", "cover", "the title's backdrop: the sky and both halves of the ice art",
     {{kScreenTitle, kThingBackground, kWayStretch, kWayStretch},
      {kScreenTitle, kThingIceLeft, kWayStretch, kWayStretch},
      {kScreenTitle, kThingIceRight, kWayStretch, kWayStretch}}},
    {"snow", 0, "the front end's flying snowflakes (snowanim, the menu transition's sweep and its white wipe)",
     {{kScreenSnowAnim, 0, kWaySpread, kWayStretch},
      {kScreenTransition, 0, kWaySpread, kWayStretch}}},
    {"femenu", 0, "the menus' frame at the window's edges (the \"3\", the bars, the panel, the top line, the logo, "
     "the title) and their ice-mountain backdrop stretched", {{0, 0, 0, 0}}},
    {"pause", "edges", "the MComm frame (pause, career MComm) at the window's edges: its bars, the readout and the "
     "ice mountain; the page centred with its panel to the left edge (pause:edges: the page against the left edge)",
     {{0, 0, 0, 0}}},
};

/** The widgets whose draws note their name at any depth (GfxUiMarkParts): the menu frame's and the backdrop's. */
const unsigned int kMarked[] = {kThingFrame, kThingTopLine, kThingLogo, kThingThree, kThingArt, kThingBackground,
                                kThingIceLeft, kThingArtRight, kThingDashH, kThingDashV};

enum {
    kNumSpots = sizeof kSpots / sizeof kSpots[0],
    kFillTexels = 64,           ///< overlay.cpp's fill rule: fewer texels across, spread kFillStretch times or more
    kFillStretch = 4,
    kSpotFeMenu = 2,            ///< kSpots' femenu
    kSpotPause = 3              ///< round S13: kSpots' pause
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
                    on[i] = way && kSpots[i].mAlt && !strcmp(way, kSpots[i].mAlt) ? 2 : 1;
                    known = 1;
                }
            if (!known && sGen != sWarned)
                HostLog("ui", "ui_stretch: no spot \"%s\" (spots: title, title:cover, snow, femenu, pause, "
                        "pause:edges)", tok);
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
            HostLog("ui", "stretch spot %s%s%s: %s", kSpots[i].mName, on[i] == 2 ? ":" : "",
                    on[i] == 2 ? kSpots[i].mAlt : "", kSpots[i].mWhat);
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
    if (sOn[kSpotPause])
        pauseFrame(sOn[kSpotPause] == 2);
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

namespace {

/** Round S13: the layout x of vertex @p v. */
float LayoutX(const sGfxVertex& v)
{
    float vw = v.mW > 1e-6f ? v.mW : 1e-6f;
    return (v.mX / vw + 1.0f) * (kGfxScreenWidth * 0.5f);
}

/** Round S13: the vertex @p t of the way from @p a to @p b (every attribute linear: 2D draws have one w). */
sGfxVertex Between(const sGfxVertex& a, const sGfxVertex& b, float t)
{
    sGfxVertex o;
    o.mX = a.mX + t * (b.mX - a.mX), o.mY = a.mY + t * (b.mY - a.mY);
    o.mZ = a.mZ + t * (b.mZ - a.mZ), o.mW = a.mW + t * (b.mW - a.mW);
    o.mU = a.mU + t * (b.mU - a.mU), o.mV = a.mV + t * (b.mV - a.mV);
    o.mR = (unsigned char)(a.mR + t * (b.mR - a.mR) + 0.5f);
    o.mG = (unsigned char)(a.mG + t * (b.mG - a.mG) + 0.5f);
    o.mB = (unsigned char)(a.mB + t * (b.mB - a.mB) + 0.5f);
    o.mA = (unsigned char)(a.mA + t * (b.mA - a.mA) + 0.5f);
    return o;
}

/**
 * Round S13: the triangles @p v (@p n vertices, a list) cut to the columns @p lo .. @p hi of the layout, into @p out
 * (room for 3 @p n); returns the vertices written. Each triangle is clipped by the two lines and fanned again.
 */
int ClipColumns(const sGfxVertex* v, int n, float lo, float hi, sGfxVertex* out)
{
    int m = 0;
    for (int t = 0; t + 2 < n; t += 3) {
        sGfxVertex a[8], b[8];
        int na = 3;
        a[0] = v[t], a[1] = v[t + 1], a[2] = v[t + 2];
        for (int side = 0; side < 2 && na; side++) {    // x >= lo, then x <= hi
            int nb = 0;
            for (int k = 0; k < na; k++) {
                const sGfxVertex& p = a[k];
                const sGfxVertex& q = a[(k + 1) % na];
                float dp = side ? hi - LayoutX(p) : LayoutX(p) - lo;
                float dq = side ? hi - LayoutX(q) : LayoutX(q) - lo;
                if (dp >= 0.0f)
                    b[nb++] = p;
                if ((dp >= 0.0f) != (dq >= 0.0f))
                    b[nb++] = Between(p, q, dp / (dp - dq));
            }
            memcpy(a, b, sizeof(sGfxVertex) * nb);
            na = nb;
        }
        for (int k = 1; k + 1 < na; k++)
            out[m++] = a[0], out[m++] = a[k], out[m++] = a[k + 1];
    }
    return m;
}

/** Round S13: draw @p d drawn through the knots @p xa at edge @p ea and @p xb at @p eb (kGfxOverlayWarp, always). */
void SetKnots(sGfxDraw& d, float xa, unsigned char ea, float xb, unsigned char eb)
{
    d.mOverlay = kGfxOverlayWarp;
    d.mOverlayTo = kGfxOverlayNone, d.mOverlayMix = 0.0f;
    d.mWarpX[0] = xa, d.mWarpX[1] = xb > xa + 1.0f ? xb : xa + 1.0f;
    d.mWarpEdge[0] = ea, d.mWarpEdge[1] = eb;
}

/**
 * Round S13: 1 when a page under the MComm frame drawn within x @p x0 .. @p x1 is a dialog (Restart's, Quit's): a box
 * centred on the screen, clear of its sides. pause:edges keeps dialogs centred.
 */
int Dialog(float x0, float x1)
{
    const float w = (float)kGfxScreenWidth;
    float mid = (x0 + x1) * 0.5f - w * 0.5f;
    return x0 > 40.0f && x1 < w - 40.0f && mid < 24.0f && mid > -24.0f;
}

/** Round S13: draw @p d moved whole to edge @p e (its 4:3 layout against it). */
void SetEdge(sGfxDraw& d, unsigned char e)
{
    SetKnots(d, 0.0f, e, 1.0f, e);
}

} // namespace

/**
 * Round S13: draw @p index across seams: @p numSeams columns of the layout at x @p seams[k] .. seams[k] + 1
 * (ascending), the parts between them at edges @p edges[0 .. numSeams] (left of the first seam: edges[0]). Each part
 * goes to its edge at its own shape, each seam's column is stretched from the edge before it to the edge after it (so
 * the draw stays in one piece across the gap). A draw within one part is only moved; one across seams is clipped into
 * new draws (appended; placePieces puts them in its place) and keeps no vertices itself. Seams between parts at one
 * edge are no seams.
 */
void cPCGraphicsMan::seamDraw(int index, const float* seams, const unsigned char* edges, int numSeams)
{
    float cut[8];
    unsigned char edge[9];
    int n = 0;
    edge[0] = edges[0];
    for (int k = 0; k < numSeams && n < 8; k++)
        if (edges[k + 1] != edge[n])
            cut[n] = seams[k], edge[++n] = edges[k + 1];
    sGfxDraw d = mList.mDraws[index];
    float x0 = 1e9f, x1 = -1e9f;
    for (int k = 0; k < d.mNumVertices; k++) {
        float x = LayoutX(mList.mVertices[d.mFirstVertex + k]);
        x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1;
    }
    int first = 0, last = 2 * n;                // the parts it meets: 2k the part after seam k - 1, 2k + 1 seam k
    while (first < 2 * n && x0 >= (first & 1 ? cut[first / 2] + 1.0f : cut[first / 2]))
        first++;
    while (last > 0 && x1 <= (last & 1 ? cut[last / 2] : cut[(last - 1) / 2] + 1.0f))
        last--;
    if (first >= last || d.mNumVertices % 3) {  // in one part (or not triangles): moved
        int p = first < last ? first : last;
        if (p & 1)
            SetKnots(mList.mDraws[index], cut[p / 2], edge[p / 2], cut[p / 2] + 1.0f, edge[p / 2 + 1]);
        else
            SetEdge(mList.mDraws[index], edge[p / 2]);
        return;
    }
    static sGfxVertex* sSource;                 // the draw's vertices (the list's may move as pieces are added)
    static int sMaxSource;
    if (sMaxSource < d.mNumVertices) {
        delete[] sSource;
        sMaxSource = d.mNumVertices * 2;
        sSource = new sGfxVertex[sMaxSource];
    }
    memcpy(sSource, mList.mVertices + d.mFirstVertex, sizeof(sGfxVertex) * d.mNumVertices);
    mList.mDraws[index].mNumVertices = 0;
    for (int p = first; p <= last; p++) {
        float lo = p == 0 ? -1e6f : p & 1 ? cut[p / 2] : cut[p / 2 - 1] + 1.0f;
        float hi = p == 2 * n ? 1e6f : p & 1 ? cut[p / 2] + 1.0f : cut[p / 2];
        if (mList.mNumDraws >= sMaxParent) {
            int* grown = new int[mList.mNumDraws * 2 + 64];
            if (sParent)
                memcpy(grown, sParent, sizeof(int) * sMaxParent);
            delete[] sParent;
            sParent = grown, sMaxParent = mList.mNumDraws * 2 + 64;
        }
        sGfxVertex* out = GfxDrawListAdd(&mList, d.mState, 3 * d.mNumVertices, d.mSortState, d.mSortView);
        if (!out)
            return;
        sGfxDraw& s = mList.mDraws[mList.mNumDraws - 1];
        int at = (int)(out - mList.mVertices);
        s = d;
        s.mFirstVertex = at;
        s.mNumVertices = ClipColumns(sSource, d.mNumVertices, lo, hi, out);
        sParent[mList.mNumDraws - 1] = index;
        if (p & 1)
            SetKnots(s, lo, edge[p / 2], hi, edge[p / 2 + 1]);
        else
            SetEdge(s, edge[p / 2]);
    }
}

/**
 * Round S13, spot pause: the MComm frame (kScreenMComm, under the race's pause menu, its pages and dialogs, and the
 * career MComm) on a picture wider than 4:3. Its parts, by widget:
 * - the bars (kThingMCommBars): the top ones cut at a seam in their plain columns (x 200): the left end (its notch at
 *   x 61 .. 78) at the left edge, the rest (the step at 371 .. 388, the readout's housing) at the right edge; the
 *   bottom bar at seams 100 and 560: its ends at the window's edges, its middle (the notches at 169 .. 188 under the
 *   menu's white bar and at 454 .. 473 under the button help) with the page; the signal bars at the right edge;
 * - the bottom panel's fills (kThingMCommPanel) at the same seams: the light one from the left edge, the dark one
 *   with its diagonal under the button help, to the right edge;
 * - the readout (kThingMCommReadout), the ice mountain and the "MCOMM" watermark (the frame's "bg" sprites) at the
 *   right edge whole; the gradient fill stays across the picture; the snowflakes (kScreenMCommSnow) spread;
 * - the page (every other screen drawn with it): centred, native; a tall fill reaching the screen's left edge (the
 *   pause menu's panel) is cut at a seam at x 1 and runs to the window's left edge; a widget with a low fill reaching
 *   it (a page's title: "Audio", "Options") goes to the left edge whole. With @p edges (pause:edges), a page with
 *   such a part hangs from the window's left edge whole, and the bottom bar's middle with it.
 * At 4:3 nothing changes (the native layout, byte for byte).
 */
void cPCGraphicsMan::pauseFrame(int edges)
{
    const float w = (float)kGfxScreenWidth;
    if (GfxDisplayAspect() < 4.0f / 3.0f + 1e-3f)
        return;
    enum { kMaxThings = 32, kMaxPages = 8 };
    const void* things[kMaxThings];             // the page's widgets (top level) and their boxes: a low one reaching
    float thingBox[kMaxThings][4];              // the screen's left edge is a page's title
    unsigned int pages[kMaxPages];              // the page screens drawn and their boxes
    float pageBox[kMaxPages][2];
    int numThings = 0, numPages = 0, up = 0, numDraws = mList.mNumDraws;
    unsigned char page = kGfxWarpCentre;        // pause:edges: where the page's parts under the frame go
    for (int pass = 0; pass < 2; pass++) {
        if (pass == 1 && !up)
            return;
        for (int k = 0; pass == 1 && edges && k < numPages; k++)
            if (!Dialog(pageBox[k][0], pageBox[k][1]))
                page = kGfxWarpLeft;
        for (int i = 0; i < numDraws; i++) {
            sGfxDraw& d = mList.mDraws[i];
            const sGfxUiTag* t = GfxUiTag(d.mUiTag);
            if (d.mOverlay == kGfxOverlayNone || !t || !t->mScreenHash || d.mNumVertices <= 0)
                continue;
            float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, u0 = 1e9f, u1 = -1e9f;
            for (int k = 0; k < d.mNumVertices; k++) {
                const sGfxVertex& v = mList.mVertices[d.mFirstVertex + k];
                float vw = v.mW > 1e-6f ? v.mW : 1e-6f;
                float px = (v.mX / vw + 1.0f) * (w * 0.5f), py = (1.0f - v.mY / vw) * (kGfxScreenHeight * 0.5f);
                x0 = px < x0 ? px : x0, x1 = px > x1 ? px : x1, y0 = py < y0 ? py : y0, y1 = py > y1 ? py : y1;
                u0 = v.mU < u0 ? v.mU : u0, u1 = v.mU > u1 ? v.mU : u1;
            }
            int tex = d.mState.mTexture;
            float texels = validTexture(tex) ? (u1 - u0) * mTextures[tex].mWidth : 0.0f;
            int fill = texels < kFillTexels && x1 - x0 >= kFillStretch * texels;
            int frame = t->mScreenHash == kScreenMComm || t->mScreenHash == kScreenMCommSnow;
            int edgeFill = !frame && fill && x0 <= 1.0f && x1 - x0 >= kNarrow && x1 < w - 1.5f;  // at the left edge
            if (pass == 0) {                    // is the frame up; the page's parts at the left edge; its box
                up |= t->mScreenHash == kScreenMComm;
                int k = 0;
                while (!frame && k < numThings && things[k] != t->mThing)
                    k++;
                if (!frame && k == numThings && numThings < kMaxThings)
                    things[numThings++] = t->mThing, thingBox[k][0] = x0, thingBox[k][1] = y0, thingBox[k][2] = x1,
                    thingBox[k][3] = y1;
                else if (!frame && k < numThings) {
                    float* b = thingBox[k];
                    b[0] = x0 < b[0] ? x0 : b[0], b[1] = y0 < b[1] ? y0 : b[1];
                    b[2] = x1 > b[2] ? x1 : b[2], b[3] = y1 > b[3] ? y1 : b[3];
                }
                k = 0;
                while (!frame && k < numPages && pages[k] != t->mScreenHash)
                    k++;
                if (!frame && k == numPages && numPages < kMaxPages)
                    pages[numPages++] = t->mScreenHash, pageBox[k][0] = x0, pageBox[k][1] = x1;
                else if (!frame && k < numPages)
                    pageBox[k][0] = x0 < pageBox[k][0] ? x0 : pageBox[k][0],
                    pageBox[k][1] = x1 > pageBox[k][1] ? x1 : pageBox[k][1];
                continue;
            }
            int dialog = 0;                     // this draw's page is a dialog: it stays centred
            for (int k = 0; k < numPages && !frame; k++)
                if (pages[k] == t->mScreenHash)
                    dialog = Dialog(pageBox[k][0], pageBox[k][1]);
            const unsigned char here = dialog ? kGfxWarpCentre : page;  // this page draw's edge
            if (t->mScreenHash == kScreenMCommSnow) {           // the snowflakes: spread, each at its own size
                d.mOverlay = kGfxOverlaySpread;
                d.mOverlayTo = kGfxOverlayNone, d.mOverlayMix = (x0 + x1) * 0.5f / w;
            } else if (t->mScreenHash == kScreenMComm) {
                if (t->mThingHash == kThingBackground ? !fill : t->mThingHash == kThingMCommReadout)
                    SetEdge(d, kGfxWarpRight);  // the mountain, the watermark; the readout
                else if (t->mThingHash == kThingMCommBars && y1 <= 100.0f) {
                    const float seam = 200.0f;
                    const unsigned char e[2] = {kGfxWarpLeft, kGfxWarpRight};
                    seamDraw(i, &seam, e, 1);
                } else if (t->mThingHash == kThingMCommBars || t->mThingHash == kThingMCommPanel) {
                    const float seams[2] = {100.0f, 560.0f};
                    const unsigned char e[3] = {kGfxWarpLeft, page, kGfxWarpRight};
                    seamDraw(i, seams, e, 2);
                }
            } else {                            // the page
                int title = 0;                  // a low widget reaching the screen's left edge (Audio's line)
                for (int k = 0; k < numThings; k++)
                    title |= things[k] == t->mThing && thingBox[k][0] <= 1.0f && thingBox[k][2] < w - 1.5f
                             && thingBox[k][2] - thingBox[k][0] >= kNarrow && thingBox[k][3] - thingBox[k][1] < 100.0f;
                if (title)
                    SetEdge(d, kGfxWarpLeft);
                else if (edgeFill) {            // the menu's panel: from the window's left edge
                    const float seam = 0.0f;
                    const unsigned char e[2] = {kGfxWarpLeft, here};
                    seamDraw(i, &seam, e, 1);
                } else if (here != kGfxWarpCentre)
                    SetEdge(d, here);
            }
        }
    }
    if (numDraws < mList.mNumDraws && !sPiecesFrom)
        sPiecesFrom = numDraws;
}
