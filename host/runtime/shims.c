// Host runtime shims: the 16 runtime names the game calls directly whose PS2 definitions live in units the host
// drops (libgcc's fp-bit soft-float, g++ 2.95's RTTI, newlib, libgcc2's __main). notes/port/HOST_LINK.md lists them
// as category (d); each keeps the contract of the PS2 function (the C in src/seg/seg_312310.c, seg_313F58.c,
// seg_315B68_tinfo.cpp, seg_316FB8.c and seg_2FE810.c documents those).
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
//
// Signatures. The PS2 passes and returns a double in one 64-bit GPR, so callers there could declare these names
// with any 64-bit type. On i386 a double comes back in x87 st(0) and an int / int64_t in eax / edx:eax, so a caller
// whose declaration disagrees with the canonical one below reads the wrong register (and leaves st(0) on the x87
// stack). notes/port/HOST_LINK_STEP1.md lists those callers; they need their declarations fixed, not a shim.
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <string.h>

// ---- fp-bit soft-float, GOFAST names (libgcc: src/seg/seg_312310.c, seg_313F58.c) ----------------------------------
// The host's SSE2 arithmetic is IEEE double with round to nearest even, as fp-bit's is. The conversions to integers
// spell out fp-bit's saturation, which a C cast leaves undefined.

// NaNs: fp-bit keeps a NaN operand's raw fraction and sets its quiet bit (as SSE does), but it negates dpsub's second
// operand first, gives a NaN product the xor of the signs, and an invalid operation (inf - inf, 0 * inf) returns its
// nan(): the positive quiet NaN, where SSE returns the negative one.

static uint64_t DoubleBits(double d)
{
    uint64_t bits;
    memcpy(&bits, &d, sizeof bits);
    return bits;
}

static double DoubleFromBits(uint64_t bits)
{
    double d;
    memcpy(&d, &bits, sizeof d);
    return d;
}

static const uint64_t kDoubleSign = 0x8000000000000000ull;
static const uint64_t kDoubleQuietNaN = 0x7FF8000000000000ull;   // fp-bit's nan(), packed

/** fp-bit's NaN result for operand @p nan: quiet, with sign @p negative. */
static double NaNWithSign(double nan, int negative)
{
    uint64_t bits = (DoubleBits(nan) | kDoubleQuietNaN) & ~kDoubleSign;
    return DoubleFromBits(negative ? bits | kDoubleSign : bits);
}

/** @p result, or fp-bit's nan() when the operation made a NaN from two non-NaN operands. */
static double InvalidToFpBitNaN(double result)
{
    return result != result ? DoubleFromBits(kDoubleQuietNaN) : result;
}

/** dpadd: a + b. */
double dpadd(double a, double b)
{
    if (a != a)
        return NaNWithSign(a, DoubleBits(a) >> 63);
    if (b != b)
        return NaNWithSign(b, DoubleBits(b) >> 63);
    return InvalidToFpBitNaN(a + b);
}

/** dpsub: a - b, as fp-bit's a + (-b). */
double dpsub(double a, double b)
{
    if (a != a)
        return NaNWithSign(a, DoubleBits(a) >> 63);
    if (b != b)
        return NaNWithSign(b, !(DoubleBits(b) >> 63));
    return InvalidToFpBitNaN(a - b);
}

/** dpmul: a * b. */
double dpmul(double a, double b)
{
    int negative = (int)((DoubleBits(a) ^ DoubleBits(b)) >> 63);
    if (a != a)
        return NaNWithSign(a, negative);
    if (b != b)
        return NaNWithSign(b, negative);
    return InvalidToFpBitNaN(a * b);
}

/** dpcmp (fp-bit's compare / __fpcmp_parts): -1, 0 or 1; 1 when either operand is a NaN; +0 equals -0. */
int dpcmp(double a, double b)
{
    if (a != a || b != b)
        return 1;
    if (a < b)
        return -1;
    return a > b;
}

/**
 * dptofp (df_to_sf): double to float, rounding to nearest even. A NaN keeps its sign and its fraction shifted right 30
 * (F_D_BITOFF), with fp-bit's float QUIET_NAN (0x100000, not IEEE's 0x400000) set: the quiet NaN gives 0x7FB00000.
 * On i386 a float returns in x87 st(0), whose load sets IEEE's quiet bit: the caller then reads 0x7FF00000.
 */
