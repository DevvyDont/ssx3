#include "vtable.h"
#include "common.h"
#include "ealib/shape.h"
#include "ui/uidata.h"
#include "fe/ovstatehud.h"
#include "ui/uiscreen.h"
#include "ui/uiinput.h"
#include "ui/uistate.h"
#include "ui/uiengine.h"
#include "ui/uilistbox.h"
#include "ui/uiicon.h"
#include "render/ps2graphicsman.h"
#include "util/locale.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/festaterewards.h"
#include "libc.h"

//100%
INCLUDE_ASM("ui/uiengine", UIAsciiToUnicode__FPUsPCc);
#ifdef SKIP_ASM
/**
 * Widens a NUL-terminated byte string to 16-bit characters.
 *
 * Each byte goes through a (char) cast, so bytes 0x80-0xFF are sign-extended to 0xFF80-0xFFFF rather than
 * mapped to U+0080-U+00FF.
 *
 * @param dst  destination buffer of 16-bit characters, including room for the terminator
 * @param src  NUL-terminated byte string
 */
void UIAsciiToUnicode(unsigned short* dst, const char* src)
{
    for (; *src != 0; src++, dst++) {
        *dst = (char)*(unsigned char*)src;
    }
    *dst = 0;
}
#endif

//100%
INCLUDE_ASM("ui/uiengine", __9cUIEngine);
#ifdef SKIP_ASM
/**
 * Constructs a UI engine: clears its interface pointers and builds its state stack, animation bank and texture bank.
 *
 * Zeroes the six interface pointers, constructs the state stack (its two lists) and the empty texture bank, and points
 * the animation and texture banks back at the engine. cFE::cFE and the load-screen loaders build their UI with it.
 */
cUIEngine::cUIEngine()
    : mpCustom(0), mpData(0), mpFontInterface(0), mpInput(0), mpLocaleInterface(0), mpSound(0)
{
    mTextureBank.mpTextureTableHeader = 0;
    mTextureBank.mpTexturesIDs = 0;
    mTextureBank.mNumTextureIDs = 0;
    mTextureBank.mpElements = 0;
    mTextureBank.mNumElements = 0;
    mAnimBank.mpEngine = this;
    mTextureBank.mpEngine = this;
}
#endif

//100%
INCLUDE_ASM("ui/uiengine", _$_9cUIEngine);
#ifdef SKIP_ASM
/**
 * Destroys a UI engine: deletes its custom, input and sound interfaces, frees its data and destroys its texture bank
 * and state stack.
 *
 * Deletes the custom, input and sound interfaces through their virtual destructors and frees the loaded data; the
 * font and locale interfaces are left alone. The texture bank and then the state stack are destroyed as members.
 */
cUIEngine::~cUIEngine()
{
    delete mpCustom;
    if (mpData) {
        cMemMan_free(mpData);
    }
    delete mpInput;
    delete mpSound;
}
#endif

//100%
INCLUDE_ASM("ui/uiengine", loadFile__9cUIEnginePCc);
#ifdef SKIP_ASM
extern "C" void* FILE_load(const char* name, int flags);

/**
 * Loads a UI file ("<name>.lui") and sets up its animation and texture banks from the blocks it contains.
 *
 * @param pszFilename  base name of the UI file
 * @return 1 (the load result is not checked)
 */
int cUIEngine::loadFile(const char* pszFilename)
{
    char name[100];
    sprintf(name, "%s.lui", pszFilename);
    char* file = (char*)FILE_load(name, 0);
    mpData = file;
    tUIHeaderBlock* header = (tUIHeaderBlock*)file;
    mAnimBank.setData(file + header->mAnimBlockOffset);
    file = mpData;
    header = (tUIHeaderBlock*)file;
    mTextureBank.setData(pszFilename, file + header->mTextureBlockOffset);
    return 1;
}
#endif

