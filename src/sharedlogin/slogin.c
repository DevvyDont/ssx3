#include "common.h"
#include "seg/dirtynet.h"
#include "dirtysock/dirtydnas.h"
#include "libc.h"
#include "sharedlogin/savedescription.h"

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_setStarted);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Sets the network-account library's started flag slogin_startedFlag (slogin_init calls it first).
 *
 * @return 0
 */
int slogin_setStarted(void) { slogin_startedFlag = 1; return 0; }
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_clearStarted);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Clears the network-account library's started flag slogin_startedFlag (slogin_shutdown calls it last).
 *
 * @return 0
 */
int slogin_clearStarted(void) { slogin_startedFlag = 0; return 0; }
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_createSession);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* The caller's 0x64-byte save-parameter block. [U] +0x4 the port, +0x48 the save name (saveRec_startReopen), +0x60 the
   record
   table's CRC (saveRec_startClose, saveRec_update). */
struct sMcParams {
    int w[18];                          /* 0x00 */
    char name[24];                      /* 0x48 */
    int crc;                            /* 0x60 */
};

/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */
struct sNetHdr { int w[17]; };

/* What slogin_init / slogin_createSession get: the memory-card callback table and the heap. */
struct sNetInit {
    struct sNetHdr *callbacks;          /* 0x0 */
    int heap;                           /* 0x4 */
};

/* The step state of a phase (+0x14 of it): slogin_runModeStep saves it as one block (cur.step -> saved.step) when a step
   begins or fails. The handler slots hold code addresses that callers cast to the handler's type. */
struct sNetStep {
    int phase;                          /* +0x00 (session +0xEC): 4 begin, 0 start, 1 poll, 2 finish, 5 done */
    void *start;                        /* +0x04: the mode's start function (phase 0) */
    void *poll;                         /* +0x08: the poll function (phase 1, slogin_pollCardMode) */
    void *finish;                       /* +0x0C: the phase-2 function */
    void *completion;                   /* +0x10: run once by the poll when the card work is done */
    void *cleanup;                      /* +0x14: run once by the poll when the poll itself fails */
};

/* Handler names are ours, from [U] slogin_enterCardMode (which installs them per mode) and slogin_advanceOperation (which runs them). */
struct sNetPhase {
    unsigned mode;                      /* +0x00 */
    void *stepFn;                       /* +0x04 (session +0xDC): a card mode's step function (slogin_runModeStep) */
    void *nextModeFn;                   /* +0x08: picks the next mode when one finishes (slogin_enterNextCardMode, ...) */
    void *errorFn;                      /* +0x0C: the mode's error handler (slogin_onCardModeError, ...) */
    void *dispatchFn;                   /* +0x10: mode 9's dispatcher that chooses the first mode (slogin_enterFirstMode) */
    struct sNetStep step;               /* +0x14 */
};

struct sNetAcct {
    struct sNetHdr hdr;                 /* 0x00 */
    struct sMcParams params;            /* 0x44 */
    char name[0x11];                    /* 0xA8 */
    char pass[0x11];                    /* 0xB9 */
    struct sAcctOut *out;               /* 0xCC */
    unsigned st;                        /* 0xD0 */
    void *operationPoll;                /* 0xD4: (name ours) [U] slogin_beginOperation installs slogin_advanceOperation, which
                                           slogin_update runs every frame */
    struct sNetPhase cur;               /* 0xD8 */
    unsigned lastOperation;             /* 0x104: (name ours) [U] slogin_beginOperation stores the operation started;
                                           slogin_getLastOperation returns it (st goes back to 4 when idle, this does not) */
    int f108;
    struct sNetPhase saved;             /* 0x10C */
    int portList;                       /* 0x138: (names ours) [U] slogin_createSession 0 and -1: the -1-terminated unit */
    int portListEnd;                    /* 0x13C: list {0, -1} slogin_openSaveRecords passes to saveRec_open */
    int heap;                           /* 0x140 */
    char *recordBuf;                    /* 0x144: (name ours) [U] the 17-byte ACCT / PASS record buffer
                                           (saveRec_allocBuffer allocates it, slogin_freeNameBuffer / slogin_freePasswordBuffer free it) */
    int pendingError;                   /* 0x148: (name ours) [U] slogin_onCardModeError keeps an error here while the save
                                           closes; slogin_reportKeptError hands it back */
};

extern struct sNetAcct *slogin_session;

extern struct sNetAcct *f6728(int, int, int) __asm__("TibExtMemAlloc");
/**
 * Creates the network-account session slogin_session (0x14C bytes).
 *
 * Allocates it from the heap @p initParams->heap with TibExtMemAlloc and zeroes it, keeps the heap (+0x140), copies the
 * 17 memory-card callbacks from the table @p initParams->callbacks into its head, and sets it idle: operation 4 (+0xD0,
 * +0x104), mode 10 (+0xD8), phase 5 (+0xEC), +0x148 and +0x138 0, +0x13C -1 (so +0x138 is the port list {0, -1} for
 * slogin_openSaveRecords).
 *
 * @param initParams  {callback table, heap}
 * @return 0
 */
int slogin_createSession(struct sNetInit *initParams) {
    struct sNetAcct *session;
    struct sNetAcct *sessionReload;
    slogin_session = f6728(initParams->heap, 332, 4);
    memset(slogin_session, 0, 332);
    session = slogin_session;
    session->heap = initParams->heap;
    session->hdr = *initParams->callbacks;
    sessionReload = slogin_session;
    sessionReload->st = 4;
    sessionReload->lastOperation = 4;
    sessionReload->pendingError = 0;
    sessionReload->portList = 0;
    sessionReload->cur.mode = 10;
    sessionReload->cur.step.phase = 5;
    sessionReload->portListEnd = -1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_freeSession);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

extern void TibExtMemFree(int, char *, int, int);
/**
 * Frees the network-account session slogin_session back to its heap (TibExtMemFree) and clears the pointer.
 *
 * @return 0
 */
int slogin_freeSession(void) {
    TibExtMemFree(slogin_session->heap, (char *)slogin_session, 332, 4);
    slogin_session = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_openSaveRecords);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

