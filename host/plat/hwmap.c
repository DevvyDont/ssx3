// Host platform layer: the EE's fixed hardware address windows (plat/core). Boot scaffolding.
//
// The game reads and writes the EE's memory-mapped hardware at fixed addresses: DMA channel / INTC / timer / VIF /
// GIF registers, VU micro and data memory, the GS privileged registers, and the 16 KB scratchpad RAM. On the host
// each window is zeroed read-write memory mapped at its PS2 address before any constructor of the game runs, so the
// scratchpad is ordinary RAM at 0x70000000 and a poll of an idle status register reads zero.
//
// Round NOFAULT (docs/port/WIN32.md, "Hardware registers"): no code of the game that runs on the host reads or writes a
// register at its address any more: the functions that did have host versions (libtimer.c) that call eedevices.c, whose
// registers are ordinary memory. So the register windows (0x10000000, 0x12000000) are address space without access,
// and an access to one ends in the crash report, with the register's name (HwDescribe). A release does nothing else.
//
// The watch (development builds, SSX3_RELEASE_BUILD not defined; SSX3_HW_WATCH=0 turns it off, to run as a release
// does) is the net that finds an access nobody has replaced yet: the access faults, the handler opens the page with the
// registers' values, single-steps the instruction (EFLAGS.TF), applies the register's behaviour (eedevices.c) and
// closes the page. No instruction is decoded. Each is counted per register; HwDumpCounts prints the counts at exit, on
// SIGUSR1, and on SIGTERM / SIGINT / SIGABRT and a crash (then the process ends as the signal says): "no access" is
// the normal line, and tools/pc/classic_check.sh fails on any other. Faults elsewhere go to the previous handler (a
// crash reporter, or the default action); they are never swallowed.
//
// Windows (docs/port/WIN32.md): the windows from VirtualAlloc, the watch on a vectored exception handler (a release
// installs none here), the counts at exit or on the SSX3_CTL control file (eekernel.c). The watch also covers the EE
// mirrors of memory Windows cannot alias (mem.c, HwMirrorRange): the image's .data / .bss, the game arena (a section
// of the image) and the host stacks. The one user, the sound library's command buffer, has its plain address on the
// host (audio.c, HostSndCommandBuffer). In a release the mirrors are address space without access, like the registers.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#define _GNU_SOURCE

#include "hostlog.h"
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
    int registers;          // no memory: eedevices.c holds the registers (round NOFAULT)
    const char* what;
} HwWindow;

// The windows (EE User's Manual, memory map).
static const HwWindow kHwWindows[] = {
    { HW_REGS_BASE, HW_REGS_SIZE, 1, "EE registers (timers, IPU, GIF, VIF, FIFOs, DMAC, INTC, SIF)" },
    { 0x11000000u, 0x10000u, 0, "VU0 / VU1 micro and data memory" },
    { HW_GS_BASE, HW_GS_SIZE, 1, "GS privileged registers" },
    { 0x70000000u, 0x4000u, 0, "scratchpad RAM" },
};

#ifndef SSX3_RELEASE_BUILD
#define HW_WATCH 1              // the watch is compiled in (never in a release)
#endif

int HwDescribe(unsigned int addr, char* out, int size)
{
    char buf[16];
    const char* name;
    if (addr - HW_REGS_BASE < HW_REGS_SIZE || addr - HW_GS_BASE < HW_GS_SIZE) {
        name = EeRegName(addr, buf);
        snprintf(out, (size_t)size, "the EE hardware register 0x%08X%s%s, which has no host version", addr,
                 name ? " " : "", name ? name : "");
        return 1;
    }
    if (addr >= 0x20000000u && addr < 0x40000000u) {
        snprintf(out, (size_t)size, "0x%08X, in the range of the EE's uncached addresses (of 0x%08X, if it is one)",
                 addr, addr & 0x0FFFFFFFu);
        return 1;
    }
    return 0;
}

#ifndef _WIN32
static struct sigaction gOldSegv, gOldTerm, gOldInt, gOldAbrt;
#endif

#ifdef HW_WATCH

#define PAGE 4096u
#define MAX_TRAPPED ((HW_REGS_SIZE + HW_GS_SIZE) / PAGE)
#define EFLAGS_TF 0x100
#define PF_WRITE 2              // x86 page-fault error code: the access was a write

/** One watched page of registers. */
typedef struct HwTrap {
    unsigned int page;
    unsigned int readCount[PAGE / 4];   // per 32-bit register
    unsigned int writeCount[PAGE / 4];
    unsigned int firstPc[PAGE / 4];     // the first instruction that touched each register (the inventory's "who")
} HwTrap;

