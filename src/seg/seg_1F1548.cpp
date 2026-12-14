#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "bx/floatbits.h"
#include "world/instancerecord.h"
#include "animation/animsequencer.h"
#include "animation/rideranimbase.h"
#include "ai/rider.h"
#include "animation/animmodel.h"
#include "vtable.h"
#include "ui/uithing.h"
#include "main/gameviewman.h"
#include "bx/math3d.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/worldlightman.h"
#include "visualfx/lensfx.h"
#include "visualfx/splashfx.h"
#include "ai/riderhandler.h"
#include "render/ps2graphicsman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "visualfx/attachedemitterfx.h"
#include "render/particle.h"
#include "camera/camera.h"
#include "world/world.h"
#include "fe/ferider.h"
#include "worldpainter/worldpainterquery.h"
#include "pc_hook.h"

//100%
INCLUDE_ASM("seg/seg_1F1548", cPS2VisualEffectsMan_cPS2VisualEffectsMan);
#ifdef SKIP_ASM
// EA's placement form of operator new (bx/memman: the tagged cMemMan allocation).
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern char str_RenderToggles[];
extern char str_VisualEffectsTest[];
extern char str_LightGlow[];
extern char str_DepthFog[];
extern char str_HeightFog[];
extern char str_DetailSystem[];
extern char str_ScreenTint[];
extern char str_SnowSurface[];
extern char str_BoardTrail[];
extern char str_PowerUpFXToggles[];
extern char str_SnowfallToggles[];
extern char str_SplashToggles[];
extern char str_PathArrow[];
extern char str_Plants_b[];
extern char str_Shadow_c[];
extern char str_Flags_b[];
extern char str_Tube[];

/**
 * Constructs the platform visual-effects manager: the base manager plus its 17 effect-control objects.
 *
 * After the cVisualEffectsMan constructor (g++ then installs cPS2VisualEffectsMan_vtbl) it allocates the 17 effects,
 * 4-byte objects holding only their vtable, tagged with their member names (RenderToggles .. PathArrow).
 * cDetailSystem and cPathArrow run their own constructors; the others (cTube included) are inline. The name is On
 * Tour's (PSP); retail tags the allocation "PS2VisualEffectsMan".
 */
cPS2VisualEffectsMan::cPS2VisualEffectsMan()
{
    m_RenderToggles = new (str_RenderToggles, 0, 0) cRenderToggles;
    m_VisualEffectsTest = new (str_VisualEffectsTest, 0, 0) cVisualEffectsTest;
    m_LightGlow = new (str_LightGlow, 0, 0) cLightGlow;
    m_Plants = new (str_Plants_b, 0, 0) cPlants;
    m_DepthFog = new (str_DepthFog, 0, 0) cDepthFog;
    m_HeightFog = new (str_HeightFog, 0, 0) cHeightFog;
    m_DetailSystem = new (str_DetailSystem, 0, 0) cDetailSystem;
    m_ScreenTint = new (str_ScreenTint, 0, 0) cScreenTint;
    m_Shadow = new (str_Shadow_c, 0, 0) cShadow;
    m_SnowSurface = new (str_SnowSurface, 0, 0) cSnowSurface;
    m_BoardTrail = new (str_BoardTrail, 0, 0) cBoardTrail;
    m_Flags = new (str_Flags_b, 0, 0) cFlags;
    m_PowerUpFXToggles = new (str_PowerUpFXToggles, 0, 0) cPowerUpFXToggles;
    m_SnowfallToggles = new (str_SnowfallToggles, 0, 0) cSnowfallToggles;
    m_SplashToggles = new (str_SplashToggles, 0, 0) cSplashToggles;
    m_Tube = new (str_Tube, 0, 0) cTube;
    m_PathArrow = new (str_PathArrow, 0, 0) cPathArrow;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", _$_20cPS2VisualEffectsMan);
#ifdef SKIP_ASM
/**
 * Destroys the visual effects manager: deletes its 17 effect components, then the base part.
 *
 * Deletes each of the 17 component pointers (m_RenderToggles .. m_PathArrow) through their virtual destructors (null
 * ones skipped); the inline cVisualEffectsMan destructor then stores cVisualEffectsMan_vtbl and frees the object when
 * asked.
 */
cPS2VisualEffectsMan::~cPS2VisualEffectsMan()
{
    delete m_RenderToggles;
    delete m_VisualEffectsTest;
    delete m_LightGlow;
    delete m_Plants;
    delete m_DepthFog;
    delete m_HeightFog;
    delete m_DetailSystem;
    delete m_ScreenTint;
    delete m_Shadow;
    delete m_SnowSurface;
    delete m_BoardTrail;
    delete m_Flags;
    delete m_PowerUpFXToggles;
    delete m_SnowfallToggles;
    delete m_SplashToggles;
    delete m_Tube;
    delete m_PathArrow;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cPS2VisualEffectsMan_update);
#ifdef SKIP_ASM
extern int cPS2VisualEffectsMan_viewQueryIds;

/**
 * Updates the visual effects: each effect component, then the per-view common update.
 *
 * Calls each of the 17 components' update (cVisualEffect slot 2). Then, for each view (SSXApp->Game->ViewMan
 * +0x10), runs commonUpdate with that view's render-state query ID from cPS2VisualEffectsMan_viewQueryIds and the
 * graphics manager's UpdateFullScreenEffects with the view index. On Tour passes the query ID as view + 6.
 */
void cPS2VisualEffectsMan::update()
{
    m_RenderToggles->update();
    m_VisualEffectsTest->update();
    m_LightGlow->update();
    m_Plants->update();
    m_DepthFog->update();
    m_HeightFog->update();
    m_DetailSystem->update();
    m_ScreenTint->update();
    m_Shadow->update();
    m_SnowSurface->update();
    m_BoardTrail->update();
    m_Flags->update();
    m_PowerUpFXToggles->update();
    m_SnowfallToggles->update();
    m_SplashToggles->update();
    m_Tube->update();
    m_PathArrow->update();
    for (int i = 0; i < (int)SSXApp->Game->ViewMan->m_uiNumView; i++) {
        // PORT: cPS2VisualEffectsMan_viewQueryIds is an int array ($gp-addressed)
        commonUpdate((&cPS2VisualEffectsMan_viewQueryIds)[i]);
        GrMan->UpdateFullScreenEffects(i);
    }
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cPS2VisualEffectsMan_render);
#ifdef SKIP_ASM
/**
 * Renders the visual effects: calls each effect component's render (cVisualEffect slot 3) in member order.
 */
void cPS2VisualEffectsMan::render()
{
    m_RenderToggles->render();
    m_VisualEffectsTest->render();
    m_LightGlow->render();
    m_Plants->render();
    m_DepthFog->render();
    m_HeightFog->render();
    m_DetailSystem->render();
    m_ScreenTint->render();
    m_Shadow->render();
    m_SnowSurface->render();
    m_BoardTrail->render();
    m_Flags->render();
    m_PowerUpFXToggles->render();
    m_SnowfallToggles->render();
    m_SplashToggles->render();
    m_Tube->render();
    m_PathArrow->render();
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cPunchFX_cPunchFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// Compile helper: EA's t4Vector and tARGB have empty default constructors ([O] On Tour), which g++ runs over a
// member array as an empty loop; the fork's t4Vector is a plain struct, so the constructor runs that loop through
// this (mSpriteColour's tARGB runs its own).
struct sPunchFXVec {
    float v[4];
    sPunchFXVec() {}
    void* operator new[](unsigned int, void* p) { return p; }
};

/**
 * Constructs a punch effect, a class with cRider as a virtual base, and clears its active flag.
 *
 * As g++ 2.95 does for virtual bases, a hidden second argument says whether this is the most-derived object;
 * only then does it build the cRider at +0xB0 and point the base pointer (+0x0) at it. It sets the cRider
 * part's vtables (+0x6C0, +0x6D0, +0x6E8 there) to this class's and calls reset() (retail cPunchFX_reset).
 */
cPunchFX::cPunchFX()
{
    new (mSpritePos) sPunchFXVec[4];
    reset();
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", _$_8cPunchFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Destroys a punch effect: restores this class's vtables in its virtual cRider base, then tears down.
 *
 * The hidden g++ destructor flags decide the rest: bit 1 destroys the cRider virtual base (_$_6cRider)
 * and bit 0 frees the object. The C++ body itself is empty.
 */
cPunchFX::~cPunchFX()
{
}

#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cPunchFX_reset);
#ifdef SKIP_ASM
/**
 * Resets the punch effect by clearing its active flag (mActive).
 *
 * Despite the name it reads nothing from a replay frame (On Tour's version takes a cReplayFramePtr*); the
 * constructor calls it as a reset.
 */
void cPunchFX::reset()
{
    mActive = 0;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cPunchFX_update);
#ifdef SKIP_ASM
int cRiderAnimBase_getCurrentAnimID(void* self, int i) __asm__("cRiderAnimBase_getCurrentAnimID__FPvi");
extern "C" int cRiderAnimBase_getCurrentAnimCategory(void*, int);
extern "C" cAnimSequence* cRiderAnimBase_getCurrentAnimSequence(void*, int);
extern "C" int tEventFlags_isSet1(void*, int);
extern int D_004A3AFC;


// A bone matrix as cAttachedEmitterFX_update (below) reads it; cPunchFX_update uses t4Matrix.
struct sMat_1150 {
    t4Vector r[4];
};

extern t4Vector t4vect_Zero;

// PORT: PS2-only VU0 inline asm (4x4 matrix copy).
static inline void CopyMat_1150(t4Matrix* dst, const t4Matrix* src)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf1, 0x0(%1)\n"
        "lqc2      $vf2, 0x10(%1)\n"
        "lqc2      $vf3, 0x20(%1)\n"
        "lqc2      $vf4, 0x30(%1)\n"
        "sqc2      $vf1, 0x0(%0)\n"
        "sqc2      $vf2, 0x10(%0)\n"
        "sqc2      $vf3, 0x20(%0)\n"
        "sqc2      $vf4, 0x30(%0)\n"
        :
        : "r"(dst), "r"(src)
        : "memory");
#else
    *dst = *src;
#endif /* EE_INLINE_ASM */
}

// The same copy on cAttachedEmitterFX_update's matrix view.
static inline void CopyMat_1150(sMat_1150* dst, sMat_1150* src) { CopyMat_1150((t4Matrix*)dst, (t4Matrix*)src); }

// PORT: PS2-only VU0 inline asm (matrix * vector).
static inline void MulMat_1150(t4Vector* out, const t4Matrix* m, const t4Vector& v)
{
    t4Vector r;
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf8, %2\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, %0\n"
        : "=m"(r)
        : "r"(m), "m"(v)
        : "memory");
#else
    r.x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    r.y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    r.z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    r.w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
#endif /* EE_INLINE_ASM */
    *out = r;
}

// PORT: float bit-pattern random number in [0,1) (seed reused as float storage).
static inline float randf_1150()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

static inline float randRange_1150(float lo, float hi)
{
    return lo + (hi - lo) * randf_1150();
}

/**
 * Places the punch effect's four sprites around the rider's punching hand while a punch is playing.
 *
 * Active while the rider's PunchStrength is positive and a punch animation runs: 0x146 or 0x147 in
 * anim slot 0, or 0x143 or 0x144 in slot 1 while its sequence's event bit 0 is set and bit 1 clear. That
 * picks the hand bone (LHandSkelIndex or RHandSkelIndex, swapped when IsRidingFakie is set). Each sprite
 * gets a random offset of up to 3 * blend around a point 8 units along the bone, a size of 15 to
 * 15 + 15 * blend and a grey level of at most 0.9 x blend.
 */
void cPunchFX::update()
{
    int active = 0.0f < PunchStrength;
    mActive = active;
    if (!active)
        return;
    int bone = LHandSkelIndex;
    int flag = 0;
    int layer0Anim = cRiderAnimBase_getCurrentAnimID(mRiderAnim, 0);
    int layer1Anim = cRiderAnimBase_getCurrentAnimID(mRiderAnim, 1);
    if (cRiderAnimBase_getCurrentAnimCategory(mRiderAnim, 1) == kANCAT_Punch) {
        if (tEventFlags_isSet1(&cRiderAnimBase_getCurrentAnimSequence(mRiderAnim, 1)->Events, 1) == 0) {
            flag = tEventFlags_isSet1(&cRiderAnimBase_getCurrentAnimSequence(mRiderAnim, 1)->Events, 0)
                   != 0;
        }
    }
    if (layer0Anim == kAID_PunchTSCycle || (layer1Anim == kAID_PunchTS && flag)) {
        if (IsRidingFakie)
            bone = LHandSkelIndex;
        else
            bone = RHandSkelIndex;
    } else if (layer0Anim == kAID_PunchHSCycle || (layer1Anim == kAID_PunchHS && flag)) {
        if (IsRidingFakie)
            bone = RHandSkelIndex;
        else
            bone = LHandSkelIndex;
    } else {
        mActive = 0;
    }
    if (mActive) {
        // the bone position through a pointer to its matrix: retail adds base first (a subscript puts the index first)
        t4Matrix* boneSkel = &mAnimModel->SkelMatrices[bone];
        t4Vector base = boneSkel->row[3];
        t4Matrix boneMat;
        CopyMat_1150(&boneMat, &mAnimModel->SkelMatrices[bone]);
        boneMat.row[3] = t4vect_Zero;
        t4Vector point;
        t4Vector rnd;
        {
            t4Vector dir;
            dir.x = 8.0f;
            dir.y = 0.0f;
            dir.z = 0.0f;
            dir.w = 0.0f;
            MulMat_1150(&rnd, &boneMat, dir);
            Vec4AddOutCopy(&point, base, rnd);
            base = point;
        }
        for (int i = 0; i < 4; i++) {
            float attackBlend = PunchStrength;
            float jitter = attackBlend * 3.0f;
            float hi = attackBlend * 15.0f + 15.0f;
            rnd.w = 0.0f;
            rnd.x = randRange_1150(-jitter, jitter);
            rnd.y = randRange_1150(-jitter, jitter);
            rnd.z = randRange_1150(-jitter, jitter);
            Vec4AddOutCopy(&point, base, rnd);
            mSpritePos[i] = point;
            mSpriteSize[i] = randRange_1150(15.0f, hi);
            float shade = PunchStrength * 0.9f;
            shade *= randf_1150();
            point.x = 1.0f;
            point.y = shade;
            point.z = shade;
            point.w = shade;
            mSpriteColour[i] = *(tARGB*)&point; // built in the t4Vector temporary: A, R, G, B in x .. w
        }
    }
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cPunchFX_render);
#ifdef SKIP_ASM
// t2Vector with a const float& constructor (ctor only), for the draw call's size and uv temporaries.
struct t2VectorRef : t2Vector {
    t2VectorRef(const float& ax, const float& ay)
    {
        x = ax;
        y = ay;
    }
};

extern sDrawState sDrawState_s_defaultDrawState; // sDrawState::s_defaultDrawState

// Pushes a copy of the current draw state on the graphics manager's draw-state stack.
static inline void PushDrawState(cPS2GraphicsMan* gfx)
{
    gfx->m_pCurrentDrawState[1] = gfx->m_pCurrentDrawState[0];
    gfx->m_pCurrentDrawState++;
}

// Sets the @p mask-wide field at bit @p shift of draw-state word @p word to @p v (sDrawState keeps its named bit
// fields as plain words).
static inline void SetDrawBits(sDrawState* drawState, int word, unsigned int v, unsigned int mask, int shift)
{
    drawState->m_bitGroups[word] = (drawState->m_bitGroups[word] & ~(mask << shift)) | ((v << shift) & (mask << shift));
}

/**
 * Draws the punch effect's four sprites when it is active.
 *
 * Pushes a copy of the default draw state (sDrawState_s_defaultDrawState) with the effect texture (GrMan
 * _EffectTexMap[24]) and its blend settings, draws each sprite at mSpritePos[i] with its size and colour over the
 * whole texture (DrawSprite), then pops the state.
 */
