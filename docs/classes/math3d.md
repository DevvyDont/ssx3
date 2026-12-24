# bx/math3d: vectors, quaternions, matrices, poses

The code: include/bx/math3d.h (the types), include/vu0.h (the arithmetic), src/bx/math3d.cpp.

## Where the names come from

- **The July 2003 preview's mangled names** give the types: `setVelocity__6cRiderRC8t4Vector`,
  `setSize__8cUIThingRC8t3Vector`, `setTileUV__7cUIIconG8t2Vector`, `setOrientation__13cSimpleCameraRC11tQuaternion`,
  `setOrientationOffset__14cRiderAnimBaseRC5tPose`, `IsInBox__C19cWorldIntersectTypeRC6t3vectT1` (the plain base types
  are EA's too). Its assert strings give the path, ../source/bx/math3d.h.
- **SSX On Tour's debug information** gives the rest: `struct t4Vector : t4vect`, the constructors (a quaternion's takes
  the scalar first), `t4Vector t4vect::operator+(const t4vect&) const` and the other operators, `tQuaternion::xform`,
  `invert`, `tPose {t4Vector P; tQuaternion Q;}`, `t4mat::getXAxis` .. `getOffset`.
- EA wrote `~v` for the length, `!v` for the normalised vector, `a * b` for the dot and `a % b` for the cross product.
  We keep names for those: Vec4Length, Vec4Normalize, Vec4Dot, Vec3Cross.
- Ours: the member names x, y, z, w (EA has accessor functions over a union), `row` in t4Matrix, `AxisAngle` (On Tour:
  `tquat::setAxisAngle`).

## How the retail code shows them

- With the constructors and the operators returning a t4Vector by value, the plain expression compiles to retail's code
  in almost every function. Before, about 120 private vector types and 400 private helpers did it.
- A t4Vector array runs a constructor loop. It leaves traces even when it does nothing (`li 7`, `li -1`). Retail has them
  for the members SphereTree::axis, cMeshAnimNode's four arrays, cSnowFall::mLastCameraPosition and
  cPunchFX::mSpritePos. It has none for a matrix's rows, for the bezier tables, and for the two corners passed to
  ClipBoundBox: those are t4vect.
- `t4Vector v = matrix.row[1]` makes one copy more than retail has; `matrix.getYAxis()` returns a reference to it.
- t2Vector's two-float constructor assigns through the accessors, so these stand before it: g++ 2.95 calls an inline
  function that it has not read yet.
- A copy goes through a quadword (`lq` / `sq`), so t4vect is aligned to 16 bytes. t3Vector is not (`ldl` / `ldr` + `lw`).