static HwTrap gTraps[MAX_TRAPPED];
static int gTrapCount;
static int gWatching;                   // the handler is installed
static volatile unsigned int gFaults, gSteps;   // what the handler took: faults, and single steps after them
#ifndef _WIN32
static struct sigaction gOldTrap;
#else
static void MirrorDump(void);
#endif

// The access being single-stepped on this thread (at most two pages: an unaligned access can cross).
static __thread HwTrap* tStep[2];
static __thread int tStepWrite[2];
static __thread unsigned int tStepAddr[2];

static HwTrap* TrapFor(unsigned int addr)
{
    int i;
    for (i = 0; i < gTrapCount; i++)
        if (addr - gTraps[i].page < PAGE)
            return &gTraps[i];
    return NULL;
}

/** Makes a register page accessible (for the step) or closes it again. */
static void OpenPage(unsigned int page, int open)
{
#ifdef _WIN32
    DWORD old;
    VirtualProtect((void*)(unsigned long)page, PAGE, open ? PAGE_READWRITE : PAGE_NOACCESS, &old);
#else
    mprotect((void*)(unsigned long)page, PAGE, open ? PROT_READ | PROT_WRITE : PROT_NONE);
#endif
}

/** Every register page is watched. */
static void WatchRegisters(void)
{
    unsigned int i, a;
    for (i = 0; i < sizeof kHwWindows / sizeof kHwWindows[0]; i++)
        for (a = 0; kHwWindows[i].registers && a < kHwWindows[i].size; a += PAGE)
            gTraps[gTrapCount++].page = kHwWindows[i].base + a;
}

