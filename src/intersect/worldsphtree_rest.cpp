#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "object/being.h"
#include "object/debouncenode.h"
#include "object/movenode.h"
#include "object/instancenode.h"
#include "world/worldrecords.h"
#include "world/instancerecord.h"
#include "ai/rider.h"
#include "bx/appman.h"
#include "intersect/worldline.h"
#include "object/animteeternode.h"
#include "object/boostnode.h"
#include "object/animobject.h"
#include "intersect/worldsphtree.h"
#include "intersect/worldsphere.h"
#include "object/rollermodifier.h"
#include "object/boostmodifier.h"
#include "replay/bxreplayframe.h"
#include "units.h"
#include "object/animframe.h"
#include "object/flexrailnode.h"
#include "bx/bxutil.h"
#include "util/objectinterface.h"
#include "bx/math3d.h"

#ifdef SKIP_ASM
struct t4Vector;
extern t4Vector t4vect_Zero[];
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cBoostNode_cBoostNode1);
#ifdef SKIP_ASM
// A t4Vector with EA's constructors (ours has none); the VU0 helpers below build and return it by value.
struct t4VectorXYZW : t4Vector {
    t4VectorXYZW() {}
    t4VectorXYZW(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};

extern t4Vector t4vect_YAxis[];

// PORT: PS2-only VU0 inline asm (v / |v|).
static inline t4VectorXYZW vu0Normalize_341388(const t4Vector& v)
{
#if EE_INLINE_ASM
    t4VectorXYZW r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vrsqrt    Q, $vf0w, $vf4x\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf3, Q\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(v)
        : "memory");
    return r;
#else
    t4VectorXYZW r;
    float inv = 1.0f / __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (v * s).
static inline t4VectorXYZW vu0Scale_341388(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4VectorXYZW r;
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
    t4VectorXYZW r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (matrix * vector).
static inline t4VectorXYZW vu0Xform_341388(const t4Vector& v, const char* m)
{
#if EE_INLINE_ASM
    t4VectorXYZW r;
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
    return r;
#else
    t4VectorXYZW r;
    r.x = ((t4Matrix*)m)->row[0].x * v.x + ((t4Matrix*)m)->row[1].x * v.y + ((t4Matrix*)m)->row[2].x * v.z
        + ((t4Matrix*)m)->row[3].x * v.w;
    r.y = ((t4Matrix*)m)->row[0].y * v.x + ((t4Matrix*)m)->row[1].y * v.y + ((t4Matrix*)m)->row[2].y * v.z
        + ((t4Matrix*)m)->row[3].y * v.w;
    r.z = ((t4Matrix*)m)->row[0].z * v.x + ((t4Matrix*)m)->row[1].z * v.y + ((t4Matrix*)m)->row[2].z * v.z
        + ((t4Matrix*)m)->row[3].z * v.w;
    r.w = ((t4Matrix*)m)->row[0].w * v.x + ((t4Matrix*)m)->row[1].w * v.y + ((t4Matrix*)m)->row[2].w * v.z
        + ((t4Matrix*)m)->row[3].w * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Constructs a boost node from its script data (the record counterpart of the replay constructor
 * cBoostNode_cBoostNode).
 *
 * Runs the base constructor cInstanceNode_cInstanceNode1(self, @p bucket, @p nodeType, @p instance) and stores
 * cBoostNode_vtbl as the vptr. From @p def (On Tour tMakeBoostData) it takes the Type (read as a short); the duration
 * BoostTime times the frame rate (cAppMan_TheAppMan->TimerHz) into BoostTime as a frame count; the direction
 * BoostX/Y/Z normalised into Boost, or when it is zero the Y axis (t4vect_YAxis) for type 2 and the zero vector
 * otherwise; MaxSpeed times 27.7778 (km/h to cm/s) into MaxSpeed; and Drag. The timer (Time) starts at the duration
 * for a non-zero type, else 0. For type 2 the direction is negated and transformed by the instance's matrix
 * (Instance->m_fmTransform) and the speed is negated.
 *
 * MakeBoostFunc (a world-script maker) allocates it as 0x50 bytes tagged "Boost" and passes bucket 1, type 8.
 *
 * @param bucket  the bucket list the node joins
 * @param nodeType  the object-node type (8)
 * @param instance  the instance record
 * @param def  the script's boost data (On Tour tMakeBoostData)
 */
cBoostNode::cBoostNode(int bucket, tObjNodeType nodeType, tInstanceRecord* instance, tMakeBoostData* def)
    : cInstanceNode(bucket, nodeType, instance)
{
    int type = (short)def->Type;
    Type = type;
    BoostTime = (int)(def->BoostTime * (float)cAppMan_TheAppMan->TimerHz);
    if (def->BoostX == 0.0f && def->BoostY == 0.0f && def->BoostZ == 0.0f) {
        if (type == kBoostType_Local) {
            Boost = *t4vect_YAxis;
        } else {
            Boost = *t4vect_Zero;
        }
    } else {
        Boost = vu0Normalize_341388(t4VectorXYZW(def->BoostX, def->BoostY, def->BoostZ, 0.0f));
    }
    MaxSpeed = kph2cps(def->MaxSpeed);
    Drag = def->Drag;
    Time = Type ? BoostTime : 0;
    if (Type == kBoostType_Local) {
        char* instMatrix = (char*)&Instance->m_fmTransform;
        Boost = vu0Xform_341388(vu0Scale_341388(Boost, -1.0f), instMatrix);
        MaxSpeed = -MaxSpeed;
    }
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cBoostNode_cBoostNode);
#ifdef SKIP_ASM
/**
 * Constructs a boost node from a replay frame (the replay counterpart of the record constructor
 * cBoostNode_cBoostNode1).
 *
 * Runs the cInstanceNode replay constructor, stores cBoostNode's vtable at +0xC, then reads the node's
 * 0x30-byte boost state (direction, speed, factor, duration, timer, type: +0x20 to +0x4F) from @p stream
 * through its read virtual (slot 2).
 *
 * @param bucket  bucket list the node joins, passed to cInstanceNode_cInstanceNode()
 * @param stream  the replay frame to read from (On Tour cBxReplayFrame* data)
 */
cBoostNode::cBoostNode(int bucket, cBxReplayFrame* stream) : cInstanceNode(bucket, stream)
{
    stream->read((char*)&Boost, 0x30);
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", _$_10cBoostNode);
#ifdef SKIP_ASM
/**
 * Destroys the boost-zone node; it owns nothing of its own, so its cInstanceNode part does the work and frees it when
 * asked.
 */
cBoostNode::~cBoostNode()
{
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cBoostNode_update);
#ifdef SKIP_ASM
extern "C" int cObjectInterface_getNumBeings();


/**
 * Applies the boost node to every being touching it, and expires a timed (kBoostType_Timed) node once nothing keeps it
 * alive.
 *
 * Counts the timer (Time) down. For kBoostType_Timed, or once the timer is out, each being touching the node (being
 * slot 3 with the node's Instance; type 2 skips computer riders, slot 9) is slowed (slot 48: velocity times
 * (1 + factor)) when the factor (Drag) is negative, else pushed along the boost direction (slot 47). A type
 * 1 node that no being touches and whose timer is out expires (slot 34, runscript 1); slots 49/50 (empty)
 * bracket the loop.
 */
void cBoostNode::update()
{
    int hit = 0;
    if (Type != cBoostNode::kBoostType_Timed) {
        hit = 1;
    }
    int timeLeft = Time;
    if (timeLeft > 0) {
        int n = timeLeft - 1;
        Time = n;
        if (n > 0) {
            hit = 1;
        }
    }
    boostStart();
    if (Type == cBoostNode::kBoostType_Timed || Time <= 0) {
        for (int i = 0; i < cObjectInterface_getNumBeings(); i++) {
            cBeing* obj = cObjectInterface_getBeing(i);
            if (Type == cBoostNode::kBoostType_Local) {
                if (obj->isComputer() != 0) continue;
            }
            if (obj->isIntersecting(Instance) != 0) {
                hit = 1;
                if (Drag < 0.0f) {
                    applyDrag(obj);
                } else {
                    applyBoost(obj);
                }
            }
        }
    }
    boostEnd();
    if (hit == 0) {
        expire(true);
    }
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cBoostNode_applyDrag);
#ifdef SKIP_ASM
/**
 * Applies the node's drag to a rider.
 *
 * Passes the rider's velocity * (1 + Drag) * cObjectInterface_getUpdateTime() to its applyBoost (cBeing
 * vtable slot 4).
 *
 * @param obj  the rider (cBeing)
 */
void cBoostNode::applyDrag(cBeing* obj)
{
    t4Vector newVel = Vec4Scale(Vec4Scale(*obj->getVelocity(), Drag + 1.0f),
            cObjectInterface_getUpdateTime());
    obj->applyBoost(newVel);
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cBoostNode_applyBoost);
#ifdef SKIP_ASM
/**
 * Applies the boost to a rider passing through the node.
 *
 * Takes the boost direction from the node (or the rider's own direction of travel when it is zero) and the rider's
 * speed along it. For node type 2 it passes direction * speed * scale * update time while the rider is not going
 * backwards; otherwise the missing speed (target minus current, when positive) * direction * scale * update time. The
 * vector goes to the rider's applyBoost (cBeing vtable slot 4).
 *
 * @param obj  the rider (cBeing) being boosted
 */
void cBoostNode::applyBoost(cBeing* obj)
{
    t4Vector vel = *obj->getVelocity();
    t4Vector dir = *(&Boost);
    if (dir.x == 0.0f && dir.y == 0.0f && dir.z == 0.0f) {
        dir = Vec4Normalize(vel);
    }
    float alongSpeed = Vec4Dot(vel, dir);
    float diff = MaxSpeed - alongSpeed;
    cBoostNodeState* boostParams = (cBoostNodeState*)&Boost;
    if (Type == kBoostType_Local) {
        if (alongSpeed >= 0.0f) {
            t4Vector newVel = Vec4Scale(Vec4Scale(Vec4Scale(dir, boostParams->MaxSpeed), boostParams->Drag),
                                        cObjectInterface_getUpdateTime());
            obj->applyBoost(newVel);
        }
    } else if (diff > 0.0f) {
        t4Vector newVel = Vec4Scale(Vec4Scale(Vec4Scale(dir, diff), boostParams->Drag),
                                    cObjectInterface_getUpdateTime());
        obj->applyBoost(newVel);
    }
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cBoostNode_signal);
#ifdef SKIP_ASM
/**
 * Handles a signal sent to the boost node: kBoostSignal_Restart (1) restarts its timer.
 *
 * Reloads the timer (+0x3C) from the duration (+0x38); other signals are ignored. On Tour's float argument is
 * not taken.
 *
 * @param msg  the signal number
 */
void cBoostNode::signal(int msg, float)
{
    if (msg == cBoostNode::kBoostSignal_Restart) {
        Time = BoostTime;
    }
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cBoostNode_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a boost node's state to a replay frame.
 *
 * Writes the instance-node part with cInstanceNode_writeToReplayFrame(), then the 0x30 bytes at offset 0x20
 * through the stream's write virtual (slot 1). The stream constructor reads the same block back.
 *
 * @param stream  replay stream to write to
 */
void cBoostNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cInstanceNode::writeToReplayFrame(stream);
    stream->write((char*)&Boost, 0x30);
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cAnimObjectNode_cAnimObjectNode1);
#ifdef SKIP_ASM
static inline void setRate_1AA0(float* dst, float v, float dflt)
{
    float r;
    if (v >= 0.0f) {
        r = v * (1.0f / 30.0f);
    } else {
        r = dflt;
    }
    *dst = r;
}

static inline void setRateMax_1AA0(float* dst, float v, char* vinfo)
{
    tModelRecord* info = (tModelRecord*)vinfo;
    float r;
    if (v < 0.0f) {
        r = info->m_fAnimTime;
    } else {
        r = v * (1.0f / 30.0f);
    }
    *dst = r;
}

/**
 * Constructs an animated object node from its script data (the record counterpart of the replay constructor).
 *
 * Builds the animation-node base (at +0x1C) with @p bucket, @p nodeType, @p obj and ForceVisible != 0. From @p def
 * (On Tour tMakeAnimObjectData, times in 30 fps frames converted to seconds) it sets AnimType from Type; FromTime from
 * FromTime, or the animation's start time (cAnimFrame_getStartTime on AnimFrames) when negative; ToTime from ToTime,
 * or the animation length (the instance model's m_fAnimTime) when negative; and CurrTime from StartTime (negative
 * means FromTime), clamped to [FromTime, ToTime] or replaced by AIrandf(FromTime, ToTime) when RandomStart is set.
 *
 * AnimSpeed is Speed / 30 / the frame rate (cAppMan_TheAppMan TimerHz), randomised by AIrangernd with SpeedRange when
 * that is non-zero, and negated for Dir 1. It then copies CurrTime to CacheTime, sets AnimActive and the dirty flag
 * (bit 0 of Flags), and clears Delay and AnimComplete. updateNode switches on AnimType.
 *
 * @param bucket  the bucket list the node joins
 * @param nodeType  the object-node type
 * @param obj  the instance record
 * @param def  the script's animation data (On Tour tMakeAnimObjectData)
 */
// Animated float constructor: range and start value (frames -> seconds), optional random start and speed.
cAnimObjectNode::cAnimObjectNode(int bucket, tObjNodeType nodeType, tInstanceRecord* obj,
                                 const tMakeAnimObjectBase* def)
    : cAnimNode(bucket, nodeType, obj, def->ForceVisible != 0)
{
    float frameTime = 0.0f;
    char* info = (char*)obj->m_Model;
    if (AnimFrames != 0) {
        frameTime = AnimFrames->getStartTime();
    }
    AnimType = def->Type;
    setRate_1AA0(&FromTime, def->FromTime, frameTime);
    setRateMax_1AA0(&ToTime, def->ToTime, info);
    frameTime = def->StartTime;
    if (frameTime < 0.0f) {
        frameTime = FromTime;
    } else {
        frameTime *= 1.0f / 30.0f;
    }
    if (frameTime < FromTime) {
        frameTime = FromTime;
    }
    if (ToTime < frameTime) {
        frameTime = ToTime;
    }
    if (def->RandomStart != 0) {
        frameTime = AIrandf(FromTime, ToTime);
    }
    CurrTime = frameTime;
    if (def->SpeedRange != 0.0f) {
        AnimSpeed = AIrangernd(def->Speed * (1.0f / 30.0f), def->SpeedRange * (1.0f / 30.0f))
                          / (float)cAppMan_TheAppMan->TimerHz;
    } else {
        AnimSpeed = def->Speed * (1.0f / 30.0f) / (float)cAppMan_TheAppMan->TimerHz;
    }
    if (def->Dir == tMakeAnimObjectData::kDir_Reverse) {
        AnimSpeed = -AnimSpeed;
    }
    CacheTime = CurrTime;
    AnimActive = true;
    Flags |= 1;
    Delay = 0;
    AnimComplete = false;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cAnimObjectNode_cAnimObjectNode);
#ifdef SKIP_ASM
/**
 * Constructs an animated object node from a replay frame.
 *
 * Builds the animation node base (at +0x1C) from @p stream, reads the 0x1C-byte cAnimObjectNodeState and sets the
 * root-transform-dirty flag (bit 0 of Flags).
 *
 * @param bucket  bucket list the node joins, passed on to the base constructor
 * @param stream  the replay frame to read from (On Tour cBxReplayFrame* data)
 */
cAnimObjectNode::cAnimObjectNode(int bucket, cBxReplayFrame* stream) : cAnimNode(bucket, stream)
{
    stream->read((char*)static_cast<cAnimObjectNodeState*>(this), sizeof(cAnimObjectNodeState));
    Flags |= 1;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", _$_15cAnimObjectNode);
#ifdef SKIP_ASM
/**
 * Destroys an animated object node; it owns nothing of its own, so its cAnimNode part does the work, and the node
 * frees itself when asked. Slot 1 of cAnimObjectNode_vtbl.
 */
cAnimObjectNode::~cAnimObjectNode()
{
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cAnimObjectNode_updateNode);
#ifdef SKIP_ASM
struct sWrapFloat_1E48;
struct sBounceFloat_1EC0;
struct sClampFloat_1F38;


/**
 * Advances an animated object node by one step and expires it once a play-once animation has reached its end.
 *
 * Resets +0x24 and +0x28 (the stepped-from and stepped-to frames) to 1e10. When atLimit (+0x8) is already set it
 * returns true at once. While active (+0x4) and the start delay (+0xC) is not negative, it counts the delay down, or
 * once it is 0 records the frame (+0x1C) in +0x24 and steps it by the play type (+0x0): kAnimType_Oscillate
 * cAnimObjectNode_updateOscillate (bounce), kAnimType_Cycle cAnimObjectNode_updateCycle (wrap), otherwise
 * cAnimObjectNode_updateOnce (clamp), returning false if cAnimNode_frameUpdate on the animation part fails.
 *
 * It then sets the dirty flag (bit 0 of +0x42) and copies the frame to +0x20. When the step set atLimit it calls the
 * node's slot 34 (cAnimObjectNode_expire) with 1 and returns false; otherwise it returns true. Slot 15 of
 * cAnimObjectNode_vtbl.
 *
 * @return false after a failed frame update or once the node expired, else true
 */
bool cAnimObjectNode::updateNode()
{
    FrameStart = 1.0e10f;
    FrameEnd = 1.0e10f;
    if (AnimComplete) {
        return true;
    }
    if (AnimActive && Delay >= 0) {
        if (Delay > 0) {
            Delay -= 1;
        } else {
            FrameStart = CurrTime;
            switch (AnimType) {
            case cAnimObjectNode::kAnimType_Oscillate:
                updateOscillate();
                break;
            case cAnimObjectNode::kAnimType_Cycle:
                updateCycle();
                break;
            default:
                updateOnce();
                break;
            }
            if (!frameUpdate()) {
                return false;
            }
        }
    }
    cMoveNode* obj = this;
    Flags |= 1;
    CacheTime = CurrTime;
    if (!AnimComplete) {
        return true;
    }
    obj->expire(true);
    return false;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cAnimObjectNode_updateCycle);
#ifdef SKIP_ASM
struct sWrapFloat_1E48 {
    char pad_0x00[0x10];
    float speed;    // 0x10
    float min;      // 0x14
    float max;      // 0x18
    float value;    // 0x1C
    char pad_0x20[0x8];
    float last;     // 0x28
};

/**
 * Steps an animated value by its speed, wrapping it around the range (the cycling play type).
 *
 * Adds speed (+0x10) to the value (+0x1C) and stores the unwrapped result in +0x28; past max (+0x18) it continues from
 * min (+0x14) by the overshoot, below min (for a negative speed) from max.
 *
 */
void cAnimObjectNode::updateCycle()
{
    if (AnimSpeed >= 0.0f) {
        CurrTime += AnimSpeed;
        FrameEnd = CurrTime;
        if (CurrTime > ToTime) {
            CurrTime = FromTime + (CurrTime - ToTime);
        }
    } else {
        CurrTime += AnimSpeed;
        FrameEnd = CurrTime;
        if (CurrTime < FromTime) {
            CurrTime = ToTime - (FromTime - CurrTime);
        }
    }
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cAnimObjectNode_updateOscillate);
#ifdef SKIP_ASM
struct sBounceFloat_1EC0 {
    char pad_0x00[0x10];
    float speed;    // 0x10
    float min;      // 0x14
    float max;      // 0x18
    float value;    // 0x1C
    char pad_0x20[0x8];
    float last;     // 0x28
};

/**
 * Steps an animated value by its speed, bouncing it back at the ends of the range (the oscillating play type).
 *
 * Adds speed (+0x10) to the value (+0x1C) and stores the result in +0x28; past max (+0x18) or below min (+0x14) it
 * reverses the speed and reflects the value back into the range by the overshoot.
 *
 */
void cAnimObjectNode::updateOscillate()
{
    if (AnimSpeed >= 0.0f) {
        CurrTime += AnimSpeed;
        FrameEnd = CurrTime;
        if (CurrTime > ToTime) {
            AnimSpeed = -AnimSpeed;
            CurrTime = ToTime - (CurrTime - ToTime);
        }
    } else {
        CurrTime += AnimSpeed;
        FrameEnd = CurrTime;
        if (CurrTime < FromTime) {
            AnimSpeed = -AnimSpeed;
            CurrTime = FromTime + (FromTime - CurrTime);
        }
    }
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cAnimObjectNode_updateOnce);
#ifdef SKIP_ASM
struct sClampFloat_1F38 {
    char pad_0x00[0x8];
    int atLimit;    // 0x08
    char pad_0x0C[0x4];
    float speed;    // 0x10
    float min;      // 0x14
    float max;      // 0x18
    float value;    // 0x1C
    char pad_0x20[0x8];
    float last;     // 0x28
};

/**
 * Steps an animated value by its speed, clamping it at the end of the range (the play-once type).
 *
 * If the value (+0x1C) already sits at the end it is moving to (max +0x18 for a non-negative speed, else min +0x14) it
 * sets atLimit (+0x8). It then adds speed (+0x10), stores the result in +0x28 and clamps the value to that end.
 *
 */
void cAnimObjectNode::updateOnce()
{
    if (AnimSpeed >= 0.0f) {
        if (CurrTime == ToTime) {
            AnimComplete = true;
        }
        CurrTime += AnimSpeed;
        FrameEnd = CurrTime;
        if (CurrTime > ToTime) {
            CurrTime = ToTime;
        }
    } else {
        if (CurrTime == FromTime) {
            AnimComplete = true;
        }
        CurrTime += AnimSpeed;
        FrameEnd = CurrTime;
        if (CurrTime < FromTime) {
            CurrTime = FromTime;
        }
    }
}
#endif


//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cAnimObjectNode_expire);
#ifdef SKIP_ASM
/**
 * Expires an animated object node: when asked, runs its instance's expire script and does nothing else.
 *
 * Calls cInstanceNode_runExpireScript() on the node part at +0x30 (probably the on-expire script, world script type 4).
 * Unlike cInstanceNode_expire() it neither marks the instance dead nor deletes the node.
 *
 * @param runscript  nonzero to run the script
 */
void cAnimObjectNode::expire(bool runscript)
{
    if (runscript != 0) {
        static_cast<cInstanceNode*>(this)->runExpireScript();
    }
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cAnimObjectNode_signal);
#ifdef SKIP_ASM
/**
 * Handles a signal sent to an animated object node: delay, frame, speed, range and play-type changes.
 *
 * Values are in 30 fps frames unless noted. Signal 100 sets the start delay (+0xC) to @p msgValue seconds times the
 * frame rate; 101 sets the frame (+0x1C) when the new value lies within [min, max]; 102 sets the per-frame speed
 * (+0x10, divided by the frame rate); 103 sets max (+0x18) and 104 min (+0x14), each limited to [0, the animation
 * length] (the instance at +0x48, its info at +0x80, +0x14) and pulling the frame inside; 105 sets the play type (+0x0)
 * to 0 (play once). Any other signal goes to cMoveNode_signal on the move-node part (+0x30). Slot 36 of cAnimObjectNode_vtbl,
 * where the teeter vtable has cMoveNode_signal.
 *
 * @param msg  the signal number
 * @param msgValue  its argument
 */
void cAnimObjectNode::signal(int msg, float msgValue)
{
    if (msg == cAnimObjectNode::kAnimSignal_SetDelay) {
        Delay = (int)(msgValue * (float)cAppMan_TheAppMan->TimerHz);
    } else if (msg == cAnimObjectNode::kAnimSignal_SetTime) {
        msgValue = msgValue * (1.0f / 30.0f);
        if (FromTime <= msgValue && msgValue <= ToTime) {
            CurrTime = msgValue;
        }
    } else if (msg == cAnimObjectNode::kAnimSignal_SetSpeed) {
        msgValue = msgValue * (1.0f / 30.0f);
        AnimSpeed = msgValue / (float)cAppMan_TheAppMan->TimerHz;
    } else if (msg == cAnimObjectNode::kAnimSignal_SetToTime) {
        msgValue = msgValue * (1.0f / 30.0f);
        float lim = Instance->m_Model->m_fAnimTime;
        if (lim < msgValue) {
            msgValue = lim;
        }
        if (msgValue < 0.0f) {
            msgValue = 0.0f;
        }
        ToTime = msgValue;
        if (msgValue < CurrTime) {
            CurrTime = msgValue;
        }
    } else if (msg == cAnimObjectNode::kAnimSignal_SetFromTime) {
        msgValue = msgValue * (1.0f / 30.0f);
        float lim = Instance->m_Model->m_fAnimTime;
        if (lim < msgValue) {
            msgValue = lim;
        }
        if (msgValue < 0.0f) {
            msgValue = 0.0f;
        }
        FromTime = msgValue;
        if (CurrTime < msgValue) {
            CurrTime = msgValue;
        }
    } else if (msg == cAnimObjectNode::kAnimSignal_PlayOnce) {
        AnimType = cAnimObjectNode::kAnimType_Once;
    } else {
        cMoveNode::signal(msg, msgValue);
    }
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cAnimObjectNode_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes an animated object node to a replay frame.
 *
 * Writes the animation-node part (+0x1C) with cAnimNode_writeToReplayFrame, then the 0x1C-byte object state at +0x0 (play type, flags,
 * delay, speed, range, frame) with the frame's write virtual (slot 1). Slot 12 of cAnimObjectNode_vtbl.
 *
 * @param stream  the replay frame to write to (On Tour cBxReplayFrame* data)
 */
void cAnimObjectNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cAnimNode::writeToReplayFrame(stream);
    stream->write((const char*)static_cast<cAnimObjectNodeState*>(this), sizeof(cAnimObjectNodeState));
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cAnimTeeterNode_cAnimTeeterNode1);
#ifdef SKIP_ASM
struct sFloat_003421A0 {
    float v;
};

static inline void setRate_003421A0(sFloat_003421A0* dst, float v, float dflt)
{
    float r;
    if (v >= 0.0f) {
        r = v * (1.0f / 30.0f);
    } else {
        r = dflt;
    }
    dst->v = r;
}

static inline void setRateMax_003421A0(sFloat_003421A0* dst, float v, char* vinfo)
{
    tModelRecord* info = (tModelRecord*)vinfo;
    float r;
    if (v < 0.0f) {
        r = info->m_fAnimTime;
    } else {
        r = v * (1.0f / 30.0f);
    }
    dst->v = r;
}

/**
 * Constructs an animated teeter node from its script data (the record counterpart of the replay constructor
 * cAnimTeeterNode_cAnimTeeterNode).
 *
 * Builds the animation-node base (at +0x30) with @p bucket, ATYPE_ANIMTEETER, @p obj and no forced visibility. From
 * @p def (On Tour tMakeAnimTeeterData) it sets min (+0x10) from FromTime (+0x20, a 30 fps
 * frame; negative means the animation's start time) and max (+0x14) from ToTime (+0x24; negative means the animation
 * length, the instance's info +0x80, +0x14); BounceFactor (+0x8) to +0xC; TorqueScale (+0x4) times 1e-6 to +0x8;
 * MaxSpeed (+0xC) / 30 / the frame rate to +0x18; AnimSign (+0x1C) to +0x2C; PivotTime (+0x14) / 30 to +0x24; Damp
 * (+0x18) to +0x1C; and Spring (+0x10) to +0x20. It sets the dirty flag (bit 0 of +0x56) and clears the torque (+0x0),
 * step (+0x4) and velocity (+0x28).
 *
 * MakeAnimTeeterFunc (a world-script maker) allocates it as 0x80 bytes tagged "AnimTeeter" and passes bucket 1.
 *
 * @param bucket  the bucket list the node joins
 * @param obj  the instance record
 * @param def  the script's teeter data (On Tour tMakeAnimTeeterData)
 */
cAnimTeeterNode::cAnimTeeterNode(int bucket, tInstanceRecord* obj, const tMakeAnimTeeterData* def)
    : cAnimNode(bucket, ATYPE_ANIMTEETER, obj, false)
{
    float animStart = 0.0f;
    char* info = (char*)obj->m_Model;
    if (AnimFrames != 0) {
        animStart = AnimFrames->getStartTime();
    }
    setRate_003421A0((sFloat_003421A0*)&FromTime, def->FromTime, animStart);
    setRateMax_003421A0((sFloat_003421A0*)&ToTime, def->ToTime, info);
    BounceFactor = def->BounceFactor;
    TorqueScale = def->TorqueScale * 0.000001f;
    MaxAnimSpeed = def->MaxSpeed * (1.0f / 30.0f) / (float)cAppMan_TheAppMan->TimerHz;
    AnimSign = def->AnimSign;
    PivotTime = def->PivotTime * (1.0f / 30.0f);
    Damp = def->Damp;
    Spring = def->Spring;
    Flags |= 1;
    TorqueSum = 0.0f;
    AnimSpeed = 0.0f;
    W = 0.0f;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cAnimTeeterNode_cAnimTeeterNode);
#ifdef SKIP_ASM
/**
 * Constructs an animated teeter node from a replay frame.
 *
 * Builds the animation node base (at +0x30) from @p stream, reads the 0x30-byte cAnimTeeterNodeState and sets the
 * root-transform-dirty flag (bit 0 of Flags).
 *
 * @param bucket  bucket list the node joins, passed on to the base constructor
 * @param stream  the replay frame to read from (On Tour cBxReplayFrame* data)
 */
cAnimTeeterNode::cAnimTeeterNode(int bucket, cBxReplayFrame* stream) : cAnimNode(bucket, stream)
{
    stream->read((char*)static_cast<cAnimTeeterNodeState*>(this), sizeof(cAnimTeeterNodeState));
    Flags |= 1;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cAnimTeeterNode_updateNode);
#ifdef SKIP_ASM
/**
 * Advances a teeter by one step: a damped spring that turns the accumulated torque into animation-frame motion.
 *
 * Saves the frame (+0x30) in +0x38 and, with dt = cObjectInterface_getUpdateTime(), computes the acceleration -Spring *
 * (frame - PivotTime) + |TorqueScale| * torque - Damp * velocity (+0x20, +0x24, +0x8, +0x0, +0x1C, +0x28). The step
 * (+0x4) is velocity * dt limited to +-MaxSpeed (+0x18); the frame advances by it (also copied to +0x3C) and the
 * velocity by acceleration * dt. Past min (+0x10) or max (+0x14) the frame is clamped and the velocity multiplied by
 * BounceFactor (+0xC), or step and velocity zeroed when |velocity| <= 0.1.
 *
 * It then clears the torque, copies the frame to +0x34 and runs cAnimNode_frameUpdate on the animation part; on success it sets
 * the dirty flag (bit 0 of +0x56). Slot 15 of cAnimTeeterNode_vtbl.
 *
 * @return cAnimNode_frameUpdate's result: true after a successful frame update, else false
 */
bool cAnimTeeterNode::updateNode()
{
    FrameStart = CurrTime;
    float dt = cObjectInterface_getUpdateTime();
    float force = TorqueScale * TorqueSum;
    if (TorqueScale < 0.0f) {
        force = -force;
    }
    float vel = W;
    float maxStep = MaxAnimSpeed;
    float step = vel * dt;
    float acc = -Spring * (CurrTime - PivotTime);
    acc += force;
    acc += -Damp * vel;
    AnimSpeed = step;
    if (maxStep < AbsF(step)) {
        if (step < 0.0f) {
            AnimSpeed = -maxStep;
        } else {
            AnimSpeed = maxStep;
        }
    }
    float pos = CurrTime + AnimSpeed;
    float nv = W + acc * dt;
    CurrTime = pos;
    FrameEnd = pos;
    W = nv;
    if (pos < FromTime) {
        CurrTime = FromTime;
        if (AbsF(nv) > 0.1f) {
            W = nv * BounceFactor;
        } else {
            AnimSpeed = 0.0f;
            W = 0.0f;
        }
    } else if (ToTime < pos) {
        CurrTime = ToTime;
        if (AbsF(nv) > 0.1f) {
            W = nv * BounceFactor;
        } else {
            AnimSpeed = 0.0f;
            W = 0.0f;
        }
    }
    TorqueSum = 0.0f;
    CacheTime = CurrTime;
    if (!frameUpdate()) {
        return false;
    }
    Flags |= 1;
    return true;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cAnimTeeterNode_getAnimSpeed);
#ifdef SKIP_ASM
/**
 * Returns the teeter's animation speed: its current step, or 0 while it rests against an end of its range.
 *
 * Returns 0 when the frame (+0x30) is at or below min (+0x10) with a negative step (+0x4), or at or above max (+0x14)
 * with a positive one. Last slot of cAnimTeeterNode_vtbl, where cAnimObjectNode_vtbl has cAnimObjectNode_getAnimSpeed.
 *
 * @return the step per update, or 0
 */
float cAnimTeeterNode::getAnimSpeed()
{
    if (CurrTime <= FromTime && AnimSpeed < 0.0f) {
        return 0.0f;
    }
    if (CurrTime >= ToTime && AnimSpeed > 0.0f) {
        return 0.0f;
    }
    return AnimSpeed;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cAnimTeeterNode_applyForce);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// ---- Shared declarations: one type per real thing, used by the functions below ----


extern t4Vector t4vect_YAxis_342538[] __asm__("t4vect_YAxis");

// PORT: PS2-only VU0 inline asm (matrix times vector).
static inline void vu0Xform_342538(t4Vector& r, const t4Vector& v, const t4Matrix* m)
{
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
        : "r"(m), "o"(v)
        : "memory");
#else
    float r_x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    float r_y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    float r_z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    float r_w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
    r.x = r_x;
    r.y = r_y;
    r.z = r_z;
    r.w = r_w;
#endif /* EE_INLINE_ASM */
}

/**
 * Adds the torque a force applied at a hit point exerts about the teeter's pivot axis.
 *
 * Only for a hit on a mesh (@p intInfo +0x5C >= 0) whose entry in the instance model's m_MeshHeirarchy has a non-zero
 * m_MeshAnim, and only when |@p force| > 100. It fetches the mesh's animation matrix (slot 29
 * of the move-node part at +0x44, cAnimNode_getAnimMat), takes the lever arm from the matrix's translation (row[3]) to
 * the hit position (@p intInfo +0x0), negates it when TorqueScale (+0x8) is negative and again when the mesh's bit in
 * AnimSign (+0x2C) is set, and adds dot(matrix * Y axis, cross(arm, force)) to the torque (+0x0).
 *
 * cAnimTeeterNode's update (cAnimTeeterNode_updateNode) consumes the torque. Slot of cAnimTeeterNode_vtbl where cAnimObjectNode_vtbl has
 * cMoveNode_applyForce.
 *
 * @param intInfo  the hit (On Tour tIntersectInfo: position at +0x0, mesh index at +0x5C)
 * @param force  the force vector
 */
void cAnimTeeterNode::applyForce(const tIntersectInfo& intInfo, const t4Vector& force)
{
    int idx = intInfo.Mesh;
    if (idx >= 0) {
        cMoveNode* sub = this;
        tMeshHeirarchyRecord* ents = sub->Instance->m_Model->m_MeshHeirarchy;
        if (ents[idx].m_MeshAnim != 0) {
            const t4Matrix* animMat = getAnimMat(idx);
            const t4Matrix* pivotMat = animMat;
            if (Vec4Length(force) > 100.0f) {
                t4Vector leverArm;
                t4Vector scratch;
                t4Vector vuResult;
                t4Vector torqueVec;
                scratch = animMat->row[3];
                Vec4SubOut(vuResult, intInfo.Ipos, scratch);
                leverArm = vuResult;
                if (TorqueScale < 0.0f) {
                    Vec4ScaleOut(vuResult, leverArm, -1.0f);
                    scratch = vuResult;
                    leverArm = vuResult;
                }
                if ((AnimSign >> intInfo.Mesh) & 1) {
                    Vec4ScaleOut(vuResult, leverArm, -1.0f);
                    scratch = vuResult;
                    leverArm = vuResult;
                }
                vu0Xform_342538(vuResult, t4vect_YAxis_342538[0], pivotMat);
                scratch = vuResult;
                Vec3CrossOut(torqueVec, leverArm, force);
                vuResult = torqueVec;
                TorqueSum += Vec4Dot(scratch, vuResult);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cAnimTeeterNode_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes an animated teeter node to a replay frame.
 *
 * Writes the animation-node part (+0x30) with cAnimNode_writeToReplayFrame, then the 0x30-byte teeter state at +0x0 with the frame's
 * write virtual (slot 1). Slot 12 of cAnimTeeterNode_vtbl.
 *
 * @param stream  the replay frame to write to (On Tour cBxReplayFrame* data)
 */
void cAnimTeeterNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cAnimNode::writeToReplayFrame(stream);
    stream->write((const char*)static_cast<cAnimTeeterNodeState*>(this), sizeof(cAnimTeeterNodeState));
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cBoostModifier_cBoostModifier);
#ifdef SKIP_ASM
/**
 * Constructs a boost modifier from its script data and instance.
 *
 * Sets Active (the inline cPhysicsModifier ctor), g++ stores cBoostModifier_vtbl; stores Instance (@p instRecord),
 * and from @p def (On Tour tAddBoostData) takes Type (+0x4, read as a short), BoostTime (+0x8 seconds times the
 * frame rate at cAppMan_TheAppMan +0x10, in frames), Boost (BoostX/Y/Z at +0x14, w = 0, not normalised), MaxSpeed
 * (+0x10 times 100) and Drag (+0xC). Time starts at BoostTime for type 1, else 0. Unlike the boost node
 * (cBoostNode_cBoostNode1), which converts MaxSpeed from km/h, it scales by 100.
 *
 * Called by cMoveNode_addBoost.
 *
 * @param def  the script's boost data (On Tour tAddBoostData)
 * @param instRecord  the instance record the modifier belongs to
 */
cBoostModifier::cBoostModifier(tAddBoostData* def, tInstanceRecord* instRecord)
{
    Instance = instRecord;
    int type = (short)def->Type;
    Type = type;
    int boostFrames = (int)(def->BoostTime * (float)cAppMan_TheAppMan->TimerHz);
    BoostTime = boostFrames;
    t4Vector boostDir;
    boostDir.x = def->BoostX;
    boostDir.y = def->BoostY;
    boostDir.z = def->BoostZ;
    boostDir.w = 0.0f;
    Boost = boostDir;
    MaxSpeed = def->MaxSpeed * 100.0f;
    Drag = def->Drag;
    Time = type == kBoostModType_Timed ? boostFrames : 0;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cBoostModifier_cBoostModifier1);
#ifdef SKIP_ASM
/**
 * Constructs a boost modifier from a replay frame.
 *
 * Sets Active (the inline cPhysicsModifier ctor), g++ stores cBoostModifier_vtbl; reads the 0x30-byte boost state
 * (Boost .. Type) with the frame's read virtual (slot 2) and Instance with readReplayInstance (slot 3). Called by
 * tModifierBlock_readFromReplayFrame.
 *
 * @param stream  the replay frame to read from (On Tour cBxReplayFrame* data)
 */
cBoostModifier::cBoostModifier(cBxReplayFrame* stream)
{
    stream->read((char*)&Boost, 0x30);
    Instance = stream->readReplayInstance();
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cBoostModifier_update);
#ifdef SKIP_ASM
/**
 * Applies the boost modifier to every being touching it and updates its active flag (+0x0).
 *
 * The flag starts as type == 0; the timer (+0x2C) counts down and keeps it set while running. For type 1, or
 * once the timer is out, each being whose slot 3 test accepts the instance at +0x40 sets the flag and is
 * slowed (slot 8, cBoostModifier_applyDrag) when the factor (+0x24) is negative, else pushed (slot 7, cBoostModifier_applyBoost).
 * boostStart (slot 9) and boostEnd (slot 10) bracket the loop.
 */
void cBoostModifier::update()
{
    Active = 0;
    if (Type == 0) {
        Active = 1;
    }
    int timeLeft = Time;
    if (timeLeft > 0) {
        timeLeft--;
        Time = timeLeft;
        if (timeLeft > 0) {
            Active = 1;
        }
    }
    boostStart();
    if (Type == cBoostModifier::kBoostModType_Timed || Time <= 0) {
        for (int i = 0; i < cObjectInterface_getNumBeings(); i++) {
            cBeing* obj = cObjectInterface_getBeing(i);
            if (obj->isIntersecting(Instance) != 0) {
                Active = 1;
                if (Drag < 0.0f) {
                    applyDrag(obj);
                } else {
                    applyBoost(obj);
                }
            }
        }
    }
    boostEnd();
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cBoostModifier_applyDrag);
#ifdef SKIP_ASM
/**
 * Applies the boost zone's drag to a rider: an impulse of velocity * (Drag + 1) * the frame time.
 *
 * Reads the velocity (slot 2) and passes the result to the being's slot 4,
 * applyBoost(const t4Vector&) in On Tour's cBeing: an added impulse.
 *
 * @param obj  the rider in the zone (On Tour cBeing* pBeing)
 */
void cBoostModifier::applyDrag(cBeing*obj)
{
    t4Vector newVelocity = Vec4Scale(Vec4Scale(*obj->getVelocity(), Drag + 1.0f),
            cObjectInterface_getUpdateTime());
    obj->applyBoost(newVelocity);
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cBoostModifier_applyBoost);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"
#include "replay/bxreplayframe.h"

// Interface of a moving object (getVelocity / applyBoost at slots 2 and 4).

struct t4Vector;



static inline void setVel_342A88(cBeing* o, t4Vector* v)
{
    o->applyBoost(*v);
}


/**
 * Pushes a rider along the boost direction while its speed along it is below MaxSpeed.
 *
 * With d = MaxSpeed - velocity . Boost > 0 it passes Boost * d * (the word at +0x24, Drag) * the frame time to the
 * being's slot 4 (On Tour cBeing::applyBoost). The view sPlane_342A88 reads
 * MaxSpeed and Drag as the plane's d and k.
 *
 * @param pBeing  the rider in the zone (On Tour cBeing* pBeing)
 */
void cBoostModifier::applyBoost(cBeing* pBeing)
{
    cBeing* obj = pBeing;
    float speedDeficit = MaxSpeed - Vec4Dot(*obj->getVelocity(), Boost);
    if (speedDeficit > 0.0f) {
        cBoostModifierState* pl = (cBoostModifierState*)&Boost;
        t4Vector impulse = Vec4Scale(Vec4Scale(Vec4Scale(pl->Boost, speedDeficit), pl->Drag),
                                     cObjectInterface_getUpdateTime());
        setVel_342A88(obj, &impulse);
    }
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cBoostModifier_signal);
#ifdef SKIP_ASM
/**
 * Handles a signal sent to the boost modifier: kBoostModSignal_Restart (600) restarts its timer.
 *
 * Reloads the timer (+0x2C) from the duration (+0x28); other signals are ignored.
 *
 * @param msg  the signal number
 */
void cBoostModifier::signal(int msg, float)
{
    if (msg == cBoostModifier::kBoostModSignal_Restart) {
        Time = BoostTime;
    }
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cBoostModifier_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the boost modifier to a replay frame: the physics-modifier part, the 0x30-byte boost state and the
 * instance.
 *
 * After cPhysicsModifier_writeToReplayFrame it writes Boost .. Type (+0x10, 0x30 bytes) with the frame's write
 * virtual (slot 1) and the Instance pointer with slot 5.
 *
 * @param stream  the replay frame to write to (On Tour cBxReplayFrame* data)
 */
void cBoostModifier::writeToReplayFrame(cBxReplayFrame* stream)
{
    cPhysicsModifier::writeToReplayFrame(stream);
    stream->write((const char*)&Boost, 0x30);
    stream->writeReplayInstance((const tInstanceRecord*)Instance);
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree_rest", cDebounceNode_cDebounceNode1);
#ifdef SKIP_ASM
/**
 * Constructs a debounce node that takes over from an instance's old node, and sets the instance's visibility.
 *
 * Runs the base constructor cMoveNode_cMoveNode1(self, @p bucket, 0, @p instance), stores cDebounceNode_vtbl at +0xC, sets the debounce
 * time (+0x2C) to Time (+0x4) seconds times the frame rate (cAppMan_TheAppMan +0x10) and +0x30 to Type (+0x8), and
 * hands over from @p oldNode with cMoveNode_transferFromOld. Visible (+0xC) then edits the instance's flags (instance record
 * at +0x18, flags at +0x8): 0 clears the low four bits; 1 sets bit 0, clears bit 1 and sets bit 2; otherwise bit 1
 * becomes bit 2 only when bits 0 and 1 are both set.
 *
 * Callers allocate 52 bytes and pass bucket 1: MakeDebounceFunc (tag "Debounce", no old node) and checkActiveNode (tag
 * "cDebounce", passing the node being replaced).
 *
 * @param bucket  the bucket list the node joins
 * @param instance  the instance record
 * @param def  the script's debounce data (On Tour tMakeDebounceData)
 * @param oldNode  the node it replaces (On Tour pOldNode)
 */
cDebounceNode::cDebounceNode(int bucket, tInstanceRecord* instance, tMakeDebounceData* def, void* oldNode)
    : cMoveNode(bucket, ATYPE_DEBOUNCE, instance)
{
    Life = (int)(def->Time * (float)cAppMan_TheAppMan->TimerHz);
    Type = def->Type;
    transferFromOld((cInstanceNode*)oldNode);
    if (def->Visible == tMakeDebounceData::kVisible_Hide) {
        Instance->m_iFlags &= 0xFFFFFFF0;
    } else if (def->Visible == tMakeDebounceData::kVisible_Show) {
        Instance->m_iFlags |= 1;
        Instance->m_iFlags = (((unsigned int)(Instance)->m_iFlags) & ~2u) | 4;
    } else {
        tInstanceRecord* n = Instance;
        if ((((unsigned int)n->m_iFlags) & 3) == 3) {
            n->m_iFlags = (((unsigned int)n->m_iFlags) & ~2u) | 4;
        }
    }
}
#endif
