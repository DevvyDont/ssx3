#include "common.h"
#include "ealib/filesys.h"
#include "ealib/mem.h"
#include "ealib/threads.h"
#include "ealib/real.h"
#include "ealib/timer.h"
#include "sce/eekernel.h"

extern int D_004A30F0;          // _gp

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_init);
#ifdef SKIP_ASM
// Sets up the thread layer for the main thread.
void THREAD_init(void) {
    int mainThreadId = GetThreadId();
    THREAD_mainThread.tag = kTHREAD_TAG;
    THREAD_mainThread.threadId = mainThreadId;
    ChangeThreadPriority(mainThreadId, 100);
    MUTEX_create(THREAD_libraryMutex);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_restore);
#ifdef SKIP_ASM
// Shuts the thread layer down. Nothing calls it.
void THREAD_restore(void) {
    MUTEX_destroy(THREAD_libraryMutex);
    MEM_clear(&THREAD_mainThread, sizeof(THREAD_mainThread));
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_create);
#ifdef SKIP_ASM
// Creates and starts a thread without a start parameter.
void THREAD_create(THREAD *thread, void (*entry)(void), void *stack, int stackSize, int priority) {
    THREAD_createparam(thread, entry, 0, stack, stackSize, priority);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_createparam);
#ifdef SKIP_ASM
// Creates a kernel thread and starts it. priority: 97 to 103, any other is 100, the main thread's.
int THREAD_createparam(THREAD *thread, void (*entry)(void), void *param, void *stack, int stackSize, int priority) {
    struct ThreadParam req;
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
    req.entry = entry;
    req.stack = stack;
    req.stackSize = stackSize;
    req.initPriority = kind;
    req.gpReg = &D_004A30F0;
    threadId = CreateThread(&req);
    thread->threadId = threadId;
    if (threadId != 0) {
        thread->tag = kTHREAD_TAG;
        StartThread(threadId, param);
        return 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_destroy);
#ifdef SKIP_ASM
// Ends and deletes a thread.
void THREAD_destroy(THREAD *thread) {
    int threadId;
    struct ThreadParam st;

    if (thread == THREAD_CURRENT) {
        threadId = GetThreadId();
    } else {
        threadId = thread->threadId;
    }
    if (bInTimerSubroutine != 0) {
        iReferThreadStatus(threadId, &st);
    } else {
        ReferThreadStatus(threadId, &st);
    }
    if (st.status & (THS_RUN | THS_READY | THS_WAIT | THS_SUSPEND)) {
        if (bInTimerSubroutine != 0) {
            iTerminateThread(threadId);
        } else {
            TerminateThread(threadId);
        }
        DeleteThread(threadId);
        return;
    }
    if (st.status & THS_DORMANT) {
        DeleteThread(threadId);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/threads", THREAD_remove);
#ifdef SKIP_ASM
// Destroys a thread through THREAD_destroy. Nothing calls it.
void THREAD_remove(THREAD *thread) {
    THREAD_destroy(thread);
}
#endif

// Does nothing: an empty function that returns at once. Nothing calls it.
void func_003E5288(void) {
}

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_wakeOnAlarm);
#ifdef SKIP_ASM
// Kernel alarm handler that wakes the thread THREAD_yieldticks put to sleep.
void THREAD_wakeOnAlarm(int alarmId, int alarmTime, int threadId) {
    iWakeupThread(threadId);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_yieldticks);
#ifdef SKIP_ASM
extern char D_00495E20[];

// Puts the calling thread to sleep for a number of library timer ticks, or just yields when given none.
void THREAD_yieldticks(int numTicks) {
    struct ThreadParam st;
    int scaledTicks;
    if (numTicks > 0) {
        scaledTicks = ((numTicks * TIMER_hblankRate) / TIMER_getfrequency()) & 0xFFFF;
        if (SetAlarm(scaledTicks, THREAD_wakeOnAlarm, GetThreadId()) < 0) {
            REAL_abortmessage(D_00495E20);
        }
        SleepThread();
        return;
    }
    if (bInTimerSubroutine != 0) {
        iReferThreadStatus(GetThreadId(), &st);
        iRotateThreadReadyQueue(st.currentPriority);
        return;
    }
    ReferThreadStatus(GetThreadId(), &st);
    RotateThreadReadyQueue(st.currentPriority);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_yield);
#ifdef SKIP_ASM
// Yields the calling thread, for a number of milliseconds or just once. With ms nonzero it converts the milliseconds
// to ticks (ms * TIMERhz / 1000, at least 1) and sleeps with THREAD_yieldticks.
void THREAD_yield(int ms) {
    struct ThreadParam st;
    if (ms != 0) {
        int yieldTicks = ms * TIMERhz / 1000;
        if (yieldTicks <= 0) {
            yieldTicks = 1;
        }
        THREAD_yieldticks(yieldTicks);
    } else if (bInTimerSubroutine != 0) {
        iReferThreadStatus(GetThreadId(), &st);
        iRotateThreadReadyQueue(st.currentPriority);
    } else {
        ReferThreadStatus(GetThreadId(), &st);
        RotateThreadReadyQueue(st.currentPriority);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_iscurrent);
#ifdef SKIP_ASM
// Tells whether a thread is the calling thread.
int THREAD_iscurrent(THREAD *thread) {
    int cur = GetThreadId();
    if (thread == 0) {
        return cur == THREAD_mainThread.threadId;
    }
    if (thread == THREAD_CURRENT) {
        return 1;
    }
    return cur == thread->threadId;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_getpriority);
#ifdef SKIP_ASM
// Returns a thread's current priority. Nothing calls it.
int THREAD_getpriority(THREAD *thread) {
    struct ThreadParam st;
    int threadId;
    if (thread == 0) {
        threadId = THREAD_mainThread.threadId;
    } else if (thread == THREAD_CURRENT) {
        threadId = GetThreadId();
    } else {
        threadId = thread->threadId;
    }
    if (bInTimerSubroutine != 0) {
        iReferThreadStatus(threadId, &st);
    } else {
        ReferThreadStatus(threadId, &st);
    }
    return st.currentPriority;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_setpriority);
#ifdef SKIP_ASM
// Changes a thread's priority.
int THREAD_setpriority(THREAD *thread, int priority) {
    int threadId;

    if (thread == 0) {
        threadId = THREAD_mainThread.threadId;
    } else if (thread == THREAD_CURRENT) {
        threadId = GetThreadId();
    } else {
        threadId = thread->threadId;
    }
    if (bInTimerSubroutine != 0) {
        iChangeThreadPriority(threadId, priority);
    } else {
        ChangeThreadPriority(threadId, priority);
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_testexit);
#ifdef SKIP_ASM
// Tells whether a thread has stopped running. Nothing calls it.
int THREAD_testexit(THREAD *thread) {
    struct ThreadParam st;
    int finished;

    if (bInTimerSubroutine != 0) {
        iReferThreadStatus(thread->threadId, &st);
    } else {
        ReferThreadStatus(thread->threadId, &st);
    }
    finished = 0;
    if ((st.status & THS_DORMANT) || st.status == 0) {
        finished = 1;
    }
    return finished;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/threads", THREAD_waitexit);
#ifdef SKIP_ASM
// Waits for a thread to finish. EA's slip: with a nonzero timeout the loop only continues while the deadline (start
// tick + timeout) is already past (deadline < now), so before the deadline it gives up after one yield.
int THREAD_waitexit(THREAD *thread, int timeout) {
    struct ThreadParam st;
    int threadId;
    int deadline;

    deadline = TIMER_gettick() + timeout;
    threadId = thread->threadId;
    do {
        ReferThreadStatus(threadId, &st);
        if ((st.status & THS_DORMANT) || st.status == 0) break;
        THREAD_yieldticks(0);
    } while (timeout == 0 || deadline < TIMER_gettick());
    return st.status == THS_DORMANT;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/threads", THREAD_exit);
#ifdef SKIP_ASM
// Ends the calling thread and deletes it (ExitDeleteThread). Nothing calls it.
void THREAD_exit(void) {
    ExitDeleteThread();
}
#endif
