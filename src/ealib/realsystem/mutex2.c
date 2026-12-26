#include "common.h"
#include "ealib/filesys.h"
#include "ealib/threads.h"
#include "sce/eekernel.h"

//100%
INCLUDE_ASM("ealib/realsystem/mutex2", MUTEX_create);
#ifdef SKIP_ASM
/* the Sony EE kernel's semaphore parameters (eekernel.h) */
struct SemaParam {
    int currentCount;
    int maxCount;
    int initCount;
    int numWaitThreads;
    unsigned int attr;
    unsigned int option;
};
extern int CreateSema_view(struct SemaParam *) __asm__("CreateSema");

/**
 * Creates a recursive mutex: no owner, count 0, and a binary semaphore (CreateSema, max and initial count 1).
 *
 * @param mutex  the mutex (a MUTEX handle; PS2MUTEX layout)
 * @return 0
 */
int MUTEX_create(void *mutex) {
    PS2MUTEX *pmutex = mutex;
    struct SemaParam optParam;
    pmutex->lockcount = 0;
    pmutex->lockthreadid = 0;
    optParam.maxCount = 1;
    optParam.initCount = 1;
    pmutex->mutex = CreateSema_view(&optParam);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/mutex2", MUTEX_destroy);
#ifdef SKIP_ASM
/**
 * Destroys a mutex by deleting its kernel semaphore (DeleteSema on PS2MUTEX::mutex).
 *
 * Used for the library mutex (THREAD_restore), memory classes (MEMCLASS::remove), the file system, async files,
 * streams, the quadtree loader and cCommSystem's destructor.
 *
 * @param mutex  the mutex
 */
void MUTEX_destroy(void *mutex) {
    PS2MUTEX *pmutex = mutex;
    DeleteSema(pmutex->mutex);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/mutex2", MUTEX_lock);
#ifdef SKIP_ASM
/**
 * Locks a recursive mutex: a thread that already owns it only bumps the count, others wait on its semaphore.
 *
 * @param mutex  the mutex (On Tour MUTEX*; PS2MUTEX layout)
 */
void MUTEX_lock(void *mutex) {
    PS2MUTEX *pmutex = mutex;
    if (pmutex->lockthreadid == GetThreadId()) {
        pmutex->lockcount = pmutex->lockcount + 1;
        return;
    }
    WaitSema(pmutex->mutex);
    pmutex->lockthreadid = GetThreadId();
    pmutex->lockcount = pmutex->lockcount + 1;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/mutex2", MUTEX_unlock);
#ifdef SKIP_ASM
extern int bInTimerSubroutine_5760[] __asm__("bInTimerSubroutine");

/**
 * Releases one level of a recursive EA mutex.
 *
 * When the calling thread owns it, the lock count drops by one and only a count of 0 clears the owner and
 * signals the semaphore. A caller that does not own it signals the semaphore anyway. Inside a timer handler
 * the interrupt-safe signal is used.
 *
 * @param mutex  the mutex (PS2MUTEX layout: lockthreadid, lockcount, the semaphore)
 */
void MUTEX_unlock(void *mutex) {
    PS2MUTEX *pmutex = mutex;
    if (pmutex->lockthreadid == GetThreadId()) {
        if (--pmutex->lockcount != 0) return;
        pmutex->lockthreadid = 0;
    }
    if (bInTimerSubroutine_5760[0] != 0) {
        iSignalSema(pmutex->mutex);
    } else {
        SignalSema(pmutex->mutex);
    }
}
#endif
