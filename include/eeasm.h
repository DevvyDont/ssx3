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

#endif /* EEASM_H */
