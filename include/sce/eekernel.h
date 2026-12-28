#ifndef SCE_EEKERNEL_H
#define SCE_EEKERNEL_H

// Sony's SDK: threads, semaphores, interrupts and caches of the EE kernel.

struct ThreadParam {
    int status;
    void (*entry)(void);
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
};

struct SemaParam {
    int currentCount;
    int maxCount;
    int initCount;
    int numWaitThreads;
    unsigned int attr;
    unsigned int option;
};

// ThreadParam::status
enum { THS_RUN = 0x01, THS_READY = 0x02, THS_WAIT = 0x04, THS_SUSPEND = 0x08, THS_DORMANT = 0x10 };

#define INTC_TIM1 10

#ifdef __cplusplus
extern "C" {
#endif
char* EndOfHeap(void);
int AddDmacHandler(int, int, int);
int AddIntcHandler(int cause, int (*handler)(int cause), int next);
int AddIntcHandler2(int n, void (*a)(), int b, void (*c)());
int CreateSema(struct SemaParam* param);
int CreateThread(struct ThreadParam* param);
int EnableIntc(int cause);
int GetThreadId(void);
int PollSema(int);
int WaitSema(int);
int ChangeThreadPriority(int, int);
void DeleteSema(int);
void DeleteThread(int);
void DisableDmac(int);
void DisableIntc(int n);
void EnableDmac(int);
void ExitDeleteThread(void);
void FlushCache(int);
void iChangeThreadPriority(int, int);
void iFlushCache(int);
int iReferThreadStatus(int thread, struct ThreadParam* status);
void iRotateThreadReadyQueue(int);
int iSetAlarm(int hsyncs, int (*handler)(int id, int time, int* arg), int* arg);
void iSignalSema(int);
void iTerminateThread(int);
void iWakeupThread(int);
void LoadExecPS2(int, int, int);
int ReferThreadStatus(int thread, struct ThreadParam* status);
void ReleaseAlarm(int);
void RemoveDmacHandler(int, int);
int RemoveIntcHandler(int, int);
void RotateThreadReadyQueue(int);
int SetAlarm(int hsyncs, void (*handler)(int id, int time, int arg), int arg);
int SignalSema(int);
void SleepThread(void);
int StartThread(int thread, void* arg);
void SuspendThread(int thread);
void InvalidDCache(void* begin, void* end);
void SyncDCache(void* begin, void* end);
void TerminateThread(int);
void WakeupThread(int);
#ifdef __cplusplus
}
#endif

#endif // SCE_EEKERNEL_H
