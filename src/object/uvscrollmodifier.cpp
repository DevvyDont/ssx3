#include "common.h"
#include "vu0.h"
#include "object/effectmodifier.h"
#include "object/boostnode.h"
#include "object/deadfadenode.h"
#include "intersect/worldsphtree.h"
#include "render/ps2bezierman.h"
#include "ai/rider.h"
#include "ui/uithing.h"
#include "bx/appman.h"
#include "object/objectnode.h"
#include "object/restorenode.h"
#include "object/particlenode.h"
#include "object/hidenode.h"
#include "object/flexbridgenode.h"
#include "object/debouncenode.h"
#include "object/deadnode.h"
#include "object/counternode.h"
#include "object/conveyornode.h"
#include "object/animdeltanode.h"
#include "object/animframe.h"
#include "object/flagset.h"
#include "object/animteeternode.h"
#include "object/springrailnode.h"
#include "object/floatrailnode.h"
#include "object/animcombonode.h"
#include "object/uvscrollmodifier.h"
#include "object/transformmodifier.h"
#include "object/splinemodifier.h"
#include "replay/bxreplayframe.h"
#include "object/positionmodifier.h"
#include "object/physicsmodifier.h"
#include "object/parentmodifier.h"
#include "object/multisplinemodifier.h"
#include "object/magnetmodifier.h"
#include "object/floatingnode.h"
#include "object/boostmodifier.h"
#include "object/avasplinemodifier.h"
#include "object/rollermodifier.h"
#include "bx/ps2main.h"
#include "render/lightman.h"
#include "bx/math3d.h"

//100%
INCLUDE_ASM("object/uvscrollmodifier", __17cUVScrollModifierRC16tAddUVScrollData);
#ifdef SKIP_ASM
/**
 * Constructs a UV-scroll modifier from UV-scroll make-data.
 *
 * Sets On, Type, UV from UStart / VStart, TimeOn / TimeOff, zeroes Time and Angle, AngVel = AngVel / the timer rate,
 * Axis = (AxisX, AxisY, AxisZ, 0) and UVScroll from UScroll / VScroll.
 *
 * @param udata  the UV-scroll make-data
 */
cUVScrollModifier::cUVScrollModifier(const tAddUVScrollData& udata)
{
    On = 1;
    Type = udata.Type;
    UV.x = udata.UStart;
    UV.y = udata.VStart;
    TimeOn = udata.TimeOn;
    TimeOff = udata.TimeOff;
    Time = 0.0f;
    Angle = 0.0f;
    AngVel = udata.AngVel * (1.0f / (float)cAppMan_TheAppMan->TimerHz);
    t4Vector axis;
    axis.x = udata.AxisX;
    axis.y = udata.AxisY;
    axis.z = udata.AxisZ;
    axis.w = 0.0f;
    Axis = axis;
    UVScroll.x = udata.UScroll;
    UVScroll.y = udata.VScroll;
}
#endif