float dptofp(double d)
{
    if (d != d) {
        uint64_t bits = DoubleBits(d);
        uint32_t fbits = (uint32_t)(bits >> 32) & 0x80000000u;
        float f;
        fbits |= 0x7F800000u | ((((uint32_t)(bits >> 30) & 0x3FFFFFu) | 0x100000u) & 0x7FFFFFu);
        memcpy(&f, &fbits, sizeof f);
        return f;
    }
    return (float)d;
}

/** dptoli (df_to_si): truncates toward zero; NaN gives 0; |d| >= 2^31 (and infinities) saturate by sign. */
int dptoli(double d)
{
    if (d != d)
        return 0;
    if (d >= 2147483648.0)
        return INT_MAX;
    if (d <= -2147483648.0)
        return INT_MIN;
    return (int)d;
}

/** dptoul (df_to_usi): truncates; NaN and every negative value give 0; d >= 2^32 (and +infinity) give 0xFFFFFFFF. */
unsigned int dptoul(double d)
{
    if (!(d > 0.0))
        return 0;
    if (d >= 4294967296.0)
        return 0xFFFFFFFFu;
    return (unsigned int)d;
}

/** litodp (si_to_df): a 32-bit int to double, exactly. */
double litodp(int x)
{
    return (double)x;
}

/**
 * fptodp (sf_to_df): float to double, exactly. A NaN keeps its sign and its fraction shifted left 30 (F_D_BITOFF, one
 * more than IEEE's 29; the top bit falls off), with the quiet bit set.
 */
double fptodp(float f)
{
    if (f != f) {
        uint32_t fbits;
        memcpy(&fbits, &f, sizeof fbits);
        return DoubleFromBits(((uint64_t)(fbits & 0x80000000u) << 32) | 0x7FF0000000000000ull |
                              ((((uint64_t)(fbits & 0x7FFFFFu) << 30) | 0x8000000000000ull) & 0xFFFFFFFFFFFFFull));
    }
    return (double)f;
}

/** fptoui (sf_to_usi): truncates; NaN and every negative value give 0; f >= 2^32 (and +infinity) give 0xFFFFFFFF. */
unsigned int fptoui(float f)
{
    if (!(f > 0.0f))
        return 0;
    if (f >= 4294967296.0f)
        return 0xFFFFFFFFu;
    return (unsigned int)f;
}

// ---- g++ 2.95 RTTI (src/seg/seg_315B68_tinfo.cpp) ------------------------------------------------------------------
// The RCMP movie classes still build g++ 2.95 type descriptors on first use (__tf<Class> in src/seg/seg_32F020.c):
// `if (__ti<Class> == 0) __rtti_user(&__ti<Class>, name)`. 2.95 constructs a __user_type_info (vptr, name) or a
// __si_type_info (vptr, name, base) in place. On the host nothing reads these descriptors but that zero test (the 2.95
// EH and dynamic_cast runtime is dropped), so the shims store a marker in place of the vptr, then the name and base.

struct HostTypeInfo295 {
    const void* vptr;           // marker: kUserTypeInfoTag or kSiTypeInfoTag (2.95: the type_info vtable)
    const char* name;           // the 2.95-mangled class name
    const void* base;           // __si_type_info only: the base class's descriptor
};

static const char kUserTypeInfoTag[] = "g++ 2.95 __user_type_info (host)";
static const char kSiTypeInfoTag[] = "g++ 2.95 __si_type_info (host)";

/** __rtti_user: builds a class descriptor with no bases at @p addr. */
void __rtti_user(void* addr, const char* name)
{
    struct HostTypeInfo295* ti = (struct HostTypeInfo295*)addr;
    ti->vptr = kUserTypeInfoTag;
    ti->name = name;
}

/** __rtti_si: builds a single-inheritance class descriptor at @p addr, with base @p base. */
void __rtti_si(void* addr, const char* name, const void* base)
{
    struct HostTypeInfo295* ti = (struct HostTypeInfo295*)addr;
    ti->vptr = kSiTypeInfoTag;
    ti->name = name;
    ti->base = base;
}

