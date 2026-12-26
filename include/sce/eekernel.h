#ifndef SCE_EEKERNEL_H
#define SCE_EEKERNEL_H

// Sony's SDK: threads, semaphores, interrupts and caches of the EE kernel.

#ifdef __cplusplus
extern "C" {
#endif
char* EndOfHeap(void);
int AddDmacHandler(int, int, int);
int AddIntcHandler(int, void (*)(void), int);
int AddIntcHandler2(int n, void (*a)(), int b, void (*c)());
int CreateSema(int*);
int CreateThread(void* tp);
int EnableIntc(int cause);
int GetThreadId(void);
int PollSema(int);
int WaitSema(int);
void ChangeThreadPriority(int, int);
void DeleteSema(int);
void DeleteThread(int);
void DisableDmac(int);
void DisableIntc(int n);
void EnableDmac(int);
void ExitDeleteThread(void);
void FlushCache(int);
void iChangeThreadPriority(int, int);
void iFlushCache(int);
void iReferThreadStatus(int, void*);
void iRotateThreadReadyQueue(int);
void iSetAlarm(int a0, int (*a1)(int, int, int*), int* a2);
void iSignalSema(int);
void iTerminateThread(int);
void iWakeupThread(int);
void LoadExecPS2(int, int, int);
void ReferThreadStatus(int, void*);
void ReleaseAlarm(int);
void RemoveDmacHandler(int, int);
void RemoveIntcHandler(int, int);
void RotateThreadReadyQueue(int);
void SetAlarm(int, void (*)(void), int);
void SignalSema(int);
void SleepThread(void);
void StartThread(int, int);
void SuspendThread(int thread);
void InvalidDCache(void* begin, void* end);
void SyncDCache(void* begin, void* end);
void TerminateThread(int);
void WakeupThread(int);
#ifdef __cplusplus
}
#endif

#endif // SCE_EEKERNEL_H
