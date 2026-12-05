// Host platform layer: the FP control-state guard (fpguard.h; round N0E, notes/online/ROLLBACK_HOST.md).
//
// Rollback and the server-paced timeline need every tick to compute the same bits on every machine (DESIGN.md §4.7),
// and the FP control state is per thread and changes results: MXCSR (SSE: the game's float math, -mfpmath=sse) and
// the x87 control word (the i386 ABI's float returns, libm). Both are set at startup and nothing in the game changes
// them, but a DLL that runs on an EE thread can: a graphics driver in Present, an overlay hook, an audio or input
// library. The guard compares the state at every baton handoff with the expected one:
// - MXCSR 0x1F80: every exception masked, round to nearest, no flush-to-zero or denormals-are-zero; minus the
//   exceptions SSX3_FPTRAP unmasks on purpose (fptrap.c);
// - x87 0x037F: every exception masked, 64-bit precision, round to nearest: glibc's default on Linux, and on Windows
//   the main thread's after mingw-w64's CRT (_fpreset: fninit); a Windows thread starts with 0x027F (53-bit), which
//   the guard raises to 0x037F on the thread's first check, so every EE thread agrees with Linux's.
// A difference is restored and logged once per thread and value (a burst of changes stays quiet after 16 lines).
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#include "fpguard.h"
#include "fptrap.h"
#include "hostlog.h"

#define MXCSR_EXPECTED 0x1F80u
#define MXCSR_CONTROL 0xFFC0u       // everything but the six sticky flags
#define X87_EXPECTED 0x037Fu
#define X87_CONTROL 0x0F3Fu         // masks, precision, rounding (bit 12, infinity control, is ignored since the 387)

static unsigned int gRestores;
static unsigned int gLogged;

/** The calling thread's MXCSR. */
static unsigned int ReadMxcsr(void)
{
    unsigned int v;
    __asm__ __volatile__("stmxcsr %0" : "=m"(v));
    return v;
}

/** The calling thread's x87 control word. */
static unsigned short ReadX87(void)
{
    unsigned short v;
    __asm__ __volatile__("fnstcw %0" : "=m"(v));
    return v;
}

void FpGuardCheck(void)
{
    static __thread unsigned int tLastMx, tLastCw;
    unsigned int mx = ReadMxcsr(), cw = ReadX87();
    unsigned int wantMx = MXCSR_EXPECTED & ~FpTrapUnmasked();
    if ((mx & MXCSR_CONTROL) == wantMx && (cw & X87_CONTROL) == (X87_EXPECTED & X87_CONTROL))
        return;
    gRestores++;
    if ((mx != tLastMx || cw != tLastCw) && gLogged < 16) {
        gLogged++;
        HostLog("fpguard", "FP control state changed on this EE thread: MXCSR %#06x (expected %#06x), x87 %#06x "
                "(expected %#06x): restored%s", mx & MXCSR_CONTROL, wantMx, cw, X87_EXPECTED,
                gLogged == 16 ? " (further changes are restored silently)" : "");
    }
    tLastMx = mx;
    tLastCw = cw;
    {
        unsigned int newMx = wantMx | (mx & ~MXCSR_CONTROL);       // the sticky flags stay
        unsigned short newCw = (unsigned short)((cw & ~X87_CONTROL) | X87_EXPECTED);
        __asm__ __volatile__("ldmxcsr %0" : : "m"(newMx));
        __asm__ __volatile__("fldcw %0" : : "m"(newCw));
    }
}

unsigned int FpGuardRestores(void)
{
    return gRestores;
}
