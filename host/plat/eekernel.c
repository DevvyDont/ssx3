// Host platform layer: plat/thread, the EE kernel's threads, semaphores, alarms and interrupt handlers.
//
// Model (docs/port/PLATFORM.md, plat/thread and risk 3): each EE thread is a host thread, and exactly one of them
// runs at a time: the one holding the "EE baton". The scheduler is the EE kernel's: strict priority (a lower number
// runs first), first come first served within a priority, a running thread is preempted only when a thread of a
// higher priority becomes ready, and RotateThreadReadyQueue is the only way to yield to an equal one. So the game's
// own thread code (cPS2ExecutionMan's timer and loader threads, CDVD_readerThread, RealCore THREAD_ / MUTEX_ /
// SYNCTASK_, ...) runs unchanged.
//
// Interrupts are virtual: the vblank (INTC 2 and 3) at 59.94 Hz from the host clock (or, with SSX3_LOCKSTEP, from a
// virtual clock that only the EE threads' own progress advances: round D1, below), the timer compare matches
// (INTC 9-12, eedevices.c), the kernel alarms (SetAlarm, in H-sync ticks), and device completions (DMAC handlers per
// channel, CD reads). They are delivered only at scheduling points: on entry to every kernel call, and while every
// thread waits (the idle loop sleeps until the next one is due). Handlers run on the calling thread's host stack with
// the kernel locked; their i* calls (iSignalSema, iWakeupThread, ...) change state, and the switch to a thread they
// made ready happens when the handlers are done. EnableDmac / DisableDmac set the channel's D_STAT mask bit, as
// Sony's do. Interrupts the code masks with `di` (PlatDisableInterrupts) wait until the next scheduling point after
// `ei`.
//
// Kept simple on purpose (TODO plat/thread): no preemption of a thread that runs without making kernel calls (a busy
// wait on a flag an interrupt sets would spin forever: none seen yet), no thread attributes or options, and wait
// queues are FIFO (the EE's default; priority-ordered semaphores are not used).
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#define _GNU_SOURCE

#include "eekernel.h"
#include "hwmap.h"
#include "hostlog.h"
#include "fptrap.h"
#include "fpguard.h"

#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>      // getenv, atoi (SSX3_SPEED)
#include <time.h>
#ifndef _WIN32
#include <execinfo.h>    // backtrace (the lockstep watchdog's report)
#include <ucontext.h>
#endif
#include <unistd.h>      // usleep: the SSX3_CTL thread (no windows.h here: it declares Win32 CreateThread / Sleep...)

// ---- the kernel's parameter records (Sony's eekernel.h layout; the game fills them) ----------------------------

typedef struct ThreadParam {
    int status;
    void (*entry)(void*);
    void* stack;
    int stackSize;
    void* gpReg;
    int initPriority;
    int currentPriority;
    unsigned int attr;
    unsigned int option;
    int waitType;
    int waitId;
    int wakeupCount;
} ThreadParam;

typedef struct SemaParam {
    int currentCount;
    int maxCount;
    int initCount;
    int numWaitThreads;
    unsigned int attr;
    unsigned int option;
} SemaParam;

// Thread states as ReferThreadStatus reports them (THS_*).
enum { THS_RUN = 1, THS_READY = 2, THS_WAIT = 4, THS_SUSPEND = 8, THS_DORMANT = 0x10 };
// What a waiting thread waits for (ThreadParam.waitType).
// WAIT_GS (round FP3): main waits for the graphics (HostGsWaitBegin .. HostGsWaitEnd), a host state the EE never sees
enum { WAIT_NONE = 0, WAIT_SLEEP = 1, WAIT_SEMA = 2, WAIT_GS = 3 };

#define MAX_THREADS 64
#define MAX_SEMAS 256
#define MAX_ALARMS 64
#define MAX_HANDLERS 32
#define HOST_STACK_MIN (1024 * 1024)   // host frames (-O0) are larger than the EE's: never less than 1 MB
#define MAIN_THREAD_PRIORITY 1         // the EE main thread's priority before THREAD_init sets 100

typedef struct EeThread {
    int used;
    int state;                 // THS_*: THS_RUN only for the baton holder
    int suspended;             // SuspendThread on top of the state
    int priority, initPriority;
    void (*entry)(void*);
    void* arg;
    ThreadParam param;         // what CreateThread was given (ReferThreadStatus reports it)
    int waitType, waitId, wakeupCount;
    void* waitFrom[3];         // the game code that made the last blocking call (DumpThreads)
    uint64_t seq;              // order within a priority: smaller runs first
    int killed;                // terminated while blocked: its host thread leaves at once
    int hasHost;               // a host thread exists for the current start
    pthread_t host;            // that host thread (the lockstep watchdog signals it)
    pthread_cond_t cv;
} EeThread;

typedef struct EeSema {
    int used, count, maxCount, waiters;
} EeSema;

typedef struct EeAlarm {
    int used;
    uint64_t due;              // host ns
    unsigned short ticks;
    void (*handler)(int, unsigned short, void*);
    void* arg;
} EeAlarm;

typedef struct EeHandler {
    int used, cause, version;  // version 1: int h(int cause); 2: int h(int cause, void* arg, void* addr)
    void* fn;
    void* arg;
    uint64_t order;
} EeHandler;

static pthread_mutex_t gK;
static EeThread gThreads[MAX_THREADS];     // index = thread id; 0 is TH_SELF, never used
static EeSema gSemas[MAX_SEMAS];
static EeAlarm gAlarms[MAX_ALARMS];
static EeHandler gIntc[MAX_HANDLERS], gDmac[MAX_HANDLERS];
static unsigned int gIntcMask = ~0u;       // INTC causes enabled (all until DisableIntc)
static int gRunning;                       // the baton holder's id (0: not set up yet)
static uint64_t gSeq, gHandlerOrder;
static int gInHandler;                     // delivering interrupts
static int gGsWait;                        // round FP3: main draws a picture without the baton (HostGsWaitBegin)
static pthread_cond_t gIdleCv;             // round FP3: an idle wait while gGsWait (HostGsWaitEnd ends it)
static int gMaskedByDi;                    // PlatDisableInterrupts ... PlatEnableInterrupts
static uint64_t gNextVblank;
static uint64_t gVblankCount;
static uint64_t gLastVblankHostNs;          // round F1: when the last one was delivered (HostNs)
static uint64_t gVblankCaughtUp;            // round FP2: fields delivered late, after another in the same delivery
static __thread int tSelf;                 // this host thread's EE thread id

#define VBLANK_NS 16683333ull                // 1001 / 60000 s (NTSC field rate 59.94 Hz)
#define HSYNC_NS 63556ull                    // 1 / 15734.26 s (NTSC line rate)

static uint64_t gVblankNs = VBLANK_NS;     // the vblank period in EE ns: VBLANK_NS, or the online pacer's (N1B)
static unsigned int gClockSpeed;            // SSX3_SPEED, read on the first clock reading (0 = not read yet)
static uint64_t gClockEpoch;                // the host time of that reading: the scaled clock starts there

// ---- round D1: lockstep time (SSX3_LOCKSTEP; docs/port/HOST_BUILD.md, "The classic gate") --------------------------

#define LOCKSTEP_START_NS 1000000000ull     // the virtual clock's first reading (a fixed value: the cycle counter too)
#define LOCKSTEP_CALL_NS 1000ull            // what a kernel entry costs in virtual time
#define LOCKSTEP_READ_NS 250ull             // what a clock reading costs (the cycle counter, a timer or GS register)
#define LOCKSTEP_WATCHDOG_S 60              // host seconds without virtual time before the watchdog stops the run

static int gLockstep = -1;                  // SSX3_LOCKSTEP: 1 on, 0 off, -1 not read yet
static uint64_t gVirtualNs;                 // the virtual EE clock (the baton holder alone moves it)
static unsigned int gLsProgress;            // counts its moves (the watchdog reads it, atomically)
static unsigned long long gLsCalls, gLsReads, gLsJumps;    // kernel entries, clock readings, idle jumps
static uint64_t gLsHostStart;               // the host time lockstep started (the progress log's rate)
static uint64_t HostNs(void);
static void LockstepStartWatchdog(void);

/**
 * SSX3_LOCKSTEP=1 (round D1, a test option for scripted runs; off by default): the EE clock is virtual. It stands
 * still while an EE thread runs, except for a fixed cost per kernel entry (LOCKSTEP_CALL_NS) and per clock reading
 * (LOCKSTEP_READ_NS, so a thread that polls a timer or a kernel call still sees time pass), and it jumps to the next
 * interrupt (vblank, timer match, alarm) when every EE thread waits, instead of sleeping. The vblanks, so the pad
 * lines and the pad script's frames, then fall at the same points of the game's work on any host under any load, and
 * the run goes as fast as the CPU allows. SSX3_SPEED is ignored. A watchdog stops the run with a report when the
 * clock does not move for LOCKSTEP_WATCHDOG_S host seconds (a thread spinning on memory alone: interrupts never come).
 */