typedef struct { char b[0x1A]; } K6DC8;
extern K6DC8 str_Copyright_Electronic_Arts;
extern int fB800(void) __asm__("xorIface_get");
extern int fC0E8(void *) __asm__("saveRec_open");
typedef struct { int a; int *p; struct sNetAcct *d; K6DC8 *buf; int len; int r; int v; } R6DC8;
/**
 * Opens the save-record manager for the network-account session (saveRec_open).
 *
 * Passes: at most 2 records, the port list at +0x138 (port 0 only), the session's 17 card callbacks, the 26-byte cipher
 * key "Copyright Electronic Arts" (with its NUL), the XOR cipher interface (xorIface_get) and the session's heap. The
 * result goes through slogin_mapSaveRecordError.
 *
 * @return the mapped error, 0 on success
 */
int slogin_openSaveRecords(void) {
    K6DC8 buf;
    R6DC8 req;
    struct sNetAcct *session = slogin_session;
    buf = str_Copyright_Electronic_Arts;
    req.a = 2;
    req.p = &session->portList;
    req.d = session;
    req.len = 26;
    req.buf = &buf;
    req.r = fB800();
    req.v = slogin_session->heap;
    return slogin_mapSaveRecordError(fC0E8(&req));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_closeSaveRecords);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Closes the save-record manager (saveRec_close) and returns the error mapped by slogin_mapSaveRecordError.
 *
 * @return the mapped error, 0 on success
 */
int slogin_closeSaveRecords(void) { return slogin_mapSaveRecordError(saveRec_close()); }
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startOperation);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Starts a network-account operation when the session is idle (operation word +0xD0 == 4), with slogin_beginOperation.
 *
 * Operations: 0 create the account save, 1 save the name and password, 2 load them, 3 delete the save.
 *
 * @param operation  the operation
 * @return 0, or 22 when an operation is already running
 */
int slogin_startOperation(int operation) {
    int errorCode = 0;
    if (slogin_session->st == 4) {
        slogin_beginOperation(operation);
    } else {
        errorCode = 22;
    }
    return errorCode;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_advanceOperation);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Advances the running network-account operation (installed at +0xD4 by slogin_beginOperation, called by slogin_update).
 *
 * Returns 0xF when idle. In a card mode (below 9) it runs the step function (+0xDC, slogin_runModeStep); in mode 9 it calls
 * the dispatcher (+0xE8, slogin_enterFirstMode) to choose the first mode. Likely bug: *@p out is cleared before @p out is
 * checked for 0.
 *
 * @param out  receives 1 while running, 2 when the operation has finished
 * @return 0 or an error code
 */
int slogin_advanceOperation(int *out) {
    int err = 0; struct sNetAcct *session;
    *out = 0;
    if (out == 0) err = 7;
    session = slogin_session;
    if (session->st >= 4) err = 0xF;
    if (err == 0) {
        if (slogin_session->cur.mode < 9) err = ((int (*)(int *, struct sNetAcct *))session->cur.stepFn)(out, session);
        else ((void (*)(int *, int *))slogin_session->cur.dispatchFn)(out, &err);
    }
    return err;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_runModeStep);
#ifdef SKIP_ASM
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */
/**
 * Runs one step of the current network-account mode through its phase (+0xEC).
 *
 * Phase 4 begins (saving the phase block to +0x10C) and moves to 0; phase 0 calls the start function (+0xF0), then goes
 * to 1, or on failure to 2, running the step once more for its cleanup and finishing (slogin_finishPhase); phase 1 polls
 * (+0xF4, slogin_pollCardMode) and finishes when the card work is done (@p out 2), failing like phase 0; phase 2 calls +0xF8;
 * phase 5 returns 0x10, anything else 17. Then a finished step calls the next-mode handler (+0xE0) and a failed one the
 * error handler (+0xE4). Likely bug: *@p out is written before @p out is checked for 0.
 *
 * @param out  receives 1 while running, 2 when the mode finished
 * @return 0 or an error code
 */
int slogin_runModeStep(int *out) {
    int startFailOut;
    int st;
    int pollFailOut;
    int result;
    result = 0;
    *out = 0;
    if (out == 0) result = 7;
    if (slogin_session->cur.mode >= 9) {
        if (slogin_session->cur.mode == 10) result = 0xC;
        else result = 13;
    }
    if (result == 0) {
        switch (slogin_session->cur.step.phase) {
        case 4:
            slogin_session->saved.step = slogin_session->cur.step;
            slogin_session->cur.step.phase = 0;
            *out = 1;
            break;
        case 0:
            result = ((int (*)(void))slogin_session->cur.step.start)();
            if (result == 0) {
                slogin_session->saved.step = slogin_session->cur.step;
                slogin_session->cur.step.phase = 1;
                *out = 1;
            } else {
                slogin_session->saved.step = slogin_session->cur.step;
                slogin_session->cur.step.phase = 2;
                ((int (*)(int *))slogin_session->cur.stepFn)(&startFailOut);
                slogin_finishPhase();
            }
            break;
        case 1:
            result = ((int (*)(int *))slogin_session->cur.step.poll)(&st);
            if (result == 0) {
                *out = 1;
                if (st == 2) {
                    *out = 2;
                    slogin_finishPhase();
                }
            } else {
                slogin_session->saved.step = slogin_session->cur.step;
                slogin_session->cur.step.phase = 2;
                ((int (*)(int *))slogin_session->cur.stepFn)(&pollFailOut);
                slogin_finishPhase();
            }
            break;
        case 2:
            result = ((int (*)(void))slogin_session->cur.step.finish)();
            break;
        case 5:
            result = 0x10;
            break;
        default:
            result = 17;
            break;
        }
    }
    if (result == 0) {
        if (*out == 2) ((void (*)(int *, int *))slogin_session->cur.nextModeFn)(out, &result);
    } else {
        ((void (*)(int *, int *))slogin_session->cur.errorFn)(out, &result);
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onCardModeError);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Error handler of network-account modes 0..5: keeps the error in +0x148, clears it and switches to mode 7 (close the
 * save) so the operation reports the error after closing.
 *
 * @param statusOut  receives 1 (still running)
 * @param errorInOut  the error; cleared
 * @return slogin_enterCardMode's result
 */
int slogin_onCardModeError(int *statusOut, int *errorInOut) {
    *statusOut = 1;
    slogin_session->pendingError = *errorInOut;
    *errorInOut = 0;
    return slogin_enterCardMode(7, 0);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onCloseModeError);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Error handler of network-account modes 6 and 8: returns the session to idle (slogin_returnToIdle).
 *
 * @return 0
 */
int slogin_onCloseModeError(void) { return slogin_returnToIdle(); }
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_enterNextCardMode);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Next-mode handler of network-account modes 0..5: picks the following card step of the operation.
 *
 * Mode 0 (create) goes to 1 (open); mode 1 goes to 2 (write ACCT) for operations 0 and 1 or to 4 (read ACCT) for
 * operation 2; 2 goes to 3 (write PASS), 4 to 5 (read PASS), and 3 and 5 to 6 (close). Enters the new mode with
 * slogin_enterCardMode, saving the current phase block. Any other case fails with 0xC.
 *
 * @param statusOut  receives 1 (still running), or 0 on failure
 * @param errorOut  receives the error on failure
 * @return slogin_enterCardMode's result, or 0xC
 */
