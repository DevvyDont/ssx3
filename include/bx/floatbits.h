#ifndef BX_FLOATBITS_H
#define BX_FLOATBITS_H

// IEEE single-precision bit patterns the code builds floats from (header and names ours).

// The bits of 1.0f (sign 0, exponent 127, mantissa 0): OR-ed onto 23 random mantissa bits, they make a float in
// [1, 2) (AIrandf, the particle, texture-flip and splash random floats); as the high word of a GS RGBAQ register
// value it is Q = 1.0f.
enum { kFloatOneBits = 0x3F800000 };

#ifdef __cplusplus
static inline int floatBits(float f) { return *(int*)&f; }
#endif

#endif
