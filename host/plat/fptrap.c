// Host platform layer: SSX3_FPTRAP, an opt-in floating-point trap on the game's threads. Never compiled by the PS2
// build.
//
// The EE FPU and VU0 have no Inf / NaN and never trap: x / 0 gives +-FLT_MAX, sqrt of a negative takes |x|, cvt.w.s
// saturates. The host compiles the same C with SSE scalar float and IEEE results (tools/pc/host_compile.py), so a
// game site that relies on the EE's answers silently gets Inf / NaN / 0x80000000 instead. This switch finds those
// sites (docs/port/RIDER.md, "The FP trap switch"):
//
//   SSX3_FPTRAP=1        traps invalid operations (0/0, Inf - Inf, sqrt(-x), out-of-range cvttss2si, NaN compares
//                        with comiss) and divisions by zero; =2 adds overflow; =3 adds underflow and denormal
//                        operands too (where the EE's flush to zero would give a different result)
//   SSX3_FPTRAP_MAX=N    logs the first N distinct sites in full (default 64); later hits are only counted
//   SSX3_FPTRAP_ABORT=1  stops the process at the first trap, after logging it
//
// Each EE thread unmasks the exceptions in its own MXCSR at its start (FpTrapThreadInit from eekernel.c), the main
// thread in this module's constructor. A trap logs the faulting EIP, the instruction bytes, the MXCSR flags, the low
// lanes of xmm0-7 and a frame-pointer backtrace (the game is built -O0, so every game frame has one), then masks the
// exceptions in the trapped context and single-steps the instruction (EFLAGS.TF), so it completes with the IEEE default
// result, and unmasks them again in the step after it. Symbolize the addresses with
// `llvm-symbolizer --obj=ssx3_host` (Linux) or the .exe's map. At exit a summary lists every site with its count.
// Off (the default), nothing is installed and MXCSR keeps its masked default.
//
// Round AV4 (docs/port/ANTIVIRUS.md section 10): a development aid. A release (SSX3_RELEASE_BUILD) leaves it out: no switch, no
// handler, and the two functions of fptrap.h do nothing.

#define _GNU_SOURCE        // REG_EIP / REG_EBP / REG_EFL
#include "fptrap.h"

#ifdef SSX3_RELEASE_BUILD

void FpTrapThreadInit(void)
{
}

unsigned int FpTrapUnmasked(void)
{
    return 0;
}

#else

#include "hostlog.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32
#include <signal.h>
#include <ucontext.h>
#include <unistd.h>
#else
#include <windows.h>
#endif

#define MXCSR_FLAGS 0x3Fu            // IE DE ZE OE UE PE
#define MXCSR_MASK_SHIFT 7           // mask bit = flag bit << 7
#define EFLAGS_TF 0x100u
#define FPTRAP_MAX_SITES 512

/** One faulting instruction address and how often it trapped. */
typedef struct {
    unsigned int eip;
    unsigned int count;
    unsigned int flags;             // the MXCSR flags of its first trap
} FpSite;

static unsigned int gEnable;        // the MXCSR flag bits to trap (0: switch off)
static unsigned int gMaxLog = 64;
static int gAbort;
static FpSite gSites[FPTRAP_MAX_SITES];
static int gNumSites;
static unsigned int gTraps;
static volatile int gLock;
static __thread int tStepping;      // this thread single-steps a masked instruction

static unsigned int ReadMxcsr(void)
{
    unsigned int v;
    __asm__ __volatile__("stmxcsr %0" : "=m"(v));
    return v;
}

static void WriteMxcsr(unsigned int v)
{
    __asm__ __volatile__("ldmxcsr %0" : : "m"(v));
}

void FpTrapThreadInit(void)
{
    if (gEnable)
        WriteMxcsr((ReadMxcsr() & ~MXCSR_FLAGS) & ~(gEnable << MXCSR_MASK_SHIFT));
}

