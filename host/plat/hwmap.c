// Host platform layer: the EE's fixed hardware address windows (plat/core). Boot scaffolding.
//
// The game reads and writes the EE's memory-mapped hardware at fixed addresses: DMA channel / INTC / timer / VIF /
// GIF registers, VU micro and data memory, the GS privileged registers, and the 16 KB scratchpad RAM. On the host
// each window is zeroed read-write memory mapped at its PS2 address before any constructor of the game runs, so the
// scratchpad is ordinary RAM at 0x70000000 and a poll of an idle status register reads zero.
//
// Registers that must behave (a DMA start bit that has to clear, a timer that counts, a GS status a loop waits on)
// sit on trapped pages: a write (and on the timer pages a read too) faults, the handler unprotects the page and
// single-steps the faulting instruction (EFLAGS.TF), and the SIGTRAP after it applies the register's behaviour
// (eedevices.c) and protects the page again. No instruction is decoded. Each behaviour is the minimum an init or a
// poll needs (BOOT.md); there is no VIF / GIF / GS command emulation. Windows can do the same with a vectored
// exception handler and the trap flag.
//
// This is boot scaffolding: the users of this hardware (cPS2GraphicsMan, RealCore TIMER_, the DMA helpers) move to
// EA's platform seams (a null or real graphics manager, a host TIMER_), and the trap layer stays as a logging safety
// net. Every trapped access is counted per register; HwDumpCounts prints the counts at exit, on SIGUSR1, and on
// SIGTERM / SIGINT / SIGABRT and a crash (then the process ends as the signal says): the inventory of the hardware
// the host still touches. Faults outside the trapped pages go to the previous handler (a crash reporter, or the
// default action); they are never swallowed.
//
// Windows (notes/port/WIN32.md): the same layer on a vectored exception handler (an access violation, then
// EXCEPTION_SINGLE_STEP after the trap flag), the windows from VirtualAlloc, and the counts at exit or on the SSX3_CTL
// control file (eekernel.c). The handler also emulates the EE mirrors of memory Windows cannot alias (mem.c,
// HwMirrorRange): the image's .data / .bss, the game arena (a section of the image) and the host stacks.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#define _GNU_SOURCE

#include "hwmap.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#include <sys/syscall.h>
#include <execinfo.h>
#include <ucontext.h>
#include <unistd.h>
#endif

/** One fixed EE address window. */
typedef struct HwWindow {
    unsigned int base;      // the PS2 physical address (page aligned)
    unsigned int size;      // bytes (whole pages)
    const char* what;
} HwWindow;

// The windows (EE User's Manual, memory map). Uncached / accelerated mirrors (0x20000000, 0x30000000) are not
// mapped: no crash has shown the game using them on host memory yet.
static const HwWindow kHwWindows[] = {
    { 0x10000000u, 0x10000u, "EE registers (timers, IPU, GIF, VIF, FIFOs, DMAC, INTC, SIF)" },
    { 0x11000000u, 0x10000u, "VU0 / VU1 micro and data memory" },
    { 0x12000000u, 0x2000u, "GS privileged registers" },
    { 0x70000000u, 0x4000u, "scratchpad RAM" },
};

#define PAGE 4096u
#define MAX_TRAPPED 24
#define EFLAGS_TF 0x100
#define PF_WRITE 2              // x86 page-fault error code: the access was a write

typedef struct HwTrap {
    unsigned int page;
    int reads;
    HwPrepare prepare;
    HwWritten written;
    unsigned int* readCount;    // per 32-bit register: PAGE / 4 counters each
    unsigned int* writeCount;
    unsigned int* firstPc;      // the first instruction that touched each register (the inventory's "who")
    const char** names;
} HwTrap;

static HwTrap gTraps[MAX_TRAPPED];
static int gTrapCount;
#ifndef _WIN32
static struct sigaction gOldSegv, gOldTrap, gOldTerm, gOldInt, gOldAbrt;
#else
static void MirrorDump(void);
#endif

// The access being single-stepped on this thread (at most two pages: an unaligned access can cross).
static __thread HwTrap* tStep[2];
static __thread int tStepWrite[2];
static __thread unsigned int tStepAddr[2];
static __thread unsigned char tBefore[2][PAGE];

