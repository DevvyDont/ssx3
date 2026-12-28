#ifndef SHAREDLOGIN_MCREQ_H
#define SHAREDLOGIN_MCREQ_H

// The shared login's requests to the memory card: create, delete, open, close, seek, read or write one save. A request
// is started by mcReq_start... and runs in steps, one card call each; mcReq_update looks whether the call has finished
// and starts the next. The card calls themselves are the game's (sMcCallbacks). (names ours, from use)

#include "layout.h"
#include "sharedlogin/crciface.h"
#include "sharedlogin/savedescription.h"

#ifndef __cplusplus
typedef struct sMcCallbacks sMcCallbacks;
typedef struct sMcDrv sMcDrv;
typedef struct sMcReq sMcReq;
typedef struct sMcReqBody sMcReqBody;
#endif

// A unit is one of the eight places for a card: port * 4 + slot.
#define MC_MAXUNITS 8
#define MC_ANYUNIT (-1)
#define MC_ALLUNITS 9                   // in mcReq_open's list

// How far a poll finds the work; also saverec's and slogin's.
enum { kMCPOLL_IDLE, kMCPOLL_RUNNING, kMCPOLL_DONE };

// What the functions and the card calls return. Two of the numbers have two meanings.
enum {
    kMCERR_OPEN = 1,                    // mcReq_open was called before
    kMCERR_NOTOPEN = 2,
    kMCERR_NOCARD = 3,
    kMCERR_NOTFOUND = 4,
    kMCERR_CANTDELETE = 5,
    kMCERR_NOTEMPTY = 6,
    kMCERR_NOMEMORY = 7,
    kMCERR_EXISTS = 8,
    kMCERR_BADUNIT = 9,
    kMCERR_UNFORMATTED = 9,
    kMCERR_SHORT = 10,                  // fewer bytes than asked for, or another senseless result
    kMCERR_UNUSABLEUNIT = 11,           // not in mcReq_open's list
    kMCERR_BADARGUMENT = 12,
    kMCERR_BUSY = 13,
    kMCERR_DENIED = 13,
    kMCERR_NOSPACE = 14,
    kMCERR_LOST = 15,                   // the card is idle, but a request waits for it
    kMCERR_UNEXPECTED = 16,             // a result that this call can't have
    kMCERR_CARD = 17,
    kMCERR_BADSTATE = 18
};

// sMcReq::operation. ...ANY tries one unit after another.
enum {
    kMCOP_NONE,
    kMCOP_CREATEANY,
    kMCOP_DELETEANY,
    kMCOP_OPENANY,
    kMCOP_CREATE,
    kMCOP_DELETE,
    kMCOP_OPEN,
    kMCOP_CLOSE,
    kMCOP_SEEK,
    kMCOP_WRITE,
    kMCOP_READ,
    kMCOP_FLUSHCLEANUP,                 // after an error: flush, close and release
    kMCOP_CLOSECLEANUP,
    kMCOP_RELEASECLEANUP
};

// sMcReq::state: the card call that runs. The three files of a save are its data (named like the directory), the
// icon and icon.sys.
enum {
    kMCSTATE_NONE,
    kMCSTATE_CHECKUNIT,
    kMCSTATE_SEARCH,
    kMCSTATE_FREESPACE,
    kMCSTATE_FREEENTRIES,
    kMCSTATE_MKDIR,
    kMCSTATE_ICONOPEN,
    kMCSTATE_ICONWRITE,
    kMCSTATE_ICONFLUSH,
    kMCSTATE_ICONCLOSE,
    kMCSTATE_ICONSYSOPEN,
    kMCSTATE_ICONSYSWRITE,
    kMCSTATE_ICONSYSFLUSH,
    kMCSTATE_ICONSYSCLOSE,
    kMCSTATE_DATAOPEN,
    kMCSTATE_DATAFLUSH = 16,
    kMCSTATE_DATACLOSE,
    kMCSTATE_RMDIR,
    kMCSTATE_ICONSYSDELETE,
    kMCSTATE_ICONDELETE,
    kMCSTATE_DATADELETE,
    kMCSTATE_OPEN,
    kMCSTATE_23,                        // nothing enters it
    kMCSTATE_FLUSH,
    kMCSTATE_CLOSE,
    kMCSTATE_RELEASE,
    kMCSTATE_SEEK,
    kMCSTATE_WRITE,
    kMCSTATE_READ
};

// The second bytes of the symbols, in ASCII's order without the letters and digits.
typedef struct {
    unsigned char code[33];
} sSjisSymbols;

typedef int (*McStepT)(int result, int* status, int* value);
typedef int (*McCheckT)(int result, int status, int value);

