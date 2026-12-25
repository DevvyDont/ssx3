#include "common.h"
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
#include "object/animframe.h"
#include "object/flexrailnode.h"
#include "bx/bxutil.h"

//100%
INCLUDE_ASM("object/animobject", __15cAnimObjectNodei12tObjNodeTypeP15tInstanceRecordPC19tMakeAnimObjectBase);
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
 * FromTime, or the animation's start time (cAnimFrame::getStartTime on AnimFrames) when negative; ToTime from ToTime,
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
INCLUDE_ASM("object/animobject", __15cAnimObjectNodeiP14cBxReplayFrame);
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
INCLUDE_ASM("object/animobject", _$_15cAnimObjectNode);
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
INCLUDE_ASM("object/animobject", updateNode__15cAnimObjectNode);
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
 * cAnimObjectNode::updateOscillate (bounce), kAnimType_Cycle cAnimObjectNode::updateCycle (wrap), otherwise
 * cAnimObjectNode::updateOnce (clamp), returning false if cAnimNode::frameUpdate on the animation part fails.
 *
 * It then sets the dirty flag (bit 0 of +0x42) and copies the frame to +0x20. When the step set atLimit it calls the
 * node's slot 34 (cAnimObjectNode::expire) with 1 and returns false; otherwise it returns true. Slot 15 of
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
INCLUDE_ASM("object/animobject", updateCycle__15cAnimObjectNode);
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
INCLUDE_ASM("object/animobject", updateOscillate__15cAnimObjectNode);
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
INCLUDE_ASM("object/animobject", updateOnce__15cAnimObjectNode);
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
INCLUDE_ASM("object/animobject", expire__15cAnimObjectNodeb);
#ifdef SKIP_ASM
/**
 * Expires an animated object node: when asked, runs its instance's expire script and does nothing else.
 *
 * Calls cInstanceNode::runExpireScript() on the node part at +0x30 (probably the on-expire script, world script type
 * 4).
 * Unlike cInstanceNode::expire() it neither marks the instance dead nor deletes the node.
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
INCLUDE_ASM("object/animobject", signal__15cAnimObjectNodeif);
#ifdef SKIP_ASM
/**
 * Handles a signal sent to an animated object node: delay, frame, speed, range and play-type changes.
 *
 * Values are in 30 fps frames unless noted. Signal 100 sets the start delay (+0xC) to @p msgValue seconds times the
 * frame rate; 101 sets the frame (+0x1C) when the new value lies within [min, max]; 102 sets the per-frame speed
 * (+0x10, divided by the frame rate); 103 sets max (+0x18) and 104 min (+0x14), each limited to [0, the animation
 * length] (the instance at +0x48, its info at +0x80, +0x14) and pulling the frame inside; 105 sets the play type (+0x0)
 * to 0 (play once). Any other signal goes to cMoveNode::signal on the move-node part (+0x30). Slot 36 of cAnimObjectNode_vtbl,
 * where the teeter vtable has cMoveNode::signal.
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
INCLUDE_ASM("object/animobject", writeToReplayFrame__15cAnimObjectNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes an animated object node to a replay frame.
 *
 * Writes the animation-node part (+0x1C) with cAnimNode::writeToReplayFrame, then the 0x1C-byte object state at +0x0 (play type, flags,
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
