/**
 * @file uigroups.cpp
 * Round S10: which piece of the game's UI each 2D draw belongs to, for the native (unstretched) 2D layout.
 *
 * The game draws its UI from one traversal: cUIEngine::render2D -> cUIStateStack::render2D (each visible cUIState
 * of mStack, then of mExplicitStack) -> cUIState::onRender2D (each visible cUIScreen's root cUIGroup, or a state's
 * own drawing: the race HUD) -> cUIGroup::render2D (each visible child cUIThing, recursing through groups). The host
 * replaces the two traversal functions (host/replaced_functions.txt) with copies of the game's that also note, for
 * every draw made inside them, the state drawing (and whether it is an explicit one: the HUD and the states that
 * live with it) and the top-level thing (the child of a screen's root group) the draw comes from. Draws made outside
 * the traversal (fades, loading screens, movies) have no tag.
 *
 * cPCGraphicsMan::classifyOverlay groups the frame's 2D draws by these tags (overlay.cpp's rules) so a widget's
 * parts (a panel and its text) move as one.
 *
 * Round U1: the race HUD (cOVStateHUD1P) draws itself, with no widgets: its draws also note the HUD element (its
 * layout entry, tHUDDef) whose position the HUD read last (hudmotion.cpp), so each element is one group with a fixed
 * edge.
 *
 * Round S11: a widget's tag also carries its screen's hash name (cUIThing::mpScreen's header), the key of the stretch
 * spots (stretchspots.cpp): the front end's states have no hash names of their own.
 *
 * Round S12: a draw also notes the innermost of a few marked widgets (GfxUiMarkParts) it is made in, at any depth
 * (sGfxDraw::mUiPart, beside the tag, so the grouping by tags is unchanged): the menu frame of spot femenu, which
 * some screens nest inside their art.
 *
 * Round S13: SSX3_UI_TREE=N logs the tree drawn every N frames (states, then each visible widget by depth: its hash
 * name, its screen's, its position) and makes every widget a marked one, so the UI log names each draw's innermost
 * widget (finding a screen's parts: the MComm frame's, stretchspots.cpp pauseFrame).
 */

// The game's declarations, seen as the game's host units see them (host_compile.py: -DSKIP_ASM -DHOST).
#define SKIP_ASM 1
#define HOST 1
#include "gfxdraw.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ui/uistatestack.h"
#include "ui/uistate.h"
#include "ui/uithing.h"
#include "ui/uigroup.h"
#include "ui/uiscreen.h"
#pragma clang diagnostic pop
#include "../plat/hostlog.h"

extern "C" void PcTracksHudRender(cUIState* state);    // pc/tracks/race.cpp: an imported track's lap texts
extern "C" void PcNetHudRender(cUIState* state);       // pc/net/notice.cpp: an online race's RECONNECTING...
extern "C" void PcCtmCoopHudRender(cUIState* state);   // pc/ctm/coop.cpp: a co-op career's cards and notices (K13)
extern "C" void PcCtmMissionHudBank(cUIState* state, int on);  // pc/ctm/coopmission.cpp: the shown rider's challenge
extern "C" void PcCtmCoopHudBank(cUIState* state, int on); // pc/ctm/coophud.cpp: what the co-op HUD takes the place of
extern "C" void PcNetHudUnder(cUIState* state);        // pc/net/spectate.cpp: nametags, under the HUD
extern "C" void PcNetSpectateRender(cUIState* state);  // pc/net/spectate.cpp: the spectate prompt
extern "C" void PcNetFreeRidePromptRender(cUIState* state);    // pc/net/frprompt.cpp: a finish zone's reset prompt
extern "C" float PcNetUiFade(const void* state, unsigned int hash);  // pc/net/pause.cpp: the online pause's fade

enum {
    kMaxUiTags = 1024,          ///< distinct (state, thing) pairs in one frame; later ones share the last
    kMaxUiMotions = 64          ///< round Q1: flyouts in one frame; later ones share the last
};

static sGfxUiTag sTags[kMaxUiTags];
static int sNumTags;
static sGfxUiTag sNow;          ///< the traversal's position now (mState 0: outside it)
static int sNowIndex = -1;      ///< sNow's index in sTags; -1: not interned yet (or no tag)
static int sGroupDepth;         ///< cUIGroup::render2D nesting (1: a screen's root group, or a group drawn alone)
static char sMotionKeys[kMaxUiMotions];     ///< round Q1: a flyout's key is the address of its byte here
static int sNumMotions;         ///< this frame's flyouts
static int sInMotion;           ///< 1 between GfxUiMotionBegin and GfxUiMotionEnd
static sGfxUiTag sBeforeMotion; ///< the traversal's position GfxUiMotionEnd goes back to
static unsigned int sMarked[16];    ///< round S12: the marked widgets' hash names (GfxUiMarkParts)
static int sNumMarked;
static unsigned int sPart;          ///< round S12: the innermost marked widget being drawn now (0: none)
static int sTreeEvery = -1;         ///< round S13: SSX3_UI_TREE=N, the UI tree logged every N frames (0: never)
static int sTreeFrame;              ///< round S13: frames since the first (GfxUiFrameReset)
static int sTreeNow;                ///< round S13: 1 while this frame's tree is logged

