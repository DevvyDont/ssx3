#ifndef SHAREDLOGIN_SLOGIN_H
#define SHAREDLOGIN_SLOGIN_H

// The shared login: one account name and password on the memory card for all of EA's online games, in a save of its
// own (sharedlogin/saverec.h). slogin_start... begins an operation, and slogin_update carries it on, once a frame.
// The game's side is online/sharedloginman. (names ours, from use)

#include "layout.h"
#include "sharedlogin/mcreq.h"
#include "sharedlogin/savedescription.h"
#include "sharedlogin/saverec.h"

#ifndef __cplusplus
typedef struct sLoginAccount sLoginAccount;
typedef struct sLoginInit sLoginInit;
typedef struct sLoginPhase sLoginPhase;
typedef struct sLoginSession sLoginSession;
typedef struct sLoginStep sLoginStep;
typedef struct sLoginText sLoginText;
#endif

// What the functions return.
enum {
    kLOGIN_NOTFOUND = 1,
    kLOGIN_NOCARD = 2,
    kLOGIN_NOSPACE = 3,
    kLOGIN_EXISTS = 4,
    kLOGIN_BADSAVE = 5,
    kLOGIN_CHANGEDSAVE = 6,
    kLOGIN_BADARGUMENT = 7,
    kLOGIN_NOMEMORY = 11,
    kLOGIN_WRONGMODE = 12,
    kLOGIN_BADMODE = 13,
    kLOGIN_BADOPERATION = 15,
    kLOGIN_ENDEDPHASE = 16,
    kLOGIN_BADPHASE = 17,
    kLOGIN_BADSTATUS = 18,
    kLOGIN_OPEN = 19,
    kLOGIN_NOTOPEN = 20,
    kLOGIN_WRONGICON = 21,
    kLOGIN_BUSY = 22,
    kLOGIN_LOST = 23,                   // the save is idle, but the login waits for it
    kLOGIN_OTHER = 24
};

// sLoginSession::operation.
enum { kLOGINOP_CREATE, kLOGINOP_SAVE, kLOGINOP_LOAD, kLOGINOP_DELETE, kLOGINOP_NONE };

// sLoginPhase::mode: the parts of an operation.
enum {
    kLOGINMODE_CREATE,
    kLOGINMODE_OPEN,
    kLOGINMODE_WRITENAME,
    kLOGINMODE_WRITEPASSWORD,
    kLOGINMODE_READNAME,
    kLOGINMODE_READPASSWORD,
    kLOGINMODE_CLOSE,
    kLOGINMODE_CLOSEAFTERERROR,
    kLOGINMODE_DELETE,
    kLOGINMODE_FIRST,                   // the operation has begun and has no mode yet
    kLOGINMODE_IDLE
};

// sLoginStep::phase.
enum { kLOGINPHASE_START, kLOGINPHASE_POLL, kLOGINPHASE_FINISH, kLOGINPHASE_BEGIN = 4, kLOGINPHASE_ENDED };

typedef int (*LoginCallT)(void);
typedef int (*LoginPollT)(int* status);
typedef int (*LoginNextT)(int* status, int* error);

struct sLoginText {
    char text[17];
};

struct sLoginAccount {
    struct sLoginText name;
    struct sLoginText password;
};

CHECK_SIZE(sLoginAccount, 0x22);

struct sLoginInit {
    struct sMcCallbacks* card;
    void* heap;
};

struct sLoginStep {
    int phase;                          // 0x00 kLOGINPHASE_*
    LoginCallT start;                   // 0x04 one for each of the first three phases
    LoginPollT poll;                    // 0x08
    LoginCallT finish;                  // 0x0C
    LoginCallT completion;              // 0x10 once, when the card's work is done
    LoginCallT cleanup;                 // 0x14 once, when the poll has failed
};

CHECK_SIZE(sLoginStep, 0x18);

struct sLoginPhase {
    unsigned int mode;                  // 0x00 kLOGINMODE_*
    LoginPollT run;                     // 0x04
    LoginNextT next;                    // 0x08 when the mode is done
    LoginNextT fail;                    // 0x0C
    LoginNextT first;                   // 0x10 kLOGINMODE_FIRST's
    struct sLoginStep step;             // 0x14
};

