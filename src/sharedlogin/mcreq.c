#include "common.h"
#include "seg/dirtynet.h"
#include "dirtysock/dirtydnas.h"
#include "libc.h"
#include "sharedlogin/savedescription.h"

#ifdef SKIP_ASM
extern void func_0041605C(char *, char *, int);
extern char *strcpy(char *, const char *);
extern void TibExtMemFree(int, char *, int, int);
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_findLowestSlot);
#ifdef SKIP_ASM
/**
 * Returns the index of the lowest of the low 8 bits set in @p mask (8 when none is).
 *
 * @param mask  slot bit mask
 * @return the slot index
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int mcReq_findLowestSlot(unsigned mask) {
    int i = 0;
    mask &= 0xFFFF;
    if (!(mask & 1)) {
        do {
            i++;
        } while (i < 8 && !(mask & (1 << i)));
    }
    return i;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_findHighestSlot);
#ifdef SKIP_ASM
/**
 * Returns the index of the highest of the low 8 bits set in @p mask (-1 when none is).
 *
 * @param mask  slot bit mask
 * @return the slot index
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int mcReq_findHighestSlot(unsigned mask) {
    int i = 7;
    mask &= 0xFFFF;
    if (!(mask & 0x80)) {
        do {
            i--;
        } while (i >= 0 && !(mask & (1 << i)));
    }
    return i;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_findNextSlot);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */
struct sMcReqBody { int port; int slot; char dir[32]; char file[32]; char name[0x18]; };

struct sMcReq {
    int op;                             /* 0x00: request kind, 0 = none */
    int st;                             /* 0x04: state */
    int error;                          /* 0x08: (name ours) [U] mcReq_setError records the error, mcReq_getError
                                           returns it */
    struct sMcReqBody body;             /* 0x0C */
    int searchDir;                      /* 0x6C: (name ours) [U] the start functions store their searchDir;
                                           mcReq_findNextSlot takes it to pick the next unit */
    int expected;                       /* 0x70: (name ours) [U] the seek target / byte count a step compares with
                                           the card call's result */
};

extern struct sMcReq *mcReq_current;

/**
 * Returns the next usable memory-card slot after the request's current one (+0x10 of mcReq_current).
 *
 * @param slotMask  usable-slot bit mask
 * @param dir  0 to search upward, 1 downward
 * @return the slot, -1 when there is none, or 18 for another @p dir
 */
int mcReq_findNextSlot(unsigned short slotMask, int dir) {
    short i = mcReq_current->body.slot;
    int nextSlot;
    if (dir == 0) {
        i++;
        while (i < 8 && !((slotMask >> i) & 1)) i++;
        if (i >= 8) nextSlot = -1; else nextSlot = i;
    } else if (dir == 1) {
        i--;
        while (i >= 0 && !((slotMask >> i) & 1)) i--;
        if (i < 0) nextSlot = -1; else nextSlot = i;
    } else {
        return 18;
    }
    return nextSlot;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_countUnits);
#ifdef SKIP_ASM
/**
 * Counts the bits set among the low 8 of a usable-unit mask (the number of memory-card units the request layer may
 * use).
 *
 * @param mask  unit bit mask
 * @return the number of units
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int mcReq_countUnits(unsigned short mask) {
    int count = 0; int i = 0;
    for (i = 0; i < 8; i++) { int bit = 1 << i; if (mask & bit) count++; }
    return count;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_setError);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/**
 * Records the memory-card request's error (mcReq_current +0x8), unless the request is already one of the cleanup
 * operations 11..13, which keep the error that caused them.
 *
 * @param errorCode  the error (0 clears it)
 */
void mcReq_setError(int errorCode) {
    struct sMcReq *request = mcReq_current;
    if ((unsigned)(request->op - 11) >= 3) request->error = errorCode;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_getError);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/**
 * Returns the error recorded for the memory-card request (mcReq_current +0x8, set by mcReq_setError).
 *
 * @return the recorded error
 */
int mcReq_getError(void) { return mcReq_current->error; }
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startFlushCleanup);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. The callback
   names are ours, from [U] the step handlers (mcReq_stepCreate create, mcReq_stepDelete delete, the cleanups mcReq_startFlushCleanup /
   mcReq_startCloseCleanup / mcReq_startReleaseCleanup, the read / write / seek / close starters and the poll mcReq_update). */
struct sMcDrv {
    unsigned short ports;               /* 0x00: bit per usable slot */
    short pad02;
    void (*getDir)(char *, int);        /* 0x04: [U] (search pattern, slot): the save search */
    void (*queryFreeSpace)(int);        /* 0x08: [U] (slot); its result must reach saveSize */
    void (*queryFreeEntries)(int);      /* 0x0C: [U] (slot); its result must reach entriesNeeded */
    void (*checkUnit)(int);             /* 0x10: [U] (slot): every request starts with it */
    void (*releaseUnit)(int);           /* 0x14: [U] (slot): every request ends with it */
    void (*open)(char *, char *, int, int); /* 0x18: [U] (directory, file name, slot, mode) */
    void (*close)(int);                 /* 0x1C: [U] (descriptor), after flush */
    void (*makeDir)(char *, int, int);  /* 0x20: [U] (directory, size, slot) */
    void (*deleteFile)(char *, char *, int); /* 0x24: [U] (directory, file name, slot) */
    void (*deleteDir)(char *, int);     /* 0x28: [U] (directory, slot) */
    void (*read)(int, int, int);        /* 0x2C: [U] (descriptor, buffer, size) */
    void (*write)(int, void *, int);    /* 0x30: [U] (descriptor, data, size) */
    void (*seek)(int, int, int);        /* 0x34: [U] (descriptor, offset, origin) */
    void (*flush)(int);                 /* 0x38: [U] (descriptor), before close */
    int reserved;                       /* 0x3C: [U] must be set (mcReq_open); never called */
    int (*sync)(int *, int *);          /* 0x40: [U] the poll: (status, result) of the running card call */
    void (*getFoundName)(char *);       /* 0x44: [U] (directory): the name the search found */
    int (**opHandlers)(int, int *, int *); /* 0x48: by op */
    int (**stateHandlers)(int, int, int); /* 0x4C: by state */
    sMcSaveParam saveDesc;              /* 0x50: [U] mcReq_setSaveDescription copies the 976-byte save description here */
    int saveSize;                       /* 0x420: (name ours) [U] bytes a new save needs (mcHook_computeNewSaveSize) */
    int entriesNeeded;                  /* 0x424: (name ours) [U] 3 (mcHook_computeNewSaveSize): the save's three files */
    int h;                              /* 0x428: heap */
};

extern struct sMcDrv *mcReq_driver;

/**
 * Starts the cleanup of a failed memory-card request that has a file open: operation 11, state 24, flushing the file
 * (driver callback +0x38 with the descriptor in the request body).
 *
 * mcReq_stepCleanup then closes the file and releases the unit, and the request ends with the recorded error.
 *
 * @param reqBody  ignored (callers pass the request body)
 * @param out  receives 1 (still running)
 * @return 0
 */
int mcReq_startFlushCleanup(struct sMcReqBody *reqBody, int *out) {
    struct sMcReq *request;
    struct sMcDrv *driver;
    *out = 1;
    request = mcReq_current;
    driver = mcReq_driver;
    request->op = 11;
    request->st = 0x18;
    driver->flush(request->body.port);
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startCloseCleanup);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

/**
 * Starts the cleanup of a failed memory-card request at the close step: operation 12, state 25, closing the file
 * (driver callback +0x1C with the descriptor in the request body).
 *
 * @param reqBody  ignored (callers pass the request body)
 * @param out  receives 1 (still running)
 * @return 0
 */
int mcReq_startCloseCleanup(struct sMcReqBody *reqBody, int *out) {
    struct sMcReq *request;
    struct sMcDrv *driver;
    *out = 1;
    request = mcReq_current;
    driver = mcReq_driver;
    request->op = 0xC;
    request->st = 25;
    driver->close(request->body.port);
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startReleaseCleanup);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

/**
 * Starts the cleanup of a failed memory-card request at the last step: operation 13, state 26, releasing the card unit
 * (driver callback +0x14).
 *
 * @param unitCode  the card unit code
 * @param out  receives 1 (still running)
 * @return 0
 */
int mcReq_startReleaseCleanup(int unitCode, int *out) {
    struct sMcReq *request;
    struct sMcDrv *driver;
    *out = 1;
    request = mcReq_current;
    driver = mcReq_driver;
    request->op = 13;
    request->st = 26;
    driver->releaseUnit(unitCode);
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_acceptAnyResult);
#ifdef SKIP_ASM
/**
 * Result check of memory-card request state 0 (entry 0 of the per-state table mcReq_stateHandlerTable): accepts any result.
 *
 * @param cardResult  result of the finished card call
 * @return @p cardResult
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int mcReq_acceptAnyResult(int cardResult) { return cardResult; }
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkUnitResult);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/**
 * Result check of memory-card request state 1 (unit check): accepts results 0, 3 and 17.
 *
 * @param cardResult  result of the finished card call
 * @return @p cardResult, 18 when the request is not in state 1, or 0x10 for any other result
 */