void cPunchFX::render()
{
    if (mActive == 0)
        return;
    PushDrawState(GrMan);
    *GrMan->m_pCurrentDrawState = sDrawState_s_defaultDrawState;
    *GrMan->m_pCurrentDrawState->m_textureState.m_texid = GrMan->getEffectTexMap(24);
    GrMan->m_pCurrentDrawState->m_bitGroups[0] |= 0xC;
    SetDrawBits(GrMan->m_pCurrentDrawState, 1, 0, 3, 23);
    SetDrawBits(GrMan->m_pCurrentDrawState, 1, 0, 3, 20);
    SetDrawBits(GrMan->m_pCurrentDrawState, 1, 20, 0xFF, 12);
    SetDrawBits(GrMan->m_pCurrentDrawState, 1, 2, 3, 0);
    SetDrawBits(GrMan->m_pCurrentDrawState, 2, 0, 0x7FFFF, 10);
    SetDrawBits(GrMan->m_pCurrentDrawState, 2, 7, 0x1F, 5);
    SetDrawBits(GrMan->m_pCurrentDrawState, 1, 7, 0x1F, 2);
    SetDrawBits(GrMan->m_pCurrentDrawState, 1, 1, 1, 22);
    for (int i = 0; i < 4; i++) {
        GrMan->DrawSprite(mSpritePos[i], t2VectorRef(mSpriteSize[i], mSpriteSize[i]),
                          t2VectorRef(0.0f, 0.0f), t2VectorRef(1.0f, 1.0f), mSpriteColour[i]);
    }
    GrMan->m_pCurrentDrawState--;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cAttachedDynamicEmitter_cAttachedDynamicEmitter);
#ifdef SKIP_ASM
/**
 * Constructs an attached dynamic emitter (0x210 bytes, "cAttachedDynamicEmitter").
 *
 * Runs the cBaseClass_DynamicEmitter constructor, then installs the subclass vtable cAttachedDynamicEmitter_vtbl
 * and zeroes the attach-bone index (mBoneIndex), the stopped flag (mStopped) and the pulse phase (mPhase).
 * cAttachedEmitterFX_createEmitter is its only caller.
 */
