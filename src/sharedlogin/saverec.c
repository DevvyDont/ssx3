#include "common.h"
#include "fakematch.h"
#include "libc.h"
#include "sharedlogin/crciface.h"
#include "sharedlogin/mcreq.h"
#include "sharedlogin/saverec.h"
#include "sharedlogin/tibextmem.h"
#include "sharedlogin/xoriface.h"

// The records of the shared login's save (sharedlogin/saverec.h). Most of these functions were matched in
// peak3project's fork (github.com/peak3project/ssx3).

// Before each record stand its key, its size and its checksum. In memory these 12 bytes hold a text until the record
// is written, which tells a buffer of saveRec_allocBuffer from another.
#define HEADER_SIZE 12
#define HEADER_SENTINEL "TAG SENTINELTAG SENTINELTAG SENTINEL"

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_offsetCardError);
#ifdef SKIP_ASM
int saveRec_offsetCardError(int error) {
    if (error == 0) return 0;
    return error + kSAVEREC_CARDERROR;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_offsetCipherError);
#ifdef SKIP_ASM
int saveRec_offsetCipherError(int error) {
    if (error == 0) return 0;
    return error + kSAVEREC_CIPHERERROR;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_offsetCrcError);
#ifdef SKIP_ASM
int saveRec_offsetCrcError(int error) {
    if (error == 0) return 0;
    return error + kSAVEREC_CRCERROR;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_getMemTypeAlignment);
#ifdef SKIP_ASM
// align: the block's address; unit: its size is a multiple of it.
void saveRec_getMemTypeAlignment(unsigned int memType, int* align, int* unit) {
    int a = 4, u = 1;

    switch (memType) {
    case 0: a = 4; u = 1; break;
    case 1: a = 4; u = 1; break;
    case 2: a = 4; u = 1; break;
    case 3: a = 4; u = 1; break;
    case 4: a = 4; u = 1; break;
    }
    *align = a;
    *unit = u;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_getBlockSize);
#ifdef SKIP_ASM
int saveRec_getBlockSize(int size, int memType) {
    int align = 4;
    unsigned int unit = 1;
    unsigned int blockSize;
    unsigned int extra;

    saveRec_getMemTypeAlignment(memType, &align, (int*)&unit);
    blockSize = size + HEADER_SIZE;
    if (blockSize < unit) return unit;
    extra = (unit - blockSize % unit) % unit;
    return size + HEADER_SIZE + extra;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_getHeader);
#ifdef SKIP_ASM
char* saveRec_getHeader(char* record, unsigned char checkSentinel) {
    char* header = record - HEADER_SIZE;

    if (checkSentinel) {
        if (memcmp(header, HEADER_SENTINEL, HEADER_SIZE) != 0) header = 0;
    }
    return header;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_fillHeader);
#ifdef SKIP_ASM
void saveRec_fillHeader(char* header, int key, int size, unsigned int* crc) {
    memcpy(header, &key, 4);
    memcpy(header + 4, &size, 4);
    memcpy(header + 8, crc, 4);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_restoreSentinel);
#ifdef SKIP_ASM
void saveRec_restoreSentinel(char* header) {
    memcpy(header, HEADER_SENTINEL, HEADER_SIZE);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_splitHeader);
#ifdef SKIP_ASM
void saveRec_splitHeader(char* header, int* key, int* size, unsigned int* crc) {
    if (key) memcpy(key, header, 4);
    if (size) memcpy(size, header + 4, 4);
    if (crc) memcpy(crc, header + 8, 4);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_findTableEntry);