//100%
INCLUDE_ASM("object/uvscrollmodifier", __17cUVScrollModifierP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Constructs a UV-scroll modifier from a replay frame by reading the whole 80-byte object.
 *
 * @param stream  replay stream to read from
 */
cUVScrollModifier::cUVScrollModifier(cBxReplayFrame* stream)
{
    stream->read((char*)this, 80);
}
#endif

//100%
INCLUDE_ASM("object/uvscrollmodifier", update__17cUVScrollModifier);
#ifdef SKIP_ASM
// t2Vector arithmetic as update uses it (EA's t2Vector operators; the math header declares none).
static inline t2Vector operator-(const t2Vector& v)
{
    return t2Vector(-v.x, -v.y);
}
static inline t2Vector operator*(const t2Vector& v, float s)
{
    return t2Vector(v.x * s, v.y * s);
}

/**
 * Advances the UV-scroll modifier: rotates the texture, scrolls its UV offset and switches between the on and off
 * phases.
 *
 * Does nothing unless TimeOn or TimeOff is positive. Time grows by 1 / the frame rate (cAppMan_TheAppMan + 0x10). While
 * On: Angle grows by AngVel; at TimeOn the timer restarts, On clears when TimeOff > 0 and kUVScroll_PingPong (2) and
 * kUVScroll_EasedPingPong (6) reverse UVScroll. While still on, kUVScroll_EasedPingPong eases the UV offset with a
 * triangle profile over the on phase (UVScroll * t / TimeOn, the sign of UVScroll.x choosing the half), other types
 * add UVScroll per frame; each UV component wraps into -1..1. While off, at TimeOff the timer restarts and On is set
 * again when TimeOn > 0. The 2*pi wrap tests and adjusts AngVel instead of Angle, and its second test is AngVel <= 2*pi
 * (not -2*pi), so a slow AngVel gains 2*pi every other frame and Angle grows without bound (harmless for the rotation,
 * likely an original bug).
 */
void cUVScrollModifier::update()
{
    if (TimeOn > 0.0f || TimeOff > 0.0f) {
        Time += 1.0f / (float)cAppMan_TheAppMan->TimerHz;
        if (On) {
            if (AngVel != 0.0f) {
                Angle += AngVel;
                if (AngVel >= 6.2831855f) {
                    AngVel = AngVel - 6.2831855f;
                } else if (AngVel <= 6.2831855f) {
                    AngVel = AngVel + 6.2831855f;
                }
            }
            if (Time >= TimeOn) {
                Time = 0.0f;
                if (Time < TimeOff) {
                    On = 0;
                }
                if (Type == kUVScroll_PingPong || Type == kUVScroll_EasedPingPong) {
                    UVScroll = -UVScroll;
                }
            }
            if (On) {
                if (Type == kUVScroll_EasedPingPong) {
                    if (UVScroll.x < 0.0f) {
                        float time = Time;
                        if (time < TimeOn * 0.5f) {
                            t2Vector step = UVScroll * time * (1.0f / TimeOn);
                            UV.x += step.x;
                            UV.y += step.y;
                        } else {
                            t2Vector step = UVScroll * (TimeOn - time) * (1.0f / TimeOn);
                            UV.x += step.x;
                            UV.y += step.y;
                        }
                    } else {
                        float remaining = TimeOn - Time;
                        if (remaining < TimeOn * 0.5f) {
                            t2Vector step = UVScroll * remaining * (1.0f / TimeOn);
                            UV.x += step.x;
                            UV.y += step.y;
                        } else {
                            t2Vector step = UVScroll * (TimeOn - remaining) * (1.0f / TimeOn);
                            UV.x += step.x;
                            UV.y += step.y;
                        }
                    }
                } else {
                    UV.x += UVScroll.x;
                    UV.y += UVScroll.y;
                }
                if (UV.x > 1.0f) {
                    UV.x = UV.x - 1.0f;
                } else if (UV.x < -1.0f) {
                    UV.x = UV.x + 1.0f;
                }
                if (UV.y > 1.0f) {
                    UV.y = UV.y - 1.0f;
                } else if (UV.y < -1.0f) {
                    UV.y = UV.y + 1.0f;
                }
            }
        } else if (Time >= TimeOff) {
            Time = 0.0f;
            if (TimeOn > 0.0f) {
                On = 1;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/uvscrollmodifier", signal__17cUVScrollModifierif);
#ifdef SKIP_ASM
/**
 * Handles a script signal for the UV-scroll modifier: scroll speeds, on / off times or the UV offset.
 *
 * Signal kUVScrollSignal_UScroll (201) sets UVScroll.x and kUVScrollSignal_VScroll (200) UVScroll.y (range -1..1;
 * note the order is the reverse of 204/205); kUVScrollSignal_TimeOn (202) sets TimeOn and kUVScrollSignal_TimeOff
 * (203) TimeOff (0..60 seconds); kUVScrollSignal_U (204) sets UV.x and kUVScrollSignal_V (205) UV.y (-4..4). Values
 * out of range and other ids are ignored.
 *
 * @param id  the signal id (On Tour signal)
 * @param value  the signal's argument value (On Tour arg)
 */
void cUVScrollModifier::signal(int id, float value)
{
    if (id == kUVScrollSignal_VScroll || id == kUVScrollSignal_UScroll) {
        if (value >= -1.0f && value <= 1.0f) {
            if (id == kUVScrollSignal_UScroll) {
                UVScroll.x = value;
            } else {
                UVScroll.y = value;
            }
        }
    } else if (id == kUVScrollSignal_TimeOn || id == kUVScrollSignal_TimeOff) {
        if (value >= 0.0f && value <= 60.0f) {
            if (id == kUVScrollSignal_TimeOn) {
                TimeOn = value;
            } else {
                TimeOff = value;
            }
        }
    } else if (id == kUVScrollSignal_U || id == kUVScrollSignal_V) {
        if (value >= -4.0f && value <= 4.0f) {
            if (id == kUVScrollSignal_U) {
                UV.x = value;
            } else {
                UV.y = value;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/uvscrollmodifier", getTextureMat__C17cUVScrollModifierR8t4Matrix);
#ifdef SKIP_ASM
extern t4Matrix t4mat_Identity_35FC20[] __asm__("t4mat_Identity");

/**
 * Builds the texture matrix of a UV-scroll modifier: a rotation by Angle about Axis (identity when Angle is 0) whose
 * row 3 holds the UV offset (UV.x, UV.y).
 *
 * @param mat  receives the matrix (On Tour t4Matrix& mat)
 * @return @p mat
 */
t4Matrix* cUVScrollModifier::getTextureMat(t4Matrix& mat) const
{
    float zeroF = 0.0f;
    if (Angle != zeroF) {
        float sinA;
        float cosA;
        fSinCos(Angle, sinA, cosA);
        float one = 1.0f;
        float oneMinusCos = one - cosA;
        float tx = oneMinusCos * Axis.x;
        float sy = sinA * Axis.y;
        float sz = sinA * Axis.z;
        float sx = sinA * Axis.x;
        float ty = oneMinusCos * Axis.y;
        float tz = oneMinusCos * Axis.z;
        mat.row[0].x = tx * Axis.x + cosA;
        mat.row[1].x = tx * Axis.y + sz;
        mat.row[2].x = tx * Axis.z - sy;
        mat.row[3].x = zeroF;
        mat.row[0].y = ty * Axis.x - sz;
        mat.row[1].y = ty * Axis.y + cosA;
        mat.row[2].y = ty * Axis.z + sx;
        mat.row[3].y = zeroF;
        mat.row[0].z = tz * Axis.x + sy;
        mat.row[1].z = tz * Axis.y - sx;
        mat.row[2].z = tz * Axis.z + cosA;
        mat.row[3].z = zeroF;
        mat.row[0].w = zeroF;
        mat.row[1].w = zeroF;
        mat.row[2].w = zeroF;
        mat.row[3].w = one;
        } else {
        Mat4CopySetReorderVolatile(&mat, t4mat_Identity_35FC20);
    }
    mat.row[3].x = UV.x;
    mat.row[3].y = UV.y;
    return &mat;
}
#endif

//100%
INCLUDE_ASM("object/uvscrollmodifier", writeToReplayFrame__17cUVScrollModifierP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the whole UV-scroll modifier (0x50 bytes, all cUVScrollModifierState) through the replay frame's write
 * virtual (slot 1).
 *
 * @param obj  the replay frame to write to (On Tour cBxReplayFrame* data)
 */
void cUVScrollModifier::writeToReplayFrame(cBxReplayFrame* obj)
{
    obj->write((const char*)this, 80);
}
#endif