//100%
INCLUDE_ASM("ui/uiengine", cUIEngine_addScreenByHashName);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc is the game's tagged operator new(size, tag, flags, d); bound by asm label.
extern "C" void* cList_cList(void* self);
extern "C" void tAttrScreen_tAttrScreen(void* self);
// PORT: cUIThing_cUIThing really takes (self, a, b); the unit's other caller uses a 1-arg declaration.
void* cUIThing_cUIThing_3(void* self, int a, int b) __asm__("cUIThing_cUIThing");
extern void* cUIScreen_vtbl_view[] __asm__("cUIScreen_vtbl");
extern void* cUIGroup_vtbl_view[] __asm__("cUIGroup_vtbl");

// cUIScreen (ui/uiscreen.h) as its inlined constructor writes it: members under cUIScreen's names; the root group is
// split into its start (its cUIThing), its vptr and its cList.
struct sUIScreenD4 {
    sUIScreenD4* next;          // 0x0
    sUIScreenD4* prev;          // 0x4
    void** vt;                  // 0x8
    int mpBuffer;               // 0xC
    int mpScreenHeader;         // 0x10
    char mAttrScreen[4];        // 0x14
    char mThreads[0x1C];        // 0x18
    int mpKeyframeBlock;        // 0x34
    int mpObjectBlock;          // 0x38
    int mppObjectList;          // 0x3C
    char mRootGroup[8];         // 0x40
    void** rootGroupVtbl;       // 0x48
    char pad4C[0xB4 - 0x4C];
    char rootGroupList[0x1C];   // 0xB4
    void* mpState;              // 0xD0
};
struct sUIScrEnt { unsigned int hash; int offset; };
struct sUIScrTbl { unsigned int count; sUIScrEnt ents[1]; };

/**
 * Creates a screen from the loaded UI file's screen with the given name hash and adds it to a state.
 *
 * A new cUIScreen is allocated unless @p screen supplies one; the state gets the screen and then its widgets
 * are
 * created. A hash missing from the file is not checked for.
 *
 * @param owner  the state that owns the screen (On Tour cUIState* pState)
 * @param hash  the screen's name hash (On Tour hashname)
 * @param screen  an existing screen object to fill, or 0 to allocate one
 * @return the screen
 */
void* cUIEngine::addScreenByHashName(cUIState* owner, unsigned int hash, void* screen)
{
    char* bank = mpData;
    sUIScrTbl* tbl = (sUIScrTbl*)(bank + *(int*)(bank + 0xC));
    sUIScrEnt* found = 0;
    sUIScrEnt* screenOffset = tbl->ents;
    for (unsigned int i = 0; i < tbl->count; i++, screenOffset++) {
        if (screenOffset->hash == hash) {
            found = screenOffset;
            break;
        }
    }
    char* data = (char*)tbl + found->offset;
    if (screen == 0) {
#if RETAIL_VTABLES
        sUIScreenD4* newScreen = new ("UIScreen", 0x100, 0) sUIScreenD4;
        newScreen->prev = newScreen;
        newScreen->next = newScreen;
        newScreen->vt = cUIScreen_vtbl_view;
        newScreen->mpBuffer = 0;
        newScreen->mpScreenHeader = 0;
        tAttrScreen_tAttrScreen(newScreen->mAttrScreen);
        cList_cList(newScreen->mThreads);
        newScreen->mpKeyframeBlock = 0;
        newScreen->mpObjectBlock = 0;
        newScreen->mppObjectList = 0;
        cUIThing_cUIThing_3(newScreen->mRootGroup, 0, 0);
        newScreen->rootGroupVtbl = cUIGroup_vtbl_view;
        cList_cList(newScreen->rootGroupList);
        newScreen->mpState = ((void*)owner);
        screen = newScreen;
#else
        screen = new ("UIScreen", 0x100, 0) cUIScreen(owner);
#endif /* RETAIL_VTABLES */
    }
    ((cUIScreen*)screen)->setData((tUIScreenHeader*)data);
    owner->addScreen((cUIScreen*)screen);
    ((cUIScreen*)screen)->createAllObjects();
    return screen;
}
#endif

//100%
INCLUDE_ASM("ui/uiengine", render2D__9cUIEngine);
#ifdef SKIP_ASM
struct sUIRS_7DF8 {
    unsigned int f0_0 : 2;
    unsigned int f0_2 : 2;
    unsigned int f0_4 : 28;
    unsigned int f4_0 : 2;
    unsigned int f4_2 : 5;
    unsigned int f4_7 : 5;
    unsigned int f4_12 : 8;
    unsigned int f4_20 : 2;
    unsigned int f4_22 : 1;
    unsigned int f4_23 : 2;
    unsigned int f4_25 : 7;
    int f8;
    int fC;
    int f10;
};

