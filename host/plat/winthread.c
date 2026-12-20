// Host platform layer, Windows only: the POSIX threads the port uses, on Win32's own primitives (round AV;
// docs/port/ANTIVIRUS.md, docs/port/WIN32.md "Imports").
//
// Until round AV the Windows build linked winpthreads (mingw's libwinpthread, statically). The object that holds its
// pthread_create also holds its asynchronous cancel and its process-wide scheduling, so every exe that starts a
// thread imported SuspendThread, GetThreadContext, SetThreadContext, ResumeThread, DuplicateHandle,
// Get/SetProcessAffinityMask and OutputDebugStringA; its sched.o added OpenProcess, its clock object SetSystemTime
// (clock_settime). Together that is the import table antivirus heuristics read as code injection's, and the game
// calls none of them. This file implements what the port does call, against mingw's own <pthread.h> (its types:
// pthread_t, pthread_mutex_t and pthread_cond_t are pointer-sized handles; the static initialisers are -1, -2, -3), so
// the link takes these and host_win32.py links no -lpthread at all.
//
// Here: threads (create with a stack size and the detached state, join, detach, exit, self, equal), mutexes (normal,
// error-checking, recursive; trylock), condition variables (wait, timed waits, signal, broadcast), once,
// clock_gettime and nanosleep. Not here: cancel, keys, rwlocks, barriers, semaphores, spin locks, other attributes:
// a new use of one fails the link with that symbol undefined; add it here (never -lpthread back).
//
// Behaviour kept from winpthreads: a thread's stack size is its initial commit (as winpthreads passes it to
// _beginthreadex); *th is set before the thread runs (winpthreads created it suspended for that); a normal mutex may be
// unlocked by another thread; a recursive mutex held once is released whole by a condition wait; relative waits round
// up to whole milliseconds (the 1 ms timer period: plat/wincrash.c). The PS2 build never compiles this file
// (configure.py globs only src/ and asm/); on Linux it is empty (the system's pthreads).
#ifdef _WIN32

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00         // GetSystemTimePreciseAsFileTime (Windows 8 and later; the game needs 10)
#endif
#include <windows.h>
#include <errno.h>
#include <process.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

// ---- threads ------------------------------------------------------------------------------------------------------

/** A thread pthread_create started; its pthread_t is this record's address. */
typedef struct sThread {
    HANDLE handle;                  ///< _beginthreadex's
    void* (*fn)(void*);
    void* arg;
    void* ret;                      ///< fn's result or pthread_exit's value, for pthread_join
    volatile LONG refs;             ///< the thread's own and its pthread_t's (join or detach gives that one back)
} sThread;

static __thread sThread* tSelf;     // the calling thread's record (0: a thread pthread_create did not start)

/** Gives back one reference to @p t; the last frees it. */
static void Release(sThread* t)
{
    if (InterlockedDecrement(&t->refs) == 0) {
        CloseHandle(t->handle);
        free(t);
    }
}

static unsigned __stdcall ThreadStart(void* p)
{
    sThread* t = (sThread*)p;
    tSelf = t;
    t->ret = t->fn(t->arg);
    tSelf = 0;
    Release(t);
    return 0;
}

int pthread_create(pthread_t* th, const pthread_attr_t* attr, void* (*fn)(void*), void* arg)
{
    sThread* t = (sThread*)calloc(1, sizeof *t);
    uintptr_t h;
    if (!t)
        return EAGAIN;
    t->fn = fn;
    t->arg = arg;
    t->refs = 2;
    *th = (pthread_t)t;
    h = _beginthreadex(NULL, attr ? (unsigned)attr->s_size : 0, ThreadStart, t, 0, NULL);
    if (!h) {
        free(t);
        return EAGAIN;
    }
    t->handle = (HANDLE)h;          // before any Release can come from the caller's side (it has t only now)
    if (attr && (attr->p_state & PTHREAD_CREATE_DETACHED))
        Release(t);
    return 0;
}

/** A thread we did not start has an odd pthread_t from its thread id: never a record's (they are aligned). */
pthread_t pthread_self(void)
{
    return tSelf ? (pthread_t)tSelf : ((pthread_t)GetCurrentThreadId() << 1) | 1;
}

int pthread_equal(pthread_t a, pthread_t b)
{
    return a == b;
}

int pthread_join(pthread_t th, void** res)
{
    sThread* t = (sThread*)th;
    if (!th || (th & 1))
        return ESRCH;
    if (t == tSelf)
        return EDEADLK;
    WaitForSingleObject(t->handle, INFINITE);
    if (res)
        *res = t->ret;
    Release(t);
    return 0;
}

