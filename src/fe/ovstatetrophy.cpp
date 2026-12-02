#include "vtable.h"
#include "common.h"
#include "ui/uithing.h"
#include "be/beinterface.h"
#include "be/beintoption.h"
#include "render/font.h"
#include "ui/uiengine.h"
#include "ui/uifontinterface.h"
#include "bx/math3d.h"
#include "bx/bxstring.h"
#include "main/gamemode.h"
#include "ui/uiscrollbar.h"
#include "ui/uitextscroll.h"
#include "ui/uitext.h"
#include "ui/uiscreen.h"
#include "fe/keyboardpopup.h"
#include "fe/ovstate.h"
#include "render/2drender.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "fe/hudradar.h"
#include "fe/ovstatetrophy.h"
#include "be/beintnetwork.h"
#include "fe/ovstateprofile.h"
#include "render/ps2graphicsman.h"
#include "online/gamecomm.h"
#include "be/beintnewrace.h"
#include "main/game.h"
#include "main/ssxapp.h"
#if !RETAIL_VTABLES
// Host build: the game's tagged operator new (cMemMan_alloc) for the new-expressions below; the PS2 build calls the
// constructors by their C names.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("fe/ovstatetrophy", cOVStateTrophy_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void cUIScreen_playFrame(void* screen, int a1, int a2);
extern char str_34trophy[];

/**
 * Builds the trophy screen ("34trophy") and plays its first frame.
 */
void cOVStateTrophy::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_34trophy), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", cOVStateTrophy_onWidgetEvent);
#ifdef SKIP_ASM
extern "C" void cUIStateStack_push(void* list, void* item);

/**
 * Handles the trophy screen's buttons: Cross recolours the item and pushes the next state, Triangle goes
 * back.
 *
 * Cross sets the item's colour (slot 11) to (1, 1, 0, 0), opaque red in tARGB's A, R, G, B order, then pushes
 * getNextState(this, 1) for choice 1, or a null state otherwise. Triangle pushes getPrevState(this, miscData)
 * when it is not null.
 *
 * @param pWidget  the item; ignored when null
 * @param msg  the widget event: kONNEXT Cross, kONPREV Triangle
 */