int HostLockstep(void)
{
    if (gLockstep < 0) {
        const char* s = getenv("SSX3_LOCKSTEP");
        gLockstep = s && *s && strcmp(s, "0") != 0;
        if (gLockstep) {
            gVirtualNs = LOCKSTEP_START_NS;
            gLsHostStart = HostNs();
            HostLogBuild();                 // round VS: the log's first line names the build
            fprintf(stderr, "[clock] SSX3_LOCKSTEP: the EE clock is virtual: it moves with the EE threads' kernel "
                    "calls and clock readings, and jumps to the next interrupt when they all wait (SSX3_SPEED "
                    "ignored)\n");
            LockstepStartWatchdog();
        }
    }
    return gLockstep;
}

/** Lockstep: the baton holder (or main before the kernel starts) spends @p ns of virtual time, counted in @p what. */
static void LockstepSpend(uint64_t ns, unsigned long long* what)
{
    if (tSelf != gRunning)
        return;                         // not an EE thread with the baton: its order against the game's is not fixed
    gVirtualNs += ns;
    (*what)++;
    __atomic_add_fetch(&gLsProgress, 1u, __ATOMIC_RELAXED);
}

/**
 * SSX3_SPEED=N runs the EE clock N times faster than real time (2..16; unset, 1 or anything else: real time). The
 * vblank, the alarms and the timers then come N times as often, so a frame-locked game runs N times faster while
 * the host keeps up (the null renderer and SSX3_AUDIO=null; the pad script counts pad frames, so it is unaffected).
 * A debug option for soaks and sweeps: off by default.
 */
unsigned int HostClockSpeed(void)
{
    if (gClockSpeed == 0) {
        const char* s = getenv("SSX3_SPEED");
        int n = s && !HostLockstep() ? atoi(s) : 1;     // lockstep: the clock is not the host's (round D1)
        gClockSpeed = n >= 2 && n <= 16 ? (unsigned int)n : 1;
        if (gClockSpeed > 1)
            fprintf(stderr, "[clock] SSX3_SPEED: the EE clock runs %u times faster than real time\n", gClockSpeed);
    }
    return gClockSpeed;
}

/** The host's monotonic clock in ns. */
static uint64_t HostNs(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

/** The scaled host clock (SSX3_SPEED times real time): the EE clock without lockstep. */
static uint64_t ScaledNs(void)
{
    uint64_t now = HostNs();
    if (gClockEpoch == 0) {
        HostClockSpeed();
        gClockEpoch = now;
    }
    return gClockEpoch + (now - gClockEpoch) * HostClockSpeed();
}

unsigned long long HostEeNowNs(void)
{
    if (HostLockstep()) {
        LockstepSpend(LOCKSTEP_READ_NS, &gLsReads);
        return gVirtualNs;
    }
    return ScaledNs();
}

/** The EE clock as the kernel reads it (in lockstep, reading it costs nothing). */
static uint64_t NowNs(void)
{
    return HostLockstep() ? gVirtualNs : ScaledNs();
}

unsigned long long HostMonotonicNs(void)
{
    return HostNs();
}

unsigned long long HostLastVblankNs(void)
{
    return gLastVblankHostNs;
}

void HostSetVblankRate(double rate)
{
    if (rate < 0.8 || rate > 32.0)
        rate = rate < 0.8 ? 0.8 : 32.0;
    __atomic_store_n(&gVblankNs, (uint64_t)((double)VBLANK_NS / rate), __ATOMIC_RELAXED);
}

unsigned long long HostVblankPeriodNs(void)
{
    return gVblankNs / HostClockSpeed();
}

static unsigned long long gMainWaitNs;     // round P1: HostMainWaitNs (written by main only)

unsigned long long HostMainWaitNs(void)
{
    return __atomic_load_n(&gMainWaitNs, __ATOMIC_RELAXED);
}

// ---- round P1: the input pump before each vblank (plat/window; docs/port/TELEMETRY.md) -----------------------------

static void TimedWait(pthread_cond_t* cv, uint64_t untilNs);

static void (*gInputPump)(void);    // HostSetInputPump's
static int gPumpWanted;             // main is asked to pump (by the thread delivering a vblank)
static int gMainPresenting;         // main draws a picture with the lock released (it pumps in that picture)
static unsigned int gPumpSerial;    // pumps main did when asked
static pthread_cond_t gPumpCv;      // signalled after each of them
static unsigned int gPumpDirect, gPumpWoken, gPumpMissed;
static unsigned long long gPumpNs, gPumpDelayNs;

void HostSetInputPump(void (*pump)(void))
{
    gInputPump = pump;
}

void HostInputPumpStats(unsigned int* direct, unsigned int* woken, unsigned int* missed, unsigned long long* pumpNs,
                        unsigned long long* delayNs)
{
    *direct = gPumpDirect;
    *woken = gPumpWoken;
    *missed = gPumpMissed;
    *pumpNs = gPumpNs;
    *delayNs = gPumpDelayNs;
}

/** Main pumps the window's events now, the lock released (called with it held, on main's thread). */
static void MainPumps(void)
{
    uint64_t t0 = HostNs();
    pthread_mutex_unlock(&gK);
    gInputPump();
    pthread_mutex_lock(&gK);
    gPumpNs += HostNs() - t0;
}

/**
 * Round P1: in Deliver, before a vblank's handlers (the lock held): the window's events are pumped so the pad sample
 * that follows sees them. Main pumps itself when it delivers; when another thread delivers while main waits in
 * Reschedule, main is woken to pump and the vblank waits for it, at most kPumpWaitNs.
 */
static void PumpBeforeVblank(void)
{
    enum { kPumpWaitNs = 1500000 };
    EeThread* m = &gThreads[1];
    uint64_t t0, until;
    unsigned int serial;
    if (!gInputPump)
        return;
    if (tSelf == 1) {
        gPumpDirect++;
        MainPumps();
        return;
    }
    if (!m->used || m->state == THS_RUN || gGsWait)
        return;                     // main runs, or draws (round FP3): its frame end pumps
    t0 = HostNs();
    until = t0 + kPumpWaitNs;
    // round R2: main may be in the pacer's present (a picture that runs past this vblank with vsync, FRAMERATE.md 8,
    // or its wait for the display): wait for it to come back, then ask for the pump as usual
    while (gMainPresenting && HostNs() < until)
        TimedWait(&gPumpCv, until);
    serial = gPumpSerial;
    gPumpWanted = 1;
    pthread_cond_signal(&m->cv);
    while (gPumpSerial == serial && HostNs() < until)
        TimedWait(&gPumpCv, until);
    gPumpDelayNs += HostNs() - t0;
    if (gPumpSerial == serial) {
        gPumpWanted = 0;
        gPumpMissed++;
    } else {
        gPumpWoken++;
    }
}

/** Round P1: main runs again after a wait that began at @p fromNs (0: it did not wait). */
static void MainResumes(uint64_t fromNs)
{
    if (fromNs)
        __atomic_store_n(&gMainWaitNs, gMainWaitNs + (HostNs() - fromNs), __ATOMIC_RELAXED);
}

// ---- round F1: the presenter of in-between pictures (docs/port/FRAMERATE.md) --------------------------------------

static const sHostPresenter* gPresenter;    // gfx/framepace.cpp's, when settings fps is not native

void HostSetPresenter(const sHostPresenter* presenter)
{
    gPresenter = presenter;
}

/** Waits on @p cv (gK held, once) until signalled or host time @p untilNs (HostNs), whichever comes first. */
static void TimedWait(pthread_cond_t* cv, uint64_t untilNs)
{
    struct timespec rt;
    uint64_t now = HostNs(), rel = untilNs > now ? untilNs - now : 0;
#ifdef _WIN32
    // relative: an absolute time would go through the realtime clock, which Windows updates coarsely
    rt.tv_sec = (time_t)(rel / 1000000000ull);
    rt.tv_nsec = (long)(rel % 1000000000ull);
    pthread_cond_timedwait_relative_np(cv, &gK, &rt);
#else
    // round CK: the deadline on HostNs's own clock (CLOCK_MONOTONIC). pthread_cond_timedwait's is the realtime clock,
    // which a time sync can step: a step back stalled this wait by the step (WSL's clock jumps ~7 s every ~5.5 s)
    uint64_t abs = now + rel;
    rt.tv_sec = (time_t)(abs / 1000000000ull);
    rt.tv_nsec = (long)(abs % 1000000000ull);
    pthread_cond_clockwait(cv, &gK, CLOCK_MONOTONIC, &rt);
#endif
}

/** An EE clock time (NowNs) as host time (HostNs). */
static uint64_t EeToHostNs(uint64_t ee)
{
    if (HostClockSpeed() == 1 || ee <= gClockEpoch)
        return ee;
    return gClockEpoch + (ee - gClockEpoch) / HostClockSpeed();
}

/** Round F1: sleeps @p ns nanoseconds of host time (the lock is not touched); precisely since round R2. */
static void SleepNs(uint64_t ns)
{
    HostSleepNs(ns);
}

static void KernelInit(void)
{
    pthread_mutexattr_t a;
    pthread_mutexattr_init(&a);
    pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);   // handlers call kernel functions with it held
    pthread_mutex_init(&gK, &a);
    pthread_cond_init(&gPumpCv, NULL);
    pthread_cond_init(&gIdleCv, NULL);
}