unsigned int FpTrapUnmasked(void)
{
    return gEnable << MXCSR_MASK_SHIFT;
}

/** "IE ZE ..." for the flag bits in @p flags. */
static void FlagNames(unsigned int flags, char* out, size_t n)
{
    static const char* const kNames[6] = { "IE", "DE", "ZE", "OE", "UE", "PE" };
    size_t len = 0;
    int i;

    out[0] = 0;
    for (i = 0; i < 6; i++)
        if (flags & (1u << i))
            len += (size_t)snprintf(out + len, n > len ? n - len : 0, "%s%s", len ? " " : "", kNames[i]);
}

/** Writes @p s to stderr without stdio's buffer (the trap can hit inside a stdio call). */
static void Emit(const char* s)
{
#ifndef _WIN32
    size_t n = strlen(s);
    while (n) {
        ssize_t w = write(2, s, n);
        if (w <= 0)
            break;
        s += w;
        n -= (size_t)w;
    }
#else
    fputs(s, stderr);
    fflush(stderr);
#endif
}

/**
 * Records one trap at @p eip and logs it when its site is new (up to SSX3_FPTRAP_MAX sites).
 *
 * @param eip  the faulting instruction
 * @param ebp  the faulting frame's EBP (the backtrace starts there)
 * @param mxcsr  the trapped context's MXCSR
 * @param xmm  the context's xmm0-7 (16 bytes each), or NULL
 */
static void Record(unsigned int eip, unsigned int ebp, unsigned int mxcsr, const unsigned char* xmm)
{
    char line[1024];
    char names[32];
    unsigned int flags = mxcsr & MXCSR_FLAGS & gEnable;
    int i, site = -1, isNew = 0;
    size_t len;

    while (__sync_lock_test_and_set(&gLock, 1))
        ;
    gTraps++;
    for (i = 0; i < gNumSites; i++)
        if (gSites[i].eip == eip) {
            site = i;
            break;
        }
    if (site < 0 && gNumSites < FPTRAP_MAX_SITES) {
        site = gNumSites++;
        gSites[site].eip = eip;
        gSites[site].flags = flags;
        isNew = 1;
    }
    if (site >= 0)
        gSites[site].count++;
    __sync_lock_release(&gLock);
    if (!isNew || (unsigned int)site >= gMaxLog)
        return;

    FlagNames(flags, names, sizeof names);
    len = (size_t)snprintf(line, sizeof line, "[fptrap] site %d eip 0x%08x %s mxcsr %08x code", site, eip, names,
                           mxcsr);
    for (i = 0; i < 8; i++)
        len += (size_t)snprintf(line + len, sizeof line - len, " %02x", ((const unsigned char*)(uintptr_t)eip)[i]);
    if (xmm) {
        len += (size_t)snprintf(line + len, sizeof line - len, " xmm");
        for (i = 0; i < 8; i++) {
            float lo;
            memcpy(&lo, xmm + 16 * i, 4);
            len += (size_t)snprintf(line + len, sizeof line - len, " %g", (double)lo);
        }
    }
    // frame-pointer chain: [ebp] = caller's ebp, [ebp + 4] = return address (sanity-checked steps up the stack)
    len += (size_t)snprintf(line + len, sizeof line - len, " bt");
    for (i = 0; i < 10 && ebp; i++) {
        unsigned int next = ((const unsigned int*)(uintptr_t)ebp)[0];
        unsigned int ret = ((const unsigned int*)(uintptr_t)ebp)[1];
        len += (size_t)snprintf(line + len, sizeof line - len, " 0x%08x", ret);
        if (next <= ebp || next - ebp > 0x100000u)
            break;
        ebp = next;
    }
    snprintf(line + (len < sizeof line - 2 ? len : sizeof line - 2), 2, "\n");
    Emit(line);
}

