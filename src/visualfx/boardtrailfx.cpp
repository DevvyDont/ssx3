#include "common.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "animation/rideranimbase.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "mem/memfill.h"
#include "eefpu.h"
#include "minmax.h"
#include "pc_hook.h"
#include "render/2drender.h"
#include "render/ps2graphicsman.h"
#include "units.h"
#include "util/surfprop.h"
#include "visualfx/fxrand.h"
#include "visualfx/renderstateman.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("visualfx/boardtrailfx", cBoardTrailFX_initialize);
#ifdef SKIP_ASM
// EA's names; units.
static const float kTrailSampleDist = 110.0f;
static const float kNISTrailSampleDist = 30.0f;

cBoardTrailFX::cBoardTrailFX()
{
    CurSliceCap = 0;
    short noCap = -1;
    int i;
    for (i = 47; i >= 0; i--) {
        SliceCaps[i] = noCap;
    }
    BufVerts[0] = new ("BoardTrailVertices", 0, 0) tBxVertex[kNumStrips * kTrailNumSeg];
    for (i = 1; i < kNumStrips; i++) {
        BufVerts[i] = BufVerts[0] + i * kTrailNumSeg;
    }
    BufId = 0;
    MEM_fill(BufVerts[0], 0, kNumStrips * kTrailNumSeg * sizeof(tBxVertex));
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/boardtrailfx", _$_13cBoardTrailFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
cBoardTrailFX::~cBoardTrailFX()
{
    if (BufVerts[0] != 0) cMemMan_free(BufVerts[0]);
}
#endif

//100%
INCLUDE_ASM("visualfx/boardtrailfx", reset__13cBoardTrailFX);
#ifdef SKIP_ASM
void cBoardTrailFX::reset()
{
    State = eBTSNormal;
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
    // The texture runs across the track, and to and fro along it.
    for (int i = 0; i < kTrailNumSeg; i++) {
        float v = (float)(i & 1);
        BufVerts[kOuterLeft][i].u = cBoardTrail::OuterU();
        BufVerts[kInnerLeft][i].u = cBoardTrail::InnerU();
        BufVerts[kBaseLeft][i].u = cBoardTrail::BaseU();
        BufVerts[kBaseRight][i].u = 1.0f - cBoardTrail::BaseU();
        BufVerts[kInnerRight][i].u = 1.0f - cBoardTrail::InnerU();
        BufVerts[kOuterRight][i].u = 1.0f - cBoardTrail::OuterU();
        BufVerts[kOuterLeft][i].v = BufVerts[kInnerLeft][i].v = BufVerts[kBaseLeft][i].v = BufVerts[kBaseRight][i].v =
            BufVerts[kInnerRight][i].v = BufVerts[kOuterRight][i].v = v;
        BufVerts[kOuterLeft][i].one = BufVerts[kInnerLeft][i].one = BufVerts[kBaseLeft][i].one =
            BufVerts[kBaseRight][i].one = BufVerts[kInnerRight][i].one = BufVerts[kOuterRight][i].one = 1.0f;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/boardtrailfx", shouldSample__13cBoardTrailFXf);
#ifdef SKIP_ASM
// Whether the trail gets a new point here: after some way, after a turn, and at once after a landing. @p dirDot: the
// dot product of the way the rider goes and the way at the last point.
bool cBoardTrailFX::shouldSample(float dirDot)
{
    if (DelaySampling > 0) {
        DelaySampling--;
        return false;
    }
    t4Vector step = mGroundContactPoint - LastCen;
    float maxDist = kTrailSampleDist;
    float dist = Vec4Length(step);
    if (DoForceBoardVisualFXForNIS()) {
        maxDist = kNISTrailSampleDist;
    }
    if (State == eBTSLand || maxDist <= dist || dirDot < 0.999f) {
        if (State == eBTSLand) {
            DelaySampling = 2;
        }
        LastCen = mGroundContactPoint;
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("visualfx/boardtrailfx", shouldPlow__13cBoardTrailFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Whether the rider leaves a trail here, which the snow decides; also sets how deep it is.
bool cBoardTrailFX::shouldPlow()
{
    if (getMotionState() == MS_Wipeout) {
        if (mRiderHandler->WipeoutMotionState != 0) {
            return false;
        }
    } else if (getMotionState() != MS_Ground) {
        if (!DoForceBoardVisualFXForNIS()) return false;
        if (!IsOnGroundInNIS()) return false;
    }
    if (mRiderAnim->getCurrentAnimID(2) == kAID_GetGoing) {
        // pushing off with a foot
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
INCLUDE_ASM("visualfx/boardtrailfx", update__13cBoardTrailFX);
#ifdef SKIP_ASM
static inline void addSegment(cBoardTrailFX* trail)
{
    if (trail->BufLen < cBoardTrailFX::kTrailNumSeg) trail->BufLen++;
}

// A corner of the board, moved straight down to the snow. @p fromContact: the corner from the contact point.
static inline t4Vector dropToGround(cBoardTrailFX* trail, const t4vect& corner, const t4Vector& fromContact)
{
    return corner - trail->mGroundNormal * (Vec4Dot(trail->mGroundNormal, fromContact) - cBoardTrailFX::groundOffset);
}

// From peak3project's fork (github.com/peak3project/ssx3).
// Draws the last segment on to where the board is now, as wide as the board is across the way it goes, and begins a new
// one when shouldSample says so. The last point of a trail and the first are clear, so that it fades out and in.
void cBoardTrailFX::update()
{
    int prev = (BufHead + kTrailNumSeg - 1) % kTrailNumSeg;
    if (!shouldPlow()) {
        if (State == eBTSInAir) return;
        if (State == eBTSLand) {
            // It has not moved since it began: take it back.
            BufHead = (BufHead + kTrailNumSeg - 3) % kTrailNumSeg;
            prev = (BufHead + kTrailNumSeg - 1) % kTrailNumSeg;
            int length = BufLen - 3;
            if (length < 0) length = 0;
            BufLen = length;
        } else {
            BufVerts[kOuterLeft][prev].p = BufVerts[kBaseLeft][prev].p = BufVerts[kInnerLeft][prev].p;
            BufVerts[kOuterRight][prev].p = BufVerts[kBaseRight][prev].p = BufVerts[kInnerRight][prev].p;
            for (int i = 0; i < kNumStrips; i++) {
                BufVerts[i][BufHead].p = BufVerts[kInnerRight][prev].p;
                BufVerts[i][BufHead].p.w = 1.0f;
                BufVerts[i][BufHead].a = BufVerts[kInnerRight][prev].a = 0;
                BufVerts[i][BufHead].r = BufVerts[kInnerRight][prev].r;
                BufVerts[i][BufHead].g = BufVerts[kInnerRight][prev].g;
                BufVerts[i][BufHead].b = BufVerts[kInnerRight][prev].b;
            }
        }
        State = eBTSInAir;
        return;
    }
    if (State == eBTSInAir) {
        BufHead = (BufHead + 3) % kTrailNumSeg;
        prev = (BufHead + kTrailNumSeg - 1) % kTrailNumSeg;
    }
    CurHeight = cBoardTrail::m_HeightScale - CurDepth * cBoardTrail::m_Depth2HeightScale;

    // The board's corners. In a press the end that is up reaches further.
    t4vect corners[4];
    const t4Vector& board = mAnimModel->getScaledBone(mBoneBoardChild).getOffset();
    const t4Vector& boardSide = mAnimModel->getScaledBone(mBoneBoardChild).getZAxis();
    const t4Vector& boardForward = mAnimModel->getScaledBone(mBoneBoardChild).getXAxis();
    t4Vector halfLength = boardForward * 87.5f;
    t4Vector halfWidth = boardSide * 17.5f;
    if (getMotionState() == MS_Ground || (DoForceBoardVisualFXForNIS() && IsOnGroundInNIS())) {
        t4Vector tail = board - halfLength;
        float press = 0.0f;
        t4Vector nose = board + halfLength;
        if (PressMode != 0) {
            int anim = mRiderAnim->getCurrentAnimID(2);
            if (anim >= kAID_NoseChangeFakie && anim <= kAID_NosePivotR) {
                press = -1.0f;
                if (IsRidingFakie) press = 1.0f;
            } else {
                press = 1.0f;
                if (IsRidingFakie) press = -1.0f;
            }
        }
        if (0.0f < press) {
            tail += boardForward * MinOf(press * 175.0f, 140.0f);
        } else if (press < 0.0f) {
            nose += boardForward * MaxOf(press * 175.0f, -140.0f);
        }
        corners[0] = nose + halfWidth;
        corners[2] = tail + halfWidth;
        corners[1] = nose - halfWidth;
        corners[3] = tail - halfWidth;
    } else {
        // Off the ground with a trail is a fall: what drags is the hands, and the feet or the board.
        corners[0] = mAnimModel->getScaledBone(LHandSkelIndex).getOffset();
        corners[1] = mAnimModel->getScaledBone(RHandSkelIndex).getOffset();
        if (mUseRootPoseOverride) {
            corners[2] = mAnimModel->getScaledBone(LeftLeg.FootSkelIndex).getOffset();
            corners[3] = mAnimModel->getScaledBone(RightLeg.FootSkelIndex).getOffset();
        } else {
            t4Vector tail = board - halfLength;
            corners[2] = tail + halfWidth;
            corners[3] = tail - halfWidth;
        }
    }

    // The way it goes along the ground, and across it, on the same side as last time.
    float speed = Vec4Length(mVelocity);
    t4Vector dir;
    if (speed < 0.01f) {
        dir = LastVel;
    } else {
        dir = mVelocity / speed;
    }
    dir = Vec4Normalize(dir - mGroundNormal * Vec4Dot(dir, mGroundNormal));
    t4Vector side = Vec3Cross(dir, mGroundNormal);
    if (Vec4Dot(side, LastSide) < 0.0f) {
        side = side * -1.0f;
    }

    // The outermost corners to each side, on the snow.
    t4Vector offset1 = corners[1] - mGroundContactPoint;
    t4Vector offset0 = corners[0] - mGroundContactPoint;
    t4Vector offset3 = corners[3] - mGroundContactPoint;
    t4Vector offset2 = corners[2] - mGroundContactPoint;
    float dist1 = Vec4Dot(offset1, side);
    float dist0 = Vec4Dot(offset0, side);
    float dist3 = Vec4Dot(offset3, side);
    float dist2 = Vec4Dot(offset2, side);
    t4Vector left;
    t4Vector right;
    if (dist0 < dist1 && dist3 < dist1 && dist2 < dist1) {
        left = dropToGround(this, corners[1], offset1);
    } else if (dist1 < dist0 && dist3 < dist0 && dist2 < dist0) {
        left = dropToGround(this, corners[0], offset0);
    } else if (dist1 < dist3 && dist0 < dist3 && dist2 < dist3) {
        left = dropToGround(this, corners[3], offset3);
    } else {
        left = dropToGround(this, corners[2], offset2);
    }
    if (dist1 < dist0 && dist1 < dist3 && dist1 < dist2) {
        right = dropToGround(this, corners[1], offset1);
    } else if (dist0 < dist1 && dist0 < dist3 && dist0 < dist2) {
        right = dropToGround(this, corners[0], offset0);
    } else if (dist3 < dist1 && dist3 < dist0 && dist3 < dist2) {
        right = dropToGround(this, corners[3], offset3);
    } else {
        right = dropToGround(this, corners[2], offset2);
    }
    t4Vector leftOffset = left - mGroundContactPoint;
    t4Vector rightOffset = right - mGroundContactPoint;
    float leftAhead = Vec4Dot(leftOffset, dir);
    float rightAhead = Vec4Dot(rightOffset, dir);
    float leftDist = Vec4Dot(leftOffset, side);
    float rightDist = Vec4Dot(rightOffset, side);
    if (getMotionState() == MS_Wipeout) {
        left = mGroundContactPoint + side * (leftDist * 0.75f) + mGroundNormal * groundOffset;
        right = mGroundContactPoint + side * (rightDist * 0.75f) + mGroundNormal * groundOffset;
    }
    BufVerts[kOuterLeft][BufHead].p = left;
    BufVerts[kInnerLeft][BufHead].p = left;
    BufVerts[kBaseLeft][BufHead].p = left;
    BufVerts[kBaseRight][BufHead].p = right;
    BufVerts[kInnerRight][BufHead].p = right;
    BufVerts[kOuterRight][BufHead].p = right;

    // The point before: square across the way it goes. The faster, and the nearer the board is to 45 degrees, the
    // further back.
    float angle = ATan2F(AbsF(leftAhead), AbsF(leftDist));
    float back;
    if (deg2rad(45.0f) < angle) {
        back = bracket(0.0f, 2.0f - angle * 1.2732394f, 1.0f);
    } else {
        back = bracket(0.0f, angle * 1.2732394f, 1.0f);
    }
    if (speed * 0.0036000002f <= 1.0f) {
        back *= speed * 0.0036000002f;
    }
    t4Vector contact = mGroundContactPoint + mGroundNormal * groundOffset;
    t4Vector center;
    if (leftAhead < rightAhead) {
        center = contact + dir * (back * leftAhead);
    } else {
        center = contact + dir * (back * rightAhead);
    }
    t4Vector leftEdge = center + side * leftDist;
    t4Vector rightEdge = center + side * rightDist;
    t4Vector across = Vec4Normalize(rightEdge - leftEdge);
    t4Vector innerWidth = across * cBoardTrail::m_InnerWidthScale;
    t4Vector outerWidth = across * cBoardTrail::m_OuterWidthScale * (AbsF(MinOf(SnowOffset, 0.0f)) + 10.0f);
    t4Vector height = mGroundNormal * CurHeight;
    t4Vector depth = mGroundNormal * MinOf(SnowOffset, 0.0f);
    BufVerts[kOuterLeft][prev].p = leftEdge - outerWidth + depth + depth;
    BufVerts[kInnerLeft][prev].p = leftEdge - innerWidth * LeftRandWidth + height;
    BufVerts[kBaseLeft][prev].p = leftEdge + depth;
    BufVerts[kBaseRight][prev].p = rightEdge + depth;
    BufVerts[kInnerRight][prev].p = rightEdge + innerWidth * RightRandWidth + height;
    BufVerts[kOuterRight][prev].p = rightEdge + outerWidth + depth + depth;
    tARGB colour = cRenderStateMan::m_state[getAIIndex()].m_colour;
    for (int i = 0; i < kNumStrips; i++) {
        BufVerts[i][BufHead].a = BufVerts[i][prev].a = (int)bracket(0.0f, colour.A * 255.0f, 255.0f);
        BufVerts[i][BufHead].r = BufVerts[i][prev].r = (int)bracket(0.0f, colour.R * 255.0f, 255.0f);
        BufVerts[i][BufHead].g = BufVerts[i][prev].g = (int)bracket(0.0f, colour.G * 255.0f, 255.0f);
        BufVerts[i][BufHead].b = BufVerts[i][prev].b = (int)bracket(0.0f, colour.B * 255.0f, 255.0f);
    }
    for (int i = 0; i < kNumStrips; i++) {
        BufVerts[i][BufHead].p.w = 1.0f;
    }

    // An edge that would go back stays with the other one.
    t4Vector leftStep = BufVerts[kInnerLeft][BufHead].p - BufVerts[kInnerLeft][prev].p;
    t4Vector rightStep = BufVerts[kInnerRight][BufHead].p - BufVerts[kInnerRight][prev].p;
    int leftGoesBack = Vec4Dot(leftStep, dir) < 0.0f;
    int rightGoesBack = Vec4Dot(rightStep, dir) < 0.0f;
    if (leftGoesBack) {
        if (rightGoesBack) {
            BufVerts[kInnerLeft][BufHead].p = BufVerts[kOuterLeft][BufHead].p = BufVerts[kBaseLeft][BufHead].p =
                BufVerts[kInnerLeft][prev].p + dir * minStepLength;
            BufVerts[kInnerRight][BufHead].p = BufVerts[kOuterRight][BufHead].p = BufVerts[kBaseRight][BufHead].p =
                BufVerts[kInnerRight][prev].p + dir * minStepLength;
        } else {
            BufVerts[kInnerLeft][BufHead].p = BufVerts[kOuterLeft][BufHead].p = BufVerts[kBaseLeft][BufHead].p =
                BufVerts[kInnerRight][BufHead].p;
        }
    } else if (rightGoesBack) {
        BufVerts[kInnerRight][BufHead].p = BufVerts[kOuterRight][BufHead].p = BufVerts[kBaseRight][BufHead].p =
            BufVerts[kInnerLeft][BufHead].p;
    }
    if (State == eBTSInAir) {
        int first = (prev + kTrailNumSeg - 1) % kTrailNumSeg;
        for (int i = 0; i < kNumStrips; i++) {
            BufVerts[i][first].p = BufVerts[kInnerRight][prev].p;
            BufVerts[i][first].r = BufVerts[kInnerRight][prev].r;
            BufVerts[i][first].g = BufVerts[kInnerRight][prev].g;
            BufVerts[i][first].b = BufVerts[kInnerRight][prev].b;
            BufVerts[i][first].a = BufVerts[i][prev].a = 0;
        }
        BufVerts[kOuterLeft][prev].p = BufVerts[kBaseLeft][prev].p = BufVerts[kInnerLeft][prev].p;
        BufVerts[kOuterRight][prev].p = BufVerts[kBaseRight][prev].p = BufVerts[kInnerRight][prev].p;
        addSegment(this);
        addSegment(this);
        addSegment(this);
        State = eBTSLand;
    }
    if (shouldSample(Vec4Dot(dir, LastVel))) {
        int last = BufHead;
        LastSide = side;
        LeftRandWidth = cBoardTrail::InnerPositionJitter() * FXRand() + 1.0f;
        RightRandWidth = cBoardTrail::InnerPositionJitter() * FXRand() + 1.0f;
        BufHead = (last + 1) % kTrailNumSeg;
        addSegment(this);
        for (int i = 0; i < kNumStrips; i++) {
            BufVerts[i][BufHead].p = BufVerts[i][last].p;
            BufVerts[i][BufHead].a = BufVerts[i][last].a;
            BufVerts[i][BufHead].r = BufVerts[i][last].r;
            BufVerts[i][BufHead].g = BufVerts[i][last].g;
            BufVerts[i][BufHead].b = BufVerts[i][last].b;
        }
        State = eBTSNormal;
    }
    LastVel = dir;
    BufId = 1 - BufId;
}
#endif

//100%
INCLUDE_ASM("visualfx/boardtrailfx", render__13cBoardTrailFX);
#ifdef SKIP_ASM
// Draws nothing: renderBoardTrails draws the trails.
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
    GrMan->PushDrawState();
    GrMan->PopDrawState();
}
#endif

//100%
INCLUDE_ASM("visualfx/boardtrailfx", renderBoardTrails);
#ifdef SKIP_ASM
extern "C" void renderBoardTrails(cBoardTrailFX** trails, int numTrails)
{
    enum { kMaxTrails = 16, kMaxLength = 48 };
    BoardTrailInfoT infos[kMaxTrails];
    int numInfos = 0;
    GrMan->PushDrawState();
    for (; numTrails > 0; trails++, numTrails--) {
        cBoardTrailFX* trail = *trails;
        int length = trail->BufLen;
        if (length < 2) continue;
        int back = length - (cBoardTrailFX::kTrailNumSeg + 3);
        int start = trail->BufHead - back;
        int stripLength = length - 2;
        int over = length - (kMaxLength + 2);
        if (over > 0) {
            stripLength -= over;
            start += over;
        }
        if (stripLength < 2) continue;
        int startIndex = start % cBoardTrailFX::kTrailNumSeg;
        float alphaDelta = 1.0f / (float)cBoardTrail::m_NumFadeSegments;
        if (numInfos < kMaxTrails) {
            infos[numInfos].verts = trail->BufVerts;
            infos[numInfos].startIndex = startIndex;
            infos[numInfos].stripLength = stripLength;
            infos[numInfos].alphaMultiplier = 0.0f;
            infos[numInfos].alphaDelta = alphaDelta;
            numInfos++;
        }
    }
    GrMan->RenderMultipleBoardTrails(infos, numInfos);
    GrMan->PopDrawState();
}
#endif