int mcReq_checkUnitResult(int cardResult) {
    if (mcReq_current->st != 1) return 18;
    if (cardResult != 0 && cardResult != 3 && cardResult != 17) return 0x10;
    return cardResult;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkSearchResult);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/**
 * Result check of memory-card request state 2 (directory search): accepts results 0, 3, 4, 9 and 17.
 *
 * @param cardResult  result of the finished card call
 * @return @p cardResult, 18 when the request is not in state 2, or 0x10 for any other result
 */
int mcReq_checkSearchResult(int cardResult) {
    if (mcReq_current->st != 2) return 18;
    if (cardResult != 0 && cardResult != 4 && cardResult != 3 && cardResult != 9 && cardResult != 17) return 0x10;
    return cardResult;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkTransferResult);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/**
 * Result check of the memory-card read, write and seek states (27, 28, 29 and the create steps 7 and 11): accepts
 * results 0, 3, 4, 9, 10, 13, 14 and 17.
 *
 * Quirk: the per-state table also maps state 15 here, which this check rejects (state 15 is never entered), and it
 * accepts state 24, whose table entry is mcReq_checkFlushResult.
 *
 * @param cardResult  result of the finished card call
 * @return @p cardResult, 18 for another state, or 0x10 for any other result
 */
int mcReq_checkTransferResult(int cardResult) {
    int state = mcReq_current->st;
    if (state != 27 && state != 29 && state != 0x1C && state != 7 && state != 11 && state != 0x18) return 18;
    if (cardResult != 0 && cardResult != 3 && cardResult != 4 && cardResult != 9 && cardResult != 0xE && cardResult != 13 && cardResult != 17 && cardResult != 10) return 0x10;
    return cardResult;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkFlushResult);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/**
 * Result check of the memory-card flush states (8, 12, 16 and 24): accepts results 0, 3, 4, 9 and 17.
 *
 * @param cardResult  result of the finished card call
 * @return @p cardResult, 18 for another state, or 0x10 for any other result
 */
int mcReq_checkFlushResult(int cardResult) {
    int state = mcReq_current->st;
    if (state != 0x18 && state != 8 && state != 0xC && state != 0x10) return 18;
    if (cardResult != 0 && cardResult != 3 && cardResult != 4 && cardResult != 9 && cardResult != 17) return 0x10;
    return cardResult;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkCloseResult);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/**
 * Result check of the memory-card close states (9, 13, 17 and 25): accepts results 0, 3, 4, 9 and 17.
 *
 * @param cardResult  result of the finished card call
 * @return @p cardResult, 18 for another state, or 0x10 for any other result
 */
int mcReq_checkCloseResult(int cardResult) {
    int state = mcReq_current->st;
    if (state != 25 && state != 9 && state != 13 && state != 17) return 18;
    if (cardResult != 0 && cardResult != 3 && cardResult != 4 && cardResult != 9 && cardResult != 17) return 0x10;
    return cardResult;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkReleaseResult);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/**
 * Result check of memory-card request state 26 (unit released): accepts results 0, 3, 9 and 17.
 *
 * @param cardResult  result of the finished card call
 * @return @p cardResult, 18 for another state, or 0x10 for any other result
 */
int mcReq_checkReleaseResult(int cardResult) {
    if (mcReq_current->st != 26) return 18;
    if (cardResult != 0 && cardResult != 3 && cardResult != 9 && cardResult != 17) return 0x10;
    return cardResult;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkMkdirResult);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/**
 * Result check of memory-card request state 5 (directory created): accepts results 0, 3, 8, 9, 14 and 17.
 *
 * @param cardResult  result of the finished card call
 * @return @p cardResult, 18 for another state, or 0x10 for any other result
 */
int mcReq_checkMkdirResult(int cardResult) {
    if (mcReq_current->st != 5) return 18;
    if (cardResult != 0 && cardResult != 3 && cardResult != 9 && cardResult != 0xE && cardResult != 8 && cardResult != 17) return 0x10;
    return cardResult;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkOpenResult);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/**
 * Result check of the memory-card file-open states (6, 10, 14 and 22): accepts results 0, 3, 4, 9, 13 and 17.
 *
 * @param cardResult  result of the finished card call
 * @return @p cardResult, 18 for another state, or 0x10 for any other result
 */
int mcReq_checkOpenResult(int cardResult) {
    int state = mcReq_current->st;
    if (state != 22 && state != 6 && state != 0xE && state != 10) return 18;
    if (cardResult != 0 && cardResult != 3 && cardResult != 4 && cardResult != 9 && cardResult != 13 && cardResult != 17) return 0x10;
    return cardResult;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkDeleteResult);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/**
 * Result check of the memory-card file-delete states (19..21): accepts results 0, 3, 4, 5, 6, 9, 13 and 17.
 *
 * @param cardResult  result of the finished card call
 * @return @p cardResult, 18 for another state, or 0x10 for any other result
 */
int mcReq_checkDeleteResult(int cardResult) {
    if ((unsigned)(mcReq_current->st - 19) >= 3) return 18;
    if (cardResult != 0 && cardResult != 3 && cardResult != 4 && cardResult != 9 && cardResult != 13 && cardResult != 6 && cardResult != 5 && cardResult != 17) return 0x10;
    return cardResult;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkRmdirResult);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/**
 * Result check of memory-card request state 18 (directory deleted): accepts results 0, 3, 4, 9, 13 and 17.
 *
 * @param cardResult  result of the finished card call
 * @return @p cardResult, 18 for another state, or 0x10 for any other result
 */
int mcReq_checkRmdirResult(int cardResult) {
    if (mcReq_current->st != 18) return 18;
    if (cardResult != 0 && cardResult != 3 && cardResult != 4 && cardResult != 9 && cardResult != 13 && cardResult != 17) return 0x10;
    return cardResult;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkFreeSpaceResult);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/**
 * Result check of memory-card request state 3 (free space read): accepts results 0, 3 and 17.
 *
 * @param cardResult  result of the finished card call
 * @return @p cardResult, 18 for another state, or 0x10 for any other result
 */
int mcReq_checkFreeSpaceResult(int cardResult) {
    int state = mcReq_current->st;
    if (state != 3) return 18;
    if (cardResult != 0 && cardResult != state && cardResult != 17) return 0x10;
    return cardResult;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkSpaceQueryResult);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/**
 * Result check of memory-card request state 4 (second space query): accepts results 0, 3 and 17.
 *
 * @param cardResult  result of the finished card call
 * @return @p cardResult, 18 for another state, or 0x10 for any other result
 */
int mcReq_checkSpaceQueryResult(int cardResult) {
    if (mcReq_current->st != 4) return 18;
    if (cardResult != 0 && cardResult != 3 && cardResult != 17) return 0x10;
    return cardResult;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkState23Result);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/**
 * Result check of memory-card request state 23: accepts results 0, 3, 4, 9 and 17. No request step enters state 23.
 *
 * @param cardResult  result of the finished card call
 * @return @p cardResult, 18 for another state, or 0x10 for any other result
 */
int mcReq_checkState23Result(int cardResult) {
    if (mcReq_current->st != 23) return 18;
    if (cardResult != 0 && cardResult != 3 && cardResult != 4 && cardResult != 9 && cardResult != 17) return 0x10;
    return cardResult;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_stepNoOperation);
#ifdef SKIP_ASM
/**
 * Step handler of memory-card request operation 0 (entry 0 of the per-operation table mcReq_opHandlerTable): passes the result
 * on.
 *
 * @param cardResult  the checked result
 * @return @p cardResult
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int mcReq_stepNoOperation(int cardResult) { return cardResult; }
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_stepOpen);
#ifdef SKIP_ASM
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */
/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */
extern char *mcReq_buildSearchPattern(char *dst, sMcSaveParam *unused, char *src);
extern void fA818(char *, char *, sMcSaveParam *, char *) __asm__("mcReq_buildSaveNames");
/**
 * Step handler of the memory-card open operations (3: search the usable units, 6: one unit).
 *
 * Unit checked (state 1): searches the directory for "*" + the save name (state 2); with no card (3) operation 3 tries
 * the next usable unit in the search direction. Search done: when found, builds the directory and file names
 * ("PSCD10088" + name) and opens dir/file with mode 3 (state 22); when not found records error 4 and releases the unit
 * (state 26). Open done: keeps the descriptor in the request body and finishes (10 when it is negative). Unit released:
 * finishes with the recorded error, or for operation 3 with an error tries the next unit. Failures go to the release
 * cleanup (mcReq_startReleaseCleanup).
 *
 * @param callResult  checked result of the finished card call
 * @param out  receives 1 while running, 2 when finished
 * @param pollResult  the poll's result word (search: 1 found / 0 not; open: the descriptor)
 * @return 0 or an error code
 */
