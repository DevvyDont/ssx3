#include "vtable.h"
#include "common.h"
#include "render/font.h"
#include "bx/math3d.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "fe/ovstatehud.h"
#include "be/beintnewrace.h"
#include "fe/bxloadindicator.h"
#include "fe/festatelodge.h"
#include "render/ps2graphicsman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "util/locale.h"
#include "ui/uifontinterface.h"
#include "be/beintplayer.h"
#include "fe/fecustom.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "bx/mathconst.h"
#include "util/bxps2memcard.h"
#if !RETAIL_VTABLES
#include "ai/ai.h"                 // the local players for the HUD panels (onCreateScreen's host loop)
#include "ai/player.h"
#endif

//100%
INCLUDE_ASM("fe/bxloadindicator", __16cBXLoadIndicator);
#ifdef SKIP_ASM
/**
 * Constructs the loading indicator with everything cleared: no text, no indicator bits, animation frame 0, no font.
 */
cBXLoadIndicator::cBXLoadIndicator()
{
    mpLoadText = 0;
    mpFont = 0;
    mLoadIndicators = 0;
    mAnimFrame = 0.0f;
}
#endif

//100%
INCLUDE_ASM("fe/bxloadindicator", Init__16cBXLoadIndicator);
#ifdef SKIP_ASM
/**
 * Loads the loading indicator's text and font and clears its state.
 *
 * mpLoadText becomes the localized "kT_ovrcmnloading_b" string (its GetHashValue32 looked up through SSXApp->FELocale's
 * getStringByHash, slot 4) and mpFont the "fefont" font from the UI's font bank (cUIFontInterface::getFontByHashName on
 * SSXApp->Game->UI->mpFontInterface); mLoadIndicators and mAnimFrame are cleared. cGame::gainFocus calls it.
 *
 */
void cBXLoadIndicator::Init()
{
    mpLoadText = SSXApp->FELocale->getStringByHash(GetHashValue32("kT_ovrcmnloading"));
    cUIFontInterface* fonts = SSXApp->Game->UI->mpFontInterface;
    mpFont = fonts->getFontByHashName(GetHashValue32("fefont"));
    mLoadIndicators = 0;
    mAnimFrame = 0.0f;
}
#endif

//100%
INCLUDE_ASM("fe/bxloadindicator", DeInit__16cBXLoadIndicator);
#ifdef SKIP_ASM
/**
 * Releases the loading indicator's resources: forgets its text and font and clears its state.
 *
 * Zeroes the text (+0x0), the indicator mask (+0x4), the animation frame (+0x8) and the font (+0xC).
 */
void cBXLoadIndicator::DeInit()
{
    mpLoadText = 0;
    mpFont = 0;
    mLoadIndicators = 0;
    mAnimFrame = 0.0f;
}
#endif

//100%
INCLUDE_ASM("fe/bxloadindicator", Update__16cBXLoadIndicator);
#ifdef SKIP_ASM
/**
 * Advances the loading indicator's animation while it is shown.
 *
 * When the indicator mask (+0x4) is nonzero, adds 1/60 to the animation frame (+0x8) and subtracts 2.0 until it
 * is at most 2.0.
 */
