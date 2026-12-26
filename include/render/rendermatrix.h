#ifndef RENDER_RENDERMATRIX_H
#define RENDER_RENDERMATRIX_H

#include "bx/math3d.h"
#include "vu0.h"

// EA's t4Matrix where it is copied or returned: its copies go through the vector unit's registers.
struct tRenderMatrix : t4Matrix {
    tRenderMatrix() {}
    tRenderMatrix(const t4Matrix& b) { Mat4CopyVolatile(*this, b); }
    tRenderMatrix(const tRenderMatrix& b) { Mat4CopyVolatile(*this, b); }
    tRenderMatrix& operator=(const tRenderMatrix& b)
    {
        Mat4CopyVolatile(*this, b);
        return *this;
    }
};

// (The asm stands here, not in Mat4MulVolatile: gcc takes the addresses in this order only from it.)
inline tRenderMatrix operator*(const t4Matrix& a, const t4Matrix& b)
{
    tRenderMatrix product;
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        :
        : "r"(&product), "r"(&a), "r"(&b)
        : "memory");
#else
    Mat4MulVolatile(&product, &a, &b);
#endif /* EE_INLINE_ASM */
    return product;
}

#endif // RENDER_RENDERMATRIX_H