int mcReq_stepOpen(int callResult, int *out, int *pollResult) {
    int op;
    int slot;
    char buf[80];
    if (out == 0) return 18;
    if (pollResult == 0) return 18;
    op = mcReq_current->op;
    if (op != 3 && op != 6) return 18;
    *out = 1;
    switch ((unsigned)mcReq_current->st) {
    case 1:
        if (callResult == 0) {
            mcReq_buildSearchPattern(buf, &mcReq_driver->saveDesc, mcReq_current->body.name);
            mcReq_current->st = 2;
            mcReq_driver->getDir(buf, mcReq_current->body.slot);
            break;
        }
        if (callResult != 3) {
            *out = 2;
            return callResult;
        }
        if (mcReq_current->op == 3) {
            slot = mcReq_findNextSlot(mcReq_driver->ports, mcReq_current->searchDir);
            mcReq_current->body.slot = slot;
            if (slot != -1) {
                mcReq_current->st = 1;
                mcReq_driver->checkUnit(slot);
                return 0;
            }
        }
        *out = 2;
        return callResult;
    case 2:
        if (callResult == 0) {
            if (*pollResult == 1) {
                fA818(mcReq_current->body.dir, mcReq_current->body.file, &mcReq_driver->saveDesc, mcReq_current->body.name);
                mcReq_current->st = 22;
                mcReq_driver->open(mcReq_current->body.dir, mcReq_current->body.file, mcReq_current->body.slot, 3);
                break;
            }
            if (*pollResult == 0) {
                mcReq_setError(4);
                mcReq_current->st = 26;
                mcReq_driver->releaseUnit(mcReq_current->body.slot);
                break;
            }
            *out = 2;
            return 10;
        }
        mcReq_setError(callResult);
        return mcReq_startReleaseCleanup(mcReq_current->body.slot, out);
    case 22:
        if (callResult == 0) {
            if (*pollResult >= 0) {
                mcReq_current->body.port = *pollResult;
                *out = 2;
                return 0;
            }
            mcReq_current->body.port = *pollResult;
            *out = 2;
            return 10;
        }
        mcReq_setError(callResult);
        return mcReq_startReleaseCleanup(mcReq_current->body.slot, out);
    case 26:
        if (callResult == 0) {
            if (mcReq_current->op == 4 || mcReq_current->op == 6) {
                *out = 2;
                return mcReq_getError();
            }
            if (mcReq_getError() == 0) {
                *out = 2;
                break;
            }
            slot = mcReq_findNextSlot(mcReq_driver->ports, mcReq_current->searchDir);
            mcReq_current->body.slot = slot;
            if (slot != -1) {
                mcReq_current->st = 1;
                mcReq_driver->checkUnit(slot);
                return 0;
            }
            *out = 2;
            return mcReq_getError();
        }
        *out = 2;
        return callResult;
    default:
        *out = 2;
        return 18;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_stepTransfer);
#ifdef SKIP_ASM
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/**
 * Step handler of the memory-card seek, write and read operations (8, 9, 10).
 *
 * Seek (state 27) finishes on success; write and read (states 28, 29) finish with 0 when the byte count equals the
 * request's expected count (+0x70), else 10. A failed call records the error and starts the flush cleanup
 * (mcReq_startFlushCleanup).
 *
 * @param callResult  checked result of the finished card call
 * @param out  receives 1 while running, 2 when finished
 * @param pollResult  the poll's result word (bytes moved)
 * @return 0 or an error code
 */
int mcReq_stepTransfer(int callResult, int *out, int *pollResult) {
    int op;
    if (out == 0) return 18;
    if (pollResult == 0) return 18;
    op = mcReq_current->op;
    if (op != 8 && op != 10 && op != 9) return 18;
    *out = 1;
    switch ((unsigned)mcReq_current->st) {
    case 27:
        if (callResult == 0) {
            *out = 2;
            return 0;
        }
        mcReq_setError(callResult);
        return mcReq_startFlushCleanup(&mcReq_current->body, out);
    case 0x1C:
    case 29:
        if (callResult == 0) {
            if (mcReq_current->expected == *pollResult) {
                *out = 2;
                return 0;
            }
            *out = 2;
            return 10;
        }
        mcReq_setError(callResult);
        return mcReq_startFlushCleanup(&mcReq_current->body, out);
    }
    *out = 2;
    return 18;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_stepClose);
#ifdef SKIP_ASM
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */
/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

/**
 * Step handler of the memory-card close operation (7): flush done (state 24) closes the file (25), close done releases
 * the unit (26), release done finishes. A failed step records the error and continues with the matching cleanup
 * (mcReq_startCloseCleanup, mcReq_startReleaseCleanup).
 *
 * @param callResult  checked result of the finished card call
 * @param out  receives 1 while running, 2 when finished
 * @param pollResult  the poll's result word (only checked for 0)
 * @return 0 or an error code
 */
int mcReq_stepClose(int callResult, int *out, int pollResult) {
    if (out == 0) return 18;
    if (pollResult == 0) return 18;
    if (mcReq_current->op != 7) return 18;
    *out = 1;
    switch ((unsigned)mcReq_current->st) {
    case 0x18:
        if (callResult == 0) {
            mcReq_current->st = 25;
            mcReq_driver->close(mcReq_current->body.port);
            break;
        }
        mcReq_setError(callResult);
        return mcReq_startCloseCleanup(&mcReq_current->body, out);
    case 25:
        if (callResult == 0) {
            mcReq_current->st = 26;
            mcReq_driver->releaseUnit(mcReq_current->body.slot);
            break;
        }
        mcReq_setError(callResult);
        return mcReq_startReleaseCleanup(mcReq_current->body.slot, out);
    case 26:
        if (callResult == 0) {
            *out = 2;
            return 0;
        }
        *out = 2;
        return callResult;
    default:
        *out = 2;
        return 18;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_stepCleanup);
#ifdef SKIP_ASM
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

/**
 * Step handler of the memory-card cleanup operations (11..13): flush (state 24), then close (25), then release the unit
 * (26), and finish with the recorded error (mcReq_getError), whatever each step returned.
 *
 * @param callResult  checked result of the finished card call (ignored)
 * @param out  receives 1 while running, 2 when finished
 * @param pollResult  the poll's result word (only checked for 0)
 * @return 0 while running, the recorded error when finished, or 18 for a bad state
 */
int mcReq_stepCleanup(int callResult, int *out, int pollResult) {
    if (out == 0 || pollResult == 0 || (unsigned)(mcReq_current->op - 11) > 2) return 18;
    *out = 1;
    switch ((unsigned)mcReq_current->st) {
    case 0x18:
        mcReq_current->st = 25;
        mcReq_driver->close(mcReq_current->body.port);
        break;
    case 25:
        mcReq_current->st = 26;
        mcReq_driver->releaseUnit(mcReq_current->body.slot);
        break;
    case 26:
        *out = 2;
        return mcReq_getError();
    default:
        *out = 2;
        return 18;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_isOpen);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

/**
 * Returns whether the memory-card request layer is open (its driver block mcReq_driver exists).
 *
 * @return 1 when open, else 0
 */
int mcReq_isOpen(void) { return mcReq_driver != 0; }
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_open);
#ifdef SKIP_ASM
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

/* The caller's callback table (17 entries, copied slot by slot to sMcDrv 0x04..0x44, so each slot has the type and the
   name of the sMcDrv slot it fills); every entry is required. */
struct sMcCallbacks {
    void (*getDir)(char *, int);
    void (*queryFreeSpace)(int);
    void (*queryFreeEntries)(int);
    void (*checkUnit)(int);
    void (*releaseUnit)(int);
    void (*open)(char *, char *, int, int);
    void (*close)(int);
    void (*makeDir)(char *, int, int);
    void (*deleteFile)(char *, char *, int);
    void (*deleteDir)(char *, int);
    void (*read)(int, int, int);
    void (*write)(int, void *, int);
    void (*seek)(int, int, int);
    void (*flush)(int);
    int reserved;
    int (*sync)(int *, int *);
    void (*getFoundName)(char *);
};

extern void *TibExtMemAlloc(int, int, int);

/* The unit's later caller declares this (int, int, int). */
int mcReq_open_impl(int *ports, struct sMcCallbacks *cb, int heap) __asm__("mcReq_open");
/**
 * Opens the memory-card request layer.
 *
 * Checks the arguments (every one of the 17 callbacks must be set), allocates the 1068-byte driver block mcReq_driver and
 * the 116-byte request mcReq_current from @p heap, builds the usable-unit mask from @p ports (a -1-terminated list of unit
 * codes 0..7, or 9 for all eight; at most 8 entries), copies the callbacks to driver +0x4..+0x44 and installs the
 * per-operation and per-state tables mcReq_opHandlerTable / mcReq_stateHandlerTable. Quirk: on the second allocation failure the driver block
 * stays allocated and set.
 *
 * @param ports  the unit-code list
 * @param cb  the 17 memory-card callbacks
 * @param heap  heap for the blocks
 * @return 0; 1 when already open, 0xC for bad arguments, 9 for a bad unit code, 7 when an allocation fails
 */
int mcReq_open_impl(int *ports, struct sMcCallbacks *cb, int heap) {
    int *unitEntry;
    unsigned char n = 0;
    char i;

    if (mcReq_isOpen() != 0) return 1;
    if (ports == 0) return 0xC;
    if (*ports == -1) return 0xC;
    if (cb == 0) return 0xC;
    if (cb->getDir == 0 || cb->queryFreeSpace == 0 || cb->queryFreeEntries == 0 || cb->checkUnit == 0 ||
        cb->releaseUnit == 0 || cb->open == 0 || cb->close == 0 || cb->makeDir == 0 || cb->deleteFile == 0 ||
        cb->deleteDir == 0 || cb->read == 0 || cb->write == 0 || cb->seek == 0 || cb->flush == 0 || cb->reserved == 0 ||
        cb->sync == 0 || cb->getFoundName == 0)
        return 0xC;
    if (mcReq_driver != 0 || mcReq_current != 0) return 1;
    mcReq_driver = TibExtMemAlloc(heap, 1068, 4);
    if (mcReq_driver == 0) return 7;
    mcReq_current = TibExtMemAlloc(heap, 116, 4);
    if (mcReq_current == 0) return 7;
    mcReq_driver->h = heap;
    mcReq_driver->ports = 0;
    for (unitEntry = ports; *unitEntry != -1; unitEntry++, n++) {
        if ((unsigned)*unitEntry >= 8 && *unitEntry != 9) return 9;
        if (n == 8) return 0xC;
        if (*unitEntry == 9) {
            for (i = 0; i < 8; i++) mcReq_driver->ports |= 1 << i;
        } else {
            mcReq_driver->ports |= 1 << (unsigned short)*unitEntry;
        }
    }
    mcReq_driver->getDir = cb->getDir;
    mcReq_driver->queryFreeSpace = cb->queryFreeSpace;
    mcReq_driver->queryFreeEntries = cb->queryFreeEntries;
    mcReq_driver->checkUnit = cb->checkUnit;
    mcReq_driver->releaseUnit = cb->releaseUnit;
    mcReq_driver->open = cb->open;
    mcReq_driver->close = cb->close;
    mcReq_driver->makeDir = cb->makeDir;
    mcReq_driver->deleteFile = cb->deleteFile;
    mcReq_driver->deleteDir = cb->deleteDir;
    mcReq_driver->read = cb->read;
    mcReq_driver->write = cb->write;
    mcReq_driver->seek = cb->seek;
    mcReq_driver->flush = cb->flush;
    mcReq_driver->reserved = cb->reserved;
    mcReq_driver->sync = cb->sync;
    mcReq_driver->getFoundName = cb->getFoundName;
    mcReq_driver->opHandlers = mcReq_opHandlerTable;
    mcReq_driver->stateHandlers = mcReq_stateHandlerTable;
    mcReq_current->op = 0;
    mcReq_current->st = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_close);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

/**
 * Closes the memory-card request layer: clears the 17 callbacks and the request, frees the request and the driver block
 * to the driver's heap and clears both pointers.
 *
 * @return 0, or 2 when the layer is not open
 */
int mcReq_close(void) {
    struct sMcDrv *driver;
    struct sMcReq *request;
    if (mcReq_isOpen() == 0) return 2;
    driver = mcReq_driver;
    request = mcReq_current;
    if (driver == 0 || request == 0) return 2;
    driver->getDir = 0;
    driver->queryFreeSpace = 0;
    driver->queryFreeEntries = 0;
    driver->checkUnit = 0;
    driver->releaseUnit = 0;
    driver->open = 0;
    driver->close = 0;
    driver->makeDir = 0;
    driver->deleteFile = 0;
    driver->deleteDir = 0;
    driver->read = 0;
    driver->write = 0;
    driver->seek = 0;
    driver->flush = 0;
    driver->reserved = 0;
    driver->sync = 0;
    driver->getFoundName = 0;
    request->op = 0;
    request->st = 0;
    TibExtMemFree(driver->h, (char *)request, 116, 4);
    mcReq_current = 0;
    TibExtMemFree(mcReq_driver->h, (char *)mcReq_driver, 1068, 4);
    mcReq_driver = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_copyRequestBody);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/**
 * Copies the current memory-card request body (0x60 bytes: file descriptor, unit code, directory and file names, save
 * name) to @p dst.
 *
 * @param dst  destination
 * @return 0, or 0xC when @p dst is 0
 */
int mcReq_copyRequestBody(char *dst) {
    if (dst == 0) return 0xC;
    __builtin_memcpy(dst, &mcReq_current->body, 0x60);
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startDelete);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

extern void c9698_B2F8(int) __asm__("mcHook_notifyBusy");
/**
 * Starts a memory-card request that deletes the save @p str.
 *
 * With unit -1 it searches the usable units (operation 2) from the lowest (@p searchDir 0) or the highest (@p searchDir 1), or uses the
 * only one (operation 5); otherwise it uses unit @p unitCode (operation 5). Clears the body and the recorded error, stores the
 * name and direction, calls the start hook mcHook_notifyBusy and the unit-check callback (driver +0x10), and enters state
 * 1. mcReq_stepDelete runs the steps.
 *
 * @param str  the save name
 * @param unitCode  card unit code, or -1 for any usable unit
 * @param searchDir  search direction (0 upward, 1 downward)
 * @return 0; 2 when the layer is not open, 0xC for a bad name or direction, 9 for a bad unit, 11 when the unit is not
 * usable, 13 when a request is running
 */
int mcReq_startDelete(char *str, int unitCode, int searchDir) {
    int firstUnit;
    struct sMcReq *request;
    struct sMcReq *request2;
    unsigned unitBit;
    if (mcReq_isOpen() == 0) return 2;
    if (str == 0) return 0xC;
    if ((unsigned)(unitCode + 1) >= 9) return 9;
    if (unitCode != -1) {
        unitBit = 1 << unitCode;
        if (!(mcReq_driver->ports & unitBit)) return 11;
    }
    if (mcReq_current->op != 0) return 13;
    memset(&mcReq_current->body, 0, 0x60);
    if (unitCode == -1) {
        if (mcReq_countUnits(mcReq_driver->ports) == 1) {
            firstUnit = mcReq_findLowestSlot(mcReq_driver->ports);
            request = mcReq_current;
            request->body.slot = firstUnit;
            request->op = 5;
        } else if (searchDir == 0) {
            firstUnit = mcReq_findLowestSlot(mcReq_driver->ports);
            request = mcReq_current;
            request->body.slot = firstUnit;
            request->op = 2;
        } else if (searchDir == 1) {
            firstUnit = mcReq_findHighestSlot(mcReq_driver->ports);
            request = mcReq_current;
            request->body.slot = firstUnit;
            request->op = 2;
        } else {
            return 0xC;
        }
    } else {
        request2 = mcReq_current;
        request2->body.slot = unitCode;
        request2->op = 5;
    }
    mcReq_setError(0);
    strcpy(mcReq_current->body.name, str);
    mcReq_current->searchDir = searchDir;
    c9698_B2F8(1);
    mcReq_driver->checkUnit(mcReq_current->body.slot);
    mcReq_current->st = 1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startCreate);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

extern void c9818_B2F8(int) __asm__("mcHook_notifyBusy");
/**
 * Starts a memory-card request that creates the save @p str (operations 1 / 4).
 *
 * Like mcReq_startDelete, with a name limit: names of 0x18 characters or more give 0xC. mcReq_stepCreate runs the steps.
 *
 * @param str  the save name
 * @param unitCode  card unit code, or -1 for any usable unit
 * @param searchDir  search direction (0 upward, 1 downward)
 * @return 0 or the error codes of mcReq_startDelete
 */
int mcReq_startCreate(char *str, int unitCode, int searchDir) {
    int firstUnit;
    struct sMcReq *request;
    struct sMcReq *request2;
    unsigned unitBit;
    if (mcReq_isOpen() == 0) return 2;
    if (str == 0) return 0xC;
    if (strlen(str) >= 0x18) return 0xC;
    if ((unsigned)(unitCode + 1) >= 9) return 9;
    if (unitCode != -1) {
        unitBit = 1 << unitCode;
        if (!(mcReq_driver->ports & unitBit)) return 11;
    }
    if (mcReq_current->op != 0) return 13;
    memset(&mcReq_current->body, 0, 0x60);
    if (unitCode == -1) {
        if (mcReq_countUnits(mcReq_driver->ports) == 1) {
            firstUnit = mcReq_findLowestSlot(mcReq_driver->ports);
            request = mcReq_current;
            request->body.slot = firstUnit;
            request->op = 4;
        } else if (searchDir == 0) {
            firstUnit = mcReq_findLowestSlot(mcReq_driver->ports);
            request2 = mcReq_current;
            request2->body.slot = firstUnit;
            request2->op = 1;
        } else if (searchDir == 1) {
            firstUnit = mcReq_findHighestSlot(mcReq_driver->ports);
            request2 = mcReq_current;
            request2->body.slot = firstUnit;
            request2->op = searchDir;
        } else {
            return 0xC;
        }
    } else {
        request2 = mcReq_current;
        request2->body.slot = unitCode;
        request2->op = 4;
    }
    mcReq_setError(0);
    strcpy(mcReq_current->body.name, str);
    mcReq_current->searchDir = searchDir;
    c9818_B2F8(1);
    mcReq_driver->checkUnit(mcReq_current->body.slot);
    mcReq_current->st = 1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startOpen);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

extern void c99b8_B2F8(int) __asm__("mcHook_notifyBusy");
int mcReq_startOpen_impl(char *str, int a, int b) __asm__("mcReq_startOpen");
/**
 * Starts a memory-card request that opens the save @p str (operations 3 / 6).
 *
 * Like mcReq_startDelete; mcReq_stepOpen runs the steps.
 *
 * @param str  the save name
 * @param unitCode  card unit code, or -1 for any usable unit
 * @param searchDir  search direction (0 upward, 1 downward)
 * @return 0 or the error codes of mcReq_startDelete
 */
int mcReq_startOpen_impl(char *str, int unitCode, int searchDir) {
    int firstUnit;
    struct sMcReq *request;
    struct sMcReq *request2;
    unsigned unitBit;
    if (mcReq_isOpen() == 0) return 2;
    if (str == 0) return 0xC;
    if ((unsigned)(unitCode + 1) >= 9) return 9;
    if (unitCode != -1) {
        unitBit = 1 << unitCode;
        if (!(mcReq_driver->ports & unitBit)) return 11;
    }
    if (mcReq_current->op != 0) return 13;
    memset(&mcReq_current->body, 0, 0x60);
    if (unitCode == -1) {
        if (mcReq_countUnits(mcReq_driver->ports) == 1) {
            firstUnit = mcReq_findLowestSlot(mcReq_driver->ports);
            request = mcReq_current;
            request->body.slot = firstUnit;
            request->op = 6;
        } else if (searchDir == 0) {
            firstUnit = mcReq_findLowestSlot(mcReq_driver->ports);
            request = mcReq_current;
            request->body.slot = firstUnit;
            request->op = 3;
        } else if (searchDir == 1) {
            firstUnit = mcReq_findHighestSlot(mcReq_driver->ports);
            request = mcReq_current;
            request->body.slot = firstUnit;
            request->op = 3;
        } else {
            return 0xC;
        }
    } else {
        request2 = mcReq_current;
        request2->body.slot = unitCode;
        request2->op = 6;
    }
    mcReq_setError(0);
    strcpy(mcReq_current->body.name, str);
    mcReq_current->searchDir = searchDir;
    c99b8_B2F8(1);
    mcReq_driver->checkUnit(mcReq_current->body.slot);
    mcReq_current->st = 1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startClose);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

int mcReq_startClose_impl(int *src) __asm__("mcReq_startClose");
/**
 * Starts a memory-card request that closes an open save file (operation 7): copies the request body from @p src, enters
 * state 24 and flushes the file (driver +0x38 with the descriptor @p src[0]). mcReq_stepClose runs the steps.
 *
 * @param src  the 0x60-byte request body of the open file
 * @return 0; 2 when the layer is not open, 0xC when @p src is 0, 13 when a request is running
 */
int mcReq_startClose_impl(int *src) {
    if (mcReq_isOpen() == 0) return 2;
    if (src == 0) return 0xC;
    if (mcReq_current->op != 0) return 13;
    __builtin_memcpy(&mcReq_current->body, src, 0x60);
    mcReq_current->op = 7;
    mcReq_current->st = 0x18;
    mcReq_driver->flush(src[0]);
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startSeek);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

/**
 * Starts a memory-card request that seeks in an open save file (operation 8, state 27).
 *
 * Copies the body from @p src; with origin 0 seeks to @p offset plus the base offset (mcReq_getSeekBase, 0) from the start,
 * otherwise passes @p offset and @p origin on. Keeps the target in +0x70.
 *
 * @param src  the 0x60-byte request body of the open file
 * @param offset  offset
 * @param origin  seek origin
 * @return 0; 2 when the layer is not open, 0xC when @p src is 0, 13 when a request is running
 */
int mcReq_startSeek(int *src, int offset, int origin) {
    struct sMcReq *request;
    struct sMcReq *requestAgain;
    int target;
    struct sMcDrv *driver;
    if (mcReq_isOpen() == 0) return 2;
    if (src == 0) return 0xC;
    request = mcReq_current;
    if (request->op != 0) return 13;
    request->op = 8;
    request->st = 27;
    mcReq_setError(0);
    __builtin_memcpy(&mcReq_current->body, (char *)src, 0x60);
    if (origin == 0) {
        target = offset + mcReq_getSeekBase();
        requestAgain = mcReq_current;
        driver = mcReq_driver;
        requestAgain->expected = target;
        driver->seek(requestAgain->body.port, offset + mcReq_getSeekBase(), 0);
    } else {
        struct sMcReq *requestInner = mcReq_current;
        struct sMcDrv *driverInner = mcReq_driver;
        requestInner->expected = offset;
        driverInner->seek(requestInner->body.port, offset, origin);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startRead);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

/**
 * Starts a memory-card request that reads from an open save file (operation 10, state 29): read callback (driver +0x2C)
 * with the descriptor, @p buffer and @p byteCount; @p byteCount is kept as the expected count.
 *
 * @param src  the 0x60-byte request body of the open file
 * @param buffer  destination buffer
 * @param byteCount  byte count
 * @return 0; 2 when the layer is not open, 0xC when @p src is 0, 13 when a request is running
 */
int mcReq_startRead(int *src, int buffer, int byteCount) {
    struct sMcReq *request;
    struct sMcReq *requestAgain;
    struct sMcDrv *driver;
    if (mcReq_isOpen() == 0) return 2;
    if (src == 0) return 0xC;
    request = mcReq_current;
    if (request->op != 0) return 13;
    request->op = 10;
    request->st = 29;
    mcReq_setError(0);
    __builtin_memcpy(&mcReq_current->body, (char *)src, 0x60);
    requestAgain = mcReq_current;
    driver = mcReq_driver;
    requestAgain->expected = byteCount;
    driver->read(src[0], buffer, byteCount);
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startWrite);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

/**
 * Starts a memory-card request that writes to an open save file (operation 9, state 28): write callback (driver +0x30)
 * with the descriptor, @p buffer and @p byteCount; @p byteCount is kept as the expected count.
 *
 * @param src  the 0x60-byte request body of the open file
 * @param buffer  source buffer
 * @param byteCount  byte count
 * @return 0; 2 when the layer is not open, 0xC when @p src is 0, 13 when a request is running
 */
int mcReq_startWrite(int *src, void *buffer, int byteCount) {
    struct sMcReq *request;
    struct sMcReq *requestAgain;
    struct sMcDrv *driver;
    if (mcReq_isOpen() == 0) return 2;
    if (src == 0) return 0xC;
    request = mcReq_current;
    if (request->op != 0) return 13;
    request->op = 9;
    request->st = 0x1C;
    mcReq_setError(0);
    __builtin_memcpy(&mcReq_current->body, (char *)src, 0x60);
    requestAgain = mcReq_current;
    driver = mcReq_driver;
    requestAgain->expected = byteCount;
    driver->write(src[0], buffer, byteCount);
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

extern void fB2F8w(int) __asm__("mcHook_notifyBusy");
/**
 * Polls the memory-card request layer and advances the running request.
 *
 * Calls the poll callback (driver +0x40). When the card call has finished (status 2), checks its result with the
 * current state's entry of the per-state table (10 ends the request, 0x10 is returned) and runs the operation's step
 * handler. When that finishes the request, calls the hook mcHook_notifyBusy for operations 2, 5, 7 and 11..13 and clears
 * the operation and state.
 *
 * @param statusOut  receives the status: 0 idle, 1 running, 2 finished
 * @param resultOut  receives the card call's result word
 * @return the result; 2 when the layer is not open, 13 without a poll callback, 0xC for a 0 argument, 0xF when the card
 * is idle but a request is pending
 */
int mcReq_update(int *statusOut, int *resultOut) {
    int result;
    if (mcReq_isOpen() == 0) return 2;
    if (mcReq_driver->sync == 0) return 13;
    if (statusOut == 0) return 0xC;
    if (resultOut == 0) return 0xC;
    result = mcReq_driver->sync(statusOut, resultOut);
    if (statusOut[0] == 0) {
        if (mcReq_current->op != 0) return 0xF;
    }
    if (statusOut[0] != 2) return result;
    result = mcReq_driver->stateHandlers[mcReq_current->st](result, 2, resultOut[0]);
    if (result == 10) {
        struct sMcReq *request = mcReq_current;
        request->op = 0;
        request->st = 0;
        return 10;
    }
    if (result == 0x10) return 0x10;
    result = mcReq_driver->opHandlers[mcReq_current->op](result, statusOut, resultOut);
    if (statusOut[0] == 2) {
        int finishedOp = mcReq_current->op;
        struct sMcReq *request;
        if (finishedOp == 5 || finishedOp == 2 || finishedOp == 7 || finishedOp == 11 || finishedOp == 0xC || finishedOp == 13) fB2F8w(0);
        request = mcReq_current;
        request->op = 0;
        request->st = 0;
    }
    return result;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/mcreq", mcReq_getPortSlot);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int mcReq_splitUnitCode(unsigned int, int);
/**
 * Decodes a memory-card unit code into its port and slot (mcReq_splitUnitCode). The game's card callbacks call it.
 *
 * @param unitIndex  unit code 0..7
 * @param portSlot  receives the port and slot bytes
 * @return 0; 12 when @p portSlot is 0, 2 when the layer is not open, 9 for a code of 8 or more
 */
int mcReq_getPortSlot(unsigned int unitIndex, int portSlot) {
    if (portSlot == 0) return 12;
    if (mcReq_isOpen() == 0) return 2;
    if (unitIndex >= 8) return 9;
    mcReq_splitUnitCode(unitIndex, portSlot);
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_setSaveDescription);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

extern void fA6A8(char *, int *, int *) __asm__("mcReq_computeNewSaveSize");
extern int fB308(char *) __asm__("mcHook_checkSaveDescription");
/**
 * Stores the save description (976 bytes: icon data pointer and size, the icon.sys block, the record size at +0x3CC) in
 * the driver block (+0x50) and computes the space a new save needs into +0x420 / +0x424 (mcReq_computeNewSaveSize).
 *
 * @param src  the description
 * @return 0; 0xC when @p src is 0, 2 when the layer is not open
 */
int mcReq_setSaveDescription(char *src) {
    if (src == 0) return 0xC;
    if (mcReq_isOpen() == 0) return 2;
    __builtin_memcpy(&mcReq_driver->saveDesc, src, 976);
    fA6A8(src, &mcReq_driver->saveSize, &mcReq_driver->entriesNeeded);
    return fB308(src);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_filterDirEntry);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Directory-entry filter the game's search callback uses: accepts every entry (mcHook_acceptDirEntry).
 *
 * @param name  the entry name (ignored)
 * @return 1
 */
int mcReq_filterDirEntry(char* name) { return mcHook_acceptDirEntry(); }
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_asciiToSjis);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
typedef struct { unsigned char b[33]; } sSjisSymbols;
extern sSjisSymbols mcReq_sjisSymbolTable;
/**
 * Converts an ASCII string to full-width Shift-JIS, as icon.sys titles need.
 *
 * Letters and digits map to 0x8260.. / 0x8281.. / 0x824F..; other printable characters to 0x81xx through the table
 * mcReq_sjisSymbolTable; Shift-JIS lead bytes 0x81..0x98 copy their two-byte character through. Each character is stored
 * byte-swapped (big-endian in memory). Quirk: no terminator is written; slogin_buildSaveDescription converts into a zeroed buffer.
 *
 * @param src  ASCII text
 * @param dst  Shift-JIS output
 */
void mcReq_asciiToSjis(char *src, unsigned short *dst) {
    sSjisSymbols tbl = mcReq_sjisSymbolTable;
    unsigned char i = 0;
    unsigned short sjisChar = *src++;
    while (sjisChar != 0) {
        if ((unsigned short)(sjisChar - 129) < 0x18) {
            sjisChar = (sjisChar << 8) + *src++;
        } else if (sjisChar >= 123) {
            sjisChar = tbl.b[sjisChar - 94] + 33024;
        } else if (sjisChar >= 97) {
            sjisChar = sjisChar + 33312;
        } else if (sjisChar >= 91) {
            sjisChar = tbl.b[sjisChar - 68] + 33024;
        } else if (sjisChar >= 65) {
            sjisChar = sjisChar + 33311;
        } else if (sjisChar >= 58) {
            sjisChar = tbl.b[sjisChar - 42] + 33024;
        } else if (sjisChar >= 0x30) {
            sjisChar = sjisChar + 33311;
        } else {
            sjisChar = tbl.b[sjisChar - 0x20] + 33024;
        }
        sjisChar = (sjisChar >> 8) | ((sjisChar & 0xFF) << 8);
        dst[i++] = sjisChar;
        sjisChar = *src++;
    }
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_sjisToAscii);
#ifdef SKIP_ASM
/**
 * Converts a full-width Shift-JIS string (byte-swapped, as mcReq_asciiToSjis writes it) back to ASCII and NUL-terminates
 * it. Stops at the first character it cannot map. Nothing in retail calls it.
 *
 * @param src  Shift-JIS text
 * @param dst  ASCII output
 */
void mcReq_sjisToAscii(unsigned short *src, char *dst) {
    sSjisSymbols tbl = mcReq_sjisSymbolTable;
    unsigned char i = 0;
    unsigned short sjisChar = *src++;
    while (sjisChar != 0) {
        sjisChar = (sjisChar >> 8) | ((sjisChar & 0xFF) << 8 & 0xFF00);
        if ((sjisChar & 0x8100) == 33024) {
            char j;
            sjisChar &= 0xFF;
            for (j = 0; j < 33; j++) {
                if (tbl.b[j] == sjisChar) {
                    sjisChar = j;
                    if (sjisChar >= 29) {
                        dst[i++] = sjisChar + 123;
                    } else if (sjisChar >= 23) {
                        dst[i++] = sjisChar + 91;
                    } else if (sjisChar >= 0x10) {
                        dst[i++] = sjisChar + 58;
                    } else {
                        dst[i++] = sjisChar + 0x20;
                    }
                    break;
                }
            }
        } else if ((sjisChar & 0x8200) == 33280) {
            if ((unsigned short)(sjisChar - 33409) < 26) {
                dst[i++] = sjisChar - 0x20;
            } else if ((unsigned short)(sjisChar - 33376) < 26) {
                dst[i++] = sjisChar - 0x1F;
            } else if ((unsigned short)(sjisChar - 33359) < 10) {
                dst[i++] = sjisChar - 0x1F;
            }
        } else {
            break;
        }
        sjisChar = *src++;
    }
    dst[i] = 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_computeNewSaveSize);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void mcHook_computeNewSaveSize(sMcSaveParam *saveDesc, int *out, int *kind);
/**
 * Forwards to mcHook_computeNewSaveSize (the space a new save needs) with the caller's arguments.
 *
 * @param saveDesc  the save description
 * @param out  receives the byte count
 * @param kind  receives the kind of space query
 */
void mcReq_computeNewSaveSize(sMcSaveParam *saveDesc, int *out, int *kind) {
    mcHook_computeNewSaveSize(saveDesc, out, kind);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_getCrcInterface);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Forwards to mcHook_getCrcInterface (fetch the CRC interface) with the caller's argument.
 *
 * @param out  receives the CRC interface
 */
void mcReq_getCrcInterface(char **out) { mcHook_getCrcInterface(out); }
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_getSeekBase);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Returns the base offset of seeks in a save file (mcHook_getSeekBase, always 0).
 *
 * @return 0
 */
int mcReq_getSeekBase(void) { return mcHook_getSeekBase(); }
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_splitUnitCode);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void mcReq_splitUnitCode_impl(unsigned a, unsigned char *p) __asm__("mcReq_splitUnitCode");
/**
 * Splits a memory-card unit code into port and slot bytes: codes 0..3 are port 0 slots 0..3, codes 4..7 port 1 slots
 * 0..3. Other codes leave the output untouched.
 *
 * @param unitCode  unit code
 * @param portSlotOut  receives port, slot
 */
void mcReq_splitUnitCode_impl(unsigned unitCode, unsigned char *portSlotOut) {
    switch (unitCode) {
    case 0: portSlotOut[0] = 0; portSlotOut[1] = 0; break;
    case 1: portSlotOut[0] = 0; portSlotOut[1] = 1; break;
    case 2: portSlotOut[0] = 0; portSlotOut[1] = 2; break;
    case 3: portSlotOut[0] = 0; portSlotOut[1] = 3; break;
    case 4: portSlotOut[0] = 1; portSlotOut[1] = 0; break;
    case 5: portSlotOut[0] = 1; portSlotOut[1] = 1; break;
    case 6: portSlotOut[0] = 1; portSlotOut[1] = 2; break;
    case 7: portSlotOut[0] = 1; portSlotOut[1] = 3; break;
    }
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_buildSearchPattern);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern unsigned char str_star_b[];
/**
 * Builds the directory-search pattern for a save: "*" followed by the save name, in a zeroed 32-byte buffer.
 *
 * @param dst  pattern buffer (32 bytes)
 * @param saveDesc  ignored (callers pass the save description)
 * @param src  the save name
 * @return the end of the pattern
 */
char *mcReq_buildSearchPattern(char *dst, sMcSaveParam *saveDesc, char *src) {
    char *nameDst = dst + 1;
    memset(dst, 0, 0x20);
    *dst = str_star_b[0];
    func_0041605C(nameDst, src, strlen(src));
    return nameDst + strlen(src);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_buildSaveNames);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
typedef struct { char b[9]; } K9;
extern K9 str_PSCD10088;
extern void f605C(char *, char *, int) __asm__("func_0041605C");
void mcReq_buildSaveNames_impl(char *a, char *b, sMcSaveParam *unused, char *str) __asm__("mcReq_buildSaveNames");
/**
 * Builds a save's directory name and file name, both "PSCD10088" followed by the save name, each in a zeroed 32-byte
 * buffer.
 *
 * @param dirName  receives the directory name
 * @param fileName  receives the file name
 * @param saveDesc  ignored (callers pass the save description)
 * @param str  the save name
 */
void mcReq_buildSaveNames_impl(char *dirName, char *fileName, sMcSaveParam *saveDesc, char *str) {
    char *nameDst;
    memset(dirName, 0, 0x20);
    *(K9 *)dirName = str_PSCD10088;
    nameDst = dirName + 9;
    f605C(nameDst, str, strlen(str));
    nameDst = fileName + 9;
    strlen(str);
    memset(fileName, 0, 0x20);
    *(K9 *)fileName = str_PSCD10088;
    f605C(nameDst, str, strlen(str));
    strlen(str);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_stepCreate);
#ifdef SKIP_ASM
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

extern char *fA8F8_A7A0(char *, sMcSaveParam *, char *) __asm__("mcReq_buildSearchPattern");

/**
 * Step handler of the memory-card create operations (1: search the usable units, 4: one unit); the per-op handler
 * table mcReq_opHandlerTable holds it for ops 1 and 4.
 *
 * Unit check, then a search for the save (it must not exist: error 8), the free space (at least driver +0x420 bytes,
 * else 14), a second query against +0x424 and the directory ("PSCD10088" + name). Then creates the main file dir/dir
 * (mode 515), flushes and closes it; writes the icon data to view.ico and the 964-byte icon.sys block from the save
 * description, each opened, written, flushed and closed; and releases the unit. With no card (3) operation 1 tries the
 * next usable unit; when the unit is released with an error it does too. Failures go to the flush, close or release
 * cleanup (mcReq_startFlushCleanup, mcReq_startCloseCleanup, mcReq_startReleaseCleanup).
 *
 * @param callResult  checked result of the finished card call
 * @param st  receives 1 while running, 2 when finished
 * @param res  the poll's result word
 * @return 0 or an error code
 */
int mcReq_stepCreate(int callResult, int *st, int *res) {
    char path[80];
    int pollValue;

    if (st == 0) return 18;
    if (res == 0) return 18;
    if (mcReq_current->op != 1 && mcReq_current->op != 4) return 18;
    *st = 1;
    switch (mcReq_current->st) {
    case 1:
        if (callResult == 0) {
            fA8F8_A7A0(path, &mcReq_driver->saveDesc, mcReq_current->body.name);
            mcReq_current->st = 2;
            mcReq_driver->getDir(path, mcReq_current->body.slot);
            break;
        }
        if (callResult == 3) {
            if (mcReq_current->op == 1) {
                mcReq_current->body.slot = mcReq_findNextSlot(mcReq_driver->ports, mcReq_current->searchDir);
                if (mcReq_current->body.slot != -1) {
                    mcReq_current->st = 1;
                    mcReq_driver->checkUnit(mcReq_current->body.slot);
                    return 0;
                }
                *st = 2;
                return mcReq_getError();
            }
            *st = 2;
            return 3;
        }
        *st = 2;
        return callResult;
    case 2:
        if (callResult == 0) {
            pollValue = *res;
            if (pollValue == 0) {
                mcReq_current->st = 3;
                mcReq_driver->queryFreeSpace(mcReq_current->body.slot);
                break;
            }
            if (pollValue == 1) {
                mcReq_setError(8);
                mcReq_current->st = 26;
                mcReq_driver->releaseUnit(mcReq_current->body.slot);
                break;
            }
            *st = 2;
            return 10;
        }
        mcReq_setError(callResult);
        return mcReq_startReleaseCleanup(mcReq_current->body.slot, st);
    case 3:
        if (callResult == 0) {
            pollValue = *res;
            if (pollValue < 0) {
                *st = 2;
                return 10;
            }
            if ((unsigned)pollValue >= (unsigned)mcReq_driver->saveSize) {
                mcReq_current->st = 4;
                mcReq_driver->queryFreeEntries(mcReq_current->body.slot);
                break;
            }
            mcReq_setError(0xE);
            mcReq_current->st = 26;
            mcReq_driver->releaseUnit(mcReq_current->body.slot);
            break;
        }
        mcReq_setError(callResult);
        return mcReq_startReleaseCleanup(mcReq_current->body.slot, st);
    case 4:
        if (callResult == 0) {
            pollValue = *res;
            if (pollValue < 0) {
                *st = 2;
                return 10;
            }
            if ((unsigned)pollValue >= (unsigned)mcReq_driver->entriesNeeded) {
                mcReq_buildSaveNames_impl(mcReq_current->body.dir, mcReq_current->body.file, &mcReq_driver->saveDesc,
                                   mcReq_current->body.name);
                mcReq_current->st = 5;
                mcReq_driver->makeDir(mcReq_current->body.dir, mcReq_driver->saveSize,
                                                              mcReq_current->body.slot);
                break;
            }
            mcReq_setError(0xE);
            mcReq_current->st = 26;
            mcReq_driver->releaseUnit(mcReq_current->body.slot);
            break;
        }
        mcReq_setError(callResult);
        return mcReq_startReleaseCleanup(mcReq_current->body.slot, st);
    case 5:
        if (callResult == 0) {
            mcReq_current->st = 0xE;
            mcReq_driver->open(mcReq_current->body.dir,
                                                                  mcReq_current->body.dir, mcReq_current->body.slot, 515);
            break;
        }
        mcReq_setError(callResult);
        return mcReq_startReleaseCleanup(mcReq_current->body.slot, st);
    case 0xE:
        if (callResult == 0) {
            int openResult = *res;
            if (openResult >= 0) {
                mcReq_current->st = 0x10;
                mcReq_current->body.port = openResult;
                mcReq_driver->flush(openResult);
                break;
            }
            mcReq_setError(0);
            return mcReq_startFlushCleanup(&mcReq_current->body, st);
        }
        mcReq_setError(callResult);
        return mcReq_startFlushCleanup(&mcReq_current->body, st);
    case 0x10:
        if (callResult == 0) {
            mcReq_current->st = 17;
            mcReq_driver->close(mcReq_current->body.port);
            break;
        }
        mcReq_setError(callResult);
        return mcReq_startCloseCleanup(&mcReq_current->body, st);
    case 17:
        if (callResult == 0) {
            mcReq_current->st = 6;
            mcReq_driver->open(mcReq_current->body.dir, "view.ico", mcReq_current->body.slot, 515);
            break;
        }
        mcReq_setError(callResult);
        return mcReq_startReleaseCleanup(mcReq_current->body.slot, st);
    case 6:
        if (callResult == 0) {
                int openResult = *res;
            mcReq_current->st = 7;
            mcReq_current->body.port = openResult;
            mcReq_driver->write(openResult, mcReq_driver->saveDesc.port, mcReq_driver->saveDesc.id);
            break;
        }
        mcReq_setError(callResult);
        return mcReq_startReleaseCleanup(mcReq_current->body.slot, st);
    case 7:
        if (callResult == 0) {
            mcReq_current->st = 8;
            mcReq_driver->flush(mcReq_current->body.port);
            break;
        }
        mcReq_setError(callResult);
        return mcReq_startFlushCleanup(&mcReq_current->body, st);
    case 8:
        if (callResult == 0) {
            mcReq_current->st = 9;
            mcReq_driver->close(mcReq_current->body.port);
            break;
        }
        mcReq_setError(callResult);
        return mcReq_startCloseCleanup(&mcReq_current->body, st);
    case 9:
        if (callResult == 0) {
            mcReq_current->st = 10;
            mcReq_driver->open(mcReq_current->body.dir, "icon.sys", mcReq_current->body.slot, 515);
            break;
        }
        mcReq_setError(callResult);
        return mcReq_startReleaseCleanup(mcReq_current->body.slot, st);
    case 10:
        if (callResult == 0) {
                int openResult = *res;
            mcReq_current->body.port = openResult;
            mcReq_current->st = 11;
            mcReq_driver->write(openResult, &mcReq_driver->saveDesc.icon, 964);
            break;
        }
        mcReq_setError(callResult);
        return mcReq_startReleaseCleanup(mcReq_current->body.slot, st);
    case 11:
        if (callResult == 0) {
            mcReq_current->st = 0xC;
            mcReq_driver->flush(mcReq_current->body.port);
            break;
        }
        mcReq_setError(callResult);
        return mcReq_startFlushCleanup(&mcReq_current->body, st);
    case 0xC:
        if (callResult == 0) {
            mcReq_current->st = 13;
            mcReq_driver->close(mcReq_current->body.port);
            break;
        }
        mcReq_setError(callResult);
        return mcReq_startCloseCleanup(&mcReq_current->body, st);
    case 13:
        if (callResult == 0) {
            mcReq_current->st = 26;
            mcReq_driver->releaseUnit(mcReq_current->body.slot);
            break;
        }
        mcReq_setError(callResult);
        return mcReq_startReleaseCleanup(mcReq_current->body.slot, st);
    case 26:
        if (callResult == 0) {
            if (mcReq_current->op == 4) {
                *st = 2;
                return mcReq_getError();
            }
            if (mcReq_getError() == 0) {
                *st = 2;
                return 0;
            }
            mcReq_current->body.slot = mcReq_findNextSlot(mcReq_driver->ports, mcReq_current->searchDir);
            if (mcReq_current->body.slot != -1) {
                mcReq_current->st = 1;
                mcReq_driver->checkUnit(mcReq_current->body.slot);
                return 0;
            }
            *st = 2;
            return mcReq_getError();
        }
        *st = 2;
        return callResult;
    default:
        *st = 2;
        return 18;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_stepDelete);
#ifdef SKIP_ASM
/* mcReq_current: the pending memory-card request (0x74 bytes). body is a copy of the caller's parameter block. */

/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. */

extern char *fAE50_A7A0(char *, sMcSaveParam *, char *) __asm__("mcReq_buildSearchPattern");

/**
 * Step handler of the memory-card delete operations (2: search the usable units, 5: one unit); the per-op handler
 * table mcReq_opHandlerTable holds it for ops 2 and 5.
 *
 * Unit check, then a search for the save; when found, copies its name (driver callback +0x44) and deletes icon.sys,
 * view.ico and the main file in its directory, then the directory, and releases the unit. Not finding a file (4) is
 * ignored; no card (3) skips to releasing the unit; other errors are recorded while the deletes go on. Not finding the
 * save records error 4. Operation 2 tries the next usable unit after an error.
 *
 * @param callResult  checked result of the finished card call
 * @param st  receives 1 while running, 2 when finished
 * @param res  the poll's result word
 * @return 0 or an error code
 */
int mcReq_stepDelete(int callResult, int *st, int *res) {
    char path[80];

    if (st == 0) return 18;
    if (res == 0) return 18;
    if (mcReq_current->op != 2 && mcReq_current->op != 5) return 18;
    *st = 1;
    switch (mcReq_current->st) {
    case 1:
        mcReq_setError(0);
        if (callResult == 0) {
            fAE50_A7A0(path, &mcReq_driver->saveDesc, mcReq_current->body.name);
            mcReq_current->st = 2;
            mcReq_driver->getDir(path, mcReq_current->body.slot);
            break;
        }
        if (callResult == 3) {
            if (mcReq_current->op == 2) {
                mcReq_current->body.slot = mcReq_findNextSlot(mcReq_driver->ports, mcReq_current->searchDir);
                if (mcReq_current->body.slot != -1) {
                    mcReq_current->st = 1;
                    mcReq_driver->checkUnit(mcReq_current->body.slot);
                    return 0;
                }
                *st = 2;
                return mcReq_getError();
            }
            *st = 2;
            return 3;
        }
        *st = 2;
        return callResult;
    case 2:
        if (callResult == 0) {
            if (*res == 1) {
                mcReq_driver->getFoundName(mcReq_current->body.dir);
                mcReq_current->st = 19;
                mcReq_driver->deleteFile(mcReq_current->body.dir, "icon.sys", mcReq_current->body.slot);
                break;
            }
            if (*res == 0) {
                mcReq_setError(4);
                return mcReq_startReleaseCleanup(mcReq_current->body.slot, st);
            }
            *st = 2;
            return 10;
        }
        mcReq_setError(callResult);
        return mcReq_startReleaseCleanup(mcReq_current->body.slot, st);
    case 19:
        if (callResult == 3) {
            if (mcReq_getError() == 0) mcReq_setError(callResult);
            return mcReq_startReleaseCleanup(mcReq_current->body.slot, st);
        }
        if (callResult != 4) {
            if (mcReq_getError() == 0) mcReq_setError(callResult);
        }
        mcReq_current->st = 20;
        mcReq_driver->deleteFile(mcReq_current->body.dir, "view.ico", mcReq_current->body.slot);
        break;
    case 20:
        if (callResult == 3) {
            if (mcReq_getError() == 0) mcReq_setError(callResult);
            return mcReq_startReleaseCleanup(mcReq_current->body.slot, st);
        }
        if (callResult != 4) {
            if (mcReq_getError() == 0) mcReq_setError(callResult);
        }
        mcReq_current->st = 21;
        mcReq_driver->deleteFile(mcReq_current->body.dir,
                                                        mcReq_current->body.dir, mcReq_current->body.slot);
        break;
    case 21:
        if (callResult == 3) {
            if (mcReq_getError() == 0) mcReq_setError(callResult);
            return mcReq_startReleaseCleanup(mcReq_current->body.slot, st);
        }
        if (callResult != 4) {
            if (mcReq_getError() == 0) mcReq_setError(callResult);
        }
        mcReq_current->st = 18;
        mcReq_driver->deleteDir(mcReq_current->body.dir, mcReq_current->body.slot);
        break;
    case 18:
        if (callResult == 0) {
            if (mcReq_getError() == 0) mcReq_setError(0);
            mcReq_current->st = 26;
            mcReq_driver->releaseUnit(mcReq_current->body.slot);
            break;
        }
        if (mcReq_getError() == 0) mcReq_setError(callResult);
        return mcReq_startReleaseCleanup(mcReq_current->body.slot, st);
    case 26:
        if (callResult == 0) {
            if (mcReq_current->op == 5) {
                *st = 2;
                return mcReq_getError();
            }
            if (mcReq_getError() == 0) {
                *st = 2;
                return 0;
            }
            mcReq_current->body.slot = mcReq_findNextSlot(mcReq_driver->ports, mcReq_current->searchDir);
            if (mcReq_current->body.slot != -1) {
                mcReq_current->st = 1;
                mcReq_driver->checkUnit(mcReq_current->body.slot);
                return 0;
            }
            *st = 2;
            return mcReq_getError();
        }
        *st = 2;
        return callResult;
    default:
        *st = 2;
        return 18;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcHook_acceptDirEntry);
#ifdef SKIP_ASM
/**
 * Returns 1 (the save-entry filter behind mcReq_filterDirEntry accepts everything).
 *
 * @return 1
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int mcHook_acceptDirEntry(void) { return 1; }
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcHook_computeNewSaveSize);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
static inline unsigned roundup_kb(unsigned v) { if (v & 0x3FF) return ((v >> 10) + 1) << 10; return (v >> 10) << 10; }
/**
 * Computes the space a new save needs: the record size (+0x3CC) and the icon size (+0x4) of the save description, each
 * rounded up to 1 KB, plus 5120 bytes; @p kind is set to 3.
 *
 * @param saveDesc  the save description
 * @param out  receives the byte count
 * @param kind  receives 3 (compared with the second space query)
 */
void mcHook_computeNewSaveSize(sMcSaveParam *saveDesc, int *out, int *kind) {
    unsigned recordBytes = roundup_kb(saveDesc->recordSize);
    unsigned iconBytes = roundup_kb(saveDesc->id);
    *out = recordBytes + iconBytes + 5120;
    *kind = 3;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcHook_getCrcInterface);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Stores the CRC interface (crcIface_get, crcIface_funcTable) through @p out when it is not 0.
 *
 * @param out  output pointer
 */
void mcHook_getCrcInterface(char **out) {
    char *crcIface = crcIface_get();
    if (out) *out = crcIface;
}
#endif

/**
 * Empty hook of the memory-card request layer (called with 1 when a request starts and 0 when some finish).
 */
void mcHook_notifyBusy(void) {
}

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcHook_getSeekBase);
#ifdef SKIP_ASM
/**
 * Returns 0 (the base offset of seeks in a save file).
 *
 * @return 0
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int mcHook_getSeekBase(void) { return 0; }
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcHook_checkSaveDescription);
#ifdef SKIP_ASM
/**
 * Checks the save description pointer: 0 when set, 12 when 0.
 *
 * @param saveDesc  the description
 * @return 0 or 12
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int mcHook_checkSaveDescription(int saveDesc) { return saveDesc ? 0 : 12; }
#endif