int pthread_detach(pthread_t th)
{
    if (!th || (th & 1))
        return ESRCH;
    Release((sThread*)th);
    return 0;
}

void pthread_exit(void* res)
{
    sThread* t = tSelf;
    if (t) {
        t->ret = res;
        tSelf = 0;
        Release(t);
    }
    _endthreadex(0);
    for (;;) {
    }
}

int pthread_attr_init(pthread_attr_t* a)
{
    a->p_state = PTHREAD_CREATE_JOINABLE;
    a->stack = 0;
    a->s_size = 0;
    a->param.sched_priority = 0;
    return 0;
}

int pthread_attr_destroy(pthread_attr_t* a)
{
    (void)a;
    return 0;
}

int pthread_attr_setstacksize(pthread_attr_t* a, size_t size)
{
    a->s_size = size;
    return 0;
}

int pthread_attr_setdetachstate(pthread_attr_t* a, int flag)
{
    if (flag != PTHREAD_CREATE_JOINABLE && flag != PTHREAD_CREATE_DETACHED)
        return EINVAL;
    a->p_state = (a->p_state & ~(unsigned)PTHREAD_CREATE_DETACHED) | (unsigned)flag;
    return 0;
}

int pthread_once(pthread_once_t* once, void (*fn)(void))
{
    long expect = 0;
    if (__atomic_load_n(once, __ATOMIC_ACQUIRE) == 2)
        return 0;
    if (__atomic_compare_exchange_n(once, &expect, 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
        fn();
        __atomic_store_n(once, 2, __ATOMIC_RELEASE);
        return 0;
    }
    while (__atomic_load_n(once, __ATOMIC_ACQUIRE) != 2)
        SwitchToThread();
    return 0;
}

// ---- mutexes ------------------------------------------------------------------------------------------------------

/** A mutex: a slim reader / writer lock taken exclusively, its owner and depth (recursive, error-checking). */
typedef struct sMutex {
    SRWLOCK lock;
    DWORD owner;                    ///< the holder's thread id (0: free)
    int count;                      ///< the recursive depth
    int type;                       ///< PTHREAD_MUTEX_NORMAL / _ERRORCHECK / _RECURSIVE
} sMutex;

/** @p type's new record, or 0. */
static intptr_t NewMutex(int type)
{
    sMutex* x = (sMutex*)calloc(1, sizeof *x);     // zero: SRWLOCK_INIT
    if (x)
        x->type = type;
    return (intptr_t)x;
}

/** The record behind @p m, made at its first use when @p m holds a static initialiser; 0 when there is none. */
static sMutex* MutexOf(pthread_mutex_t* m)
{
    intptr_t v = __atomic_load_n(m, __ATOMIC_ACQUIRE), x;
    if (v != PTHREAD_NORMAL_MUTEX_INITIALIZER && v != PTHREAD_ERRORCHECK_MUTEX_INITIALIZER
            && v != PTHREAD_RECURSIVE_MUTEX_INITIALIZER)
        return (sMutex*)v;
    x = NewMutex(v == PTHREAD_NORMAL_MUTEX_INITIALIZER ? PTHREAD_MUTEX_NORMAL
                 : v == PTHREAD_ERRORCHECK_MUTEX_INITIALIZER ? PTHREAD_MUTEX_ERRORCHECK : PTHREAD_MUTEX_RECURSIVE);
    if (!x)
        return 0;
    if (!__atomic_compare_exchange_n(m, &v, x, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
        free((void*)x);             // another thread's first use came first: v is its record
        return (sMutex*)v;
    }
    return (sMutex*)x;
}

int pthread_mutexattr_init(pthread_mutexattr_t* a)
{
    *a = PTHREAD_MUTEX_NORMAL;
    return 0;
}

int pthread_mutexattr_destroy(pthread_mutexattr_t* a)
{
    (void)a;
    return 0;
}

int pthread_mutexattr_settype(pthread_mutexattr_t* a, int type)
{
    if (type != PTHREAD_MUTEX_NORMAL && type != PTHREAD_MUTEX_ERRORCHECK && type != PTHREAD_MUTEX_RECURSIVE)
        return EINVAL;
    *a = (unsigned)type;
    return 0;
}

int pthread_mutex_init(pthread_mutex_t* m, const pthread_mutexattr_t* a)
{
    intptr_t x = NewMutex(a ? (int)*a : PTHREAD_MUTEX_NORMAL);
    if (!x)
        return ENOMEM;
    *m = x;
    return 0;
}

int pthread_mutex_destroy(pthread_mutex_t* m)
{
    intptr_t v = *m;
    if (v != PTHREAD_NORMAL_MUTEX_INITIALIZER && v != PTHREAD_ERRORCHECK_MUTEX_INITIALIZER
            && v != PTHREAD_RECURSIVE_MUTEX_INITIALIZER)
        free((void*)v);
    *m = 0;
    return 0;
}

int pthread_mutex_lock(pthread_mutex_t* m)
{
    sMutex* x = MutexOf(m);
    DWORD self = GetCurrentThreadId();
    if (!x)
        return EINVAL;
    if (x->type != PTHREAD_MUTEX_NORMAL && __atomic_load_n(&x->owner, __ATOMIC_RELAXED) == self) {
        if (x->type != PTHREAD_MUTEX_RECURSIVE)
            return EDEADLK;
        x->count++;
        return 0;
    }
    AcquireSRWLockExclusive(&x->lock);
    __atomic_store_n(&x->owner, self, __ATOMIC_RELAXED);
    x->count = 1;
    return 0;
}

int pthread_mutex_trylock(pthread_mutex_t* m)
{
    sMutex* x = MutexOf(m);
    DWORD self = GetCurrentThreadId();
    if (!x)
        return EINVAL;
    if (x->type == PTHREAD_MUTEX_RECURSIVE && __atomic_load_n(&x->owner, __ATOMIC_RELAXED) == self) {
        x->count++;
        return 0;
    }
    if (!TryAcquireSRWLockExclusive(&x->lock))
        return EBUSY;
    __atomic_store_n(&x->owner, self, __ATOMIC_RELAXED);
    x->count = 1;
    return 0;
}

int pthread_mutex_unlock(pthread_mutex_t* m)
{
    sMutex* x = MutexOf(m);
    if (!x)
        return EINVAL;
    if (x->type != PTHREAD_MUTEX_NORMAL && __atomic_load_n(&x->owner, __ATOMIC_RELAXED) != GetCurrentThreadId())
        return EPERM;
    if (x->type == PTHREAD_MUTEX_RECURSIVE && --x->count > 0)
        return 0;
    x->count = 0;
    __atomic_store_n(&x->owner, 0, __ATOMIC_RELAXED);
    ReleaseSRWLockExclusive(&x->lock);
    return 0;
}

// ---- condition variables ------------------------------------------------------------------------------------------

/** The condition variable behind @p c, made at its first use when @p c holds PTHREAD_COND_INITIALIZER; or 0. */
static CONDITION_VARIABLE* CondOf(pthread_cond_t* c)
{
    intptr_t v = __atomic_load_n(c, __ATOMIC_ACQUIRE), x;
    if (v != (intptr_t)PTHREAD_COND_INITIALIZER)
        return (CONDITION_VARIABLE*)v;
    x = (intptr_t)calloc(1, sizeof(CONDITION_VARIABLE));     // zero: CONDITION_VARIABLE_INIT
    if (!x)
        return 0;
    if (!__atomic_compare_exchange_n(c, &v, x, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
        free((void*)x);
        return (CONDITION_VARIABLE*)v;
    }
    return (CONDITION_VARIABLE*)x;
}

int pthread_cond_init(pthread_cond_t* c, const pthread_condattr_t* a)
{
    (void)a;
    *c = (intptr_t)calloc(1, sizeof(CONDITION_VARIABLE));
    return *c ? 0 : ENOMEM;
}

int pthread_cond_destroy(pthread_cond_t* c)
{
    if (*c != (intptr_t)PTHREAD_COND_INITIALIZER)
        free((void*)*c);
    *c = 0;
    return 0;
}

int pthread_cond_signal(pthread_cond_t* c)
{
    CONDITION_VARIABLE* cv = CondOf(c);
    if (!cv)
        return EINVAL;
    WakeConditionVariable(cv);
    return 0;
}

int pthread_cond_broadcast(pthread_cond_t* c)
{
    CONDITION_VARIABLE* cv = CondOf(c);
    if (!cv)
        return EINVAL;
    WakeAllConditionVariable(cv);
    return 0;
}

/** Waits on @p c, @p m held, at most @p ms milliseconds (INFINITE: no limit). 0, ETIMEDOUT or EINVAL. */
static int Wait(pthread_cond_t* c, pthread_mutex_t* m, DWORD ms)
{
    CONDITION_VARIABLE* cv = CondOf(c);
    sMutex* x = MutexOf(m);
    int depth, ok;
    if (!cv || !x)
        return EINVAL;
    depth = x->count;
    x->count = 0;
    __atomic_store_n(&x->owner, 0, __ATOMIC_RELAXED);
    ok = SleepConditionVariableSRW(cv, &x->lock, ms, 0);
    __atomic_store_n(&x->owner, GetCurrentThreadId(), __ATOMIC_RELAXED);
    x->count = depth;
    return ok ? 0 : GetLastError() == ERROR_TIMEOUT ? ETIMEDOUT : EINVAL;
}

/** A relative time as whole milliseconds, rounded up (as winpthreads), below INFINITE. */
static DWORD Millis(long long sec, long nsec)
{
    long long ms;
    if (sec < 0 || (sec == 0 && nsec <= 0))
        return 0;
    ms = sec * 1000 + (nsec + 999999) / 1000000;
    return ms >= (long long)INFINITE ? INFINITE - 1 : (DWORD)ms;
}

/** CLOCK_REALTIME now, in 100 ns since 1970. */
static long long RealNow100(void)
{
    FILETIME ft;
    GetSystemTimePreciseAsFileTime(&ft);
    return (long long)(((unsigned long long)ft.dwHighDateTime << 32) | ft.dwLowDateTime) - 116444736000000000ll;
}

int pthread_cond_wait(pthread_cond_t* c, pthread_mutex_t* m)
{
    return Wait(c, m, INFINITE);
}

int pthread_cond_timedwait64_relative_np(pthread_cond_t* c, pthread_mutex_t* m, const struct _timespec64* t)
{
    return Wait(c, m, Millis(t->tv_sec, t->tv_nsec));
}

int pthread_cond_timedwait64(pthread_cond_t* c, pthread_mutex_t* m, const struct _timespec64* t)
{
    long long rel = ((long long)t->tv_sec * 10000000 + t->tv_nsec / 100) - RealNow100();     // 100 ns
    return Wait(c, m, rel > 0 ? Millis(rel / 10000000, (long)(rel % 10000000) * 100) : 0);
}

// ---- clocks -------------------------------------------------------------------------------------------------------

/** 100 ns units into @p ts. */
static void From100(unsigned long long v, struct _timespec64* ts)
{
    ts->tv_sec = (__time64_t)(v / 10000000ull);
    ts->tv_nsec = (long)(v % 10000000ull) * 100;
}

/** A FILETIME span (100 ns) as a number. */
static unsigned long long Span(FILETIME f)
{
    return ((unsigned long long)f.dwHighDateTime << 32) | f.dwLowDateTime;
}

int clock_gettime64(clockid_t clock, struct _timespec64* ts)
{
    FILETIME a, b, k, u;
    switch (clock) {
    case CLOCK_REALTIME:
    case CLOCK_REALTIME_COARSE:
        From100((unsigned long long)RealNow100(), ts);
        return 0;
    case CLOCK_MONOTONIC: {
        static LARGE_INTEGER freq;
        LARGE_INTEGER c;
        if (!freq.QuadPart)
            QueryPerformanceFrequency(&freq);
        QueryPerformanceCounter(&c);
        ts->tv_sec = (__time64_t)(c.QuadPart / freq.QuadPart);
        ts->tv_nsec = (long)((c.QuadPart % freq.QuadPart) * 1000000000ll / freq.QuadPart);
        return 0;
    }
    case CLOCK_PROCESS_CPUTIME_ID:
        if (!GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u))
            break;
        From100(Span(k) + Span(u), ts);
        return 0;
    case CLOCK_THREAD_CPUTIME_ID:
        if (!GetThreadTimes(GetCurrentThread(), &a, &b, &k, &u))
            break;
        From100(Span(k) + Span(u), ts);
        return 0;
    }
    errno = EINVAL;
    return -1;
}

int nanosleep64(const struct _timespec64* req, struct _timespec64* rem)
{
    if (req->tv_sec < 0 || req->tv_nsec < 0 || req->tv_nsec >= 1000000000l) {
        errno = EINVAL;
        return -1;
    }
    Sleep(Millis(req->tv_sec, req->tv_nsec));
    if (rem)
        rem->tv_sec = 0, rem->tv_nsec = 0;
    return 0;
}

#else
typedef int PlatWinThreadUnused;    // elsewhere the system's pthreads
#endif
