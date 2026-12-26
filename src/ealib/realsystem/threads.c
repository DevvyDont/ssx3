#include "common.h"
#include "ealib/filesys.h"
#include "ealib/threads.h"
#include "ealib/real.h"
#include "ealib/timer.h"
#include "sce/eekernel.h"

#ifdef SKIP_ASM
extern int D_004A30F0;
extern volatile int TIMER_ticks;
int TIMER_gettick(void);
int TIMER_getfrequency(void);
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_init);
#ifdef SKIP_ASM
/**
 * Sets up the thread layer for the main thread.
 *
 * Records the calling thread in the main-thread record THREAD_mainThread (signature 0x50533254 'PS2T', then the id from
 * GetThreadId), sets that thread's priority to 100 and creates the library mutex THREAD_libraryMutex with MUTEX_create. Called
 * by systemInit.
 */
void THREAD_init(void) {
    int mainThreadId = GetThreadId();
    THREAD_mainThread[0] = 0x50533254;
    THREAD_mainThread[1] = mainThreadId;
    ChangeThreadPriority(mainThreadId, 100);
    MUTEX_create(THREAD_libraryMutex);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_restore);
#ifdef SKIP_ASM
extern void MEM_clear_5068(int *, int) __asm__("MEM_clear");

/**
 * Shuts the thread layer down.
 *
 * Destroys the library mutex THREAD_libraryMutex (MUTEX_destroy) and clears the 8-byte main-thread record THREAD_mainThread that
 * THREAD_init filled. Nothing in the build calls it.
 */
void THREAD_restore(void) {
    MUTEX_destroy(THREAD_libraryMutex);
    MEM_clear_5068(THREAD_mainThread, 8);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_create);
#ifdef SKIP_ASM
extern void THREAD_createparam(int, int, int, int, int, int);

/**
 * Creates and starts a thread without a start parameter.
 *
 * Calls THREAD_createparam with the same arguments and a start parameter of 0.
 *
 * @param thread  the thread record to fill
 * @param entryProc  the thread's entry routine
 * @param stackAddr  the stack base
 * @param stackSize  the stack size in bytes
 * @param priority  the priority code (97-103, anything else means 100)
 */
void THREAD_create(int thread, int entryProc, int stackAddr, int stackSize, int priority) {
    THREAD_createparam(thread, entryProc, 0, stackAddr, stackSize, priority);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_createparam);
#ifdef SKIP_ASM
extern void StartThread(int, int);

struct sReq_50C8 {
    int w0;
    int a;
    int b;
    int c;
    int *tbl;
    int kind;
    int more[4];
};

int THREAD_createparam_a(int *self, int arg1, int arg2, int arg3, int arg4, int arg5) __asm__("THREAD_createparam");
/**
 * Creates a kernel thread and starts it with a parameter.
 *
 * Fills a ThreadParam on the stack (entry @p entryProc, stack @p stackAddr / @p stackSize, gp D_004A30F0, initial priority @p priority
 * when it is 97, 98, 99, 101, 102 or 103, else 100) and calls CreateThread. The id goes to the record's +4 even on
 * failure; on success the record's +0 gets the signature 0x50533254 ('PS2T') and the thread is started with StartThread
 * and @p startParam. THREAD_create calls it with a parameter of 0; the quadtree loader (gameLink_createThread) starts its thread
 * here.
 *
 * @param entryProc  the entry routine
 * @param startParam  the parameter StartThread passes to it
 * @param stackAddr  the stack base
 * @param stackSize  the stack size in bytes
 * @param priority  the priority code (97-103; anything else means 100)
 * @return 1 when the thread was created and started, 0 otherwise
 */
