#ifndef SHAREDLOGIN_SAVEREC_H
#define SHAREDLOGIN_SAVEREC_H

// A save of records on the memory card, over mcreq: each record has a key, a checksum and a header, and is encrypted.
// One save is open at a time. saveRec_start... begins an operation and saveRec_update carries it on. (names ours,
// from use)

#include "layout.h"
#include "sharedlogin/mcreq.h"
#include "sharedlogin/xoriface.h"

#ifndef __cplusplus
typedef struct sSaveParams sSaveParams;
typedef struct sSaveRecEntry sSaveRecEntry;
typedef struct sSaveRecOpen sSaveRecOpen;
typedef struct sSaveRecSession sSaveRecSession;
#endif

// What the functions return. The error of a layer below comes with the layer's number added.
enum {
    kSAVEREC_OPEN = 1,                  // saveRec_open was called before
    kSAVEREC_NOTOPEN = 2,
    kSAVEREC_BADARGUMENT = 4,
    kSAVEREC_FULL = 5,
    kSAVEREC_NOMEMORY = 6,
    kSAVEREC_NORECORD = 7,
    kSAVEREC_LOST = 8,                  // the card is idle, but an operation waits for it
    kSAVEREC_BADTABLE = 9,              // not the records that were there when the save was closed
    kSAVEREC_BADCRC = 10,
    kSAVEREC_WRONGRECORD = 11,
    kSAVEREC_CARDERROR = 100,           // + kMCERR_*
    kSAVEREC_WRONGSIZE = 110,           // = kSAVEREC_CARDERROR + kMCERR_SHORT
    kSAVEREC_CIPHERERROR = 200,         // + kCIPHER_*
    kSAVEREC_CRCERROR = 300             // + kCRC_*
};

// sSaveRecSession::operation.
enum {
    kSAVEOP_NONE,
    kSAVEOP_CREATE,
    kSAVEOP_DELETE,
    kSAVEOP_CLOSE,
    kSAVEOP_OPEN,
    kSAVEOP_REOPEN,
    kSAVEOP_WRITE,
    kSAVEOP_READ = 8
};

// sSaveRecSession::step, the card request that runs. An open walks through all the headers.
enum {
    kSAVESTEP_NONE,
    kSAVESTEP_CREATE,
    kSAVESTEP_DELETE,
    kSAVESTEP_CLOSE,
    kSAVESTEP_OPEN,
    kSAVESTEP_SEEKRECORD,
    kSAVESTEP_WRITERECORD,
    kSAVESTEP_READHEADER,
    kSAVESTEP_SEEKSTART = 9,
    kSAVESTEP_READRECORD,
    kSAVESTEP_SEEKHEADER
};

// saveRec_getBlockSize's memType. All of them are the same on the PS2.
enum { kSAVEMEM_USER = 0, kSAVEMEM_READ = 1, kSAVEMEM_WRITE = 2, kSAVEMEM_COUNT = 5 };

// An open save.
struct sSaveParams {
    struct sMcReqBody file;             // 0x00
    unsigned int tableCrc;              // 0x60 over all its sSaveRecEntry
};

CHECK_SIZE(sSaveParams, 0x64);

struct sSaveRecEntry {
    int key;                            // several records can have the same
    int offset;                         // in the file
    int size;                           // without the header
    unsigned int crc;
};

struct sSaveRecOpen {
    int maxRecords;
    int* units;                         // mcReq_open's
    struct sMcCallbacks* callbacks;
    char* cipherKey;                    // copied
    int cipherKeyLen;
    struct sCipherIface* cipher;        // can be 0
    void* heap;
};

struct sSaveRecSession {
    struct sSaveParams params;          // 0x00
    char* cipherKey;                    // 0x64
    int cipherKeyLen;                   // 0x68
    struct sCipherIface* cipher;        // 0x6C
    struct sDigestIface* crcIface;      // 0x70
    int operation;                      // 0x74 kSAVEOP_*
    int step;                           // 0x78 kSAVESTEP_*
    char* record;                       // 0x7C the one that is written or read; from saveRec_allocBuffer
    char* header;                       // 0x80 for an open
    int recordSize;                     // 0x84
    unsigned int recordCrc;             // 0x88
    int recordKey;                      // 0x8C
    int maxRecords;                     // 0x90
    int numRecords;                     // 0x94
    int nextOffset;                     // 0x98 the end of the last record
    struct sSaveRecEntry* recordTable;  // 0x9C
    void* heap;                         // 0xA0
    int readOffset;                     // 0xA4
    unsigned char justCreated;          // 0xA8 so there are no headers to read
};

CHECK_OFFSET(sSaveRecSession, recordTable, 0x9C);
CHECK_SIZE(sSaveRecSession, 0xAC);

#ifdef __cplusplus
extern "C" {
#endif
extern struct sSaveRecSession* saveRec_session;

int saveRec_open(struct sSaveRecOpen* openParams);
int saveRec_close(void);
int saveRec_isOpen(void);
int saveRec_setSaveDescription(sMcSaveParam* saveDesc);
int saveRec_startCreate(char* name, int unit, int searchDir);
int saveRec_startDelete(char* name, int unit, int searchDir);
int saveRec_startOpen(char* name, int unit, int searchDir);
int saveRec_startReopen(struct sSaveParams* params);        // the save has to be as it was at its close
int saveRec_startClose(struct sSaveParams* params);
int saveRec_startWriteRecord(struct sSaveParams* params, int key, int index, char* record, int size);
int saveRec_startReadRecord(struct sSaveParams* params, int key, int index, char* record, int size);
int saveRec_update(int* status, int* value);
int saveRec_copySaveParams(struct sSaveParams* params);
int saveRec_countRecords(struct sSaveParams* params, int key, int* count);
int saveRec_getRecordSize(struct sSaveParams* params, int key, int index, int* size);
int saveRec_getStoredSize(int size, int* storedSize);

// A buffer for a record, with room for the header before it.
int saveRec_allocBuffer(char** record, void* heap, int size, int memType);
int saveRec_freeBuffer(char* record, void* heap, int size, int memType);

// saverec.c's own.
int saveRec_offsetCardError(int error);
int saveRec_offsetCipherError(int error);
int saveRec_offsetCrcError(int error);
void saveRec_getMemTypeAlignment(unsigned int memType, int* align, int* unit);
int saveRec_getBlockSize(int size, int memType);
char* saveRec_getHeader(char* record, unsigned char checkSentinel);
void saveRec_fillHeader(char* header, int key, int size, unsigned int* crc);
void saveRec_restoreSentinel(char* header);
void saveRec_splitHeader(char* header, int* key, int* size, unsigned int* crc);
struct sSaveRecEntry* saveRec_findTableEntry(int key, int index);
void saveRec_setEntryCrc(int key, int index, unsigned int* crc);
int saveRec_appendTableEntry(int key, int size, unsigned int* crc);
int saveRec_computeCrc(void* data, int size, struct sDigestBlock** digest);
void saveRec_computeTableCrc(unsigned int* crc);
int saveRec_encrypt(char* data, int size);
int saveRec_decrypt(char* data, int size);
int saveRec_beginOpen(char* name, int unit, int searchDir, int operation);
int saveRec_seekToStart(void);
int saveRec_readNextHeader(void);
int saveRec_addReadHeader(void);
int saveRec_writeRecord(void);
int saveRec_readRecord(void);
int saveRec_verifyRecord(void);
#ifdef __cplusplus
}
#endif

#endif // SHAREDLOGIN_SAVEREC_H
