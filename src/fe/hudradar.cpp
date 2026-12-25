#include "common.h"
#include "be/beintoption.h"
#include "render/font.h"
#include "ui/uiengine.h"
#include "ui/uifontinterface.h"
#include "bx/math3d.h"
#include "bx/bxstring.h"
#include "main/gamemode.h"
#include "ui/uiscrollbar.h"
#include "ui/uitext.h"
#include "ui/uiscreen.h"
#include "fe/keyboardpopup.h"
#include "fe/ovstate.h"
#include "render/2drender.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "pc_hook.h"
#include "fe/hudradar.h"
#include "fe/ovstatetrophy.h"
#include "be/beintnetwork.h"
#include "fe/ovstateprofile.h"
#include "render/ps2graphicsman.h"
#include "be/beintnewrace.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "bx/bxutil.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "fe/messagecenter.h"
#include "libc.h"

//100%
INCLUDE_ASM("fe/hudradar", __9cHUDRadar);
#ifdef SKIP_ASM
/**
 * Constructs a course-progress tracker, the 0x3C-byte object at +0x8 of each cOVStateHUD1P panel.
 *
 * Lays it out over the whole 640 x 480 screen with calcLayout and
 * counts the instance in cHUDRadar::instanceCount (_$_9cHUDRadar drops the count). Both cOVStateHUD1P
 * constructors build their two mRiderInfo members' radars with it.
 */