int THREAD_createparam_a(int *self, int entryProc, int startParam, int stackAddr, int stackSize, int priority) {
    struct sReq_50C8 req;
    int threadId;
    int kind;

    switch (priority) {
    case 97:
        kind = 97;
        break;
    case 98:
        kind = 98;
        break;
    case 99:
        kind = 99;
        break;
    case 101:
        kind = 101;
        break;
    case 102:
        kind = 102;
        break;
    case 103:
        kind = 103;
        break;
    default:
        kind = 100;
        break;
    }
    req.a = entryProc;
    req.b = stackAddr;
    req.c = stackSize;
    req.kind = kind;
    req.tbl = &D_004A30F0;
    threadId = CreateThread(&req);
    self[1] = threadId;
    if (threadId != 0) {
        self[0] = 0x50533254;
        StartThread(threadId, startParam);
        return 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_destroy);
#ifdef SKIP_ASM
extern int bInTimerSubroutine_51A0[] __asm__("bInTimerSubroutine");

/**
 * Ends and deletes a thread.
 *
 * Takes the thread id from the record (threadId), or the calling thread's when @p thread is -1, and reads its status
 * (iReferThreadStatus inside the timer interrupt, flag bInTimerSubroutine, else ReferThreadStatus). A thread that is running,
 * ready, waiting or suspended (status & 0xF) is terminated (iTerminateThread / TerminateThread) and deleted; a dormant
 * one (status & 0x10) is only deleted.
 *
 * @param thread  the thread record, or -1 for the calling thread
 */
void THREAD_destroy(THREAD *thread) {
    int threadId;
    int st[12];

    if (thread == (THREAD *)0xFFFFFFFF) {
        threadId = GetThreadId();
    } else {
        threadId = thread->threadId;
    }
    if (bInTimerSubroutine_51A0[0] != 0) {
        iReferThreadStatus(threadId, st);
    } else {
        ReferThreadStatus(threadId, st);
    }
    if (st[0] & 0xF) {
        if (bInTimerSubroutine_51A0[0] != 0) {
            iTerminateThread(threadId);
        } else {
            TerminateThread(threadId);
        }
        DeleteThread(threadId);
        return;
    }
    if (st[0] & 0x10) {
        DeleteThread(threadId);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/threads", THREAD_remove);
#ifdef SKIP_ASM
/**
 * Destroys a thread through THREAD_destroy. Nothing in the build calls it.
 *
 * @param thread  the thread record, or -1 for the calling thread
 */
void THREAD_remove(THREAD *thread) {
    THREAD_destroy(thread);
}
#endif

/**
 * Does nothing: an empty function that returns at once. Nothing in the build references it.
 */
void func_003E5288(void) {
}

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_wakeOnAlarm);
#ifdef SKIP_ASM
/**
 * Kernel alarm handler that wakes the thread THREAD_yieldticks put to sleep.
 *
 * THREAD_yieldticks sets an alarm with this handler and its own thread id as the argument, then sleeps; on expiry this
 * passes that id (@p threadId) to iWakeupThread.
 *
 * @param alarmId  the alarm id (unused)
 * @param alarmTime  the alarm time (unused)
 * @param threadId  the argument given to SetAlarm: the sleeping thread's id
 */
void THREAD_wakeOnAlarm(int alarmId, int alarmTime, int threadId) {
    iWakeupThread(threadId);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_yieldticks);
#ifdef SKIP_ASM
extern int f3B20_YT(int, char *, int) __asm__("SetAlarm");
extern int D_0DA0_YT[] __asm__("TIMER_hblankRate");
extern int D_0DE4_YT[] __asm__("bInTimerSubroutine");
extern char D_5E20_YT[] __asm__("D_00495E20");
extern char fE5290_YT[] __asm__("THREAD_wakeOnAlarm");

/**
 * Puts the calling thread to sleep for a number of library timer ticks, or just yields when given none.
 *
 * For @p numTicks > 0 it converts the ticks to H-blank counts (a0 times the H-blank rate TIMER_hblankRate, divided by the
 * tick rate), sets a kernel alarm whose handler wakes this thread, and sleeps; it aborts with "ERROR SETTING
 * WAKEUP ALARM" if the alarm can't be set. Otherwise it rotates the ready queue at the thread's current
 * priority (through iRotateThreadReadyQueue inside a timer handler).
 *
 * @param numTicks  ticks to sleep, or 0 or less to yield
 */
void THREAD_yieldticks(int numTicks) {
    int buf[12];
    int scaledTicks;
    if (numTicks > 0) {
        scaledTicks = ((numTicks * D_0DA0_YT[0]) / TIMER_getfrequency()) & 0xFFFF;
        if (f3B20_YT(scaledTicks, fE5290_YT, GetThreadId()) < 0) {
            REAL_abortmessage(D_5E20_YT);
        }
        SleepThread();
        return;
    }
    if (D_0DE4_YT[0] != 0) {
        iReferThreadStatus(GetThreadId(), buf);
        iRotateThreadReadyQueue(buf[6]);
        return;
    }
    ReferThreadStatus(GetThreadId(), buf);
    RotateThreadReadyQueue(buf[6]);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_yield);
#ifdef SKIP_ASM
extern int TIMERhz_5398 __asm__("TIMERhz");
extern int bInTimerSubroutine_5398 __asm__("bInTimerSubroutine");

/**
 * Yields the calling thread, for a number of milliseconds or just once.
 *
 * With @p ms nonzero it converts the milliseconds to ticks (ms * TIMERhz / 1000, at least 1) and sleeps with
 * THREAD_yieldticks. With 0 it rotates the ready queue at the thread's current priority (inside the timer interrupt,
 * flag bInTimerSubroutine, with iReferThreadStatus and iRotateThreadReadyQueue; else ReferThreadStatus and RotateThreadReadyQueue),
 * letting other threads of that priority run. Loading and streaming loops call it with 0 while they wait.
 *
 * @param ms  milliseconds to sleep, or 0 to yield once
 */
void THREAD_yield(int ms) {
    int info[12];
    if (ms != 0) {
        int yieldTicks = ms * TIMERhz_5398 / 1000;
        if (yieldTicks <= 0) {
            yieldTicks = 1;
        }
        THREAD_yieldticks(yieldTicks);
    } else if (bInTimerSubroutine_5398 != 0) {
        iReferThreadStatus(GetThreadId(), info);
        iRotateThreadReadyQueue(info[6]);
    } else {
        ReferThreadStatus(GetThreadId(), info);
        RotateThreadReadyQueue(info[6]);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_iscurrent);
#ifdef SKIP_ASM
/**
 * Tells whether a thread is the calling thread.
 *
 * For a null @p thread it compares GetThreadId with the main thread's id (THREAD_mainThread[1], set by THREAD_init); -1
 * always matches; otherwise it compares with the record's threadId. The file and stream code uses it with 0 to run the
 * sync tasks only on the main thread.
 *
 * @param thread  the thread record, 0 for the main thread, or -1 for the calling thread
 * @return 1 when it is the calling thread, 0 otherwise
 */
int THREAD_iscurrent(THREAD *thread) {
    int cur = GetThreadId();
    if (thread == 0) {
        return cur == THREAD_mainThread[1];
    }
    if (thread == (THREAD *)-1) {
        return 1;
    }
    return cur == thread->threadId;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_getpriority);
#ifdef SKIP_ASM
extern int bInTimerSubroutine_5498[] __asm__("bInTimerSubroutine");

/**
 * Returns a thread's current priority.
 *
 * Picks the id like THREAD_setpriority (0: main thread THREAD_mainThread[1], -1: calling thread, else the record's +4)
 * and reads the current-priority word (6) of its status (iReferThreadStatus inside the timer interrupt, else
 * ReferThreadStatus). Nothing in the build calls it.
 *
 * @param thread  the thread record, 0 for the main thread, or -1 for the calling thread
 * @return the thread's current priority
 */
int THREAD_getpriority(int *thread) {
    int sp[12];
    int threadId;
    if (thread == 0) {
        threadId = THREAD_mainThread[1];
    } else if (thread == (int *)-1) {
        threadId = GetThreadId();
    } else {
        threadId = thread[1];
    }
    if (bInTimerSubroutine_5498[0] != 0) {
        iReferThreadStatus(threadId, sp);
    } else {
        ReferThreadStatus(threadId, sp);
    }
    return sp[6];
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_setpriority);
#ifdef SKIP_ASM
extern int bInTimerSubroutine_5508[] __asm__("bInTimerSubroutine");

/**
 * Changes a thread's priority.
 *
 * Picks the id (0: main thread THREAD_mainThread[1], -1: calling thread, else the record's threadId) and calls
 * iChangeThreadPriority inside the timer interrupt (flag bInTimerSubroutine), ChangeThreadPriority otherwise.
 *
 * @param thread  the thread record, 0 for the main thread, or -1 for the calling thread
 * @param priority  the new kernel priority
 * @return 1
 */
int THREAD_setpriority(THREAD *thread, int priority) {
    int var_4;

    if (thread == 0) {
        var_4 = THREAD_mainThread[1];
    } else if (thread == (THREAD *)0xFFFFFFFF) {
        var_4 = GetThreadId();
    } else {
        var_4 = thread->threadId;
    }
    if (bInTimerSubroutine_5508[0] != 0) {
        iChangeThreadPriority(var_4, priority);
    } else {
        ChangeThreadPriority(var_4, priority);
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_testexit);
#ifdef SKIP_ASM
extern int bInTimerSubroutine_0DE4[] __asm__("bInTimerSubroutine");
/* THREAD: ealib/threads.h */

/**
 * Tells whether a thread has stopped running.
 *
 * Reads the status of the record's thread (threadId; iReferThreadStatus inside the timer interrupt, else
 * ReferThreadStatus).
 * Nothing in the build calls it.
 *
 * @param thread  the thread record
 * @return 1 when the thread is dormant (status bit 0x10) or the status is 0, else 0
 */
int THREAD_testexit(THREAD *thread) {
    struct { int v; char rest[44]; } st;
    int finished;

    if (bInTimerSubroutine_0DE4[0] != 0) {
        iReferThreadStatus(thread->threadId, &st);
    } else {
        ReferThreadStatus(thread->threadId, &st);
    }
    finished = 0;
    if ((st.v & 0x10) || st.v == 0) {
        finished = 1;
    }
    return finished;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/threads", THREAD_waitexit);
#ifdef SKIP_ASM
/**
 * Waits for a thread to finish.
 *
 * Polls the record's thread (+4) with ReferThreadStatus and stops when it is dormant (bit 0x10) or gone (status 0),
 * yielding with THREAD_yieldticks(0) between polls. A @p timeout of 0 waits for ever.
 *
 * Likely bug: with a nonzero timeout the loop only continues while the deadline (start tick + @p timeout) is already
 * past (deadline < now), so before the deadline it gives up after one yield.
 *
 * @param task  the thread record
 * @param timeout  ticks to wait, or 0 for no limit
 * @return 1 when the thread ended up dormant, 0 otherwise
 */
int THREAD_waitexit(int *task, int timeout) {
    int sp[12];
    int threadId;
    int deadline;

    deadline = TIMER_gettick() + timeout;
    threadId = task[1];
    do {
        ReferThreadStatus(threadId, sp);
        if ((sp[0] & 0x10) || sp[0] == 0) break;
        THREAD_yieldticks(0);
    } while (timeout == 0 || deadline < TIMER_gettick());
    return sp[0] == 0x10;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_exit);
#ifdef SKIP_ASM
/**
 * Ends the calling thread and deletes it (ExitDeleteThread). Nothing in the build calls it.
 */
void THREAD_exit(void) {
    ExitDeleteThread();
}
#endif