/** Locks the kernel; the first call makes the calling host thread (main) EE thread 1. */
static EeThread* KLock(void)
{
    static pthread_once_t once = PTHREAD_ONCE_INIT;
    pthread_once(&once, KernelInit);
    pthread_mutex_lock(&gK);
    if (gRunning == 0) {
        EeThread* t = &gThreads[1];
        t->used = 1;
        t->state = THS_RUN;
        t->priority = t->initPriority = MAIN_THREAD_PRIORITY;
        t->seq = ++gSeq;
        t->hasHost = 1;
        t->host = pthread_self();
        pthread_cond_init(&t->cv, NULL);
        tSelf = 1;
        gRunning = 1;
        gNextVblank = NowNs() + VBLANK_NS;
        HostLog("thread", "EE kernel: main is thread 1 (priority %d)", MAIN_THREAD_PRIORITY);
    }
    if (tSelf != gRunning)
        HostFatal("thread", "host thread of EE thread %d entered the kernel without the baton (%d has it)", tSelf,
                  gRunning);
    if (gLockstep > 0)
        LockstepSpend(LOCKSTEP_CALL_NS, &gLsCalls);
    return &gThreads[tSelf];
}

static void KUnlock(void)
{
    pthread_mutex_unlock(&gK);
}

static EeThread* ThreadAt(int id)
{
    if (id == 0)
        id = tSelf;
    if (id <= 0 || id >= MAX_THREADS || !gThreads[id].used)
        return NULL;
    return &gThreads[id];
}

static int Ready(EeThread* t)
{
    return t->used && !t->suspended && (t->state == THS_READY || t->state == THS_RUN);
}

static void MakeReady(EeThread* t)
{
    t->state = THS_READY;
    t->waitType = WAIT_NONE;
    t->waitId = 0;
    t->seq = ++gSeq;           // to the back of its priority
}

// ---- interrupts ------------------------------------------------------------------------------------------------

static void CallHandlers(EeHandler* table, int cause)
{
    uint64_t done = 0;
    for (;;) {   // in the order they were added (AddIntcHandler's `next` is ignored)
        EeHandler* best = NULL;
        int i;
        for (i = 0; i < MAX_HANDLERS; i++) {
            EeHandler* h = &table[i];
            if (h->used && h->cause == cause && h->order > done && (!best || h->order < best->order))
                best = h;
        }
        if (!best)
            return;
        done = best->order;
        if (best->version == 1)
            ((int (*)(int))best->fn)(cause);
        else
            ((int (*)(int, void*, void*))best->fn)(cause, best->arg, NULL);
    }
}

/**
 * Device completions (plat/fs's CD reads): the host does the work at once, inside the call that starts it, but the
 * PS2 reports it later from an interrupt, after the caller has recorded that the command is in flight. So the
 * completion is queued and runs as an interrupt at the next scheduling point.
 */
void HostDmacInterrupt(int channel)
{
    CallHandlers(gDmac, channel);
    HwDmacAcknowledge(channel);
}

#define MAX_SOFT 16
static struct { void (*fn)(int); int arg; } gSoft[MAX_SOFT];
static int gSoftCount;

void HostRaiseInterrupt(void (*fn)(int), int arg)
{
    KLock();
    if (gSoftCount == MAX_SOFT)
        HostFatal("thread", "more than %d device completions pending", MAX_SOFT);
    gSoft[gSoftCount].fn = fn;
    gSoft[gSoftCount].arg = arg;
    gSoftCount++;
    KUnlock();
}

static void DeliverSoft(void)
{
    while (gSoftCount > 0) {
        void (*fn)(int) = gSoft[0].fn;
        int arg = gSoft[0].arg;
        int i;
        for (i = 1; i < gSoftCount; i++)
            gSoft[i - 1] = gSoft[i];
        gSoftCount--;
        fn(arg);
    }
}

/**
 * Round FP2: the most vblanks one delivery catches up on. The PS2's vblank interrupt preempts whatever runs, so its
 * game never loses a field: a frame that took longer than a field is followed by more than one update
 * (cAppMan_mainLoop runs one per pad line the timer thread cached, up to MaxUpdateSteps = 12, then drops the backlog).
 * Here interrupts are delivered only at kernel entries, so the fields that fell due while the baton holder ran without
 * one (main drawing a slow picture, its Present blocked, or main waiting for the render thread) are delivered at the
 * next entry, each in turn: up to 8 (133 ms: pictures down to 7.5 a second keep the game's speed), under the main
 * loop's 12 so a catch-up plus a line or two already cached never makes it drop its backlog. Beyond that (a
 * breakpoint, a long load) the rest is dropped, as before.
 */
#define VBLANK_CATCH_UP 8

/**
 * Runs the interrupts that are due: vblank (INTC 2 then 3) once per field missed (round FP2: up to VBLANK_CATCH_UP
 * of them), then the alarms that expired.
 */
static void Deliver(void)
{
    uint64_t now;
    unsigned int due;
    int i, fields;

    if (gInHandler || gMaskedByDi)
        return;
    gInHandler = 1;
    now = NowNs();
    if (now >= gNextVblank) {
        PumpBeforeVblank();             // round P1: the inputs since the last pump, for the pad sample (lock dropped)
        gNextVblank += gVblankNs;
        for (fields = 1; gNextVblank <= now && fields < VBLANK_CATCH_UP; fields++)
            gNextVblank += gVblankNs;   // round FP2: the fields missed meanwhile, each delivered below
        if (gNextVblank <= now)          // fell far behind (a breakpoint, a long load): don't replay every field
            gNextVblank = now + gVblankNs;
        if (fields > 1)
            gVblankCaughtUp += (unsigned long long)(fields - 1);
        while (fields-- > 0) {
            gVblankCount++;
            gLastVblankHostNs = HostNs();
            if (gLockstep > 0 && gVblankCount % 600 == 0)    // round D1: progress (classic_check.sh's stall timeout)
                HostLog("clock", "lockstep: vblank %llu after %.1f host s; %llu kernel entries, %llu clock readings, "
                        "%llu idle jumps", (unsigned long long)gVblankCount,
                        (double)(gLastVblankHostNs - gLsHostStart) / 1e9, gLsCalls, gLsReads, gLsJumps);
            if (gIntcMask & (1u << 2))
                CallHandlers(gIntc, 2);
            if (gIntcMask & (1u << 3))
                CallHandlers(gIntc, 3);
        }
    }
    due = HwTimersDue(now);
    for (i = 0; i < 4; i++)
        if ((due & (1u << i)) && (gIntcMask & (1u << (9 + i))))
            CallHandlers(gIntc, 9 + i);
    for (i = 0; i < MAX_ALARMS; i++) {
        EeAlarm* a = &gAlarms[i];
        if (a->used && now >= a->due) {
            a->used = 0;
            a->handler(i, a->ticks, a->arg);
        }
    }
    DeliverSoft();
    gInHandler = 0;
}

/** The host time of the next interrupt. */
static uint64_t NextDue(void)
{
    uint64_t due = gSoftCount > 0 ? 0 : gNextVblank;
    int i;
    if (HwTimersNextDue() < due)
        due = HwTimersNextDue();
    for (i = 0; i < MAX_ALARMS; i++)
        if (gAlarms[i].used && gAlarms[i].due < due)
            due = gAlarms[i].due;
    return due;
}

// ---- the scheduler ---------------------------------------------------------------------------------------------

static void* HostThreadMain(void* p);

/**
 * Round F1: every EE thread waits for @p waitNs of host time (the next vblank or alarm) with a presenter installed.
 * Main presents the pictures that fall in the wait itself (the lock held: nothing else can run). Another thread waits
 * with the lock released, so main can present them meanwhile (Reschedule, waiting for the baton).
 */
