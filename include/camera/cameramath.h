#ifndef CAMERA_CAMERAMATH_H
#define CAMERA_CAMERAMATH_H

// What the cameras do with vectors, on top of vu0.h. The names are those of EA's own vector class.

#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "bx/ps2main.h"
#include "eefpu.h"
#include "minmax.h"
#include "vu0.h"

/** a at t = 0, b at t = 1. */
inline float lerp(const float& a, const float& b, float t)
{
    return t * b + (1.0f - t) * a;
}

inline t3Vector operator-(const t3Vector& v)
{
    return t3Vector(-v.x, -v.y, -v.z);
}

/** Not turned, at the origin. */
inline void setIdentity(tPose& pose)
{
    pose.Q = tQuaternion(1.0f, 0.0f, 0.0f, 0.0f);
    pose.P = t4vect_Origin;
}

/** The level vector to the left of a look; as long as the look's level part. */
inline t4Vector leftOf(const t4vect& look)
{
    return Vec3Cross(t4vect_ZAxis, look);
}

/** pos += move, in the form most camera steps have (vu0.h: SetReorder). */
inline void moveBy(t4Vector& pos, const t4vect& move)
{
    Vec4AddInPlaceSetReorder(pos, move);
}

inline void normalizeInPlace(t4Vector& v)
{
    v /= Vec4Length(v);
}

inline void makeLength(t4Vector& v, float length)
{
    v *= length / Vec4Length(v);
}

/** The part of v that lies along onto. */
inline t4Vector projectedOnto(const t4vect& v, const t4vect& onto)
{
    return onto * (Vec4Dot(v, onto) / Vec4Dot(onto, onto));
}

/** The angle between two vectors; 0 when one of them has no length. */
inline float angleInRadians(const t4vect& a, const t4vect& b)
{
    float denom = SqrtF(Vec4Dot(a, a) * Vec4Dot(b, b));
    if (denom < 0.001f)
        return 0.0f;
    float ratio = Vec4Dot(a, b) / denom;
    ratio = ratio >= -1.0f ? MinOf(ratio, 1.0f) : -1.0f;
    return ACosF(ratio);
}

/** asymptote (bx/bxutil.h) for a vector. */
inline void asymptote(t4Vector& newVal, t4Vector& lastVal, const t4vect& target, float smoothness)
{
    newVal = lastVal * smoothness + target * (1.0f - smoothness);
    lastVal = newVal;
}

/** tQuaternion::invert, in the form calcPose has. */
inline tQuaternion inverse(const tQuaternion& q)
{
    tQuaternion r(q.w, -q.x, -q.y, -q.z);
    return r;
}

/** Makes m the rotation by angle about axis. */
inline void setRotation(t4Matrix& m, const t4vect& axis, float angle)
{
    float s, c;
    sinCos(&s, &c, angle);
    float t = 1.0f - c;
    float x = axis.x, y = axis.y, z = axis.z;
    float tx = t * x, ty = t * y, tz = t * z;
    float sx = s * x, sy = s * y, sz = s * z;
    m.row[0].x = tx * x + c;
    m.row[1].x = tx * y + sz;
    m.row[2].x = tx * z - sy;
    m.row[0].y = ty * x - sz;
    m.row[1].y = ty * y + c;
    m.row[2].y = ty * z + sx;
    m.row[0].z = tz * x + sy;
    m.row[1].z = tz * y - sx;
    m.row[2].z = tz * z + c;
    m.row[3].x = 0.0f;
    m.row[3].y = 0.0f;
    m.row[3].z = 0.0f;
    m.row[0].w = 0.0f;
    m.row[1].w = 0.0f;
    m.row[2].w = 0.0f;
    m.row[3].w = 1.0f;
}

/** Turns m by angle about axis, before m's own rotation; its position stays. */
inline void preRotate(t4Matrix& m, const t4vect& axis, float angle)
{
    t4Matrix me;
    Mat4CopySetReorderVolatile(&me, &m);
    t4Vector off = me.row[3];
    me.row[3] = t4vect_Origin;
    setRotation(m, axis, angle);
    m.row[3] = off;
    m *= me;
}

#endif /* CAMERA_CAMERAMATH_H */
