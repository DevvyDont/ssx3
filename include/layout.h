#ifndef LAYOUT_H
#define LAYOUT_H

// Compile-time checks that a struct field sits at the offset the target binary uses.
// A wrong offset fails the build with "size of array `check_T_f' is negative".
//
//   CHECK_OFFSET(cRider, mMetrix, 0x790);
//   CHECK_SIZE(cGame, 0x22C);
//
// The offsets are the PS2 (32-bit pointer) layout. A 64-bit port defines
// DECOMP_NO_LAYOUT_CHECKS, since pointer fields change size there.
//
// The 32-bit host build (-DHOST, clang) keeps the checks for every type except polymorphic classes: g++ 2.95 puts
// the vptr after the first polymorphic class's own data, clang at offset 0, and the host build uses clang's layout
// with real virtual calls (notes/port/PLATFORM.md, risk 1). Plain structs, including the records read from disc
// files, must still match the retail layout there.
#ifndef DECOMP_NO_LAYOUT_CHECKS
#if defined(HOST) && defined(__clang__) && defined(__cplusplus)
#define DECOMP_LAYOUT_OK(T, ok) (__is_polymorphic(T) || (ok))
#else
#define DECOMP_LAYOUT_OK(T, ok) (ok)
#endif
#define DECOMP_OFFSETOF(T, f) ((unsigned int)&((T*)0)->f)
#define CHECK_OFFSET(T, f, off) \
    typedef char check_##T##_##f[DECOMP_LAYOUT_OK(T, DECOMP_OFFSETOF(T, f) == (off)) ? 1 : -1]
#define CHECK_SIZE(T, n) typedef char check_##T##_size[DECOMP_LAYOUT_OK(T, sizeof(T) == (n)) ? 1 : -1]
#else
#define CHECK_OFFSET(T, f, off)
#define CHECK_SIZE(T, n)
#endif

#endif /* LAYOUT_H */