void cOVStateTrophy::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    cUIThing* item = pWidget;
    if (item == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT: {
        item->setColour(tARGB(1.0f, 1.0f, 0.0f, 0.0f));
        void* nextState = 0;
        if (item->mMiscData == 1) {
            cUICustomInterface* obj = mpEngine->mpCustom;
            nextState = obj->getNextState((cUIState*)this, 1);
        }
        cUIStateStack_push(&mpEngine->mStateStack, nextState);
        break;
    }
    case cUIState::kONPREV: {
        cUICustomInterface* obj = mpEngine->mpCustom;
        void* nextState = obj->getPrevState((cUIState*)this, item->mMiscData);
        if (nextState != 0) {
            cUIStateStack_push(&mpEngine->mStateStack, nextState);
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", cHUDRadar_cHUDRadar);
#ifdef SKIP_ASM
extern int cHUDRadar_instanceCount;

/**
 * Constructs a course-progress tracker, the 0x3C-byte object at +0x8 of each cOVStateHUD1P panel.
 *
 * Lays it out over the whole 640 x 480 screen with calcLayout and
 * counts the instance in cHUDRadar_instanceCount (_$_9cHUDRadar drops the count). Both cOVStateHUD1P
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
    cHUDRadar_instanceCount++;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", _$_9cHUDRadar);
#ifdef SKIP_ASM
extern int cHUDRadar_instanceCount;
extern int cHUDRadar_texturesLoadedFlag;

/**
 * Destroys a course-progress tracker: drops the instance count cHUDRadar_instanceCount.
 *
 * When the last tracker goes, cHUDRadar_texturesLoadedFlag is cleared so the next layout (cHUDRadar_init) looks the icon textures and the
 * font up again. It is the only slot of cHUDRadar_vtbl (+0xC); cOVStateHUD1P's destructor runs it for the panels'
 * trackers.
 */
cHUDRadar::~cHUDRadar()
{
    int n = cHUDRadar_instanceCount - 1;
    cHUDRadar_instanceCount = n;
    if (n == 0) {
        cHUDRadar_texturesLoadedFlag = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", cHUDRadar_init);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void cHUDRadar_calcLayout(cHUDRadar* self, tRect* a, tRect* r);
extern "C" int cUITextureBank_getElementByHashname(void* bank, int name);
extern cFont* cHUDRadar_font;
extern int cHUDRadar_texturesLoadedFlag;
extern char str_fefont[];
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
 * On the first call after the last tracker was destroyed (cHUDRadar_texturesLoadedFlag clear) it looks up the 11 icon records of
 * cHUDRadar_textureTable (name hash, width, height, texture) in the UI texture bank (SSXApp->Game->UI + 0x58,
 * cUITextureBank_getElementByHashname) and the "fefont" font in the UI's font bank (cUIFontInterface_getFontByHashName on UI + 0x8) into
 * cHUDRadar_font, and sets cHUDRadar_texturesLoadedFlag. Then cHUDRadar_calcLayout does the layout. cOVStateHUD1P_onCreateScreen calls it for both
 * panels' trackers.
 *
 * @param screenRect  the screen bounds (the HUD passes 0, 0, 640, 480); not used beyond being passed on
 * @param area  the rectangle (x, y, w, h) the tracker fills
 */
void cHUDRadar::init(tRect* screenRect, tRect* area)
{
    if (cHUDRadar_texturesLoadedFlag == 0) {
        cUIEngine* res = SSXApp->Game->UI;
        int i;
        for (i = 0; i < 11; i++) {
            cHUDRadar_textureTable[i].handle = cUITextureBank_getElementByHashname(&res->mTextureBank, cHUDRadar_textureTable[i].name);
        }
        cUIFontInterface* bank = res->mpFontInterface;
        cHUDRadar_font = bank->getFontByHashName(GetHashValue32(str_fefont));
        cHUDRadar_texturesLoadedFlag = 1;
    }
    calcLayout(screenRect, area);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", cHUDRadar_calcLayout);
#ifdef SKIP_ASM
extern cFont* cHUDRadar_font;
extern int cHUDRadar_texturesLoadedFlag;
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
    if (cHUDRadar_texturesLoadedFlag != 0) {
        cFont* tex = cHUDRadar_font;
        textHeight = (float)tex->MaxCharHeight * tex->BaseScale.y * 0.666700005531311f;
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
    unk_01C = (unk_00C - unk_008 - arrowHeight) * 9.999999747378752e-05f;
    (*(&unk_020)) = *area;
    unk_030 = (*(&unk_020)).H * 9.999999747378752e-05f;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", updateRadarRiders);
#ifdef SKIP_ASM
extern int cHUDRadar_ridersResetFlag;
extern "C" void updateRadarRider(int i);

/**
 * Updates every rider's course progress for the trackers.
 *
 * When course data is loaded (cHUDRadar_mpRadarHeader) it runs updateRadarRider for each rider of the race
 * (SSXApp->Game->AI, NumberOfRidersAllocated), clears that rider's mReset in cHUDRadar_riderSlots and finally clears
 * cHUDRadar_ridersResetFlag so the trackers may draw.
 * cOVStateHUD1P_onUpdate calls it.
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
        cHUDRadar_ridersResetFlag = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", cHUDRadar_renderTracker);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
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

class cGfx_EDA0 {
public:
    char pad[0xE84];
    sGs_EDA0* stateTop;
    char padE88[0x10D8 - 0xE88];
    void PushState() { stateTop[1] = stateTop[0]; stateTop++; }
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3();
    virtual void v4(); virtual void v5(); virtual void v6(); virtual void v7();
    virtual void v8(); virtual void v9(); virtual void v10(); virtual void v11();
    virtual void v12(); virtual void v13(); virtual void v14(); virtual void v15();
    virtual void v16(); virtual void v17(); virtual void v18(); virtual void v19();
    virtual void v20(); virtual void v21(); virtual void v22(); virtual void v23();
    virtual void v24(); virtual void v25(); virtual void v26(); virtual void v27();
    virtual void v28(); virtual void v29();
    virtual void PushView();
    virtual void PopView();
    virtual void v32();
    virtual void SetView(void*);
    virtual void v34(); virtual void v35(); virtual void v36(); virtual void v37();
    virtual void v38(); virtual void v39(); virtual void v40(); virtual void v41();
    virtual void v42(); virtual void v43(); virtual void v44(); virtual void v45();
    virtual void v46(); virtual void v47(); virtual void v48(); virtual void v49();
    virtual void v50(); virtual void v51(); virtual void v52(); virtual void v53();
    virtual void v54(); virtual void v55(); virtual void v56(); virtual void v57();
    virtual void v58(); virtual void v59(); virtual void v60(); virtual void v61();
    virtual void v62(); virtual void v63(); virtual void v64(); virtual void v65();
    virtual void v66(); virtual void v67(); virtual void v68(); virtual void v69();
    virtual void RenderTriStrip(int n, sVert_EDA0* v, int flags);
};
extern sGs_EDA0 sDrawState_s_defaultDrawState_EDA0 __asm__("sDrawState_s_defaultDrawState");
extern t4Matrix t4mat_Identity;

// The rider's cBeing interface (rider + 0x6C0), slots in the prototype's order (as in seg/seg_1FBE38).
struct t4Vector;
struct t4Matrix;
struct tInstanceRecord;
class cBeing_EDA0 {
public:
    virtual ~cBeing_EDA0();
    virtual const t4Vector* getVelocity() const;
    virtual int isIntersecting(tInstanceRecord* rec) const;
    virtual void applyBoost(const t4Vector& impulse);
    virtual const t4Vector* getPosition() const;
    virtual const t4Matrix* getTransform() const;
    virtual int getAIIndex() const;
    virtual bool isHuman() const;
};

struct sTex_EDA0 {
    int handle;     // 0x00
    char pad4[8];
    int GetHandle() { return handle; }
    float v0;       // 0x0C
    float u0;       // 0x10
    float u1;       // 0x14
    float v1;       // 0x18
};
// Trophy-room icon table (cHUDRadar_init loads the textures): name hash, icon size, texture.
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

// The trophy box (cHUDRadar_calcLayout lays it out).
struct sTrophyBox_EDA0 {
    float x, y;         // 0x00 text position
    float top;          // 0x08
    float bottom;       // 0x0C
    float cx;           // 0x10
    float y14;          // 0x14
    float y18;          // 0x18
    float s1C;          // 0x1C
    float rx, ry, rw, rh; // 0x20
    float scale;        // 0x30
    int last;           // 0x34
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
extern char str_pct_dpct_pct[];
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void cFont_centertext(void* font, float x, float y, const char* str);

extern int cHUDRadar_showRadarFlag;
extern char* cHUDRadar_markerTable;

// The race (SSXApp->0x84->0xC; as in seg/seg_1FBE38): rider objects at 0x28, rider count at 0x78.
struct sRace_EDA0 {
    char pad[0x28];
    char* riders[6];    // 0x28
    char* players[12];  // 0x40
    char pad70[0x8];
    int count;          // 0x78
};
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
 * It draws nothing until the progress table has been updated (cHUDRadar_ridersResetFlag clear), while the tracker is off (cHUDRadar_showRadarFlag,
 * cHUDRadar_ShowRadar), without a rider or without course data. The viewer is the rider's AI index (the cBeing at rider +
 * 0x6C0). First each racer's lateral offset from the viewer (its slot position minus the viewer's, clamped to +-2000)
 * is smoothed into the slot (+0x10), moving at most 46.3 per frame unless the slot is invalid, and all slots are
 * invalidated when the viewer changed since the last draw (+0x34). The drawing runs inside cPS2GraphicsMan_PushView and
 * a pushed draw state reset to sDrawState_s_defaultDrawState with an identity view (cPS2GraphicsMan_SetView1):
 * - "%d%%" of the course done (distance / mCourseLength), centred at the text position
 *   (cFont_centertext) in the shared font at 0.6667 scale, white with a black shadow offset by (2, 2);
 * - an arrow (icon 4) at the top for each racer ahead of the window and at the bottom for each one behind it, shifted
 *   sideways by -offset * 0.005;
 * - the bar (icon 0, 11 px wide), cut where the window passes the start or the finish, and a red untextured strip over
 *   the part done;
 * - each racer inside the window (plus a 20 px margin) at its distance, shifted sideways by its offset and clipped to
 *   the bar with matching uvs: the viewer icon 1, humans icon 3, AI racers icon 2 (layers 12, 13, 14);
 * - the course markers (cHUDRadar_markerTable: type and distance pairs) inside the window as icon 5 + type, except type 1 when bit
 *   9 of D_005308D0 is set and GameModeMan + 0x88 is nonzero.
 *
 * Each quad goes through cPS2GraphicsMan_RenderTriStrip (GrMan's virtual slot 70) with its layer in bits 5-9 of the
 * draw state's word 2. Finally the state and view are popped and the viewer is kept in +0x34. cOVStateHUD1P_onRender2D
 * calls it with the panel's tracker when fewer than two players play.
 *
 * @param rider  the rider the panel follows (the cBeing at +0x6C0 gives its AI index)
 */
void cHUDRadar::renderTracker(cRider* rider)
{
    if (cHUDRadar_ridersResetFlag != 0)
        return;
    if (cHUDRadar_showRadarFlag == 0)
        return;
    if (((char*)rider) == 0)
        return;
    sMarker_EDA0* markers = (sMarker_EDA0*)cHUDRadar_markerTable;
    sRadarHeader* course = cHUDRadar_mpRadarHeader;
    if (course == 0)
        return;
    int me = ((cBeing_EDA0*)(&VPTR_AT(rider, sizeof(cRiderState))))->getAIIndex();
    sRace_EDA0* race = (sRace_EDA0*)SSXApp->Game->AI;
    float myDist = cHUDRadar_riderSlots[me].mDistance;
    float myPos = cHUDRadar_riderSlots[me].mLateralPos;
    int n = race->count;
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
                d = limitStep_EDA0(d, cHUDRadar_riderSlots[i].mRelLateralPos, 46.29629898071289f);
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
    ((cGfx_EDA0*)GrMan)->PushState();
    *((cGfx_EDA0*)GrMan)->stateTop = sDrawState_s_defaultDrawState_EDA0;
    ((cGfx_EDA0*)GrMan)->stateTop->f4_23 = 2;
    ((cGfx_EDA0*)GrMan)->stateTop->f4_20 = 0;
    ((cGfx_EDA0*)GrMan)->stateTop->f4_12 = 20;
    ((cGfx_EDA0*)GrMan)->stateTop->f4_2 = 5;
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
    sprintf(buf, str_pct_dpct_pct, (int)(frac * 100.0f + 0.5f));
    D_004A2764_EDA0->color = cHUDRadar_renderTracker_textColour;
    D_004A2764_EDA0->SetScale(0.666700005531311f, 0.666700005531311f);
    D_004A2764_EDA0->color2 = cHUDRadar_renderTracker_shadowColour;
    D_004A2764_EDA0->scale = D_004A4EC0;
    ((cGfx_EDA0*)GrMan)->stateTop->SetPrim(10);
    cFont_centertext(D_004A2764_EDA0, unk_000[0], unk_000[1], buf);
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
        ((cGfx_EDA0*)GrMan)->stateTop->SetPrim(10);
        *(short*)((char*)((cGfx_EDA0*)GrMan)->stateTop + 0x10) = atex->GetHandle();
        GrMan->RenderTriStrip(4, (tBxVertex*)verts, 0);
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
    corner.x = unk_010 - 5.499532222747803f;
    corner.y = barTop;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[0].pos = corner;
    corner.x = unk_010 + 5.499532222747803f;
    corner.y = barTop;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[1].pos = corner;
    corner.x = unk_010 - 5.499532222747803f;
    corner.y = barBottom;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[2].pos = corner;
    corner.x = unk_010 + 5.499532222747803f;
    corner.y = barBottom;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[3].pos = corner;
    ((cGfx_EDA0*)GrMan)->stateTop->SetPrim(9);
    *(short*)((char*)((cGfx_EDA0*)GrMan)->stateTop + 0x10) = tex->GetHandle();
    GrMan->RenderTriStrip(4, (tBxVertex*)verts, 0);

    float markY = barTop + (barBottom - barTop) * frac;
    corner.x = unk_010 - 2.7497661113739014f;
    corner.y = barTop;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[0].pos = corner;
    corner.x = unk_010 + 2.7497661113739014f;
    corner.y = barTop;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[1].pos = corner;
    corner.x = unk_010 - 2.7497661113739014f;
    corner.y = markY;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[2].pos = corner;
    corner.x = unk_010 + 2.7497661113739014f;
    corner.y = markY;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[3].pos = corner;
    for (int i = 0; i < 4; i++) {
        verts[i].r = 0x80;
        verts[i].g = 0;
        verts[i].b = 0;
    }
    ((cGfx_EDA0*)GrMan)->stateTop->SetPrim(10);
    *(short*)((char*)((cGfx_EDA0*)GrMan)->stateTop + 0x10) = -1;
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
            char* otherRider = race->riders[i];
            if (((cBeing_EDA0*)(otherRider + 0x6C0))->isHuman()) {
                prim = 13;
                icon = 3;
            } else {
                prim = 0xE;
                icon = 2;
            }
        }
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
        ((cGfx_EDA0*)GrMan)->stateTop->SetPrim(prim);
        *(short*)((char*)((cGfx_EDA0*)GrMan)->stateTop + 0x10) = iconTexture->GetHandle();
        GrMan->RenderTriStrip(4, (tBxVertex*)verts, 0);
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
            ((cGfx_EDA0*)GrMan)->stateTop->SetPrim(11);
            *(short*)((char*)((cGfx_EDA0*)GrMan)->stateTop + 0x10) = iconTexture->GetHandle();
            GrMan->RenderTriStrip(4, (tBxVertex*)verts, 0);
        }
    }
    ((cGfx_EDA0*)GrMan)->stateTop--;
    GrMan->PopView();
    unk_034 = me;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", cHUDRadar_renderSplitTracker);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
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

class cGfx_FB40 {
public:
    char pad[0xE84];
    sGs_FB40* stateTop;
    char padE88[0x10D8 - 0xE88];
    void PushState() { stateTop[1] = stateTop[0]; stateTop++; }
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3();
    virtual void v4(); virtual void v5(); virtual void v6(); virtual void v7();
    virtual void v8(); virtual void v9(); virtual void v10(); virtual void v11();
    virtual void v12(); virtual void v13(); virtual void v14(); virtual void v15();
    virtual void v16(); virtual void v17(); virtual void v18(); virtual void v19();
    virtual void v20(); virtual void v21(); virtual void v22(); virtual void v23();
    virtual void v24(); virtual void v25(); virtual void v26(); virtual void v27();
    virtual void v28(); virtual void v29();
    virtual void PushView();
    virtual void PopView();
    virtual void v32();
    virtual void SetView(void*);
    virtual void v34(); virtual void v35(); virtual void v36(); virtual void v37();
    virtual void v38(); virtual void v39(); virtual void v40(); virtual void v41();
    virtual void v42(); virtual void v43(); virtual void v44(); virtual void v45();
    virtual void v46(); virtual void v47(); virtual void v48(); virtual void v49();
    virtual void v50(); virtual void v51(); virtual void v52(); virtual void v53();
    virtual void v54(); virtual void v55(); virtual void v56(); virtual void v57();
    virtual void v58(); virtual void v59(); virtual void v60(); virtual void v61();
    virtual void v62(); virtual void v63(); virtual void v64(); virtual void v65();
    virtual void v66(); virtual void v67(); virtual void v68(); virtual void v69();
    virtual void RenderTriStrip(int n, sVert_FB40* v, int flags);
};
extern sGs_FB40 sDrawState_s_defaultDrawState_FB40 __asm__("sDrawState_s_defaultDrawState");
extern t4Matrix t4mat_Identity;

// The rider's cBeing interface (rider + 0x6C0), slots in the prototype's order (as in seg/seg_1FBE38).
struct t4Vector;
struct t4Matrix;
struct tInstanceRecord;
class cBeing_FB40 {
public:
    virtual ~cBeing_FB40();
    virtual const t4Vector* getVelocity() const;
    virtual int isIntersecting(tInstanceRecord* rec) const;
    virtual void applyBoost(const t4Vector& impulse);
    virtual const t4Vector* getPosition() const;
    virtual const t4Matrix* getTransform() const;
    virtual int getAIIndex() const;
    virtual bool isHuman() const;
};

struct sTex_FB40 {
    int handle;     // 0x00
    char pad4[8];
    int GetHandle() { return handle; }
    float v0;       // 0x0C
    float u0;       // 0x10
    float u1;       // 0x14
    float v1;       // 0x18
};
// Trophy-room icon table (cHUDRadar_init loads the textures): name hash, icon size, texture.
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

struct sTrophyBox_FB40 {
    char pad[0x20];
    float x, y, w, h;   // 0x20
    float scale;        // 0x30
    int last;           // 0x34
};

extern int cHUDRadar_showRadarFlag;
extern char* cHUDRadar_markerTable;

// The race (SSXApp->0x84->0xC; as in seg/seg_1FBE38): rider objects at 0x28, rider count at 0x78.
struct sRace_FB40 {
    char pad[0x28];
    char* riders[6];    // 0x28
    char* players[12];  // 0x40
    char pad70[0x8];
    int count;          // 0x78
};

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
 * It has cHUDRadar_renderTracker's early-outs and lateral-offset smoothing (the offsets are updated but not used here). The line
 * (icon 0, 5.5 px wide) runs down the left edge of the tracker rectangle (+0x20..+0x2C) when @p right is set and down
 * its right edge otherwise, covering the 10000-unit window centred on the viewer at +0x30 pixels per unit. Each racer
 * inside the window is drawn beside the line at its distance (the viewer icon 8, humans icon 10, AI racers icon 9;
 * layers 12, 13, 14), and so are the course markers (half of icon 5 + type, with cHUDRadar_renderTracker's type-1 rule). Icons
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
    if (cHUDRadar_ridersResetFlag != 0)
        return;
    if (cHUDRadar_showRadarFlag == 0)
        return;
    if (((char*)rider) == 0)
        return;
    sMarker_FB40* markers = (sMarker_FB40*)cHUDRadar_markerTable;
    sRadarHeader* course = cHUDRadar_mpRadarHeader;
    if (course == 0)
        return;
    int me = ((cBeing_FB40*)(&VPTR_AT(rider, sizeof(cRiderState))))->getAIIndex();
    sRace_FB40* race = (sRace_FB40*)SSXApp->Game->AI;
    float myDist = cHUDRadar_riderSlots[me].mDistance;
    float myPos = cHUDRadar_riderSlots[me].mLateralPos;
    int n = race->count;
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
                d = limitStep_FB40(d, cHUDRadar_riderSlots[i].mRelLateralPos, 46.29629898071289f);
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
    ((cGfx_FB40*)GrMan)->PushState();
    *((cGfx_FB40*)GrMan)->stateTop = sDrawState_s_defaultDrawState_FB40;
    ((cGfx_FB40*)GrMan)->stateTop->f4_23 = 2;
    ((cGfx_FB40*)GrMan)->stateTop->f4_20 = 0;
    ((cGfx_FB40*)GrMan)->stateTop->f4_12 = 20;
    ((cGfx_FB40*)GrMan)->stateTop->f4_2 = 5;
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
    corner.x = x - 2.7497661113739014f;
    corner.y = bottom;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[0].pos = corner;
    corner.x = x + 2.7497661113739014f;
    corner.y = bottom;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[1].pos = corner;
    corner.x = x - 2.7497661113739014f;
    corner.y = top;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[2].pos = corner;
    corner.x = x + 2.7497661113739014f;
    corner.y = top;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[3].pos = corner;
    ((cGfx_FB40*)GrMan)->stateTop->SetPrim(9);
    *(short*)((char*)((cGfx_FB40*)GrMan)->stateTop + 0x10) = tex->GetHandle();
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
            char* otherRider = race->riders[i];
            if (((cBeing_FB40*)(otherRider + 0x6C0))->isHuman()) {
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
            fadeAlpha = 1.0f - (topFade - y0) * 0.01666666753590107f;
        else if (y1 > bottomFade)
            fadeAlpha = 1.0f - (y1 - bottomFade) * 0.01666666753590107f;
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
        ((cGfx_FB40*)GrMan)->stateTop->SetPrim(prim);
        *(short*)((char*)((cGfx_FB40*)GrMan)->stateTop + 0x10) = iconTexture->GetHandle();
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
                fadeAlpha = 1.0f - (topFade - y0) * 0.01666666753590107f;
            else if (y1 > bottomFade)
                fadeAlpha = 1.0f - (y1 - bottomFade) * 0.01666666753590107f;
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
            ((cGfx_FB40*)GrMan)->stateTop->SetPrim(11);
            *(short*)((char*)((cGfx_FB40*)GrMan)->stateTop + 0x10) = iconTexture->GetHandle();
            GrMan->RenderTriStrip(4, (tBxVertex*)verts, 0);
        }
    }
    ((cGfx_FB40*)GrMan)->stateTop--;
    GrMan->PopView();
    unk_034 = me;
}
#endif


//100%
INCLUDE_ASM("fe/ovstatetrophy", setRadarRiderResetFlag);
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
INCLUDE_ASM("fe/ovstatetrophy", setRadarCourseData);
#ifdef SKIP_ASM
extern char* cHUDRadar_markerTable;
extern "C" void resetRadarRiders(void);

/**
 * Installs the course-progress data of a resolved world chunk (kind 21 in cPS2ChunkResolve_resolve).
 *
 * Stores @p data in cHUDRadar_mpRadarHeader, its path node table (getPathNodes: data + mPathNodeOffset) in
 * cHUDRadar_segmentTable and its marker table (getMarkers: data + mMarkerOffset) in cHUDRadar_markerTable, then resets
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
    cHUDRadar_markerTable = markers;
    resetRadarRiders();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", clearRadarCourseData);
#ifdef SKIP_ASM
extern char* cHUDRadar_markerTable;

/**
 * Forgets the course-progress data: clears cHUDRadar_mpRadarHeader, cHUDRadar_segmentTable and cHUDRadar_markerTable (cPS2ChunkResolve_unresolve calls it).
 */
extern "C" void clearRadarCourseData(void)
{
    cHUDRadar_mpRadarHeader = 0;
    cHUDRadar_segmentTable = 0;
    cHUDRadar_markerTable = 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", updateRadarRider);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" float getRadarRiderLateralPos(int i);


/**
 * Updates rider @p i's course progress: its distance along the course, current segment and lateral position.
 *
 * Does nothing without course data or for an index past the race's rider count. The distance is mCourseLength minus
 * cRider_getDistanceLeft; unless the slot's mReset is set it may change by at most 138.89 per call. At or below 0 the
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
        float lim = 138.88890075683594f;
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
INCLUDE_ASM("fe/ovstatetrophy", getRadarRiderLateralPos);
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
INCLUDE_ASM("fe/ovstatetrophy", resetRadarRiders);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern int cHUDRadar_ridersResetFlag;

/**
 * Resets all six rider slots of the course-progress table cHUDRadar_riderSlots.
 *
 * Each slot gets its reset flag set and its segment, distance, position and smoothed offset cleared; then cHUDRadar_ridersResetFlag is
 * set so the trackers wait for the next update (updateRadarRiders).
 */
extern "C" void resetRadarRiders(void)
{
    int i;
    for (i = 0; i < 6; i++) {
        cHUDRadar_riderSlots[i].Reset();
    }
    cHUDRadar_ridersResetFlag = 1;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", cOVState_PRIVATEMESSAGE_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" void cUIScreen_playFrame(void* screen, int a1, int a2);
extern "C" void cOVState_onCreateScreen(void* self);
extern "C" void cUITextScroll_setInputMap(void* self, int a1);
extern char str_282ReadPrivateMessage_b[];
extern char str_TextFromX_b[];
extern char str_AgreementSlider_b[];
extern char str_ChatUpArrow_b[];
extern char str_ChatDownArrow_b[];
extern char str_slideroutline2_b[];
extern char str_textScrollChat_b[];
extern tARGB cOVState_PRIVATEMESSAGE_chatSelectedColour;

/**
 * Builds the in-race private-message screen ("282ReadPrivateMessage") of the online chat overlay (overlay id 40).
 *
 * Shows "TextFromX" with the opponent's name (cBENetworkInterface_networkOpt.strOpponentName, as an ASCII string).
 * "AgreementSlider" becomes a vertical scroll bar (mAttr bit 0) with "ChatUpArrow", "ChatDownArrow" and
 * "slideroutline2" as its mpUpArrow, mpDownArrow and mpHideOnEmpty and meHideState 2. The chat scroller
 * "textScrollChat" gets bit 0 of mAttrTextScroll and input map 1 (cUITextScroll_setInputMap), is shown, gets the wrap
 * bit (mAttr 0x80), the colour (1, 0, 0, 0) through its virtual slot 11, mSelectedColour cOVState_PRIVATEMESSAGE_chatSelectedColour and the scroll bar
 * as mpScrollBar. Ends with cOVState_onCreateScreen; returns early when the screen cannot be added. "AgreementSlider"
 * is used without a null check.
 */
void cOVState_PRIVATEMESSAGE::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_282ReadPrivateMessage_b), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen == 0)
        return;
    cUIScreen_playFrame(screen, 0, 0);
    cUIText* fromText = (cUIText*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextFromX_b));
    if (fromText != 0)
    {
        fromText->setVisible(1);
        cBE_getInterface_Fv(SSXApp->BE, 7);
        fromText->setAsciiString(cBENetworkInterface_networkOpt.strOpponentName);
    }
    cUIScrollBar* scrollBar = (cUIScrollBar*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_AgreementSlider_b));
    scrollBar->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    void* upArrow = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ChatUpArrow_b));
    void* downArrow = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ChatDownArrow_b));
    void* sliderOutline = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_slideroutline2_b));
    scrollBar->mpUpArrow = (cUIThing*)upArrow;
    scrollBar->mpDownArrow = (cUIThing*)downArrow;
    scrollBar->mpHideOnEmpty = (cUIThing*)sliderOutline;
    scrollBar->meHideState = 2;
    cUITextScroll* chatScroll =
        (cUITextScroll*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_textScrollChat_b));
    if (chatScroll != 0)
    {
        chatScroll->mAttrTextScroll.mMode = 1;
        cUITextScroll_setInputMap(chatScroll, 1);
        chatScroll->setVisible(1);
        chatScroll->mAttr.mWrap = 1;
        chatScroll->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
        chatScroll->mSelectedColour = cOVState_PRIVATEMESSAGE_chatSelectedColour;
        chatScroll->mpScrollBar = scrollBar;
    }
    cOVState_onCreateScreen(this);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", cOVState_PRIVATEMESSAGE_onGainTransition);
