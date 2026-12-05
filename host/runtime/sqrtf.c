// host/runtime/sqrtf.c: sqrtf for the game and the host (online N0b, notes/online/DETERMINISM.md).
//
// The PS2 has no sqrtf function: the EE compiler emits the FPU's sqrt.s for it. The host's game C still calls sqrtf,
// which glibc implements with SSE's sqrtss and mingw-w64's static library with the x87's fsqrt; both are correctly
// rounded, but the determinism audit (tools/port/determinism_audit.py) allows no x87 arithmetic in what the game
// calls. This one is sqrtss, the IEEE square root, correctly rounded on every x86 CPU: the same result everywhere.
// It interposes the C library's for the whole executable (the host's and pc/'s callers too).
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).

/**
 * The square root of @p x, correctly rounded (SSE sqrtss: IEEE 754, the current rounding mode, round to nearest).
 *
 * @param x  the operand (a negative one gives the default NaN; errno is not set)
 * @return its square root
 */
float sqrtf(float x)
{
    float r;
    __asm__("sqrtss %1, %0" : "=x"(r) : "x"(x));
    return r;
}