int slogin_enterNextCardMode(int *statusOut, int *errorOut) {
    int x; int err = 0xC;
    *statusOut = 1;
    switch (slogin_session->cur.mode) {
    case 0: x = 1; break;
    case 1: { unsigned sel = slogin_session->st;
        if (sel >= 2) { if (sel != 2) goto fail; x = 4; } else x = 2; break; }
    case 2: x = 3; break;
    case 4: x = 5; break;
    case 3: case 5: x = 6; break;
    default: goto fail;
    }
    return slogin_enterCardMode(x, 1);
fail:
    *errorOut = err; *statusOut = 0; return err;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onCloseModeDone);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Next-mode handler of network-account modes 6 and 8: returns the session to idle and reports the operation finished.
 *
 * @param statusOut  receives 2 (finished)
 */
void slogin_onCloseModeDone(int *statusOut) { slogin_returnToIdle(); *statusOut = 2; }
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_reportKeptError);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Handler of network-account mode 7 (closing after an error): hands back the error kept in +0x148, clears it and
 * returns the session to idle.
 *
 * @param statusOut  status output (not written)
 * @param errorOut  receives the kept error
 * @return slogin_returnToIdle's result (0)
 */
int slogin_reportKeptError(int statusOut, int *errorOut) {
    *errorOut = slogin_session->pendingError;
    slogin_session->pendingError = 0;
    return slogin_returnToIdle();
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_enterFirstMode);
#ifdef SKIP_ASM
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Mode-9 dispatcher of the network-account session: enters the first card mode of the operation.
 *
 * Operation 0 starts with mode 0 (create the save), operations 1 and 2 with mode 1 (open it), operation 3 with mode 8
 * (delete it); entered with slogin_enterCardMode, saving the phase block. Outside mode 9 or for another operation it fails
 * with 0xC.
 *
 * @param statusOut  receives 1 (still running), or 0 on failure
 * @param errorOut  receives the error on failure
 * @return slogin_enterCardMode's result, or 0xC
 */