// Their storage: retail zero-initialized .sbss / .bss words (8 bytes each, 12 for the __si one) that gen_hostdata
// drops with the other 2.95 typeinfo. Weak, so a later hostdata that keeps them wins without a clash.
__attribute__((weak)) struct HostTypeInfo295 __tiQ24RCMP5CODEC;
__attribute__((weak)) struct HostTypeInfo295 __tiQ24RCMP7DECODER;
__attribute__((weak)) struct HostTypeInfo295 __tiQ24RCMP11RCMP_SYSTEM;
__attribute__((weak)) struct HostTypeInfo295 __ti23PS2_SONY_CODEC_INTERNAL;

// ---- newlib (src/seg/seg_316FB8.c) ---------------------------------------------------------------------------------

/** __errno: the address of errno. The game's newlib functions are the host libc's, so it is the host's errno. */
int* __errno(void)
{
    return &errno;
}

/**
 * func_0041605C, newlib's memcpy (the EE's 16-byte lq / sq version): copies @p n bytes forward and returns @p dst.
 * Implemented as memmove: equal for disjoint buffers and for dst <= src; only an overlap with dst > src differs
 * (retail smears, memcpy is undefined there).
 */
void* func_0041605C(void* dst, const void* src, unsigned int n)
{
    return memmove(dst, src, n);
}

/** func_0041610C, newlib's memmove: copies @p n bytes, overlap allowed, and returns @p dst. */
void* func_0041610C(void* dst, const void* src, unsigned int n)
{
    return memmove(dst, src, n);
}

// ---- libgcc2 (src/seg/seg_2FE810.c) --------------------------------------------------------------------------------

/**
 * crt0's frame-info constructor (retail func_001001D0 + 8, the last __CTOR_LIST__ entry, so the first one __main
 * runs): it registers crt_ehFrameTable with g++ 2.95's unwinder. The host C runtime registers the host's own unwind
 * tables and hostdata drops crt_ehFrameTable, so there is nothing to do. gen_hostdata points the entry here
 * (HOST_CODE_WORDS); without it the entry is the raw retail address.
 */
void crt0_registerEhFrames(void)
{
}

typedef void (*CtorFn)(void);

/**
 * The retail constructor table (asm data, emitted from the user's ELF into hostdata): word 0 is the count (or -1 for
 * a null-terminated list), then one `__sti__` / `func_X__FPv` static initializer per unit. The entries' argument is
 * not read, so calling them with none is safe.
 *
 * Windows: `__CTOR_LIST__` is the MinGW linker's own list (clang's constructors: host/'s and the game units' C++
 * initializers), which the C runtime's __main walks; this __main replaces that one, so it walks both, the linker's
 * first (on Linux .init_array runs those before main). The retail table is `ee_CTOR_LIST__` there
 * (host_win32.coff_asm renames it).
 */
#ifdef _WIN32
extern CtorFn __CTOR_LIST__[];
extern CtorFn ee_CTOR_LIST__[];
#else
extern CtorFn __CTOR_LIST__[];
#define ee_CTOR_LIST__ __CTOR_LIST__
#endif

/** Runs a libgcc-style constructor list: last entry to first; word 0 is the count or -1 (null-terminated). */
static void RunCtorList(CtorFn* list)
{
    unsigned long count = (unsigned long)list[0];
    unsigned long i;

    if (count == (unsigned long)-1)
        for (count = 0; list[count + 1] != 0; count++)
            ;
    for (i = count; i >= 1; i--)
        list[i]();
}

/**
 * __main: runs the game's static constructors once, as libgcc2's __main / __do_global_ctors do on the PS2: last
 * entry to first, no atexit registration. main() (src/bx/ps2main.cpp) calls it first. The host C runtime only runs
 * clang's own initializers, so this walk is still needed.
 */
void __main(void)
{
    static int initialized;

    if (initialized)
        return;
    initialized = 1;
#ifdef _WIN32
    RunCtorList(__CTOR_LIST__);
#endif
    RunCtorList(ee_CTOR_LIST__);
}