/** Notes a new traversal position: the next draw interns it. */
/** Round S11: the hash name of the screen widget @p thing belongs to (its header's first word), or 0. */
static unsigned int ScreenHash(const cUIThing* thing)
{
    const cUIScreen* screen = thing->mpScreen;
    return screen && screen->mpScreenHeader ? *(const unsigned int*)screen->mpScreenHeader : 0u;
}

static void SetNow(const void* state, unsigned int stateHash, int isExplicit, const void* thing, unsigned int hash,
                   unsigned int screenHash)
{
    sNow.mState = state;
    sNow.mScreenHash = screenHash;
    sNow.mStateHash = stateHash;
    sNow.mExplicit = isExplicit;
    sNow.mThing = thing;
    sNow.mThingHash = hash;
    sNow.mMotion.mMotion = 0;
    sNow.mElement.mDef = 0;
    sNow.mWorld = 0;
    sNowIndex = -1;
}

void GfxUiHudElementSet(const sGfxUiElement& e)
{
    if (sNow.mElement.mDef == e.mDef)
        return;
    sNow.mElement = e;
    sNowIndex = -1;
}

sGfxUiElement GfxUiHudElementGet()
{
    return sNow.mElement;
}

int GfxUiMotionBegin(int key, float blend, float dx, float dy)
{
    if (key < 0 || key >= sNumMotions)
        key = sNumMotions < kMaxUiMotions ? sNumMotions++ : kMaxUiMotions - 1;
    if (!sInMotion)
        sBeforeMotion = sNow;
    sInMotion = 1;
    sNow.mThing = &sMotionKeys[key];
    sNow.mThingHash = 0;
    sNow.mScreenHash = 0;
    sNow.mMotion.mMotion = 1;
    sNow.mMotion.mBlend = blend, sNow.mMotion.mDx = dx, sNow.mMotion.mDy = dy;
    sNowIndex = -1;
    return key;
}

void GfxUiMotionEnd()
{
    if (!sInMotion)
        return;
    sNow = sBeforeMotion;
    sInMotion = 0;
    sNowIndex = -1;
}

int GfxUiCurrentTag()
{
    if (!sNow.mState && !sNow.mThing)
        return -1;
    if (sNowIndex >= 0)
        return sNowIndex;
    for (int i = sNumTags - 1; i >= 0; i--) {
        const sGfxUiTag& t = sTags[i];
        if (t.mState == sNow.mState && t.mThing == sNow.mThing && t.mExplicit == sNow.mExplicit
            && t.mElement.mDef == sNow.mElement.mDef)
            return sNowIndex = i;
    }
    if (sNumTags == kMaxUiTags)
        return sNowIndex = kMaxUiTags - 1;
    sTags[sNumTags] = sNow;
    return sNowIndex = sNumTags++;
}

void GfxUiMarkParts(const unsigned int* hashes, int count)
{
    sNumMarked = 0;
    for (int i = 0; i < count && sNumMarked < (int)(sizeof sMarked / sizeof sMarked[0]); i++)
        sMarked[sNumMarked++] = hashes[i];
}

unsigned int GfxUiCurrentPart()
{
    return sPart;
}

/** Round S12: @p hash when it names a marked widget (GfxUiMarkParts), else 0. */
static unsigned int Marked(unsigned int hash)
{
    if (sTreeEvery > 0)                 // round S13: SSX3_UI_TREE: every widget names its draws (mUiPart)
        return hash;
    for (int i = 0; i < sNumMarked; i++)
        if (sMarked[i] == hash)
            return hash;
    return 0u;
}

const sGfxUiTag* GfxUiTag(int index)
{
    return index >= 0 && index < sNumTags ? &sTags[index] : 0;
}

void GfxUiFrameReset()
{
    if (sTreeEvery < 0) {
        const char* every = GfxGetEnv("SSX3_UI_TREE");
        sTreeEvery = 0;
        while (every && *every >= '0' && *every <= '9')
            sTreeEvery = sTreeEvery * 10 + (*every++ - '0');
    }
    sTreeFrame++;
    sTreeNow = sTreeEvery > 0 && sTreeFrame % sTreeEvery == 0;
    if (sTreeNow)
        HostLog("ui", "tree: frame %d", sTreeFrame);
    sNumTags = 0;
    sNumMotions = 0;
    sNowIndex = -1;
}

