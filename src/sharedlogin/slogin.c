#include "common.h"
#include "libc.h"
#include "sharedlogin/crciface.h"
#include "sharedlogin/mcreq.h"
#include "sharedlogin/savedescription.h"
#include "sharedlogin/saverec.h"
#include "sharedlogin/slogin.h"
#include "sharedlogin/tibextmem.h"
#include "sharedlogin/xoriface.h"

// The shared login's operations (sharedlogin/slogin.h). An operation goes through modes: the save is opened or created,
// the name and the password are written or read, the save is closed. Most of these functions were matched in
// peak3project's fork (github.com/peak3project/ssx3).

#define SAVE_NAME "slogin"
#define NUM_RECORDS 2
#define RECORD_NAME 'ACCT'
#define RECORD_PASSWORD 'PASS'

// EA's icon. All the games have to bring the same.
#define ICON_SIZE 10606
#define ICON_CRC 0x0836C71D

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_setStarted);
#ifdef SKIP_ASM
int slogin_setStarted(void) {
    slogin_startedFlag = 1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_clearStarted);
#ifdef SKIP_ASM
int slogin_clearStarted(void) {
    slogin_startedFlag = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_createSession);
#ifdef SKIP_ASM
int slogin_createSession(sLoginInit* initParams) {
    sLoginSession* session;
    sLoginSession* created;

    slogin_session = TibExtMemAlloc(initParams->heap, sizeof(sLoginSession), TIBMEM_ALIGN4);
    memset(slogin_session, 0, sizeof(sLoginSession));
    session = slogin_session;
    session->heap = initParams->heap;
    session->card = *initParams->card;
    created = slogin_session;
    created->operation = kLOGINOP_NONE;
    created->lastOperation = kLOGINOP_NONE;
    created->pendingError = 0;
    created->units[0] = 0;
    created->cur.mode = kLOGINMODE_IDLE;
    created->cur.step.phase = kLOGINPHASE_ENDED;
    created->units[1] = -1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_freeSession);
#ifdef SKIP_ASM
int slogin_freeSession(void) {
    TibExtMemFree(slogin_session->heap, slogin_session, sizeof(sLoginSession), TIBMEM_ALIGN4);
    slogin_session = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_openSaveRecords);
#ifdef SKIP_ASM
int slogin_openSaveRecords(void) {
    char cipherKey[] = "Copyright Electronic Arts";
    sSaveRecOpen openParams;
    sLoginSession* session = slogin_session;

    openParams.maxRecords = NUM_RECORDS;
    openParams.units = session->units;
    openParams.callbacks = &session->card;
    openParams.cipherKeyLen = sizeof(cipherKey);
    openParams.cipherKey = cipherKey;
    openParams.cipher = xorIface_get();
    openParams.heap = slogin_session->heap;
    return slogin_mapSaveRecordError(saveRec_open(&openParams));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_closeSaveRecords);
#ifdef SKIP_ASM
int slogin_closeSaveRecords(void) {
    return slogin_mapSaveRecordError(saveRec_close());
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startOperation);
#ifdef SKIP_ASM
int slogin_startOperation(int operation) {
    int error = 0;

    if (slogin_session->operation == kLOGINOP_NONE) {
        slogin_beginOperation(operation);
    } else {
        error = kLOGIN_BUSY;
    }
    return error;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_advanceOperation);
#ifdef SKIP_ASM
int slogin_advanceOperation(int* status) {
    int error = 0;
    sLoginSession* session;

    *status = 0;
    if (status == 0) error = kLOGIN_BADARGUMENT;        // retail bug: after its use
    session = slogin_session;
    if (session->operation >= kLOGINOP_NONE) error = kLOGIN_BADOPERATION;
    if (error == 0) {
        if (slogin_session->cur.mode < kLOGINMODE_FIRST) {
            error = session->cur.run(status);
        } else {
            slogin_session->cur.first(status, &error);
        }
    }
    return error;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_runModeStep);
