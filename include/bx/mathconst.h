#ifndef BX_MATHCONST_H
#define BX_MATHCONST_H

// Constant vectors and matrices: origin, axes, identity.

#include "bx/math3d.h"

extern char t3mat_Identity[];
extern t3Vector t3vect_Zero;
extern t4Matrix t4mat_Identity;

inline void t4Matrix::setIdentity() { Mat4CopySetReorderVolatile(this, &t4mat_Identity); }

#endif // BX_MATHCONST_H