static void Summary(void)
{
    char line[128];
    char names[32];
    int i;

    snprintf(line, sizeof line, "[fptrap] summary: %u traps at %d sites\n", gTraps, gNumSites);
    Emit(line);
    for (i = 0; i < gNumSites; i++) {
        FlagNames(gSites[i].flags, names, sizeof names);
        snprintf(line, sizeof line, "[fptrap]   site %d eip 0x%08x count %u %s\n", i, gSites[i].eip, gSites[i].count,
                 names);
        Emit(line);
    }
}

#ifndef _WIN32

// The i386 signal frame's FPU state in FXSR form (the kernel's struct _fpstate_32): the fsave part, status / magic
// (0x0000 = FXSR data follows), then the FXSAVE image from _fxsr_env on (MXCSR at +24, xmm0 at +160 of it).
#define FPSTATE_MAGIC_OFF 110
#define FPSTATE_MXCSR_OFF 136
#define FPSTATE_XMM_OFF 272

static struct sigaction gOldFpe;
static struct sigaction gOldTrap;
static struct sigaction gOldTerm;

static void Chain(struct sigaction* old, int sig, siginfo_t* si, void* uc)
{
    if (old->sa_flags & SA_SIGINFO) {
        if (old->sa_sigaction) {
            old->sa_sigaction(sig, si, uc);
            return;
        }
    } else if (old->sa_handler != SIG_DFL && old->sa_handler != SIG_IGN) {
        old->sa_handler(sig);
        return;
    }
    signal(sig, SIG_DFL);
}

static void OnFpe(int sig, siginfo_t* si, void* ucv)
{
    ucontext_t* uc = ucv;
    unsigned char* fp = (unsigned char*)uc->uc_mcontext.fpregs;
    unsigned int* mxcsr;

    if (!gEnable || !fp || *(unsigned short*)(fp + FPSTATE_MAGIC_OFF) != 0) {
        Chain(&gOldFpe, sig, si, ucv);      // not an SSE trap of ours (an integer division, or no FXSR image)
        return;
    }
    mxcsr = (unsigned int*)(fp + FPSTATE_MXCSR_OFF);
    if (!(*mxcsr & MXCSR_FLAGS & gEnable)) {
        Chain(&gOldFpe, sig, si, ucv);
        return;
    }
    Record((unsigned int)uc->uc_mcontext.gregs[REG_EIP], (unsigned int)uc->uc_mcontext.gregs[REG_EBP], *mxcsr,
           fp + FPSTATE_XMM_OFF);
    if (gAbort) {
        Summary();
        signal(SIGABRT, SIG_DFL);
        abort();
    }
    *mxcsr = (*mxcsr & ~MXCSR_FLAGS) | (gEnable << MXCSR_MASK_SHIFT);
    uc->uc_mcontext.gregs[REG_EFL] |= EFLAGS_TF;
    tStepping = 1;
}

static void OnTrap(int sig, siginfo_t* si, void* ucv)
{
    ucontext_t* uc = ucv;
    unsigned char* fp = (unsigned char*)uc->uc_mcontext.fpregs;

    if (!tStepping) {
        Chain(&gOldTrap, sig, si, ucv);      // hwmap's register traps single-step too
        return;
    }
    tStepping = 0;
    uc->uc_mcontext.gregs[REG_EFL] &= ~EFLAGS_TF;
    if (fp) {
        unsigned int* mxcsr = (unsigned int*)(fp + FPSTATE_MXCSR_OFF);
        *mxcsr = (*mxcsr & ~MXCSR_FLAGS) & ~(gEnable << MXCSR_MASK_SHIFT);
    }
}

/** SIGTERM (timeout runs): the summary, then hwmap's handler (its counts, then the default action). */
static void OnTerm(int sig, siginfo_t* si, void* ucv)
{
    Summary();
    Chain(&gOldTerm, sig, si, ucv);
}