struct sLoginSession {
    struct sMcCallbacks card;           // 0x000
    struct sSaveParams params;          // 0x044
    struct sLoginAccount account;       // 0x0A8 what is written
    struct sLoginAccount* readAccount;  // 0x0CC the caller's
    unsigned int operation;             // 0x0D0 kLOGINOP_*
    LoginPollT operationPoll;           // 0x0D4
    struct sLoginPhase cur;             // 0x0D8
    unsigned int lastOperation;         // 0x104 stays when operation is over
    int unk_108;
    struct sLoginPhase saved;           // 0x10C cur, or its step, from before the last change
    int units[2];                       // 0x138 the first unit only
    void* heap;                         // 0x140
    char* record;                       // 0x144 the name or the password on its way
    int pendingError;                   // 0x148 kept while the save is closed
};

CHECK_OFFSET(sLoginSession, cur, 0xD8);
CHECK_SIZE(sLoginSession, 0x14C);

#ifdef __cplusplus
extern "C" {
#endif
extern struct sLoginSession* slogin_session;
extern char slogin_startedFlag;

int slogin_init(struct sLoginInit* initParams);
int slogin_shutdown(void);
int slogin_startCreateAccount(void* iconData, struct sLoginAccount* account);
int slogin_startReadAccount(struct sLoginAccount* account);         // stays in use until the operation is over
int slogin_startSaveAccount(struct sLoginAccount* account);
int slogin_startDeleteAccount(void);
int slogin_update(int* status);                                     // kMCPOLL_*
int slogin_getLastOperation(int* operation);
int slogin_getSavedMode(int* mode);
int slogin_getAccountRecordSize(int* size);

// slogin.c's own.
int slogin_setStarted(void);
int slogin_clearStarted(void);
int slogin_createSession(struct sLoginInit* initParams);
int slogin_freeSession(void);
int slogin_openSaveRecords(void);
int slogin_closeSaveRecords(void);
int slogin_startOperation(int operation);
int slogin_beginOperation(unsigned int operation);
int slogin_advanceOperation(int* status);
int slogin_endOperation(void);
int slogin_enterCardMode(int mode, unsigned char save);
int slogin_installCardFunctions(void);
int slogin_returnToIdle(void);
int slogin_finishPhase(void);
int slogin_runModeStep(int* status);
int slogin_onCardModeError(int* status, int* error);
int slogin_onCloseModeError(int* status, int* error);
int slogin_enterNextCardMode(int* status, int* error);
int slogin_onCloseModeDone(int* status, int* error);
int slogin_reportKeptError(int* status, int* error);
int slogin_enterFirstMode(int* status, int* error);
int slogin_startCreateSave(void);
int slogin_startOpenSave(void);
int slogin_startDeleteSave(void);
int slogin_startWriteName(void);
int slogin_startWritePassword(void);
int slogin_startReadName(void);
int slogin_startReadPassword(void);
int slogin_startCloseSave(void);
int slogin_pollCardMode(int* status);
int slogin_defaultPhase2(void);
int slogin_onSaveCreated(void);
int slogin_onSaveOpened(void);
int slogin_onNameRead(void);
int slogin_onPasswordRead(void);
int slogin_onNameWritten(void);
int slogin_onPasswordWritten(void);
int slogin_freeNameBuffer(int unused);
int slogin_freePasswordBuffer(int unused);
int slogin_checkIconCrc(void* iconData);
int slogin_buildSaveDescription(void* iconData);
int slogin_mapSaveRecordError(int error);
char* slogin_copyStringBounded(char* dst, char* src, int size);

extern iconFVECTOR slogin_iconLightDir[3] __asm__("D_00497320");
extern iconFVECTOR slogin_iconLightColor[3] __asm__("D_00497350");
extern iconFVECTOR slogin_iconAmbient __asm__("D_00497380");
#ifdef __cplusplus
}
#endif

#endif // SHAREDLOGIN_SLOGIN_H
