// Host platform layer: hardware write watchpoints for SSX3_HEAP_GUARD_WATCH (pc/heapguard.cpp, round N11), and a
// backtrace for the guard's reports. A test aid: off unless the guard asks.
//
// Linux: perf_event_open breakpoints (PERF_TYPE_BREAKPOINT, HW_BREAKPOINT_W, 4 bytes, user space only, the calling
// thread), each with sigtrap set: a write to the watched word raises SIGTRAP on the writing thread after the write;
// the handler logs the instruction pointer and a backtrace (the writer). The x86 has four debug registers, so four
// watches at most. Windows: no watch (the debug registers of the own thread need a second thread to set); the
// functions answer -1 / log nothing.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#define _GNU_SOURCE

#include "memwatch.h"

#include <string.h>
#if defined(__linux__)
#include <execinfo.h>
#include <linux/hw_breakpoint.h>
#include <linux/perf_event.h>
#include <signal.h>
#include <stdio.h>
#include <sys/syscall.h>
#include <ucontext.h>
#include <unistd.h>

static int gFd[4] = {-1, -1, -1, -1};
static int gHandler;
static struct sigaction gOldTrap;           // hwmap.c's single-step handler (its traps): other SIGTRAPs go there
#ifndef TRAP_PERF
#define TRAP_PERF 6                         // si_code of a perf event's sigtrap (Linux 5.13)
#endif
static volatile int gHits;                  // watch hits logged (at most kMaxHits, then every watch ends)
enum { kMaxHits = 16 };

/** SIGTRAP from a watch: the writer's instruction pointer and a backtrace on stderr (async-signal-safe calls). */
static void OnWatch(int sig, siginfo_t* si, void* uc)
{
    char line[160];
    unsigned int ip = (unsigned int)((ucontext_t*)uc)->uc_mcontext.gregs[REG_EIP];
    void* frames[16];
    int n;
    if (si->si_code != TRAP_PERF) {         // not a watch: the MMIO traps' single step (hwmap.c)
        if ((gOldTrap.sa_flags & SA_SIGINFO) && gOldTrap.sa_sigaction)
            gOldTrap.sa_sigaction(sig, si, uc);
        return;
    }
    n = snprintf(line, sizeof line, "[guard] heap guard WATCH: the watched word at %p written by the instruction "
                 "before 0x%08x; backtrace:\n", si->si_addr, ip);
    if (++gHits > kMaxHits) {               // a word written every tick: the first hits name the writer
        for (n = 0; n < 4; n++)
            PlatWatchDisarm(n);
        return;
    }
    if (n > 0 && write(2, line, (size_t)n) < 0)
        return;
    n = backtrace(frames, 16);
    backtrace_symbols_fd(frames, n, 2);
}

int PlatWatchArm(int slot, void* address)
{
    struct perf_event_attr a;
    if (slot < 0 || slot >= 4)
        return -1;
    if (!gHandler) {
        struct sigaction sa;
        memset(&sa, 0, sizeof sa);
        sa.sa_sigaction = OnWatch;
        sa.sa_flags = SA_SIGINFO | SA_RESTART | SA_NODEFER;
        sigaction(SIGTRAP, &sa, &gOldTrap);
        gHandler = 1;
    }
    PlatWatchDisarm(slot);
    memset(&a, 0, sizeof a);
    a.type = PERF_TYPE_BREAKPOINT;
    a.size = sizeof a;
    a.bp_type = HW_BREAKPOINT_W;
    a.bp_addr = (unsigned long)address;
    a.bp_len = HW_BREAKPOINT_LEN_4;
    a.sample_period = 1;
    a.exclude_kernel = 1;
    a.exclude_hv = 1;
    a.sigtrap = 1;
    a.remove_on_exec = 1;
    gFd[slot] = (int)syscall(SYS_perf_event_open, &a, 0, -1, -1, 0);
    return gFd[slot] < 0 ? -1 : 0;
}

void PlatWatchDisarm(int slot)
{
    if (slot >= 0 && slot < 4 && gFd[slot] >= 0) {
        close(gFd[slot]);
        gFd[slot] = -1;
    }
}

void PlatWatchBacktrace(void)
{
    void* frames[16];
    int n = backtrace(frames, 16);
    backtrace_symbols_fd(frames, n, 2);
}
#else
int PlatWatchArm(int slot, void* address)
{
    (void)slot;
    (void)address;
    return -1;
}

void PlatWatchDisarm(int slot)
{
    (void)slot;
}

void PlatWatchBacktrace(void)
{
}
#endif