class cUICtx_7DF8 {
public:
    char pad0[0xE84];
    sUIRS_7DF8* top;
    char pad1[0x10D8 - 0xE88];
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05();
    virtual void v06();
    virtual void v07();
    virtual void v08();
    virtual void v09();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void PushViewport();
    virtual void PopViewport();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void SetViewportOrthographic(int a, int b, float x, float y, float w, float h, float zn, float zf);
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v30();
    virtual void PushView();
    virtual void PopView();
    virtual void v33();
    virtual void SetView1(void* p);
};

// Typed view of the render context (the unit declares GrMan as void* later).
extern cUICtx_7DF8* GrMan_7df8 __asm__("GrMan");
extern sUIRS_7DF8 sDrawState_s_defaultDrawState_7df8 __asm__("sDrawState_s_defaultDrawState");

static inline void setF4_22_7DF8(sUIRS_7DF8* rs, int v) { rs->f4_22 = v; }
static inline void setF4_23_7DF8(sUIRS_7DF8* rs, int v) { rs->f4_23 = v; }
static inline void setF4_20_7DF8(sUIRS_7DF8* rs, int v) { rs->f4_20 = v; }
static inline void setF4_12_7DF8(sUIRS_7DF8* rs, int v) { rs->f4_12 = v; }
static inline void setF4_2_7DF8(sUIRS_7DF8* rs, int v) { rs->f4_2 = v; }

/**
 * Draws a UI engine's 2D layer: sets up a 640x480 screen-space view and renders the state stack.
 *
 * Pushes a copy of the draw state and resets it to sDrawState_s_defaultDrawState, sets a 0..640 x 0..480 view (z -1..1)
 * and the identity matrix t4mat_Identity through GrMan virtuals, sets the 2D draw-state bits, then renders the state
 * stack (+0x18) with cUIStateStack::render2D and pops the draw state. cRealFE::render, the load screens and the game and app
 * render code call it each frame.
 */
void cUIEngine::render2D()
{
    cUICtx_7DF8* ctx = GrMan_7df8;
    ctx->top[1] = ctx->top[0];
    ctx->top++;
    *GrMan_7df8->top = sDrawState_s_defaultDrawState_7df8;
    GrMan->PushView();
    GrMan->PushViewport();
    GrMan->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, -1.0f, 1.0f, 0, 1);
    GrMan->SetView1(t4mat_Identity);
    setF4_22_7DF8(GrMan_7df8->top, 1);
    setF4_23_7DF8(GrMan_7df8->top, 2);
    setF4_20_7DF8(GrMan_7df8->top, 0);
    setF4_12_7DF8(GrMan_7df8->top, 20);
    setF4_2_7DF8(GrMan_7df8->top, 5);
    GrMan_7df8->top->f0_2 = 3;
    mStateStack.render2D();
    GrMan->PopViewport();
    GrMan->PopView();
    GrMan_7df8->top--;
}
#endif


//100%
INCLUDE_ASM("ui/uiengine", render3D__9cUIEngine);
#ifdef SKIP_ASM
/**
 * Draws a UI engine's 3D layer: calls cUIStateStack::render3D (empty) on the state stack (+0x18).
 *
 * cRealFE::render calls it just before cUIEngine::render2D.
 */
void cUIEngine::render3D()
{
    mStateStack.render3D();
}
#endif

//100%
INCLUDE_ASM("ui/uiengine", update__9cUIEngine);
#ifdef SKIP_ASM
/**
 * Updates a UI engine: polls its input object (+0xC, virtual slot 46), then updates the state stack (cUIStateStack::update on
 * +0x18).
 *
 * cRealFE::update, cFELoadScreen::update, the game loader and the app's UI loops call it.
 */
void cUIEngine::update()
{
    cUIInput* obj = mpInput;
    obj->update();
    mStateStack.update();
}
#endif
