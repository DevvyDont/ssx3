#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "render/graphicsman.h"
#include "ai/rider.h"
#include "animation/rideranimbase.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "bx/appman.h"
#include "visualfx/transitionobj.h"
#include "visualfx/cutscenetransitionman.h"
#include "ai/riderhandler.h"
#include "render/ps2graphicsman.h"
#include "pc_hook.h"
#include "units.h"
#include "ai/rideranim.h"
#include "bx/cubicspline.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "object/flagnode.h"
#include "visualfx/ps2lensfx.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("visualfx/boardtrailfx", cBoardTrailFX_initialize);
#ifdef SKIP_ASM
extern "C" void MEM_fill(void* p, int c, int n);
extern "C" void cBoardTrailFX_reset(cBoardTrailFX* self);

// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");


struct sBTTrailVtx {
    float v[12];
    sBTTrailVtx() {}
};


/**
 * Constructs a board trail effect (retail label cBoardTrailFX_initialize).
 *
 * In a complete object the cRider virtual base (at +0xF0) is built first. Then it
 * clears 48 ids to -1, allocates the 324 trail vertices ("BoardTrailVertices", 6 strips of 54), zeroes them
 * and resets the trail.
 */
cBoardTrailFX::cBoardTrailFX()
{
    CurSliceCap = 0;
    short neg = -1;
    int i;
    for (i = 47; i >= 0; i--) {
        SliceCaps[i] = neg;
    }
    sBTTrailVtx** strips = ((sBTTrailVtx**)&BufVerts[0]);
    strips[0] = new ("BoardTrailVertices", 0, 0) sBTTrailVtx[324];
    for (i = 1; i < 6; i++) {
        strips[i] = ((sBTTrailVtx*)BufVerts[0]) + i * 54;
    }
    BufId = 0;
    MEM_fill(((sBTTrailVtx*)BufVerts[0]), 0, 15552);
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/boardtrailfx", _$_13cBoardTrailFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Destroys a board trail effect, freeing its trail vertex buffer (BufVerts[0]).
 */
cBoardTrailFX::~cBoardTrailFX()
{
    if (BufVerts[0] != 0) cMemMan_free(BufVerts[0]);
}

#endif

//100%
INCLUDE_ASM("visualfx/boardtrailfx", cBoardTrailFX_reset);
#ifdef SKIP_ASM
/**
 * Resets a board trail's state and the texture data of its six vertex strips.
 *
 * Clears the trail's counters, sets the first colour vector to t4vect_Origin and the other two to zero, sets both
 * scales to 1, and rewrites the first three floats of all 54 vertices in each strip: probably texture
 * coordinates, with u fixed per strip (0.25, 0.75, 0.0, 1.0, 0.375, 0.625), v alternating 0 and 1, and q = 1.
 */
void cBoardTrailFX::reset()
{
    State = 2;
    BufLen = 0;
    BufHead = 0;
    CurAlpha = 0.0f;
    CurDepth = 0.0f;
    CurHeight = 0.0f;
    LightSide = 0.0f;
    LastCen = t4vect_Origin;
    LastVel = t4vect_Zero;
    LastSide = t4vect_Zero;
    LeftRandWidth = 1.0f;
    RightRandWidth = 1.0f;
    DelaySampling = 0;
    for (int i = 0; i < 54; i++) {
        float vCoord = (float)(i & 1);
        ((float*)BufVerts[2])[i * 12] = cBoardTrail::m_OuterU;
        ((float*)BufVerts[0])[i * 12] = cBoardTrail::m_InnerU;
        ((float*)BufVerts[3])[i * 12] = cBoardTrail::m_BaseU;
        ((float*)BufVerts[4])[i * 12] = 1.0f - cBoardTrail::m_BaseU;
        ((float*)BufVerts[1])[i * 12] = 1.0f - cBoardTrail::m_InnerU;
        ((float*)BufVerts[5])[i * 12] = 1.0f - cBoardTrail::m_OuterU;
        ((float*)BufVerts[2])[i * 12 + 1] = ((float*)BufVerts[0])[i * 12 + 1] = ((float*)BufVerts[3])[i * 12 + 1] = ((float*)BufVerts[4])[i * 12 + 1] = ((float*)BufVerts[1])[i * 12 + 1] = ((float*)BufVerts[5])[i * 12 + 1] = vCoord;
        ((float*)BufVerts[2])[i * 12 + 2] = ((float*)BufVerts[0])[i * 12 + 2] = ((float*)BufVerts[3])[i * 12 + 2] = ((float*)BufVerts[4])[i * 12 + 2] = ((float*)BufVerts[1])[i * 12 + 2] = ((float*)BufVerts[5])[i * 12 + 2] = 1.0f;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/boardtrailfx", cBoardTrailFX_shouldSample);
#ifdef SKIP_ASM
// Same test as cBoardTrailFX_shouldPlow's boardTrailCanDraw.
static inline int boardTrailCanDraw_86F0(char* vvr)
{
    cRider* vr = (cRider*)vvr;
    cRider* r = (cRider*)vr;
    int ok = 0;
    if (r->mIsInNIS != 0 && r->mHiddenNIS == 0) ok = r->mNISShowBoardVisualFX != 0;
    return ok;
}

/**
 * Returns whether the board trail takes a new sample this frame, and if so remembers the rider's ground contact point.
 *
 * While the delay (+0xE0) is positive it counts it down and returns false. Otherwise the trail samples when its state
 * (+0x94) is eBTSLand, when the rider's mGroundContactPoint has moved at least 110 units from the last sample (+0xB0;
 * 30 units when mIsInNIS is set, unk_AD0 is clear and unk_AFC is set), or when @p dirDot is below 0.999. eBTSLand also
 * sets the delay to 2. On a sample it copies mGroundContactPoint to +0xB0. cBoardTrailFX_update calls it with the dot
 * product of the new and previous travel directions.
 *
 * @param dirDot  dot product of this frame's and the last direction (1 = no turn)
 * @return true when a new sample is taken, otherwise false
 */
bool cBoardTrailFX::shouldSample(float dirDot)
{
    if (DelaySampling > 0) {
        DelaySampling--;
        return false;
    }
    t4Vector dist = Vec4Sub(mGroundContactPoint, (*(&LastCen)));
    float maxLen = 110.0f;
    float len = Vec4Length(dist);
    if (boardTrailCanDraw_86F0(((char*)static_cast<cRider*>(this)))) {
        maxLen = 30.0f;
    }
    if (State == eBTSLand || maxLen <= len || dirDot < 0.999f) {
        if (State == eBTSLand) {
            DelaySampling = 2;
        }
        (*(&LastCen)) = mGroundContactPoint;
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("visualfx/boardtrailfx", cBoardTrailFX_shouldPlow);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

static inline int boardTrailCanDraw(cRider* r)
{
    int ok = 0;
    if (r->mIsInNIS != 0 && r->mHiddenNIS == 0) ok = r->mNISShowBoardVisualFX != 0;
    return ok;
}
/**
 * Returns whether the rider lays a board trail this frame and sets the trail's fade rate (CurDepth) from the surface.
 *
 * In MS_Wipeout (cRider_getMotionState) there is no trail when the handler's WipeoutMotionState is set. In the other
 * non-ground states it needs mIsInNIS set, mHiddenNIS clear and mNISShowBoardVisualFX and mOnGroundNIS set. When layer
 * 2's animation (cRiderAnimBase_getCurrentAnimID on mRiderAnim) is kAID_GetGoing and tEventFlags_isSet1 on its sequence
 * (+0xB0) is true for 0 but false for 1, there is no trail either.
 *
 * Then by mSurfaceType: loose snow sets cBoardTrail::m_LooseDepthScale (0); packed snow, water, slush and sand set
 * cBoardTrail::m_PackedDepthScale (5); powder and eST_Impassable (13) set cBoardTrail::m_PowderDepthScale (-20); deep
 * powder sets cBoardTrail::m_DeepPowderDepthScale (-40). Any other surface gives no trail. cBoardTrailFX_update closes
 * the trail when it returns false.
 *
 * @return true when a trail is laid, otherwise false
 */
bool cBoardTrailFX::shouldPlow()
{
    if ((static_cast<cRider*>(this))->getMotionState() == MS_Wipeout) {
        if (mRiderHandler->WipeoutMotionState != 0) {
            return false;
        }
    } else if ((static_cast<cRider*>(this))->getMotionState() != MS_Ground) {
        if (!boardTrailCanDraw(this)) return false;
        if (mOnGroundNIS == 0) return false;
    }
    if (mRiderAnim->getCurrentAnimID(2) == kAID_GetGoing) {
        if (mRiderAnim->getCurrentAnimSequence(2)->Events.isSet1(0)) {
            if (!mRiderAnim->getCurrentAnimSequence(2)->Events.isSet1(1)) {
                return false;
            }
        }
    }
    if (PC_HOOK_HANDLED(board_fx_off, static_cast<cRider*>(this))) // PC: Tricky's moving ground (pc/tracks)
        return false;
    switch (mSurfaceType) {
    case eST_Snow_Loose:
        CurDepth = cBoardTrail::m_LooseDepthScale;
        return true;
    case eST_Snow_Packed:
    case eST_Water_Surface:
    case eST_Slush_Surface:
    case eST_Sand_Surface:
        CurDepth = cBoardTrail::m_PackedDepthScale;
        return true;
    case eST_Snow_Powder:
    case eST_Impassable:
        CurDepth = cBoardTrail::m_PowderDepthScale;
        return true;
    case eST_Snow_DeepPowder:
        CurDepth = cBoardTrail::m_DeepPowderDepthScale;
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("visualfx/boardtrailfx", cBoardTrailFX_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Segments in the trail ring buffer (the prototype asserts BufHead < kTrailNumSeg).
enum { kTrailNumSeg = 54 };



// One trail vertex: texture coordinates, integer colour (0..255) and position.
struct sBTVtx_8938 {
    float u, v, q;
    int f0C;
    int r, g, b, a;
    t4Vector pos;
};

// The trail part of sBoardTrailFXView (the cRider virtual base follows at +0xF0).
struct sBTrail_8938 {
    cRider* rider;              // 0x00 the PS2 virtual-base pointer to the cRider; read it through RIDER_8938
    float w1;                   // 0x04
    float w2;                   // 0x08
    int flip;                   // 0x0C
    sBTVtx_8938* strip[6];      // 0x10
    int f28;                    // 0x28
    short ids[48];              // 0x2C
    int head;                   // 0x8C
    int count;                  // 0x90
    int state;                  // 0x94
    int f98;                    // 0x98
    float fade;                 // 0x9C
    float lift;                 // 0xA0
    int fA4;                    // 0xA4
    int padA8[2];               // 0xA8
    t4Vector colB0;           // 0xB0
    t4Vector lastDir;         // 0xC0
    t4Vector side;            // 0xD0
};

/**
 * The shared cRider of a board trail: the virtual base of the cBoardTrailFX that @p self views. The PS2 build reads
 * g++ 2.95's virtual-base pointer as the plain word at 0x00 where it is used, as retail does. Other compilers convert:
 * clang keeps the virtual-base offset in the vtable and has the vptr at 0x00.
 */
#if RETAIL_VTABLES
#define RIDER_8938(self) ((self)->rider)
#else
#define RIDER_8938(self) (&static_cast<cRider&>(*(cBoardTrailFX*)(self)))
#endif /* RETAIL_VTABLES */

// Rider colour (a, r, g, b) of the render-state table entry (0xF0 bytes each).
struct sBTCol_8938 {
    float a, r, g, b;
};
struct sBTRSRow_8938 {
    sBTCol_8938 col;
    char pad[0xF0 - 0x10];
};


// cRenderStateMan_m_state: the lens/surface table, 8 rows of 0xF0 bytes (config size 0x780); sBTRSRow_8938 views a row from its +0x28 field
extern char cRenderStateMan_m_state[];
extern int D_004A3AFC;
// Decides whether the trail starts a new segment this frame.
extern "C" bool cBoardTrailFX_shouldSample_8938(sBTrail_8938* self, float d) __asm__("cBoardTrailFX_shouldSample");

static inline float btClamp(float v, float lo, float hi)
{
    float r;
    if (v >= lo) {
        r = MinOf(v, hi);
    } else {
        r = lo;
    }
    return r;
}

static inline float btAtan2(float y, float x)
{
    if (x == 0.0f) {
        if (y == 0.0f)
            return y;
        if (y >= 0.0f)
            return 1.5707964f;
        return -1.5707964f;
    }
    float a = func_0031C228(y / x);
    if (x < 0.0f) {
        if (y > 0.0f)
            a += 3.1415927f;
        else
            a -= 3.1415927f;
    }
    return a;
}

// PORT: the seed is reinterpreted as a float in [1,2) through memory (type pun).
static inline float btRand()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

// A random value in [0, s).
static inline float btRandScale(const float& s)
{
    return s * btRand();
}

// Bone matrix of the rider's model (SkelMatricesScaled); bone is one of the rider's bone indices.
static inline t4Matrix* btBone(cRider* r, int bone)
{
    return &r->mAnimModel->SkelMatricesScaled[bone];
}

static inline t4Vector btBoneRow(cRider* r, int bone, int row)
{
    return btBone(r, bone)->row[row];
}

static inline t4Vector btBonePos(cRider* r, int bone)
{
    return btBone(r, bone)->row[3];
}

static inline int btCanDraw(cRider* r)
{
    int ok = 0;
    if (r->mIsInNIS != 0 && r->mHiddenNIS == 0) ok = r->mNISShowBoardVisualFX != 0;
    return ok;
}

static inline void btGrow(sBTrail_8938* self)
{
    if (self->count < kTrailNumSeg) self->count++;
}

/**
 * Adds this frame's segment to the board trail ring (6 strips of 54 vertices).
 *
 * When cBoardTrailFX_shouldPlow says no trail, the trail is closed (faded to alpha 0 or rewound). Otherwise it takes the
 * board's outermost edges across the travel direction (board bone, or bone positions off the ground),
 * projects them to the ground contact, builds the six strip points (random flare widths +0x04/+0x08, lift
 * +0xA0) coloured from the rider's surface, and advances the head when cBoardTrailFX_shouldSample (probably shouldSample)
 * agrees. A new trail starts with 3 segments.
 */
extern "C" void cBoardTrailFX_update(sBTrail_8938* self)
{
    int prev = (self->head + kTrailNumSeg - 1) % kTrailNumSeg;
    if (((cBoardTrailFX*)self)->shouldPlow() == 0) {
        if (self->state == cBoardTrailFX::eBTSInAir) return;
        if (self->state == cBoardTrailFX::eBTSLand) {
            self->head = (self->head + kTrailNumSeg - 3) % kTrailNumSeg;
            // Unused on this path; retail keeps the divisor load of its (removed) division check.
            prev = (self->head + kTrailNumSeg - 1) % kTrailNumSeg;
            int c = self->count - 3;
            if (c < 0) c = 0;
            self->count = c;
        } else {
            self->strip[2][prev].pos = self->strip[3][prev].pos = self->strip[0][prev].pos;
            self->strip[5][prev].pos = self->strip[4][prev].pos = self->strip[1][prev].pos;
            for (int i = 0; i < 6; i++) {
                self->strip[i][self->head].pos = self->strip[1][prev].pos;
                self->strip[i][self->head].pos.w = 1.0f;
                self->strip[i][self->head].a = self->strip[1][prev].a = 0;
                self->strip[i][self->head].r = self->strip[1][prev].r;
                self->strip[i][self->head].g = self->strip[1][prev].g;
                self->strip[i][self->head].b = self->strip[1][prev].b;
            }
        }
        self->state = cBoardTrailFX::eBTSInAir;
        return;
    }
    if (self->state == cBoardTrailFX::eBTSInAir) {
        self->head = (self->head + 3) % kTrailNumSeg;
        prev = (self->head + kTrailNumSeg - 1) % kTrailNumSeg;
    }
    self->lift = cBoardTrail::m_HeightScale - self->fade * cBoardTrail::m_Depth2HeightScale;
    t4Vector pts[4];
    const t4Vector& pos = btBoneRow(RIDER_8938(self), RIDER_8938(self)->mBoneBoardChild, 3);
    const t4Vector& side = btBoneRow(RIDER_8938(self), RIDER_8938(self)->mBoneBoardChild, 2);
    const t4Vector& fwd = btBoneRow(RIDER_8938(self), RIDER_8938(self)->mBoneBoardChild, 0);
    t4Vector halfLengthVec = Vec4Scale(fwd, 87.5f);
    t4Vector halfWidthVec = Vec4Scale(side, 17.5f);
    if (RIDER_8938(self)->getMotionState() == 0
        || (btCanDraw(RIDER_8938(self)) && RIDER_8938(self)->mOnGroundNIS != 0)) {
        t4Vector left = Vec4Sub(pos, halfLengthVec);
        float sideSign = 0.0f;
        t4Vector right = Vec4Add(pos, halfLengthVec);
        if (RIDER_8938(self)->PressMode != 0) {
            int k = RIDER_8938(self)->mRiderAnim->getCurrentAnimID(2);
            if (k >= 23 && k <= 0x1E) {
                sideSign = -1.0f;
                if (RIDER_8938(self)->IsRidingFakie != 0) sideSign = 1.0f;
            } else {
                sideSign = 1.0f;
                if (RIDER_8938(self)->IsRidingFakie != 0) sideSign = -1.0f;
            }
        }
        if (0.0f < sideSign) {
            Vec4AddInPlaceSplitNoReorder(left, Vec4Scale(fwd, MinOf(sideSign * 175.0f, 140.0f)));
        } else if (sideSign < 0.0f) {
            Vec4AddInPlaceSplitNoReorder(right, Vec4Scale(fwd, MaxOf(sideSign * 175.0f, -140.0f)));
        }
        pts[0] = Vec4Add(right, halfWidthVec);
        pts[2] = Vec4Add(left, halfWidthVec);
        pts[1] = Vec4Sub(right, halfWidthVec);
        pts[3] = Vec4Sub(left, halfWidthVec);
    } else {
        cRider* riderObj = RIDER_8938(self);
        pts[0] = btBonePos(riderObj, riderObj->LHandSkelIndex);
        pts[1] = btBonePos(riderObj, riderObj->RHandSkelIndex);
        if (riderObj->mUseRootPoseOverride != 0) {
            pts[2] = btBonePos(riderObj, riderObj->LeftLeg.FootSkelIndex);
            pts[3] = btBonePos(riderObj, riderObj->RightLeg.FootSkelIndex);
        } else {
            t4Vector left = Vec4Sub(pos, halfLengthVec);
            pts[2] = Vec4Add(left, halfWidthVec);
            pts[3] = Vec4Sub(left, halfWidthVec);
        }
    }
    float speed = Vec4Length(RIDER_8938(self)->mVelocity);
    t4Vector dir;
    if (speed < 0.01f) {
        dir = self->lastDir;
    } else {
        dir = Vec4Div(RIDER_8938(self)->mVelocity, speed);
    }
    dir = Vec4Normalize(Vec4Sub(dir, Vec4Scale(RIDER_8938(self)->mGroundNormal,
                                               Vec4Dot(dir, RIDER_8938(self)->mGroundNormal))));
    t4Vector across = Vec3Cross(dir, RIDER_8938(self)->mGroundNormal);
    if (Vec4Dot(across, self->side) < 0.0f) {
        across = Vec4Scale(across, -1.0f);
    }
    t4Vector contactToPt1 = Vec4Sub(pts[1], RIDER_8938(self)->mGroundContactPoint);
    t4Vector contactToPt0 = Vec4Sub(pts[0], RIDER_8938(self)->mGroundContactPoint);
    t4Vector contactToPt3 = Vec4Sub(pts[3], RIDER_8938(self)->mGroundContactPoint);
    t4Vector contactToPt2 = Vec4Sub(pts[2], RIDER_8938(self)->mGroundContactPoint);
    float sideDist1 = Vec4Dot(contactToPt1, across);
    float sideDist0 = Vec4Dot(contactToPt0, across);
    float sideDist3 = Vec4Dot(contactToPt3, across);
    float sideDist2 = Vec4Dot(contactToPt2, across);
    t4Vector top;
    t4Vector bot;
    if (sideDist0 < sideDist1 && sideDist3 < sideDist1 && sideDist2 < sideDist1) {
        top = Vec4Sub(pts[1], Vec4Scale(RIDER_8938(self)->mGroundNormal,
                                        Vec4Dot(RIDER_8938(self)->mGroundNormal, contactToPt1) -
                                            cBoardTrailFX::groundOffset));
    } else if (sideDist1 < sideDist0 && sideDist3 < sideDist0 && sideDist2 < sideDist0) {
        top = Vec4Sub(pts[0], Vec4Scale(RIDER_8938(self)->mGroundNormal,
                                        Vec4Dot(RIDER_8938(self)->mGroundNormal, contactToPt0) -
                                            cBoardTrailFX::groundOffset));
    } else if (sideDist1 < sideDist3 && sideDist0 < sideDist3 && sideDist2 < sideDist3) {
        top = Vec4Sub(pts[3], Vec4Scale(RIDER_8938(self)->mGroundNormal,
                                        Vec4Dot(RIDER_8938(self)->mGroundNormal, contactToPt3) -
                                            cBoardTrailFX::groundOffset));
    } else {
        top = Vec4Sub(pts[2], Vec4Scale(RIDER_8938(self)->mGroundNormal,
                                        Vec4Dot(RIDER_8938(self)->mGroundNormal, contactToPt2) -
                                            cBoardTrailFX::groundOffset));
    }
    if (sideDist1 < sideDist0 && sideDist1 < sideDist3 && sideDist1 < sideDist2) {
        bot = Vec4Sub(pts[1], Vec4Scale(RIDER_8938(self)->mGroundNormal,
                                        Vec4Dot(RIDER_8938(self)->mGroundNormal, contactToPt1) -
                                            cBoardTrailFX::groundOffset));
    } else if (sideDist0 < sideDist1 && sideDist0 < sideDist3 && sideDist0 < sideDist2) {
        bot = Vec4Sub(pts[0], Vec4Scale(RIDER_8938(self)->mGroundNormal,
                                        Vec4Dot(RIDER_8938(self)->mGroundNormal, contactToPt0) -
                                            cBoardTrailFX::groundOffset));
    } else if (sideDist3 < sideDist1 && sideDist3 < sideDist0 && sideDist3 < sideDist2) {
        bot = Vec4Sub(pts[3], Vec4Scale(RIDER_8938(self)->mGroundNormal,
                                        Vec4Dot(RIDER_8938(self)->mGroundNormal, contactToPt3) -
                                            cBoardTrailFX::groundOffset));
    } else {
        bot = Vec4Sub(pts[2], Vec4Scale(RIDER_8938(self)->mGroundNormal,
                                        Vec4Dot(RIDER_8938(self)->mGroundNormal, contactToPt2) -
                                            cBoardTrailFX::groundOffset));
    }
    t4Vector et = Vec4Sub(top, RIDER_8938(self)->mGroundContactPoint);
    t4Vector eb = Vec4Sub(bot, RIDER_8938(self)->mGroundContactPoint);
    float ft = Vec4Dot(et, dir);
    float fb = Vec4Dot(eb, dir);
    float st = Vec4Dot(et, across);
    float sb = Vec4Dot(eb, across);
    if (RIDER_8938(self)->getMotionState() == MS_Wipeout) {
        top = Vec4Add(Vec4Add(RIDER_8938(self)->mGroundContactPoint, Vec4Scale(across, st * 0.75f)),
                      Vec4Scale(RIDER_8938(self)->mGroundNormal, cBoardTrailFX::groundOffset));
        bot = Vec4Add(Vec4Add(RIDER_8938(self)->mGroundContactPoint, Vec4Scale(across, sb * 0.75f)),
                      Vec4Scale(RIDER_8938(self)->mGroundNormal, cBoardTrailFX::groundOffset));
    }
    self->strip[2][self->head].pos = top;
    self->strip[0][self->head].pos = top;
    self->strip[3][self->head].pos = top;
    self->strip[4][self->head].pos = bot;
    self->strip[1][self->head].pos = bot;
    self->strip[5][self->head].pos = bot;
    float ang = btAtan2(AbsF(ft), AbsF(st));
    float k;
    if (deg2rad(45.0f) < ang) {
        k = btClamp(2.0f - ang * 1.2732394f, 0.0f, 1.0f);
    } else {
        k = btClamp(ang * 1.2732394f, 0.0f, 1.0f);
    }
    if (speed * 0.0036000002f <= 1.0f) {
        k *= speed * 0.0036000002f;
    }
    t4Vector ground = Vec4Add(RIDER_8938(self)->mGroundContactPoint,
                              Vec4Scale(RIDER_8938(self)->mGroundNormal, cBoardTrailFX::groundOffset));
    t4Vector mid;
    if (ft < fb) {
        mid = Vec4Add(ground, Vec4Scale(dir, k * ft));
    } else {
        mid = Vec4Add(ground, Vec4Scale(dir, k * fb));
    }
    t4Vector topEdge = Vec4Add(mid, Vec4Scale(across, st));
    t4Vector botEdge = Vec4Add(mid, Vec4Scale(across, sb));
    t4Vector n = Vec4Normalize(Vec4Sub(botEdge, topEdge));
    t4Vector innerWidth = Vec4Scale(n, cBoardTrail::m_InnerWidthScale);
    t4Vector outerWidth = Vec4Scale(Vec4Scale(n, cBoardTrail::m_OuterWidthScale),
                                    AbsF(MinOf(RIDER_8938(self)->SnowOffset, 0.0f)) + 10.0f);
    t4Vector w = Vec4Scale(RIDER_8938(self)->mGroundNormal, self->lift);
    t4Vector h = Vec4Scale(RIDER_8938(self)->mGroundNormal, MinOf(RIDER_8938(self)->SnowOffset, 0.0f));
    self->strip[2][prev].pos = Vec4Add(Vec4Add(Vec4Sub(topEdge, outerWidth), h), h);
    self->strip[0][prev].pos = Vec4Add(Vec4Sub(topEdge, Vec4Scale(innerWidth, self->w1)), w);
    self->strip[3][prev].pos = Vec4Add(topEdge, h);
    self->strip[4][prev].pos = Vec4Add(botEdge, h);
    self->strip[1][prev].pos = Vec4Add(Vec4Add(botEdge, Vec4Scale(innerWidth, self->w2)), w);
    self->strip[5][prev].pos = Vec4Add(Vec4Add(Vec4Add(botEdge, outerWidth), h), h);
    cBeing& being = *RIDER_8938(self);
    sBTCol_8938 c = ((sBTRSRow_8938*)(cRenderStateMan_m_state + 0x28))[being.getAIIndex()].col;
    for (int i = 0; i < 6; i++) {
        self->strip[i][self->head].a = self->strip[i][prev].a = (int)btClamp(c.a * 255.0f, 0.0f, 255.0f);
        self->strip[i][self->head].r = self->strip[i][prev].r = (int)btClamp(c.r * 255.0f, 0.0f, 255.0f);
        self->strip[i][self->head].g = self->strip[i][prev].g = (int)btClamp(c.g * 255.0f, 0.0f, 255.0f);
        self->strip[i][self->head].b = self->strip[i][prev].b = (int)btClamp(c.b * 255.0f, 0.0f, 255.0f);
    }
    for (int i = 0; i < 6; i++) {
        self->strip[i][self->head].pos.w = 1.0f;
    }
    t4Vector stripStep0 = Vec4Sub(self->strip[0][self->head].pos, self->strip[0][prev].pos);
    t4Vector stripStep1 = Vec4Sub(self->strip[1][self->head].pos, self->strip[1][prev].pos);
    int back0 = Vec4Dot(stripStep0, dir) < 0.0f;
    int back1 = Vec4Dot(stripStep1, dir) < 0.0f;
    if (back0) {
        if (back1) {
            self->strip[0][self->head].pos = self->strip[2][self->head].pos = self->strip[3][self->head].pos =
                Vec4Add(self->strip[0][prev].pos, Vec4Scale(dir, cBoardTrailFX::minStepLength));
            self->strip[1][self->head].pos = self->strip[5][self->head].pos = self->strip[4][self->head].pos =
                Vec4Add(self->strip[1][prev].pos, Vec4Scale(dir, cBoardTrailFX::minStepLength));
        } else {
            self->strip[0][self->head].pos = self->strip[2][self->head].pos = self->strip[3][self->head].pos =
                self->strip[1][self->head].pos;
        }
    } else if (back1) {
        self->strip[1][self->head].pos = self->strip[5][self->head].pos = self->strip[4][self->head].pos =
            self->strip[0][self->head].pos;
    }
    if (self->state == 0) {
        int pp = (prev + kTrailNumSeg - 1) % kTrailNumSeg;
        for (int i = 0; i < 6; i++) {
            self->strip[i][pp].pos = self->strip[1][prev].pos;
            self->strip[i][pp].r = self->strip[1][prev].r;
            self->strip[i][pp].g = self->strip[1][prev].g;
            self->strip[i][pp].b = self->strip[1][prev].b;
            self->strip[i][pp].a = self->strip[i][prev].a = 0;
        }
        self->strip[2][prev].pos = self->strip[3][prev].pos = self->strip[0][prev].pos;
        self->strip[5][prev].pos = self->strip[4][prev].pos = self->strip[1][prev].pos;
        btGrow(self);
        btGrow(self);
        btGrow(self);
        self->state = cBoardTrailFX::eBTSLand;
    }
    if (cBoardTrailFX_shouldSample_8938(self, Vec4Dot(dir, self->lastDir))) {
        int h = self->head;
        self->side = across;
        self->w1 = btRandScale(cBoardTrail::m_InnerPositionJitter) + 1.0f;
        self->w2 = btRandScale(cBoardTrail::m_InnerPositionJitter) + 1.0f;
        self->head = (h + 1) % kTrailNumSeg;
        btGrow(self);
        for (int i = 0; i < 6; i++) {
            self->strip[i][self->head].pos = self->strip[i][h].pos;
            self->strip[i][self->head].a = self->strip[i][h].a;
            self->strip[i][self->head].r = self->strip[i][h].r;
            self->strip[i][self->head].g = self->strip[i][h].g;
            self->strip[i][self->head].b = self->strip[i][h].b;
        }
        self->state = cBoardTrailFX::eBTSNormal;
    }
    self->lastDir = dir;
    self->flip = 1 - self->flip;
}
#endif

//100%
INCLUDE_ASM("visualfx/boardtrailfx", cBoardTrailFX_render);
#ifdef SKIP_ASM
// cGraphicsMan's draw-state stack, inline (cGraphicsMan::PushDrawState / PopDrawState are the out-of-line copies):
// push copies the current draw state into the next entry and makes it current, pop steps back one entry.
static inline void pushDrawState_A480(cPS2GraphicsMan* graphicsMan)
{
    graphicsMan->m_pCurrentDrawState[1] = graphicsMan->m_pCurrentDrawState[0];
    graphicsMan->m_pCurrentDrawState++;
}

static inline void popDrawState_A480(cPS2GraphicsMan* graphicsMan)
{
    graphicsMan->m_pCurrentDrawState--;
}

/**
 * Board trail render stub: pushes and pops a draw state but draws nothing.
 *
 * Returns early when cRenderToggles::m_DisableBoardTrail is set, when cRenderToggles::m_DisableAIBoardTrail is set and
 * the rider part's virtual slot 9 is true, or with fewer than 2 segments (BufLen).
 */
void cBoardTrailFX::render()
{
    if (cRenderToggles::m_DisableBoardTrail != 0) {
        return;
    }
    if (cRenderToggles::m_DisableAIBoardTrail != 0) {
        if (isComputer()) {
            return;
        }
    }
    if (BufLen < 2) {
        return;
    }
    pushDrawState_A480(GrMan);
    popDrawState_A480(GrMan);
}
#endif

//100%
INCLUDE_ASM("visualfx/boardtrailfx", renderBoardTrails);
#ifdef SKIP_ASM
/**
 * Draws the board trails of several riders in one batch through the graphics manager.
 *
 * Pushes a render state, then for each trail (a cBoardTrailFX, cRiderHandler + 0x520) with at least 2 samples (+0x90)
 * builds a 0x14-byte strip record: the vertex ring (+0x10), the start index in the 54-entry ring derived from the head
 * (+0x8C), the length (samples - 2, at most 48), 0 and 1 / cBoardTrail::m_NumFadeSegments (1/16). At most 16 strips
 * are kept. Passes them to GrMan's virtual slot 89 (strips, count) and pops the state. cAI_render calls it with every
 * rider's trail.
 *
 * @param trails  array of trail pointers
 * @param n  number of entries in @p trails
 */
extern "C" void renderBoardTrails(char** trails, int n)
{
    BoardTrailInfoT strips[16];
    int count = 0;
    pushDrawState_A480(GrMan);
    if (n > 0) {
    do {
        cBoardTrailFX* trail = (cBoardTrailFX*)(*trails);
        int len = trail->BufLen;
        if (len < 2) continue;
        int k = len - 57;
        int start = trail->BufHead - k;
        int cnt = len - 2;
        int over = len - 50;
        if (over > 0) {
            cnt -= over;
            start += over;
        }
        if (cnt < 2) continue;
        int st = start % 54;
        float sc = 1.0f / (float)cBoardTrail::m_NumFadeSegments;
        if (count < 16) {
            (*(char**)&strips[count].verts) = (char*)&trail->BufVerts[0];
            strips[count].startIndex = st;
            strips[count].stripLength = cnt;
            (*(int*)&strips[count].alphaMultiplier) = 0;
            strips[count].alphaDelta = sc;
            count++;
        }
    } while (trails++, --n > 0);
    }
    {
        cPS2GraphicsMan* ctx = GrMan;
        ctx->RenderMultipleBoardTrails((BoardTrailInfoT*)strips, count);
    }
    popDrawState_A480(GrMan);
}
#endif