// The card calls. Each starts one; sync then tells how far it is. All of them have to be there.
struct sMcCallbacks {
    void (*getDir)(char* pattern, int unit);
    void (*queryFreeSpace)(int unit);
    void (*queryFreeEntries)(int unit);
    void (*checkUnit)(int unit);
    void (*releaseUnit)(int unit);
    void (*open)(char* dir, char* file, int unit, int mode);
    void (*close)(int fd);
    void (*makeDir)(char* dir, int size, int unit);
    void (*deleteFile)(char* dir, char* file, int unit);
    void (*deleteDir)(char* dir, int unit);
    void (*read)(int fd, void* buffer, int size);
    void (*write)(int fd, void* data, int size);
    void (*seek)(int fd, int offset, int origin);
    void (*flush)(int fd);
    void (*unused)(void);               // never called
    int (*sync)(int* status, int* value);       // value: what the call has found, read or written
    void (*getFoundName)(char* dir);            // of getDir
};

CHECK_SIZE(sMcCallbacks, 0x44);

// An open file.
struct sMcReqBody {
    int fd;                             // 0x00
    int unit;                           // 0x04
    char dir[32];                       // 0x08
    char file[32];                      // 0x28
    char name[24];                      // 0x48 the save's, without EA's product code before it
};

CHECK_SIZE(sMcReqBody, 0x60);

struct sMcReq {
    int operation;                      // 0x00 kMCOP_*
    int state;                          // 0x04 kMCSTATE_*
    int error;                          // 0x08 the first one, for after the cleanup
    struct sMcReqBody body;             // 0x0C
    int searchDir;                      // 0x6C 0: from the first unit up, 1: from the last one down
    int expected;                       // 0x70 how many bytes have to be read or written
};

CHECK_SIZE(sMcReq, 0x74);

struct sMcDrv {
    unsigned short units;               // 0x000 a bit for each usable one
    struct sMcCallbacks card;           // 0x004
    McStepT* steps;                     // 0x048 by operation
    McCheckT* checks;                   // 0x04C by state
    sMcSaveParam saveDesc;              // 0x050
    int saveSize;                       // 0x420 what a new save needs, in bytes
    int entriesNeeded;                  // 0x424 and in files
    void* heap;                         // 0x428
};

CHECK_OFFSET(sMcDrv, saveDesc, 0x50);
CHECK_SIZE(sMcDrv, 0x42C);

#ifdef __cplusplus
extern "C" {
#endif
extern struct sMcReq* mcReq_current;
extern struct sMcDrv* mcReq_driver;
extern McStepT mcReq_opHandlerTable[];
extern McCheckT mcReq_stateHandlerTable[];
extern sSjisSymbols mcReq_sjisSymbolTable;

int mcReq_open(int* units, struct sMcCallbacks* callbacks, void* heap);     // units: a list that ends with -1
int mcReq_close(void);
int mcReq_isOpen(void);
int mcReq_setSaveDescription(sMcSaveParam* saveDesc);
int mcReq_startCreate(char* name, int unit, int searchDir);
int mcReq_startDelete(char* name, int unit, int searchDir);
int mcReq_startOpen(char* name, int unit, int searchDir);
int mcReq_startClose(struct sMcReqBody* body);
int mcReq_startSeek(struct sMcReqBody* body, int offset, int origin);
int mcReq_startRead(struct sMcReqBody* body, void* buffer, int size);
int mcReq_startWrite(struct sMcReqBody* body, void* data, int size);
int mcReq_update(int* status, int* value);
int mcReq_copyRequestBody(struct sMcReqBody* body);
void mcReq_getCrcInterface(struct sDigestIface** iface);

// For the game's card calls.
int mcReq_getPortSlot(unsigned int unit, unsigned char* portSlot);
int mcReq_filterDirEntry(char* name);

void mcReq_asciiToSjis(char* src, unsigned short* dst);     // puts no 0 behind the text
void mcReq_sjisToAscii(unsigned short* src, char* dst);

// mcreq.c's own.
int mcReq_findLowestSlot(unsigned int units);
int mcReq_findHighestSlot(unsigned int units);
int mcReq_findNextSlot(unsigned short units, int dir);
int mcReq_countUnits(unsigned short units);
void mcReq_setError(int error);
int mcReq_getError(void);
int mcReq_startFlushCleanup(struct sMcReqBody* body, int* status);
int mcReq_startCloseCleanup(struct sMcReqBody* body, int* status);
int mcReq_startReleaseCleanup(int unit, int* status);
void mcReq_computeNewSaveSize(sMcSaveParam* saveDesc, int* size, int* entries);
int mcReq_getSeekBase(void);
void mcReq_splitUnitCode(unsigned int unit, unsigned char* portSlot);
char* mcReq_buildSearchPattern(char* pattern, sMcSaveParam* saveDesc, char* name);
void mcReq_buildSaveNames(char* dir, char* file, sMcSaveParam* saveDesc, char* name);

// What can differ from console to console.
int mcHook_acceptDirEntry(char* name);
void mcHook_computeNewSaveSize(sMcSaveParam* saveDesc, int* size, int* entries);
void mcHook_getCrcInterface(struct sDigestIface** iface);
void mcHook_notifyBusy(int busy);
int mcHook_getSeekBase(void);
int mcHook_checkSaveDescription(sMcSaveParam* saveDesc);
#ifdef __cplusplus
}
#endif

#endif // SHAREDLOGIN_MCREQ_H
