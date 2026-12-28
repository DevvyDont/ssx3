#ifndef SCE_LIBCDVD_H
#define SCE_LIBCDVD_H

// Sony's SDK: the libcdvd functions the game calls.

typedef struct sceCdRMode {
    unsigned char trycount;
    unsigned char spindlctrl;
    unsigned char datapattern;
    unsigned char pad;
} sceCdRMode;

// The console's clock, in BCD.
typedef struct sceCdCLOCK {
    unsigned char stat;
    unsigned char second;
    unsigned char minute;
    unsigned char hour;
    unsigned char pad;
    unsigned char day;
    unsigned char month;
    unsigned char year;
} sceCdCLOCK;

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