cHUDRadar::cHUDRadar()
{
    tRect screenRect;
    screenRect.X = 0.0f;
    screenRect.Y = 0.0f;
    screenRect.W = 640.0f;
    screenRect.H = 480.0f;
    calcLayout(&screenRect, &screenRect);
    cHUDRadar::instanceCount++;
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", _$_9cHUDRadar);
#ifdef SKIP_ASM
/**
 * Destroys a course-progress tracker: drops the instance count cHUDRadar::instanceCount.
 *
 * When the last tracker goes, cHUDRadar::texturesLoadedFlag is cleared so the next layout (cHUDRadar::init) looks the
 * icon textures and the font up again. It is the only slot of cHUDRadar_vtbl (+0xC); cOVStateHUD1P's destructor runs
 * it for the panels' trackers.
 */
cHUDRadar::~cHUDRadar()
{
    int n = cHUDRadar::instanceCount - 1;
    cHUDRadar::instanceCount = n;
    if (n == 0) {
        cHUDRadar::texturesLoadedFlag = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", init__9cHUDRadarP5tRectT1);
#ifdef SKIP_ASM
extern "C" void calcLayout__9cHUDRadarP5tRectT1(cHUDRadar* self, tRect* a, tRect* r);
extern "C" int getElementByHashname__14cUITextureBankUi(void* bank, int name);
extern cFont* cHUDRadar_font;
struct sTex_20EB50 {
    int name;
    int f4;
    int f8;
    int handle;
};
extern sTex_20EB50 cHUDRadar_textureTable[];

/**
 * Lays out a course-progress tracker in a screen rectangle, loading the shared icons and font first when needed.
 *
 * On the first call after the last tracker was destroyed (cHUDRadar::texturesLoadedFlag clear) it looks up the 11 icon
 * records of cHUDRadar_textureTable (name hash, width, height, texture) in the UI texture bank (SSXApp->Game->UI +
 * 0x58, cUITextureBank::getElementByHashname) and the "fefont" font in the UI's font bank
 * (cUIFontInterface::getFontByHashName on UI + 0x8) into cHUDRadar_font, and sets cHUDRadar::texturesLoadedFlag. Then
 * cHUDRadar::calcLayout does the layout. cOVStateHUD1P::onCreateScreen calls it for both
 * panels' trackers.
 *
 * @param screenRect  the screen bounds (the HUD passes 0, 0, 640, 480); not used beyond being passed on
 * @param area  the rectangle (x, y, w, h) the tracker fills
 */
void cHUDRadar::init(tRect* screenRect, tRect* area)
{
    if (cHUDRadar::texturesLoadedFlag == 0) {
        cUIEngine* res = SSXApp->Game->UI;
        int i;
        for (i = 0; i < 11; i++) {
            cHUDRadar_textureTable[i].handle = getElementByHashname__14cUITextureBankUi(&res->mTextureBank, cHUDRadar_textureTable[i].name);
        }
        cUIFontInterface* bank = res->mpFontInterface;
        cHUDRadar_font = bank->getFontByHashName(GetHashValue32("fefont"));
        cHUDRadar::texturesLoadedFlag = 1;
    }
    calcLayout(screenRect, area);
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", calcLayout__9cHUDRadarP5tRectT1);
#ifdef SKIP_ASM
// cHUDRadar_textureTable is the 11-entry texture table (size 0xB0); this float sits at +0x48 inside it.
extern float cHUDRadar_textureTable_f[] __asm__("cHUDRadar_textureTable");


/**
 * Computes a course-progress tracker's screen layout from the rectangle it is drawn in.
 *
 * h is the height of the percentage text (the shared font's MaxCharHeight * BaseScale.y * 0.6667 once loaded, else 30)
 * and m the arrow icon's height (record 4 of cHUDRadar_textureTable). It stores the text position (+0x0, +0x4) at the bottom centre
 * of @p area, the top y (+0x8), the bottom of the bar area above the text and the bottom arrow row (+0xC, again at +0x18),
 * the centre x (+0x10), the bar top below the top arrow row (+0x14 = y + m), the pixels per course distance unit for
 * the single-player bar (+0x1C = (+0xC - +0x8 - m) / 10000, the window being 10000 units long), the rectangle itself
 * (+0x20..+0x2C) and its height / 10000 for the split-screen bar (+0x30).
 *
 * @param screenRect  the screen bounds; not used
 * @param area  the rectangle (x, y, w, h)
 */
void cHUDRadar::calcLayout(tRect* screenRect, tRect* area)
{
    float textHeight;
    if (cHUDRadar::texturesLoadedFlag != 0) {
        cFont* tex = cHUDRadar_font;
        textHeight = (float)tex->MaxCharHeight * tex->BaseScale.y * 0.6667f;
    } else {
        textHeight = 30.0f;
    }
    float arrowHeight = cHUDRadar_textureTable_f[72 / 4];
    unk_000 = t2Vector(area->X + area->W * 0.5f, (area->Y + area->H) - textHeight);
    unk_008 = area->Y;
    unk_00C = area->Y + area->H - textHeight - arrowHeight;
    unk_010 = area->X + area->W * 0.5f;
    unk_014 = area->Y + arrowHeight;
    unk_018 = unk_00C;
    unk_01C = (unk_00C - unk_008 - arrowHeight) * 0.0001f;
    unk_020 = *area;
    unk_030 = (unk_020).H * 0.0001f;
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", updateRadarRiders);
#ifdef SKIP_ASM
/**
 * Updates every rider's course progress for the trackers.
 *
 * When course data is loaded (cHUDRadar_mpRadarHeader) it runs updateRadarRider for each rider of the race
 * (SSXApp->Game->AI, NumberOfRidersAllocated), clears that rider's mReset in cHUDRadar_riderSlots and finally clears
 * cHUDRadar::ridersResetFlag so the trackers may draw.
 * cOVStateHUD1P::onUpdate calls it.
 */
extern "C" void updateRadarRiders(void)
{
    if (cHUDRadar_mpRadarHeader != 0) {
        cAI* race = SSXApp->Game->AI;
        int i;
        for (i = 0; i < race->NumberOfRidersAllocated; i++) {
            updateRadarRider(i);
            cHUDRadar_riderSlots[i].mReset = 0;
        }
        cHUDRadar::ridersResetFlag = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", renderTracker__9cHUDRadarP6cRider);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The render device's 2D state block (as in fe/ovstatehud and render/lightman).
struct sGs_EDA0 {
    unsigned int w0;
    unsigned int f4_0 : 2;
    unsigned int f4_2 : 5;
    unsigned int f4_7 : 5;
    unsigned int f4_12 : 8;
    unsigned int f4_20 : 2;
    unsigned int f4_22 : 1;
    unsigned int f4_23 : 2;
    unsigned int f4_25 : 7;
    int w8;
    unsigned int wC;
    unsigned int f10 : 16;
    unsigned int f10hi : 16;
    // Replace the bits under mask (bits 5..9 of word 8 = the primitive/alpha mode).
    void SetBits(int mask, int bits) { int w = w8 & ~mask; w8 = w | bits; }
    void SetPrim(int t) { SetBits(0x3E0, t << 5); }
};


struct sVert_EDA0 {
    float u, v, q, f0C;
    int r, g, b, a;
    t4Vector pos;
    sVert_EDA0() {}
};

// GrMan's current draw state by bit field, and a push of a copy of it (cGraphicsMan's draw-state stack).
static inline sGs_EDA0* drawState_EDA0() { return (sGs_EDA0*)GrMan->m_pCurrentDrawState; }
static inline void pushDrawState_EDA0(cPS2GraphicsMan* graphicsMan)
{
    graphicsMan->m_pCurrentDrawState[1] = graphicsMan->m_pCurrentDrawState[0];
    graphicsMan->m_pCurrentDrawState++;
}
extern sGs_EDA0 sDrawState_s_defaultDrawState_EDA0 __asm__("sDrawState_s_defaultDrawState");

// The rider's cBeing interface (rider + 0x6C0), slots in the prototype's order (as in seg/seg_1FBE38).
struct t4Vector;
struct sTex_EDA0 {
    int handle;     // 0x00
    char pad4[8];
    int GetHandle() { return handle; }
    float v0;       // 0x0C
    float u0;       // 0x10
    float u1;       // 0x14
    float v1;       // 0x18
};
// Trophy-room icon table (cHUDRadar::init loads the textures): name hash, icon size, texture.
struct sIcon_EDA0 {
    int name;
    float w;
    float h;
    sTex_EDA0* tex;
};
extern sIcon_EDA0 cHUDRadar_textureTable_EDA0[] __asm__("cHUDRadar_textureTable");


struct sMarker_EDA0 {
    int type;
    float dist;
};

struct sColour_EDA0 {
    float r, g, b, a;
};
struct sV2_EDA0 {
    float x, y;
};
struct sFont_EDA0 {
    char pad0[0x28];
    sV2_EDA0 scale;     // 0x28
    float f30;          // 0x30
    float f34;          // 0x34
    float f38;          // 0x38
    float f3C;          // 0x3C
    sColour_EDA0 color; // 0x40
    sColour_EDA0 color2; // 0x50
    // Written through float pointers: typed member stores (f38 = f30 * sx) leave the global font
    // pointer cached across them, where the target reloads it (96.7%).
    void SetScale(float sx, float sy)
    {
        *(float*)((char*)this + 0x38) = *(float*)((char*)this + 0x30) * sx;
        *(float*)((char*)this + 0x3C) = *(float*)((char*)this + 0x34) * sy;
    }
};
extern sFont_EDA0* D_004A2764_EDA0 __asm__("cHUDRadar_font");
extern int cHUDRadar_renderTracker_textColourInitFlag;
extern int cHUDRadar_renderTracker_shadowColourInitFlag;
extern int D_004A4EC8;
extern sColour_EDA0 cHUDRadar_renderTracker_textColour;
extern sColour_EDA0 cHUDRadar_renderTracker_shadowColour;
extern sV2_EDA0 D_004A4EC0;


// The race (SSXApp->0x84->0xC; as in seg/seg_1FBE38): rider objects at 0x28, rider count at 0x78.
static inline float limitStep_EDA0(float v, float prev, float lim)
{
    float dd = v - prev;
    if (dd > lim)
        v = prev + lim;
    else if (dd < -lim)
        v = prev - lim;
    return v;
}


/**
 * Draws the single-player course-progress tracker for @p rider: a vertical bar over the 10000-unit stretch of course
 * around the rider, with every racer, the course markers and the percentage done.
 *
 * It draws nothing until the progress table has been updated (cHUDRadar::ridersResetFlag clear), while the tracker is
 * off (cHUDRadar::showRadarFlag, cHUDRadar::ShowRadar), without a rider or without course data. The viewer is the
 * rider's AI index (the cBeing at rider + 0x6C0). First each racer's lateral offset from the viewer (its slot position
 * minus the viewer's, clamped to +-2000) is smoothed into the slot (+0x10), moving at most 46.3 per frame unless the
 * slot is invalid, and all slots are invalidated when the viewer changed since the last draw (+0x34). The drawing runs
 * inside cPS2GraphicsMan::PushView and a pushed draw state reset to sDrawState_s_defaultDrawState with an identity view
 * (cPS2GraphicsMan::SetView1):
 * - "%d%%" of the course done (distance / mCourseLength), centred at the text position
 *   (cFont::centertext) in the shared font at 0.6667 scale, white with a black shadow offset by (2, 2);
 * - an arrow (icon 4) at the top for each racer ahead of the window and at the bottom for each one behind it, shifted
 *   sideways by -offset * 0.005;
 * - the bar (icon 0, 11 px wide), cut where the window passes the start or the finish, and a red untextured strip over
 *   the part done;
 * - each racer inside the window (plus a 20 px margin) at its distance, shifted sideways by its offset and clipped to
 *   the bar with matching uvs: the viewer icon 1, humans icon 3, AI racers icon 2 (layers 12, 13, 14);
 * - the course markers (cHUDRadar::markerTable: type and distance pairs) inside the window as icon 5 + type, except
 * type 1 when bit
 *   9 of D_005308D0 is set and GameModeMan + 0x88 is nonzero.
 *
 * Each quad goes through cPS2GraphicsMan::RenderTriStrip (GrMan's virtual slot 70) with its layer in bits 5-9 of the
 * draw state's word 2. Finally the state and view are popped and the viewer is kept in +0x34. cOVStateHUD1P_onRender2D
 * calls it with the panel's tracker when fewer than two players play.
 *
 * @param rider  the rider the panel follows (the cBeing at +0x6C0 gives its AI index)
 */
void cHUDRadar::renderTracker(cRider* rider)
{
    if (cHUDRadar::ridersResetFlag != 0)
        return;
    if (cHUDRadar::showRadarFlag == 0)
        return;
    if (((char*)rider) == 0)
        return;
    sMarker_EDA0* markers = (sMarker_EDA0*)cHUDRadar::markerTable;
    sRadarHeader* course = cHUDRadar_mpRadarHeader;
    if (course == 0)
        return;
    int me = rider->getAIIndex();
    cAI* race = SSXApp->Game->AI;
    float myDist = cHUDRadar_riderSlots[me].mDistance;
    float myPos = cHUDRadar_riderSlots[me].mLateralPos;
    int n = race->NumberOfRidersAllocated;
    for (int i = 0; i < 6; i++) {
        if (unk_034 != me)
            cHUDRadar_riderSlots[i].mRelLateralValid = 0;
        if (i < n) {
            float d = cHUDRadar_riderSlots[i].mLateralPos - myPos;
            if (d < -2000.0f)
                d = -2000.0f;
            else if (d > 2000.0f)
                d = 2000.0f;
            if (cHUDRadar_riderSlots[i].mRelLateralValid != 0)
                d = limitStep_EDA0(d, cHUDRadar_riderSlots[i].mRelLateralPos, 46.2963f);
            cHUDRadar_riderSlots[i].mRelLateralPos = d;
            cHUDRadar_riderSlots[i].mRelLateralValid = 1;
        }
    }
    sVert_EDA0 verts[4];
    for (int i = 0; i < 4; i++) {
        verts[i].r = 0x80;
        verts[i].g = 0x80;
        verts[i].b = 0x80;
        verts[i].a = 0x80;
        verts[i].q = 1.0f;
    }
    GrMan->PushView();
    pushDrawState_EDA0(GrMan);
    *drawState_EDA0() = sDrawState_s_defaultDrawState_EDA0;
    drawState_EDA0()->f4_23 = 2;
    drawState_EDA0()->f4_20 = 0;
    drawState_EDA0()->f4_12 = 20;
    drawState_EDA0()->f4_2 = 5;
    GrMan->SetView1(t4mat_Identity);

    float lo = myDist - 5000.0f;
    float hi = lo + 10000.0f;
    float frac = cHUDRadar_riderSlots[me].mDistance / course->mCourseLength;
    if (cHUDRadar_renderTracker_textColourInitFlag == 0) {
        cHUDRadar_renderTracker_textColour.r = 1.0f;
        cHUDRadar_renderTracker_textColour.g = 1.0f;
        cHUDRadar_renderTracker_textColour.b = 1.0f;
        cHUDRadar_renderTracker_textColour.a = 1.0f;
        cHUDRadar_renderTracker_textColourInitFlag = 1;
    }
    if (cHUDRadar_renderTracker_shadowColourInitFlag == 0) {
        cHUDRadar_renderTracker_shadowColour.r = 1.0f;
        cHUDRadar_renderTracker_shadowColour.g = 0.0f;
        cHUDRadar_renderTracker_shadowColour.b = 0.0f;
        cHUDRadar_renderTracker_shadowColour.a = 0.0f;
        cHUDRadar_renderTracker_shadowColourInitFlag = 1;
    }
    if (D_004A4EC8 == 0) {
        D_004A4EC0.x = 2.0f;
        D_004A4EC0.y = 2.0f;
        D_004A4EC8 = 1;
    }
    char buf[16];
    sprintf(buf, "%d%%", (int)(frac * 100.0f + 0.5f));
    D_004A2764_EDA0->color = cHUDRadar_renderTracker_textColour;
    D_004A2764_EDA0->SetScale(0.6667f, 0.6667f);
    D_004A2764_EDA0->color2 = cHUDRadar_renderTracker_shadowColour;
    D_004A2764_EDA0->scale = D_004A4EC0;
    drawState_EDA0()->SetPrim(10);
    ((cFont*)D_004A2764_EDA0)->centertext(unk_000[0], unk_000[1], buf);
    D_004A2764_EDA0->SetScale(1.0f, 1.0f);

    sIcon_EDA0* arrow = &cHUDRadar_textureTable_EDA0[4];
    sTex_EDA0* atex = arrow->tex;
    for (int i = 0; i < n; i++) {
        float d = cHUDRadar_riderSlots[i].mDistance;
        if (lo <= d && d <= hi)
            continue;
        float va = atex->v1;
        float vb = atex->v0;
        float y = unk_00C;
        // retail scale literal is 0x3BA3D70B, one ulp above 0.005f
        float ax = unk_010 + -cHUDRadar_riderSlots[i].mRelLateralPos * 0.0050000004f;
        float hw = arrow->w * 0.5f;
        if (d > hi) {
            y = unk_008;
            va = atex->v0;
            vb = atex->v1;
        }
        verts[0].u = atex->u0;
        verts[0].v = va;
        verts[1].u = atex->u1;
        verts[1].v = va;
        verts[2].u = atex->u0;
        verts[2].v = vb;
        verts[3].u = atex->u1;
        verts[3].v = vb;
        t4Vector corner;
        corner.x = ax - hw;
        corner.y = y;
        corner.z = 0.0f;
        corner.w = 1.0f;
        verts[0].pos = corner;
        corner.x = ax + hw;
        corner.y = y;
        corner.z = 0.0f;
        corner.w = 1.0f;
        verts[1].pos = corner;
        corner.x = ax - hw;
        corner.y = y + arrow->h;
        corner.z = 0.0f;
        corner.w = 1.0f;
        verts[2].pos = corner;
        corner.x = ax + hw;
        corner.y = y + arrow->h;
        corner.z = 0.0f;
        corner.w = 1.0f;
        verts[3].pos = corner;
        drawState_EDA0()->SetPrim(10);
        *GrMan->m_pCurrentDrawState->m_textureState.m_texid = atex->GetHandle();
        GrMan->RenderTriStrip(4, (tBxVertex*)verts, 0);
        PC_HOOK(net_radar, 0, i, me, (int*)0, (struct tBxVertex*)verts); // PC: a human's arrow tinted (pc/net)
    }

    sTex_EDA0* tex = cHUDRadar_textureTable_EDA0[0].tex;
    float barTop = unk_018;
    float barBottom = unk_014;
    if (course->mCourseLength < hi)
        barBottom += (hi - course->mCourseLength) * unk_01C;
    if (lo < 0.0f)
        barTop += lo * unk_01C;
    verts[0].u = tex->u0;
    verts[0].v = tex->v0;
    verts[1].u = tex->u1;
    verts[1].v = tex->v0;
    verts[2].u = tex->u0;
    verts[2].v = tex->v1;
    verts[3].u = tex->u1;
    verts[3].v = tex->v1;
    t4Vector corner;
    corner.x = unk_010 - 5.499532f;
    corner.y = barTop;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[0].pos = corner;
    corner.x = unk_010 + 5.499532f;
    corner.y = barTop;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[1].pos = corner;
    corner.x = unk_010 - 5.499532f;
    corner.y = barBottom;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[2].pos = corner;
    corner.x = unk_010 + 5.499532f;
    corner.y = barBottom;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[3].pos = corner;
    drawState_EDA0()->SetPrim(9);
    *GrMan->m_pCurrentDrawState->m_textureState.m_texid = tex->GetHandle();
    GrMan->RenderTriStrip(4, (tBxVertex*)verts, 0);

    float markY = barTop + (barBottom - barTop) * frac;
    corner.x = unk_010 - 2.749766f;
    corner.y = barTop;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[0].pos = corner;
    corner.x = unk_010 + 2.749766f;
    corner.y = barTop;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[1].pos = corner;
    corner.x = unk_010 - 2.749766f;
    corner.y = markY;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[2].pos = corner;
    corner.x = unk_010 + 2.749766f;
    corner.y = markY;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[3].pos = corner;
    for (int i = 0; i < 4; i++) {
        verts[i].r = 0x80;
        verts[i].g = 0;
        verts[i].b = 0;
    }
    drawState_EDA0()->SetPrim(10);
    *GrMan->m_pCurrentDrawState->m_textureState.m_texid = -1;
    GrMan->RenderTriStrip(4, (tBxVertex*)verts, 0);
    for (int i = 0; i < 4; i++) {
        verts[i].r = 0x80;
        verts[i].g = 0x80;
        verts[i].b = 0x80;
    }

    float margin = 20.0f / unk_01C;
    float lo2 = lo - margin;
    float hi2 = hi + margin;
    for (int i = 0; i < n; i++) {
        float d = cHUDRadar_riderSlots[i].mDistance;
        if (d < lo2)
            continue;
        if (d > hi2)
            continue;
        float x = unk_010;
        float y = unk_018 - (d - lo) * unk_01C;
        int prim = 0xC;
        int icon = 1;
        if (me != i) {
            x -= cHUDRadar_riderSlots[i].mRelLateralPos * 0.0050000004f;
            cRider* otherRider = race->Riders[i];
            if (otherRider->isHuman()) {
                prim = 13;
                icon = 3;
            } else {
                prim = 0xE;
                icon = 2;
            }
        }
        PC_HOOK(net_radar, 1, i, me, &icon, (struct tBxVertex*)0); // PC: a human's icon (pc/net/colours.cpp)
        sIcon_EDA0* iconEntry = &cHUDRadar_textureTable_EDA0[icon];
        sTex_EDA0* iconTexture = iconEntry->tex;
        float hh = iconEntry->h * 0.5f;
        float y0 = y - hh;
        float y1 = y + hh;
        if (unk_018 <= y0)
            continue;
        if (y1 <= unk_014)
            continue;
        float va = iconTexture->v0;
        float vb = iconTexture->v1;
        if (y0 < unk_014) {
            va = vb + (va - vb) * (y1 - unk_014) / (hh * 2.0f);
            y0 = unk_014;
        } else if (unk_018 < y1) {
            vb = va + (vb - va) * (unk_018 - y0) / (hh * 2.0f);
            y1 = unk_018;
        }
        verts[0].u = iconTexture->u0;
        verts[0].v = va;
        verts[1].u = iconTexture->u1;
        verts[1].v = va;
        verts[2].u = iconTexture->u0;
        verts[2].v = vb;
        verts[3].u = iconTexture->u1;
        verts[3].v = vb;
        float hw = iconEntry->w * 0.5f;
        corner.x = x - hw;
        corner.y = y0;
        corner.z = 0.0f;
        corner.w = 1.0f;
        verts[0].pos = corner;
        corner.x = x + hw;
        corner.y = y0;
        corner.z = 0.0f;
        corner.w = 1.0f;
        verts[1].pos = corner;
        corner.x = x - hw;
        corner.y = y1;
        corner.z = 0.0f;
        corner.w = 1.0f;
        verts[2].pos = corner;
        corner.x = x + hw;
        corner.y = y1;
        corner.z = 0.0f;
        corner.w = 1.0f;
        verts[3].pos = corner;
        drawState_EDA0()->SetPrim(prim);
        *GrMan->m_pCurrentDrawState->m_textureState.m_texid = iconTexture->GetHandle();
        GrMan->RenderTriStrip(4, (tBxVertex*)verts, 0);
        PC_HOOK(net_radar, 2, i, me, (int*)0, (struct tBxVertex*)verts); // PC: a human's fill (pc/net)
    }

    if (course->mNumMarkers != 0) {
        int show = 1;
        if ((cBERules_mRules.MyRules.Flags >> 9) & 1) {
            if (SSXApp->GameModeMan->bIsTimedEvent != 0)
                show = 0;
        }
        for (int i = 0; i < course->mNumMarkers; i++) {
            float d = markers[i].dist;
            if (d < lo2)
                continue;
            if (d > hi2)
                continue;
            if (markers[i].type == 1 && !show)
                continue;
            sIcon_EDA0* iconEntry = &cHUDRadar_textureTable_EDA0[markers[i].type + 5];
            sTex_EDA0* iconTexture = iconEntry->tex;
            float y = unk_018 - (d - lo) * unk_01C;
            float hw = iconEntry->w * 0.5f;
            float hh = iconEntry->h * 0.5f;
            float y0 = y - hh;
            float y1 = y + hh;
            if (unk_018 <= y0)
                continue;
            if (y1 <= unk_014)
                continue;
            float va = iconTexture->v0;
            float vb = iconTexture->v1;
            if (y0 < unk_014) {
                va = vb + (va - vb) * (y1 - unk_014) / iconEntry->h;
                y0 = unk_014;
            } else if (unk_018 < y1) {
                vb = va + (vb - va) * (unk_018 - y0) / iconEntry->h;
                y1 = unk_018;
            }
            verts[0].u = iconTexture->u0;
            verts[0].v = va;
            verts[1].u = iconTexture->u1;
            verts[1].v = va;
            verts[2].u = iconTexture->u0;
            verts[2].v = vb;
            verts[3].u = iconTexture->u1;
            verts[3].v = vb;
            corner.x = unk_010 - hw;
            corner.y = y0;
            corner.z = 0.0f;
            corner.w = 1.0f;
            verts[0].pos = corner;
            corner.x = unk_010 + hw;
            corner.y = y0;
            corner.z = 0.0f;
            corner.w = 1.0f;
            verts[1].pos = corner;
            corner.x = unk_010 - hw;
            corner.y = y1;
            corner.z = 0.0f;
            corner.w = 1.0f;
            verts[2].pos = corner;
            corner.x = unk_010 + hw;
            corner.y = y1;
            corner.z = 0.0f;
            corner.w = 1.0f;
            verts[3].pos = corner;
            drawState_EDA0()->SetPrim(11);
            *GrMan->m_pCurrentDrawState->m_textureState.m_texid = iconTexture->GetHandle();
            GrMan->RenderTriStrip(4, (tBxVertex*)verts, 0);
        }
    }
    GrMan->m_pCurrentDrawState--;
    GrMan->PopView();
    unk_034 = me;
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", renderSplitTracker__9cHUDRadarP6cRideri);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The render device's 2D state block (as in fe/ovstatehud and render/lightman).
struct sGs_FB40 {
    unsigned int w0;
    unsigned int f4_0 : 2;
    unsigned int f4_2 : 5;
    unsigned int f4_7 : 5;
    unsigned int f4_12 : 8;
    unsigned int f4_20 : 2;
    unsigned int f4_22 : 1;
    unsigned int f4_23 : 2;
    unsigned int f4_25 : 7;
    int w8;
    unsigned int wC;
    unsigned int f10 : 16;
    unsigned int f10hi : 16;
    // Replace the bits under mask (bits 5..9 of word 8 = the primitive/alpha mode).
    void SetBits(int mask, int bits) { int w = w8 & ~mask; w8 = w | bits; }
    void SetPrim(int t) { SetBits(0x3E0, t << 5); }
};

struct sPos_FB40 {
    float x, y, z, w;
    void Set(float x_, float y_, float z_, float w_) { x = x_; y = y_; z = z_; w = w_; }
} __attribute__((aligned(16)));

struct sVert_FB40 {
    float u, v, q, f0C;
    int r, g, b, a;
    sPos_FB40 pos;
    sVert_FB40() {}
};

// GrMan's current draw state by bit field, and a push of a copy of it (cGraphicsMan's draw-state stack).
static inline sGs_FB40* drawState_FB40() { return (sGs_FB40*)GrMan->m_pCurrentDrawState; }
static inline void pushDrawState_FB40(cPS2GraphicsMan* graphicsMan)
{
    graphicsMan->m_pCurrentDrawState[1] = graphicsMan->m_pCurrentDrawState[0];
    graphicsMan->m_pCurrentDrawState++;
}
extern sGs_FB40 sDrawState_s_defaultDrawState_FB40 __asm__("sDrawState_s_defaultDrawState");

// The rider's cBeing interface (rider + 0x6C0), slots in the prototype's order (as in seg/seg_1FBE38).
struct sTex_FB40 {
    int handle;     // 0x00
    char pad4[8];
    int GetHandle() { return handle; }
    float v0;       // 0x0C
    float u0;       // 0x10
    float u1;       // 0x14
    float v1;       // 0x18
};
// Trophy-room icon table (cHUDRadar::init loads the textures): name hash, icon size, texture.
struct sIcon_FB40 {
    int name;
    float w;
    float h;
    sTex_FB40* tex;
};
extern sIcon_FB40 cHUDRadar_textureTable_FB40[] __asm__("cHUDRadar_textureTable");


struct sMarker_FB40 {
    int type;
    float dist;
};


// The race (SSXApp->0x84->0xC; as in seg/seg_1FBE38): rider objects at 0x28, rider count at 0x78.
static inline float limitStep_FB40(float v, float prev, float lim)
{
    float dd = v - prev;
    if (dd > lim)
        v = prev + lim;
    else if (dd < -lim)
        v = prev - lim;
    return v;
}

/**
 * Draws the split-screen course-progress tracker for @p rider: a thin vertical line along one side of the panel with
 * racer and marker icons beside it.
 *
 * It has cHUDRadar::renderTracker's early-outs and lateral-offset smoothing (the offsets are updated but not used here). The line
 * (icon 0, 5.5 px wide) runs down the left edge of the tracker rectangle (+0x20..+0x2C) when @p right is set and down
 * its right edge otherwise, covering the 10000-unit window centred on the viewer at +0x30 pixels per unit. Each racer
 * inside the window is drawn beside the line at its distance (the viewer icon 8, humans icon 10, AI racers icon 9;
 * layers 12, 13, 14), and so are the course markers (half of icon 5 + type, with cHUDRadar::renderTracker's type-1 rule). Icons
 * point away from the line (uvs mirrored on the left side), are skipped when they reach either end and fade out over
 * the 60 px nearest the ends. The viewer is kept in +0x34. cOVStateHUD1P_onRender2D calls it for each panel in
 * two-player games, with @p right = (panel index != 0).
 *
 * @param rider  the rider the panel follows (the cBeing at +0x6C0 gives its AI index)
 * @param right  nonzero: line at the rectangle's left edge with the icons to its right; 0: line at the right edge,
 *               icons to the left
 */
void cHUDRadar::renderSplitTracker(cRider* rider, int right)
{
    if (cHUDRadar::ridersResetFlag != 0)
        return;
    if (cHUDRadar::showRadarFlag == 0)
        return;
    if (((char*)rider) == 0)
        return;
    sMarker_FB40* markers = (sMarker_FB40*)cHUDRadar::markerTable;
    sRadarHeader* course = cHUDRadar_mpRadarHeader;
    if (course == 0)
        return;
    int me = rider->getAIIndex();
    cAI* race = SSXApp->Game->AI;
    float myDist = cHUDRadar_riderSlots[me].mDistance;
    float myPos = cHUDRadar_riderSlots[me].mLateralPos;
    int n = race->NumberOfRidersAllocated;
    for (int i = 0; i < 6; i++) {
        if (unk_034 != me)
            cHUDRadar_riderSlots[i].mRelLateralValid = 0;
        if (i < n) {
            float d = cHUDRadar_riderSlots[i].mLateralPos - myPos;
            if (d < -2000.0f)
                d = -2000.0f;
            else if (d > 2000.0f)
                d = 2000.0f;
            if (cHUDRadar_riderSlots[i].mRelLateralValid != 0)
                d = limitStep_FB40(d, cHUDRadar_riderSlots[i].mRelLateralPos, 46.2963f);
            cHUDRadar_riderSlots[i].mRelLateralPos = d;
            cHUDRadar_riderSlots[i].mRelLateralValid = 1;
        }
    }
    sVert_FB40 verts[4];
    for (int i = 0; i < 4; i++) {
        verts[i].r = 0x80;
        verts[i].g = 0x80;
        verts[i].b = 0x80;
        verts[i].a = 0x80;
        verts[i].q = 1.0f;
    }
    float x = unk_020.X;
    if (right == 0)
        x += unk_020.W;
    GrMan->PushView();
    pushDrawState_FB40(GrMan);
    *drawState_FB40() = sDrawState_s_defaultDrawState_FB40;
    drawState_FB40()->f4_23 = 2;
    drawState_FB40()->f4_20 = 0;
    drawState_FB40()->f4_12 = 20;
    drawState_FB40()->f4_2 = 5;
    GrMan->SetView1(t4mat_Identity);

    sTex_FB40* tex = cHUDRadar_textureTable_FB40[0].tex;
    float top = unk_020.Y;
    float bottom = top + unk_020.H;
    float lo = myDist - 5000.0f;
    float hi = lo + 10000.0f;
    sPos_FB40 corner;
    verts[0].u = tex->u0;
    verts[0].v = tex->v0;
    verts[1].u = tex->u1;
    verts[1].v = tex->v0;
    verts[2].u = tex->u0;
    verts[2].v = tex->v1;
    verts[3].u = tex->u1;
    verts[3].v = tex->v1;
    corner.x = x - 2.749766f;
    corner.y = bottom;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[0].pos = corner;
    corner.x = x + 2.749766f;
    corner.y = bottom;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[1].pos = corner;
    corner.x = x - 2.749766f;
    corner.y = top;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[2].pos = corner;
    corner.x = x + 2.749766f;
    corner.y = top;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[3].pos = corner;
    drawState_FB40()->SetPrim(9);
    *GrMan->m_pCurrentDrawState->m_textureState.m_texid = tex->GetHandle();
    GrMan->RenderTriStrip(4, (tBxVertex*)verts, 0);

    float topFade = top + 60.0f;
    float bottomFade = bottom - 60.0f;
    for (int i = 0; i < n; i++) {
        float d = cHUDRadar_riderSlots[i].mDistance;
        if (d < lo)
            continue;
        if (d > hi)
            continue;
        int prim = 0xC;
        int icon = 8;
        float y = bottom - (d - lo) * unk_030;
        if (me != i) {
            cRider* otherRider = race->Riders[i];
            if (otherRider->isHuman()) {
                prim = 13;
                icon = 10;
            } else {
                prim = 0xE;
                icon = 9;
            }
        }
        sIcon_FB40* iconEntry = &cHUDRadar_textureTable_FB40[icon];
        sTex_FB40* iconTexture = iconEntry->tex;
        float y0 = y - iconEntry->h * 0.5f;
        float y1 = y + iconEntry->h * 0.5f;
        if (y0 <= top)
            continue;
        if (bottom <= y1)
            continue;
        float fadeAlpha = 1.0f;
        if (y0 < topFade)
            fadeAlpha = 1.0f - (topFade - y0) * (1.0f / 60.0f);
        else if (y1 > bottomFade)
            fadeAlpha = 1.0f - (y1 - bottomFade) * (1.0f / 60.0f);
        if (fadeAlpha < 0.0f)
            fadeAlpha = 0.0f;
        float u0 = iconTexture->u0;
        float u1 = iconTexture->u1;
        if (right == 0) {
            u0 = iconTexture->u1;
            u1 = iconTexture->u0;
        }
        int alpha = (int)(fadeAlpha * 128.0f);
        int k;
        for (k = 0; k < 4; k++)
            verts[k].a = alpha;
        verts[0].u = u0;
        verts[0].v = iconTexture->v0;
        verts[1].u = u1;
        verts[1].v = iconTexture->v0;
        verts[2].u = u0;
        verts[2].v = iconTexture->v1;
        verts[3].u = u1;
        verts[3].v = iconTexture->v1;
        if (right != 0) {
            corner.x = x;
            corner.y = y0;
            corner.z = 0.0f;
            corner.w = 1.0f;
            verts[0].pos = corner;
            corner.x = x + iconEntry->w;
            corner.y = y0;
            corner.z = 0.0f;
            corner.w = 1.0f;
            verts[1].pos = corner;
            corner.x = x;
            corner.y = y1;
            corner.z = 0.0f;
            corner.w = 1.0f;
            verts[2].pos = corner;
            corner.x = x + iconEntry->w;
            corner.y = y1;
            corner.z = 0.0f;
            corner.w = 1.0f;
            verts[3].pos = corner;
        } else {
            corner.x = x - iconEntry->w;
            corner.y = y0;
            corner.z = 0.0f;
            corner.w = 1.0f;
            verts[0].pos = corner;
            corner.x = x;
            corner.y = y0;
            corner.z = 0.0f;
            corner.w = 1.0f;
            verts[1].pos = corner;
            corner.x = x - iconEntry->w;
            corner.y = y1;
            corner.z = 0.0f;
            corner.w = 1.0f;
            verts[2].pos = corner;
            corner.x = x;
            corner.y = y1;
            corner.z = 0.0f;
            corner.w = 1.0f;
            verts[3].pos = corner;
        }
        drawState_FB40()->SetPrim(prim);
        *GrMan->m_pCurrentDrawState->m_textureState.m_texid = iconTexture->GetHandle();
        GrMan->RenderTriStrip(4, (tBxVertex*)verts, 0);
    }

    for (int i = 0; i < 4; i++)
        verts[i].a = 0x80;
    if (course->mNumMarkers != 0) {
        int show = 1;
        if ((cBERules_mRules.MyRules.Flags >> 9) & 1) {
            if (SSXApp->GameModeMan->bIsTimedEvent != 0)
                show = 0;
        }
        for (int i = 0; i < course->mNumMarkers; i++) {
            float d = markers[i].dist;
            if (d < lo)
                continue;
            if (d > hi)
                continue;
            if (markers[i].type == 1 && !show)
                continue;
            sIcon_FB40* iconEntry = &cHUDRadar_textureTable_FB40[markers[i].type + 5];
            sTex_FB40* iconTexture = iconEntry->tex;
            float hw = iconEntry->w * 0.5f;
            float hh = iconEntry->h * 0.5f;
            float y = bottom - (d - lo) * unk_030;
            float y0 = y - hh;
            float y1 = y + hh;
            if (y0 <= top)
                continue;
            if (bottom <= y1)
                continue;
            float fadeAlpha = 1.0f;
            if (y0 < topFade)
                fadeAlpha = 1.0f - (topFade - y0) * (1.0f / 60.0f);
            else if (y1 > bottomFade)
                fadeAlpha = 1.0f - (y1 - bottomFade) * (1.0f / 60.0f);
            if (fadeAlpha < 0.0f)
                fadeAlpha = 0.0f;
            float u0 = iconTexture->u0;
            float u1 = iconTexture->u1;
            if (right != 0)
                u0 = (u0 + u1) * 0.5f;
            else
                u1 = (u0 + u1) * 0.5f;
            verts[0].u = u0;
            verts[0].v = iconTexture->v0;
            verts[1].u = u1;
            verts[1].v = iconTexture->v0;
            verts[2].u = u0;
            verts[2].v = iconTexture->v1;
            verts[3].u = u1;
            verts[3].v = iconTexture->v1;
            int alpha = (int)(fadeAlpha * 128.0f);
            int k;
            for (k = 0; k < 4; k++)
                verts[k].a = alpha;
            if (right != 0) {
                corner.x = x;
                corner.y = y0;
                corner.z = 0.0f;
                corner.w = 1.0f;
                verts[0].pos = corner;
                corner.x = x + hw;
                corner.y = y0;
                corner.z = 0.0f;
                corner.w = 1.0f;
                verts[1].pos = corner;
                corner.x = x;
                corner.y = y1;
                corner.z = 0.0f;
                corner.w = 1.0f;
                verts[2].pos = corner;
                corner.x = x + hw;
                corner.y = y1;
                corner.z = 0.0f;
                corner.w = 1.0f;
                verts[3].pos = corner;
            } else {
                corner.x = x - hw;
                corner.y = y0;
                corner.z = 0.0f;
                corner.w = 1.0f;
                verts[0].pos = corner;
                corner.x = x;
                corner.y = y0;
                corner.z = 0.0f;
                corner.w = 1.0f;
                verts[1].pos = corner;
                corner.x = x - hw;
                corner.y = y1;
                corner.z = 0.0f;
                corner.w = 1.0f;
                verts[2].pos = corner;
                corner.x = x;
                corner.y = y1;
                corner.z = 0.0f;
                corner.w = 1.0f;
                verts[3].pos = corner;
            }
            drawState_FB40()->SetPrim(11);
            *GrMan->m_pCurrentDrawState->m_textureState.m_texid = iconTexture->GetHandle();
            GrMan->RenderTriStrip(4, (tBxVertex*)verts, 0);
        }
    }
    GrMan->m_pCurrentDrawState--;
    GrMan->PopView();
    unk_034 = me;
}
#endif


//100%
INCLUDE_ASM("fe/hudradar", setRadarRiderResetFlag);
#ifdef SKIP_ASM
/**
 * Flags rider @p riderIndex's course-progress slot for a reset.
 *
 * Sets the first word of slot @p riderIndex of cHUDRadar_riderSlots (0x18-byte slots): the next update (updateRadarRider) then takes the
 * rider's real progress instead of limiting the change, and getRadarRiderLateralPos invalidates the slot's smoothed offset.
 * cRider_putAt calls it when a rider is moved.
 *
 * @param riderIndex  the rider's index in the race
 */
extern "C" void setRadarRiderResetFlag(int riderIndex)
{
    cHUDRadar_riderSlots[riderIndex].mReset = 1;
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", setRadarCourseData);
#ifdef SKIP_ASM
/**
 * Installs the course-progress data of a resolved world chunk (kind 21 in cPS2ChunkResolve::resolve).
 *
 * Stores @p data in cHUDRadar_mpRadarHeader, its path node table (getPathNodes: data + mPathNodeOffset) in
 * cHUDRadar_segmentTable and its marker table (getMarkers: data + mMarkerOffset) in cHUDRadar::markerTable, then resets
 * every rider slot (resetRadarRiders). The header also holds numRadarPathNodes, mNumMarkers and mCourseLength.
 *
 * @param data  the chunk's data
 */
extern "C" void setRadarCourseData(sRadarHeader* data)
{
    sRadarPathNode* segments = data->getPathNodes();
    char* markers = data->getMarkers();
    cHUDRadar_mpRadarHeader = data;
    cHUDRadar_segmentTable = segments;
    cHUDRadar::markerTable = markers;
    resetRadarRiders();
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", clearRadarCourseData);
#ifdef SKIP_ASM
/**
 * Forgets the course-progress data: clears cHUDRadar_mpRadarHeader, cHUDRadar_segmentTable and cHUDRadar::markerTable
 * (cPS2ChunkResolve::unresolve calls it).
 */
extern "C" void clearRadarCourseData(void)
{
    cHUDRadar_mpRadarHeader = 0;
    cHUDRadar_segmentTable = 0;
    cHUDRadar::markerTable = 0;
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", updateRadarRider);
#ifdef SKIP_ASM
/**
 * Updates rider @p i's course progress: its distance along the course, current segment and lateral position.
 *
 * Does nothing without course data or for an index past the race's rider count. The distance is mCourseLength minus
 * cRider::getDistanceLeft; unless the slot's mReset is set it may change by at most 138.89 per call. At or below 0 the
 * slot gets path node 0 and distance 0; at or past the last node's mDistance it gets the last node and the full course
 * length; otherwise the node index is walked from its previous value to the node holding the distance. The lateral
 * position comes from getRadarRiderLateralPos.
 *
 * @param i  the rider's index in the race
 */
extern "C" void updateRadarRider(int i)
{
    sRadarHeader* course = cHUDRadar_mpRadarHeader;
    sRadarPathNode* segs = cHUDRadar_segmentTable;
    if (course == 0)
        return;
    cAI* race = SSXApp->Game->AI;
    if (i >= race->NumberOfRidersAllocated)
        return;
    float travelled = course->mCourseLength - (race->Riders[i])->getDistanceLeft();
    if (cHUDRadar_riderSlots[i].mReset == 0)
    {
        float prev = cHUDRadar_riderSlots[i].mDistance;
        float dd = travelled - prev;
        float lim = 138.8889f;
        if (dd > lim)
            travelled = prev + lim;
        else if (dd < -lim)
            travelled = prev - lim;
    }
    if (travelled <= 0.0f)
    {
        cHUDRadar_riderSlots[i].mPathNode = 0;
        cHUDRadar_riderSlots[i].mDistance = 0.0f;
        cHUDRadar_riderSlots[i].mLateralPos = getRadarRiderLateralPos(i);
    }
    else
    {
        int last = course->numRadarPathNodes - 1;
        if (segs[last].mDistance <= travelled)
        {
            cHUDRadar_riderSlots[i].mPathNode = last;
            cHUDRadar_riderSlots[i].mDistance = course->mCourseLength;
            cHUDRadar_riderSlots[i].mLateralPos = getRadarRiderLateralPos(i);
        }
        else
        {
            int k = cHUDRadar_riderSlots[i].mPathNode;
            while (segs[k].mDistance <= travelled)
                k++;
            while (travelled < segs[k].mDistance)
                k--;
            cHUDRadar_riderSlots[i].mPathNode = k;
            cHUDRadar_riderSlots[i].mDistance = travelled;
            cHUDRadar_riderSlots[i].mLateralPos = getRadarRiderLateralPos(i);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", getRadarRiderLateralPos);
#ifdef SKIP_ASM
static inline float subx_210820(sRadarPathNode* z, t4Vector& p)
{
    return p.x - z->mOriginX;
}
static inline float suby_210820(sRadarPathNode* z, t4Vector& p)
{
    return p.y - z->mOriginY;
}

static inline float sx_210820(sRadarPathNode* z)
{
    return z->mAxisX;
}
static inline float sy_210820(sRadarPathNode* z)
{
    return z->mAxisY;
}

/**
 * Returns rider @p idx's lateral position in its current course segment.
 *
 * Projects the rider's position (its cBeing's getPosition) relative to the path node's origin (mOriginX, mOriginY)
 * onto the node's axis (mAxisX, mAxisY): (x - ox) * ax + (y - oy) * ay. When the slot's mReset is set it also clears
 * the slot's mRelLateralValid.
 *
 * @param idx  the rider's index in the race
 * @return the lateral position
 */
extern "C" float getRadarRiderLateralPos(int idx)
{
    sRadarPathNode* zones = cHUDRadar_segmentTable;
    cRider* rider = SSXApp->Game->AI->Riders[idx];
    t4Vector pos = *rider->getPosition();
    float dy = suby_210820(&zones[cHUDRadar_riderSlots[idx].mPathNode], pos);
    float dx = subx_210820(&zones[cHUDRadar_riderSlots[idx].mPathNode], pos);
    float lateral = dy * sy_210820(&zones[cHUDRadar_riderSlots[idx].mPathNode])
                  + dx * sx_210820(&zones[cHUDRadar_riderSlots[idx].mPathNode]);
    if (cHUDRadar_riderSlots[idx].mReset) {
        cHUDRadar_riderSlots[idx].mRelLateralValid = 0;
    }
    return lateral;
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", resetRadarRiders);
#ifdef SKIP_ASM
/**
 * Resets all six rider slots of the course-progress table cHUDRadar_riderSlots.
 *
 * Each slot gets its reset flag set and its segment, distance, position and smoothed offset cleared; then
 * cHUDRadar::ridersResetFlag is set so the trackers wait for the next update (updateRadarRiders).
 */
extern "C" void resetRadarRiders(void)
{
    int i;
    for (i = 0; i < 6; i++) {
        cHUDRadar_riderSlots[i].Reset();
    }
    cHUDRadar::ridersResetFlag = 1;
}
#endif
