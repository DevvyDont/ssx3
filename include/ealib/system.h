#ifndef EALIB_SYSTEM_H
#define EALIB_SYSTEM_H

// EA's library code around system.

#ifdef __cplusplus
extern "C" {
#endif
extern void* (*CODANew)(int size);           // the codecs' memory
extern void (*CODADelete)(void* address);
extern void (*exitfunctions[])(void);
extern void (*gMutexLockFn)(void);
extern void (*gMutexUnlockFn)(void);

int System_CapOutputMode(unsigned int kind, int* out);
int System_IsInited(void);
int System_Restore(void);
int System_VectorToReal5(void);
void CODASetDelete(void (*freeFunc)(void* address));
void CODASetNew(void* (*allocFunc)(int size));
#ifdef __cplusplus
}
#endif

#endif // EALIB_SYSTEM_H
