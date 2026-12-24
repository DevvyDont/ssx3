#ifndef EALIB_SYSTEM_H
#define EALIB_SYSTEM_H

// EA's library code around system.

#ifdef __cplusplus
extern "C" {
#endif
extern int (*CODANew[])(int);
extern void (*CODADelete[])(int);
extern void (*exitfunctions[])(void);
extern void (*gMutexLockFn[])(void);

int System_CapOutputMode(unsigned int kind, int* out);
int System_IsInited(void);
int System_Restore(void);
int System_VectorToReal5(void);
void CODASetDelete(int freeFunc);
void CODASetNew(int allocFunc);
#ifdef __cplusplus
}
#endif

#endif // EALIB_SYSTEM_H