static void InstallHandlers(void)
{
    struct sigaction sa;

    memset(&sa, 0, sizeof sa);
    sa.sa_flags = SA_SIGINFO | SA_NODEFER;
    sa.sa_sigaction = OnFpe;
    sigaction(SIGFPE, &sa, &gOldFpe);
    sa.sa_sigaction = OnTrap;
    sigaction(SIGTRAP, &sa, &gOldTrap);
    sa.sa_flags = SA_SIGINFO;
    sa.sa_sigaction = OnTerm;
    sigaction(SIGTERM, &sa, &gOldTerm);
}

#else /* _WIN32 */

// x86 CONTEXT.ExtendedRegisters is the FXSAVE image: MXCSR at +24, xmm0 at +160.
#define FXSAVE_MXCSR_OFF 24
#define FXSAVE_XMM_OFF 160

static LONG WINAPI FpVeh(EXCEPTION_POINTERS* ep)
{
    EXCEPTION_RECORD* er = ep->ExceptionRecord;
    CONTEXT* cx = ep->ContextRecord;
    unsigned int* mxcsr = (unsigned int*)(cx->ExtendedRegisters + FXSAVE_MXCSR_OFF);

    if (er->ExceptionCode == EXCEPTION_SINGLE_STEP && tStepping) {
        tStepping = 0;
        cx->EFlags &= ~EFLAGS_TF;
        *mxcsr = (*mxcsr & ~MXCSR_FLAGS) & ~(gEnable << MXCSR_MASK_SHIFT);
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (er->ExceptionCode != 0xC00002B4u && er->ExceptionCode != 0xC00002B5u)   // STATUS_FLOAT_MULTIPLE_FAULTS / TRAPS
        return EXCEPTION_CONTINUE_SEARCH;
    if (!(cx->ContextFlags & CONTEXT_EXTENDED_REGISTERS & ~CONTEXT_i386) || !(*mxcsr & MXCSR_FLAGS & gEnable))
        return EXCEPTION_CONTINUE_SEARCH;
    Record((unsigned int)cx->Eip, (unsigned int)cx->Ebp, *mxcsr, cx->ExtendedRegisters + FXSAVE_XMM_OFF);
    if (gAbort) {
        Summary();
        return EXCEPTION_CONTINUE_SEARCH;    // the crash reporter takes it
    }
    *mxcsr = (*mxcsr & ~MXCSR_FLAGS) | (gEnable << MXCSR_MASK_SHIFT);
    cx->EFlags |= EFLAGS_TF;
    tStepping = 1;
    return EXCEPTION_CONTINUE_EXECUTION;
}

static void InstallHandlers(void)
{
    AddVectoredExceptionHandler(1, FpVeh);   // after hwmap's (constructor 101): first in the chain
}

#endif /* _WIN32 */

/** Reads the switch, installs the handlers (after hwmap's, which they chain to) and arms the main thread. */
__attribute__((constructor(103))) static void FpTrapInit(void)
{
    const char* e = getenv("SSX3_FPTRAP");
    int level = e ? atoi(e) : 0;

    if (level <= 0)
        return;
    gEnable = 0x1u | 0x4u | (level >= 2 ? 0x8u : 0u) | (level >= 3 ? 0x12u : 0u);    // IE ZE (OE) (DE UE)
    e = getenv("SSX3_FPTRAP_MAX");
    if (e && atoi(e) > 0)
        gMaxLog = (unsigned int)atoi(e);
    e = getenv("SSX3_FPTRAP_ABORT");
    gAbort = e && atoi(e) > 0;
    InstallHandlers();
    atexit(Summary);
    FpTrapThreadInit();
    HostLog("fptrap", "SSX3_FPTRAP=%d: trapping %s%s%s on the game's threads%s", level, "invalid, divide by zero",
            level >= 2 ? ", overflow" : "", level >= 3 ? ", underflow, denormal operands" : "",
            gAbort ? " (abort at the first)" : "");
}

#endif /* SSX3_RELEASE_BUILD */
