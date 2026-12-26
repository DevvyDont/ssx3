#ifndef BX_MATH3D_H
#define BX_MATH3D_H

// EA's vectors, quaternions, matrices and poses. Names, constructors and operators are EA's own; where each comes from:
// docs/classes/math3d.md.
//
//   pos + velocity * dt      += -= *= /=      all four components at a time
//   Vec4Length(v)  Vec4Dot(a, b)  Vec4Normalize(v)  Vec3Cross(a, b)
//   matrix * v               the vector through the matrix
//   quat.xform(v)            the vector turned by the rotation; a * b is rotation a after rotation b
//   AxisAngle(axis, angle)   the rotation by angle (radians) about a unit axis
//
// On the PS2 the arithmetic runs on the vector unit (vu0.h); elsewhere it is plain C.

#include "eefpu.h"
#include "layout.h"
#include "minmax.h"

struct t4Vector;
struct t4Matrix;

// The plain four floats. Arrays and matrix rows are t4vect: it has no constructor to run for each element.
struct t4vect {
    float x, y, z, w;

    t4Vector operator+(const t4vect& b) const;
    t4Vector operator-(const t4vect& b) const;
    t4Vector operator*(float s) const;
    t4Vector operator/(float s) const;
    t4Vector operator-() const;
    t4Vector scale(const t4vect& s) const;      // component by component
    void clear();
    void operator+=(const t4vect& b);
    void operator-=(const t4vect& b);
    void operator*=(float s);
    void operator/=(float s);
    float& X() { return x; }
    float& Y() { return y; }
    float& Z() { return z; }
    float& W() { return w; }
    const float& operator[](int i) const { return (&x)[i]; }
    bool operator==(const t4vect& b) const
    {
        return (*this)[0] == b[0] && (*this)[1] == b[1] && (*this)[2] == b[2] && (*this)[3] == b[3];
    }
    bool operator!=(const t4vect& b) const
    {
        return (*this)[0] != b[0] || (*this)[1] != b[1] || (*this)[2] != b[2] || (*this)[3] != b[3];
    }
} __attribute__((aligned(16)));

struct t3Vector;

// The plain three floats, with EA's operators: ~v is the length, !v the unit vector, a * b the dot and a % b the cross
// product.
struct t3vect {
    float x, y, z;

    float operator~() const { return SqrtF(x * x + y * y + z * z); }
    t3Vector operator!() const;
    t3Vector operator-() const;
    t3Vector operator+(const t3vect& b) const;
    t3Vector operator-(const t3vect& b) const;
    t3Vector operator*(float s) const;
    t3Vector operator/(float s) const;
    float operator*(const t3vect& b) const { return x * b.x + y * b.y + z * b.z; }
    t3Vector operator%(const t3vect& b) const;
    bool operator==(const t3vect& b) const { return x == b.x && y == b.y && z == b.z; }
};

struct t3Vector : t3vect {
    t3Vector() {}
    t3Vector(float ix, float iy, float iz) { x = ix; y = iy; z = iz; }
    t3Vector(const t3vect& v) { x = v.x; y = v.y; z = v.z; }
    explicit t3Vector(const t4vect& v) { x = v.x; y = v.y; z = v.z; }
};

inline t3Vector t3vect::operator-() const { return t3Vector(-x, -y, -z); }
inline t3Vector t3vect::operator+(const t3vect& b) const { return t3Vector(x + b.x, y + b.y, z + b.z); }
inline t3Vector t3vect::operator-(const t3vect& b) const { return t3Vector(x - b.x, y - b.y, z - b.z); }
inline t3Vector t3vect::operator*(float s) const { return t3Vector(x * s, y * s, z * s); }

inline t3Vector t3vect::operator/(float s) const
{
    float k = 1.0f / s;
    return t3Vector(x * k, y * k, z * k);
}

inline t3Vector t3vect::operator%(const t3vect& b) const
{
    return t3Vector(y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x);
}

/** The unit vector; the zero vector stays as it is. */
inline t3Vector t3vect::operator!() const
{
    float length = ~*this;
    if (length != 0.0f) return *this / length;
    return *this;
}

struct t2Vector {
    float x, y;

    float& X() { return x; }
    float& Y() { return y; }
    float X() const { return x; }
    float Y() const { return y; }
    float& operator[](int i) { return (&x)[i]; }
    t2Vector() {}
    t2Vector(float ix, float iy) { X() = ix; Y() = iy; }
    explicit t2Vector(const t4vect& v) { x = v.x; y = v.y; }

    float operator~() const { return SqrtF(x * x + y * y); }        // the length, as t3vect's
    t2Vector operator/(float s) const
    {
        float k = 1.0f / s;
        return t2Vector(x * k, y * k);
    }
    t2Vector operator!() const
    {
        float length = ~*this;
        if (length != 0.0f) return *this / length;
        return t2Vector(x, y);
    }
    t2Vector operator+(const t2Vector& b) const { return t2Vector(x + b.x, y + b.y); }
    t2Vector operator-(const t2Vector& b) const { return t2Vector(x - b.x, y - b.y); }
    t2Vector operator*(float k) const { return t2Vector(x * k, y * k); }
    void operator+=(const t2Vector& b) { x += b.x; y += b.y; }
    void operator*=(float k) { x *= k; y *= k; }
};

// w is 1 in a position and 0 in a direction.
struct t4Vector : t4vect {
    t4Vector() {}
    t4Vector(float ix, float iy, float iz, float iw) { x = ix; y = iy; z = iz; w = iw; }
    t4Vector(const t3Vector& v, const float& iw) { x = v.x; y = v.y; z = v.z; w = iw; }
    t4Vector(const t2Vector& v, const float& iz, const float& iw) { x = v.x; y = v.y; z = iz; w = iw; }
    explicit t4Vector(const t3vect& v) { x = v.x; y = v.y; z = v.z; w = 0.0f; }     // a direction
    t4Vector(const t4vect& v) : t4vect(v) {}