static void IdleWait(uint64_t waitNs)
{
    // round R2: a picture must be done by the next vblank (the game's tick), but may run past an alarm (the sound
    // driver's, ~100 a second): the alarm comes after it, at most a picture late (~1 ms; the sound has 2 buffers)
    uint64_t end = HostNs() + waitNs, vblank = EeToHostNs(gNextVblank);
    static int sLog = -1;
    static uint64_t sHist[2][5], sNextLog;
    if (sLog < 0)
        sLog = getenv("SSX3_IDLE_LOG") != NULL;
    if (sLog) {                     // SSX3_IDLE_LOG: the idle waits' lengths (main, others) every 10 s
        uint64_t ms = waitNs / 1000000u;
        sHist[tSelf == 1 ? 0 : 1][ms < 1 ? 0 : ms < 2 ? 1 : ms < 5 ? 2 : ms < 10 ? 3 : 4]++;
        if (end > sNextLog) {
            if (sNextLog)
                HostLog("thread", "idle waits <1, 1-2, 2-5, 5-10, 10+ ms: main %llu %llu %llu %llu %llu, others %llu "
                        "%llu %llu %llu %llu", (unsigned long long)sHist[0][0], (unsigned long long)sHist[0][1],
                        (unsigned long long)sHist[0][2], (unsigned long long)sHist[0][3],
                        (unsigned long long)sHist[0][4], (unsigned long long)sHist[1][0],
                        (unsigned long long)sHist[1][1], (unsigned long long)sHist[1][2],
                        (unsigned long long)sHist[1][3], (unsigned long long)sHist[1][4]);
            memset(sHist, 0, sizeof sHist);
            sNextLog = end + 10000000000ull;
        }
    }
    if (tSelf != 1) {
        uint64_t now;
        while ((now = HostNs()) < end) {        // round R2: a precise sleep (a timed wait ends up to a ms late)
            pthread_mutex_unlock(&gK);
            SleepNs(end - now);
            pthread_mutex_lock(&gK);
        }
        return;
    }
    for (;;) {
        uint64_t now = HostNs(), at;
        if (now >= end)
            return;
        at = gPresenter->next();
        if (!at || at >= end) {
            SleepNs(end - now);
            return;
        }
        if (at > now) {
            SleepNs(at - now);
            continue;
        }
        if (!gPresenter->present(end, vblank, 0)) {     // no time for a picture before the tick
            now = HostNs();
            if (now < end)
                SleepNs(end - now);
            return;
        }
    }
}

/** Round F1_05: 1 when main waits for the game's next tick (sHostPresenter::tickSema), so it may present. */
static int MainWaitsForTick(void)
{
    const EeThread* m = &gThreads[1];
    int sema = gPresenter && gPresenter->tickSema ? gPresenter->tickSema() : 0;
    return sema > 0 && m->used && m->state == THS_WAIT && m->waitType == WAIT_SEMA && m->waitId == sema;
}

static EeThread* Pick(void)
{
    EeThread* best = NULL;
    int i;
    for (i = 1; i < MAX_THREADS; i++) {
        EeThread* t = &gThreads[i];
        if (!Ready(t))
            continue;
        if (!best || t->priority < best->priority || (t->priority == best->priority && t->seq < best->seq))
            best = t;
    }
    return best;
}

static void StartHost(EeThread* t)
{
    pthread_attr_t a;
    pthread_t th;
    size_t size = (size_t)t->param.stackSize * 16;
    if (size < HOST_STACK_MIN)
        size = HOST_STACK_MIN;
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, size);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    t->hasHost = 1;
    if (pthread_create(&th, &a, HostThreadMain, (void*)(intptr_t)(t - gThreads)))
        HostFatal("thread", "pthread_create failed for EE thread %d", (int)(t - gThreads));
    pthread_attr_destroy(&a);
}

/** Whether an interrupt can still come: a pending alarm, or a vblank (INTC 2 / 3) handler that is enabled. */
static int AnySource(void)
{
    int i;
    if (gSoftCount > 0)
        return 1;
    for (i = 0; i < MAX_ALARMS; i++)
        if (gAlarms[i].used)
            return 1;
    for (i = 0; i < MAX_HANDLERS; i++)
        if (gIntc[i].used && (gIntc[i].cause == 2 || gIntc[i].cause == 3) && (gIntcMask & (1u << gIntc[i].cause)))
            return 1;
    for (i = 0; i < MAX_HANDLERS; i++)
        if (gIntc[i].used && gIntc[i].cause >= 9 && gIntc[i].cause <= 12 && (gIntcMask & (1u << gIntc[i].cause))
            && HwTimersNextDue() != UINT64_MAX)
            return 1;
    return 0;
}

// The callers pass __builtin_return_address(0..2) (WAIT_FROM): the frames above a kernel call are the game's, which
// the host build compiles at -O0 with frame pointers, so the walk is safe there. An -O2 build (docs/port/O2.md)
// omits the frame pointers: there the walk would read whatever the callers keep in %ebp, so only the direct caller,
// unless it keeps them (host_build.py --frame-pointers: every unit -fno-omit-frame-pointer, SSX3_FRAME_POINTERS).
#pragma clang diagnostic ignored "-Wframe-address"
static void NoteWaitFrom(EeThread* t, void* a, void* b, void* c)
{
    t->waitFrom[0] = a;
    t->waitFrom[1] = b;
    t->waitFrom[2] = c;
}

#if defined(__OPTIMIZE__) && !defined(SSX3_FRAME_POINTERS)
#define WAIT_FROM(t) NoteWaitFrom(t, __builtin_return_address(0), 0, 0)
#else
#define WAIT_FROM(t) \
    NoteWaitFrom(t, __builtin_return_address(0), __builtin_return_address(1), __builtin_return_address(2))
#endif

static void DumpThreads(void)
{
    int i;
    HostLog("thread", "EE threads at vblank %llu:", (unsigned long long)gVblankCount);
    for (i = 1; i < MAX_THREADS; i++) {
        EeThread* t = &gThreads[i];
        if (t->used)
            HostLog("thread", "  thread %d: state 0x%X%s priority %d wait %d/%d entry %p, last wait from %p < %p < %p",
                    i, t->state, t->suspended ? " suspended" : "", t->priority, t->waitType, t->waitId,
                    (void*)t->entry, t->waitFrom[0], t->waitFrom[1], t->waitFrom[2]);
    }
}

// SIGUSR2: the EE thread table with each thread's last blocking call (boot diagnostics: where a stalled boot waits).
// HostLog is not async-signal-safe; a diagnostic run accepts that.
static void OnDumpSignal(int sig)
{
    (void)sig;
    DumpThreads();
}

// ---- round D1: the lockstep watchdog -------------------------------------------------------------------------------

static volatile int gLsReported;            // the stalled thread has reported where it is

#ifndef _WIN32
/** SIGURG on the baton holder's host thread, sent by the watchdog: reports where that thread runs. */
static void OnStallSignal(int sig, siginfo_t* info, void* context)
{
    void* frames[12];
    char line[320];
    unsigned long pc = 0;
    int n = backtrace(frames, 12), len, i;
    (void)sig;
    (void)info;
#if defined(__i386__)
    pc = (unsigned long)((ucontext_t*)context)->uc_mcontext.gregs[REG_EIP];
#elif defined(__x86_64__)
    pc = (unsigned long)((ucontext_t*)context)->uc_mcontext.gregs[REG_RIP];
#else
    (void)context;
#endif
    len = snprintf(line, sizeof line, "EE thread %d runs at pc 0x%lx; frames", tSelf, pc);
    for (i = 2; i < n && len < (int)sizeof line - 12; i++)      // 0: this handler, 1: the signal return
        if ((unsigned long)frames[i] != pc)
            len += snprintf(line + len, sizeof line - len, " %p", frames[i]);
    HostLog("lockstep", "%s (addr2line -f -e EXE resolves them)", line);
    gLsReported = 1;
}
#endif

/** The watchdog's verdict: the virtual clock stood still for @p seconds. Reports the running thread and stops. */
static void LockstepStalled(int seconds)
{
    int id = gRunning, i;
    HostLog("lockstep", "the virtual clock has not moved for %d host s (vblank %llu): EE thread %d runs without a "
            "kernel call or a clock reading (a spin on memory that only an interrupt would end?)", seconds,
            (unsigned long long)gVblankCount, id);
#ifndef _WIN32
    if (id > 0 && id < MAX_THREADS && gThreads[id].hasHost) {
        pthread_kill(gThreads[id].host, SIGURG);
        for (i = 0; i < 20 && !gLsReported; i++)
            SleepNs(50000000ull);
    }
#else
    (void)i;
#endif
    DumpThreads();
    HostFatal("lockstep", "SSX3_LOCKSTEP: no virtual time for %d host s: stopped", seconds);
}

