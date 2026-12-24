#ifndef DIRTYSOCK_DIRTYDNAS_H
#define DIRTYSOCK_DIRTYDNAS_H

// EA's library code around dirtydnas.

struct sElfModule;
struct sMcEnt;
struct sMcKey;
struct sMcParams;
struct sRelocCtx;
struct sShdr;

#ifdef __cplusplus
extern "C" {
#endif
extern int (*mcReq_opHandlerTable[])(int, int*, int*);
extern int (*mcReq_stateHandlerTable[])(int, int, int);
extern void (*DirtyDnas_relInitEntry[])(int, int);

char* saveRec_offsetCrcError(char* errorCode);
int DirtyDnas_exit(void);
int DirtyDnas_loadModule(char* image, int imageSize);
int DirtyDnas_update(void);
int elfModule_findSymbol(struct sElfModule* elfModule, char* name);
int elfModule_getSymbolAddress(struct sElfModule* elfModule, int idx, char* dst);
int elfModule_hasElfMagic(int* elfImage);
int elfModule_open(struct sElfModule* elfModule, char* image, int x);
int mcReq_close(void);
int mcReq_countUnits(unsigned short mask);
int mcReq_filterDirEntry(char* name);
int mcReq_findHighestSlot(unsigned int mask);
int mcReq_findLowestSlot(unsigned int mask);
int mcReq_findNextSlot(unsigned short slotMask, int dir);
int mcReq_getError(void);
int mcReq_getSeekBase(void);
int mcReq_isOpen(void);
int mcReq_setSaveDescription(char* src);
int mcReq_startCreate(char* str, int unitCode, int searchDir);
int mcReq_startDelete(char* str, int unitCode, int searchDir);
int mcReq_startRead(int* src, int buffer, int byteCount);
int mcReq_startReleaseCleanup(int unitCode, int* out);
int mcReq_startSeek(int* src, int offset, int origin);
int mcReq_startWrite(int* src, void* buffer, int byteCount);
int saveRec_allocBuffer(char** out, int allocator, int size, int memType);
int saveRec_appendTableEntry(int key, int size, int* val);
int saveRec_beginOpen(int saveName, int unitCode, int searchDir, int operation);
int saveRec_close(void);
int saveRec_copySaveParams(struct sMcParams* dst);
int saveRec_countRecords(int saveParams, int key, int* out);
int saveRec_decrypt(int x, int y);
int saveRec_encrypt(int x, int y);
int saveRec_getBlockSize(int size, int memType);
int saveRec_getHeader(int userPtr, int checkTag);
int saveRec_getRecordSize(int saveParams, int recordKey, int recordIndex, int* out);
int saveRec_isOpen(void);
int saveRec_startClose(struct sMcParams* x);
int saveRec_startCreate(char* str, int unitCode, int searchDir);
int saveRec_startDelete(char* str, int unitCode, int searchDir);
int saveRec_startReopen(struct sMcParams* savedParams);
int saveRec_update(int* st, int* res);
struct sMcEnt* saveRec_findTableEntry(int key, int n);
struct sShdr* elfModule_findSection(struct sElfModule* elfModule, char* name);
unsigned int elfModule_getSectionBase(struct sElfModule* elfModule, unsigned int n);
void elfModule_applyRelSection(struct sElfModule* elfModule, char* targetName, char* relName, struct sRelocCtx* ctx);
void elfModule_relocate(struct sElfModule* elfModule, struct sRelocCtx* relocCtx);
void mcReq_asciiToSjis(char* src, unsigned short* dst);
void mcReq_getCrcInterface(char** out);
void mcReq_setError(int errorCode);
void saveRec_computeTableCrc(struct sMcKey* out);
void saveRec_getMemTypeAlignment(unsigned int memType, int* x, int* y);
void saveRec_restoreSentinel(char* dst);
void saveRec_setEntryCrc(int key, int n, int* val);
void saveRec_splitHeader(char* src, char* outWord0, char* outWord1, char* outWord2);
#ifdef __cplusplus
}
#endif

#endif // DIRTYSOCK_DIRTYDNAS_H