static HwTrap* TrapFor(unsigned int addr)
{
    int i;
    for (i = 0; i < gTrapCount; i++)
        if (addr - gTraps[i].page < PAGE)
            return &gTraps[i];
    return NULL;
}

static void Protect(HwTrap* t)
{
#ifdef _WIN32
    DWORD old;
    VirtualProtect((void*)(unsigned long)t->page, PAGE, t->reads ? PAGE_NOACCESS : PAGE_READONLY, &old);
#else
    mprotect((void*)(unsigned long)t->page, PAGE, t->reads ? PROT_NONE : PROT_READ);
#endif
}

static void Unprotect(HwTrap* t)
{
#ifdef _WIN32
    DWORD old;
    VirtualProtect((void*)(unsigned long)t->page, PAGE, PAGE_READWRITE, &old);
#else
    mprotect((void*)(unsigned long)t->page, PAGE, PROT_READ | PROT_WRITE);
#endif
}

void HwTrapPage(unsigned int page, int reads, HwPrepare prepare, HwWritten written)
{
    HwTrap* t;
    if (gTrapCount == MAX_TRAPPED)
        abort();
    t = &gTraps[gTrapCount++];
    t->page = page;
    t->reads = reads;
    t->prepare = prepare;
    t->written = written;
    t->readCount = calloc(PAGE / 4, sizeof(unsigned int));
    t->writeCount = calloc(PAGE / 4, sizeof(unsigned int));
    t->firstPc = calloc(PAGE / 4, sizeof(unsigned int));
    t->names = calloc(PAGE / 4, sizeof(const char*));
    Protect(t);
}

void HwNameRegister(unsigned int addr, const char* name)
{
    HwTrap* t = TrapFor(addr);
    if (t)
        t->names[(addr - t->page) / 4] = name;
}

uint32_t HwRead32(unsigned int addr)
{
    HwTrap* t = TrapFor(addr);
    uint32_t v;
    if (t && t->reads && t != tStep[0] && t != tStep[1]) {
        Unprotect(t);
        v = *(volatile uint32_t*)(unsigned long)addr;
        Protect(t);
        return v;
    }
    return *(volatile uint32_t*)(unsigned long)addr;
}

void HwWrite32(unsigned int addr, uint32_t value)
{
    HwTrap* t = TrapFor(addr);
    if (t && t != tStep[0] && t != tStep[1]) {
        Unprotect(t);
        *(volatile uint32_t*)(unsigned long)addr = value;
        Protect(t);
        return;
    }
    *(volatile uint32_t*)(unsigned long)addr = value;
}

// ---- the access counts (syscall-only output: it also runs from signal handlers) --------------------------------

static void Out(const char* s)
{
#ifdef _WIN32
    DWORD n;
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), s, (DWORD)strlen(s), &n, NULL);
#else
    syscall(SYS_write, 2, s, strlen(s));
#endif
}

static char* Hex(char* p, unsigned int v, int digits)
{
    int k;
    for (k = (digits - 1) * 4; k >= 0; k -= 4)
        *p++ = "0123456789ABCDEF"[(v >> k) & 15];
    return p;
}