static int WatchOn(void)
{
    const char* e = getenv("SSX3_HW_WATCH");
    return !(e && *e && atoi(e) == 0);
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
    {
        char line[112];
        snprintf(line, sizeof line, "[hw] watched accesses: %u faults, %u single steps%s\n", gFaults, gSteps,
                 !gWatching ? " (the watch is off)" : gFaults ? "; reads / writes, the first instruction:" : "");
        Out(line);
    }
    for (i = 0; i < gTrapCount; i++) {
        HwTrap* t = &gTraps[i];
        for (r = 0; r < (int)(PAGE / 4); r++) {
            char line[112], *p = line, buf[16];
            const char* name = EeRegName(t->page + (unsigned int)r * 4, buf);
            if (!t->readCount[r] && !t->writeCount[r])
                continue;
            p = Hex(memcpy(p, "[hw]   0x", 9) + 9, t->page + (unsigned int)r * 4, 8);
            *p++ = ' ';
            if (name) {
                size_t n = strlen(name);
                memcpy(p, name, n > 24 ? 24 : n);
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
 * A fault at @p addr: when it is on a register page (and not one this instruction already steps), counts it, opens the
 * page with the registers' values and arms the single step -> 1; else 0 (not ours).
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
    EeRegPrepare(addr);
    OpenPage(t->page, 1);
    memcpy((void*)(unsigned long)t->page, HwRegister(t->page), PAGE);
    tStep[slot] = t;
    tStepWrite[slot] = write;
    tStepAddr[slot] = addr;
    return 1;
}

/** After the single step: what it wrote, the registers' behaviour, the pages closed -> 0 when no step was armed. */
static int TrapStepDone(void)
{
    int slot;

    if (!tStep[0])
        return 0;
    for (slot = 0; slot < 2; slot++) {
        HwTrap* t = tStep[slot];
        uint32_t before[4];
        if (!t)
            continue;
        if (tStepWrite[slot]) {
            memcpy(before, HwRegister(tStepAddr[slot] & ~0xFu), sizeof before);
            memcpy(HwRegister(t->page), (void*)(unsigned long)t->page, PAGE);
            EeRegWritten(tStepAddr[slot], before);
        }
        OpenPage(t->page, 0);
        tStep[slot] = NULL;
    }
    return 1;
}

#else

void HwDumpCounts(void)
{
}

#endif /* HW_WATCH */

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
    char what[128];
    void* frames[24];
    int n = snprintf(line, sizeof line, "[crash] signal %d: address 0x%08x, instruction 0x%08x; backtrace:\n", sig,
                     addr, eip);
    if (n > 0 && write(2, line, (size_t)n) < 0)
        return;
    if (HwDescribe(addr, what, (int)sizeof what)) {
        n = snprintf(line, sizeof line, "[crash] it is %s\n", what);
        if (n > 0 && write(2, line, (size_t)n) < 0)
            return;
    }
    n = backtrace(frames, 24);
    backtrace_symbols_fd(frames, n, 2);
}

static void OnSegv(int sig, siginfo_t* si, void* ucv)
{
    ucontext_t* uc = ucv;
    unsigned int addr = (unsigned int)(unsigned long)si->si_addr;

#ifdef HW_WATCH
    if (gWatching && TrapFault(addr, (uc->uc_mcontext.gregs[REG_ERR] & PF_WRITE) != 0,
                               (unsigned int)uc->uc_mcontext.gregs[REG_EIP])) {
        gFaults++;
        uc->uc_mcontext.gregs[REG_EFL] |= EFLAGS_TF;
        return;
    }
#endif
    HwDumpCounts();
    FaultReport(sig, addr, (unsigned int)uc->uc_mcontext.gregs[REG_EIP]);
    Chain(&gOldSegv, sig, si, ucv);
}

#ifdef HW_WATCH
static void OnTrap(int sig, siginfo_t* si, void* ucv)
{
    ucontext_t* uc = ucv;

    if (!tStep[0]) {
        Chain(&gOldTrap, sig, si, ucv);
        return;
    }
    uc->uc_mcontext.gregs[REG_EFL] &= ~EFLAGS_TF;
    gSteps++;
    TrapStepDone();
}
#endif

static void OnEnd(int sig, siginfo_t* si, void* uc)
{
    HwDumpCounts();
    if (sig == SIGUSR1)
        return;
    Chain(sig == SIGTERM ? &gOldTerm : sig == SIGINT ? &gOldInt : &gOldAbrt, sig, si, uc);
}

/**
 * Maps every window before anything else runs (constructor priority 101, the first one clang allows for user code;
 * the game's own static constructors run later, from main's __main), starts the registers and installs the crash
 * report's handler, which is the watch's too. A window that cannot be placed at its address stops the process: the
 * game would fault on it anyway.
 */
__attribute__((constructor(101))) static void HwMapWindows(void)
{
    struct sigaction sa;
    unsigned int i;

    for (i = 0; i < sizeof kHwWindows / sizeof kHwWindows[0]; i++) {
        const HwWindow* w = &kHwWindows[i];
        void* want = (void*)(unsigned long)w->base;
        void* got = mmap(want, w->size, w->registers ? PROT_NONE : PROT_READ | PROT_WRITE,
                         MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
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
#ifdef HW_WATCH
    if (WatchOn()) {
        WatchRegisters();
        sa.sa_sigaction = OnTrap;
        sigaction(SIGTRAP, &sa, &gOldTrap);
        gWatching = 1;
    }
#endif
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

#ifdef HW_WATCH

// ---- Windows: the watch on the EE mirrors of memory that cannot be aliased -----------------------------------------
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
            InterlockedIncrement((volatile LONG*)&gFaults);
            cx->EFlags |= EFLAGS_TF;
            return EXCEPTION_CONTINUE_EXECUTION;
        }
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (er->ExceptionCode == EXCEPTION_SINGLE_STEP && (tStep[0] || tMir[0])) {
        cx->EFlags &= ~EFLAGS_TF;
        InterlockedIncrement((volatile LONG*)&gSteps);
        TrapStepDone();
        MirrorStepDone();
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

#else

void HwMirrorRange(unsigned int lo, unsigned int hi)
{
    (void)lo;                   // address space without access: an access there ends in the crash report
    (void)hi;
}

#endif /* HW_WATCH */

/** Windows: the windows from VirtualAlloc at their PS2 addresses; in a development build the watch's handler. */
__attribute__((constructor(101))) static void HwMapWindows(void)
{
    unsigned int i;

    for (i = 0; i < sizeof kHwWindows / sizeof kHwWindows[0]; i++) {
        const HwWindow* w = &kHwWindows[i];
        void* want = (void*)(unsigned long)w->base;
        void* got = VirtualAlloc(want, w->size, MEM_RESERVE | MEM_COMMIT,
                                 w->registers ? PAGE_NOACCESS : PAGE_READWRITE);
        if (got != want) {
            fprintf(stderr, "hwmap: cannot map %s at 0x%08X (+0x%X): error %lu\n", w->what, w->base, w->size,
                    (unsigned long)GetLastError());
            fflush(stderr);
            abort();
        }
    }
#ifdef HW_WATCH
    if (WatchOn()) {
        WatchRegisters();
        AddVectoredExceptionHandler(1, HwVeh);
        gWatching = 1;
    }
#endif
    atexit(HwDumpCounts);
    EeDevicesInstall();
}

#endif /* _WIN32 */