/** The watchdog thread: once a host second, whether the virtual clock moved (gLsProgress). */
static void* LockstepWatchdog(void* arg)
{
    unsigned int last = ~0u, still = 0;
    (void)arg;
    for (;;) {
        unsigned int now;
        SleepNs(1000000000ull);
        now = __atomic_load_n(&gLsProgress, __ATOMIC_RELAXED);
        if (now != last) {
            last = now;
            still = 0;
        } else if (++still >= LOCKSTEP_WATCHDOG_S) {
            LockstepStalled((int)still);
        }
    }
    return NULL;
}

/** Starts the lockstep watchdog (and, on Linux, the handler of its report signal). */
static void LockstepStartWatchdog(void)
{
    pthread_t th;
#ifndef _WIN32
    struct sigaction sa;
    void* warm[2];
    backtrace(warm, 2);             // loads the unwinder now, not in the signal handler
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = OnStallSignal;
    sa.sa_flags = SA_SIGINFO;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGURG, &sa, NULL);
#endif
    if (pthread_create(&th, NULL, LockstepWatchdog, NULL) == 0)
        pthread_detach(th);
}

// SSX3_CTL names a control file, polled twice a second, on both hosts (round T5F6: Linux too, so a run script stops
// a game the same way on either): "dump" prints the EE thread table and the counts of hwmap.c's watch (as SIGUSR2 +
// SIGUSR1 on Linux), "exit" exits through exit(), so the atexit dumps run (as SIGTERM's handler). Windows has no
// such signals to send a running process. "end" (round OL1a): an online server ends the match for everyone (the
// hub's host's command; pc/net/netgame.cpp reads gHostCtlEnd). "regroup" (round K12): an online career's world
// segment ends for a regroup (the hub's: a co-op rider back, a friend's drop-in; pc/ctm/ctm.cpp reads
// gHostCtlRegroup). The file is deleted once read.
volatile int gHostCtlEnd;
volatile int gHostCtlRegroup;
// "career SLOT HASH" (round LODGE1): a co-op rider's career as its lodge left it, before it rides again (the file is
// in SSX3_CAREER_DIR); kept in order for pc/ctm/ctm.cpp. One file may hold several lines.
enum { kCtlCareers = 32 };
static struct { int slot; char hex[65]; } sCtlCareer[kCtlCareers];
static volatile int sCtlCareers;

/** The control file's career line @p n (0 ..). @return 1 with its slot and hash, 0 not there (yet) */
int HostCtlCareer(int n, int* slot, char hex[65])
{
    if (n < 0 || n >= __atomic_load_n(&sCtlCareers, __ATOMIC_ACQUIRE))
        return 0;
    *slot = sCtlCareer[n].slot;
    memcpy(hex, sCtlCareer[n].hex, 65);
    return 1;
}

static void CtlCareer(const char* line)
{
    int slot;
    char hex[65];
    const int n = sCtlCareers;
    if (n >= kCtlCareers || sscanf(line, "career %d %64[0-9a-f]", &slot, hex) != 2 || strlen(hex) != 64)
        return;
    sCtlCareer[n].slot = slot;
    memcpy(sCtlCareer[n].hex, hex, 65);
    __atomic_store_n(&sCtlCareers, n + 1, __ATOMIC_RELEASE);
    HostLog("thread", "SSX3_CTL: career of slot %d: %.12s", slot, hex);
}
static void* CtlThread(void* arg)
{
    const char* path = arg;
    for (;;) {
        char cmd[96];
        char all[8][96];
        int n = 0;
        FILE* f;
        usleep(500000);
        f = fopen(path, "r");
        if (!f)
            continue;
        while (n < 8 && fgets(all[n], sizeof all[n], f))
            n++;
        fclose(f);
        remove(path);
        for (int i = 0; i < n; i++) {
            memcpy(cmd, all[i], sizeof cmd);
            if (strncmp(cmd, "dump", 4) == 0) {
                OnDumpSignal(0);
                HwDumpCounts();
            } else if (strncmp(cmd, "career ", 7) == 0) {
                CtlCareer(cmd);
            } else if (strncmp(cmd, "regroup", 7) == 0) {
                HostLog("thread", "SSX3_CTL: regroup (an online career's regroup)");
                gHostCtlRegroup = 1;
            } else if (strncmp(cmd, "end", 3) == 0) {
                HostLog("thread", "SSX3_CTL: end (the host ends the match)");
                gHostCtlEnd = 1;
            } else if (strncmp(cmd, "exit", 4) == 0) {
                HostLog("thread", "SSX3_CTL: exit");
                exit(0);            // the atexit dumps (hwmap.c's counts, gfx slots) run
            }
        }
    }
    return NULL;
}

/** SIGUSR2 (Linux) and the SSX3_CTL control-file thread (both hosts). */
__attribute__((constructor(102))) static void InstallDumpSignal(void)
{
    const char* ctl = getenv("SSX3_CTL");
    pthread_t th;
#ifndef _WIN32
    signal(SIGUSR2, OnDumpSignal);
#endif
    if (ctl && *ctl && pthread_create(&th, NULL, CtlThread, (void*)ctl) == 0)
        pthread_detach(th);
}

/**
 * Hands the baton to the thread that should run, and returns once the caller holds it again. The caller must be the
 * baton holder with the kernel locked once. With no thread ready it waits for the next interrupt and delivers it.
 * A caller that is no longer runnable at all (dormant or killed) does not wait: it returns with the baton passed on.
 */
static void Reschedule(EeThread* self)
{
    uint64_t mainWaitFrom = 0;              // round P1: when main stopped running (HostMainWaitNs)
    if (gInHandler)
        return;                              // a handler's i* call: the switch happens after the handlers
    for (;;) {
        EeThread* next = Pick();
        if (next != self && !mainWaitFrom && self == &gThreads[1])
            mainWaitFrom = HostNs();
        if (!next) {
            uint64_t due = NextDue(), now = NowNs();
            if (due > now && gLockstep > 0) {
                gVirtualNs = due;            // round D1: every EE thread waits: time jumps to the next interrupt
                gLsJumps++;
                __atomic_add_fetch(&gLsProgress, 1u, __ATOMIC_RELAXED);
            } else if (due > now) {
                uint64_t wait = (due - now) / HostClockSpeed();     // EE ns -> host ns
                if (gGsWait)                 // round FP3: main draws: the lock released, and its end wakes this
                    TimedWait(&gIdleCv, HostNs() + wait);
                else if (gPresenter && (self != &gThreads[1] || MainWaitsForTick()))
                    IdleWait(wait);          // round F1: main presents meanwhile
                else
                    SleepNs(wait);           // idle: every EE thread waits (the kernel lock stays held: no one runs)
            }
            if (gMaskedByDi)
                HostFatal("thread", "every EE thread waits with interrupts disabled (di)");
            Deliver();
            if (!Pick() && !AnySource() && !gGsWait) {
                DumpThreads();
                HostFatal("thread", "deadlock: every EE thread waits, and no alarm or vblank handler can wake one");
            }
            continue;
        }
        if (next == self) {
            self->state = THS_RUN;
            gRunning = (int)(self - gThreads);
            MainResumes(mainWaitFrom);
            FpGuardCheck();                  // round N0E: the FP control state every tick starts with
            return;
        }
        if (self->state == THS_RUN)
            self->state = THS_READY;         // preempted: keeps its place (seq) at the front of its priority
        next->state = THS_RUN;
        gRunning = (int)(next - gThreads);
        if (!next->hasHost)
            StartHost(next);
        else
            pthread_cond_signal(&next->cv);
        if (self->state == THS_DORMANT || !self->used || self->killed)
            return;
        while (gRunning != (int)(self - gThreads) && !self->killed) {
            if (gPumpWanted && self == &gThreads[1]) {   // round P1: a vblank waits for main's input pump
                gPumpWanted = 0;
                MainPumps();
                gPumpSerial++;
                pthread_cond_broadcast(&gPumpCv);
                continue;
            }
            if (gPresenter && self == &gThreads[1] && MainWaitsForTick()) {
                // round F1: main presents while it waits for the next tick, the lock released (the other threads run
                // on); a picture starts only when it can be done by the next vblank, so it never holds main's next
                // tick back. Not in the waits inside a tick (F1_05): a load's I/O waits would last a picture longer
                uint64_t at = gPresenter->next(), now = HostNs();
                if (at && at <= now) {
                    uint64_t vblank = EeToHostNs(gNextVblank);
                    int presented;
                    gMainPresenting = 1;
                    pthread_mutex_unlock(&gK);
                    presented = gPresenter->present(vblank, vblank, 1);
                    pthread_mutex_lock(&gK);
                    gMainPresenting = 0;
                    pthread_cond_broadcast(&gPumpCv);   // round R2: a vblank may wait for this picture's pump
                    if (!presented && gRunning != (int)(self - gThreads) && !gPumpWanted)
                        TimedWait(&self->cv, vblank > now + 1000000u ? vblank : now + 1000000u);
                    continue;
                }
                if (at) {
                    // round R2: a precise sleep, the lock released, until the picture or the vblank (a timed wait
                    // ends up to a millisecond late on Windows). Nothing wakes main before the vblank: its tick and
                    // the vblank's input pump (gPumpWanted) both come with it
                    uint64_t until = EeToHostNs(gNextVblank);
                    until = at < until ? at : until;
                    pthread_mutex_unlock(&gK);
                    if (until > now)
                        SleepNs(until - now);
                    pthread_mutex_lock(&gK);
                    continue;
                }
            }
            pthread_cond_wait(&self->cv, &gK);
        }
        if (self->killed) {
            self->killed = 0;
            self->hasHost = 0;
            pthread_mutex_unlock(&gK);
            pthread_exit(NULL);
        }
        self->state = THS_RUN;
        MainResumes(mainWaitFrom);
        FpGuardCheck();                      // round N0E: a picture presented meanwhile (a driver) may have changed it
        return;
    }
}

