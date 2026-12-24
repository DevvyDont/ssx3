#ifndef SCE_LIBCDVD_H
#define SCE_LIBCDVD_H

// Sony's SDK: the libcdvd functions the game calls.

#ifdef __cplusplus
extern "C" {
#endif
int sceCdGetDiskType(void);
int sceCdGetError(void);
int sceCdPowerOff(int* out);
int sceCdRead(int, int, int, int*);
int sceCdSync(int mode);
int sceCdTrayReq(int request, int* out);
void sceCdInit(int);
void sceCdInitEeCB(int, void*, int);
void sceCdMmode(int);
void sceCdPOffCallback(void (*fn)(int), int arg);
void sceCdReadClock(int* clock);
#ifdef __cplusplus
}
#endif

#endif // SCE_LIBCDVD_H