void cBXLoadIndicator::Update()
{
    if ((int)mLoadIndicators != 0) {
        float* animFrame = (float*)&mAnimFrame;
        float two = 2.0f;
        *animFrame += 1.0f / 60.0f;
        while (*animFrame > two) {
            *animFrame -= two;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/bxloadindicator", Render__16cBXLoadIndicator);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type;
// sVEntry<void> is a raw slot). Virtual calls in this unit go through these by hand.



struct sVec4_31E0 {
    float x, y, z, w;
    sVec4_31E0() {}
    sVec4_31E0(const float& ax, const float& ay, const float& az, const float& aw) : x(ax), y(ay), z(az), w(aw) {}
};
struct sV2_31E0 : t2Vector {
    sV2_31E0() {}
    sV2_31E0(const float& ax, const float& ay) { x = ax; y = ay; }
};
struct sCol_31E0 {
    float r, g, b, a;
    sCol_31E0(const float& ar, const float& ag, const float& ab, const float& aa) : r(ar), g(ag), b(ab), a(aa) {}
};

struct sGs_31E0 {
    unsigned int w0;
    unsigned int f4_0 : 2;
    unsigned int f4_2 : 5;
    unsigned int f4_7 : 5;
    unsigned int f4_12 : 8;
    unsigned int f4_20 : 2;
    unsigned int f4_22 : 1;
    unsigned int f4_23 : 2;
    unsigned int f4_25 : 7;
    unsigned int f8_0 : 5;
    unsigned int f8_5 : 5;
    unsigned int f8_10 : 19;
    unsigned int f8_29 : 3;
    unsigned int wC;
    unsigned int f10 : 16;
    unsigned int f10hi : 16;
};

extern sGs_31E0 sDrawState_s_defaultDrawState_31E0 __asm__("sDrawState_s_defaultDrawState");
extern int cBXLoadIndicator_Render_initFlag;
extern sV2_31E0 cBXLoadIndicator_Render_kDropShadowOffset;

class cGfx_31E0 {
public:
    char pad[0xE84];
    sGs_31E0* stateTop;
    char padE88[0x1068 - 0xE88];
    int f1068;
    int GetF1068() { return f1068; }
    char pad106C[0x10D8 - 0x106C];
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3();
    virtual void v4(); virtual void v5(); virtual void v6(); virtual void v7();
    virtual void v8();
    virtual unsigned int GetScreenWidth();
    virtual unsigned int GetScreenHeight();
    virtual void v11(); virtual void v12(); virtual void v13(); virtual void v14();
    virtual void v15(); virtual void v16(); virtual void v17(); virtual void v18();
    virtual void v19();
    virtual void PushViewport();
    virtual void PopViewport();
    virtual void v22(float, float, float, float, int);
    virtual void v23(); virtual void v24();
    virtual void SetViewportOrthographic(float, float, float, float, int, int, float, float);
    virtual void v26(); virtual void v27(); virtual void v28(); virtual void v29();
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
    virtual void v70(); virtual void v71(); virtual void v72(); virtual void v73();
    virtual void v74(); virtual void v75(); virtual void v76();
    virtual void DrawSprite(const sVec4_31E0&, const sV2_31E0&, const sV2_31E0&, const sV2_31E0&, const sCol_31E0&);
};


// GrMan's current draw state by bit field.
static inline sGs_31E0* drawStateBits(cPS2GraphicsMan* graphicsMan)
{
    return (sGs_31E0*)graphicsMan->m_pCurrentDrawState;
}

// A view of cFont (render/font.h): its members under cFont's [O] names, with the view's own vector types.
struct sFont_001F31E0 {
    char pad0[0x14];
    int MaxCharHeight;          // 0x14
    char pad18[0x10];
    sV2_31E0 ShadowOffset;      // 0x28
    sV2_31E0 BaseScale;         // 0x30
    sV2_31E0 Scale;             // 0x38
    sVec4_31E0 Color;           // 0x40
    sVec4_31E0 ShadowColor;     // 0x50
    void SetScale(float sx, float sy) { Scale.x = BaseScale.x * sx; Scale.y = BaseScale.y * sy; }
};


/**
 * Draws the loading indicator, its "loading" text and a flipping icon in the bottom-right corner, while any reason to
 * show it is set.
 *
 * Does nothing when mLoadIndicators (+0x4) is 0. Saves the render state (pushes a copy of the current draw state,
 * cPS2GraphicsMan::PushViewport, cPS2GraphicsMan::PushView), resets the draw state to sDrawState_s_defaultDrawState
 * with four bit fields of its word 1 set (2, 0, 20, 5), sets an identity view (cPS2GraphicsMan::SetView1 with
 * t4mat_Identity), a full-screen viewport window (cPS2GraphicsMan::SetViewportWindow with the screen width and height)
 * and cPS2GraphicsMan::SetViewportOrthographic (0, 0, 640, 480, ...).
 * mpLoadText is drawn with mpFont at 0.7 scale in colour (1, 1, 1, 0) (tARGB: opaque yellow) with a black shadow offset
 * by (3, 3), right-aligned at x 620 and vertically centred on y 445, with layer 31 in the draw state. Then an icon
 * sprite (GrMan's effect texture 70) is drawn with cPS2GraphicsMan::DrawSprite 17 px left of the text at y 445, 18
 * high and |mAnimFrame - 1| * 18 wide, so it flips as mAnimFrame runs from 0 to 2, and everything is popped again. The
 * font keeps the 0.7 Scale and a (2, 2) shadow offset afterwards. cGame::render and cGame::renderVideo call it.
 */
void cBXLoadIndicator::Render()
{
    if (((int)mLoadIndicators) == 0) {
        return;
    }
    if (cBXLoadIndicator_Render_initFlag == 0) {
        cBXLoadIndicator_Render_initFlag = 1;
        cBXLoadIndicator_Render_kDropShadowOffset.y = cBXLoadIndicator_Render_kDropShadowOffset.x = 3.0f;
    }
    float flipScale = mAnimFrame - 1.0f;
    if (flipScale < 0.0f) {
        flipScale = -flipScale;
    }
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    ps2GraphicsMan->m_pCurrentDrawState[1] = ps2GraphicsMan->m_pCurrentDrawState[0];
    ps2GraphicsMan->m_pCurrentDrawState++;
    GrMan->PushViewport();
    GrMan->PushView();
    *drawStateBits(GrMan) = sDrawState_s_defaultDrawState_31E0;
    drawStateBits(GrMan)->f4_23 = 2;
    drawStateBits(GrMan)->f4_20 = 0;
    drawStateBits(GrMan)->f4_12 = 20;
    drawStateBits(GrMan)->f4_2 = 5;
    GrMan->SetView1(t4mat_Identity);
    GrMan->SetViewportWindow(0.0f, 0.0f, (float)GrMan->GetScreenWidth(), (float)GrMan->GetScreenHeight(), 1);
    GrMan->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 1, 0);
    ((sFont_001F31E0*)mpFont)->Color = sVec4_31E0(1.0f, 1.0f, 1.0f, 0.0f);
    ((sFont_001F31E0*)mpFont)->SetScale(0.7f, 0.7f);
    ((sFont_001F31E0*)mpFont)->ShadowColor = sVec4_31E0(1.0f, 0.0f, 0.0f, 0.0f);
    ((sFont_001F31E0*)mpFont)->ShadowOffset = cBXLoadIndicator_Render_kDropShadowOffset;
    float w = mpFont->textExtent1(mpLoadText, 0, 0, ((sFont_001F31E0*)mpFont)->Scale.x,
                                  ((sFont_001F31E0*)mpFont)->Scale.y);
    sVec4_31E0 pos(620.0f - w,
            445.0f - (float)((sFont_001F31E0*)mpFont)->MaxCharHeight * ((sFont_001F31E0*)mpFont)->BaseScale.y * 0.35f,
            0.0f, 1.0f);
    drawStateBits(GrMan)->f8_5 = 0x1F;
    mpFont->text1(pos.x, pos.y, mpLoadText);
    ((sFont_001F31E0*)mpFont)->ShadowOffset = sV2_31E0(2.0f, 2.0f);
    pos.x = pos.x - 17.0f;
    pos.y = 445.0f;
    sV2_31E0 size;
    sV2_31E0 uv0(0.0f, 0.0f);
    sV2_31E0 uv1(1.0f, 1.0f);
    size.x = flipScale * 18.0f;
    size.y = 18.0f;
    *GrMan->m_pCurrentDrawState->m_textureState.m_texid = GrMan->getEffectTexMap(70);
#if RETAIL_VTABLES
    ((cGfx_31E0*)GrMan)->DrawSprite(pos, size, uv0, uv1, sCol_31E0(1.0f, 1.0f, 1.0f, 1.0f));
#else
    t4Vector spritePos;
    spritePos.x = pos.x;
    spritePos.y = pos.y;
    spritePos.z = pos.z;
    spritePos.w = pos.w;
    GrMan->DrawSprite(spritePos, size, uv0, uv1, tARGB(1.0f, 1.0f, 1.0f, 1.0f));
#endif /* RETAIL_VTABLES */
    GrMan->PopView();
    GrMan->PopViewport();
    GrMan->m_pCurrentDrawState--;
}
#endif

//100%
INCLUDE_ASM("fe/bxloadindicator", Show__16cBXLoadIndicatori);
#ifdef SKIP_ASM
/**
 * Shows the loading indicator for one more reason.
 *
 * Sets bit @p bit in the indicator mask (+0x4, On Tour mLoadIndicators); cBXLoadIndicator::Hide clears it.
 *
 * @param bit  the reason (On Tour eLoadIndicator)
 */
void cBXLoadIndicator::Show(int bit)
{
    mLoadIndicators |= (1 << bit);
}
#endif

//100%
INCLUDE_ASM("fe/bxloadindicator", Hide__16cBXLoadIndicatori);
#ifdef SKIP_ASM
/**
 * Hides one reason for showing the loading indicator, and restarts its animation once none are left.
 *
 * Clears bit @p bit in the indicator mask (+0x4, On Tour mLoadIndicators); when the mask becomes 0, the
 * animation frame (+0x8) is reset to 0.
 *
 * @param bit  the indicator to hide (On Tour eLoadIndicator); callers use 0 to 4
 */
void cBXLoadIndicator::Hide(int bit)
{
    mLoadIndicators &= ~(1 << bit);
    if ((int)mLoadIndicators == 0) {
        mAnimFrame = 0.0f;
    }
}
#endif
