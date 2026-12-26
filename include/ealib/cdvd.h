#ifndef EALIB_CDVD_H
#define EALIB_CDVD_H

// The disc below EA's file system (realfile/cdvdfs): a table of its files, sorted by a hash of the name, and one read
// at a time, in steps that a thread of its own goes on with. Names ours.
#include "sce/libcdvd.h"

typedef struct CDFILE {
    unsigned int hash;                  // 0x0 CDVD_hashname of the path
    unsigned int sector;                // 0x4
    unsigned int size;                  // 0x8
    char name[1];                       // 0xC FILESYS_cdSettings.namelen of it, which may be 0
} CDFILE;

#define CDFILESIZE() (FILESYS_cdSettings.namelen + 0xC)

// A file as the disc's directories have it, while the table is made.
typedef struct CDSCANENTRY {
    char path[0x100];
    unsigned int sector;                // 0x100
    unsigned int size;                  // 0x104
} CDSCANENTRY;

typedef struct CDREAD {
    int stepbytes;                      // 0x00 wanted of this step
    int restbytes;                      // 0x04 behind it
    int offset;                         // 0x08 of what is wanted in the first sector
    int sector;                         // 0x0C
    int numsectors;                     // 0x10
    char* buffer;                       // 0x14
} CDREAD;

enum {
    kCD_BUFFERED = 1,                   // the step goes through CDVD_sectorBuffer
    kCD_READING = 2,
    kCD_FAILED = 4,
    kCD_START = 8
};

typedef struct CDSTATE {
    int flags;                          // 0x00 kCD_*
    unsigned int numfiles;              // 0x04
    int thread;                         // 0x08
    int sema;                           // 0x0C wakes it
    int retries;                        // 0x10
    int cachedsector;                   // 0x14 the one in CDVD_sectorBuffer
    int hashseed;                       // 0x18 one that no two names of the disc share a hash with
    sceCdRMode mode;                    // 0x1C
    CDREAD read;                        // 0x20
    char* files;                        // 0x38 CDFILE, CDFILESIZE() bytes each
    char* sectorbuffer;                 // 0x3C
} CDSTATE;

#ifdef __cplusplus
extern "C" {
#endif
extern char CDVD_callbackThreadStack[];
extern char CDVD_sectorBuffer[];
extern CDSTATE CDVD_state;

unsigned int CDVD_initFileSystem(unsigned int maxfiles, void* files);
int CDVD_findFileNumber(char* path, int modeFlags, int* out);
CDFILE* CDVD_findFileEntry(char* path);
int CDVD_startRead(int fileIndex, char* dst, int offset, int len);
int CDVD_hashname(const char* str, int seed);
int CDVD_readFileEntry(int fileIndex, char* nameOut, int* sizeOut, int* sectorOut);
int CDVD_recoverRead(void);
int CDVD_checkFailedRead(int mode, int late);    // a sync task
void CDVD_issueStepRead(void);
void CDVD_readerThread(void);
void CDVD_shutdownFileSystem(void);
void CDVD_wakeReader(int reason);
#ifdef __cplusplus
}
#endif

#endif // EALIB_CDVD_H