/**
 * Round N3L: @p state's turn for the marks placed from the 3D world (an online race's nametags: pc/net/spectate.cpp
 * PcNetHudUnder, once a frame before the first state drawn), under a tag of their own (sGfxUiTag::mWorld) that no
 * draw of the UI shares: the native 2D layout keeps them in the 4:3 layout, centred, where the world's points are,
 * and clips them at the picture's edges rather than the 4:3 area's (overlay.cpp, kGfxOverlayWorld). The traversal's
 * position goes back to what it was.
 */
static void WorldMarks(cUIState* state)
{
    static char sWorldKey;      ///< the world tag's key (sGfxUiTag::mThing): its address
    const sGfxUiTag saved = sNow;
    SetNow(0, 0, 0, &sWorldKey, 0, 0);
    sNow.mWorld = 1;
    PcNetHudUnder(state);
    sNow = saved;
    sNowIndex = -1;
}

/**
 * Replaces the game's cUIStateStack::render2D (ui/uistatestack, 100% matched there): the same traversal (the visible
 * states of the main list, then of the explicit list, each through its slot-15 onRender2D), noting the state each
 * draw comes from.
 */
void cUIStateStack::render2D()
{
    cList* lists[2] = {&mStack, &mExplicitStack};
    for (int l = 0; l < 2; l++) {
        cUIState* n = (cUIState*)lists[l]->first();
        if (!n)
            continue;
        do {
            if ((n->mAttrState >> 3) & 1) {
                WorldMarks(n);                              // an online race's nametags, before the HUD's tag
                SetNow(n, (unsigned int)n->mHashName, l, 0, 0, 0);
                sGroupDepth = 0;
                if (sTreeNow)
                    HostLog("ui", "tree state %08x%s", (unsigned int)n->mHashName, l ? " (explicit)" : "");
                const float fade = PcNetUiFade(n, (unsigned int)n->mHashName);  // 1 but under an online pause
                if (fade < 1.0f)
                    GfxUiFadeBegin(fade);
                PcCtmMissionHudBank(n, 1);                  // a co-op career's HUD: the shown rider's challenge (K10b)
                PcCtmCoopHudBank(n, 1);
                n->onRender2D();
                PcCtmCoopHudBank(n, 0);
                PcCtmMissionHudBank(n, 0);
                if (fade < 1.0f)
                    GfxUiFadeEnd();
                PcTracksHudRender(n);                       // after the HUD, as its own draws (pc/tracks)
                PcNetHudRender(n);                          // and an online race's notice (pc/net, round N3E)
                PcNetSpectateRender(n);                     // and its spectate prompt (pc/net, round N3H)
                PcNetFreeRidePromptRender(n);               // and a free ride's reset prompt (pc/net, round FZ)
                PcCtmCoopHudRender(n);                      // and a co-op career's cards, notices (pc/ctm, K9, K13)
                SetNow(0, 0, 0, 0, 0, 0);
            }
            n = (cUIState*)n->mpNext;
        } while (!n->isSentinel());
    }
}

/**
 * Replaces the game's cUIGroup::render2D (ui/uigroup, 100% matched there): draws the group's visible children at
 * the group's position plus (@p x, @p y). The outermost group drawn (a screen's root group) notes each child as the
 * top-level thing its draws belong to; nested groups keep their top-level thing. Round S12: a marked child (and its
 * subtree) is the part its draws note, until a marked widget inside it.
 */
void cUIGroup::render2D(float x, float y)
{
    cUIThing* n = (cUIThing*)mList.first();
    if (!n)
        return;
    sGfxUiTag saved = sNow;
    unsigned int part = sGroupDepth == 0 ? 0u : sPart;
    int outer = sGroupDepth == 0;
    sGroupDepth++;
    do {
        if (n->mAttr.isVisible()) {
            if (outer)
                SetNow(saved.mState, saved.mStateHash, saved.mExplicit, n, (unsigned int)n->mHashName, ScreenHash(n));
            unsigned int marked = Marked((unsigned int)n->mHashName);   // round S12: the innermost marked widget
            if (sTreeNow)
                HostLog("ui", "tree %*s%08x screen %08x at %.0f,%.0f", 2 * sGroupDepth, "",
                        (unsigned int)n->mHashName, ScreenHash(n), mPosition.x + x, mPosition.y + y);
            sPart = marked ? marked : part;
            n->render2D(mPosition.x + x, mPosition.y + y);
        }
        n = (cUIThing*)n->mpNext;
    } while (!((cListNode*)n)->isSentinel());
    sPart = part;
    sGroupDepth--;
    if (outer)
        SetNow(saved.mState, saved.mStateHash, saved.mExplicit, saved.mThing, saved.mThingHash, saved.mScreenHash);
}