static char* Dec(char* p, unsigned int v)
{
    char tmp[12];
    int n = 0;
    do {
        tmp[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n)
        *p++ = tmp[--n];
    return p;
}

void HwDumpCounts(void)
{
    static volatile int busy;
    int i, r;
    if (__sync_lock_test_and_set(&busy, 1))     // another thread is dumping (a signal sent to the process twice)
        return;
    Out("[hw] trapped register accesses (reads / writes, the first instruction):\n");
    for (i = 0; i < gTrapCount; i++) {
        HwTrap* t = &gTraps[i];
        for (r = 0; r < (int)(PAGE / 4); r++) {
            char line[112], *p = line;
            if (!t->readCount[r] && !t->writeCount[r])
                continue;
            p = Hex(memcpy(p, "[hw]   0x", 9) + 9, t->page + (unsigned int)r * 4, 8);
            *p++ = ' ';
            if (t->names[r]) {
                size_t n = strlen(t->names[r]);
                memcpy(p, t->names[r], n > 24 ? 24 : n);
                p += n > 24 ? 24 : n;
            }
            *p++ = ' ';
            p = Dec(p, t->readCount[r]);
            *p++ = ' ';
            *p++ = '/';
            *p++ = ' ';
            p = Dec(p, t->writeCount[r]);
            p = Hex(memcpy(p, " at 0x", 6) + 6, t->firstPc[r], 8);
            *p++ = '\n';
            *p = 0;
            Out(line);
        }
    }
#ifdef _WIN32
    MirrorDump();
#endif
    __sync_lock_release(&busy);
}

// ---- the fault / single-step handlers ----------------------------------------------------------------------------

/**
 * A fault at @p addr: when it is on a trapped page (and not one this instruction already steps), counts it, opens the
 * page, runs the prepare hook and arms the single step -> 1; else 0 (not ours).
 */
static int TrapFault(unsigned int addr, int write, unsigned int pc)
{
    HwTrap* t = TrapFor(addr);
    int slot = tStep[0] ? 1 : 0;

    if (!t || t == tStep[0] || (slot == 1 && tStep[1]))
        return 0;
    if (write)
        t->writeCount[(addr - t->page) / 4]++;
    else
        t->readCount[(addr - t->page) / 4]++;
    if (!t->firstPc[(addr - t->page) / 4])
        t->firstPc[(addr - t->page) / 4] = pc;
    Unprotect(t);
    tStep[slot] = t;
    if (t->prepare)
        t->prepare(t->page);
    memcpy(tBefore[slot], (void*)(unsigned long)t->page, PAGE);
    tStepWrite[slot] = write;
    tStepAddr[slot] = addr;
    return 1;
}

/** After the single step: the written hooks, and the pages closed again -> 0 when no step was armed (not ours). */
static int TrapStepDone(void)
{
    int slot;

    if (!tStep[0])
        return 0;
    for (slot = 0; slot < 2; slot++) {
        HwTrap* t = tStep[slot];
        if (!t)
            continue;
        if (t->written && tStepWrite[slot])
            t->written(tStepAddr[slot], tBefore[slot]);
        Protect(t);
        tStep[slot] = NULL;
    }
    return 1;
}

#ifndef _WIN32
static void Chain(struct sigaction* old, int sig, siginfo_t* si, void* uc)
{
    if ((old->sa_flags & SA_SIGINFO) && old->sa_sigaction) {
        old->sa_sigaction(sig, si, uc);
        return;
    }
    if (old->sa_handler == SIG_IGN)
        return;
    if (old->sa_handler != SIG_DFL) {
        old->sa_handler(sig);
        return;
    }
    signal(sig, SIG_DFL);           // the default action: a fault re-executes and dies, a raise() is raised again
    if (sig != SIGSEGV)
        raise(sig);
}

/**
 * A fault the traps do not take (round N11): its address, the faulting instruction and a backtrace to stderr, so a
 * Linux soak's crash names its code (addr2line -f -e ssx3_host EIP); the Windows build writes its crash report.
 */
static void FaultReport(int sig, unsigned int addr, unsigned int eip)
{
    char line[128];
    void* frames[24];
    int n = snprintf(line, sizeof line, "[crash] signal %d: address 0x%08x, instruction 0x%08x; backtrace:\n", sig,
                     addr, eip);
    if (n > 0 && write(2, line, (size_t)n) < 0)
        return;
    n = backtrace(frames, 24);
    backtrace_symbols_fd(frames, n, 2);
}

static void OnSegv(int sig, siginfo_t* si, void* ucv)
{
    ucontext_t* uc = ucv;
    unsigned int addr = (unsigned int)(unsigned long)si->si_addr;
    int write = (uc->uc_mcontext.gregs[REG_ERR] & PF_WRITE) != 0;

    if (!TrapFault(addr, write, (unsigned int)uc->uc_mcontext.gregs[REG_EIP])) {
        HwDumpCounts();
        FaultReport(sig, addr, (unsigned int)uc->uc_mcontext.gregs[REG_EIP]);
        Chain(&gOldSegv, sig, si, ucv);
        return;
    }
    uc->uc_mcontext.gregs[REG_EFL] |= EFLAGS_TF;
}

static void OnTrap(int sig, siginfo_t* si, void* ucv)
{
    ucontext_t* uc = ucv;

    if (!tStep[0]) {
        Chain(&gOldTrap, sig, si, ucv);
        return;
    }
    uc->uc_mcontext.gregs[REG_EFL] &= ~EFLAGS_TF;
    TrapStepDone();
}

static void OnEnd(int sig, siginfo_t* si, void* uc)
{
    HwDumpCounts();
    if (sig == SIGUSR1)
        return;
    Chain(sig == SIGTERM ? &gOldTerm : sig == SIGINT ? &gOldInt : &gOldAbrt, sig, si, uc);
}

/**
 * Maps every window before anything else runs (constructor priority 101, the first one clang allows for user code;
 * the game's own static constructors run later, from main's __main), installs the trap handlers and the register
 * behaviours. A window that cannot be placed at its address stops the process: the game would fault on it anyway.
 */
__attribute__((constructor(101))) static void HwMapWindows(void)
{
    struct sigaction sa;
    unsigned int i;

    for (i = 0; i < sizeof kHwWindows / sizeof kHwWindows[0]; i++) {
        const HwWindow* w = &kHwWindows[i];
        void* want = (void*)(unsigned long)w->base;
        void* got = mmap(want, w->size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE,
                         -1, 0);
        if (got != want) {
            fprintf(stderr, "hwmap: cannot map %s at 0x%08X (+0x%X): %s\n", w->what, w->base, w->size,
                    got == MAP_FAILED ? strerror(errno) : "placed elsewhere (kernel without MAP_FIXED_NOREPLACE?)");
            fflush(stderr);
            abort();
        }
    }
    memset(&sa, 0, sizeof sa);
    sa.sa_flags = SA_SIGINFO | SA_NODEFER;
    sa.sa_sigaction = OnSegv;
    sigaction(SIGSEGV, &sa, &gOldSegv);
    sa.sa_sigaction = OnTrap;
    sigaction(SIGTRAP, &sa, &gOldTrap);
    sa.sa_flags = SA_SIGINFO;
    sa.sa_sigaction = OnEnd;
    sigaction(SIGTERM, &sa, &gOldTerm);
    sigaction(SIGINT, &sa, &gOldInt);
    sigaction(SIGABRT, &sa, &gOldAbrt);
    sigaction(SIGUSR1, &sa, NULL);
    atexit(HwDumpCounts);
    EeDevicesInstall();
}

#else /* _WIN32 */

// ---- Windows: the EE mirrors of memory that cannot be aliased ------------------------------------------------------
// The image's pages (.data / .bss, and the game arena: mem.c's .arena section) and the host thread stacks cannot be
// mapped twice, so their mirrors (address | 0x20000000 or | 0x30000000) sit in ranges mem.c reserves (HwMirrorRange)
// and are emulated: a fault on a mirror page commits it, copies the real page in, single-steps the instruction there,
// copies the bytes it changed back, and closes the page again. Counted per page (up to MAX_MIRROR_PAGES pages).

#define MAX_MIRROR_RANGES 8
#define MAX_MIRROR_PAGES 4096

static unsigned int gMirLo[MAX_MIRROR_RANGES], gMirHi[MAX_MIRROR_RANGES];
static int gMirCount;
static unsigned int gMirPage[MAX_MIRROR_PAGES], gMirReads[MAX_MIRROR_PAGES], gMirWrites[MAX_MIRROR_PAGES];
static unsigned int gMirPc[MAX_MIRROR_PAGES];
static volatile LONG gMirSeen;

static __thread unsigned int tMir[2];                 // the mirror pages this instruction steps (0: none)
static __thread unsigned char tMirBefore[2][PAGE];

void HwMirrorRange(unsigned int lo, unsigned int hi)
{
    if (gMirCount < MAX_MIRROR_RANGES) {
        gMirLo[gMirCount] = lo;
        gMirHi[gMirCount++] = hi;
    }
}

static void MirrorCount(unsigned int page, int write, unsigned int pc)
{
    unsigned int k, h = (page >> 12) % MAX_MIRROR_PAGES;
    for (k = 0; k < MAX_MIRROR_PAGES; k++, h = (h + 1) % MAX_MIRROR_PAGES) {
        if (gMirPage[h] == page || (!gMirPage[h] && InterlockedCompareExchange((volatile LONG*)&gMirPage[h],
                                                                                (LONG)page, 0) == 0)) {
            if (gMirPage[h] != page)
                continue;
            if (write)
                gMirWrites[h]++;
            else
                gMirReads[h]++;
            if (!gMirPc[h])
                gMirPc[h] = pc;
            return;
        }
    }
}

/** A fault at @p addr in a reserved mirror range whose real page is readable: arm the emulation -> 1. */
static int MirrorFault(unsigned int addr, int write, unsigned int pc)
{
    unsigned int page = addr & ~(PAGE - 1), real = page & ~0x30000000u;
    MEMORY_BASIC_INFORMATION mi;
    int i, slot = tMir[0] ? 1 : 0;

    for (i = 0; i < gMirCount && !(addr >= gMirLo[i] && addr < gMirHi[i]); i++)
        ;
    if (i == gMirCount || page == tMir[0] || (slot == 1 && tMir[1]))
        return 0;
    if (!VirtualQuery((void*)(unsigned long)real, &mi, sizeof mi) || mi.State != MEM_COMMIT ||
        (mi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) || !mi.Protect)
        return 0;
    if (!VirtualAlloc((void*)(unsigned long)page, PAGE, MEM_COMMIT, PAGE_READWRITE))
        return 0;
    memcpy((void*)(unsigned long)page, (void*)(unsigned long)real, PAGE);
    memcpy(tMirBefore[slot], (void*)(unsigned long)page, PAGE);
    tMir[slot] = page;
    if (!InterlockedExchange(&gMirSeen, 1)) {
        char line[112];
        snprintf(line, sizeof line, "[hw] first EE mirror access to unaliased memory: 0x%08X at 0x%08X "
                 "(emulated; counts at exit)\n", addr, pc);
        Out(line);
    }
    MirrorCount(page, write, pc);
    return 1;
}

static int MirrorStepDone(void)
{
    int slot, any = 0;
    for (slot = 0; slot < 2; slot++) {
        unsigned char* m = (unsigned char*)(unsigned long)tMir[slot];
        unsigned char* r;
        unsigned int k;
        DWORD old;
        if (!m)
            continue;
        r = (unsigned char*)((unsigned long)tMir[slot] & ~0x30000000ul);
        for (k = 0; k < PAGE; k++)
            if (m[k] != tMirBefore[slot][k])
                r[k] = m[k];
        VirtualProtect(m, PAGE, PAGE_NOACCESS, &old);
        tMir[slot] = 0;
        any = 1;
    }
    return any;
}

static void MirrorDump(void)
{
    unsigned int h;
    char line[96];
    for (h = 0; h < MAX_MIRROR_PAGES; h++) {
        if (!gMirPage[h])
            continue;
        snprintf(line, sizeof line, "[hw]   mirror page 0x%08X %u / %u at 0x%08X\n", gMirPage[h], gMirReads[h],
                 gMirWrites[h], gMirPc[h]);
        Out(line);
    }
}

static LONG CALLBACK HwVeh(EXCEPTION_POINTERS* ep)
{
    EXCEPTION_RECORD* er = ep->ExceptionRecord;
    CONTEXT* cx = ep->ContextRecord;

    if (er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && er->NumberParameters >= 2) {
        unsigned int addr = (unsigned int)er->ExceptionInformation[1];
        int write = er->ExceptionInformation[0] == 1;
        if (TrapFault(addr, write, (unsigned int)cx->Eip) || MirrorFault(addr, write, (unsigned int)cx->Eip)) {
            cx->EFlags |= EFLAGS_TF;
            return EXCEPTION_CONTINUE_EXECUTION;
        }
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (er->ExceptionCode == EXCEPTION_SINGLE_STEP && (tStep[0] || tMir[0])) {
        cx->EFlags &= ~EFLAGS_TF;
        TrapStepDone();
        MirrorStepDone();
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

/** Windows: the windows from VirtualAlloc at their PS2 addresses, the handler first in the vectored chain. */
__attribute__((constructor(101))) static void HwMapWindows(void)
{
    unsigned int i;

    for (i = 0; i < sizeof kHwWindows / sizeof kHwWindows[0]; i++) {
        const HwWindow* w = &kHwWindows[i];
        void* want = (void*)(unsigned long)w->base;
        void* got = VirtualAlloc(want, w->size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        if (got != want) {
            fprintf(stderr, "hwmap: cannot map %s at 0x%08X (+0x%X): error %lu\n", w->what, w->base, w->size,
                    (unsigned long)GetLastError());
            fflush(stderr);
            abort();
        }
    }
    AddVectoredExceptionHandler(1, HwVeh);
    atexit(HwDumpCounts);
    EeDevicesInstall();
}

#endif /* _WIN32 */
