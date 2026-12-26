#ifndef SCE_LIBCDVD_H
#define SCE_LIBCDVD_H

// Sony's SDK: the libcdvd functions the game calls.

typedef struct sceCdRMode {
    unsigned char trycount;
    unsigned char spindlctrl;
    unsigned char datapattern;
    unsigned char pad;
} sceCdRMode;

#ifdef __cplusplus
extern "C" {
#endif
int sceCdDiskReady(int mode);
int sceCdGetToc(char* toc);
int sceCdCallback(void (*func)(int));
int sceCdGetDiskType(void);
int sceCdGetError(void);
int sceCdPowerOff(int* out);
int sceCdRead(unsigned int lsn, unsigned int sectors, void* buf, sceCdRMode* mode);
int sceCdSync(int mode);
int sceCdTrayReq(int request, int* out);
int sceCdInit(int);
void sceCdInitEeCB(int, void*, int);
int sceCdMmode(int);
void sceCdPOffCallback(void (*fn)(int), int arg);
int sceCdReadClock(int* clock);
#ifdef __cplusplus
}
#endif

#endif // SCE_LIBCDVD_H
