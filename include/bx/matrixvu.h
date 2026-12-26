#ifndef BX_MATRIXVU_H
#define BX_MATRIXVU_H

#include "bx/math3d.h"

// A matrix that is copied by the vector unit, as EA's t4Matrix is everywhere. Ours is a plain struct, because its other
// users match without it; the functions that need the copies use this one.
struct t4MatrixVU : t4Matrix {
    t4MatrixVU() {}
    t4MatrixVU(const t4MatrixVU& m) { Mat4CopyVolatile(this, &m); }
    t4MatrixVU(const t4Matrix& m) { Mat4CopyVolatile(this, &m); }
    t4MatrixVU& operator=(const t4MatrixVU& m)
    {
        Mat4CopyVolatile(this, &m);
        return *this;
    }

    t4MatrixVU& operator=(const t4Matrix& m)
    {
        Mat4CopyVolatile(this, &m);
        return *this;
    }

    // Copies, as EA's are; t4Matrix's return references.
    t4Vector getXAxis() const { return t4Vector(row[0]); }
    t4Vector getYAxis() const { return t4Vector(row[1]); }
    t4Vector getZAxis() const { return t4Vector(row[2]); }
    t4Vector getOffset() const { return t4Vector(row[3]); }

    t4Vector operator*(const t4vect& v) const { return t4Matrix::operator*(v); }
    // b, then this.
    t4MatrixVU(const t4Matrix& a, const t4Matrix& b) { Mat4MulVolatile(this, &a, &b); }
    t4MatrixVU operator*(const t4MatrixVU& b) const { return t4MatrixVU(*this, b); }

    // What it did, after a scaling along each axis.
    t4MatrixVU scale(const t4vect& s) const
    {
        t4MatrixVU result;
        Mat4ScaleRowsSetReorderVolatile(&result, this, s);
        return result;
    }

    void setRotation(const t4vect& axis, float angle, const t4vect& offset)
    {
        float s;
        float c;
        fSinCos(angle, s, c);
        float t = 1.0f - c;
        float tx = t * axis.x;
        float ty = t * axis.y;
        float tz = t * axis.z;
        float sx = s * axis.x;
        float sy = s * axis.y;
        float sz = s * axis.z;
        row[3].x = 0.0f;
        row[3].y = 0.0f;
        row[3].z = 0.0f;
        row[3].w = 1.0f;
        row[3] = offset;
        row[0].w = 0.0f;
        row[1].w = 0.0f;
        row[2].w = 0.0f;
        row[0].x = tx * axis.x + c;
        row[1].x = tx * axis.y + sz;
        row[2].x = tx * axis.z - sy;
        row[0].y = ty * axis.x - sz;
        row[1].y = ty * axis.y + c;
        row[2].y = ty * axis.z + sx;
        row[0].z = tz * axis.x + sy;
        row[1].z = tz * axis.y - sx;
        row[2].z = tz * axis.z + c;
    }

    // Turns it about an axis of the space it is in, where it is: after what it did before, but for its offset.
    void preRotate(const t4vect& axis, float angle)
    {
        t4MatrixVU old = *this;
        t4Vector offset = old.row[3];
        old.row[3] = t4vect_Origin;
        setRotation(axis, angle, offset);
        *this *= old;
    }

    // The inverse, if the matrix only turns and moves.
    void transposeInverse()
    {
        float f;
        f = row[0].y;
        row[0].y = row[1].x;
        row[1].x = f;
        f = row[0].z;
        row[0].z = row[2].x;
        row[2].x = f;
        f = row[1].z;
        row[1].z = row[2].y;
        row[2].y = f;
        t4Vector offset = -getOffset();
        offset.w = 0.0f;
        offset = *this * offset;
        offset.w = 1.0f;
        row[3] = offset;
    }
};

#endif /* BX_MATRIXVU_H */