cAttachedDynamicEmitter::cAttachedDynamicEmitter() : mBoneIndex(0), mStopped(0), mPhase(0.0f)
{
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", _$_23cAttachedDynamicEmitter);
#ifdef SKIP_ASM
/**
 * Destroys an attached dynamic emitter: restores its vtable cAttachedDynamicEmitter_vtbl, then runs the base
 * destructor, which gets the g++ destructor flags and frees the object when bit 0 is set (slot 4 of
 * cAttachedDynamicEmitter_vtbl).
 */
cAttachedDynamicEmitter::~cAttachedDynamicEmitter()
{
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cAttachedEmitterFX_loadEmitterTypes);
#ifdef SKIP_ASM
extern "C" void cAttachedEmitterFX_fillEmitterTypes0To9();
extern "C" void cAttachedEmitterFX_fillEmitterTypes10To19();
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
extern "C" void* operator_new__FUi_17D0(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern char str_AttachedEmitterTypeData[];
extern char* cAttachedEmitterFX_mEmitterDataArray;  /* the 20 attached-emitter type records (0x110 bytes each) */

/**
 * Allocates and fills the shared attached-emitter type table cAttachedEmitterFX_mEmitterDataArray.
 *
 * Takes 5440 bytes (20 records of 0x110) through operator new[] tagged "AttachedEmitterTypeData", then fills types 0 to
 * 9 (cAttachedEmitterFX_fillEmitterTypes0To9) and 10 to 19 (cAttachedEmitterFX_fillEmitterTypes10To19). cAttachedEmitterFX_init calls it when the first attached-emitter FX object is
 * set up.
 */
extern "C" void cAttachedEmitterFX_loadEmitterTypes(void) {
    cAttachedEmitterFX_mEmitterDataArray = (char*)operator_new__FUi_17D0(5440, str_AttachedEmitterTypeData, 0, 0);
    cAttachedEmitterFX_fillEmitterTypes0To9();
    cAttachedEmitterFX_fillEmitterTypes10To19();
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cAttachedEmitterFX_freeEmitterTypes);
#ifdef SKIP_ASM
void cMemMan_free(void*);
extern "C" void func_002F8FF8__FPv();
extern "C" void func_002FA5F8__FPv();
extern char* cAttachedEmitterFX_mEmitterDataArray;  /* the 20 attached-emitter type records (0x110 bytes each) */

/**
 * Frees the shared attached-emitter type table cAttachedEmitterFX_mEmitterDataArray and clears the pointer.
 *
 * Calls the two empty hooks func_002F8FF8__FPv and func_002FA5F8__FPv first and frees only a non-null table.
 * _$_18cAttachedEmitterFX calls it when the last attached-emitter FX object is destroyed.
 */
extern "C" void cAttachedEmitterFX_freeEmitterTypes(void) {
    func_002F8FF8__FPv();
    func_002FA5F8__FPv();
    if (cAttachedEmitterFX_mEmitterDataArray != 0) {
        cMemMan_free(cAttachedEmitterFX_mEmitterDataArray);
    }
    cAttachedEmitterFX_mEmitterDataArray = 0;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cAttachedEmitterFX_cAttachedEmitterFX);
#ifdef SKIP_ASM

/**
 * Constructs an attached-emitter FX object for an in-game rider.
 *
 * The attached-emitter FX object (0xA8 bytes, "AttachedEmitterFX", visualfx/attachedemitterfx.h): the bone lookup,
 * 10 emitter slots, model, cRider or front-end rider, the spread flag and the vtable cAttachedEmitterFX_vtbl.
 *
 * g++ stores the vtable; the body clears mModel and mFERider, stores @p rider as mRider, then sets the object up with
 * init. The cRider constructor builds one into mAttachedEmitterFX.
 *
 * @param rider  the owning cRider
 */
cAttachedEmitterFX::cAttachedEmitterFX(cRider* rider)
{
    mModel = 0;
    mFERider = 0;
    mRider = rider;
    init();
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cAttachedEmitterFX_cAttachedEmitterFX1);
#ifdef SKIP_ASM

/**
 * Constructs an attached-emitter FX object for a front-end rider.
 *
 * Like the cRider constructor, but mRider stays 0 and @p feRider goes to mFERider; after the set-up (init) it also
 * clears the spread flag (clearDisableSnowTrailSpray). The front-end rider builds one at its +0xC70.
 *
 * @param feRider  the owning front-end rider
 */
cAttachedEmitterFX::cAttachedEmitterFX(cFERider* feRider)
{
    mModel = 0;
    mRider = 0;
    mFERider = feRider;
    init();
    clearDisableSnowTrailSpray();
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cAttachedEmitterFX_init);
#ifdef SKIP_ASM
extern "C" void cAttachedEmitterFX_loadEmitterTypes();
extern int cAttachedEmitterFX_mInstanceCount;

/**
 * Sets up an attached-emitter FX object: counts it in and empties its 10 emitter slots (mEmitters).
 *
 * The first instance (the count cAttachedEmitterFX_mInstanceCount still 0) loads the shared type table with cAttachedEmitterFX_loadEmitterTypes; the count then goes
 * up by one.
 *
 */
void cAttachedEmitterFX::init()
{
    if (cAttachedEmitterFX_mInstanceCount == 0) {
        cAttachedEmitterFX_loadEmitterTypes();
    }
    cAttachedEmitterFX_mInstanceCount += 1;
    for (int i = 9; i >= 0; i--)
        mEmitters[i] = 0;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", _$_18cAttachedEmitterFX);
#ifdef SKIP_ASM
extern "C" void cAttachedEmitterFX_freeEmitterTypes();
extern int cAttachedEmitterFX_mInstanceCount;

/**
 * Destroys an attached-emitter FX object: deletes its emitters and, with the last instance, the type table.
 *
 * Slot 1 of the vtable cAttachedEmitterFX_vtbl (g++ restores the vptr first). Drops the instance count
 * cAttachedEmitterFX_mInstanceCount and calls cAttachedEmitterFX_freeEmitterTypes when it reaches 0, then deletes every
 * emitter in mEmitters through its virtual destructor and clears the slot (g++ frees the object when bit 0 of its flags
 * is set).
 */
cAttachedEmitterFX::~cAttachedEmitterFX()
{
    int remaining = cAttachedEmitterFX_mInstanceCount - 1;
    cAttachedEmitterFX_mInstanceCount = remaining;
    if (remaining == 0) {
        cAttachedEmitterFX_freeEmitterTypes();
    }
    for (int i = 0; i < 10; i++) {
        delete mEmitters[i];
        mEmitters[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cAttachedEmitterFX_setModel);
#ifdef SKIP_ASM
/**
 * Gives an attached-emitter FX object its model (mModel) and clears mBonesLookedUp.
 *
 * The next update (cAttachedEmitterFX_update) then finds the bones again in the new model (cAttachedEmitterFX_lookUpBones). The front-end rider
 * calls it with its new cAnimModel.
 *
 * @param model  the cAnimModel the emitters follow
 */
void cAttachedEmitterFX::setModel(cAnimModel* model)
{
    mModel = model;
    mBonesLookedUp = 0;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cAttachedEmitterFX_clearDisableSnowTrailSpray);
#ifdef SKIP_ASM
/**
 * Clears an attached-emitter FX object's spread flag (mDisableSnowTrailSpray).
 *
 * cAttachedEmitterFX_update clears the flag at the start of every update and sets it while an emitter sits on attach point 25.
 * cRider's reset paths and cAttachedEmitterFX_cAttachedEmitterFX1 call this.
 *
 */
void cAttachedEmitterFX::clearDisableSnowTrailSpray()
{
    mDisableSnowTrailSpray = 0;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cAttachedEmitterFX_update);
#ifdef SKIP_ASM
// FAKEMATCH: one local `side` carries 75.0f into both bone-23/24 arms (assigned in each, so loop.c never treats it as a
// movable and each arm loads the constant inline, as retail does); plain form (`ox + 75.0f` / `ox - 75.0f`) 95.54
// UNPOSITIONED. Byte-identical and behaves like the plain form; landed marked under the 2026-11-14 ruling (portable,
// behaviour-preserving steering only); replace it when an honest spelling matches.
struct sObj_22C8;
extern "C" void cAttachedEmitterFX_lookUpBones(sObj_22C8* self);
extern "C" float perlinNoise(int n, float x);
extern "C" void cBaseClass_DynamicEmitter_updateBASE(void* fx, t4Vector* pos, t4Vector* vel, int withVel, float dt);

// Emitter parameters (an emitter's +0x20C).
struct sFxParams_1A08 {
    char pad0[0xD8];
    float velScale;         // 0xD8: rider velocity factor
    float nrmScale;         // 0xDC: ground normal factor
    float nrmSpeedScale;    // 0xE0: ground normal factor, times speed
    float offX;             // 0xE4: offset from the bone
    float offY;             // 0xE8
    float offZ;             // 0xEC
    float dirX;             // 0xF0: extra velocity in bone space
    float dirY;             // 0xF4
    float dirZ;             // 0xF8
    float minSpeed;         // 0xFC: km/h (x 27.78 = units/s)
    float maxSpeed;         // 0x100
    float chance;           // 0x104
    float pulse;            // 0x108
    float pulseRate;        // 0x10C
};

struct sFxEmit_1A08 {
    char pad0[0x200];
    int bone;               // 0x200: index into the owner's bone handles
    int off;                // 0x204
    float phase;            // 0x208
    sFxParams_1A08* params; // 0x20C
};

struct sFxVE_1A08 {
    short delta;
    short index;
    t4Vector* (*fn)(void*);
};

// Same object as sObj_22C8 (cAttachedEmitterFX_lookUpBones fills ready/h).
// cAttachedEmitterFX (visualfx/attachedemitterfx.h) under its member names.
struct sFxMgr_1A08 {
    int mBonesLookedUp;             // 0x00
    int mBoneIndices[26];           // 0x04: bone handles
    sFxEmit_1A08* mEmitters[10];    // 0x6C
    char* mModel;                   // 0x94 (cAnimModel*)
#if RETAIL_VTABLES
    char* mRider;                   // 0x98 (cRider*)
#else
    cRider* mRider;                 // 0x98
#endif /* RETAIL_VTABLES */
    int mFERider;                   // 0x9C
    int mDisableSnowTrailSpray;     // 0xA0
};

// PORT: PS2-only VU0 inline asm (4-component vector length).
static inline float len_1A08(const t4Vector& v)
{
#if EE_INLINE_ASM
    float r;
    int t;
    __asm__(
        "lqc2      $vf3, %2\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vsqrt     Q, $vf4x\n"
        "vwaitq\n"
        "cfc2.ni   %1, $vi22\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(v));
    return r;
#else
    float r;
    r = __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector * scalar).
static inline t4Vector scale_1A08(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline t4Vector add_1A08(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a += b).
static inline void addEq_1A08(t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "+m"(a)
        : "m"(b)
        : "memory");
#else
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    a.w += b.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (matrix * vector).
static inline t4Vector mul_1A08(const sMat_1150& m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf8, %2\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, %0\n"
        : "=m"(r)
        : "r"(&m), "m"(v)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = m.r[0].x * v.x + m.r[1].x * v.y + m.r[2].x * v.z + m.r[3].x * v.w;
    r.y = m.r[0].y * v.x + m.r[1].y * v.y + m.r[2].y * v.z + m.r[3].y * v.w;
    r.z = m.r[0].z * v.x + m.r[1].z * v.y + m.r[2].z * v.z + m.r[3].z * v.w;
    r.w = m.r[0].w * v.x + m.r[1].w * v.y + m.r[2].w * v.z + m.r[3].w * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline t4Vector groundNormal_1A08(char* rider)
{
    return *(t4Vector*)(rider + 0x370);
}

static inline t4Vector bonePos_1A08(char* model, int i)
{
    return *(t4Vector*)(*(char**)(model + 0x30) + (i << 6) + 0x30);
}

/**
 * Updates an attached-emitter FX object's emitters: moves each to its bone and decides whether it emits.
 *
 * Looks the bones up first if needed (cAttachedEmitterFX_lookUpBones). The rider's velocity (cRider virtual getVelocity) and
 * mGroundNormal give the motion (zero velocity and +Z without a rider); speed is the velocity's length. For each used
 * slot of the 10, the emitter (type record at its +0x20C) emits only when it is not stopped (+0x204) and the speed lies
 * between the record's minimum and maximum (km/h times 27.78); a chance below 0.99 can veto it at random, and a pulse
 * below 0.99 advances the emitter's phase (+0x208, by rate / 60, wrapping at 4) and vetoes it while (perlinNoise(3,
 * phase) + 1) / 2 exceeds the pulse.
 *
 * The position is the bone's translation (model +0x30 matrices) plus the record's offset scaled by the model's scale
 * (+0x140..+0x148) and turned by the bone matrix; attach points 23 and 24 add +75 and -75 to x, and point 25 adds a
 * random -85..85 to x and -14..14 to z and sets the spread flag (mDisableSnowTrailSpray). An emitting update passes
 * velocity * velocity factor + normal * normal factor + normal * speed factor * speed, plus the record's direction
 * turned by the bone; cBaseClass_DynamicEmitter_updateBASE runs with dt 1/60 either way (no velocity and enable 0 when
 * not emitting).
 */
#if RETAIL_VTABLES
extern "C" void cAttachedEmitterFX_update(sFxMgr_1A08* self)
{
    if (self->mBonesLookedUp == 0)
        cAttachedEmitterFX_lookUpBones((sObj_22C8*)self);
    t4Vector vel = t4vect_Zero;
    self->mDisableSnowTrailSpray = 0;
    t4Vector nrm;
    nrm.x = 0.0f;
    nrm.y = 0.0f;
    nrm.z = 1.0f;
    nrm.w = 1.0f;
    if (self->mRider != 0) {
#else
/**
 * The host form of the update above: it reads the effect through cAttachedEmitterFX's members, where the PS2 side
 * reads it through its retail layout view sFxMgr_1A08.
 */
extern "C" void cAttachedEmitterFX_update(cAttachedEmitterFX* self)
{
    if (self->mBonesLookedUp == 0)
        self->lookUpBones();
    t4Vector vel = t4vect_Zero;
    self->mDisableSnowTrailSpray = 0;
    t4Vector nrm;
    nrm.x = 0.0f;
    nrm.y = 0.0f;
    nrm.z = 1.0f;
    nrm.w = 1.0f;
    if (self->mRider != 0) {
#endif /* RETAIL_VTABLES */
#if RETAIL_VTABLES
        char* sub = self->mRider + 0x6C0;
        sFxVE_1A08* vt = *(sFxVE_1A08**)sub;
        vel = *vt[2].fn(vthis(sub, vt[2]));
        nrm = groundNormal_1A08(self->mRider);
#else
        vel = *self->mRider->getVelocity();
        nrm = self->mRider->mGroundNormal;
#endif /* RETAIL_VTABLES */
    }
#if RETAIL_VTABLES
    float speed = len_1A08(vel);
    for (int i = 0; i < 10; i++) {
        int emit = 0;
        if (self->mEmitters[i] == 0)
            continue;
        sFxParams_1A08* typeData = self->mEmitters[i]->params;
        if (self->mEmitters[i]->off == 0 && typeData->minSpeed * 27.77777862548828f <= speed
            && speed <= typeData->maxSpeed * 27.77777862548828f)
            emit = 1;
        if (typeData->chance < 0.99f && typeData->chance < randf_1150())
            emit = 0;
        if (typeData->pulse < 0.99f) {
            self->mEmitters[i]->phase += typeData->pulseRate * 0.01666666753590107f;
            if (self->mEmitters[i]->phase >= 4.0f)
                self->mEmitters[i]->phase -= 4.0f;
            if (typeData->pulse < (perlinNoise(3, self->mEmitters[i]->phase) + 1.0f) * 0.5f)
                emit = 0;
        }
        t4Vector pos = bonePos_1A08(self->mModel, self->mBoneIndices[self->mEmitters[i]->bone]);
        {
            float ox = typeData->offX;
            float oy = typeData->offY;
            float oz = typeData->offZ;
            t4Vector off;
            off.x = ox;
            off.y = oy;
            off.z = oz;
            off.w = 1.0f;
            int which = self->mEmitters[i]->bone;
            float side;
            if (which == 25) {
                self->mDisableSnowTrailSpray = 1;
                float rx = randRange_1150(-85.0f, 85.0f);
                float rz = randRange_1150(-14.0f, 14.0f);
                off.x = ox + rx;
                off.z = oz + rz;
            } else if (which == 23) {
                side = 75.0f;
                off.x = ox + side;
            } else if (which == 24) {
                side = 75.0f;
                off.x = ox - side;
            }
            off.x *= *(float*)(self->mModel + 0x140);
            off.y *= *(float*)(self->mModel + 0x144);
            off.z *= *(float*)(self->mModel + 0x148);
            if (off.x != 0.0f || off.y != 0.0f || off.z != 0.0f) {
                sMat_1150 boneMatrix;
                CopyMat_1150(&boneMatrix,
                             &(*(sMat_1150**)(self->mModel + 0x30))[self->mBoneIndices[self->mEmitters[i]->bone]]);
                boneMatrix.r[3] = t4vect_Zero;
                off = mul_1A08(boneMatrix, off);
                addEq_1A08(pos, off);
            }
        }
        if (emit) {
            t4Vector emitVel = add_1A08(add_1A08(scale_1A08(vel, typeData->velScale), scale_1A08(nrm, typeData->nrmScale)),
                                    scale_1A08(scale_1A08(nrm, typeData->nrmSpeedScale), speed));
            if (typeData->dirX != 0.0f || typeData->dirY != 0.0f || typeData->dirZ != 0.0f) {
                sMat_1150 boneMatrix;
                CopyMat_1150(&boneMatrix,
                             &(*(sMat_1150**)(self->mModel + 0x30))[self->mBoneIndices[self->mEmitters[i]->bone]]);
                boneMatrix.r[3] = t4vect_Zero;
                float dx = typeData->dirX;
                float dy = typeData->dirY;
                float dz = typeData->dirZ;
                t4Vector dir;
                dir.x = dx;
                dir.y = dy;
                dir.z = dz;
                dir.w = 1.0f;
                dir = mul_1A08(boneMatrix, dir);
                addEq_1A08(emitVel, dir);
            }
            cBaseClass_DynamicEmitter_updateBASE(self->mEmitters[i], &pos, &emitVel, 1, 0.01666666753590107f);
        } else {
            cBaseClass_DynamicEmitter_updateBASE(self->mEmitters[i], &pos, 0, 0, 0.01666666753590107f);
        }
    }
}
#else
    float speed = len_1A08(vel);
    for (int i = 0; i < 10; i++) {
        int emit = 0;
        if (self->mEmitters[i] == 0)
            continue;
        // createEmitter builds every slot as a cAttachedDynamicEmitter.
        cAttachedDynamicEmitter* emitter = static_cast<cAttachedDynamicEmitter*>(self->mEmitters[i]);
        tAttachedEmitterTypeData* typeData = static_cast<tAttachedEmitterTypeData*>(emitter->mTypeData);
        if (emitter->mStopped == 0 && typeData->minSpeed * 27.77777862548828f <= speed
            && speed <= typeData->maxSpeed * 27.77777862548828f)
            emit = 1;
        if (typeData->chance < 0.99f && typeData->chance < randf_1150())
            emit = 0;
        if (typeData->pulse < 0.99f) {
            emitter->mPhase += typeData->pulseRate * 0.01666666753590107f;
            if (emitter->mPhase >= 4.0f)
                emitter->mPhase -= 4.0f;
            if (typeData->pulse < (perlinNoise(3, emitter->mPhase) + 1.0f) * 0.5f)
                emit = 0;
        }
        const t4Matrix* bone = &self->mModel->SkelMatrices[self->mBoneIndices[emitter->mBoneIndex]];
        t4Vector pos = bone->row[3];
        {
            float ox = typeData->offX;
            float oy = typeData->offY;
            float oz = typeData->offZ;
            t4Vector off;
            off.x = ox;
            off.y = oy;
            off.z = oz;
            off.w = 1.0f;
            int which = emitter->mBoneIndex;
            float side;
            if (which == 25) {
                self->mDisableSnowTrailSpray = 1;
                float rx = randRange_1150(-85.0f, 85.0f);
                float rz = randRange_1150(-14.0f, 14.0f);
                off.x = ox + rx;
                off.z = oz + rz;
            } else if (which == 23) {
                side = 75.0f;
                off.x = ox + side;
            } else if (which == 24) {
                side = 75.0f;
                off.x = ox - side;
            }
            off.x *= self->mModel->ScaleVect.x;
            off.y *= self->mModel->ScaleVect.y;
            off.z *= self->mModel->ScaleVect.z;
            if (off.x != 0.0f || off.y != 0.0f || off.z != 0.0f) {
                t4Matrix boneMatrix;
                CopyMat_1150(&boneMatrix, bone);
                boneMatrix.row[3] = t4vect_Zero;
                off = Mat4MulVec(&boneMatrix, off);
                addEq_1A08(pos, off);
            }
        }
        if (emit) {
            t4Vector emitVel = add_1A08(add_1A08(scale_1A08(vel, typeData->velScale),
                                                 scale_1A08(nrm, typeData->nrmScale)),
                                        scale_1A08(scale_1A08(nrm, typeData->nrmSpeedScale), speed));
            if (typeData->dirX != 0.0f || typeData->dirY != 0.0f || typeData->dirZ != 0.0f) {
                t4Matrix boneMatrix;
                CopyMat_1150(&boneMatrix, bone);
                boneMatrix.row[3] = t4vect_Zero;
                float dx = typeData->dirX;
                float dy = typeData->dirY;
                float dz = typeData->dirZ;
                t4Vector dir;
                dir.x = dx;
                dir.y = dy;
                dir.z = dz;
                dir.w = 1.0f;
                dir = Mat4MulVec(&boneMatrix, dir);
                addEq_1A08(emitVel, dir);
            }
            cBaseClass_DynamicEmitter_updateBASE(emitter, &pos, &emitVel, 1, 0.01666666753590107f);
        } else {
            cBaseClass_DynamicEmitter_updateBASE(emitter, &pos, 0, 0, 0.01666666753590107f);
        }
    }
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cAttachedEmitterFX_render);
#ifdef SKIP_ASM
extern "C" void cDynamicEmitter_render(void* obj, int level);

/**
 * Renders an attached-emitter FX object's emitters with cDynamicEmitter_render.
 *
 * Each used slot of the 10 (mEmitters) is drawn only when mRider is on screen (mIsOnScreen) or mFERider is shown
 * (mVisible). The draw layer is 7, or for a front-end rider its mDrawLayer + 1, or 22 when that layer is negative.
 * cRider's cRider_renderAttachedEmitterFX and cFERider_render call it.
 */
void cAttachedEmitterFX::render()
{
    int i;
    for (i = 0; i < 10; i++) {
        if (mEmitters[i] != 0) {
            int level = 7;
            if (mFERider != 0)
                level = (mFERider->mDrawLayer < 0) ? 22 : mFERider->mDrawLayer + 1;
            cFERider* feRider = mFERider;
            if ((mRider != 0 && mRider->mIsOnScreen != 0) || (feRider != 0 && feRider->mVisible != 0))
                cDynamicEmitter_render(mEmitters[i], level);
        }
    }
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cAttachedEmitterFX_createEmitter);
#ifdef SKIP_ASM
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern char str_cAttachedDynamicEmitter[];
extern char* cAttachedEmitterFX_mEmitterDataArray;  /* the 20 attached-emitter type records (0x110 bytes each) */

/**
 * Creates an attached dynamic emitter of a type on a bone in the first free emitter slot.
 *
 * Builds it with cMemMan_alloc(528, "cAttachedDynamicEmitter") and cAttachedDynamicEmitter_cAttachedDynamicEmitter, stores @p boneIndex as its bone (+0x200),
 * clears its stopped flag (+0x204) and points it (+0x20C) at type record @p typeIndex of cAttachedEmitterFX_mEmitterDataArray (0x110 bytes each), then
 * calls its virtual setupEmitter (slot 3) with that record and the emitter's current seed (m_emitter.SeedX0) and its
 * virtual reset (slot 2). The bolt-on FX code (cBoltOnFXInterface_createEntry) calls it.
 *
 * @param typeIndex  the emitter type (record index in cAttachedEmitterFX_mEmitterDataArray)
 * @param boneIndex  the attach point (index into the 26 bone indices)
 * @return the slot index (0-9), or -1 when all 10 slots are used
 */
int cAttachedEmitterFX::createEmitter(int typeIndex, int boneIndex)
{
    cBaseClass_DynamicEmitter** slot = mEmitters;
    int i;
    for (i = 0; i < 10; i++, slot++) {
        if (*slot == 0) {
            cAttachedDynamicEmitter* n = new (str_cAttachedDynamicEmitter, 0, 0) cAttachedDynamicEmitter;
            char* typeData = cAttachedEmitterFX_mEmitterDataArray + typeIndex * 272;
            *slot = n;
            ((cAttachedDynamicEmitter*)*slot)->mBoneIndex = boneIndex;
            ((cAttachedDynamicEmitter*)*slot)->mStopped = 0;
            ((cAttachedDynamicEmitter*)*slot)->mTypeData = typeData;
            cAttachedDynamicEmitter* emitter = (cAttachedDynamicEmitter*)*slot;
            emitter->setupEmitter((tParticleData*)emitter->mTypeData, emitter->m_emitter.SeedX0);
            (*slot)->reset();
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cAttachedEmitterFX_deleteEmitter);
#ifdef SKIP_ASM
/**
 * Deletes the emitter in one slot of an attached-emitter FX object and clears the slot.
 *
 * A used slot's emitter is destroyed through its virtual destructor (slot 4) with flags 3 (destroy and free). The
 * bolt-on FX code calls it to release its entries.
 *
 * @param idx  the slot index (0-9)
 */
void cAttachedEmitterFX::deleteEmitter(int idx)
{
    delete mEmitters[idx];
    mEmitters[idx] = 0;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cAttachedEmitterFX_stopEmitter);
#ifdef SKIP_ASM
/**
 * Stops the emitter in one slot from emitting: sets its stopped flag (mStopped) to 1.
 *
 * cAttachedEmitterFX_update then updates it with emission off. No retail code calls it.
 *
 * @param emitterIndex  the slot index (0-9); the slot must be used
 */
void cAttachedEmitterFX::stopEmitter(int emitterIndex)
{
    // the slots hold cAttachedDynamicEmitters (cAttachedEmitterFX_createEmitter)
    ((cAttachedDynamicEmitter*)mEmitters[emitterIndex])->mStopped = 1;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cAttachedEmitterFX_resumeEmitter);
#ifdef SKIP_ASM
/**
 * Lets the emitter in one slot emit again: clears its stopped flag (mStopped).
 *
 * The counterpart of cAttachedEmitterFX_stopEmitter. No retail code calls it.
 *
 * @param emitterIndex  the slot index (0-9); the slot must be used
 */
void cAttachedEmitterFX::resumeEmitter(int emitterIndex)
{
    // the slots hold cAttachedDynamicEmitters (cAttachedEmitterFX_createEmitter)
    ((cAttachedDynamicEmitter*)mEmitters[emitterIndex])->mStopped = 0;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cAttachedEmitterFX_disableEmitter);
#ifdef SKIP_ASM
/**
 * Disables the emitter in one slot: clears its m_enabled.
 *
 * No retail code calls it.
 *
 * @param emitterIndex  the slot index (0-9); the slot must be used
 */
void cAttachedEmitterFX::disableEmitter(int emitterIndex)
{
    mEmitters[emitterIndex]->m_enabled = 0;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cAttachedEmitterFX_enableEmitter);
#ifdef SKIP_ASM
/**
 * Enables the emitter in one slot: sets its m_enabled to 1.
 *
 * The counterpart of cAttachedEmitterFX_disableEmitter. No retail code calls it.
 *
 * @param emitterIndex  the slot index (0-9); the slot must be used
 */
void cAttachedEmitterFX::enableEmitter(int emitterIndex)
{
    mEmitters[emitterIndex]->m_enabled = 1;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cAttachedEmitterFX_lookUpBones);
#ifdef SKIP_ASM
extern "C" int cAnimModel_getBoneSkelIndex(void*, int, const char*);
extern char str_shinleft_b[];
extern char str_footleft_b[];
extern char str_shinright_b[];
extern char str_footright_b[];
extern char str_thighleft_b[];
extern char str_thighright_b[];
extern char str_lowerspine[];
extern char str_middlespine[];
extern char str_upperspine[];
extern char str_clavicleleft[];
extern char str_handright_b[];
extern char str_bicepleft[];
extern char str_biceptwistleft[];
extern char str_forearmleft_b[];
extern char str_handleft_b[];
extern char str_clavicleright[];
extern char str_bicepright[];
extern char str_biceptwistright[];
extern char str_forearmright_b[];
extern char str_hips_b[];
extern char str_neck[];
extern char str_head_b[];
extern char str_board_childg_b[];


/**
 * Looks up the 26 attach-point bone indices of an attached-emitter FX object's model and marks them found.
 *
 * Indices 0-21 come from model part 0 with cAnimModel_getBoneSkelIndex: head, neck, upper/middle/lower spine, hips,
 * then the left arm (clavicle, bicep, bicep twist, forearm, hand), the right arm, the left leg (thigh, shin, foot) and
 * the right leg. Indices 22-25 are all "board_childg" in part 1 (the board); the update offsets 23 and 24 along x and
 * spreads 25 at random. Sets mBonesLookedUp; cAttachedEmitterFX_update calls it on demand.
 */
void cAttachedEmitterFX::lookUpBones()
{
    mBoneIndices[0] = cAnimModel_getBoneSkelIndex(mModel, 0, str_head_b);
    mBoneIndices[1] = cAnimModel_getBoneSkelIndex(mModel, 0, str_neck);
    mBoneIndices[2] = cAnimModel_getBoneSkelIndex(mModel, 0, str_upperspine);
    mBoneIndices[3] = cAnimModel_getBoneSkelIndex(mModel, 0, str_middlespine);
    mBoneIndices[4] = cAnimModel_getBoneSkelIndex(mModel, 0, str_lowerspine);
    mBoneIndices[5] = cAnimModel_getBoneSkelIndex(mModel, 0, str_hips_b);
    mBoneIndices[6] = cAnimModel_getBoneSkelIndex(mModel, 0, str_clavicleleft);
    mBoneIndices[7] = cAnimModel_getBoneSkelIndex(mModel, 0, str_bicepleft);
    mBoneIndices[8] = cAnimModel_getBoneSkelIndex(mModel, 0, str_biceptwistleft);
    mBoneIndices[9] = cAnimModel_getBoneSkelIndex(mModel, 0, str_forearmleft_b);
    mBoneIndices[10] = cAnimModel_getBoneSkelIndex(mModel, 0, str_handleft_b);
    mBoneIndices[11] = cAnimModel_getBoneSkelIndex(mModel, 0, str_clavicleright);
    mBoneIndices[12] = cAnimModel_getBoneSkelIndex(mModel, 0, str_bicepright);
    mBoneIndices[13] = cAnimModel_getBoneSkelIndex(mModel, 0, str_biceptwistright);
    mBoneIndices[14] = cAnimModel_getBoneSkelIndex(mModel, 0, str_forearmright_b);
    mBoneIndices[15] = cAnimModel_getBoneSkelIndex(mModel, 0, str_handright_b);
    mBoneIndices[16] = cAnimModel_getBoneSkelIndex(mModel, 0, str_thighleft_b);
    mBoneIndices[17] = cAnimModel_getBoneSkelIndex(mModel, 0, str_shinleft_b);
    mBoneIndices[18] = cAnimModel_getBoneSkelIndex(mModel, 0, str_footleft_b);
    mBoneIndices[19] = cAnimModel_getBoneSkelIndex(mModel, 0, str_thighright_b);
    mBoneIndices[20] = cAnimModel_getBoneSkelIndex(mModel, 0, str_shinright_b);
    mBoneIndices[21] = cAnimModel_getBoneSkelIndex(mModel, 0, str_footright_b);
    mBoneIndices[22] = cAnimModel_getBoneSkelIndex(mModel, 1, str_board_childg_b);
    mBoneIndices[23] = cAnimModel_getBoneSkelIndex(mModel, 1, str_board_childg_b);
    mBoneIndices[24] = cAnimModel_getBoneSkelIndex(mModel, 1, str_board_childg_b);
    mBoneIndices[25] = cAnimModel_getBoneSkelIndex(mModel, 1, str_board_childg_b);
    for (int i = 0; i < 26; i++) {
        // NOTE: empty in retail (likely a compiled-out per-handle assert)
    }
    mBonesLookedUp = 1;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", tDrop_tDrop);
#ifdef SKIP_ASM
/**
 * Constructs a screen-splash drop (0x3C bytes): clears its active flag.
 */
tDrop::tDrop()
{
    mActive = 0;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", tDrop_init);
#ifdef SKIP_ASM
extern int D_004A3AFC;
// NOTE: tunables are float members of global records; splat names each field separately.
struct sTun_2598 {
    float v;
};
extern sTun_2598 cSplashToggles_m_DropMinLifeSpan_2598 __asm__("cSplashToggles_m_DropMinLifeSpan");
extern sTun_2598 cSplashToggles_m_DropMaxLifeSpan_2598 __asm__("cSplashToggles_m_DropMaxLifeSpan");
extern sTun_2598 cSplashToggles_m_DropMinSize_2598 __asm__("cSplashToggles_m_DropMinSize");
extern sTun_2598 cSplashToggles_m_DropMaxWidthHeightDifference_2598 __asm__("cSplashToggles_m_DropMaxWidthHeightDifference");
extern sTun_2598 cSplashToggles_m_DropMaxRotationChange_2598 __asm__("cSplashToggles_m_DropMaxRotationChange");


struct sV4_2598 {
    float x, y, z, w;
    sV4_2598() {}
    sV4_2598(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
};

extern sV4_2598 cSplashToggles_m_DropTintMin;
extern sV4_2598 cSplashToggles_m_DropTintMax;
extern t2Vector t2vect_Zero[]; // PORT: 8-byte object, declared unsized so it is not $gp-addressed

struct sPart_2598 {
    int active;
    t2Vector pos;
    t2Vector size;
    t2Vector vel;
    int age;
    float life;
    sV4_2598 color;
    float angle;
    float spin;
};

// PORT: float bit-pattern random number in [0,1) (seed reused as float storage).
static inline float randf_2598()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

static inline float randRange_2598(float lo, float hi)
{
    return lo + (hi - lo) * randf_2598();
}

static inline sV4_2598 operator*(const sV4_2598& a, float s)
{
    return sV4_2598(a.x * s, a.y * s, a.z * s, a.w * s);
}

static inline sV4_2598 operator+(const sV4_2598& a, const sV4_2598& b)
{
    return sV4_2598(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
}

extern "C" void tDrop_init_2598(sPart_2598* p, const t2Vector& pos, t2Vector* range) __asm__("tDrop_init");
/**
 * Starts a screen-splash drop at a position with a random size, life, spin and tint.
 *
 * The width is random between "Drop Min Size" (cSplashToggles_m_DropMinSize) and @p range x; the height is the width plus a random amount
 * within "Drop Max Width Height Difference" (cSplashToggles_m_DropMaxWidthHeightDifference), clamped to the minimum size and @p range y. The life is
 * random between "Drop Min/Max Life Span" (cSplashToggles_m_DropMinLifeSpan, cSplashToggles_m_DropMaxLifeSpan); the velocity starts at t2vect_Zero, the rotation at
 * a random 0-360 degrees and its change over the life within +/- cSplashToggles_m_DropMaxRotationChange (the menu labels this one "Crystal Max
 * Rotation Overall Change"); the tint is a random blend of "Drop Tint Min" (cSplashToggles_m_DropTintMin) and "Drop Tint Max"
 * (cSplashToggles_m_DropTintMax). Sets the drop active and its age to 0.
 *
 * @param drop  the drop
 * @param pos  the screen position
 * @param range  the largest width (x) and height (y)
 */
extern "C" void tDrop_init_2598(sPart_2598* drop, const t2Vector& pos, t2Vector* range)
{
    float maxY = range->y;
    float maxX = range->x;
    float x = randRange_2598(cSplashToggles_m_DropMinSize_2598.v, maxX);
    float rawHeight = x + randRange_2598(-cSplashToggles_m_DropMaxWidthHeightDifference_2598.v, cSplashToggles_m_DropMaxWidthHeightDifference_2598.v);
    float y = (rawHeight >= cSplashToggles_m_DropMinSize_2598.v) ? MinOf(rawHeight, maxY)
                                                              : cSplashToggles_m_DropMinSize_2598.v;
    drop->age = 0;
    drop->life = randRange_2598(cSplashToggles_m_DropMinLifeSpan_2598.v, cSplashToggles_m_DropMaxLifeSpan_2598.v);
    drop->active = 1;
    drop->size = t2Vector(x, y);
    drop->pos = pos;
    drop->vel = t2vect_Zero[0];
    drop->angle = randf_2598() * 360.0f;
    drop->spin = randRange_2598(-cSplashToggles_m_DropMaxRotationChange_2598.v, cSplashToggles_m_DropMaxRotationChange_2598.v);
    float tintMix = randf_2598();
    drop->color = cSplashToggles_m_DropTintMin * (1.0f - tintMix) + cSplashToggles_m_DropTintMax * tintMix;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", tDrop_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int D_004A3AFC;
struct sTun_2810 {
    float v;
};
extern sTun_2810 cSplashToggles_m_MinVelocityForPushoff_2810 __asm__("cSplashToggles_m_MinVelocityForPushoff");
extern sTun_2810 cSplashToggles_m_DropMinVelocityJiggleX_2810 __asm__("cSplashToggles_m_DropMinVelocityJiggleX");
extern sTun_2810 cSplashToggles_m_DropMaxVelocityJiggleX_2810 __asm__("cSplashToggles_m_DropMaxVelocityJiggleX");
extern sTun_2810 cSplashToggles_m_DropMinVelocityJiggleY_2810 __asm__("cSplashToggles_m_DropMinVelocityJiggleY");
extern sTun_2810 cSplashToggles_m_DropMaxVelocityJiggleY_2810 __asm__("cSplashToggles_m_DropMaxVelocityJiggleY");
extern sTun_2810 cSplashToggles_m_DropMinSizeGrowth_2810 __asm__("cSplashToggles_m_DropMinSizeGrowth");
extern sTun_2810 cSplashToggles_m_DropMaxSizeGrowth_2810 __asm__("cSplashToggles_m_DropMaxSizeGrowth");
extern sTun_2810 cSplashToggles_m_DropMinPushOffSpeed_2810 __asm__("cSplashToggles_m_DropMinPushOffSpeed");
extern sTun_2810 cSplashToggles_m_DropMaxPushOffSpeed_2810 __asm__("cSplashToggles_m_DropMaxPushOffSpeed");
extern sTun_2810 cSplashToggles_m_DropMaxVelocity_2810 __asm__("cSplashToggles_m_DropMaxVelocity");
extern sTun_2810 cSplashToggles_m_DropMinVelocityUsage_2810 __asm__("cSplashToggles_m_DropMinVelocityUsage");
extern sTun_2810 cSplashToggles_m_DropMaxVelocityUsage_2810 __asm__("cSplashToggles_m_DropMaxVelocityUsage");
extern t2Vector kSplashScreenCenter;

struct sV2_2810 {
    float x, y;
    sV2_2810() {}
    sV2_2810(float ax, float ay) : x(ax), y(ay) {}
    sV2_2810(const sV2_2810& o) : x(o.x), y(o.y) {}
    float Length() const { return SqrtF(x * x + y * y); }
};

struct sPart_2810 {
    int active;
    sV2_2810 pos;
    sV2_2810 size;
    sV2_2810 vel;
    float age;
    float life;
};

static inline float randf_2810()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

static inline float randRange_2810(float lo, float hi)
{
    return lo + (hi - lo) * randf_2810();
}

static inline sV2_2810 randScale_2810(const float& x, const float& y, float lo, float hi)
{
    return sV2_2810(randRange_2810(x * lo, x * hi), randRange_2810(y * lo, y * hi));
}

static inline float clamp_2810(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

static inline sV2_2810 operator*(const sV2_2810& a, float s)
{
    return sV2_2810(a.x * s, a.y * s);
}

static inline float Length2_2810(const float& x, const float& y)
{
    return SqrtF(x * x + y * y);
}

static inline sV2_2810 Normalize_2810(const sV2_2810& v)
{
    float len = v.Length();
    if (len != 0.0f) {
        float inv = 1.0f / len;
        return sV2_2810(v.x * inv, v.y * inv);
    }
    return v;
}

static inline void addRand_2810(float& v, float lo, float hi)
{
    v += randRange_2810(lo, hi);
}

extern "C" void tDrop_update_2810(sPart_2810* p, float t) __asm__("tDrop_update");
/**
 * Moves a screen-splash drop one frame and deactivates it when it expires or leaves the 640x480 screen.
 *
 * Ages it by 1/60, jiggles the velocity by random amounts ("Drop Min/Max Velocity Jiggle X/Y", cSplashToggles_m_DropMinVelocityJiggleX..AC) and
 * pushes it away from the screen centre (kSplashScreenCenter) by a random "Drop Min/Max Push Off Speed" scaled by
 * how far @p cameraSpeed is above "Min Velocity For Pushoff" (cSplashToggles_m_MinVelocityForPushoff) towards 120 (clamped 0-1). The size grows by a random
 * "Drop Min/Max Size Growth", the speed is capped at "Drop Maximum Velocity" and the position moves by the velocity
 * scaled per axis by a random "Drop Min/Max Velocity Usage" factor.
 *
 * @param drop  the drop
 * @param cameraSpeed  the camera speed (km/h) from cSplashManager_update
 */
extern "C" void tDrop_update_2810(sPart_2810* drop, float cameraSpeed)
{
    drop->age += 0.016666667f;
    addRand_2810(drop->vel.x, cSplashToggles_m_DropMinVelocityJiggleX_2810.v, cSplashToggles_m_DropMaxVelocityJiggleX_2810.v);
    addRand_2810(drop->vel.y, cSplashToggles_m_DropMinVelocityJiggleY_2810.v, cSplashToggles_m_DropMaxVelocityJiggleY_2810.v);
    sV2_2810 dir = Normalize_2810(sV2_2810(drop->pos.x - kSplashScreenCenter.x, drop->pos.y - kSplashScreenCenter.y));
    float k = clamp_2810((cameraSpeed - cSplashToggles_m_MinVelocityForPushoff_2810.v) / (120.0f - cSplashToggles_m_MinVelocityForPushoff_2810.v), 0.0f, 1.0f);
    {
        sV2_2810 push = dir * k * randRange_2810(cSplashToggles_m_DropMinPushOffSpeed_2810.v, cSplashToggles_m_DropMaxPushOffSpeed_2810.v);
        drop->vel.x += push.x;
        drop->vel.y += push.y;
    }
    float speed = Length2_2810(drop->vel.x, drop->vel.y);
    addRand_2810(drop->size.x, cSplashToggles_m_DropMinSizeGrowth_2810.v, cSplashToggles_m_DropMaxSizeGrowth_2810.v);
    addRand_2810(drop->size.y, cSplashToggles_m_DropMinSizeGrowth_2810.v, cSplashToggles_m_DropMaxSizeGrowth_2810.v);
    float maxSpeed = cSplashToggles_m_DropMaxVelocity_2810.v;
    if (speed > maxSpeed) {
        sV2_2810& velocity = drop->vel;
        velocity = (speed != 0.0f ? sV2_2810(drop->vel.x * (1.0f / speed), drop->vel.y * (1.0f / speed)) : velocity) * maxSpeed;
    }
    {
        sV2_2810 step = randScale_2810(drop->vel.x, drop->vel.y, cSplashToggles_m_DropMinVelocityUsage_2810.v, cSplashToggles_m_DropMaxVelocityUsage_2810.v);
        drop->pos.x += step.x;
        drop->pos.y += step.y;
    }
    if (drop->age >= drop->life || drop->pos.x + drop->size.x <= 0.0f || 640.0f <= drop->pos.x - drop->size.x
        || drop->pos.y + drop->size.y <= 0.0f || 480.0f <= drop->pos.y - drop->size.y) {
        drop->active = 0;
    }
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", tDrop_render);
#ifdef SKIP_ASM
struct sVec2_2C30 {
    float x, y;
    sVec2_2C30() {}
    sVec2_2C30(float ax, float ay) : x(ax), y(ay) {}
};

struct sVec4_2C30 {
    float x, y, z, w;
    sVec4_2C30() {}
    sVec4_2C30(const sVec2_2C30& v, const float& az, const float& aw) : x(v.x), y(v.y), z(az), w(aw) {}
};

class cRender_2C30 {
public:
    char pad[0x10D8];
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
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
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v30();
    virtual void v31();
    virtual void v32();
    virtual void v33();
    virtual void v34();
    virtual void v35();
    virtual void v36();
    virtual void v37();
    virtual void v38();
    virtual void v39();
    virtual void v40();
    virtual void v41();
    virtual void v42();
    virtual void v43();
    virtual void v44();
    virtual void v45();
    virtual void v46();
    virtual void v47();
    virtual void v48();
    virtual void v49();
    virtual void v50();
    virtual void v51();
    virtual void v52();
    virtual void v53();
    virtual void v54();
    virtual void v55();
    virtual void v56();
    virtual void v57();
    virtual void v58();
    virtual void v59();
    virtual void v60();
    virtual void v61();
    virtual void v62();
    virtual void v63();
    virtual void v64();
    virtual void v65();
    virtual void v66();
    virtual void v67();
    virtual void v68();
    virtual void v69();
    virtual void v70();
    virtual void v71();
    virtual void v72();
    virtual void v73();
    virtual void v74();
    virtual void v75();
    virtual void v76();
    virtual void v77();
    virtual void DrawSprite(const sVec4_2C30& pos, void* tex, void* a, void* b, sVec4_2C30* col, int n, float ang);
};

extern t2Vector tDrop_render_uv0;
extern int tDrop_render_uv0InitFlag;
extern t2Vector tDrop_render_uv1;
extern int tDrop_render_uv1InitFlag;

// Writes *m_texid: the subscript m_texid[0] reschedules tDrop_render against retail.
static inline void setId_2C30(sDrawState* p, int v)
{
    *p->m_textureState.m_texid = v;
}

static inline float lerp_2C30(float a, float d, float t)
{
    t *= d;
    return a + t;
}

// PORT: the unit declares tDrop_render later as (tDrop*, const t2Vector*); typed body bound by asm label.
extern "C" void tDrop_render_impl(tDrop* obj, sVec2_2C30* off) __asm__("tDrop_render");
/**
 * Draws a screen-splash drop as a rotated sprite offset by @p off.
 *
 * The alpha (first tint component) fades by 1 - (age / life)^2 and the angle is rotation + rotation change * age / life
 * degrees. Puts _EffectTexMap[66] into the current draw state's texture and calls cPS2GraphicsMan_DrawRotatedSprite
 * (virtual slot 79) with the drop's size, UVs (0,0)-(1,1) kept in function statics, and count 1. cSplashManager_render
 * calls it.
 *
 * @param obj  the drop
 * @param off  the screen offset added to the drop position
 */
extern "C" void tDrop_render_impl(tDrop* obj, sVec2_2C30* off)
{
    if (!tDrop_render_uv0InitFlag) {
        tDrop_render_uv0.x = 0.0f;
        tDrop_render_uv0InitFlag = 1;
        tDrop_render_uv0.y = 0.0f;
    }
    if (!tDrop_render_uv1InitFlag) {
        tDrop_render_uv1InitFlag = 1;
        tDrop_render_uv1.x = 1.0f;
        tDrop_render_uv1.y = 1.0f;
    }
    // The life ratio time/duration is written out twice (fade, then rotation);
    // CSE turns the second division into the mov.s copy retail has.
    float fade = obj->mAge / obj->mDeath;
    sVec4_2C30 colour = *(sVec4_2C30*)obj->mColour;
    fade = 1.0f - fade * fade;
    colour.x *= fade;
    float ang = lerp_2C30(obj->mRotation, obj->mRotationChangeOverLifetime, obj->mAge / obj->mDeath);
    int id = GrMan->_EffectTexMap[66];
    setId_2C30(GrMan->m_pCurrentDrawState, id);
#if RETAIL_VTABLES
    ((cRender_2C30*)cGraphicsMan_TheGraphicsMan)->DrawSprite(
        sVec4_2C30(sVec2_2C30(obj->mPosition[0] + off->x, obj->mPosition[1] + off->y), 0.0f, 1.0f), obj->mSize,
        &tDrop_render_uv0, &tDrop_render_uv1, &colour, 1, ang * 0.01745329424738884f);
#else
    t4Vector pos;
    pos.x = obj->mPosition[0] + off->x;
    pos.y = obj->mPosition[1] + off->y;
    pos.z = 0.0f;
    pos.w = 1.0f;
    t2Vector halfSize(obj->mSize[0], obj->mSize[1]);
    tARGB tint(colour.x, colour.y, colour.z, colour.w);
    cGraphicsMan_TheGraphicsMan->DrawRotatedSprite(pos, halfSize, tDrop_render_uv0, tDrop_render_uv1, tint,
                                                   ang * 0.01745329424738884f, 1);
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", __8tCrystal);
#ifdef SKIP_ASM
/**
 * Constructs a screen-splash ice crystal: clears its active flag (+0x4) and returns it.
 */
tCrystal::tCrystal()
{
    mActive = 0;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", tCrystal_init);
#ifdef SKIP_ASM
extern int D_004A3AFC;
// NOTE: tunables are float members of global records; splat names each field separately.
struct sTun_2D70 {
    float v;
};
extern sTun_2D70 cSplashToggles_m_CrystalMinLifeSpan_2D70 __asm__("cSplashToggles_m_CrystalMinLifeSpan");
extern sTun_2D70 cSplashToggles_m_CrystalMaxLifeSpan_2D70 __asm__("cSplashToggles_m_CrystalMaxLifeSpan");
extern sTun_2D70 cSplashToggles_m_CrystalMinSize_2D70 __asm__("cSplashToggles_m_CrystalMinSize");
extern sTun_2D70 cSplashToggles_m_CrystalMaxSize_2D70 __asm__("cSplashToggles_m_CrystalMaxSize");
extern sTun_2D70 cSplashToggles_m_CrystalMaxWidthHeightDifference_2D70 __asm__("cSplashToggles_m_CrystalMaxWidthHeightDifference");
extern sTun_2D70 cSplashToggles_m_CrystalMaxRotationChange_2D70 __asm__("cSplashToggles_m_CrystalMaxRotationChange");

struct sV2_2D70 {
    float x, y;
    sV2_2D70() {}
    sV2_2D70(float ax, float ay) : x(ax), y(ay) {}
};

struct sV4_2D70 {
    float x, y, z, w;
    sV4_2D70() {}
    sV4_2D70(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
};

extern sV4_2D70 cSplashToggles_m_CrystalTintMin;
extern sV4_2D70 cSplashToggles_m_CrystalTintMax;
extern sV2_2D70 t2vect_Zero_2D70[] __asm__("t2vect_Zero"); // PORT: 8-byte object, declared unsized so it is not $gp-addressed

struct sPart_2D70 {
    int dead;
    int active;
    sV2_2D70 pos;
    sV2_2D70 size;
    sV2_2D70 vel;
    int age;
    float life;
    sV4_2D70 color;
    float angle;
    float spin;
    int mSmallMovementTimeLeft;     // 0x40 (tCrystal's [O] names)
    int mSmallMovementX;
    int mSmallMovementY;
};

// PORT: float bit-pattern random number in [0,1) (seed reused as float storage).
static inline float randf_2D70()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

static inline float randRange_2D70(float lo, float hi)
{
    return lo + (hi - lo) * randf_2D70();
}

static inline float randSym_2D70(const float s)
{
    return randRange_2D70(-s, s);
}

static inline float clamp_2D70(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

static inline sV4_2D70 operator*(const sV4_2D70& a, float s)
{
    return sV4_2D70(a.x * s, a.y * s, a.z * s, a.w * s);
}

static inline sV4_2D70 operator+(const sV4_2D70& a, const sV4_2D70& b)
{
    return sV4_2D70(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
}

extern "C" void tCrystal_init_2D70(sPart_2D70* p, const sV2_2D70& pos, int n) __asm__("tCrystal_init");
/**
 * Starts a screen-splash ice crystal at a position with a random size, life, tint and spin.
 *
 * The width is random between "Crystal Min/Max Size" (cSplashToggles_m_CrystalMinSize, cSplashToggles_m_CrystalMaxSize); the height is the width plus a random
 * amount within "Crystal Max Width Height Difference", clamped to the same range; both shrink by 0.7 per crystal
 * already placed in the group (@p n). The life is random between "Crystal Min/Max Life Span"; the velocity starts at
 * t2vect_Zero, the tint is a random blend of "Crystal Tint Min/Max" (cSplashToggles_m_CrystalTintMin, cSplashToggles_m_CrystalTintMax), the rotation a random
 * 0-360 degrees and its change within +/- cSplashToggles_m_CrystalMaxRotationChange. Clears the jiggle timer and direction (+0x40..+0x48) and +0x0 (On
 * Tour mNumSpawned), and sets the crystal active.
 *
 * @param crystal  the crystal
 * @param pos  the screen position
 * @param n  its number within the group (0 for the first)
 */
extern "C" void tCrystal_init_2D70(sPart_2D70* crystal, const sV2_2D70& pos, int n)
{
    float x = randRange_2D70(cSplashToggles_m_CrystalMinSize_2D70.v, cSplashToggles_m_CrystalMaxSize_2D70.v);
    float rawHeight = x + randSym_2D70(cSplashToggles_m_CrystalMaxWidthHeightDifference_2D70.v);
    float y = clamp_2D70(rawHeight, cSplashToggles_m_CrystalMinSize_2D70.v, cSplashToggles_m_CrystalMaxSize_2D70.v);
    for (int i = 0; i < n; i++) {
        x *= 0.699999988079071f;
        y *= 0.699999988079071f;
    }
    crystal->age = 0;
    crystal->life = randRange_2D70(cSplashToggles_m_CrystalMinLifeSpan_2D70.v, cSplashToggles_m_CrystalMaxLifeSpan_2D70.v);
    crystal->active = 1;
    crystal->size = sV2_2D70(x, y);
    crystal->pos = pos;
    crystal->vel = t2vect_Zero_2D70[0];
    float tintMix = randf_2D70();
    crystal->color = cSplashToggles_m_CrystalTintMin * (1.0f - tintMix) + cSplashToggles_m_CrystalTintMax * tintMix;
    crystal->angle = randf_2D70() * 360.0f;
    crystal->spin = randSym_2D70(cSplashToggles_m_CrystalMaxRotationChange_2D70.v);
    crystal->mSmallMovementTimeLeft = 0;
    crystal->mSmallMovementX = 0;
    crystal->mSmallMovementY = 0;
    crystal->dead = 0;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", tCrystal_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int D_004A3AFC;
struct sTun_3030 {
    float v;
};
extern sTun_3030 cSplashToggles_m_MinVelocityForPushoff_3030 __asm__("cSplashToggles_m_MinVelocityForPushoff");
extern sTun_3030 cSplashToggles_m_CrystalMinVelocityJiggleX_3030 __asm__("cSplashToggles_m_CrystalMinVelocityJiggleX");
extern sTun_3030 cSplashToggles_m_CrystalMaxVelocityJiggleX_3030 __asm__("cSplashToggles_m_CrystalMaxVelocityJiggleX");
extern sTun_3030 cSplashToggles_m_CrystalMinVelocityJiggleY_3030 __asm__("cSplashToggles_m_CrystalMinVelocityJiggleY");
extern sTun_3030 cSplashToggles_m_CrystalMaxVelocityJiggleY_3030 __asm__("cSplashToggles_m_CrystalMaxVelocityJiggleY");
extern sTun_3030 cSplashToggles_m_CrystalMinJiggleTime_3030 __asm__("cSplashToggles_m_CrystalMinJiggleTime");
extern sTun_3030 cSplashToggles_m_CrystalMaxJiggleTime_3030 __asm__("cSplashToggles_m_CrystalMaxJiggleTime");
extern sTun_3030 cSplashToggles_m_CrystalMinSizeGrowth_3030 __asm__("cSplashToggles_m_CrystalMinSizeGrowth");
extern sTun_3030 cSplashToggles_m_CrystalMaxSizeGrowth_3030 __asm__("cSplashToggles_m_CrystalMaxSizeGrowth");
extern sTun_3030 cSplashToggles_m_CrystalMinPushOffSpeed_3030 __asm__("cSplashToggles_m_CrystalMinPushOffSpeed");
extern sTun_3030 cSplashToggles_m_CrystalMaxPushOffSpeed_3030 __asm__("cSplashToggles_m_CrystalMaxPushOffSpeed");
extern sTun_3030 cSplashToggles_m_CrystalMaxVelocity_3030 __asm__("cSplashToggles_m_CrystalMaxVelocity");
extern t2Vector kSplashScreenCenter;

struct sV2_3030 {
    float x, y;
    sV2_3030() {}
    sV2_3030(float ax, float ay) : x(ax), y(ay) {}
    sV2_3030(const sV2_3030& o) : x(o.x), y(o.y) {}
    float Length() const { return SqrtF(x * x + y * y); }
};

struct sPart_3030 {
    int dead;
    int active;
    sV2_3030 pos;
    sV2_3030 size;
    sV2_3030 vel;
    float age;
    float life;
    char pad28[0x40 - 0x28];
    float mSmallMovementTimeLeft;   // 0x40 (tCrystal's [O] names)
    float mSmallMovementX;
    float mSmallMovementY;
};

static inline float randf_3030()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

static inline float randRange_3030(float lo, float hi)
{
    return lo + (hi - lo) * randf_3030();
}

static inline float clamp_3030(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

static inline sV2_3030 operator*(const sV2_3030& a, float s)
{
    return sV2_3030(a.x * s, a.y * s);
}

static inline float Length2_3030(const float& x, const float& y)
{
    return SqrtF(x * x + y * y);
}

static inline sV2_3030 Normalize_3030(const sV2_3030& v)
{
    float len = v.Length();
    if (len != 0.0f) {
        float inv = 1.0f / len;
        return sV2_3030(v.x * inv, v.y * inv);
    }
    return v;
}

static inline void addRand_3030(float& v, float lo, float hi)
{
    v += randRange_3030(lo, hi);
}

extern "C" void tCrystal_update_3030(sPart_3030* p, float t) __asm__("tCrystal_update");
/**
 * Moves a screen-splash ice crystal one frame and deactivates it when it expires or leaves the 640x480 screen.
 *
 * Ages it by 1/60; when its jiggle timer (+0x40) runs out it picks a new one ("Crsytal Min/Max Time In One Jiggle
 * Direction") and a new random jiggle (+0x44, +0x48, "Crystal Min/Max Velocity Jiggle X/Y") that is added to the
 * velocity every frame. It is pushed away from the screen centre (kSplashScreenCenter) by a random "Crystal Min/Max
 * Push Off Speed" scaled by how far @p cameraSpeed is above "Min Velocity For Pushoff" towards 120 (clamped 0-1), grows by a
 * random "Crystal Min/Max Size Growth", has its speed capped at "Crystal Maximum Velocity" and moves by its velocity.
 *
 * @param crystal  the crystal
 * @param cameraSpeed  the camera speed (km/h) from cSplashManager_update
 */
extern "C" void tCrystal_update_3030(sPart_3030* crystal, float cameraSpeed)
{
    crystal->mSmallMovementTimeLeft -= 0.016666667f;
    crystal->age += 0.016666667f;
    if (crystal->mSmallMovementTimeLeft < 0.0f) {
        crystal->mSmallMovementTimeLeft = randRange_3030(cSplashToggles_m_CrystalMinJiggleTime_3030.v,
                                                         cSplashToggles_m_CrystalMaxJiggleTime_3030.v);
        crystal->mSmallMovementX = randRange_3030(cSplashToggles_m_CrystalMinVelocityJiggleX_3030.v,
                                                  cSplashToggles_m_CrystalMaxVelocityJiggleX_3030.v);
        crystal->mSmallMovementY = randRange_3030(cSplashToggles_m_CrystalMinVelocityJiggleY_3030.v,
                                                  cSplashToggles_m_CrystalMaxVelocityJiggleY_3030.v);
    }
    crystal->vel.x += crystal->mSmallMovementX;
    crystal->vel.y += crystal->mSmallMovementY;
    sV2_3030 dir = Normalize_3030(sV2_3030(crystal->pos.x - kSplashScreenCenter.x,
                                           crystal->pos.y - kSplashScreenCenter.y));
    float k = clamp_3030((cameraSpeed - cSplashToggles_m_MinVelocityForPushoff_3030.v) / (120.0f - cSplashToggles_m_MinVelocityForPushoff_3030.v), 0.0f, 1.0f);
    {
        sV2_3030 push = dir * k * randRange_3030(cSplashToggles_m_CrystalMinPushOffSpeed_3030.v, cSplashToggles_m_CrystalMaxPushOffSpeed_3030.v);
        crystal->vel.x += push.x;
        crystal->vel.y += push.y;
    }
    float speed = Length2_3030(crystal->vel.x, crystal->vel.y);
    addRand_3030(crystal->size.x, cSplashToggles_m_CrystalMinSizeGrowth_3030.v, cSplashToggles_m_CrystalMaxSizeGrowth_3030.v);
    addRand_3030(crystal->size.y, cSplashToggles_m_CrystalMinSizeGrowth_3030.v, cSplashToggles_m_CrystalMaxSizeGrowth_3030.v);
    float maxSpeed = cSplashToggles_m_CrystalMaxVelocity_3030.v;
    if (speed > maxSpeed) {
        sV2_3030& velocity = crystal->vel;
        velocity = (speed != 0.0f ? sV2_3030(crystal->vel.x * (1.0f / speed), crystal->vel.y * (1.0f / speed)) : velocity) * maxSpeed;
    }
    crystal->pos.x += crystal->vel.x;
    crystal->pos.y += crystal->vel.y;
    if (crystal->age >= crystal->life || crystal->pos.x + crystal->size.x <= 0.0f || 640.0f <= crystal->pos.x - crystal->size.x
        || crystal->pos.y + crystal->size.y <= 0.0f || 480.0f <= crystal->pos.y - crystal->size.y) {
        crystal->active = 0;
    }
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", tCrystal_render);
#ifdef SKIP_ASM
struct sV4_3418 {
    float x, y, z, w;
};
struct sPos_3418 {
    float x, y, z, w;
    float u, v;
    sPos_3418(float ax, float ay, const float& az = 0.0f, const float& aw = 1.0f) {
        u = ax;
        v = ay;
        x = ax;
        y = ay;
        w = aw;
        z = az;
    }
};

class cGfx_3418 {
public:
    char pad[0x10D8];
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3();
    virtual void v4(); virtual void v5(); virtual void v6(); virtual void v7();
    virtual void v8(); virtual void v9(); virtual void v10(); virtual void v11();
    virtual void v12(); virtual void v13(); virtual void v14(); virtual void v15();
    virtual void v16(); virtual void v17(); virtual void v18(); virtual void v19();
    virtual void v20(); virtual void v21(); virtual void v22(); virtual void v23();
    virtual void v24(); virtual void v25(); virtual void v26(); virtual void v27();
    virtual void v28(); virtual void v29(); virtual void v30(); virtual void v31();
    virtual void v32(); virtual void v33(); virtual void v34(); virtual void v35();
    virtual void v36(); virtual void v37(); virtual void v38(); virtual void v39();
    virtual void v40(); virtual void v41(); virtual void v42(); virtual void v43();
    virtual void v44(); virtual void v45(); virtual void v46(); virtual void v47();
    virtual void v48(); virtual void v49(); virtual void v50(); virtual void v51();
    virtual void v52(); virtual void v53(); virtual void v54(); virtual void v55();
    virtual void v56(); virtual void v57(); virtual void v58(); virtual void v59();
    virtual void v60(); virtual void v61(); virtual void v62(); virtual void v63();
    virtual void v64(); virtual void v65(); virtual void v66(); virtual void v67();
    virtual void v68(); virtual void v69(); virtual void v70(); virtual void v71();
    virtual void v72(); virtual void v73(); virtual void v74(); virtual void v75();
    virtual void v76(); virtual void v77();
    virtual void DrawX(float, const sPos_3418&, const t3Vector&, const t2Vector&, const t2Vector&, const sV4_3418&, int);
};

// The crystal's texture: effect texture map entry 67 (cGraphicsMan::_EffectTexMap, 0x105C), read as a word.
static inline int crystalTexture_3418(cPS2GraphicsMan* graphicsMan)
{
    return graphicsMan->_EffectTexMap[67];
}

struct sEm_3418 {
    int f0, f4;
    float f8, fC;
    t3Vector f10;
    float pad1C_;
    float f20, f24;
    sV4_3418 col;
    float f38, f3C;
};

extern t2Vector tCrystal_render_uv0;
extern int tCrystal_render_uv0InitFlag;
extern t2Vector tCrystal_render_uv1;
extern int tCrystal_render_uv1InitFlag;

/**
 * Draws a screen-splash ice crystal as a rotated sprite offset by @p off.
 *
 * The alpha (first tint component) fades by 1 - (age / life)^2 and the angle is rotation + rotation change * age / life
 * degrees. Puts _EffectTexMap[67] into the current draw state's texture and calls cPS2GraphicsMan_DrawRotatedSprite
 * (virtual slot 79) with the crystal's size, UVs (0,0)-(1,1) kept in function statics, and count 1.
 * cSplashManager_render calls it.
 *
 * @param off  the screen offset added to the crystal position
 */
void tCrystal::render(const t2Vector* off)
{
    if (tCrystal_render_uv0InitFlag == 0) {
        tCrystal_render_uv0.x = 0.0f;
        tCrystal_render_uv0InitFlag = 1;
        tCrystal_render_uv0.y = 0.0f;
    }
    if (tCrystal_render_uv1InitFlag == 0) {
        tCrystal_render_uv1InitFlag = 1;
        tCrystal_render_uv1.x = 1.0f;
        tCrystal_render_uv1.y = 1.0f;
    }
    float fade = mAge / mDeath;
    sV4_3418 col = *(sV4_3418*)&mColour[0];
    fade = 1.0f - fade * fade;
    col.x *= fade;
    *GrMan->m_pCurrentDrawState->m_textureState.m_texid = crystalTexture_3418(GrMan);
#if RETAIL_VTABLES
    ((cGfx_3418*)cGraphicsMan_TheGraphicsMan)->DrawX(
        (mRotation + mAge / mDeath * mRotationChangeOverLifetime) * 0.01745329424738884f,
        sPos_3418(mPosition[0] + off->x, mPosition[1] + off->y), *(t3Vector*)&mSize[0], tCrystal_render_uv0,
        tCrystal_render_uv1, col, 1);
#else
    t4Vector pos;
    pos.x = mPosition[0] + off->x;
    pos.y = mPosition[1] + off->y;
    pos.z = 0.0f;
    pos.w = 1.0f;
    t2Vector halfSize(mSize[0], mSize[1]);
    tARGB tint(col.x, col.y, col.z, col.w);
    cGraphicsMan_TheGraphicsMan->DrawRotatedSprite(pos, halfSize, tCrystal_render_uv0, tCrystal_render_uv1, tint,
            (mRotation + mAge / mDeath * mRotationChangeOverLifetime) * 0.01745329424738884f, 1);
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cSplashManager_cSplashManager);
#ifdef SKIP_ASM
/**
 * Constructs a splash manager for one view: an object node with empty pools of drops and ice crystals.
 *
 * Runs the cObjNode constructor with @p bucket, stores @p viewIndex (+0x10) and the vtable (+0xC), builds 30
 * drops (0x3C bytes from +0x1C) and 30 ice crystals (0x4C bytes from +0x724), clears the rest of the state
 * (+0x101C = 1.0) and resets it (cSplashManager_reset). Drop and crystal are the SplashToggles debug menu's words.
 *
 * @param bucket     passed to the cObjNode constructor (On Tour: const int bucket)
 * @param viewIndex  the view whose camera the splashes belong to
 */
// Particle emitter constructor: builds the two 30-entry element pools and resets the emitter state.
cSplashManager::cSplashManager(int bucket, unsigned int viewIndex)
    : cObjNode(bucket), mViewIndex(viewIndex), mNumActiveDrops(0), mNumActiveCrystals(0)
{
    mLastCameraPositionValid = 0;
    mLastCameraPosition.x = 0.0f;
    mLastCameraPosition.y = 0.0f;
    mLastCameraPosition.z = 0.0f;
    mLastCameraPosition.w = 1.0f;
    mLastCameraSpeed = 0.0f;
    mNumSplashesToAdd = 0.0f;
    cSplashManager::reset();
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", _$_14cSplashManager);
#ifdef SKIP_ASM
extern char cSplashManager_vtbl[];

/**
 * Destroys a splash manager; it owns nothing of its own, so its cObjNode part does the work and frees it when asked.
 */
cSplashManager::~cSplashManager()
{
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("seg/seg_1F1548", cSplashManager_AddCrystal);
#ifdef SKIP_ASM


struct sEmit_3640 {
    char pad[0x18];
    int count;
    char pad1C[0x724 - 0x1C];
    tCrystal parts[1];
};

extern int D_004A3AFC;
extern int cSplashToggles_m_NumIceCrystals;
extern float cSplashToggles_m_CrystalGroupSpacingX;
extern float cSplashToggles_m_CrystalGroupSpacingY;
extern "C" void tCrystal_init(tCrystal*, t2Vector*, int);

// PORT: float bit-pattern random number in [0,1) (seed reused as float storage).
static inline float randf_3640()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

static inline float randRange_3640(float lo, float hi)
{
    return lo + (hi - lo) * randf_3640();
}

/**
 * Adds a group of @p n ice crystals around a screen position to the splash manager.
 *
 * Each crystal, while fewer than "Max Crystals" (cSplashToggles_m_NumIceCrystals) are active (+0x18), goes to @p basePos plus a random offset
 * within +/- "Crystal Group Spacing X/Y" (cSplashToggles_m_CrystalGroupSpacingX, cSplashToggles_m_CrystalGroupSpacingY) and is started by tCrystal_init with its number in
 * the group; the active count then grows.
 *
 * @param basePos  the group position
 * @param n  how many crystals to add
 */
void cSplashManager::AddCrystal(t2Vector* basePos, int n)
{
    for (int i = 0; i < n; i++) {
        if (mNumActiveCrystals < cSplashToggles_m_NumIceCrystals) {
            t2Vector off;
            off.x = randRange_3640(-cSplashToggles_m_CrystalGroupSpacingX, cSplashToggles_m_CrystalGroupSpacingX);
            off.y = randRange_3640(-cSplashToggles_m_CrystalGroupSpacingY, cSplashToggles_m_CrystalGroupSpacingY);
            t2Vector pos;
            pos.x = basePos->x + off.x;
            pos.y = basePos->y + off.y;
            tCrystal_init(&((&mCrystalList[0]))[mNumActiveCrystals], &pos, i);
            mNumActiveCrystals++;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("seg/seg_1F1548", cSplashManager_AddDrop);
#ifdef SKIP_ASM
// tDrop_init reads its position through a const t2Vector&. The PS2 passes the by-value t2Vector as the address of a
// caller-made copy, which is what the definition reads; on the host it travels on the stack, so the host passes the
// copy by reference itself.
#ifdef HOST
extern "C" void tDrop_init_byRef(void* drop, const t2Vector& pos, void* range) __asm__("tDrop_init");
static inline void tDrop_init(void* drop, t2Vector pos, void* range)
{
    tDrop_init_byRef(drop, pos, range);
}
#else
extern "C" void tDrop_init(void *, t2Vector, void *);
#endif /* HOST */
extern int cSplashToggles_m_NumDrops;

extern "C" void cSplashManager_AddDrop_37A8(void *arg0, t2Vector *arg1, void *arg2) __asm__("cSplashManager_AddDrop");
/**
 * Adds one drop to the splash manager when fewer than "Max Drops" (cSplashToggles_m_NumDrops) are active.
 *
 * Starts the next free drop (0x3C bytes from +0x1C) with tDrop_init and bumps the active drop count (+0x14).
 * cSplashManager_update (a crystal shedding a drop) and cSplashManager_AddSplashes call it.
 *
 * @param vvsplashManager  the splash manager
 * @param basePos  the drop position (copied)
 * @param maxSize  the largest drop size
 */
extern "C" void cSplashManager_AddDrop_37A8(void *vvsplashManager, t2Vector *basePos, void *maxSize) {
    cSplashManager* vsplashManager = (cSplashManager*)vvsplashManager;
    cSplashManager* splashManager = (cSplashManager*)vsplashManager;
    int n = splashManager->mNumActiveDrops;
    if (n < cSplashToggles_m_NumDrops) {
        tDrop_init(&splashManager->mDropList[n], *basePos, maxSize);
        splashManager->mNumActiveDrops = splashManager->mNumActiveDrops + 1;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("seg/seg_1F1548", cSplashManager_AddSplashes);
#ifdef SKIP_ASM

extern int D_004A3AFC;
extern float cSplashToggles_m_PercentageIceCrystal;
extern int cSplashToggles_m_IceCrystalMinGrouping;
extern int cSplashToggles_m_IceCrystalMaxGrouping;
extern float cSplashToggles_m_DropMaxSize;
unsigned int BXrand();
extern "C" void cSplashManager_AddCrystal_3810(void*, t2Vector*, int) __asm__("cSplashManager_AddCrystal");
extern "C" void cSplashManager_AddDrop(void*, t2Vector*, t2Vector*);

// PORT: float bit-pattern random number in [0,1) (seed reused as float storage).
static inline float randf_3810()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

static inline float randScaled_3810(float s)
{
    return randf_3810() * s;
}

/**
 * Spawns the splashes owed this frame at random screen positions.
 *
 * Takes the whole part of the splash counter (+0x1024, On Tour mNumSplashesToAdd) and keeps the fraction. Each splash
 * goes to a random point of the 640x480 screen; with the chance "Percentage Ice Crystals" (cSplashToggles_m_PercentageIceCrystal) it is a group of
 * "Ice Crystal Minimum in Group" to "Maximum in Group" crystals (BXrand, at least 1, all counted) added by
 * cSplashManager_AddCrystal, otherwise one drop of "Drop Max Size" (cSplashToggles_m_DropMaxSize) square added by cSplashManager_AddDrop. Quirk: the group
 * size is BXrand() % (maximum - minimum), a division by zero when the two settings are equal. cSplashManager_update
 * calls it.
 */
void cSplashManager::AddSplashes()
{
    float acc = mNumSplashesToAdd;
    int n = (int)acc;
    mNumSplashesToAdd = acc - (float)n;
    while (n > 0) {
        t2Vector pos;
        pos.x = randScaled_3810(640.0f);
        pos.y = randScaled_3810(480.0f);
        if (randf_3810() < cSplashToggles_m_PercentageIceCrystal) {
            int k = cSplashToggles_m_IceCrystalMinGrouping + BXrand() % (unsigned int)(cSplashToggles_m_IceCrystalMaxGrouping - cSplashToggles_m_IceCrystalMinGrouping);
            if (k <= 0)
                k = 1;
            n -= k;
            cSplashManager_AddCrystal_3810(((char*)this), &pos, k);
        } else {
            t2Vector dropSize;
            dropSize.x = cSplashToggles_m_DropMaxSize;
            dropSize.y = cSplashToggles_m_DropMaxSize;
            cSplashManager_AddDrop(((char*)this), &pos, &dropSize);
            n--;
        }
    }
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cSplashManager_reset);
#ifdef SKIP_ASM
/**
 * Resets the screen splash effect: no active drops or crystals and no remembered camera or snowfall.
 *
 * Clears the last-camera-position-valid flag (+0x100C), the splashes still to add (+0x1024), the active drop and
 * crystal counts (+0x14, +0x18) and the last snowfall intensity (+0x1028); the floats are cleared with integer zero
 * stores. Virtual (cSplashManager_vtbl +0x70); called by the constructor and, when a camera snaps, by cSplashManager_CameraSnapped.
 */
void cSplashManager::reset()
{
    mLastCameraPositionValid = 0;
    mNumSplashesToAdd = 0.0f;
    mNumActiveDrops = 0;
    mNumActiveCrystals = 0;
    mLastSnowfallIntensity = 0.0f;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cSplashManager_update);
#ifdef SKIP_ASM
extern int cSplashToggles_m_Enable;
extern int cSplashToggles_m_NumIceCrystals;
extern float cSplashToggles_m_PercentageIceCrystalSpawnChance;
extern int cSplashToggles_m_MaxSpawnPerCrystal;
// NOTE: tunable float member of a global record; splat names the field separately.
struct sTun_39E0 {
    float v;
};
extern sTun_39E0 cSplashToggles_m_DropMinSize_39E0 __asm__("cSplashToggles_m_DropMinSize");
unsigned int BXrand();


struct sV2_39E0 {
    float x, y;
    sV2_39E0() {}
    sV2_39E0(float ax, float ay) : x(ax), y(ay) {}
    sV2_39E0 operator*(float s) const { return sV2_39E0(x * s, y * s); }
    float& X() { return x; }
    float& Y() { return y; }
};

struct sSmoke_39E0 {
    int active;
    char pad[0x3C - 4];
};

struct sPart_39E0 {
    int bursts;
    int active;
    sV2_39E0 pos;
    sV2_39E0 size;
    char pad[0x4C - 0x18];
};

struct sBase_39E0 {
    int pad[3];
};

struct sVBase_39E0 : sBase_39E0 {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3();
    virtual void v4(); virtual void v5(); virtual void v6(); virtual void v7();
    virtual void v8(); virtual void v9(); virtual void v10(); virtual void v11();
    virtual void v12(); virtual void Reset();
};

struct sEmitter_39E0 : sVBase_39E0 {
    unsigned int idx;
    int nSmoke;
    int nParts;
    sSmoke_39E0 smoke[30];
    sPart_39E0 parts[30];
    int hasPrev;
    t4Vector prevPos;
    float speed;
};

extern "C" void cSplashManager_AddSplashes(cSplashManager* self);
extern "C" void tDrop_update_39E0(sSmoke_39E0*, float) __asm__("tDrop_update");
extern "C" void tCrystal_update_39E0(sPart_39E0*, float) __asm__("tCrystal_update");
extern "C" void cSplashManager_AddDrop_39E0(void*, sV2_39E0*, sV2_39E0*) __asm__("cSplashManager_AddDrop");

/**
 * Updates this view's screen splashes: tracks the camera speed, spawns ice crystals and lets them shed drops.
 *
 * Needs SplashToggles "Enable" (cSplashToggles_m_Enable) and an existing view. The speed is the view position's change per
 * frame times 60 * 0.036 (probably km/h); above 1000 (a camera cut) everything resets. cSplashManager_AddSplashes spawns
 * crystals, every drop and crystal is updated with the speed and dead ones are replaced by the last. With a
 * chance set by "Percentage Ice Crystal Spawn", one random crystal sheds a drop of 0.6 x its size, at most
 * "Max Spawn Per Crystal" times and only above "Drop Min Size".
 */
void cSplashManager::update()
{
    sEmitter_39E0* self = (sEmitter_39E0*)this;
    if (cSplashToggles_m_Enable == 0)
        return;
    cGameViewMan* w = SSXApp->Game->ViewMan;
    if (self->idx >= w->m_uiNumView)
        return;
    t4Vector pos = w->PlayerCamera[self->idx]->Pose.P;
    if (self->hasPrev) {
        t4Vector moved;
        Vec4SubOutCopy(&moved, pos, self->prevPos);
        self->speed = Vec4Length(moved) * 59.999996185302734f * 0.035999998450279236f;
    } else {
        self->speed = 0.0f;
        self->hasPrev = 1;
    }
    if (self->speed > 1000.0f) {
        reset();
        self->speed = 0.0f;
    }
    self->prevPos = pos;
    AddSplashes();

    int i = 0;
    while (i < self->nSmoke) {
        sSmoke_39E0* sm = &self->smoke[i];
        tDrop_update_39E0(sm, self->speed);
        if (sm->active) {
            i++;
        } else {
            self->smoke[i] = self->smoke[self->nSmoke - 1];
            self->nSmoke--;
        }
    }

    int pick = -1;
    union {
        unsigned int i;
        float f;
    } rnd;
    rnd.i = (BXrand() & 0x7FFFFF) | kFloatOneBits;
    if ((rnd.f - 1.0f) * (float)self->nParts / (float)cSplashToggles_m_NumIceCrystals < cSplashToggles_m_PercentageIceCrystalSpawnChance && self->nParts > 0)
        pick = BXrand() % self->nParts;

    i = 0;
    while (i < self->nParts) {
        sPart_39E0* part = &self->parts[i];
        tCrystal_update_39E0(part, self->speed);
        if (part->active) {
            if (pick == i && self->parts[i].bursts < cSplashToggles_m_MaxSpawnPerCrystal) {
                self->parts[i].bursts++;
                sV2_39E0 sz = part->size * 0.6000000238418579f;
                if (sz.X() > cSplashToggles_m_DropMinSize_39E0.v && sz.Y() > cSplashToggles_m_DropMinSize_39E0.v)
                    cSplashManager_AddDrop_39E0(self, &self->parts[i].pos, &sz);
            }
            i++;
        } else {
            self->parts[i] = self->parts[self->nParts - 1];
            self->nParts--;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("seg/seg_1F1548", cSplashManager_render);
#ifdef SKIP_ASM
extern int cSplashToggles_m_Enable;
extern int cSplashToggles_m_Render;
extern int cRenderStateMan_m_indoor;
extern t4Matrix t4mat_Identity;

// PORT: the unit declares tDrop_render's typed body by asm label (tDrop_render_impl above).
extern "C" void tDrop_render(tDrop*, const t2Vector*);

/**
 * Draws this view's splash drops and ice crystals as 2D sprites over the 640x480 screen.
 *
 * Needs SplashToggles "Enable" and "Render" and this view (mViewIndex) being the one rendered. When
 * cRenderStateMan_m_indoor (a script-controlled flag that also gates other lens effects) is set, it resets the
 * splashes instead (reset). Draws in its own 2D scene with a pushed copy of the default draw state
 * (sDrawState_s_defaultDrawState), offset by the current viewport window's corner (GetViewportWindow).
 */
void cSplashManager::render()
{
    if (cSplashToggles_m_Enable == 0)
        return;
    if (cSplashToggles_m_Render == 0)
        return;
    if (mViewIndex != SSXApp->Game->ViewMan->m_uiCurrentView)
        return;
    if (cRenderStateMan_m_indoor) {
        reset();
        return;
    }
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    int i = 0;
    ps2GraphicsMan->PushViewport();
    const tRect& window = ps2GraphicsMan->GetViewportWindow();
    t2Vector off(window.X, window.Y);
    ps2GraphicsMan->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 1, 0);
    ps2GraphicsMan->PushView();
    ps2GraphicsMan->SetView1(t4mat_Identity);
    ps2GraphicsMan->m_pCurrentDrawState[1] = ps2GraphicsMan->m_pCurrentDrawState[0];
    ps2GraphicsMan->m_pCurrentDrawState++;
    *ps2GraphicsMan->m_pCurrentDrawState = sDrawState_s_defaultDrawState;
    SetDrawBits(ps2GraphicsMan->m_pCurrentDrawState, 2, 8, 0x1F, 5);
    SetDrawBits(ps2GraphicsMan->m_pCurrentDrawState, 1, 2, 3, 23);
    SetDrawBits(ps2GraphicsMan->m_pCurrentDrawState, 1, 0, 3, 20);
    SetDrawBits(ps2GraphicsMan->m_pCurrentDrawState, 1, 0, 0xFF, 12);
    SetDrawBits(ps2GraphicsMan->m_pCurrentDrawState, 1, 0, 3, 0);
    SetDrawBits(ps2GraphicsMan->m_pCurrentDrawState, 2, 0, 0x7FFFF, 10);
    SetDrawBits(ps2GraphicsMan->m_pCurrentDrawState, 1, 1, 1, 22);
    for (i = 0; i < mNumActiveDrops; i++)
        tDrop_render(&mDropList[i], &off);
    for (i = 0; i < mNumActiveCrystals; i++)
        mCrystalList[i].render(&off);
    ps2GraphicsMan->m_pCurrentDrawState--;
    ps2GraphicsMan->PopView();
    ps2GraphicsMan->PopViewport();
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", ReportImpact);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// cSplashManager::ReportImpactLocal takes (impactPos, speed); the retail code here sets the speed up first, which this
// order reproduces (on the PS2 the float travels in $f12 either way). The host passes the definition's order.
#ifdef HOST
extern "C" void cSplashManager_ReportImpactLocal(void* self, void* impactPos, float speed);
static inline void cSplashManager_ReportImpactLocal_4118(void* self, float speed, void* impactPos)
{
    cSplashManager_ReportImpactLocal(self, impactPos, speed);
}
#else
extern "C" void cSplashManager_ReportImpactLocal_4118(void *, float, void *) __asm__("cSplashManager_ReportImpactLocal");
#endif /* HOST */

/**
 * Reports a snow impact at a world position to the splash manager of every view.
 *
 * For each view of the game's view manager (m_uiNumView) it calls cSplashManager_ReportImpactLocal on
 * cGame_getSplashManager's result. The board-wake effect calls it with its burst point and strength.
 *
 * @param position  the impact position in the world
 * @param speed  the impact strength (a speed)
 */
extern "C" void ReportImpact(void *position, float speed) {
    unsigned int i = 0;
    if (SSXApp->Game->ViewMan->m_uiNumView != 0) {
        do {
            cSplashManager_ReportImpactLocal_4118(SSXApp->Game->getSplashManager(i++), speed, position);
        } while (i < SSXApp->Game->ViewMan->m_uiNumView);
    }
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cSplashManager_CameraSnapped);
#ifdef SKIP_ASM
cSplashManager* cGame_getSplashManager_41A8(void *, int) __asm__("cGame_getSplashManager__FPvi");

/**
 * Tells the splash effects that a camera snapped: resets the splash manager of each view using that camera.
 *
 * Loops over the game's views (SSXApp->Game->ViewMan: m_uiNumView, cameras in PlayerCamera); where view i's camera
 * is @p camera and cGame_getSplashManager__FPvi(game, i) returns a splash manager, it calls that manager's virtual
 * reset (slot 14, cSplashManager_reset), so no splashes carry over a camera cut. Called by cCameraController_snap
 * and cCameraController_snapCurrent (cameracontroller).
 *
 * @param camera  the camera that snapped
 */
extern "C" void cSplashManager_CameraSnapped(cCamera* camera) {
    unsigned int i = 0;
    if (SSXApp->Game->ViewMan->m_uiNumView != 0) {
        do {
            cGame* game = SSXApp->Game;
            if (camera == game->ViewMan->PlayerCamera[i]) {
                if (cGame_getSplashManager_41A8(game, i) != 0) {
                    cSplashManager* splashMan = cGame_getSplashManager_41A8(SSXApp->Game, i);
                    splashMan->reset();
                }
            }
            i += 1;
        } while (i < SSXApp->Game->ViewMan->m_uiNumView);
    }
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cSplashManager_ReportImpactLocal);
#ifdef SKIP_ASM

extern float cSplashToggles_m_FarthestImpactDistance;
extern float cSplashToggles_m_LowestImpactItensity;
extern float cSplashToggles_m_MinimumSnowfallForImpacts;
extern float cSplashToggles_m_ImpactMultiplier;

/**
 * Adds screen splashes for a snow impact near the view's camera.
 *
 * Nearness is 1 - (distance from the last camera position (+0x1010) to @p impactPos) / "Farthest Impact Distance" (cSplashToggles_m_FarthestImpactDistance).
 * When that is positive and the last snowfall intensity (+0x1028) is above "Lowest Snowfall For Impacts", it adds
 * nearness * clamp((@p speed * 0.036 - "Lowest Impact Intensity") / (120 - that), 0, 1) * "Impact Multiplier" to the
 * splash counter (+0x1024).
 *
 * @param impactPos  the impact position
 * @param speed  the impact strength (times 0.036, km/h)
 */
void cSplashManager::ReportImpactLocal(t4Vector* impactPos, float speed)
{
    float k = 1.0f - Vec4Length(Vec4Sub(*(&mLastCameraPosition),
            *impactPos)) / cSplashToggles_m_FarthestImpactDistance;
    if (k > 0.0f && mLastSnowfallIntensity > cSplashToggles_m_MinimumSnowfallForImpacts) {
        float lo = cSplashToggles_m_LowestImpactItensity;
        float impactRamp = (speed * 0.036f - lo) / (120.0f - lo);
        float impactWeight = (impactRamp >= 0.0f) ? MinOf(impactRamp, 1.0f) : 0.0f;
        mNumSplashesToAdd += k * impactWeight * cSplashToggles_m_ImpactMultiplier;
    }
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cSplashManager_ReportSnowfall);
#ifdef SKIP_ASM
extern float cSplashToggles_m_LowestSnowfallAmount;
extern float cSplashToggles_m_SnowfallMultiplier;

/**
 * Records the view's snowfall intensity and adds screen splashes for heavy snowfall.
 *
 * Stores @p intensity in mLastSnowfallIntensity. Above "Lowest Snowfall Amount" (cSplashToggles_m_LowestSnowfallAmount)
 * it adds @p intensity * (mLastCameraSpeed + 10) * "Snowfall Multiplier" / 130 to the splash counter
 * (mNumSplashesToAdd). The board-wake code calls it per view with the snow intensity.
 *
 * @param intensity  the snowfall intensity
 */
void cSplashManager::ReportSnowfall(float intensity)
{
    // stored through a reference: the plain member store sinks below the toggle load, unlike retail
    float& last = mLastSnowfallIntensity;
    last = intensity;
    if (cSplashToggles_m_LowestSnowfallAmount < intensity) {
        mNumSplashesToAdd += intensity * (mLastCameraSpeed + 10.0f)
                                            * (cSplashToggles_m_SnowfallMultiplier * 0.007692307699471712f);
    }
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", __8cSunHalo);
#ifdef SKIP_ASM
extern "C" void cSunHalo_InitLens(void *);
inline void* operator new[](unsigned int, void* p) { return p; }

// A tSunLens with its (empty) constructor: [O] On Tour's mColor is a tARGB, whose constructor gives the lens array
// the (empty) construction loop retail runs.
struct tSunLensInit : tSunLens {
    tSunLensInit() {}
};

/**
 * Constructs the sun halo: the halo base, its lens-flare table and the default lens set.
 *
 * g++ runs the cHalo base constructor (cHalo_cHalo), then it constructs the 16 lens entries (mSunLens; trivial), clears the
 * occlusion factor (mfOcclude) and the halo's mbOnScreen / mbRequestZSample shorts, then calls cSunHalo_InitLens for
 * the default flare.
 */
cSunHalo::cSunHalo()
{
    new (mSunLens) tSunLensInit[16];
    mfOcclude = 0.0f;
    mbRequestZSample = 0;
    mbOnScreen = 0;
    cSunHalo_InitLens(this);
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cSunHalo_InitLens);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
struct sCol_43E0 {
    float r, g, b, a;
};

extern sCol_43E0 kLens0Colour;
extern sCol_43E0 kLens1Colour;
extern sCol_43E0 kLens2Colour;
extern sCol_43E0 kLens3Colour;
extern sCol_43E0 kLens4Colour;
extern sCol_43E0 kLens5Colour;
extern sCol_43E0 D_004FAC40;
extern sCol_43E0 D_004FAC60;
extern sCol_43E0 D_004FAC80;



/**
 * Sets up the sun's default lens flare: nine lens elements with type, position, scale and colour.
 *
 * Clears the lens count (+0x200; On Tour mNumLens), then fills lens entries 0..8 (0x1C bytes each from +0x30: type,
 * position along the flare axis, scale, colour from kLens0Colour..D_004FAC80, On Tour's kLensNColour) and counts each
 * one. Types 1, 3, 0, 2, 0, 0, 1, 3, 1; positions run from 1.3 down to -1.0.
 */
void cSunHalo::InitLens()
{
    mNumLens = 0;
    ((&mSunLens[0]))[0].mType = 1;
    ((&mSunLens[0]))[0].mPosition = 1.2999999523162842f;
    ((&mSunLens[0]))[0].mScale = 0.03999999910593033f;
    (*(sCol_43E0*)&((&mSunLens[0]))[0].mColor[0]) = kLens0Colour;
    mNumLens++;
    ((&mSunLens[0]))[1].mType = 3;
    ((&mSunLens[0]))[1].mPosition = 0.595413327217102f;
    ((&mSunLens[0]))[1].mScale = 0.03453768044710159f;
    (*(sCol_43E0*)&((&mSunLens[0]))[1].mColor[0]) = kLens1Colour;
    mNumLens++;
    ((&mSunLens[0]))[2].mType = 0;
    ((&mSunLens[0]))[2].mPosition = 0.5f;
    ((&mSunLens[0]))[2].mScale = 0.20000000298023224f;
    (*(sCol_43E0*)&((&mSunLens[0]))[2].mColor[0]) = kLens2Colour;
    mNumLens++;
    ((&mSunLens[0]))[3].mType = 2;
    ((&mSunLens[0]))[3].mPosition = 0.20000000298023224f;
    ((&mSunLens[0]))[3].mScale = 0.025077050551772118f;
    (*(sCol_43E0*)&((&mSunLens[0]))[3].mColor[0]) = kLens3Colour;
    mNumLens++;
    ((&mSunLens[0]))[4].mType = 0;
    ((&mSunLens[0]))[4].mPosition = 0.0f;
    ((&mSunLens[0]))[4].mScale = 0.03999999910593033f;
    (*(sCol_43E0*)&((&mSunLens[0]))[4].mColor[0]) = kLens4Colour;
    mNumLens++;
    ((&mSunLens[0]))[5].mType = 0;
    ((&mSunLens[0]))[5].mPosition = -0.5141515731811523f;
    ((&mSunLens[0]))[5].mScale = 0.06998095661401749f;
    (*(sCol_43E0*)&((&mSunLens[0]))[5].mColor[0]) = kLens5Colour;
    mNumLens++;
    ((&mSunLens[0]))[6].mType = 1;
    ((&mSunLens[0]))[6].mPosition = -0.40145567059516907f;
    ((&mSunLens[0]))[6].mScale = 0.030118949711322784f;
    (*(sCol_43E0*)&((&mSunLens[0]))[6].mColor[0]) = D_004FAC40;
    mNumLens++;
    ((&mSunLens[0]))[7].mType = 3;
    ((&mSunLens[0]))[7].mPosition = -0.6160849332809448f;
    ((&mSunLens[0]))[7].mScale = 0.03999999910593033f;
    (*(sCol_43E0*)&((&mSunLens[0]))[7].mColor[0]) = D_004FAC60;
    mNumLens++;
    ((&mSunLens[0]))[8].mType = 1;
    ((&mSunLens[0]))[8].mPosition = -1.0f;
    ((&mSunLens[0]))[8].mScale = 0.0206892192363739f;
    (*(sCol_43E0*)&((&mSunLens[0]))[8].mColor[0]) = D_004FAC80;
    mNumLens++;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cSunHalo_RenderLens);
#ifdef SKIP_ASM
extern "C" float cRenderStateMan_LensIntensity(int);


static inline t2Vector operator-(const t2Vector& a, const t2Vector& b)
{
    return t2Vector(a.x - b.x, a.y - b.y);
}

static inline t2Vector operator+(const t2Vector& a, const t2Vector& b)
{
    return t2Vector(a.x + b.x, a.y + b.y);
}

static inline t2Vector operator*(const t2Vector& a, float s)
{
    return t2Vector(a.x * s, a.y * s);
}

// t4Vector with a by-reference float constructor (ctor only), for the sprite positions.
struct t4VectorRef : t4Vector {
    t4VectorRef(const float& ax, const float& ay, const float& az, const float& aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};

/**
 * Draws the sun's lens-flare elements along the line from the screen centre through the sun.
 *
 * Sets the current draw state's texture to the graphics manager's _EffectTexMap[45]. Each of the mNumLens entries of
 * the lens table (mSunLens: kind, distance, size, colour) sits at centre + (sun - centre) * distance, where the sun is
 * mScreenPosition; its alpha is scaled by mfOcclude *
 * cRenderStateMan_LensIntensity(6), its UVs pick a quarter of the texture by kind (0-3; others the left half) and it is
 * drawn as a size * 300 square with cPS2GraphicsMan_DrawSprite (virtual slot 78). cSunHalo_Render calls it.
 */
void cSunHalo::RenderLens()
{
    // the screen size converts as unsigned (cvt with the 2^32 fix-up), as retail does
    float cx = (float)GrMan->GetScreenWidth() * 0.5f;
    float cy = (float)(unsigned int)GrMan->GetScreenHeight() * 0.5f;
    t2Vector center(cx, cy);
    t2Vector sun(mScreenPosition.x, mScreenPosition.y);
    t2Vector dir = sun - center;
    cPS2GraphicsMan* gfx = GrMan;
    gfx->m_pCurrentDrawState->m_textureState.m_texid[0] = gfx->getEffectTexMap(45);
    for (int i = 0; i < mNumLens; i++) {
        t2Vector pos = center + dir * mSunLens[i].mPosition;
        t2Vector uv0;
        tARGB col = *(tARGB*)mSunLens[i].mColor; // same layout: mColor is On Tour's tARGB (A, R, G, B)
        col.A *= mfOcclude * cRenderStateMan_LensIntensity(6);
        t2Vector uv1;
        switch (mSunLens[i].mType) {
        case 0:
            uv0 = t2Vector(0.0f, 0.0f);
            uv1 = t2Vector(0.5f, 0.5f);
            break;
        case 1:
            uv0 = t2Vector(0.5f, 0.0f);
            uv1 = t2Vector(1.0f, 0.5f);
            break;
        case 2:
            uv0 = t2Vector(0.0f, 0.5f);
            uv1 = t2Vector(0.5f, 1.0f);
            break;
        case 3:
            uv0 = t2Vector(0.5f, 0.5f);
            uv1 = t2Vector(1.0f, 1.0f);
            break;
        default:
            uv0 = t2Vector(0.0f, 0.0f);
            uv1 = t2Vector(0.5f, 1.0f);
            break;
        }
        float spriteSize = mSunLens[i].mScale * 300.0f;
        t2Vector sz(spriteSize, spriteSize);
        GrMan->DrawSprite(t4VectorRef(pos.x, pos.y, 0.0f, 1.0f), sz, uv0, uv1, col);
    }
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cSunHalo_Render);
#ifdef SKIP_ASM
extern "C" float cRenderStateMan_SunColorR(int);
extern "C" float cRenderStateMan_SunColorG(int);
extern "C" float cRenderStateMan_SunColorB(int);
extern "C" float cRenderStateMan_SunIntensity(int);
extern "C" int cRenderStateMan_SunType(int);
extern "C" float cRenderStateMan_SunRadius(int);
extern "C" void cSunHalo_RenderLens_4A08(cSunHalo*, tViewInfo*) __asm__("cSunHalo_RenderLens");
extern t4Matrix t4mat_Identity;

// tARGB with by-reference float constructors (ctor only), for the sprite's colour (t4VectorRef: cSunHalo_RenderLens).
struct tARGBRef : tARGB {
    tARGBRef() {}
    tARGBRef(const float& a, const float& r, const float& g, const float& b)
    {
        A = a;
        R = r;
        G = g;
        B = b;
    }
};

/**
 * Draws the sun sprite and its lens flare for one view, in a pushed orthographic viewport.
 *
 * Skipped while the sun is not on screen (mbOnScreen). Uses render-state set 6 for view 0, else 7: the colour is
 * (1, SunColorR/G/B) with its alpha scaled by mfOcclude * SunIntensity, the size is SunRadius (1 means 320) and the
 * texture is _EffectTexMap[51 + SunType]; nothing is drawn when the alpha is not positive. Pushes a default draw state
 * (blend and texture fields set), the view's rectangle as an orthographic viewport and an identity view, draws a
 * size-square sprite at mScreenPosition (DrawSprite), calls cSunHalo_RenderLens and pops everything again.
 *
 * @param viewInfo  the view (On Tour ViewInfo): its mViewRect is the viewport
 * @param viewId  the view index (On Tour ViewID): render-state set 6 for view 0, 7 otherwise
 */
void cSunHalo::Render(tViewInfo* viewInfo, int viewId)
{
    if (mbOnScreen == 0)
        return;
    int id = !viewId ? 6 : 7;
    float sunRed = cRenderStateMan_SunColorR(id);
    float sunGreen = cRenderStateMan_SunColorG(id);
    float sunBlue = cRenderStateMan_SunColorB(id);
    tARGBRef col;
    col = tARGBRef(1.0f, sunRed, sunGreen, sunBlue);
    col.A *= mfOcclude * cRenderStateMan_SunIntensity(id);
    float size = cRenderStateMan_SunRadius(id);
    int tex = cRenderStateMan_SunType(id);
    if (size == 1.0f)
        size = 320.0f;
    if (col.A <= 0.0f)
        return;
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    gfx->m_pCurrentDrawState[1] = gfx->m_pCurrentDrawState[0];
    gfx->m_pCurrentDrawState++;
    *gfx->m_pCurrentDrawState = sDrawState_s_defaultDrawState;
    gfx->PushViewport();
    gfx->SetViewportOrthographic(viewInfo->mViewRect.X, viewInfo->mViewRect.Y, viewInfo->mViewRect.W,
                                 viewInfo->mViewRect.H, 0.0f, 1.0f, 1, 0);
    gfx->PushView();
    gfx->SetView1(t4mat_Identity);
    SetDrawBits(gfx->m_pCurrentDrawState, 1, 1, 1, 22);
    SetDrawBits(gfx->m_pCurrentDrawState, 1, 2, 3, 23);
    SetDrawBits(gfx->m_pCurrentDrawState, 1, 0, 3, 20);
    SetDrawBits(gfx->m_pCurrentDrawState, 1, 20, 0xFF, 12);
    SetDrawBits(gfx->m_pCurrentDrawState, 1, 0, 3, 0);
    SetDrawBits(gfx->m_pCurrentDrawState, 2, 0, 0x7FFFF, 10);
    SetDrawBits(gfx->m_pCurrentDrawState, 1, 7, 0x1F, 2);
    SetDrawBits(gfx->m_pCurrentDrawState, 2, 8, 0x1F, 5);
    gfx->m_pCurrentDrawState->m_textureState.m_texid[0] = gfx->getEffectTexMap(tex + 51);
    t4VectorRef pos(mScreenPosition.x, mScreenPosition.y, 0.0f, 1.0f);
    PC_HOOK(sun_flare, this, 1);        // PC: the flare's sprites move with the sun between ticks (pc/framerate.cpp)
    gfx->DrawSprite(pos, t2VectorRef(size, size), t2VectorRef(0.0f, 0.0f), t2VectorRef(1.0f, 1.0f), col);
    cSunHalo_RenderLens_4A08(this, viewInfo);
    PC_HOOK(sun_flare, this, 0);
    gfx->m_pCurrentDrawState--;
    gfx->PopView();
    gfx->PopViewport();
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cSunHalo_Process);
#ifdef SKIP_ASM
extern "C" int cRenderStateMan_SunType(int);
extern "C" float cRenderStateMan_SunPitchOffset(int);
extern "C" float cRenderStateMan_SunYawOffset(int);
extern "C" void fSinCos(float*, float*, float);

struct sV4_4DB8 : t4Vector {
    sV4_4DB8() {}
    sV4_4DB8(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};

struct sRect_4DB8 {
    float x, y, w, h;
};

struct sCam_4DB8 {
    sRect_4DB8 vp;
    sV4_4DB8 m[4];
    char pad50[8];
    float farClip;
    void MulVec(sV4_4DB8* out, const sV4_4DB8& v) const
    {
        *out = v;
        out->x = v.x * m[0].x + v.y * m[0].y + v.z * m[0].z + v.w * m[0].w;
        out->y = v.x * m[1].x + v.y * m[1].y + v.z * m[1].z + v.w * m[1].w;
        out->z = v.x * m[2].x + v.y * m[2].y + v.z * m[2].z + v.w * m[2].w;
        out->w = v.x * m[3].x + v.y * m[3].y + v.z * m[3].z + v.w * m[3].w;
    }
};

struct sSun_4DB8 {
    sRect_4DB8 rect;
    sRect_4DB8 clip;
    float f20;
    float depth;
    char pad28[4];
    unsigned short visible;
    unsigned short onScreen;
    char pad30[0x1F0 - 0x30];
    sV4_4DB8 screen;
    char pad200[4];
    float intensity;
};


// PORT: PS2-only VU0 inline asm (in-place vector * scalar).
static inline void ScaleEq_4DB8(sV4_4DB8& v, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(v), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
#else
    v.x *= s;
    v.y *= s;
    v.z *= s;
    v.w *= s;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (in-place vector add).
static inline void AddEq_4DB8(sV4_4DB8& a, const sV4_4DB8& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(a)
        : "m"(a), "m"(b)
        : "memory");
#else
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    a.w += b.w;
#endif /* EE_INLINE_ASM */
}

static inline float clamp_4DB8(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

/**
 * Places the sun on screen for one view and works out whether it is visible.
 *
 * With no sun (cRenderStateMan_SunType(6) == -1) it clears mbOnScreen and mbRequestZSample (+0x2C, +0x2E). Otherwise
 * the direction comes from render-state set 6, or 7 when @p flag is set: SunYawOffset and SunPitchOffset in degrees, or
 * a default of 107 and 16 degrees when both are 0. The sun is put that direction at the view's far clip (+0x58) - 500
 * from the camera position (from the view matrix); if cPS2GraphicsMan_GetOutCode (slot 91) culls it, both flags and
 * mfOcclude (+0x204) are cleared. Else both flags are set, mScreenPosition (+0x1F0) becomes
 * cPS2GraphicsMan_GetScreenCoord's result (slot 92), the 16x16 rectangle around it is mZRect (+0x0), a copy clamped to
 * the view is mZSRect (+0x10) and the depth is mZDist (+0x24). Likely bug: the y clamp uses the viewport's x plus its
 * height as the upper bound.
 *
 * @param cam  the view info: viewport rectangle, view matrix (+0x10) and far clip (+0x58)
 * @param flag  nonzero picks render-state set 7 instead of 6
 */
extern "C" void cSunHalo_Process(cSunHalo* self, sCam_4DB8* cam, int flag)
{
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    PC_HOOK(track_sun, self, flag);     // PC: an imported track's sun setting in the sun record (pc/tracks/sun.cpp)
    if (cRenderStateMan_SunType(6) == -1) {
        self->mbOnScreen = 0;
        self->mbRequestZSample = 0;
        return;
    }
    float dist = cam->farClip - 500.0f;
    int id = !flag ? 6 : 7;
    float azimuth = cRenderStateMan_SunYawOffset(id) * 0.01745329424738884f;
    float elevation = cRenderStateMan_SunPitchOffset(id) * 0.01745329424738884f;
    float sa, ca, sb, cb;
    if (azimuth == 0.0f && elevation == 0.0f) {
        fSinCos(&sa, &ca, 1.8675024509429932f);
        fSinCos(&sb, &cb, 0.27925270795822144f);
    } else {
        fSinCos(&sa, &ca, azimuth);
        fSinCos(&sb, &cb, elevation);
    }
    sV4_4DB8 dir;
    sV4_4DB8 sun;
    {
        // PORT: PS2-only VU0 inline asm (dir = row 3 of the view matrix * -1; written out in place:
        // an inline helper's parameter/frame pseudo keeps &temp in an s-reg up to the Project call).
        sV4_4DB8 viewPos = cam->m[3];
        sV4_4DB8 negViewPos;
        int scaleBits;
#if EE_INLINE_ASM
        __asm__(
            "mfc1      %1, %3\n"
            "lqc2      $vf4, %2\n"
            "qmtc2.ni  %1, $vf3\n"
            "vmulx.xyzw $vf5, $vf4, $vf3x\n"
            "sqc2      $vf5, %0\n"
            : "=m"(negViewPos), "=&r"(scaleBits)
            : "m"(viewPos), "f"(-1.0f)
            : "memory");
#else
        negViewPos.x = viewPos.x * -1.0f;
        negViewPos.y = viewPos.y * -1.0f;
        negViewPos.z = viewPos.z * -1.0f;
        negViewPos.w = viewPos.w * -1.0f;
#endif /* EE_INLINE_ASM */
        dir = negViewPos;
    }
    cam->MulVec(&sun, dir);
    dir = sun;
    dir.w = 1.0f;
    sun.x = ca * cb;
    sun.y = sa * cb;
    sun.z = sb;
    sun.w = 0.0f;
    ScaleEq_4DB8(sun, dist);
    AddEq_4DB8(sun, dir);
    if (ps2GraphicsMan->GetOutCode(sun)) {
        self->mbOnScreen = 0;
        self->mbRequestZSample = 0;
        self->mfOcclude = 0.0f;
        return;
    }
    self->mbOnScreen = 1;
    self->mbRequestZSample = 1;
    self->mScreenPosition = ps2GraphicsMan->GetScreenCoord(sun);
    PC_HOOK(sun_place, self, &sun);     // PC: the sun's point, its flare between ticks (pc/framerate.cpp)
    self->mZRect.X = self->mScreenPosition.x - 8.0f;
    self->mZRect.Y = self->mScreenPosition.y - 8.0f;
    self->mZRect.W = 16.0f;
    self->mZRect.H = 16.0f;
    *(sRect_4DB8*)&self->mZSRect = *(sRect_4DB8*)&self->mZRect;
    self->mZSRect.X = clamp_4DB8(self->mZSRect.X, 0.0f, cam->vp.x + cam->vp.w - 16.0f);
    self->mZSRect.Y = clamp_4DB8(self->mZSRect.Y, 0.0f, cam->vp.x + cam->vp.h - 16.0f);
    self->mZDist = self->mScreenPosition.z;
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", getRealTimeLights);
#ifdef SKIP_ASM

/**
 * Fetches the real-time lights for a lit object from the game's world light manager.
 *
 * Calls cWorldLightMan_getRealTimeLights(SSXApp->Game->WorldLightMan, @p litObject, bit 12 of the object's +0x8 as the
 * force flag). cPS2GraphicsMan_RenderModel calls it.
 *
 * @param litObject  the object being lit
 * @return the lights (cWorldLightMan_getRealTimeLights)
 */
extern "C" cIrradiance* getRealTimeLights(tInstanceRecord* litObject) {
    return SSXApp->Game->WorldLightMan->getRealTimeLights(litObject, ((int) (litObject->m_iFlags) >> 0xC) & 1);
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", cWorldLightMan_cWorldLightMan);
#ifdef SKIP_ASM
struct cWorldPainterManArg;
void *cWorldPainterMan_getQuery(void *, cWorldPainterManArg *)
    __asm__("cWorldPainterMan_getQuery__FPvP19cWorldPainterManArg");
extern char kWPR_Lighting;

/**
 * Constructs the world light manager: empty light tables, the light cache and a lighting query.
 *
 * The 8 overlap nodes (OverlapNodeList) and the 32 light cache entries (LightCacheArray) are built unused (their
 * constructors). Then it keeps @p pNash in m_pNash, builds the light cache (initLightCache) and stores in m_pWPQuery
 * the world painter manager's query for kWPR_Lighting.
 *
 * @param pNash  the world's NASH data
 */
cWorldLightMan::cWorldLightMan(cBXNash* pNash)
{
    m_pNash = pNash;
    initLightCache();
    cWorld* world = SSXApp->Game->World;
    m_pWPQuery = (tWorldPainterQuery*)cWorldPainterMan_getQuery(world->m_pWorldPainterMan,
                                                                (cWorldPainterManArg *)&kWPR_Lighting);
}
#endif

//100%
INCLUDE_ASM("seg/seg_1F1548", _$_14cWorldLightMan);
#ifdef SKIP_ASM
extern "C" void cWorldLightMan_purgeLightCache(void *);
void operator_delete(int *);

/**
 * Destroys the world light manager: its world-painter query, its light cache, then itself.
 *
 * Deletes the world-painter query (m_pWPQuery) through its virtual destructor if set, calls
 * cWorldLightMan_purgeLightCache (purgeLightCache) and frees the manager when bit 0 of g++'s delete flag is set.
 */
cWorldLightMan::~cWorldLightMan()
{
    if (m_pWPQuery != 0) {
        delete m_pWPQuery;
    }
    cWorldLightMan_purgeLightCache((this));
}
#endif