#ifdef SKIP_ASM
// The index-th record with this key.
sSaveRecEntry* saveRec_findTableEntry(int key, int index) {
    sSaveRecSession* session = saveRec_session;
    sSaveRecEntry* end = session->recordTable + session->numRecords;
    sSaveRecEntry* entry = session->recordTable;
    int n = 0;

    for (; entry < end; entry++) {
        if (key == entry->key) {
            if (index == n) return entry;
            n++;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_setEntryCrc);
#ifdef SKIP_ASM
void saveRec_setEntryCrc(int key, int index, unsigned int* crc) {
    sSaveRecSession* session = saveRec_session;
    sSaveRecEntry* end = session->recordTable + session->numRecords;
    sSaveRecEntry* entry = session->recordTable;
    int n = 0;

    for (; entry < end; entry++) {
        if (key == entry->key) {
            if (index == n) entry->crc = *crc;
            n++;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_appendTableEntry);
#ifdef SKIP_ASM
// FAKEMATCH: FM_OPAQUE hides that entry is next, so that it is copied as in retail; the store through an int view makes
// the compiler load saveRec_session again.
// Returns the record's offset, or nextOffset when the table is full.
int saveRec_appendTableEntry(int key, int size, unsigned int* crc) {
    sSaveRecEntry *entry, *next;
    int blockSize;
    int end;

    if (saveRec_session->numRecords == saveRec_session->maxRecords) return saveRec_session->nextOffset;
    next = saveRec_session->recordTable + saveRec_session->numRecords;
    if (saveRec_session->numRecords == 0) saveRec_session->recordTable->offset = 0;
    entry = next;
    entry->key = key;
    entry->size = size;
    blockSize = size + HEADER_SIZE;
    if (blockSize == 0) blockSize = 1;
    *(int*)&entry->crc = *crc;
    FM_OPAQUE(entry);
    saveRec_session->numRecords++;
    end = entry->offset + blockSize;
    saveRec_session->nextOffset = end;
    if (saveRec_session->numRecords != saveRec_session->maxRecords) entry[1].offset = end;
    return entry->offset;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_computeCrc);
#ifdef SKIP_ASM
int saveRec_computeCrc(void* data, int size, sDigestBlock** digest) {
    sDigestIface* crcIface = saveRec_session->crcIface;
    int result = crcIface->reset();

    if (result == 0) {
        result = crcIface->update(data, size);
        if (result == 0) {
            result = crcIface->finish(digest);
            if (result == 0) return 0;
        }
    }
    return saveRec_offsetCrcError(result);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_computeTableCrc);
#ifdef SKIP_ASM
void saveRec_computeTableCrc(unsigned int* crc) {
    sSaveRecSession* session = saveRec_session;
    sDigestBlock* digest;
    int size = session->numRecords * sizeof(sSaveRecEntry);

    if (size == 0) {
        *crc = 0;
    } else {
        saveRec_computeCrc(session->recordTable, size, &digest);
        memcpy(crc, digest->digest, 4);
    }
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_encrypt);
#ifdef SKIP_ASM
int saveRec_encrypt(char* data, int size) {
    int result;

    if (saveRec_session->cipher == 0) return 0;
    result = saveRec_session->cipher->setKey(saveRec_session->cipherKey, saveRec_session->cipherKeyLen);
    if (result == 0) {
        result = saveRec_session->cipher->encrypt(data, size);
        if (result == 0) {
            result = saveRec_session->cipher->rewind();
            if (result == 0) return 0;
        }
    }
    return saveRec_offsetCipherError(result);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_decrypt);
#ifdef SKIP_ASM
int saveRec_decrypt(char* data, int size) {
    int result;

    if (saveRec_session->cipher == 0) return 0;
    result = saveRec_session->cipher->setKey(saveRec_session->cipherKey, saveRec_session->cipherKeyLen);
    if (result == 0) {
        result = saveRec_session->cipher->decrypt(data, size);
        if (result == 0) {
            result = saveRec_session->cipher->rewind();
            if (result == 0) return 0;
        }
    }
    return saveRec_offsetCipherError(result);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_beginOpen);
#ifdef SKIP_ASM
int saveRec_beginOpen(char* name, int unit, int searchDir, int operation) {
    int result = mcReq_startOpen(name, unit, searchDir);
    sSaveRecSession* session = saveRec_session;

    session->operation = operation;
    session->step = kSAVESTEP_OPEN;
    session->numRecords = 0;
    session->nextOffset = 0;
    return saveRec_offsetCardError(result);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_seekToStart);
#ifdef SKIP_ASM
int saveRec_seekToStart(void) {
    sSaveRecSession* session = saveRec_session;

    session->step = kSAVESTEP_SEEKSTART;
    return saveRec_offsetCardError(mcReq_startSeek(&session->params.file, 0, 0));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_readNextHeader);
#ifdef SKIP_ASM
int saveRec_readNextHeader(void) {
    sSaveRecSession* session = saveRec_session;

    session->step = kSAVESTEP_READHEADER;
    return saveRec_offsetCardError(mcReq_startRead(&saveRec_session->params.file, session->header,
                                                   saveRec_getBlockSize(0, kSAVEMEM_READ)));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/saverec", saveRec_addReadHeader);
#ifdef SKIP_ASM
// Puts the header that was read in the table and seeks to the next one.
int saveRec_addReadHeader(void) {
    int value[2];                       // the key and the size
    int result;
    int key, size;

    value[1] = 0;
    saveRec_session->step = kSAVESTEP_SEEKHEADER;
    result = saveRec_decrypt(saveRec_session->header, HEADER_SIZE);
    if (result != 0) return result;
    saveRec_splitHeader(saveRec_session->header, &value[0], &value[1], &saveRec_session->recordCrc);
    size = value[1];
    key = value[0];
    result = saveRec_appendTableEntry(key, size, &saveRec_session->recordCrc);
    if (saveRec_session->nextOffset == result) return kSAVEREC_FULL;
    return saveRec_offsetCardError(mcReq_startSeek(&saveRec_session->params.file, saveRec_session->nextOffset, 0));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_writeRecord);
#ifdef SKIP_ASM
int saveRec_writeRecord(void) {
    char* header;
    int result;

    saveRec_session->step = kSAVESTEP_WRITERECORD;
    header = saveRec_getHeader(saveRec_session->record, 1);
    if (header == 0) return kSAVEREC_BADARGUMENT;
    saveRec_fillHeader(header, saveRec_session->recordKey, saveRec_session->recordSize, &saveRec_session->recordCrc);
    result = saveRec_encrypt(header, HEADER_SIZE);
    if (result != 0) return result;
    result = saveRec_encrypt(saveRec_session->record, saveRec_session->recordSize);
    if (result != 0) return result;
    result = saveRec_getBlockSize(saveRec_session->recordSize, kSAVEMEM_WRITE);
    return saveRec_offsetCardError(mcReq_startWrite(&saveRec_session->params.file, header, result));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_readRecord);
#ifdef SKIP_ASM
int saveRec_readRecord(void) {
    sSaveRecSession* session = saveRec_session;
    char* header;

    session->step = kSAVESTEP_READRECORD;
    header = saveRec_getHeader(session->record, 0);
    return saveRec_offsetCardError(mcReq_startRead(&saveRec_session->params.file, header,
                                                   saveRec_getBlockSize(saveRec_session->recordSize, kSAVEMEM_READ)));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_verifyRecord);
#ifdef SKIP_ASM
int saveRec_verifyRecord(void) {
    struct {
        int key;
        int size;
        sDigestBlock* digest;
    } read;
    char* header;
    int result;
    int error = kSAVEREC_BADCRC;        // the step's number too
    char* record;

    read.digest = 0;
    record = saveRec_session->record;
    read.size = 0;
    saveRec_session->step = error;
    header = saveRec_getHeader(record, 0);
    result = saveRec_decrypt(header, HEADER_SIZE);
    if (result != 0) return result;
    saveRec_splitHeader(header, &read.key, &read.size, &saveRec_session->recordCrc);
    if (read.key != saveRec_session->recordKey) return kSAVEREC_WRONGRECORD;
    if (read.size != saveRec_session->recordSize) return kSAVEREC_WRONGSIZE;
    result = saveRec_decrypt(saveRec_session->record, read.size);
    if (result != 0) return result;
    result = saveRec_computeCrc(saveRec_session->record, saveRec_session->recordSize, &read.digest);
    if (result != 0) return result;
    if (read.digest->size != 4) return kSAVEREC_WRONGRECORD;
    if (memcmp(read.digest->digest, &saveRec_session->recordCrc, 4) == 0) error = 0;
    return error;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_isOpen);
#ifdef SKIP_ASM
int saveRec_isOpen(void) {
    return saveRec_session != 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/saverec", saveRec_open);
#ifdef SKIP_ASM
// Retail bug: the header's buffer comes from heap before heap is set; the game's allocator doesn't look at it.
int saveRec_open(sSaveRecOpen* openParams) {
    int result;
    sCipherIface* cipher;

    if (saveRec_isOpen() != 0) return kSAVEREC_OPEN;
    result = mcReq_open(openParams->units, openParams->callbacks, openParams->heap);
    if (result != 0) return saveRec_offsetCardError(result);
    saveRec_session = TibExtMemAlloc(openParams->heap, sizeof(sSaveRecSession), TIBMEM_ALIGN4);
    if (saveRec_session == 0) return kSAVEREC_NOMEMORY;
    mcReq_getCrcInterface(&saveRec_session->crcIface);
    result = saveRec_session->crcIface->start(openParams->heap);
    if (result != 0) return saveRec_offsetCrcError(result);
    saveRec_session->cipher = cipher = openParams->cipher;
    if (cipher != 0) {
        int keyLen;
        result = cipher->start(openParams->heap);
        if (result != 0) return saveRec_offsetCipherError(result);
        keyLen = openParams->cipherKeyLen;
        saveRec_session->cipherKeyLen = keyLen;
        saveRec_session->cipherKey = TibExtMemAlloc(openParams->heap, keyLen, TIBMEM_ALIGN4);
        if (saveRec_session->cipherKey == 0) return kSAVEREC_NOMEMORY;
        memcopy(saveRec_session->cipherKey, openParams->cipherKey, saveRec_session->cipherKeyLen);
    }
    saveRec_session->maxRecords = openParams->maxRecords;
    saveRec_session->numRecords = 0;
    saveRec_session->nextOffset = 0;
    saveRec_session->recordTable =
        TibExtMemAlloc(openParams->heap, openParams->maxRecords * sizeof(sSaveRecEntry), TIBMEM_ALIGN4);
    if (saveRec_session->recordTable == 0) return kSAVEREC_NOMEMORY;
    result = saveRec_allocBuffer(&saveRec_session->header, saveRec_session->heap, 0, kSAVEMEM_READ);
    if (result != 0) return result;
    saveRec_session->header -= HEADER_SIZE;
    saveRec_session->heap = openParams->heap;
    saveRec_session->justCreated = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_close);
#ifdef SKIP_ASM
int saveRec_close(void) {
    int result;
    char* record;
    sCipherIface* cipher;

    if (saveRec_isOpen() == 0) return kSAVEREC_NOTOPEN;
    saveRec_restoreSentinel(saveRec_session->header);
    record = saveRec_session->header + HEADER_SIZE;
    saveRec_session->header = record;
    result = saveRec_freeBuffer(record, saveRec_session->heap, 0, kSAVEMEM_READ);
    if (result != 0) return result;
    TibExtMemFree(saveRec_session->heap, saveRec_session->recordTable,
                  saveRec_session->maxRecords * sizeof(sSaveRecEntry), TIBMEM_ALIGN4);
    cipher = saveRec_session->cipher;
    saveRec_session->recordTable = 0;
    if (cipher != 0) {
        result = cipher->stop();
        if (result != 0) return saveRec_offsetCipherError(result);
        TibExtMemFree(saveRec_session->heap, saveRec_session->cipherKey, saveRec_session->cipherKeyLen,
                      TIBMEM_ALIGN4);
        saveRec_session->cipherKey = 0;
    }
    saveRec_session->cipher = 0;
    result = saveRec_session->crcIface->stop();
    if (result != 0) return saveRec_offsetCrcError(result);
    saveRec_session->crcIface = 0;
    result = mcReq_close();
    if (result != 0) return saveRec_offsetCardError(result);
    TibExtMemFree(saveRec_session->heap, saveRec_session, sizeof(sSaveRecSession), TIBMEM_ALIGN4);
    saveRec_session = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_startCreate);
#ifdef SKIP_ASM
int saveRec_startCreate(char* name, int unit, int searchDir) {
    sSaveRecSession* session = saveRec_session;

    session->operation = kSAVEOP_CREATE;
    session->step = kSAVESTEP_CREATE;
    return saveRec_offsetCardError(mcReq_startCreate(name, unit, searchDir));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_startDelete);
#ifdef SKIP_ASM
int saveRec_startDelete(char* name, int unit, int searchDir) {
    sSaveRecSession* session = saveRec_session;

    session->operation = kSAVEOP_DELETE;
    session->step = kSAVESTEP_DELETE;
    return saveRec_offsetCardError(mcReq_startDelete(name, unit, searchDir));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_startReopen);
#ifdef SKIP_ASM
int saveRec_startReopen(sSaveParams* params) {
    saveRec_session->params = *params;
    return saveRec_beginOpen(params->file.name, params->file.unit, -1, kSAVEOP_REOPEN);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/saverec", saveRec_startOpen);
#ifdef SKIP_ASM
int saveRec_startOpen(char* name, int unit, int searchDir) {
    return saveRec_beginOpen(name, unit, searchDir, kSAVEOP_OPEN);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_startClose);
#ifdef SKIP_ASM
// FAKEMATCH: the store through *& makes the compiler load saveRec_session again after it, as in retail.
int saveRec_startClose(sSaveParams* params) {
    sSaveRecSession* session;

    saveRec_computeTableCrc(&params->tableCrc);
    *&saveRec_session->params.tableCrc = params->tableCrc;
    session = saveRec_session;
    session->operation = kSAVEOP_CLOSE;
    session->step = kSAVESTEP_CLOSE;
    session->nextOffset = 0;
    session->numRecords = 0;
    return saveRec_offsetCardError(mcReq_startClose(&params->file));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/saverec", saveRec_startWriteRecord);
#ifdef SKIP_ASM
// Writes over the index-th record with this key, or a new one behind the last.
int saveRec_startWriteRecord(sSaveParams* params, int key, int index, char* record, int size) {
    sDigestBlock* digest[4];
    int offset;
    int result;
    sSaveRecEntry* entry;

    digest[0] = 0;
    saveRec_session->operation = kSAVEOP_WRITE;
    saveRec_session->step = kSAVESTEP_SEEKRECORD;
    saveRec_session->params = *params;
    saveRec_session->recordSize = size;
    saveRec_session->record = record;
    saveRec_session->recordKey = key;
    entry = saveRec_findTableEntry(key, index);
    result = saveRec_computeCrc(saveRec_session->record, saveRec_session->recordSize, digest);
    if (result == 0) {
        memcpy(&saveRec_session->recordCrc, digest[0]->digest, 4);
        if (entry == 0) {
            offset = saveRec_session->nextOffset;
            saveRec_appendTableEntry(key, saveRec_session->recordSize, &saveRec_session->recordCrc);
        } else {
            offset = entry->offset;
            saveRec_setEntryCrc(key, index, &saveRec_session->recordCrc);
        }
        saveRec_computeTableCrc(&params->tableCrc);
        return saveRec_offsetCardError(mcReq_startSeek(&params->file, offset, 0));
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_startReadRecord);
#ifdef SKIP_ASM
// size has to be the record's own. The bytes go to record, and its header to the room before it.
int saveRec_startReadRecord(sSaveParams* params, int key, int index, char* record, int size) {
    sSaveRecSession* session = saveRec_session;
    sSaveRecEntry* entry;
    int offset;

    session->operation = kSAVEOP_READ;
    session->step = kSAVESTEP_SEEKRECORD;
    session->params = *params;
    saveRec_session->record = record;
    saveRec_session->recordKey = key;
    saveRec_session->recordSize = size;
    entry = saveRec_findTableEntry(key, index);
    if (entry == 0) return kSAVEREC_NORECORD;
    if (size != entry->size) return kSAVEREC_WRONGSIZE;
    offset = entry->offset;
    saveRec_session->readOffset = offset;
    return saveRec_offsetCardError(mcReq_startSeek(&params->file, offset, 0));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_countRecords);
#ifdef SKIP_ASM
int saveRec_countRecords(sSaveParams* params, int key, int* count) {
    sSaveRecSession* session;
    sSaveRecEntry *entry, *end;

    if (!saveRec_isOpen()) return kSAVEREC_NOTOPEN;
    if (params == 0) return kSAVEREC_BADARGUMENT;
    if (count == 0) return kSAVEREC_BADARGUMENT;
    *count = 0;
    session = saveRec_session;
    end = session->recordTable + session->numRecords;
    entry = session->recordTable;
    for (; entry < end; entry++) {
        if (key == entry->key) *count = *count + 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_getRecordSize);
#ifdef SKIP_ASM
int saveRec_getRecordSize(sSaveParams* params, int key, int index, int* size) {
    int error = 0;
    sSaveRecEntry* entry;

    if (!saveRec_isOpen()) return kSAVEREC_NOTOPEN;
    if (params == 0) return kSAVEREC_BADARGUMENT;
    if (size == 0) return kSAVEREC_BADARGUMENT;
    *size = 0;
    entry = saveRec_findTableEntry(key, index);
    if (entry) {
        *size = entry->size;
    } else {
        error = kSAVEREC_NORECORD;
    }
    return error;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_copySaveParams);
#ifdef SKIP_ASM
int saveRec_copySaveParams(sSaveParams* params) {
    if (params == 0) return kSAVEREC_BADARGUMENT;
    *params = saveRec_session->params;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_update);
#ifdef SKIP_ASM
int saveRec_update(int* status, int* value) {
    int cardResult;
    unsigned int tableCrc;

    if (saveRec_isOpen() == 0) return kSAVEREC_NOTOPEN;
    if (status == 0) return kSAVEREC_BADARGUMENT;
    if (value == 0) return kSAVEREC_BADARGUMENT;
    cardResult = mcReq_update(status, value);
    if (*status == kMCPOLL_IDLE) {
        if (saveRec_session->operation != kSAVEOP_NONE) return kSAVEREC_LOST;
    }
    if (*status != kMCPOLL_DONE) return saveRec_offsetCardError(cardResult);
    if (cardResult != 0 && saveRec_session->operation != kSAVEOP_OPEN && saveRec_session->operation != kSAVEOP_REOPEN)
        return saveRec_offsetCardError(cardResult);
    if (saveRec_session->operation == kSAVEOP_CREATE && cardResult == 0) saveRec_session->justCreated = 1;
    if (saveRec_session->operation != kSAVEOP_CREATE && saveRec_session->operation != kSAVEOP_OPEN)
        saveRec_session->justCreated = 0;
    if (saveRec_session->operation == kSAVEOP_WRITE) {
        if (saveRec_session->step == kSAVESTEP_SEEKRECORD) {
            *status = kMCPOLL_RUNNING;
            return saveRec_writeRecord();
        }
        if (saveRec_session->step == kSAVESTEP_WRITERECORD) {
            char* header = saveRec_getHeader(saveRec_session->record, 0);
            int result;
            saveRec_restoreSentinel(header);
            if (saveRec_getBlockSize(saveRec_session->recordSize, kSAVEMEM_WRITE) != *value) return kSAVEREC_WRONGSIZE;
            *value = saveRec_session->recordSize;
            result = saveRec_decrypt(saveRec_session->record, saveRec_session->recordSize);
            if (result != 0) return saveRec_offsetCipherError(result);
            if (cardResult == 0) saveRec_computeTableCrc(&saveRec_session->params.tableCrc);
        }
    }
    if (saveRec_session->operation == kSAVEOP_READ) {
        if (saveRec_session->step == kSAVESTEP_SEEKRECORD) {
            *status = kMCPOLL_RUNNING;
            return saveRec_readRecord();
        }
        if (saveRec_session->step == kSAVESTEP_READRECORD) {
            char* header = saveRec_getHeader(saveRec_session->record, 0);
            int result;
            if (saveRec_getBlockSize(saveRec_session->recordSize, kSAVEMEM_READ) == *value) {
                *value = saveRec_session->recordSize;
                result = saveRec_verifyRecord();
            } else {
                result = kSAVEREC_WRONGSIZE;
            }
            saveRec_restoreSentinel(header);
            return result;                  // and the operation stays kSAVEOP_READ
        }
    }
    if (saveRec_session->operation == kSAVEOP_OPEN || saveRec_session->operation == kSAVEOP_REOPEN) {
        if (saveRec_session->step == kSAVESTEP_OPEN) {
            if (cardResult != 0) {
                saveRec_session->justCreated = 0;
                return saveRec_offsetCardError(cardResult);
            }
            mcReq_copyRequestBody(&saveRec_session->params.file);
            *status = kMCPOLL_RUNNING;
            return saveRec_seekToStart();
        }
        if (saveRec_session->step == kSAVESTEP_SEEKSTART) {
            if (cardResult != 0) {
                saveRec_session->justCreated = 0;
                return saveRec_offsetCardError(cardResult);
            }
            if (saveRec_session->justCreated != 0) {
                saveRec_session->justCreated = 0;
                *status = kMCPOLL_DONE;
                return 0;
            }
            saveRec_session->justCreated = 0;
            *status = kMCPOLL_RUNNING;
            return saveRec_readNextHeader();
        }
        if (saveRec_session->step == kSAVESTEP_READHEADER) {
            if (cardResult != 0 && cardResult != kMCERR_SHORT) {
                saveRec_session->justCreated = 0;
                return saveRec_offsetCardError(cardResult);
            }
            // The file has ended, or the table is full.
            if (cardResult == kMCERR_SHORT || saveRec_session->numRecords == saveRec_session->maxRecords) {
                *status = kMCPOLL_DONE;
                saveRec_restoreSentinel(saveRec_session->header);
                saveRec_computeTableCrc(&tableCrc);
                if (saveRec_session->operation == kSAVEOP_REOPEN)
                    return memcmp(&tableCrc, &saveRec_session->params.tableCrc, 4) != 0 ? kSAVEREC_BADTABLE : 0;
                saveRec_session->params.tableCrc = tableCrc;
                return 0;
            }
            *status = kMCPOLL_RUNNING;
            return saveRec_addReadHeader();
        }
        if (cardResult == 0) {
            *status = kMCPOLL_RUNNING;
            return saveRec_readNextHeader();
        }
    } else if (*status == kMCPOLL_DONE) {
        saveRec_session->operation = kSAVEOP_NONE;
        saveRec_session->step = kSAVESTEP_NONE;
    }
    return saveRec_offsetCardError(cardResult);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_setSaveDescription);
#ifdef SKIP_ASM
int saveRec_setSaveDescription(sMcSaveParam* saveDesc) {
    int result;

    if (saveRec_isOpen()) {
        result = saveRec_offsetCardError(mcReq_setSaveDescription(saveDesc));
    } else {
        result = kSAVEREC_NOTOPEN;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_allocBuffer);
#ifdef SKIP_ASM
int saveRec_allocBuffer(char** record, void* heap, int size, int memType) {
    int layout[2];                      // saveRec_getMemTypeAlignment's align and unit
    int blockSize;

    layout[0] = 4;
    layout[1] = 1;
    saveRec_getMemTypeAlignment(memType, &layout[0], &layout[1]);
    blockSize = saveRec_getBlockSize(size, memType);
    if (record == 0) {
        return kSAVEREC_BADARGUMENT;
    }
    *record = TibExtMemAlloc(heap, blockSize, layout[0]);
    if (*record != 0) {
        memset(*record, 0, blockSize);
        memcpy(*record, HEADER_SENTINEL, HEADER_SIZE);
        *record += HEADER_SIZE;
        return 0;
    }
    return kSAVEREC_NOMEMORY;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_freeBuffer);
#ifdef SKIP_ASM
int saveRec_freeBuffer(char* record, void* heap, int size, int memType) {
    int layout[2];
    int result;

    layout[0] = 4;
    layout[1] = 1;
    saveRec_getMemTypeAlignment(memType, &layout[0], &layout[1]);
    result = saveRec_getBlockSize(size, memType);
    if (record) {
        TibExtMemFree(heap, record - HEADER_SIZE, result, layout[0]);
        result = 0;
    } else {
        result = kSAVEREC_BADARGUMENT;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_getStoredSize);
#ifdef SKIP_ASM
int saveRec_getStoredSize(int size, int* storedSize) {
    int result;

    if (storedSize) {
        *storedSize = saveRec_getBlockSize(size, kSAVEMEM_WRITE);
        result = 0;
    } else {
        result = kSAVEREC_BADARGUMENT;
    }
    return result;
}
#endif