#ifdef SKIP_ASM
// One step a frame: a mode starts its card work, polls it, and hands over to the next mode or to the error's.
int slogin_runModeStep(int* status) {
    int startFailStatus;
    int pollStatus;
    int pollFailStatus;
    int result;

    result = 0;
    *status = 0;
    if (status == 0) result = kLOGIN_BADARGUMENT;
    if (slogin_session->cur.mode >= kLOGINMODE_FIRST) {
        if (slogin_session->cur.mode == kLOGINMODE_IDLE) {
            result = kLOGIN_WRONGMODE;
        } else {
            result = kLOGIN_BADMODE;
        }
    }
    if (result == 0) {
        switch (slogin_session->cur.step.phase) {
        case kLOGINPHASE_BEGIN:
            slogin_session->saved.step = slogin_session->cur.step;
            slogin_session->cur.step.phase = kLOGINPHASE_START;
            *status = kMCPOLL_RUNNING;
            break;
        case kLOGINPHASE_START:
            result = slogin_session->cur.step.start();
            if (result == 0) {
                slogin_session->saved.step = slogin_session->cur.step;
                slogin_session->cur.step.phase = kLOGINPHASE_POLL;
                *status = kMCPOLL_RUNNING;
            } else {
                slogin_session->saved.step = slogin_session->cur.step;
                slogin_session->cur.step.phase = kLOGINPHASE_FINISH;
                slogin_session->cur.run(&startFailStatus);
                slogin_finishPhase();
            }
            break;
        case kLOGINPHASE_POLL:
            result = slogin_session->cur.step.poll(&pollStatus);
            if (result == 0) {
                *status = kMCPOLL_RUNNING;
                if (pollStatus == kMCPOLL_DONE) {
                    *status = kMCPOLL_DONE;
                    slogin_finishPhase();
                }
            } else {
                slogin_session->saved.step = slogin_session->cur.step;
                slogin_session->cur.step.phase = kLOGINPHASE_FINISH;
                slogin_session->cur.run(&pollFailStatus);
                slogin_finishPhase();
            }
            break;
        case kLOGINPHASE_FINISH:
            result = slogin_session->cur.step.finish();
            break;
        case kLOGINPHASE_ENDED:
            result = kLOGIN_ENDEDPHASE;
            break;
        default:
            result = kLOGIN_BADPHASE;
            break;
        }
    }
    if (result == 0) {
        if (*status == kMCPOLL_DONE) slogin_session->cur.next(status, &result);
    } else {
        slogin_session->cur.fail(status, &result);
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onCardModeError);
#ifdef SKIP_ASM
// Closes the save first and reports the error then.
int slogin_onCardModeError(int* status, int* error) {
    *status = kMCPOLL_RUNNING;
    slogin_session->pendingError = *error;
    *error = 0;
    return slogin_enterCardMode(kLOGINMODE_CLOSEAFTERERROR, 0);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onCloseModeError);
#ifdef SKIP_ASM
int slogin_onCloseModeError(int* status, int* error) {
    return slogin_returnToIdle();
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_enterNextCardMode);
#ifdef SKIP_ASM
int slogin_enterNextCardMode(int* status, int* error) {
    int mode;
    int result = kLOGIN_WRONGMODE;

    *status = kMCPOLL_RUNNING;
    switch (slogin_session->cur.mode) {
    case kLOGINMODE_CREATE:
        mode = kLOGINMODE_OPEN;
        break;
    case kLOGINMODE_OPEN: {
        unsigned int operation = slogin_session->operation;
        if (operation >= kLOGINOP_LOAD) {
            if (operation != kLOGINOP_LOAD) goto fail;
            mode = kLOGINMODE_READNAME;
        } else {
            mode = kLOGINMODE_WRITENAME;
        }
        break;
    }
    case kLOGINMODE_WRITENAME:
        mode = kLOGINMODE_WRITEPASSWORD;
        break;
    case kLOGINMODE_READNAME:
        mode = kLOGINMODE_READPASSWORD;
        break;
    case kLOGINMODE_WRITEPASSWORD:
    case kLOGINMODE_READPASSWORD:
        mode = kLOGINMODE_CLOSE;
        break;
    default:
        goto fail;
    }
    return slogin_enterCardMode(mode, 1);
fail:
    *error = result;
    *status = 0;
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onCloseModeDone);
#ifdef SKIP_ASM
int slogin_onCloseModeDone(int* status, int* error) {
    int result = slogin_returnToIdle();

    *status = kMCPOLL_DONE;
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_reportKeptError);
#ifdef SKIP_ASM
int slogin_reportKeptError(int* status, int* error) {
    *error = slogin_session->pendingError;
    slogin_session->pendingError = 0;
    return slogin_returnToIdle();
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_enterFirstMode);
#ifdef SKIP_ASM
int slogin_enterFirstMode(int* status, int* error) {
    int result;

    if (slogin_session->cur.mode == kLOGINMODE_FIRST) {
        *status = kMCPOLL_RUNNING;
        switch (slogin_session->operation) {
        case kLOGINOP_CREATE:
            result = slogin_enterCardMode(kLOGINMODE_CREATE, 1);
            break;
        case kLOGINOP_SAVE:
        case kLOGINOP_LOAD:
            result = slogin_enterCardMode(kLOGINMODE_OPEN, 1);
            break;
        case kLOGINOP_DELETE:
            result = slogin_enterCardMode(kLOGINMODE_DELETE, 1);
            break;
        default:
            result = kLOGIN_WRONGMODE;
            *error = result;
            *status = 0;
            break;
        }
    } else {
        result = kLOGIN_WRONGMODE;
        *error = result;
        *status = 0;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startCreateSave);
#ifdef SKIP_ASM
int slogin_startCreateSave(void) {
    sLoginSession* session = slogin_session;

    session->cur.step.completion = slogin_onSaveCreated;
    session->cur.step.cleanup = 0;
    return slogin_mapSaveRecordError(saveRec_startCreate(SAVE_NAME, MC_ANYUNIT, 0));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startOpenSave);
#ifdef SKIP_ASM
int slogin_startOpenSave(void) {
    sLoginSession* session = slogin_session;

    session->cur.step.completion = slogin_onSaveOpened;
    session->cur.step.cleanup = 0;
    return slogin_mapSaveRecordError(saveRec_startOpen(SAVE_NAME, MC_ANYUNIT, 0));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startDeleteSave);
#ifdef SKIP_ASM
int slogin_startDeleteSave(void) {
    sLoginSession* session = slogin_session;

    session->cur.step.completion = 0;
    session->cur.step.cleanup = 0;
    return slogin_mapSaveRecordError(saveRec_startDelete(SAVE_NAME, MC_ANYUNIT, 0));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startWriteName);
#ifdef SKIP_ASM
int slogin_startWriteName(void) {
    int result;
    sLoginSession* session = slogin_session;

    session->cur.step.completion = slogin_onNameWritten;
    session->cur.step.cleanup = (LoginCallT)slogin_freeNameBuffer;
    result = slogin_mapSaveRecordError(
        saveRec_allocBuffer(&session->record, session->heap, sizeof(sLoginText), kSAVEMEM_USER));
    if (result == 0) {
        sLoginSession* session = slogin_session;
        sLoginText* record = (sLoginText*)session->record;
        *record = session->account.name;
        result = slogin_mapSaveRecordError(saveRec_startWriteRecord(&slogin_session->params, RECORD_NAME, 0,
                                                                    slogin_session->record, sizeof(sLoginText)));
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startWritePassword);
#ifdef SKIP_ASM
int slogin_startWritePassword(void) {
    int result;
    sLoginSession* session = slogin_session;

    session->cur.step.completion = slogin_onPasswordWritten;
    session->cur.step.cleanup = (LoginCallT)slogin_freePasswordBuffer;
    result = slogin_mapSaveRecordError(
        saveRec_allocBuffer(&session->record, session->heap, sizeof(sLoginText), kSAVEMEM_USER));
    if (result == 0) {
        sLoginSession* session = slogin_session;
        sLoginText* record = (sLoginText*)session->record;
        *record = session->account.password;
        result = slogin_mapSaveRecordError(saveRec_startWriteRecord(&slogin_session->params, RECORD_PASSWORD, 0,
                                                                    slogin_session->record, sizeof(sLoginText)));
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startReadName);
#ifdef SKIP_ASM
int slogin_startReadName(void) {
    int result;
    sLoginSession* session = slogin_session;

    session->cur.step.completion = slogin_onNameRead;
    session->cur.step.cleanup = (LoginCallT)slogin_freeNameBuffer;
    result = slogin_mapSaveRecordError(
        saveRec_allocBuffer(&session->record, session->heap, sizeof(sLoginText), kSAVEMEM_USER));
    if (result == 0) {
        sLoginSession* session = slogin_session;
        result = slogin_mapSaveRecordError(saveRec_startReadRecord(&session->params, RECORD_NAME, 0,
                                                                   session->record, sizeof(sLoginText)));
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startReadPassword);
#ifdef SKIP_ASM
int slogin_startReadPassword(void) {
    int result;
    sLoginSession* session = slogin_session;

    session->cur.step.completion = slogin_onPasswordRead;
    session->cur.step.cleanup = (LoginCallT)slogin_freePasswordBuffer;
    result = slogin_mapSaveRecordError(
        saveRec_allocBuffer(&session->record, session->heap, sizeof(sLoginText), kSAVEMEM_USER));
    if (result == 0) {
        sLoginSession* session = slogin_session;
        result = slogin_mapSaveRecordError(saveRec_startReadRecord(&session->params, RECORD_PASSWORD, 0,
                                                                   session->record, sizeof(sLoginText)));
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startCloseSave);
#ifdef SKIP_ASM
int slogin_startCloseSave(void) {
    sLoginSession* session = slogin_session;

    session->cur.step.completion = 0;
    session->cur.step.cleanup = 0;
    return slogin_mapSaveRecordError(saveRec_startClose(&session->params));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_pollCardMode);
#ifdef SKIP_ASM
int slogin_pollCardMode(int* status) {
    int save[2];                        // the status and the value
    int error;
    unsigned int saveStatus;

    save[0] = 0;
    error = status ? 0 : kLOGIN_BADARGUMENT;
    if (error == 0) error = slogin_mapSaveRecordError(saveRec_update(&save[0], &save[1]));
    if (error == 0) {
        saveStatus = save[0];
        *status = 0;
        switch (saveStatus) {
        case kMCPOLL_IDLE:
            error = kLOGIN_LOST;
            break;
        case kMCPOLL_DONE:
            if (slogin_session->cur.step.completion) {
                error = slogin_session->cur.step.completion();
                slogin_session->cur.step.completion = 0;
            }
            if (error != 0) break;
        case kMCPOLL_RUNNING:
            *status = saveStatus;
            break;
        default:
            error = kLOGIN_BADSTATUS;
            break;
        }
    } else {
        // Retail bug: the cleanup's result takes the error's place, so a failed write or read counts as going on.
        if (slogin_session->cur.step.cleanup) {
            error = slogin_session->cur.step.cleanup();
            slogin_session->cur.step.cleanup = 0;
        }
    }
    return error;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_defaultPhase2);
#ifdef SKIP_ASM
int slogin_defaultPhase2(void) {
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onSaveCreated);
#ifdef SKIP_ASM
int slogin_onSaveCreated(void) {
    return slogin_mapSaveRecordError(saveRec_copySaveParams(&slogin_session->params));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onSaveOpened);
#ifdef SKIP_ASM
int slogin_onSaveOpened(void) {
    return slogin_onSaveCreated();
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onNameRead);
#ifdef SKIP_ASM
int slogin_onNameRead(void) {
    slogin_session->readAccount->name = *(sLoginText*)slogin_session->record;
    return slogin_freeNameBuffer(0);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onPasswordRead);
#ifdef SKIP_ASM
int slogin_onPasswordRead(void) {
    slogin_session->readAccount->password = *(sLoginText*)slogin_session->record;
    return slogin_freePasswordBuffer(0);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onNameWritten);
#ifdef SKIP_ASM
int slogin_onNameWritten(void) {
    return slogin_freeNameBuffer(0);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_onPasswordWritten);
#ifdef SKIP_ASM
int slogin_onPasswordWritten(void) {
    return slogin_freePasswordBuffer(0);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_freeNameBuffer);
#ifdef SKIP_ASM
int slogin_freeNameBuffer(int unused) {
    return slogin_mapSaveRecordError(
        saveRec_freeBuffer(slogin_session->record, slogin_session->heap, sizeof(sLoginText), kSAVEMEM_USER));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_freePasswordBuffer);
#ifdef SKIP_ASM
int slogin_freePasswordBuffer(int unused) {
    return slogin_mapSaveRecordError(
        saveRec_freeBuffer(slogin_session->record, slogin_session->heap, sizeof(sLoginText), kSAVEMEM_USER));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/slogin", slogin_beginOperation);
#ifdef SKIP_ASM
int slogin_beginOperation(unsigned int operation) {
    int error = 0;
    unsigned int i;

    slogin_session->operation = operation;
    slogin_session->lastOperation = operation;
    if (operation < kLOGINOP_NONE) {
        slogin_session->operationPoll = slogin_advanceOperation;
    } else {
        error = kLOGIN_BADOPERATION;
    }
    slogin_session->cur.mode = kLOGINMODE_FIRST;
    slogin_session->cur.step.phase = kLOGINPHASE_BEGIN;
    slogin_session->cur.first = slogin_enterFirstMode;
    slogin_session->cur.next = 0;
    slogin_session->cur.fail = 0;
    slogin_session->cur.run = 0;
    for (i = 0; i < 3; i++)
        ;                               // retail has this empty loop
    slogin_session->cur.step.start = 0;
    slogin_session->cur.step.poll = 0;
    slogin_session->cur.step.finish = 0;
    slogin_session->cur.step.completion = 0;
    slogin_session->cur.step.cleanup = 0;
    return error;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_endOperation);
#ifdef SKIP_ASM
int slogin_endOperation(void) {
    sLoginSession* session = slogin_session;

    session->operation = kLOGINOP_NONE;
    session->operationPoll = 0;
    session->cur.first = 0;
    return slogin_returnToIdle();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/slogin", slogin_enterCardMode);
#ifdef SKIP_ASM
// save: keep the mode in saved too, for slogin_getSavedMode; the close after an error doesn't.
int slogin_enterCardMode(int mode, unsigned char save) {
    int error = 0;

    slogin_session->cur.mode = mode;
    if (save) slogin_session->saved = slogin_session->cur;
    if (slogin_session->cur.mode < kLOGINMODE_FIRST) {
        slogin_session->cur.run = slogin_runModeStep;
    } else {
        error = kLOGIN_BADMODE;
    }
    if (error == 0) {
        switch (slogin_session->cur.mode) {
        case kLOGINMODE_CREATE:
        case kLOGINMODE_OPEN:
        case kLOGINMODE_WRITENAME:
        case kLOGINMODE_WRITEPASSWORD:
        case kLOGINMODE_READNAME:
        case kLOGINMODE_READPASSWORD:
            slogin_session->cur.next = slogin_enterNextCardMode;
            break;
        case kLOGINMODE_CLOSE:
        case kLOGINMODE_DELETE:
            slogin_session->cur.next = slogin_onCloseModeDone;
            break;
        case kLOGINMODE_CLOSEAFTERERROR:
            slogin_session->cur.next = slogin_reportKeptError;
            break;
        default:
            error = kLOGIN_BADMODE;
            break;
        }
    }
    if (error == 0) {
        switch (slogin_session->cur.mode) {
        case kLOGINMODE_CREATE:
        case kLOGINMODE_OPEN:
        case kLOGINMODE_WRITENAME:
        case kLOGINMODE_WRITEPASSWORD:
        case kLOGINMODE_READNAME:
        case kLOGINMODE_READPASSWORD:
            slogin_session->cur.fail = slogin_onCardModeError;
            break;
        case kLOGINMODE_CLOSE:
        case kLOGINMODE_DELETE:
            slogin_session->cur.fail = slogin_onCloseModeError;
            break;
        case kLOGINMODE_CLOSEAFTERERROR:
            slogin_session->cur.fail = slogin_reportKeptError;
            break;
        }
    }
    return slogin_installCardFunctions();
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_returnToIdle);
#ifdef SKIP_ASM
int slogin_returnToIdle(void) {
    sLoginSession* session = slogin_session;

    session->cur.mode = kLOGINMODE_IDLE;
    session->cur.run = 0;
    session->cur.next = 0;
    session->cur.fail = 0;
    return slogin_finishPhase();
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_installCardFunctions);
#ifdef SKIP_ASM
int slogin_installCardFunctions(void) {
    int error;
    unsigned int i;

    i = error = 0;
    slogin_session->cur.step.phase = kLOGINPHASE_BEGIN;
    slogin_session->saved.step = slogin_session->cur.step;
    for (i = 0; i < 3; i++)
        ;                               // retail has this empty loop
    switch (slogin_session->cur.mode) {
    case kLOGINMODE_CREATE:
        slogin_session->cur.step.start = slogin_startCreateSave;
        break;
    case kLOGINMODE_OPEN:
        slogin_session->cur.step.start = slogin_startOpenSave;
        break;
    case kLOGINMODE_WRITENAME:
        slogin_session->cur.step.start = slogin_startWriteName;
        break;
    case kLOGINMODE_WRITEPASSWORD:
        slogin_session->cur.step.start = slogin_startWritePassword;
        break;
    case kLOGINMODE_READNAME:
        slogin_session->cur.step.start = slogin_startReadName;
        break;
    case kLOGINMODE_READPASSWORD:
        slogin_session->cur.step.start = slogin_startReadPassword;
        break;
    case kLOGINMODE_CLOSE:
    case kLOGINMODE_CLOSEAFTERERROR:
        slogin_session->cur.step.start = slogin_startCloseSave;
        break;
    case kLOGINMODE_DELETE:
        slogin_session->cur.step.start = slogin_startDeleteSave;
        break;
    default:
        error = kLOGIN_BADMODE;
    }
    if (error == 0) {
        if (slogin_session->cur.mode < kLOGINMODE_FIRST) {
            slogin_session->cur.step.poll = slogin_pollCardMode;
        } else {
            error = kLOGIN_BADMODE;
        }
        if (error == 0) {
            if (slogin_session->cur.mode < kLOGINMODE_FIRST) {
                slogin_session->cur.step.finish = slogin_defaultPhase2;
            } else {
                error = kLOGIN_BADMODE;
            }
        }
    }
    slogin_session->cur.step.completion = 0;
    slogin_session->cur.step.cleanup = 0;
    return error;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_finishPhase);
#ifdef SKIP_ASM
int slogin_finishPhase(void) {
    unsigned int i;
    LoginCallT* call;
    sLoginSession* session = slogin_session;
    sLoginSession* ended;

    session->cur.step.phase = kLOGINPHASE_ENDED;
    call = &session->cur.step.start;
    for (i = 0; i < 3; i++) {
        *call++ = 0;
    }
    ended = slogin_session;
    ended->cur.step.completion = 0;
    ended->cur.step.cleanup = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_checkIconCrc);
#ifdef SKIP_ASM
int slogin_checkIconCrc(void* iconData) {
    int error = 0;
    sDigestIface* crcIface = crcIface_get();
    int crcResult;
    sDigestBlock* digest;

    crcResult = crcIface->reset();
    if (crcResult == 0) {
        crcResult = crcIface->update(iconData, ICON_SIZE);
        if (crcResult == 0) {
            crcResult = crcIface->finish(&digest);
            if (crcResult == 0) {
                error = kLOGIN_WRONGICON;
                if (*(unsigned int*)digest->digest == ICON_CRC) error = 0;
            }
        }
    }
    if (crcResult != 0) return kLOGIN_OTHER;
    return error;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_copyStringBounded);
#ifdef SKIP_ASM
// size counts the 0, which the copy always gets.
char* slogin_copyStringBounded(char* dst, char* src, int size) {
    char* out;
    unsigned char* in = (unsigned char*)src;

    if (in && dst && size && in != (unsigned char*)dst) {
        out = dst;
        do {
            if (--size == 0) {
                *out = 0;
                break;
            }
        } while ((*out++ = *in++) != 0);
    }
    return dst;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/slogin", slogin_init);
#ifdef SKIP_ASM
int slogin_init(sLoginInit* initParams) {
    slogin_setStarted();
    slogin_createSession(initParams);
    return slogin_openSaveRecords();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/slogin", slogin_shutdown);
#ifdef SKIP_ASM
int slogin_shutdown(void) {
    slogin_closeSaveRecords();
    slogin_freeSession();
    return slogin_clearStarted();
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startCreateAccount);
#ifdef SKIP_ASM
int slogin_startCreateAccount(void* iconData, sLoginAccount* account) {
    int error = 0;

    if (iconData == 0 && account == 0) {        // retail bug: && for ||
        error = kLOGIN_BADARGUMENT;
    } else {
        slogin_copyStringBounded(slogin_session->account.name.text, account->name.text, sizeof(sLoginText));
        slogin_copyStringBounded(slogin_session->account.password.text, account->password.text, sizeof(sLoginText));
    }
    if (error == 0) {
        error = slogin_checkIconCrc(iconData);
        if (error == 0) {
            error = slogin_buildSaveDescription(iconData);
            if (error == 0) error = slogin_startOperation(kLOGINOP_CREATE);
        }
    }
    return error;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startReadAccount);
#ifdef SKIP_ASM
int slogin_startReadAccount(sLoginAccount* account) {
    int error = 0;

    if (account == 0) {
        error = kLOGIN_BADARGUMENT;
    } else {
        slogin_session->readAccount = account;
    }
    if (error == 0) error = slogin_startOperation(kLOGINOP_LOAD);
    return error;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_startSaveAccount);
#ifdef SKIP_ASM
int slogin_startSaveAccount(sLoginAccount* account) {
    int error = 0;

    if (account == 0) {
        error = kLOGIN_BADARGUMENT;
    } else {
        slogin_copyStringBounded(slogin_session->account.name.text, account->name.text, sizeof(sLoginText));
        slogin_copyStringBounded(slogin_session->account.password.text, account->password.text, sizeof(sLoginText));
    }
    if (error == 0) error = slogin_startOperation(kLOGINOP_SAVE);
    return error;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/slogin", slogin_startDeleteAccount);
#ifdef SKIP_ASM
int slogin_startDeleteAccount(void) {
    return slogin_startOperation(kLOGINOP_DELETE);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_update);
#ifdef SKIP_ASM
int slogin_update(int* status) {
    int error = 0;
    int pollStatus;

    if (status == 0) {
        error = kLOGIN_BADARGUMENT;
    } else {
        *status = 0;
        if (slogin_session->operation != kLOGINOP_NONE) {
            error = slogin_session->operationPoll(status);
            if (error == 0) {
                pollStatus = *status;
                if (pollStatus == kMCPOLL_DONE) {
                    slogin_endOperation();
                    *status = pollStatus;
                }
            } else {
                slogin_endOperation();
            }
        }
    }
    return error;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_mapSaveRecordError);
#ifdef SKIP_ASM
int slogin_mapSaveRecordError(int error) {
    switch (error) {
    case 0:
        return 0;
    case kSAVEREC_CARDERROR + kMCERR_NOTFOUND:
        return kLOGIN_NOTFOUND;
    case kSAVEREC_CARDERROR + kMCERR_NOCARD:
        return kLOGIN_NOCARD;
    case kSAVEREC_CARDERROR + kMCERR_NOSPACE:
        return kLOGIN_NOSPACE;
    case kSAVEREC_CARDERROR + kMCERR_EXISTS:
        return kLOGIN_EXISTS;
    case 3:                             // saverec has no such error
    case kSAVEREC_NORECORD:
    case kSAVEREC_WRONGSIZE:
        return kLOGIN_BADSAVE;
    case kSAVEREC_BADTABLE:
        return kLOGIN_CHANGEDSAVE;
    case kSAVEREC_OPEN:
        return kLOGIN_OPEN;
    case kSAVEREC_NOTOPEN:
        return kLOGIN_NOTOPEN;
    case kSAVEREC_BADARGUMENT:
        return kLOGIN_BADARGUMENT;
    case kSAVEREC_NOMEMORY:
    case kSAVEREC_CARDERROR + kMCERR_NOMEMORY:
        return kLOGIN_NOMEMORY;
    }
    return kLOGIN_OTHER;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_getLastOperation);
#ifdef SKIP_ASM
int slogin_getLastOperation(int* operation) {
    *operation = slogin_session->lastOperation;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_getSavedMode);
#ifdef SKIP_ASM
int slogin_getSavedMode(int* mode) {
    *mode = slogin_session->saved.mode;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_getAccountRecordSize);
#ifdef SKIP_ASM
int slogin_getAccountRecordSize(int* size) {
    saveRec_getStoredSize(sizeof(sLoginAccount), size);
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/slogin", slogin_buildSaveDescription);
#ifdef SKIP_ASM
// How the console's browser shows the save: its title, on dark blue, and EA's icon.
int slogin_buildSaveDescription(void* iconData) {
    sMcSaveParam saveDesc;
    iconIVECTOR bgColor[4];
    iconFVECTOR lightDir[3];
    iconFVECTOR lightColor[3];
    iconFVECTOR ambient;
    int error = 0;

    memset(bgColor, 0, sizeof(bgColor));
    bgColor[0][2] = 0x80;
    bgColor[1][2] = 0x80;
    memcpy(lightDir, slogin_iconLightDir, sizeof(lightDir));
    memcpy(lightColor, slogin_iconLightColor, sizeof(lightColor));
    memcpy(ambient, slogin_iconAmbient, sizeof(ambient));
    if (iconData == 0) error = kLOGIN_BADARGUMENT;
    if (error == 0) {
        memset(&saveDesc.icon, 0, sizeof(saveDesc.icon));
        memcpy(saveDesc.icon.Head, "PS2D", sizeof("PS2D"));
        mcReq_asciiToSjis("EA Login", saveDesc.icon.TitleName);
        saveDesc.icon.OffsLF = 16;
        saveDesc.icon.TransRate = 0x60;
        memcpy(saveDesc.icon.BgColor, bgColor, sizeof(bgColor));
        memcpy(saveDesc.icon.LightDir, lightDir, sizeof(lightDir));
        memcpy(saveDesc.icon.LightColor, lightColor, sizeof(lightColor));
        memcpy(saveDesc.icon.Ambient, ambient, sizeof(ambient));
        memcpy(saveDesc.icon.FnameView, "view.ico", sizeof("view.ico"));
        memcpy(saveDesc.icon.FnameCopy, "view.ico", sizeof("view.ico"));
        memcpy(saveDesc.icon.FnameDel, "view.ico", sizeof("view.ico"));
        saveDesc.iconData = iconData;
        saveDesc.iconSize = ICON_SIZE;
        saveDesc.recordSize = sizeof(sLoginAccount);
        error = slogin_mapSaveRecordError(saveRec_setSaveDescription(&saveDesc));
    }
    return error;
}
#endif