#ifdef SKIP_ASM
extern char str_empty_e[];
extern "C" int cGameComm_getQueuedChat(cGameComm* a, char* name, int len);

/**
 * Starts the chat overlay: on the first transition it shows a waiting incoming message, or else opens the keyboard.
 *
 * When @p bFirstTime is set it reads an incoming chat packet into mszMessage (cGameComm_getQueuedChat, up to 65
 * bytes) and appends it as the opponent's line (addChatLine); without one it opens the keyboard (openKeyboard with
 * empty texts and a 61-character limit).
 *
 * Likely bug: 65 bytes are allowed into mszMessage, which is 0x40 bytes; the 65th lands on the next word (unk_0DC,
 * where createKeyboard keeps its textObj).
 *
 * @param bFirstTime  nonzero on the first transition
 * @return true (the transition is done)
 */
bool cOVState_PRIVATEMESSAGE::onGainTransition(int bFirstTime)
{
    if (bFirstTime != 0) {
        char* message = mszMessage;
        if (cGameComm_getQueuedChat(cGameComm_mGameComm, message, 65) != 0) {
            addChatLine(message, 0);
        } else {
            openKeyboard(0, str_empty_e, str_empty_e, 0, 0, 61);
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", cOVState_PRIVATEMESSAGE_addChatLine);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cBXString_Concat(void* self, const char* str);
extern "C" void cUITextScroll_addAsciiString(void* text, char* str);
extern "C" void trimAndRestoreTextScroll(void* list, int keep, unsigned int sel, int a3, int pos, int a5, int a6, int trim);
extern char str_textScrollChat_b[];
extern char str_colon_sp_b[];


/**
 * Appends a chat line "<name>: <text>" to the chat overlay's scroller.
 *
 * Finds "textScrollChat" and does nothing without it. It saves the scroller's mLineSize, mSelectedIndex and
 * mLinesOffset, builds the line in a cBXString from our name (cBENetworkInterface_networkOpt.strMyName) when @p
 * ownMessage is set or the opponent's (cBENetworkInterface_networkOpt.strOpponentName) otherwise, ": " (str_colon_sp_b)
 * and @p text, adds it with cUITextScroll_addAsciiString, then trimAndRestoreTextScroll trims the scroller to 30 lines
 * and restores its scroll state from the saved values.
 *
 * @param text  the message text
 * @param ownMessage  nonzero for our own message, 0 for the opponent's
 */
void cOVState_PRIVATEMESSAGE::addChatLine(char* text, int ownMessage)
{
    cUITextScroll* obj = (cUITextScroll*)((char*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_textScrollChat_b)));
    if (((char*)obj) == 0) {
        return;
    }
    unsigned short lineCount = obj->mLineSize;
    unsigned short selectedIndex = obj->mSelectedIndex;
    unsigned short linesOffset = obj->mLinesOffset;
    cBE_getInterface_Fv(SSXApp->BE, 7);
    if (ownMessage != 0) {
        cBXString lineText(cBENetworkInterface_networkOpt.strMyName);
        cBXString_Concat(&lineText, str_colon_sp_b);
        cBXString_Concat(&lineText, text);
        cUITextScroll_addAsciiString(obj, lineText.Str);
    } else {
        cBXString lineText(cBENetworkInterface_networkOpt.strOpponentName);
        cBXString_Concat(&lineText, str_colon_sp_b);
        cBXString_Concat(&lineText, text);
        cUITextScroll_addAsciiString(obj, lineText.Str);
    }
    trimAndRestoreTextScroll(obj, 0x1E, 8, lineCount, selectedIndex, linesOffset, 0, 1);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", cOVState_PRIVATEMESSAGE_onUpdate);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void* cOVState_onUpdate(void* self);
extern "C" void* cUIStateStack_popToState(void* list);
extern "C" int cGameComm_getQueuedChat(cGameComm* a, char* name, int len);

/**
 * Updates the chat overlay each frame: closes it when the online pause runs out and shows incoming messages.
 *
 * After cOVState_onUpdate, if cGameComm_mGameComm exists and its mPauseTimeout or mOverlayTimeout has reached 0, it
 * closes the engine's popups (cUIStateStack_popToState on the state stack) and sets this state's mAttrState to mode 7 with
 * mPendingDelete. While the screen exists it then reads an incoming chat packet into mszMessage
 * (cGameComm_getQueuedChat, up to 65 bytes) and appends it as the opponent's line (addChatLine).
 */
void cOVState_PRIVATEMESSAGE::onUpdate()
{
    cOVState_onUpdate(this);
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0) {
        int ok = gameComm->mPauseTimeout == 0 || gameComm->mOverlayTimeout == 0;
        if (ok) {
            cUIStateStack_popToState(&mpEngine->mStateStack);
            mAttrState = (mAttrState & ~0x3F00) | 0x780;
        }
    }
    if (mpScreen != 0) {
        char* message = mszMessage;
        if (cGameComm_getQueuedChat(cGameComm_mGameComm, message, 65) != 0) {
            addChatLine(message, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", cOVState_PRIVATEMESSAGE_onPopupEvent);
#ifdef SKIP_ASM
/**
 * Forgets the chat overlay's keyboard popup (mpKeyboard) when that popup reports kONPOPUPDESTROY.
 *
 * @param pPopup  the popup that sent the event
 * @param Event  the event id; only kONPOPUPDESTROY is handled
 */
void cOVState_PRIVATEMESSAGE::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    if (Event == cUIState::kONPOPUPDESTROY) {
        if (pPopup == mpKeyboard) {
            mpKeyboard = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", cOVState_PRIVATEMESSAGE_onWidgetEvent);
#ifdef SKIP_ASM
extern char str_empty_e[];
extern "C" void cOVState_onWidgetEvent(void* self);
extern "C" void cGameComm_sendChat(cGameComm* a, char* name);
// PORT: cUIStateStack_pop returns the last node it touched; bound with its value return.
void* cUIStateStack_pop_r(void* list, int a1) __asm__("cUIStateStack_pop");
extern "C" int strlen(const char* s);

/**
 * Handles the chat overlay's widget events: closing it, opening the keyboard and sending the typed message.
 *
 * Ignored without a screen. kONPREV, while no keyboard is open, pops the top state (cUIStateStack_pop on the engine's
 * stack) and sets this state's mAttrState to mode 7 with mPendingDelete. kONNEXT, while no keyboard is open, opens the
 * keyboard (openKeyboard, empty texts, 61 characters) and calls setIncludeKey(75, 1, 2) on it. kONKEYBOARDEND first
 * shows any incoming message (cGameComm_getQueuedChat, addChatLine), then sends the keyboard's mszEditString when it
 * is not empty (cGameComm_sendChat on cGameComm_mGameComm) and appends it as our own line. Other events go to
 * cOVState_onWidgetEvent. kONKEYBOARDEND reads mpKeyboard without checking that one is open.
 *
 * @param pWidget  the widget (not read)
 * @param Event  the event id
 */
void cOVState_PRIVATEMESSAGE::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    if (mpScreen == 0) {
        return;
    }
    switch (Event) {
    case cUIState::kONPREV:
        if (mpKeyboard == 0) {
            cUIStateStack_pop_r(&mpEngine->mStateStack, 1);
            mAttrState = (mAttrState & ~0x3F00) | 0x780;
        }
        break;
    case cUIState::kONNEXT:
        if (mpKeyboard == 0) {
            openKeyboard(0, str_empty_e, str_empty_e, 0, 0, 61);
            mpKeyboard->setIncludeKey(75, 1, 2);
        }
        break;
    case cUIState::kONKEYBOARDEND: {
        char* message = mszMessage;
        if (cGameComm_getQueuedChat(cGameComm_mGameComm, message, 65) != 0) {
            addChatLine(message, 0);
        }
        char* typedText = mpKeyboard->mszEditString;
        if (strlen(typedText) != 0) {
            cGameComm_sendChat(cGameComm_mGameComm, typedText);
            addChatLine(typedText, 1);
        }
        break;
    }
    default:
        cOVState_onWidgetEvent(this);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", cOVState_PRIVATEMESSAGE_openKeyboard);
#ifdef SKIP_ASM

/**
 * Opens the chat overlay's keyboard with a prompt and a starting text.
 *
 * createKeyboard creates and pushes the keyboard popup (mpKeyboard), setStatic2 sets its static (prompt) text to
 * @p staticText and setInputText its edit text to @p inputText.
 *
 * @param textObj  stored in unk_0DC by createKeyboard (the callers pass 0)
 * @param staticText  the prompt text (a char*)
 * @param inputText  the initial edit text (a char*)
 * @param password  nonzero for a password keyboard
 * @param miscData  the popup's miMiscData
 * @param maxChars  the text length limit
 */
void cOVState_PRIVATEMESSAGE::openKeyboard(int textObj, char* staticText, char* inputText, int password, int miscData,
                                           int maxChars)
{
    createKeyboard(textObj, password, miscData, maxChars);
    mpKeyboard->setStatic2(staticText);
    mpKeyboard->setInputText(inputText);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", cOVState_PRIVATEMESSAGE_createKeyboard);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cKeyboardPopup_cKeyboardPopup(void* mem, void* engine, void* owner, int a3, int a4);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern char str_cKeyboardPopup_b[];

/**
 * Creates the chat overlay's keyboard popup and pushes it on the UI state stack.
 *
 * Allocates a 1092-byte cKeyboardPopup ("cKeyboardPopup", flags 0x100), constructs it for this state's engine with this
 * state as owner, @p password and controller bits 0xF, stores it in mpKeyboard and pushes it with
 * cUIStateStack_pushPopup on the state stack of the screen's engine (mpScreen->mpState->mpEngine). Then it sets the
 * popup's miMiscData to @p miscData, setMaxCharacters(@p maxChars), meType 0, includes key 75 and keys 0..13
 * (setIncludeKey, setIncludeQuickKeyRow), sets mbCallParentsUpdate and stores @p textObj in unk_0DC.
 *
 * @param textObj  stored in unk_0DC (the callers pass 0)
 * @param password  nonzero for a password keyboard
 * @param miscData  the popup's miMiscData
 * @param maxChars  the text length limit
 */
void cOVState_PRIVATEMESSAGE::createKeyboard(int textObj, int password, int miscData, int maxChars)
{
#if RETAIL_VTABLES
    void* keyboard = cKeyboardPopup_cKeyboardPopup(cMemMan_alloc(1092, str_cKeyboardPopup_b, 0x100, 0), mpEngine, this,
                                                   password, 0xF);
#else
    void* keyboard = new (str_cKeyboardPopup_b, 0x100, 0) cKeyboardPopup(mpEngine, this, password, 0xF);
#endif /* RETAIL_VTABLES */
    mpKeyboard = (cKeyboardPopup*)keyboard;
    cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, keyboard);
    mpKeyboard->miMiscData = miscData;
    mpKeyboard->setMaxCharacters(maxChars);
    mpKeyboard->meType = 0;
    mpKeyboard->setIncludeKey(75, 1, 2);
    mpKeyboard->setIncludeQuickKeyRow(1);
    mpKeyboard->mbCallParentsUpdate = 1;
    // unk_0DC has no evidence-backed name; it stays an offset store
    *(int*)((char*)this + 0xDC) = textObj;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", cOVState_PROFILE_cOVState_PROFILE);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int cBENewPlayerInterface_getPlayerCtrlID(void* iface, int i);
/**
 * Constructs the in-game profile (load/save) overlay for the controller that opened it.
 *
 * Runs cFEMemCard_cFEMemCard2 (the memory card screen base, type 0), sets the state id (+0xC) to 0x24, installs
 * cOVState_PROFILE_vtbl, stores @p parentOverlay (the overlay to return to) at +0x278 and clears +0x1CC, +0x22C and +0x230.
 * Then turns @p ucActiveControl into a controller index and stores at +0x1CC which player (one, or two in a two-player race)
 * uses that controller (cBENewPlayerInterface_getPlayerCtrlID).
 *
 * Likely bug (also in On Tour): the loop shifts @p ucActiveControl right by the loop counter each pass (1, then 2 more, ...)
 * instead of by 1, so bits 0 and 1 give controllers 0 and 1 but bit 2 gives 1 and bit 3 gives 2.
 *
 * @param pEngine  the UI engine
 * @param ucActiveControl  bit mask of the active controller (On Tour ucActiveControl)
 * @param parentOverlay  the overlay to return to (On Tour ov, kept in mParentOV)
 */
cOVState_PROFILE::cOVState_PROFILE(cUIEngine* pEngine, unsigned char ucActiveControl, int parentOverlay)
    : cFEMemCard(pEngine, 0)
{
    int idx = 0;
    mHashName = 36;
    mParentOV = parentOverlay;
    mPlayerIdx = 0;
    mIsOn = 0;
    mIsHidden = 0;
    int i;
    for (i = 1; i < 9; i++) {
        ucActiveControl >>= i;
        if (ucActiveControl == 0) {
            idx = i - 1;
            break;
        }
    }
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 1);
    cBE_getInterface_Fv(cBE_getBE(), 0);
    int lim = 1;
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) lim = 2;
    for (int n = 0; n < lim; n++) {
        if (cBENewPlayerInterface_getPlayerCtrlID(iface, n) == idx) {
            mPlayerIdx = n;
            break;
        }
    }
}
#endif

