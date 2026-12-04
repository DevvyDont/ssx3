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
    sSpotPart mParts[5];        ///< ended by a part with mScreen 0
};

/** The screens' and widgets' hash names (tHashName32_getHashValue of the names; unknown names: the hash alone). */
const unsigned int kScreenTitle = 0x03DB0B45u;      ///< "06title" (cFEStateTitle's screen)
const unsigned int kScreenSnowAnim = 0x056D8BBDu;   ///< "snowanim" (cFEStateBackground: the drifting snowflakes)
const unsigned int kScreenTransition = 0x05AFE15Eu; ///< "transition" (cFEStateTransition: the sweep between menus)
const unsigned int kThingBackground = 0x00000687u;  ///< "bg": the title's sky, two gradient fills
const unsigned int kThingIceLeft = 0x08FD646Eu;     ///< the title's ice art, left half (box -84 .. 412)
const unsigned int kThingIceRight = 0x0302644Eu;    ///< ... right half (316 .. 716)

const sSpot kSpots[] = {
    {"title", 1, "the title's backdrop: the sky and both halves of the ice art",
     {{kScreenTitle, kThingBackground, kWayStretch, kWayStretch},
      {kScreenTitle, kThingIceLeft, kWayStretch, kWayStretch},
      {kScreenTitle, kThingIceRight, kWayStretch, kWayStretch}}},
    {"snow", 0, "the front end's flying snowflakes (snowanim, the menu transition's sweep and its white wipe)",
     {{kScreenSnowAnim, 0, kWaySpread, kWayStretch},
      {kScreenTransition, 0, kWaySpread, kWayStretch}}},
};

enum {
    kNumSpots = sizeof kSpots / sizeof kSpots[0],
    kFillTexels = 64,           ///< overlay.cpp's fill rule: fewer texels across, spread kFillStretch times or more
    kFillStretch = 4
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
                HostLog("ui", "ui_stretch: no spot \"%s\" (spots: title, title:cover, snow)", tok);
            tok = next;
        }
        sWarned = sGen;
    }
    if (sRead && !memcmp(on, sOn, sizeof on))
        return;
    memcpy(sOn, on, sizeof on);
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