static void* HostThreadMain(void* p)
{
    int id = (int)(intptr_t)p;
    EeThread* t = &gThreads[id];

    pthread_mutex_lock(&gK);
    tSelf = id;
    t->host = pthread_self();
    while (gRunning != id)
        pthread_cond_wait(&t->cv, &gK);
    pthread_mutex_unlock(&gK);
    FpTrapThreadInit();             // SSX3_FPTRAP: MXCSR is per thread
    FpGuardCheck();                 // round N0E: and its x87 precision (a Windows thread starts with 53 bits)
    t->entry(t->arg);
    // the entry returned: ExitThread
    KLock();
    t->state = THS_DORMANT;
    t->hasHost = 0;
    Reschedule(t);
    pthread_mutex_unlock(&gK);
    return NULL;
}

/** Kernel call entry: lock, deliver due interrupts. */
static EeThread* KEnter(void)
{
    EeThread* self = KLock();
    Deliver();
    return self;
}

/** Kernel call exit: switch if another thread should run, unlock. */
static void KLeave(EeThread* self)
{
    Reschedule(self);
    KUnlock();
}

// ---- round FP3: main waits for the graphics (docs/port/FRAMERATE.md section 14) -----------------------------------

static int gGsWaitOn = -1;                  // SSX3_GS_WAIT (a test switch): 0 off; -1 not read yet
static unsigned long long gGsYields, gGsReclaimNs, gGsReclaimMaxNs;
#define IDLER MAX_THREADS                   // the idler's baton id: no EE thread (ThreadAt gives none for it)
static int gIdlerUp;                        // the idler's host thread runs

/** Hands the baton to ready thread @p next (the lock held), starting its host thread if it has none. */
static void HandTo(EeThread* next)
{
    next->state = THS_RUN;
    gRunning = (int)(next - gThreads);
    if (!next->hasHost)
        StartHost(next);
    else
        pthread_cond_signal(&next->cv);
}

/**
 * Round FP3: the idler, a host thread that holds the baton while main draws without it and no EE thread is ready (as
 * the idle wait of Reschedule, which runs on the thread that blocked): it waits for the next interrupt, the lock
 * released, delivers it (the handlers run here, as on any baton holder) and hands the baton to a thread it made ready.
 * So the vblanks (the timer thread's pad lines), the alarms (THREAD_yieldticks' sleeps, the sound driver's buffer
 * requests) and the disc callbacks keep their time during a slow picture. HostGsWaitEnd takes the baton from it.
 */
static void* IdlerMain(void* arg)
{
    (void)arg;
    FpTrapThreadInit();                     // the handlers' FP state: as on an EE thread (HostThreadMain)
    pthread_mutex_lock(&gK);
    tSelf = IDLER;
    FpGuardCheck();
    for (;;) {
        EeThread* next;
        uint64_t due, now;
        if (gRunning != IDLER) {
            pthread_cond_wait(&gIdleCv, &gK);
            continue;
        }
        due = NextDue();
        now = NowNs();
        if (due > now)
            TimedWait(&gIdleCv, HostNs() + (due - now) / HostClockSpeed());
        if (gRunning != IDLER)
            continue;                       // main took the baton back (HostGsWaitEnd)
        Deliver();
        next = Pick();
        if (next)
            HandTo(next);
    }
    return NULL;
}

/**
 * Round FP3: main is about to draw or present a picture, or to wait for the render thread to take its tick: on the PS2
 * the EE then waits for the GS (a DMA end, the vsync) and the lower priority threads (the loader, the streaming) run
 * meanwhile. Here main held the baton through each picture, so while every picture was slower than a tick main never
 * waited for one and those threads never ran: a slow PC stopped loading. A kernel entry (the interrupts due are
 * delivered and a higher priority thread runs first, as on every kernel call), then main waits (WAIT_GS) and the
 * best ready thread takes the baton, or, with none ready, the idler (IdlerMain); the scheduler goes on without main
 * (an idle wait releases the lock: HostGsWaitEnd ends it). Nothing in lockstep (pictures cost no virtual time: the
 * classic gate's scheduling is unchanged), off main, nested, inside a handler or with SSX3_GS_WAIT=0 (a test switch).
 * Until HostGsWaitEnd main must not call the kernel nor touch what an EE thread may change: it draws from the draw
 * list with the back end's lock.
 *
 * Faithful: the PS2's EE thread waits for the GS's picture in a kernel wait (a DMA end or vsync semaphore), and the
 * scheduler runs the best ready thread meanwhile; a thread that outranks main and is readied by an interrupt runs at
 * once. Here main's picture is drawn on its host thread while the baton goes on; when it is done main is ready again
 * and outranks the loader, so it takes the baton back at the loader's next kernel entry, as every preemption here.
 * @return a token for HostGsWaitEnd: 1 when the baton was handed on, 0 when main kept it (nothing changed)
 */
int HostGsWaitBegin(void)
{
    EeThread* self;
    EeThread* next;
    if (gGsWaitOn < 0) {
        const char* v = getenv("SSX3_GS_WAIT");
        gGsWaitOn = !(v && *v == '0');
    }
    if (!gGsWaitOn || tSelf != 1 || gRunning != 1 || gGsWait || HostLockstep() > 0)
        return 0;
    self = KEnter();
    if (gInHandler || gMaskedByDi) {
        KUnlock();
        return 0;
    }
    Reschedule(self);                       // the threads the delivery made ready that outrank main run first
    if (!gIdlerUp) {
        pthread_t th;
        if (pthread_create(&th, NULL, IdlerMain, NULL)) {
            KUnlock();
            return 0;                       // no idler: main draws with the baton, as before
        }
        pthread_detach(th);
        gIdlerUp = 1;
    }
    self->state = THS_WAIT;
    self->waitType = WAIT_GS;
    self->waitId = 0;
    gGsWait = 1;
    gGsYields++;
    next = Pick();
    if (next) {
        HandTo(next);
    } else {                                // every other thread waits: the idler keeps their interrupts coming
        gRunning = IDLER;
        pthread_cond_broadcast(&gIdleCv);
    }
    KUnlock();
    return 1;
}

/**
 * Round FP3: main's picture is done (@p token: HostGsWaitBegin's). Main is ready again and takes the baton back at
 * the running thread's next kernel entry (a preemption, as when a vblank readies a thread that outranks the one
 * running), or at once from an idle wait; it pumps meanwhile when a vblank asks.
 */
void HostGsWaitEnd(int token)
{
    EeThread* self = &gThreads[1];
    uint64_t t0;
    if (!token)
        return;
    pthread_mutex_lock(&gK);
    t0 = HostNs();
    gGsWait = 0;
    self->state = THS_READY;
    self->waitType = WAIT_NONE;
    if (gRunning == IDLER)
        gRunning = 1;                       // the idler held it: at once
    pthread_cond_broadcast(&gIdleCv);       // (an idle wait, the idler's or a thread's, ends)
    while (gRunning != 1) {
        if (gPumpWanted) {                  // round P1: a vblank waits for main's input pump
            gPumpWanted = 0;
            MainPumps();
            gPumpSerial++;
            pthread_cond_broadcast(&gPumpCv);
            continue;
        }
        pthread_cond_wait(&self->cv, &gK);
    }
    self->state = THS_RUN;
    t0 = HostNs() - t0;
    gGsReclaimNs += t0;
    if (t0 > gGsReclaimMaxNs)
        gGsReclaimMaxNs = t0;
    MainResumes(HostNs() - t0);             // HostMainWaitNs: the wait for the baton (the picture is main's work)
    FpGuardCheck();                         // round N0E: the picture (a driver) may have changed the FP state
    pthread_mutex_unlock(&gK);
}

