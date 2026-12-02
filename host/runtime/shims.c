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
#include <string.h>

// ---- fp-bit soft-float, GOFAST names (libgcc: src/seg/seg_312310.c, seg_313F58.c) ----------------------------------
// The host's SSE2 arithmetic is IEEE double with round to nearest even, as fp-bit's is. The conversions to integers
// spell out fp-bit's saturation, which a C cast leaves undefined.

/** dpadd: a + b. */
double dpadd(double a, double b)
{
    return a + b;
}

/** dpsub: a - b. */
double dpsub(double a, double b)
{
    return a - b;
}

/** dpmul: a * b. */
double dpmul(double a, double b)
{
    return a * b;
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

/** dptofp (df_to_sf): double to float, rounding to nearest even. */
float dptofp(double d)
{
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

/** fptodp (sf_to_df): float to double, exactly. */
double fptodp(float f)
{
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

typedef void (*CtorFn)(void);

/**
 * The retail constructor table (asm data, emitted from the user's ELF into hostdata): word 0 is the count (or -1 for
 * a null-terminated list), then one `__sti__` / `func_X__FPv` static initializer per unit. The entries' argument is
 * not read, so calling them with none is safe.
 */
extern CtorFn __CTOR_LIST__[];

/**
 * __main: runs the game's static constructors once, as libgcc2's __main / __do_global_ctors do on the PS2: last
 * entry to first, no atexit registration. main() (src/bx/ps2main.cpp) calls it first. The host C runtime only runs
 * clang's own initializers, so this walk is still needed.
 */
void __main(void)
{
    static int initialized;
    unsigned long count;
    unsigned long i;

    if (initialized)
        return;
    initialized = 1;
    count = (unsigned long)__CTOR_LIST__[0];
    if (count == (unsigned long)-1)
        for (count = 0; __CTOR_LIST__[count + 1] != 0; count++)
            ;
    for (i = count; i >= 1; i--)
        __CTOR_LIST__[i]();
}
