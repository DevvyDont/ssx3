#ifndef EEASM_H
#define EEASM_H

// EE_INLINE_ASM: 1 when the compiler is the game's own, g++ 2.95 (the PS2 build), and 0 for every other compiler
// (clang: the readability scorer and the host port).
//
// PORT: g++ 2.95 can only reproduce some retail instruction sequences from inline asm (VU0 macro-mode math, single
// FPU instructions). Helpers holding such asm test this macro: the asm for the PS2 build, plain C doing the same math
// everywhere else. include/vu0.h and include/eefpu.h hold the shared helpers; a unit's own copy typed with the unit's
// local types tests it in place.
#if defined(__GNUC__) && __GNUC__ < 3 && !defined(__clang__)
#define EE_INLINE_ASM 1
#else
#define EE_INLINE_ASM 0
#endif

// EE_SLLV(x, n): x << n for a 32-bit x by the EE's rule for a variable shift (sllv / srlv / srav): only the count's
// low 5 bits count, so EE_SLLV(1, 33) == 2.
// PORT: C leaves a count of 32 or more undefined, and clang -O2 deletes code that must reach one: a loop over 64
// bits that shifts by its counter lost the rest of its body (be/beintmission.cpp: the collectibles' count was never
// stored on the PC). The PS2 build keeps the plain shift (the same instructions).
#if EE_INLINE_ASM
#define EE_SLLV(x, n) ((x) << (n))
#else
#define EE_SLLV(x, n) ((x) << ((n) & 31))
#endif

#endif /* EEASM_H */
