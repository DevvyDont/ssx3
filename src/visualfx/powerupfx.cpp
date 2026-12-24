#include "common.h"
#include "vu0.h"
#include "animation/rideranimbase.h"
#include "bx/math3d.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/lensfx.h"
#include "visualfx/splashfx.h"
#include "ai/riderhandler.h"
#include "render/ps2graphicsman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "visualfx/attachedemitterfx.h"
#include "render/particle.h"
#include "camera/camera.h"
#include "worldpainter/worldpainterquery.h"
#include "ai/rideranim.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "render/graphicsman.h"

#ifdef SKIP_ASM
#include "visualfx/powerupfx_shared.h"
#endif



//100%
INCLUDE_ASM("visualfx/powerupfx", cPunchFX_cPunchFX);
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
INCLUDE_ASM("visualfx/powerupfx", _$_8cPunchFX);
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
INCLUDE_ASM("visualfx/powerupfx", cPunchFX_reset);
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
INCLUDE_ASM("visualfx/powerupfx", cPunchFX_update);
#ifdef SKIP_ASM
extern "C" int tEventFlags_isSet1(void*, int);
extern int D_004A3AFC;


// A bone matrix as cAttachedEmitterFX_update (below) reads it; cPunchFX_update uses t4Matrix.
struct sMat_1150 {
    t4Vector r[4];
};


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
    int layer0Anim = mRiderAnim->getCurrentAnimID(0);
    int layer1Anim = mRiderAnim->getCurrentAnimID(1);
    if (mRiderAnim->getCurrentAnimCategory(1) == kANCAT_Punch) {
        if (mRiderAnim->getCurrentAnimSequence(1)->Events.isSet1(1) == 0) {
            flag = tEventFlags_isSet1(&mRiderAnim->getCurrentAnimSequence(1)->Events, 0)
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
INCLUDE_ASM("visualfx/powerupfx", cPunchFX_render);
#ifdef SKIP_ASM
// t2Vector with a const float& constructor (ctor only), for the draw call's size and uv temporaries.
struct t2VectorRef : t2Vector {
    t2VectorRef(const float& ax, const float& ay)
    {
        x = ax;
        y = ay;
    }
};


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
 * Pushes a copy of the default draw state (sDrawState::s_defaultDrawState) with the effect texture (GrMan
 * _EffectTexMap[24]) and its blend settings, draws each sprite at mSpritePos[i] with its size and colour over the
 * whole texture (DrawSprite), then pops the state.
 */
void cPunchFX::render()
{
    if (mActive == 0)
        return;
    PushDrawState(GrMan);
    *GrMan->m_pCurrentDrawState = sDrawState::s_defaultDrawState;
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