void HostGsWaitStats(unsigned long long* yields, unsigned long long* reclaimNs, unsigned long long* reclaimMaxNs)
{
    *yields = gGsYields;
    *reclaimNs = gGsReclaimNs;
    *reclaimMaxNs = gGsReclaimMaxNs;
}

// ---- threads ---------------------------------------------------------------------------------------------------

int CreateThread(ThreadParam* p)
{
    EeThread* self = KEnter();
    int i;
    for (i = 2; i < MAX_THREADS && gThreads[i].used; i++) {
    }
    if (i == MAX_THREADS)
        HostFatal("thread", "CreateThread: more than %d threads", MAX_THREADS - 1);
    EeThread* t = &gThreads[i];
    memset(t, 0, sizeof *t);
    t->used = 1;
    t->state = THS_DORMANT;
    t->param = *p;
    t->entry = p->entry;
    t->priority = t->initPriority = p->initPriority;
    pthread_cond_init(&t->cv, NULL);
    HostLog("thread", "CreateThread %d: entry %p priority %d stack 0x%X", i, (void*)p->entry, p->initPriority,
            p->stackSize);
    KLeave(self);
    return i;
}

int StartThread(int id, void* arg)
{
    EeThread* self = KEnter();
    EeThread* t = ThreadAt(id);
    if (!t || t->state != THS_DORMANT) {
        KLeave(self);
        return -1;
    }
    t->arg = arg;
    t->priority = t->initPriority;
    t->wakeupCount = 0;
    MakeReady(t);
    KLeave(self);
    return id;
}

void ExitThread(void)
{
    EeThread* self = KEnter();
    self->state = THS_DORMANT;
    self->hasHost = 0;
    Reschedule(self);
    KUnlock();
    pthread_exit(NULL);
}

void ExitDeleteThread(void)
{
    EeThread* self = KEnter();
    self->state = THS_DORMANT;
    self->used = 0;
    self->hasHost = 0;
    Reschedule(self);
    KUnlock();
    pthread_exit(NULL);
}

static int Terminate(int id)
{
    EeThread* t = ThreadAt(id);
    if (!t || t == &gThreads[tSelf])
        return -1;
    if (t->hasHost && t->state != THS_DORMANT) {
        t->killed = 1;                         // its host thread waits for the baton: wake it to leave
        pthread_cond_signal(&t->cv);
    }
    t->hasHost = 0;
    t->state = THS_DORMANT;
    t->suspended = 0;
    t->waitType = WAIT_NONE;
    return id;
}

int TerminateThread(int id)
{
    EeThread* self = KEnter();
    int r = Terminate(id);
    KLeave(self);
    return r;
}

int iTerminateThread(int id)
{
    KLock();
    int r = Terminate(id);
    KUnlock();
    return r;
}

int DeleteThread(int id)
{
    EeThread* self = KEnter();
    EeThread* t = ThreadAt(id);
    int r = -1;
    if (t && t->state == THS_DORMANT && t != self) {
        t->used = 0;
        r = id;
    }
    KLeave(self);
    return r;
}

/** The calling host thread's EE thread id (0 for a host-only thread), without the kernel lock (host/plat/seam.c). */
int HostEeThreadSelf(void)
{
    return tSelf;
}

int GetThreadId(void)
{
    KLock();
    int id = tSelf;
    KUnlock();
    return id;
}

static int ChangePriority(int id, int priority)
{
    EeThread* t = ThreadAt(id);
    if (!t)
        return -1;
    int old = t->priority;
    t->priority = priority;
    if (t->state == THS_READY)
        t->seq = ++gSeq;                       // re-queued at the back of its new priority
    return old;
}

int ChangeThreadPriority(int id, int priority)
{
    EeThread* self = KEnter();
    int r = ChangePriority(id, priority);
    KLeave(self);
    return r;
}

int iChangeThreadPriority(int id, int priority)
{
    KLock();
    int r = ChangePriority(id, priority);
    KUnlock();
    return r;
}

static int Rotate(int priority)
{
    EeThread* first = NULL;
    int i;
    for (i = 1; i < MAX_THREADS; i++) {
        EeThread* t = &gThreads[i];
        if (Ready(t) && t->priority == priority && (!first || t->seq < first->seq))
            first = t;
    }
    if (first)
        first->seq = ++gSeq;                   // the head of that priority goes to its back
    return priority;
}

int RotateThreadReadyQueue(int priority)
{
    EeThread* self = KEnter();
    int r = Rotate(priority);
    KLeave(self);
    return r;
}

int iRotateThreadReadyQueue(int priority)
{
    KLock();
    int r = Rotate(priority);
    KUnlock();
    return r;
}

static int ReferStatus(int id, ThreadParam* info)
{
    EeThread* t = ThreadAt(id);
    if (!t)
        return -1;
    if (info) {
        *info = t->param;
        info->status = t->state | (t->suspended ? THS_SUSPEND : 0);
        info->entry = t->entry;
        info->initPriority = t->initPriority;
        info->currentPriority = t->priority;
        info->waitType = t->waitType;
        info->waitId = t->waitId;
        info->wakeupCount = t->wakeupCount;
    }
    return t->state | (t->suspended ? THS_SUSPEND : 0);
}

int ReferThreadStatus(int id, ThreadParam* info)
{
    EeThread* self = KEnter();
    int r = ReferStatus(id, info);
    KLeave(self);
    return r;
}

int iReferThreadStatus(int id, ThreadParam* info)
{
    KLock();
    int r = ReferStatus(id, info);
    KUnlock();
    return r;
}

/**
 * Round SP (fork issue #30): the caller, the baton's holder, lets every other ready EE thread run, whatever its
 * priority, until each waits; then it runs on. Pending device completions are delivered first, so a chain of disc
 * reads (the CD reader thread at priority 12 under main's 1, the stream's refills) goes on to its end. No time passes
 * for the kernel: no vblank or alarm is waited for, and with no other thread ready it returns at once. A section
 * commit streams its sections in within one frame with it (pc/net/freeride.cpp), where main's wait for the next
 * vblank let the reader refill one stream buffer a frame.
 */
void HostYieldEeThreads(void)
{
    EeThread* self = KEnter();
    const int priority = self->priority;
    self->priority = 0x7FFFFFFF;            // under every other: each ready thread runs first
    self->state = THS_READY;
    Reschedule(self);                       // back once no other thread is ready (Pick finds the caller)
    self->priority = priority;
    KLeave(self);
}

int SleepThread(void)
{
    EeThread* self = KEnter();
    if (self->wakeupCount > 0) {
        self->wakeupCount--;
    } else {
        self->state = THS_WAIT;
        self->waitType = WAIT_SLEEP;
        WAIT_FROM(self);
    }
    KLeave(self);
    return tSelf;
}

static int Wakeup(int id)
{
    EeThread* t = ThreadAt(id);
    if (!t || t->state == THS_DORMANT)
        return -1;
    if (t->state == THS_WAIT && t->waitType == WAIT_SLEEP)
        MakeReady(t);
    else
        t->wakeupCount++;
    return id;
}

int WakeupThread(int id)
{
    EeThread* self = KEnter();
    int r = Wakeup(id);
    KLeave(self);
    return r;
}

int iWakeupThread(int id)
{
    KLock();
    int r = Wakeup(id);
    KUnlock();
    return r;
}

int SuspendThread(int id)
{
    EeThread* self = KEnter();
    EeThread* t = ThreadAt(id);
    int r = -1;
    if (t && t->state != THS_DORMANT) {
        t->suspended = 1;
        r = id;
    }
    KLeave(self);
    return r;
}

int ResumeThread(int id)
{
    EeThread* self = KEnter();
    EeThread* t = ThreadAt(id);
    int r = -1;
    if (t && t->suspended) {
        t->suspended = 0;
        if (t->state == THS_READY)
            t->seq = ++gSeq;
        r = id;
    }
    KLeave(self);
    return r;
}

// ---- semaphores ------------------------------------------------------------------------------------------------

int CreateSema(SemaParam* p)
{
    EeThread* self = KEnter();
    int i;
    for (i = 1; i < MAX_SEMAS && gSemas[i].used; i++) {
    }
    if (i == MAX_SEMAS)
        HostFatal("thread", "CreateSema: more than %d semaphores", MAX_SEMAS - 1);
    gSemas[i].used = 1;
    gSemas[i].count = p->initCount;
    gSemas[i].maxCount = p->maxCount;
    gSemas[i].waiters = 0;
    KLeave(self);
    return i;
}

