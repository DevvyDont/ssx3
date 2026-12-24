#ifndef EALIB_SPCH_H
#define EALIB_SPCH_H

// EA's library code around spch.

struct SPCHEVENT;
struct SPCHIDLIST;
struct SPCHKEY;
struct cSpeechSys;
struct sLayer;
struct sSelSet;
struct sShapeInfo;

#ifdef __cplusplus
extern "C" {
#endif
extern int SPCHI_bankSlots[];
extern int SPCHI_bufferSize;
extern int SPCHI_callbackBlock[4];
extern int SPCHI_channelModes[];
extern int SPCHI_clockOffset;
extern int SPCHI_dropPlayedRowsFlag;
extern int SPCHI_initMagic;
extern int SPCHI_inUpdateFlag;
extern int SPCHI_randomHistoryPos;
extern int SPCHI_requestState[128];
extern unsigned int SPCHI_randomState[6];
extern unsigned int SPCHI_weightScaleTable[];
extern void (*SPCH_postRequestHook)(int speechKey, int n, ...);     /* SPCH_postRequest */

int SPCH_addTable(unsigned char* shp);
int SPCH_GetBankLanguage(const char* name);
int SPCH_getBufferSize(int sampleRate, int bitsPerSample, unsigned int mode);
int SPCH_getTableListSize(int slotCount);
int SPCH_registerBank(void* data, unsigned int key);
int SPCH_startNextRequest(int channel);
int SPCH_StartSpeechCallback(int speechEvent);
int SPCHI_buildRequest(int idx);
int SPCHI_findFittingCombination(struct sLayer* phrase, struct sSelSet* selSet, int thr);
int SPCHI_findTableById(unsigned short tableId);
int SPCHI_findTableBySubId(unsigned short tableId, unsigned short subId);
int SPCHI_getBankSubId(struct SPCHKEY* speechKey, int* subIdOut);
int SPCHI_getBankUsage(struct SPCHKEY* speechKey, unsigned char** usageOut);
int SPCHI_getClock(void);
int SPCHI_getTagId(struct SPCHEVENT* header, unsigned int idx);
int SPCHI_hasPlayList(int x);
int SPCHI_isTableEntryInRange(int slot, unsigned int entryIndex);
int SPCHI_matchFlags(unsigned char flags, unsigned char ignoreMask, unsigned char* node);
int SPCHI_pickNextRequest(int idx);
int SPCHI_pickRequest(struct SPCHIDLIST* list, int channel);
int SPCHI_playList(int id);
int SPCHI_random(int range, int key);
int SPCHI_readRow(unsigned char* shp, int idx, struct sShapeInfo* info);
int SPCHI_sendPhraseLines(unsigned char* phrase, struct SPCHKEY* k, int firstEntry);
int* SPCH_getCallbackBlock(void);
unsigned int SPCHI_nextRandom(void);
unsigned short* SPCHI_findBankEntry(struct SPCHKEY* eventKey);
void SPCH_Init(struct cSpeechSys* self);
void SPCH_initTableList(int slotCount, int* slotMem);
int SPCH_makeKey(int bankId, int subId, int entryId);
void SPCH_postRequest(int speechKey, int n, ...);
void SPCH_removeTable(int slot);
void SPCH_setClockOffset(int timeOffset);
void SPCH_shutdown(void);
void SPCHI_clearBanks(void);
void SPCHI_clearRandomSubset(unsigned char* node);
void SPCHI_clearTableList(void);
void SPCHI_freeRequest(unsigned int reqIndex);
void SPCHI_getBankIds(void* data, int* bankIdOut, int* subIdOut);
void SPCHI_pruneChannelQueue(int idx);
void SPCHI_reportEventTags(struct SPCHKEY* ctx, unsigned char* data, int idx, int* tbl);
void SPCHI_resetChannelLines(void);
void SPCHI_resetPlayList(void);
void SPCHI_resetRequests(void);
void SPCHI_resetTableList(void);
void SPCHI_seedRandom(int seed);
#ifdef __cplusplus
}
#endif

#endif // EALIB_SPCH_H
