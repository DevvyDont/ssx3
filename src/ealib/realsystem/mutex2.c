#include "common.h"
#include "ealib/filesys.h"
#include "ealib/threads.h"
#include "ealib/timer.h"
#include "sce/eekernel.h"

//100%
INCLUDE_ASM("ealib/realsystem/mutex2", MUTEX_create);
#ifdef SKIP_ASM
// Creates a recursive mutex: no owner, count 0, and a binary semaphore (CreateSema, max and initial count 1).
int MUTEX_create(void *mutex) {
    PS2MUTEX *pmutex = mutex;
    struct SemaParam optParam;
    pmutex->lockcount = 0;
    pmutex->lockthreadid = 0;
    optParam.maxCount = 1;
    optParam.initCount = 1;
    pmutex->mutex = CreateSema(&optParam);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/mutex2", MUTEX_destroy);
#ifdef SKIP_ASM
// Destroys a mutex by deleting its kernel semaphore (DeleteSema on PS2MUTEX::mutex).
void MUTEX_destroy(void *mutex) {
    PS2MUTEX *pmutex = mutex;
    DeleteSema(pmutex->mutex);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/mutex2", MUTEX_lock);
#ifdef SKIP_ASM
// Locks a recursive mutex: a thread that already owns it only bumps the count, others wait on its semaphore.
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
// Releases one level of a recursive EA mutex.
void MUTEX_unlock(void *mutex) {
    PS2MUTEX *pmutex = mutex;
    if (pmutex->lockthreadid == GetThreadId()) {
        if (--pmutex->lockcount != 0) return;
        pmutex->lockthreadid = 0;
    }
    if (bInTimerSubroutine != 0) {
        iSignalSema(pmutex->mutex);
    } else {
        SignalSema(pmutex->mutex);
    }
}
#endif