int DeleteSema(int id)
{
    EeThread* self = KEnter();
    int r = -1;
    if (id > 0 && id < MAX_SEMAS && gSemas[id].used) {
        int i;
        for (i = 1; i < MAX_THREADS; i++) {    // waiters are released (the EE returns an error to them)
            EeThread* t = &gThreads[i];
            if (t->used && t->state == THS_WAIT && t->waitType == WAIT_SEMA && t->waitId == id)
                MakeReady(t);
        }
        gSemas[id].used = 0;
        r = id;
    }
    KLeave(self);
    return r;
}

static int Signal(int id)
{
    EeThread* first = NULL;
    int i;
    if (id <= 0 || id >= MAX_SEMAS || !gSemas[id].used)
        return -1;
    for (i = 1; i < MAX_THREADS; i++) {        // FIFO: the waiter that has waited longest
        EeThread* t = &gThreads[i];
        if (t->used && t->state == THS_WAIT && t->waitType == WAIT_SEMA && t->waitId == id &&
            (!first || t->seq < first->seq))
            first = t;
    }
    if (first) {
        gSemas[id].waiters--;
        MakeReady(first);
    } else if (gSemas[id].maxCount <= 0 || gSemas[id].count < gSemas[id].maxCount) {
        gSemas[id].count++;
    }
    return id;
}

int SignalSema(int id)
{
    EeThread* self = KEnter();
    int r = Signal(id);
    KLeave(self);
    return r;
}

int iSignalSema(int id)
{
    KLock();
    int r = Signal(id);
    KUnlock();
    return r;
}

static void (*gMainWaitHook)(void);         // round N0A3: HostSetMainWaitHook
static int gMainWaitSema;

void HostSetMainWaitHook(void (*hook)(void), int sema)
{
    gMainWaitSema = sema;
    gMainWaitHook = hook;
}

int WaitSema(int id)
{
    EeThread* self = KEnter();
    if (id <= 0 || id >= MAX_SEMAS || !gSemas[id].used) {
        KLeave(self);
        return -1;
    }
    if (gMainWaitHook && id == gMainWaitSema && self == &gThreads[1])
        gMainWaitHook();
    if (gSemas[id].count > 0) {
        gSemas[id].count--;
    } else {
        if (gInHandler)
            HostFatal("thread", "WaitSema(%d) inside an interrupt handler", id);
        self->state = THS_WAIT;
        self->waitType = WAIT_SEMA;
        self->waitId = id;
        WAIT_FROM(self);
        self->seq = ++gSeq;                    // FIFO order among the waiters
        gSemas[id].waiters++;
    }
    KLeave(self);
    return id;
}

int PollSema(int id)
{
    EeThread* self = KEnter();
    int r = -1;
    if (id > 0 && id < MAX_SEMAS && gSemas[id].used && gSemas[id].count > 0) {
        gSemas[id].count--;
        r = id;
    }
    KLeave(self);
    return r;
}

int iPollSema(int id)
{
    KLock();
    int r = -1;
    if (id > 0 && id < MAX_SEMAS && gSemas[id].used && gSemas[id].count > 0) {
        gSemas[id].count--;
        r = id;
    }
    KUnlock();
    return r;
}

// ---- alarms ----------------------------------------------------------------------------------------------------

static int AddAlarm(unsigned short ticks, void (*handler)(int, unsigned short, void*), void* arg)
{
    int i;
    for (i = 0; i < MAX_ALARMS && gAlarms[i].used; i++) {
    }
    if (i == MAX_ALARMS)
        return -1;
    gAlarms[i].used = 1;
    gAlarms[i].ticks = ticks;
    gAlarms[i].due = NowNs() + (uint64_t)ticks * HSYNC_NS;
    gAlarms[i].handler = handler;
    gAlarms[i].arg = arg;
    return i;
}

/** SetAlarm(ticks, handler, arg): calls handler(id, ticks, arg) as an interrupt after @p ticks H-syncs. */
int SetAlarm(unsigned short ticks, void (*handler)(int, unsigned short, void*), void* arg)
{
    EeThread* self = KEnter();
    int r = AddAlarm(ticks, handler, arg);
    KLeave(self);
    return r;
}

int iSetAlarm(unsigned short ticks, void (*handler)(int, unsigned short, void*), void* arg)
{
    KLock();
    int r = AddAlarm(ticks, handler, arg);
    KUnlock();
    return r;
}

int ReleaseAlarm(int id)
{
    EeThread* self = KEnter();
    int r = -1;
    if (id >= 0 && id < MAX_ALARMS && gAlarms[id].used) {
        gAlarms[id].used = 0;
        r = id;
    }
    KLeave(self);
    return r;
}

// ---- interrupt handlers ----------------------------------------------------------------------------------------

static int AddHandler(EeHandler* table, int cause, int version, void* fn, void* arg)
{
    int i;
    for (i = 0; i < MAX_HANDLERS && table[i].used; i++) {
    }
    if (i == MAX_HANDLERS)
        return -1;
    table[i].used = 1;
    table[i].cause = cause;
    table[i].version = version;
    table[i].fn = fn;
    table[i].arg = arg;
    table[i].order = ++gHandlerOrder;
    return i + 1;
}

static int RemoveHandler(EeHandler* table, int cause, int id)
{
    if (id < 1 || id > MAX_HANDLERS || !table[id - 1].used || table[id - 1].cause != cause)
        return -1;
    table[id - 1].used = 0;
    return id;
}

int AddIntcHandler(int cause, int (*handler)(int), int next)
{
    EeThread* self = KEnter();
    (void)next;
    int r = AddHandler(gIntc, cause, 1, (void*)handler, NULL);
    HostLog("thread", "AddIntcHandler(%d, %p) -> %d", cause, (void*)handler, r);
    KLeave(self);
    return r;
}

int AddIntcHandler2(int cause, int (*handler)(int, void*, void*), int next, void* arg)
{
    EeThread* self = KEnter();
    (void)next;
    int r = AddHandler(gIntc, cause, 2, (void*)handler, arg);
    HostLog("thread", "AddIntcHandler2(%d, %p, arg %p) -> %d", cause, (void*)handler, arg, r);
    KLeave(self);
    return r;
}

int RemoveIntcHandler(int cause, int id)
{
    EeThread* self = KEnter();
    int r = RemoveHandler(gIntc, cause, id);
    KLeave(self);
    return r;
}

int AddDmacHandler(int channel, int (*handler)(int), int next)
{
    EeThread* self = KEnter();
    (void)next;
    int r = AddHandler(gDmac, channel, 1, (void*)handler, NULL);
    HostLog("thread", "AddDmacHandler(%d, %p) -> %d (never called: no DMA on the host)", channel, (void*)handler, r);
    KLeave(self);
    return r;
}

int AddDmacHandler2(int channel, int (*handler)(int, void*, void*), int next, void* arg)
{
    EeThread* self = KEnter();
    (void)next;
    int r = AddHandler(gDmac, channel, 2, (void*)handler, arg);
    HostLog("thread", "AddDmacHandler2(%d, %p) -> %d (never called: no DMA on the host)", channel, (void*)handler, r);
    KLeave(self);
    return r;
}

int RemoveDmacHandler(int channel, int id)
{
    EeThread* self = KEnter();
    int r = RemoveHandler(gDmac, channel, id);
    KLeave(self);
    return r;
}

/** EnableIntc(cause): returns 1 if it changed the mask, else 0. */
int EnableIntc(int cause)
{
    EeThread* self = KEnter();
    int r = !(gIntcMask & (1u << cause));
    gIntcMask |= 1u << cause;
    KLeave(self);
    return r;
}

int DisableIntc(int cause)
{
    EeThread* self = KEnter();
    int r = !!(gIntcMask & (1u << cause));
    gIntcMask &= ~(1u << cause);
    KLeave(self);
    return r;
}

/** EnableDmac(channel): sets the channel's D_STAT.CIM (eedevices.c); returns 1 if it changed, else 0. */
int EnableDmac(int channel)
{
    EeThread* self = KEnter();
    int r = !HwDmacEnable(channel, 1);
    KLeave(self);
    return r;
}

int DisableDmac(int channel)
{
    EeThread* self = KEnter();
    int r = HwDmacEnable(channel, 0);
    KLeave(self);
    return r;
}

// ---- di / ei (plat/eesystem.h) -----------------------------------------------------------------------------------

/** `di`: masks interrupt delivery until PlatEnableInterrupts. Inside a handler interrupts are masked anyway. */
void PlatDisableInterrupts(void)
{
    if (!gInHandler)
        gMaskedByDi = 1;
}

/** `ei`: unmasks delivery; what came due meanwhile is delivered at the next kernel call. */
void PlatEnableInterrupts(void)
{
    if (!gInHandler)
        gMaskedByDi = 0;
}

/** The number of vblanks delivered so far (for the boot log). */
unsigned long long HostVblankCount(void)
{
    return gVblankCount;
}

unsigned long long HostVblankCaughtUp(void)
{
    return gVblankCaughtUp;
}