int slogin_enterFirstMode(int *statusOut, int *errorOut) {
    int ret;
    if (slogin_session->cur.mode == 9) {
        *statusOut = 1;
        switch (slogin_session->st) {
        case 0: ret = slogin_enterCardMode(0, 1); break;
        case 1: case 2: ret = slogin_enterCardMode(1, 1); break;
        case 3: ret = slogin_enterCardMode(8, 1); break;
        default: ret = 0xC; *errorOut = ret; *statusOut = 0; break;
        }
    } else {
        ret = 0xC; *errorOut = ret; *statusOut = 0;
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startCreateSave);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Start function of network-account mode 0: creates the "slogin" save on any port (saveRec_startCreate), with slogin_onSaveCreated
 * as completion.
 *
 * @return the error mapped by slogin_mapSaveRecordError
 */
int slogin_startCreateSave(void) {
    struct sNetAcct *session = slogin_session;
    session->cur.step.completion = slogin_onSaveCreated;
    session->cur.step.cleanup = 0;
    return slogin_mapSaveRecordError(saveRec_startCreate("slogin", -1, 0));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startOpenSave);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

extern int saveRec_startOpen_73F0(char *, int, int) __asm__("saveRec_startOpen");
/**
 * Start function of network-account mode 1: opens the "slogin" save on any port (saveRec_startOpen), with slogin_onSaveOpened as
 * completion.
 *
 * @return the error mapped by slogin_mapSaveRecordError
 */
int slogin_startOpenSave(void) {
    struct sNetAcct *session = slogin_session;
    session->cur.step.completion = slogin_onSaveOpened;
    session->cur.step.cleanup = 0;
    return slogin_mapSaveRecordError(saveRec_startOpen_73F0("slogin", -1, 0));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startDeleteSave);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Start function of network-account mode 8: deletes the "slogin" save on any port (saveRec_startDelete), without a
 * completion.
 *
 * @return the error mapped by slogin_mapSaveRecordError
 */
int slogin_startDeleteSave(void) {
    struct sNetAcct *session = slogin_session;
    session->cur.step.completion = 0;
    session->cur.step.cleanup = 0;
    return slogin_mapSaveRecordError(saveRec_startDelete("slogin", -1, 0));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startWriteName);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/* A 0x11-byte name copied as a block. */
struct sName17 { char b[17]; };

/* The caller's 34-byte account buffer (slogin_startReadAccount): the user name, then the password at +0x11. */
struct sAcctOut {
    struct sName17 name;                /* 0x00 */
    struct sName17 pass;                /* 0x11 */
};

extern char fn7920[] __asm__("slogin_freeNameBuffer");
extern char fn78E0[] __asm__("slogin_onNameWritten");
extern int fC548(struct sMcParams *, int, int, char *, int) __asm__("saveRec_startWriteRecord");
/**
 * Start function of network-account mode 2: writes the user name as the save's 'ACCT' record.
 *
 * Allocates a 17-byte record buffer (saveRec_allocBuffer, into +0x144), copies the name (+0xA8) into it and starts the write
 * (saveRec_startWriteRecord with the open save's parameters at +0x44). Completion slogin_onNameWritten and error cleanup slogin_freeNameBuffer
 * free the buffer.
 *
 * @return the error mapped by slogin_mapSaveRecordError
 */
int slogin_startWriteName(void) {
    int result;
    struct sNetAcct *session = slogin_session;
    session->cur.step.completion = fn78E0;
    session->cur.step.cleanup = fn7920;
    result = slogin_mapSaveRecordError(saveRec_allocBuffer((char *)&session->recordBuf, session->heap, 17, 0));
    if (result == 0) {
        struct sNetAcct *sessionReload = slogin_session;
        struct sName17 *dst = (struct sName17 *)sessionReload->recordBuf;
        *dst = *(struct sName17 *)sessionReload->name;
        result = slogin_mapSaveRecordError(
                fC548(&slogin_session->params, 0x41434354, 0, slogin_session->recordBuf, 17));
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startWritePassword);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/* A 0x11-byte name copied as a block. */
extern char fn7958[] __asm__("slogin_freePasswordBuffer");
extern char fn7900[] __asm__("slogin_onPasswordWritten");
/**
 * Start function of network-account mode 3: writes the password as the save's 'PASS' record.
 *
 * Like slogin_startWriteName with the password (+0xB9); completion slogin_onPasswordWritten and cleanup slogin_freePasswordBuffer free the buffer.
 *
 * @return the error mapped by slogin_mapSaveRecordError
 */
int slogin_startWritePassword(void) {
    int result;
    struct sNetAcct *session = slogin_session;
    session->cur.step.completion = fn7900;
    session->cur.step.cleanup = fn7958;
    result = slogin_mapSaveRecordError(saveRec_allocBuffer((char *)&session->recordBuf, session->heap, 17, 0));
    if (result == 0) {
        struct sNetAcct *sessionReload = slogin_session;
        struct sName17 *dst = (struct sName17 *)sessionReload->recordBuf;
        *dst = *(struct sName17 *)sessionReload->pass;
        result = slogin_mapSaveRecordError(
                fC548(&slogin_session->params, 0x50415353, 0, slogin_session->recordBuf, 17));
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startReadName);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

extern char fn7920[] __asm__("slogin_freeNameBuffer");
extern char fn7840[] __asm__("slogin_onNameRead");
extern int saveRec_startReadRecord(struct sMcParams *, int, int, char *, int);
/**
 * Start function of network-account mode 4: reads the save's 'ACCT' record into a new 17-byte buffer (+0x144) with
 * saveRec_startReadRecord.
 *
 * Completion slogin_onNameRead copies it to the caller's output; cleanup slogin_freeNameBuffer frees it.
 *
 * @return the error mapped by slogin_mapSaveRecordError
 */
int slogin_startReadName(void) {
    int result;
    struct sNetAcct *session = slogin_session;
    session->cur.step.completion = fn7840;
    session->cur.step.cleanup = fn7920;
    result = slogin_mapSaveRecordError(saveRec_allocBuffer((char *)&session->recordBuf, session->heap, 17, 0));
    if (result == 0) {
        struct sNetAcct *sessionReload = slogin_session;
        result = slogin_mapSaveRecordError(saveRec_startReadRecord(&sessionReload->params, 0x41434354, 0,
                                                                   sessionReload->recordBuf, 17));
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startReadPassword);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

extern char fn7958[] __asm__("slogin_freePasswordBuffer");
extern char fn7890[] __asm__("slogin_onPasswordRead");
/**
 * Start function of network-account mode 5: reads the save's 'PASS' record into a new 17-byte buffer (+0x144) with
 * saveRec_startReadRecord.
 *
 * Completion slogin_onPasswordRead copies it to the caller's output + 0x11; cleanup slogin_freePasswordBuffer frees it.
 *
 * @return the error mapped by slogin_mapSaveRecordError
 */
int slogin_startReadPassword(void) {
    int result;
    struct sNetAcct *session = slogin_session;
    session->cur.step.completion = fn7890;
    session->cur.step.cleanup = fn7958;
    result = slogin_mapSaveRecordError(saveRec_allocBuffer((char *)&session->recordBuf, session->heap, 17, 0));
    if (result == 0) {
        struct sNetAcct *sessionReload = slogin_session;
        result = slogin_mapSaveRecordError(saveRec_startReadRecord(&sessionReload->params, 0x50415353, 0,
                                                                   sessionReload->recordBuf, 17));
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startCloseSave);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Start function of network-account modes 6 and 7: closes the open save (saveRec_startClose with its parameters at +0x44).
 *
 * @return the error mapped by slogin_mapSaveRecordError
 */
int slogin_startCloseSave(void) {
    struct sNetAcct *session = slogin_session;
    session->cur.step.completion = 0;
    session->cur.step.cleanup = 0;
    return slogin_mapSaveRecordError(saveRec_startClose(&session->params));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_pollCardMode);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Poll function of every network-account card mode: polls the save-record manager (saveRec_update).
 *
 * Status 1 (busy) is passed on; status 2 (done) first runs the mode's completion (+0xFC) once; status 0 gives error 23
 * and anything else 18. When the poll itself fails, the mode's cleanup (+0x100) runs once instead.
 *
 * @param out  receives 1 while busy, 2 when done
 * @return 0 or the mapped error
 */
int slogin_pollCardMode(int *out) {
    int st[2];
    int err;
    unsigned pollStatus;
    st[0] = 0;
    err = out ? 0 : 7;
    if (err == 0)
        err = slogin_mapSaveRecordError(saveRec_update(st, st + 1));
    if (err == 0) {
        pollStatus = st[0];
        *out = 0;
        switch (pollStatus) {
        case 0:
            err = 23;
            break;
        case 2:
            if (slogin_session->cur.step.completion) {
                err = ((int (*)(void))slogin_session->cur.step.completion)();
                slogin_session->cur.step.completion = 0;
            }
            if (err != 0)
                break;
        case 1:
            *out = pollStatus;
            break;
        default:
            err = 18;
            break;
        }
    } else {
        if (slogin_session->cur.step.cleanup) {
            err = ((int (*)(void))slogin_session->cur.step.cleanup)();
            slogin_session->cur.step.cleanup = 0;
        }
    }
    return err;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_defaultPhase2);
#ifdef SKIP_ASM
/**
 * Phase-2 function of the network-account card modes: does nothing.
 *
 * @return 0
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int slogin_defaultPhase2(void) { return 0; }
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onSaveCreated);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Completion of network-account mode 0: copies the save-record manager's open-save parameters (saveRec_copySaveParams) into the
 * session (+0x44).
 *
 * @return the error mapped by slogin_mapSaveRecordError
 */
int slogin_onSaveCreated(void) { return slogin_mapSaveRecordError(saveRec_copySaveParams(&slogin_session->params)); }
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onSaveOpened);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Completion of network-account mode 1: the same as slogin_onSaveCreated (stores the open-save parameters).
 *
 * @return the error mapped by slogin_mapSaveRecordError
 */
int slogin_onSaveOpened(void) { return slogin_onSaveCreated(); }
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onNameRead);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/* A 0x11-byte name copied as a block. */
/**
 * Completion of network-account mode 4: copies the 17 bytes read for 'ACCT' to the caller's output (+0xCC) and frees
 * the record buffer (slogin_freeNameBuffer).
 */
void slogin_onNameRead(void) {
    slogin_session->out->name = *(struct sName17 *)slogin_session->recordBuf;
    slogin_freeNameBuffer(0);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onPasswordRead);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/* A 0x11-byte name copied as a block. */
/**
 * Completion of network-account mode 5: copies the 17 bytes read for 'PASS' to the caller's output + 0x11 and frees the
 * record buffer (slogin_freePasswordBuffer).
 */
void slogin_onPasswordRead(void) {
    slogin_session->out->pass = *(struct sName17 *)slogin_session->recordBuf;
    slogin_freePasswordBuffer(0);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onNameWritten);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Completion of network-account mode 2: frees the record buffer (slogin_freeNameBuffer).
 *
 * @return the error mapped by slogin_mapSaveRecordError
 */
int slogin_onNameWritten(void) { return slogin_freeNameBuffer(0); }
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onPasswordWritten);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Completion of network-account mode 3: frees the record buffer (slogin_freePasswordBuffer).
 *
 * @return the error mapped by slogin_mapSaveRecordError
 */
int slogin_onPasswordWritten(void) { return slogin_freePasswordBuffer(0); }
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_freeNameBuffer);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

extern int saveRec_freeBuffer_7920(char *, int, int, int) __asm__("saveRec_freeBuffer");
/**
 * Frees the network-account record buffer (+0x144, 17 bytes) with saveRec_freeBuffer. Used for the 'ACCT' modes.
 *
 * @param ignored  ignored (callers pass 0)
 * @return the error mapped by slogin_mapSaveRecordError
 */
int slogin_freeNameBuffer(int ignored) {
    return slogin_mapSaveRecordError(saveRec_freeBuffer_7920(slogin_session->recordBuf, slogin_session->heap, 17, 0));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_freePasswordBuffer);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

extern int saveRec_freeBuffer_7958(char *, int, int, int) __asm__("saveRec_freeBuffer");
/**
 * Frees the network-account record buffer (+0x144, 17 bytes) with saveRec_freeBuffer; identical to slogin_freeNameBuffer and used
 * for the 'PASS' modes.
 *
 * @param ignored  ignored (callers pass 0)
 * @return the error mapped by slogin_mapSaveRecordError
 */
int slogin_freePasswordBuffer(int ignored) {
    return slogin_mapSaveRecordError(saveRec_freeBuffer_7958(slogin_session->recordBuf, slogin_session->heap, 17, 0));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/slogin", slogin_beginOperation);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

extern char fn6EE0[] __asm__("slogin_advanceOperation");
extern char fn7328[] __asm__("slogin_enterFirstMode");
/**
 * Begins network-account operation @p operation.
 *
 * Stores it in +0xD0 and +0x104, installs the operation poll slogin_advanceOperation at +0xD4 (only for operations below 4), and
 * sets mode 9 (choose the first card step) with phase 4, the dispatcher slogin_enterFirstMode at +0xE8 and every other handler
 * cleared.
 *
 * @param operation  operation (0 create, 1 save, 2 load, 3 delete)
 * @return 0, or 0xF for an unknown operation
 */
int slogin_beginOperation(unsigned operation) {
    int errorCode = 0;
    unsigned i;
    slogin_session->st = operation;
    slogin_session->lastOperation = operation;
    if (operation < 4) {
        slogin_session->operationPoll = fn6EE0;
    } else {
        errorCode = 0xF;
    }
    slogin_session->cur.mode = 9;
    slogin_session->cur.step.phase = 4;
    slogin_session->cur.dispatchFn = fn7328;
    slogin_session->cur.nextModeFn = 0;
    slogin_session->cur.errorFn = 0;
    slogin_session->cur.stepFn = 0;
    for (i = 0; i < 3; i++)
        ;
    slogin_session->cur.step.start = 0;
    slogin_session->cur.step.poll = 0;
    slogin_session->cur.step.finish = 0;
    slogin_session->cur.step.completion = 0;
    slogin_session->cur.step.cleanup = 0;
    return errorCode;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_endOperation);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Ends the network-account operation: marks the session idle (operation 4), removes the operation poll and the
 * dispatcher and returns to mode 10 (slogin_returnToIdle).
 *
 * @return 0
 */
int slogin_endOperation(void) {
    struct sNetAcct *session = slogin_session;
    session->st = 4;
    session->operationPoll = 0;
    session->cur.dispatchFn = 0;
    return slogin_returnToIdle();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/slogin", slogin_enterCardMode);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

// (prototype from their definition at line 1929)

// (prototype from their definition at line 1917)

// (prototype from their definition at line 1960)

// (prototype from their definition at line 1967)

/**
 * Enters a network-account card mode.
 *
 * Sets the mode (+0xD8), optionally saving the whole phase block to +0x10C, installs the step function slogin_runModeStep,
 * the next-mode handler (modes 0..5 slogin_enterNextCardMode, 6 and 8 slogin_onCloseModeDone, 7 slogin_reportKeptError) and the error handler (0..5
 * slogin_onCardModeError, 6 and 8 slogin_onCloseModeError, 7 slogin_reportKeptError), then the mode's card functions (slogin_installCardFunctions). Modes: 0
 * create the save, 1 open it, 2 / 3 write ACCT / PASS, 4 / 5 read them, 6 and 7 close, 8 delete.
 *
 * @param mode  the mode
 * @param copy  nonzero to save the phase block first
 * @return 0, or 13 for a mode of 9 or more
 */
int slogin_enterCardMode(int mode, unsigned char copy) {
    int err = 0;
    slogin_session->cur.mode = mode;
    if (copy)
        slogin_session->saved = slogin_session->cur;
    if (slogin_session->cur.mode < 9)
        slogin_session->cur.stepFn = (void *)slogin_runModeStep;
    else
        err = 13;
    if (err == 0) {
        switch (slogin_session->cur.mode) {
        case 0: case 1: case 2: case 3: case 4: case 5:
            slogin_session->cur.nextModeFn = (void *)slogin_enterNextCardMode;
            break;
        case 6: case 8:
            slogin_session->cur.nextModeFn = (void *)slogin_onCloseModeDone;
            break;
        case 7:
            slogin_session->cur.nextModeFn = (void *)slogin_reportKeptError;
            break;
        default:
            err = 13;
            break;
        }
    }
    if (err == 0) {
        switch (slogin_session->cur.mode) {
        case 0: case 1: case 2: case 3: case 4: case 5:
            slogin_session->cur.errorFn = (void *)slogin_onCardModeError;
            break;
        case 6: case 8:
            slogin_session->cur.errorFn = (void *)slogin_onCloseModeError;
            break;
        case 7:
            slogin_session->cur.errorFn = (void *)slogin_reportKeptError;
            break;
        }
    }
    return slogin_installCardFunctions();
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_returnToIdle);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Returns the network-account session to mode 10 (idle) with no step, next-mode or error handler, and finishes the
 * phase (slogin_finishPhase).
 *
 * @return 0
 */
int slogin_returnToIdle(void) {
    struct sNetAcct *session = slogin_session;
    session->cur.mode = 10;
    session->cur.stepFn = 0;
    session->cur.nextModeFn = 0;
    session->cur.errorFn = 0;
    return slogin_finishPhase();
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_installCardFunctions);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

// (prototype from their definition at line 2049)

// (prototype from their definition at line 1996)

// (prototype from their definition at line 2114)

// (prototype from their definition at line 2025)

// (prototype from their definition at line 2169)

// (prototype from their definition at line 1982)

// (prototype from their definition at line 2009)

// (prototype from their definition at line 2127)

// (prototype from their definition at line 2095)

// (prototype from their definition at line 2073)

/**
 * Installs the card functions of the current network-account mode and resets its phase to 4.
 *
 * Start function (+0xF0): mode 0 slogin_startCreateSave, 1 slogin_startOpenSave, 2 slogin_startWriteName, 3 slogin_startWritePassword, 4 slogin_startReadName, 5
 * slogin_startReadPassword, 6 and 7 slogin_startCloseSave, 8 slogin_startDeleteSave. Poll (+0xF4) slogin_pollCardMode, phase-2 function (+0xF8)
 * slogin_defaultPhase2; completion and cleanup (+0xFC, +0x100) cleared. Also copies the phase word to the saved block.
 *
 * @return 0, or 13 for a mode of 9 or more
 */
int slogin_installCardFunctions(void) {
    int errorCode;
    unsigned i;
    i = errorCode = 0;
    slogin_session->cur.step.phase = 4;
    slogin_session->saved.step = slogin_session->cur.step;
    for (i = 0; i < 3; i++) ;
    switch (slogin_session->cur.mode) {
    case 0: slogin_session->cur.step.start = (void *)slogin_startCreateSave; break;
    case 1: slogin_session->cur.step.start = (void *)slogin_startOpenSave; break;
    case 2: slogin_session->cur.step.start = (void *)slogin_startWriteName; break;
    case 3: slogin_session->cur.step.start = (void *)slogin_startWritePassword; break;
    case 4: slogin_session->cur.step.start = (void *)slogin_startReadName; break;
    case 5: slogin_session->cur.step.start = (void *)slogin_startReadPassword; break;
    case 6:
    case 7: slogin_session->cur.step.start = (void *)slogin_startCloseSave; break;
    case 8: slogin_session->cur.step.start = (void *)slogin_startDeleteSave; break;
    default: errorCode = 13;
    }
    if (errorCode == 0) {
        if (slogin_session->cur.mode < 9) slogin_session->cur.step.poll = (void *)slogin_pollCardMode;
        else errorCode = 13;
        if (errorCode == 0) {
            if (slogin_session->cur.mode < 9) slogin_session->cur.step.finish = (void *)slogin_defaultPhase2;
            else errorCode = 13;
        }
    }
    slogin_session->cur.step.completion = 0;
    slogin_session->cur.step.cleanup = 0;
    return errorCode;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_finishPhase);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Finishes the current network-account mode's phase: phase 5, with the start, poll and phase-2 functions, the
 * completion and the cleanup cleared.
 *
 * @return 0
 */
int slogin_finishPhase(void) {
    unsigned int i;
    int *handlerSlot;
    struct sNetAcct *session = slogin_session;
    struct sNetAcct *sessionReload;
    session->cur.step.phase = 5;
    handlerSlot = (int *)&session->cur.step.start;
    for (i = 0; i < 3; i++) {
        *handlerSlot++ = 0;
    }
    sessionReload = slogin_session;
    sessionReload->cur.step.completion = 0;
    sessionReload->cur.step.cleanup = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_checkIconCrc);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* The output block a digest interface's finish slot hands back (the CRC one: crcIface_finish, +0x4 of
   crcIface_state). */
typedef struct { int size; unsigned *digest; } sDigestBlock;
/* The CRC interface's reset / update / finish slots (as sMcIfB, names ours) */
typedef struct { char pad[0xC]; int (*reset)(void); int (*update)(int,
        int); int (*finish)(sDigestBlock **); } sDigestIface;
/**
 * Checks the embedded save icon: its 10606 bytes must have the CRC-32 0x0836C71D.
 *
 * Runs the CRC interface from crcIface_get (reset, update over @p iconData, final) and compares the digest.
 *
 * @param iconData  the icon data (view.ico)
 * @return 0 when it matches, 21 when the CRC differs, 0x18 when the CRC interface fails
 */
int slogin_checkIconCrc(int iconData) {
    int err = 0;
    sDigestIface *crcIface = crcIface_get();
    int crcStatus;
    sDigestBlock *w;
    crcStatus = crcIface->reset();
    if (crcStatus == 0) {
        crcStatus = crcIface->update(iconData, 10606);
        if (crcStatus == 0) {
            crcStatus = crcIface->finish(&w);
            if (crcStatus == 0) {
                err = 21;
                if (*w->digest == 0x836C71D) err = 0;
            }
        }
    }
    if (crcStatus != 0) return 0x18;
    return err;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_copyStringBounded);
#ifdef SKIP_ASM
/**
 * Copies a C string into a buffer of @p n bytes, always NUL-terminating it (strncpy-like but bounded by @p n - 1).
 *
 * Does nothing when either pointer is 0, @p n is 0 or the two are the same.
 *
 * @param dst  destination
 * @param src  source
 * @param n  destination size
 * @return @p dst
 */
// From peak3project's fork (github.com/peak3project/ssx3).
char *slogin_copyStringBounded(char *dst, char *src, int n) {
    char *dstCursor;
    unsigned char *srcCursor = (unsigned char*)src;
    if (srcCursor && dst && n && srcCursor != (unsigned char*)dst) {
        dstCursor = dst;
        do {
            if (--n == 0) { *dstCursor = 0; break; }
        } while ((*dstCursor++ = *srcCursor++) != 0);
    }
    return dst;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/slogin", slogin_init);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Starts the network-account library: sets its started flag (slogin_setStarted), creates the session (slogin_createSession) and
 * opens the save-record manager (slogin_openSaveRecords).
 *
 * The shared-login manager (cSharedLoginMan::init) passes {its 17 memory-card callbacks, 0}.
 *
 * @param initParams  {callback table, heap}
 */
void slogin_init(struct sNetInit *initParams) {
    slogin_setStarted();
    slogin_createSession(initParams);
    slogin_openSaveRecords();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/slogin", slogin_shutdown);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Stops the network-account library: closes the save-record manager (slogin_closeSaveRecords), frees the session (slogin_freeSession)
 * and clears the started flag (slogin_clearStarted). The shared-login manager (cSharedLoginMan::shutdown) calls it.
 *
 * @return 0
 */
int slogin_shutdown(void) {
    slogin_closeSaveRecords();
    slogin_freeSession();
    return slogin_clearStarted();
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startCreateAccount);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

// (prototype from their definition at line 1882)

extern char* f7E90(char *, int, int) __asm__("slogin_copyStringBounded");
extern int f8258(int) __asm__("slogin_buildSaveDescription");
/**
 * Starts creating the network-account save (operation 0) with a user name and password.
 *
 * Copies the name (17 bytes) and password (17 bytes at +0x11) from @p accountBuf into the session, checks the icon data
 * (slogin_checkIconCrc), builds the save description (slogin_buildSaveDescription) and starts the operation (slogin_startOperation(0)). Likely bug:
 * it refuses (7) only when both arguments are 0, so a 0 @p accountBuf is copied from.
 *
 * @param iconData  the save icon data (view.ico, 10606 bytes)
 * @param accountBuf  the 34-byte account buffer: name, password at +0x11
 * @return 0 or an error code
 */
int slogin_startCreateAccount(int iconData, int accountBuf) {
    int err = 0;
    if (iconData == 0 && accountBuf == 0) {
        err = 7;
    } else {
        f7E90(slogin_session->name, accountBuf, 17);
        f7E90(slogin_session->pass, accountBuf + 17, 17);
    }
    if (err == 0) {
        err = slogin_checkIconCrc(iconData);
        if (err == 0) {
            err = f8258(iconData);
            if (err == 0) err = slogin_startOperation(0);
        }
    }
    return err;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startReadAccount);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Starts loading the network-account save (operation 2) into a 34-byte buffer: name at +0, password at +0x11.
 *
 * @param accountBuf  the output buffer (kept at +0xCC)
 * @return 0, 7 when @p accountBuf is 0, or 22 when busy
 */
int slogin_startReadAccount(struct sAcctOut *accountBuf) {
    int errorCode = 0;
    if (accountBuf == 0) {
        errorCode = 7;
    } else {
        slogin_session->out = accountBuf;
    }
    if (errorCode == 0) {
        errorCode = slogin_startOperation(2);
    }
    return errorCode;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startSaveAccount);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Starts saving a user name and password to the network-account save (operation 1).
 *
 * Copies the name and the password (at +0x11) from the buffer into the session first.
 *
 * @param name  the 34-byte account buffer
 * @return 0, 7 when @p name is 0, or 22 when busy
 */
int slogin_startSaveAccount(char *name) {
    int errorCode = 0;
    if (name == 0) {
        errorCode = 7;
    } else {
        slogin_copyStringBounded(slogin_session->name, name, 17);
        slogin_copyStringBounded(slogin_session->pass, name + 0x11, 17);
    }
    if (errorCode == 0) errorCode = slogin_startOperation(1);
    return errorCode;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/slogin", slogin_startDeleteAccount);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Starts deleting the network-account save (operation 3).
 *
 * @return 0, or 22 when busy
 */
int slogin_startDeleteAccount(void) { return slogin_startOperation(3); }
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Polls the running network-account operation.
 *
 * Unless idle, runs the operation poll (+0xD4, slogin_advanceOperation); when it finishes (status 2) or fails, the session goes
 * back to idle (slogin_endOperation). The shared-login manager (cSharedLoginMan_update) calls it every frame.
 *
 * @param out  receives 0 when idle, 1 while running, 2 when finished
 * @return 0 or an error code (7 when @p out is 0)
 */
int slogin_update(int *out) {
    int err = 0;
    int status;
    if (out == 0) {
        err = 7;
    } else {
        *out = 0;
        if (slogin_session->st != 4) {
            err = ((int (*)(int *))slogin_session->operationPoll)(out);
            if (err == 0) {
                status = *out;
                if (status == 2) {
                    slogin_endOperation();
                    *out = status;
                }
            } else {
                slogin_endOperation();
            }
        }
    }
    return err;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_mapSaveRecordError);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Maps a save-record manager error (card-layer errors are offset by 100) to a network-account error code.
 *
 * 0 to 0; 104 to 1; 103 to 2; 114 to 3; 108 to 4; 3, 7 and 110 to 5; 9 to 6; 1 to 19; 2 to 20; 4 to 7; 6 and 107 to 11;
 * anything else to 0x18.
 *
 * @param sysError  the manager's error
 * @return the account error
 */
int slogin_mapSaveRecordError(int sysError) {
    switch (sysError) {
    case 0: return 0;
    case 104: return 1;
    case 103: return 2;
    case 114: return 3;
    case 108: return 4;
    case 3:
    case 7:
    case 110: return 5;
    case 9: return 6;
    case 1: return 19;
    case 2: return 20;
    case 4: return 7;
    case 6:
    case 107: return 11;
    }
    return 0x18;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_getLastOperation);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Stores the last network-account operation started (+0x104) in *@p operationOut.
 *
 * @param operationOut  output
 * @return 0
 */
int slogin_getLastOperation(int *operationOut) { *operationOut = slogin_session->lastOperation; return 0; }
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_getSavedMode);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* slogin_session: the network account session (0x14C bytes, slogin_createSession). cur / saved are the current and the saved
   phase (mode + handler slots); handler slots hold untyped code addresses (callers cast them). */

/**
 * Stores the mode kept in the saved phase block (+0x10C) in *@p modeOut.
 *
 * @param modeOut  output
 * @return 0
 */
int slogin_getSavedMode(int *modeOut) { *modeOut = slogin_session->saved.mode; return 0; }
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_getAccountRecordSize);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int saveRec_getStoredSize(int, int);
/**
 * Stores the on-card size of a 34-byte account record (saveRec_getStoredSize) through @p sizeOut.
 *
 * @param sizeOut  output pointer (declared int)
 * @return 0
 */
int slogin_getAccountRecordSize(int sizeOut) { saveRec_getStoredSize(34, sizeOut); return 0; }
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_buildSaveDescription);
#ifdef SKIP_ASM
/* Constant data this function copies from (string literals and local array initialisers). */
typedef struct { iconFVECTOR v[3]; } sIconLight3;
typedef struct { iconFVECTOR v; } sIconLight1;
extern sIconLight3 D_00497320; /* light directions */
extern sIconLight3 D_00497350; /* light colours */
extern sIconLight1 D_00497380; /* ambient */
extern char str_EA_Login[];         /* "EA Login" */

/**
 * Builds the network-account save's description and hands it to the save-record manager (saveRec_setSaveDescription).
 *
 * Fills the icon.sys header: magic "PS2D", title "EA Login" converted to Shift-JIS (mcReq_asciiToSjis), line break at 16,
 * transparency 0x60, two blue background corners, light directions, colours and ambient from D_00497320 / D_00497350 /
 * D_00497380, and "view.ico" as the list, copy and delete icon. Then stores the icon data pointer and size 10606 and
 * the record size 34.
 *
 * @param port  the icon data (not a port; named after the field it fills)
 * @return 0, 7 when @p port is 0, or the error mapped by slogin_mapSaveRecordError
 */
int slogin_buildSaveDescription(void *port) {
    sMcSaveParam saveDesc;
    iconIVECTOR bgcolor[4];
    sIconLight3 lightdir;
    sIconLight3 lightcol;
    sIconLight1 ambient;
    int err = 0;

    memset(bgcolor, 0, sizeof(bgcolor));
    bgcolor[0][2] = 0x80;
    bgcolor[1][2] = 0x80;
    lightdir = D_00497320;
    lightcol = D_00497350;
    ambient = D_00497380;

    if (port == 0) err = 7;
    if (err == 0) {
        memset(&saveDesc.icon, 0, sizeof(saveDesc.icon));
        __builtin_memcpy(saveDesc.icon.Head, "PS2D", 5);
        mcReq_asciiToSjis(str_EA_Login, saveDesc.icon.TitleName);
        saveDesc.icon.OffsLF = 16;
        saveDesc.icon.TransRate = 0x60;
        __builtin_memcpy(saveDesc.icon.BgColor, bgcolor, sizeof(bgcolor));
        __builtin_memcpy(saveDesc.icon.LightDir, &lightdir, sizeof(lightdir));
        __builtin_memcpy(saveDesc.icon.LightColor, &lightcol, sizeof(lightcol));
        __builtin_memcpy(saveDesc.icon.Ambient, &ambient, sizeof(ambient));
        __builtin_memcpy(saveDesc.icon.FnameView, "view.ico", 9);
        __builtin_memcpy(saveDesc.icon.FnameCopy, "view.ico", 9);
        __builtin_memcpy(saveDesc.icon.FnameDel, "view.ico", 9);
        saveDesc.port = port;
        saveDesc.id = 10606;
        saveDesc.recordSize = 34;
        err = slogin_mapSaveRecordError(saveRec_setSaveDescription(&saveDesc));
    }
    return err;
}
#endif
