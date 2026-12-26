#ifndef EALIB_SPCH_H
#define EALIB_SPCH_H

// EA's speech library, what the game calls: requests, banks of events and tables of recorded pieces. Inside: spchi.h.

// What a request asks for (SPCH_makeKey): an event of a bank.
typedef struct SPCHKEY {
    unsigned short entryId;         // 0x0 SPCHEVENT::id; 0xFFFF: none
    unsigned char subId;            // 0x2 SPCHBANKHDR::subId
    unsigned char bankId;           // 0x3 SPCHBANKHDR::bankId
} SPCHKEY;

// A line for the game to play: a part of a table's sound.
typedef struct SPCHLINE {
    int table;                      // 0x00 what SPCH_addTable returned
    int start;                      // 0x04
    int len;                        // 0x08
    SPCHKEY key;                    // 0x0C
    int regKey;                     // 0x10 the bank's (SPCH_registerBank)
    int tableSubId;                 // 0x14
    int bankSubId;                  // 0x18
} SPCHLINE;

typedef struct SPCHCALLBACKS {
    int unk_00;
    int unk_04;
    int (*getClock)(void);          // 0x8
} SPCHCALLBACKS;

struct SPCHTABLE;
struct cSpeechSys;
union SPCHARGS;

#ifdef __cplusplus
extern "C" {
#endif
int SPCH_initDriver(int (*playCallback)(SPCHLINE* line), int seed, int bufferSize);
void SPCH_shutdown(void);
SPCHCALLBACKS* SPCH_getCallbackBlock(void);
void SPCH_setTagHooks(int (*askTag)(SPCHKEY*, int, int, int), void (*reportTag)(SPCHKEY*, int, int, int));
void SPCH_setRetryHook(int (*retry)(int, union SPCHARGS*));
void SPCH_setApproveHook(int (*approve)(SPCHKEY*));
void SPCH_setSeed(int seed);
void SPCH_setClockOffset(int timeOffset);
int SPCH_getBufferSize(int sampleRate, int bitsPerSample, unsigned int mode);

int SPCH_registerBank(void* data, unsigned int key);
int SPCH_unregisterBank(void* bankData, unsigned int bankKey);
int SPCH_getTableListSize(int slotCount);
void SPCH_initTableList(int slotCount, void* slotMem);
int SPCH_addTable(unsigned char* data);
void SPCH_removeTable(int slot);
struct SPCHTABLE* SPCH_getTable(int slot);

int SPCH_makeKey(int bankId, int subId, int entryId);
extern void (*SPCH_postRequestHook)(int speechKey, int n, ...); // SPCH_postRequest, from SPCH_initDriver on
void SPCH_postRequest(int speechKey, int n, ...);
int SPCH_updateChannel(int channel);
int SPCH_startNextRequest(int channel);
void SPCH_playLatestRequest(int channel);
int SPCH_getQueuedCount(int channel);
void SPCH_setChannelMode(int mode, int channel);
void SPCH_cancelAllRequests(void);

// The game's (src/sound).
int SPCH_GetBankLanguage(const char* name);
int SPCH_StartSpeechCallback(SPCHLINE* line);
void SPCH_Init(struct cSpeechSys* self);
#ifdef __cplusplus
}
#endif

#endif // EALIB_SPCH_H