    void setXYZ(const t3vect& v) { x = v.x; y = v.y; z = v.z; }     // (name ours)
};

// A rotation: x, y, z are the axis times the sine of half the angle, w is the cosine.
struct tQuaternion : t4vect {
    tQuaternion() {}
    tQuaternion(float is, float ix, float iy, float iz) { w = is; x = ix; y = iy; z = iz; }
    tQuaternion(const t4vect& v) : t4vect(v) {}

    tQuaternion operator*(const t4vect& b) const;
    void operator*=(const t4vect& b);
    void setAxisAngle(const t4vect& axis, float angle);
    void rotate(const t4vect& axis, float angle);       // applied first, before this rotation
    t4Vector xform(const t4vect& v) const;
    t4Vector invxform(const t4vect& v) const;               // xform the other way round
    tQuaternion invert() const;
    void prerotate(const t4vect& axis, float angle);        // applied last, after this rotation
    void prerotateto(const t4vect& from, const t4vect& to); // the turn that takes one direction to the other, last

    // The directions the rotation gives the axes.
    t4Vector getXAxis() const;
    t4Vector getYAxis() const;
    t4Vector getZAxis() const;
    void getAngleAxis(float& angle, t4Vector& axis) const;
};

// The rows of an object's transform are its side, front and up directions and its position.
struct t4Matrix {
    t4vect row[4];

    const t4Vector& getXAxis() const { return static_cast<const t4Vector&>(row[0]); }
    const t4Vector& getYAxis() const { return static_cast<const t4Vector&>(row[1]); }
    const t4Vector& getZAxis() const { return static_cast<const t4Vector&>(row[2]); }
    const t4Vector& getOffset() const { return static_cast<const t4Vector&>(row[3]); }
    t4Vector operator*(const t4vect& v) const;

    void setIdentity();                             // (bx/mathconst.h)
    // Each applies first, before what the matrix did: m.translate(v) moves by v in the space m transforms from.
    void operator*=(const t4Matrix& b);
    void rotate(const t4vect& axis, float angle);
    void translate(const t4vect& offset);
};

struct t3Matrix {
    float m[9];     // by rows: m[3 * row + column]

    t4Vector operator*(const t4vect& v) const;      // keeps v's w
};

inline t4Vector t3Matrix::operator*(const t4vect& v) const
{
    t4Vector r;
    float x = v.x;
    float y = v.y;
    float z = v.z;
    r.x = m[0] * x + m[3] * y + m[6] * z;
    r.y = m[1] * x + m[4] * y + m[7] * z;
    r.z = m[2] * x + m[5] * y + m[8] * z;
    r.w = v.w;
    return r;
}

// Where something is and how it is turned.
struct tPose {
    t4Vector P;
    tQuaternion Q;

    static const tPose Identity __asm__("tPose_Identity");

    tPose() {}
    tPose(const t4Vector& p, const tQuaternion& q) : P(p), Q(q) {}
    tPose(const t4Matrix& mat);

    tPose invert() const;
    bool operator==(const tPose& b) const { return Q == b.Q && P == b.P; }
    t4Vector xform(const t4vect& p) const;              // a point given in the pose's own space
    void matrix(t4Matrix& mat) const;
    void translate(const t4vect& offset);               // by an offset given in the pose's own space
    void rotate(const t4vect& axis, float angle);       // about an axis given in the pose's own space
    tPose operator*(const tPose& b) const;      // b, given relative to this pose, in the space of this pose
};

CHECK_SIZE(t2Vector, 0x8);
CHECK_SIZE(t3Vector, 0xC);
CHECK_SIZE(t4Vector, 0x10);
CHECK_SIZE(tQuaternion, 0x10);
CHECK_SIZE(t3Matrix, 0x24);
CHECK_SIZE(t4Matrix, 0x40);
CHECK_OFFSET(tPose, Q, 0x10);
CHECK_SIZE(tPose, 0x20);

extern const t4Vector t4vect_Zero;
extern const t4Vector t4vect_Origin;      // (0, 0, 0, 1)
extern const t4Vector t4vect_XAxis;
extern const t4Vector t4vect_YAxis;
extern const t4Vector t4vect_ZAxis;
extern tQuaternion tquat_Identity;

// The sine and cosine of an angle in radians. The definition (bx/math3d.cpp) takes the two results first, as sinCos;
// EA's order, the angle first, is the same call in the PS2's registers.
extern "C" void sinCos(float* sinOut, float* cosOut, float angle) __asm__("fSinCos");
#ifdef HOST
inline void fSinCos(float angle, float& sinOut, float& cosOut) { sinCos(&sinOut, &cosOut, angle); }
#else
extern "C" void fSinCos(float angle, float& sinOut, float& cosOut);
#endif /* HOST */
// The same through an inline function: the rotation matrices need this form for retail's code.
inline void SinCos(float angle, float& sinOut, float& cosOut) { sinCos(&sinOut, &cosOut, angle); }

extern "C" float func_0031C128(float x);        // the arcsine
extern "C" float fSin(float x);
extern "C" void tquat_prerotateto(t4Vector* quat, const t4Vector* from, const t4Vector* to);

/** The rotation by @p angle radians about the unit vector @p axis. */
static inline tQuaternion AxisAngle(const t4vect& axis, float angle)
{
    float s, c;
    fSinCos(angle * 0.5f, s, c);
    return tQuaternion(c, s * axis.x, s * axis.y, s * axis.z);
}

#include "vu0.h"        // the bodies of the arithmetic

#endif /* BX_MATH3D_H */
