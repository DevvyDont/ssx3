#include "common.h"
#include "seg/dirtynet.h"
#include "dirtysock/dirtydnas.h"
#include "ealib/lobbyapi.h"
#include "libc.h"
#include "sharedlogin/savedescription.h"

#ifdef SKIP_ASM
extern void func_0041605C(char *, char *, int);
// From peak3project's fork (github.com/peak3project/ssx3).
/* The caller's 0x64-byte save-parameter block. [U] +0x4 the port, +0x48 the save name (saveRec_startReopen), +0x60 the record
   table's CRC (saveRec_startClose, saveRec_update). */
struct sMcParams {
    int w[18];                          /* 0x00 */
    char name[24];                      /* 0x48 */
    int crc;                            /* 0x60 */
};

extern void TibExtMemFree(int, char *, int, int);
extern int saveRec_startReadRecord(struct sMcParams *, int, int, char *, int);
// From peak3project's fork (github.com/peak3project/ssx3).
/* The output block a digest interface's finish slot hands back (the CRC one: crcIface_finish, +0x4 of crcIface_state). */
typedef struct { int size; unsigned *digest; } sDigestBlock;

int mcReq_findLowestSlot(unsigned mask);
int mcReq_findHighestSlot(unsigned mask);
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
int mcReq_countUnits(unsigned short mask);
void mcReq_setError(int errorCode);
/* mcReq_driver: the memory-card driver (0x42C bytes): callbacks and per-op / per-state handler tables. The callback
   names are ours, from [U] the step handlers (mcReq_stepCreate create, mcReq_stepDelete delete,
       the cleanups mcReq_startFlushCleanup /
   mcReq_startCloseCleanup / mcReq_startReleaseCleanup,
       the read / write / seek / close starters and the poll mcReq_update). */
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
int mcReq_isOpen(void);
int mcReq_close(void);
int mcReq_copyRequestBody(char *dst);
extern void c9698_B2F8(int) __asm__("mcHook_notifyBusy");
int mcReq_startDelete(char *str, int unitCode, int searchDir);
extern void c9818_B2F8(int) __asm__("mcHook_notifyBusy");
int mcReq_startCreate(char *str, int unitCode, int searchDir);
int mcReq_startSeek(int *src, int offset, int origin);
int mcReq_startRead(int *src, int buffer, int byteCount);
extern void fB2F8w(int) __asm__("mcHook_notifyBusy");
int mcReq_update(int *statusOut, int *resultOut);
void mcReq_getCrcInterface(char **out);
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_offsetCardError);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
char *saveRec_offsetCardError_impl(char *p) __asm__("saveRec_offsetCardError");
/**
 * Offsets an error of the memory-card request layer into the save-record manager's range: nonzero codes get 100 added.
 *
 * @param errorCode  the error (declared as a pointer)
 * @return 0, or @p errorCode + 100
 */
char *saveRec_offsetCardError_impl(char *errorCode) {
    if (errorCode == 0) return 0;
    return errorCode + 100;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_offsetCipherError);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
char *saveRec_offsetCipherError_impl(char *p) __asm__("saveRec_offsetCipherError");
/**
 * Offsets an XOR cipher error into the save-record manager's range: nonzero codes get 200 added.
 *
 * @param errorCode  the error (declared as a pointer)
 * @return 0, or @p errorCode + 200
 */
char *saveRec_offsetCipherError_impl(char *errorCode) {
    if (errorCode == 0) return 0;
    return errorCode + 200;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_offsetCrcError);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Offsets a CRC interface error into the save-record manager's range: nonzero codes get 300 added.
 *
 * @param errorCode  the error (declared as a pointer)
 * @return 0, or @p errorCode + 300
 */
char *saveRec_offsetCrcError(char *errorCode) {
    if (errorCode == 0) return 0;
    return errorCode + 300;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_getMemTypeAlignment);
#ifdef SKIP_ASM
/**
 * Returns the allocation alignment (4) and size granularity (1) of a save-record memory type; all five types are the
 * same.
 *
 * @param memType  memory type
 * @param x  receives the alignment
 * @param y  receives the granularity
 */
// From peak3project's fork (github.com/peak3project/ssx3).
void saveRec_getMemTypeAlignment(unsigned memType, int *x, int *y) {
    int sx = 4, sy = 1;
    switch (memType) {
    case 0: sx = 4; sy = 1; break;
    case 1: sx = 4; sy = 1; break;
    case 2: sx = 4; sy = 1; break;
    case 3: sx = 4; sy = 1; break;
    case 4: sx = 4; sy = 1; break;
    }
    *x = sx;
    *y = sy;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_getBlockSize);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Returns the block size of a save record: @p size plus its 12-byte header, rounded up to the type's granularity
 * (saveRec_getMemTypeAlignment, which is 1, so @p size + 12).
 *
 * @param size  record data size
 * @param memType  memory type
 * @return the block size
 */
int saveRec_getBlockSize(int size, int memType) {
    int x = 4;
    unsigned y = 1;
    unsigned rawSize;
    unsigned extra;
    saveRec_getMemTypeAlignment(memType, &x, (int *)&y);
    rawSize = size + 0xC;
    if (rawSize < y) return y;
    extra = (y - rawSize % y) % y;
    return size + 0xC + extra;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_getHeader);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern char str_TAG_SENTINELTAG_SENTINELTAG_SENTINEL[];

extern int memcmp_view(int, char *, int) __asm__("memcmp");
/**
 * Returns the 12-byte header in front of a save-record buffer from saveRec_allocBuffer.
 *
 * @param userPtr  the record buffer
 * @param checkTag  nonzero to require the header to still hold "TAG_SENTINEL"
 * @return @p userPtr - 12, or 0 when the check fails
 */
int saveRec_getHeader(int userPtr, int checkTag) {
    int header = userPtr - 0xC;
    if (checkTag & 0xFF) {
        if (memcmp_view(header, str_TAG_SENTINELTAG_SENTINELTAG_SENTINEL, 0xC) != 0) header = 0;
    }
    return header;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_fillHeader);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
typedef struct { char b[4]; } W3FB958;
typedef struct { W3FB958 x, y; } V3FB958;
/**
 * Fills a 12-byte save-record header: key word, size word, then the 4 CRC bytes.
 *
 * @param dst  the header
 * @param recordKey  record key
 * @param recordSize  record size
 * @param recordCrc  record CRC
 */
void saveRec_fillHeader(W3FB958 *dst, int recordKey, int recordSize, W3FB958 *recordCrc) {
    V3FB958 packed;
    *(int *)&packed.x = recordKey;
    *(int *)&packed.y = recordSize;
    dst[0] = packed.x;
    dst[1] = packed.y;
    dst[2] = *recordCrc;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_restoreSentinel);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Writes "TAG_SENTINEL" (12 bytes) back into a save-record header area.
 *
 * @param dst  the header
 */
void saveRec_restoreSentinel(char *dst) {
    __builtin_memcpy(dst, str_TAG_SENTINELTAG_SENTINELTAG_SENTINEL, 12);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_splitHeader);
#ifdef SKIP_ASM
/**
 * Splits a 12-byte save-record header into its key, size and CRC words; outputs may be 0.
 *
 * @param src  the header
 * @param outWord0  receives the key
 * @param outWord1  receives the size
 * @param outWord2  receives the CRC
 */
// From peak3project's fork (github.com/peak3project/ssx3).
void saveRec_splitHeader(char *src, char *outWord0, char *outWord1, char *outWord2) {
    if (outWord0) __builtin_memcpy(outWord0, src, 4);
    if (outWord1) __builtin_memcpy(outWord1, src + 4, 4);
    if (outWord2) __builtin_memcpy(outWord2, src + 8, 4);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_findTableEntry);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */
struct sMcEnt { int key; int a; int b; int c; };

struct sMcKey { char b[4]; };

/* The save cipher interface (names ours): [U] saveRec_open starts it with the heap, saveRec_close stops it;
   saveRec_encrypt / saveRec_decrypt set the key, encrypt or decrypt a buffer, then rewind. */
struct sMcIfA {
    int (*start)(int);                  /* 0x00 */
    int (*stop)(void);                  /* 0x04 */
    int pad08;
    int (*setKey)(char *, int);         /* 0x0C: (key, length) */
    int (*encrypt)(int, int);           /* 0x10: (data, byte count) */
    int (*decrypt)(int, int);           /* 0x14: (data, byte count) */
    int (*rewind)(void);                /* 0x18 */
};

/* The CRC interface (names ours): [U] start / stop as sMcIfA; saveRec_computeCrc resets, updates over a buffer and
   finishes into the output block. */
struct sMcIfB {
    int (*start)(int);                  /* 0x00 */
    int (*stop)(void);                  /* 0x04 */
    int pad08;
    int (*reset)(int, int, int);        /* 0x0C */
    int (*update)(int, int);            /* 0x10: (data, byte count) */
    int (*finish)(int);                 /* 0x14: (output block) */
};

/* Member names are ours, from [U]: saveRec_open / saveRec_close (open, close), saveRec_beginOpen.. (the operations) and
   the poll saveRec_update. */
struct sMcState {
    struct sMcParams params;            /* 0x00 */
    char *cipherKey;                    /* 0x64: copy of the open parameters' cipher key */
    int cipherKeyLen;                   /* 0x68 */
    struct sMcIfA *cipher;              /* 0x6C: the save cipher (may be 0) */
    struct sMcIfB *crcIface;            /* 0x70: the CRC interface (mcReq_getCrcInterface) */
    /* 0x74: name ours: [U] the operation in progress, 0 when idle: saveRec_startCreate 1, startDelete 2, startClose 3,
       startOpen 4, startReopen 5, startWriteRecord 6, startReadRecord 8 (saveRec_beginOpen stores its argument);
       saveRec_update dispatches on it and clears it when done */
    int operation;
    /* 0x78: name ours: [U] the card request in flight within the operation (saveRec_beginOpen 4, startWriteRecord /
       startReadRecord 5, writeRecord 6, readNextHeader 7, seekToStart 9, readRecord 10, addReadHeader 11);
       saveRec_update matches the result to it */
    int step;
    int recordBuf;                      /* 0x7C: the record being read or written (saveRec_startWriteRecord / saveRec_startReadRecord) */
    int headerBuf;                      /* 0x80: the 12-byte record header buffer */
    int recordSize;                     /* 0x84 */
    struct sMcKey recordCrc;            /* 0x88: the record's CRC (saveRec_computeCrc) */
    int recordKey;                      /* 0x8C */
    /* 0x90: name ours: [U] saveRec_open stores the open parameters' maxRecords and allocates recordTable for it;
       saveRec_close frees maxRecords * 16 bytes */
    int maxRecords;
    /* 0x94: name ours: [U] the entries in recordTable: saveRec_open / saveRec_beginOpen 0, saveRec_appendTableEntry
       adds one (until maxRecords), the lookups walk them */
    int numRecords;
    /* 0x98: name ours: [U] the file offset after the last record: saveRec_appendTableEntry advances it,
       saveRec_startWriteRecord writes a new record there, saveRec_addReadHeader seeks to it */
    int nextOffset;
    struct sMcEnt *recordTable;         /* 0x9C: name ours: [U] maxRecords record entries (key, offset, size, CRC) */
    int heap;                           /* 0xA0 */
    int readOffset;                     /* 0xA4: saveRec_startReadRecord's read offset */
    char justCreated;                   /* 0xA8: set when a create finished; the next open then stops after its
                                           first seek (a just-created save has no records) */
};

extern struct sMcState *saveRec_session;

/**
 * Finds the @p n-th entry with key @p key in the open save's record table (saveRec_session +0x9C, +0x94 entries).
 *
 * @param key  record key
 * @param n  index among the entries with that key
 * @return the entry (key, offset, size, CRC), or 0
 */
struct sMcEnt *saveRec_findTableEntry(int key, int n) {
    struct sMcState *state = saveRec_session;
    struct sMcEnt *end = state->recordTable + state->numRecords;
    struct sMcEnt *entry = state->recordTable;
    int cnt = 0;
    for (; entry < end; entry++) {
        if (key == entry->key) {
            if (n == cnt) return entry;
            cnt++;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_setEntryCrc);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

/**
 * Sets the CRC of the @p n-th record-table entry with key @p key.
 *
 * @param key  record key
 * @param n  index among the entries with that key
 * @param val  the CRC
 */
void saveRec_setEntryCrc(int key, int n, int *val) {
    struct sMcState *state = saveRec_session;
    struct sMcEnt *end = state->recordTable + state->numRecords;
    struct sMcEnt *entry = state->recordTable;
    int cnt = 0;
    for (; entry < end; entry++) {
        if (key == entry->key) {
            if (n == cnt) entry->c = *val;
            cnt++;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_appendTableEntry);
#ifdef SKIP_ASM
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */
#include "fakematch.h"
extern struct sMcState *saveRec_session;

/**
 * Appends an entry to the open save's record table.
 *
 * The entry gets the next file offset (+0x98; 0 for the first), @p key, @p size and the CRC; the next offset moves past
 * its 12-byte header and data and is pre-stored in the following entry.
 *
 * @param key  record key
 * @param size  record size
 * @param val  record CRC
 * @return the entry's file offset, or the unchanged next offset when the table is full
 */
// FAKEMATCH: FM_OPAQUE(e) after the e->c store hides that e == t, so the pre-if `t = &f9C[f94]` (v0) is copied into e (a3) at the join as in retail; e->c is stored through an int view (retail reloads saveRec_session after that store, which a struct-field store lets sched hoist); plain form 67.84% (91.38% with the struct-field store).
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
int saveRec_appendTableEntry(int key, int size, int *val) {
    struct sMcEnt *e, *newEntry;
    int len;
    int end;
    if (saveRec_session->numRecords == saveRec_session->maxRecords) return saveRec_session->nextOffset;
    newEntry = saveRec_session->recordTable + saveRec_session->numRecords;
    if (saveRec_session->numRecords == 0) saveRec_session->recordTable->a = 0;
    e = newEntry;
    e->key = key;
    e->b = size;
    len = size + 0xC;
    if (len == 0) len = 1;
    *(int *)&e->c = *val;
    FM_OPAQUE(e);
    saveRec_session->numRecords++;
    end = e->a + len;
    saveRec_session->nextOffset = end;
    if (saveRec_session->numRecords != saveRec_session->maxRecords) e[1].a = end;
    return e->a;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_computeCrc);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

extern int func_003FB840c(int) __asm__("saveRec_offsetCrcError");
int saveRec_computeCrc_impl(int a, int b, int c) __asm__("saveRec_computeCrc");
/**
 * Computes the CRC-32 of a buffer through the CRC interface (+0x70): reset, update, finish.
 *
 * @param data  the data
 * @param byteCount  byte count
 * @param digestOut  receives the output block (size, then a pointer to the digest)
 * @return 0, or the CRC error + 300
 */
int saveRec_computeCrc_impl(int data, int byteCount, int digestOut) {
    struct sMcIfB *vt = saveRec_session->crcIface;
    int result = vt->reset(data, byteCount, digestOut);
    if (result == 0) {
        result = vt->update(data, byteCount);
        if (result == 0) {
            result = vt->finish(digestOut);
            if (result == 0) return 0;
        }
    }
    return func_003FB840c(result);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_computeTableCrc);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

extern int saveRec_computeCrc(void *, int, sDigestBlock **);
/**
 * Computes the CRC-32 of the open save's record table (16 bytes per entry) into @p out; 0 when the table is empty.
 *
 * @param out  receives the 4 digest bytes
 */
void saveRec_computeTableCrc(struct sMcKey *out) {
    struct sMcState *state = saveRec_session;
    sDigestBlock *digestBlock;
    int sz = state->numRecords << 4;
    if (sz == 0) {
        *(int *)out = 0;
    } else {
        saveRec_computeCrc(state->recordTable, sz, &digestBlock);
        *out = *(struct sMcKey *)digestBlock->digest;
    }
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_encrypt);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

extern int fB828b(int) __asm__("saveRec_offsetCipherError");
/**
 * Encrypts a buffer with the save cipher (+0x6C): sets the stored key (+0x64, +0x68), encrypts, rewinds. Does nothing
 * without a cipher.
 *
 * @param x  the data
 * @param y  byte count
 * @return 0, or the cipher error + 200
 */
int saveRec_encrypt(int x, int y) {
    int result;
    if (saveRec_session->cipher == 0) return 0;
    result = saveRec_session->cipher->setKey(saveRec_session->cipherKey, saveRec_session->cipherKeyLen);
    if (result == 0) {
        result = saveRec_session->cipher->encrypt(x, y);
        if (result == 0) {
            result = saveRec_session->cipher->rewind();
            if (result == 0) return 0;
        }
    }
    return fB828b(result);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_decrypt);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

extern int fB828(int) __asm__("saveRec_offsetCipherError");
/**
 * Decrypts a buffer with the save cipher: as saveRec_encrypt with the decrypt slot.
 *
 * @param x  the data
 * @param y  byte count
 * @return 0, or the cipher error + 200
 */
int saveRec_decrypt(int x, int y) {
    int result;
    if (saveRec_session->cipher == 0) return 0;
    result = saveRec_session->cipher->setKey(saveRec_session->cipherKey, saveRec_session->cipherKeyLen);
    if (result == 0) {
        result = saveRec_session->cipher->decrypt(x, y);
        if (result == 0) {
            result = saveRec_session->cipher->rewind();
            if (result == 0) return 0;
        }
    }
    return fB828(result);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_beginOpen);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

extern int mcReq_startOpen(int, int, int);
/**
 * Starts opening a save (mcReq_startOpen) as save-record operation @p operation at step 4, with an empty record table.
 *
 * @param saveName  the save name
 * @param unitCode  card unit code, or -1 for any usable unit
 * @param searchDir  search direction
 * @param operation  the operation (4 open, 5 reopen and verify)
 * @return 0, or the request error + 100
 */
int saveRec_beginOpen(int saveName, int unitCode, int searchDir, int operation) {
    int result = mcReq_startOpen(saveName, unitCode, searchDir);
    struct sMcState *state = saveRec_session;
    state->operation = operation;
    state->step = 4;
    state->numRecords = 0;
    state->nextOffset = 0;
    return saveRec_offsetCardError(result);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_seekToStart);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

extern int saveRec_offsetCardError(int);
/**
 * Save-record step 9: seeks to the start of the open save file to read its record headers.
 *
 * @return 0, or the request error + 100
 */
int saveRec_seekToStart(void) {
    struct sMcState *state = saveRec_session;
    state->step = 9;
    return saveRec_offsetCardError(mcReq_startSeek(state, 0, 0));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_readNextHeader);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

/**
 * Save-record step 7: reads the next 12-byte record header of the open file into the header buffer (+0x80).
 *
 * @return 0, or the request error + 100
 */
int saveRec_readNextHeader(void) {
    struct sMcState *state = saveRec_session;
    state->step = 7;
    return saveRec_offsetCardError(mcReq_startRead(saveRec_session, state->headerBuf, saveRec_getBlockSize(0, 1)));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/saverec", saveRec_addReadHeader);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

extern void fB9D0(int, int *, int *, char *) __asm__("saveRec_splitHeader");
/**
 * Save-record step 11: decrypts the record header just read, adds the record to the table (saveRec_appendTableEntry) and seeks
 * past its data to the next header.
 *
 * @return 0, the cipher or request error, or 5 when the table is full
 */
int saveRec_addReadHeader(void) {
    int x[2];
    int result;
    int recordKey, recordSize;
    x[1] = 0;
    saveRec_session->step = 11;
    result = saveRec_decrypt(saveRec_session->headerBuf, 0xC);
    if (result != 0) return result;
    fB9D0(saveRec_session->headerBuf, &x[0], &x[1], saveRec_session->recordCrc.b);
    recordSize = x[1];
    recordKey = x[0];
    result = saveRec_appendTableEntry(recordKey, recordSize, saveRec_session->recordCrc.b);
    if (saveRec_session->nextOffset == result) return 5;
    return saveRec_offsetCardError(mcReq_startSeek(saveRec_session, saveRec_session->nextOffset, 0));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_writeRecord);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

extern void fB958(int, int, int, char *) __asm__("saveRec_fillHeader");
extern int f9F00(struct sMcState *, int, int) __asm__("mcReq_startWrite");
/**
 * Save-record step 6: writes a record.
 *
 * Fills the header in front of the record buffer (+0x7C; 4 when its sentinel is gone) with the key, size and CRC,
 * encrypts the header and the data, and writes both (mcReq_startWrite).
 *
 * @return 0, the cipher error, or the request error + 100
 */
int saveRec_writeRecord(void) {
    int header;
    int result;
    saveRec_session->step = 6;
    header = saveRec_getHeader(saveRec_session->recordBuf, 1);
    if (header == 0) return 4;
    fB958(header, saveRec_session->recordKey, saveRec_session->recordSize, saveRec_session->recordCrc.b);
    result = saveRec_encrypt(header, 0xC);
    if (result != 0) return result;
    result = saveRec_encrypt(saveRec_session->recordBuf, saveRec_session->recordSize);
    if (result != 0) return result;
    result = saveRec_getBlockSize(saveRec_session->recordSize, 2);
    return saveRec_offsetCardError(f9F00(saveRec_session, header, result));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_readRecord);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

/**
 * Save-record step 10: reads a record's header and data into the header in front of the record buffer.
 *
 * @return 0, or the request error + 100
 */
int saveRec_readRecord(void) {
    struct sMcState *state = saveRec_session;
    int header;
    state->step = 10;
    header = saveRec_getHeader(state->recordBuf, 0);
    return saveRec_offsetCardError(mcReq_startRead(saveRec_session, header,
                                                   saveRec_getBlockSize(saveRec_session->recordSize, 1)));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_verifyRecord);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

typedef struct { int tag; int p; } P3FBFE0;
typedef struct { int a; int b; P3FBFE0 *p; } L3FBFE0;
extern void fB9D0(int, int *, int *, char *) __asm__("saveRec_splitHeader");
extern int fBB50(int, int, P3FBFE0 **) __asm__("saveRec_computeCrc");
extern int f5FC8(int, char *, int) __asm__("memcmp");
/**
 * Verifies a record just read: decrypts its header, checks the key (11) and size (110), decrypts the data and compares
 * its CRC-32 with the header's.
 *
 * @return 0 when the record is valid, 10 when the CRC differs, 11 or 110, or the cipher / CRC error
 */
int saveRec_verifyRecord(void) {
    L3FBFE0 x; int header; int result; int err = 10; int hh;
    x.p = 0; hh = saveRec_session->recordBuf; x.b = 0;
    saveRec_session->step = err;
    header = saveRec_getHeader(hh, 0);
    result = saveRec_decrypt(header, 0xC);
    if (result != 0) return result;
    fB9D0(header, &x.a, &x.b, saveRec_session->recordCrc.b);
    if (x.a != saveRec_session->recordKey) return 11;
    if (x.b != saveRec_session->recordSize) return 110;
    result = saveRec_decrypt(saveRec_session->recordBuf, x.b);
    if (result != 0) return result;
    result = fBB50(saveRec_session->recordBuf, saveRec_session->recordSize, &x.p);
    if (result != 0) return result;
    if (x.p->tag != 4) return 11;
    if (f5FC8(x.p->p, saveRec_session->recordCrc.b, 4) == 0) err = 0;
    return err;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_isOpen);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

/**
 * Returns whether the save-record manager saveRec_session is open.
 *
 * @return 1 when open
 */
int saveRec_isOpen(void) { return saveRec_session != 0; }
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/saverec", saveRec_open);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

/* the open parameters (names ours, from [U] below) */
typedef struct {
    int maxRecords;                     /* 0x00: record table size */
    int units;                          /* 0x04: the card unit list */
    int callbacks;                      /* 0x08: the 17 card callbacks */
    char *cipherKey;                    /* 0x0C */
    int cipherKeyLen;                   /* 0x10 */
    struct sMcIfA *cipher;              /* 0x14: may be 0 */
    int heap;                           /* 0x18 */
} P0E8;
extern int mcReq_open(int, int, int);
extern int func_003FB840c(int) __asm__("saveRec_offsetCrcError");
extern void *c0e8_6728(int, int, int) __asm__("TibExtMemAlloc");
/**
 * Opens the save-record manager.
 *
 * @p openParams holds: +0x0 the record limit, +0x4 the card unit list, +0x8 the 17 card callbacks, +0xC / +0x10 the cipher key
 * and its length, +0x14 the cipher interface (may be 0), +0x18 the heap. Opens the request layer (mcReq_open),
 * allocates the 172-byte state, starts the CRC interface and the cipher, copies the key, allocates the record table (16
 * bytes per record) and the 12-byte header buffer (+0x80). Likely bug: the header buffer is allocated from +0xA0 before
 * +0xA0 is set to the heap.
 *
 * @param openParams  the open parameters
 * @return 0; 1 when already open, 6 when an allocation fails, or a layer error offset by 100 / 200 / 300
 */
int saveRec_open(P0E8 *openParams) {
    int result;
    struct sMcIfA *cb;
    if (saveRec_isOpen() != 0) return 1;
    result = mcReq_open(openParams->units, openParams->callbacks, openParams->heap);
    if (result != 0) return saveRec_offsetCardError(result);
    saveRec_session = c0e8_6728(openParams->heap, 172, 4);
    if (saveRec_session == 0) return 6;
    mcReq_getCrcInterface(&saveRec_session->crcIface);
    result = saveRec_session->crcIface->start(openParams->heap);
    if (result != 0) return func_003FB840c(result);
    saveRec_session->cipher = cb = openParams->cipher;
    if (cb != 0) {
        int n;
        result = cb->start(openParams->heap);
        if (result != 0) return fB828(result);
        n = openParams->cipherKeyLen;
        saveRec_session->cipherKeyLen = n;
        saveRec_session->cipherKey = c0e8_6728(openParams->heap, n, 4);
        if (saveRec_session->cipherKey == 0) return 6;
        func_0041605C(saveRec_session->cipherKey, openParams->cipherKey, saveRec_session->cipherKeyLen);
    }
    saveRec_session->maxRecords = openParams->maxRecords;
    saveRec_session->numRecords = 0;
    saveRec_session->nextOffset = 0;
    saveRec_session->recordTable = c0e8_6728(openParams->heap, openParams->maxRecords << 4, 4);
    if (saveRec_session->recordTable == 0) return 6;
    result = saveRec_allocBuffer((char *)&saveRec_session->headerBuf, saveRec_session->heap, 0, 1);
    if (result != 0) return result;
    saveRec_session->headerBuf -= 0xC;
    saveRec_session->heap = openParams->heap;
    saveRec_session->justCreated = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_close);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

extern int saveRec_freeBuffer(int, int, int, int);

// 99.47: only $2/$3 swap between D ptr and q (f6C) in blocks 3,7 (target D in $2). tried decl order sweep, q vs int v, permuter 4min nothing. Names prefixed c260_ in file to avoid clashes
extern void c260_B9A0(int) __asm__("saveRec_restoreSentinel");
extern void c260_6760(int, void *, int, int) __asm__("TibExtMemFree");
extern int c260_B828(int) __asm__("saveRec_offsetCipherError");
extern int c260_B840(int) __asm__("saveRec_offsetCrcError");
extern int c260_B810(int, struct sMcState *) __asm__("saveRec_offsetCardError");
/**
 * Closes the save-record manager: frees the header buffer, the record table and the key, stops the cipher and the CRC
 * interface, closes the request layer (mcReq_close) and frees the state.
 *
 * @return 0; 2 when not open, or a layer error offset by 100 / 200 / 300
 */
int saveRec_close(void) {
    int result;
    int userBuf;
    struct sMcIfA *cipher;
    if (saveRec_isOpen() == 0) return 2;
    c260_B9A0(saveRec_session->headerBuf);
    userBuf = saveRec_session->headerBuf + 0xC;
    saveRec_session->headerBuf = userBuf;
    result = saveRec_freeBuffer(userBuf, saveRec_session->heap, 0, 1);
    if (result != 0) return result;
    c260_6760(saveRec_session->heap, saveRec_session->recordTable, saveRec_session->maxRecords * 16, 4);
    cipher = saveRec_session->cipher;
    saveRec_session->recordTable = 0;
    if (cipher != 0) {
        result = cipher->stop();
        if (result != 0) return c260_B828(result);
        c260_6760(saveRec_session->heap, saveRec_session->cipherKey, saveRec_session->cipherKeyLen, 4);
        saveRec_session->cipherKey = 0;
    }
    saveRec_session->cipher = 0;
    result = saveRec_session->crcIface->stop();
    if (result != 0) return c260_B840(result);
    saveRec_session->crcIface = 0;
    result = mcReq_close();
    if (result != 0) return c260_B810(result, saveRec_session);
    c260_6760(saveRec_session->heap, saveRec_session, 172, 4);
    saveRec_session = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_startCreate);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

/**
 * Starts creating a save (save-record operation 1, mcReq_startCreate).
 *
 * @param str  the save name
 * @param unitCode  card unit code, or -1 for any usable unit
 * @param searchDir  search direction
 * @return 0, or the request error + 100
 */
int saveRec_startCreate(char *str, int unitCode, int searchDir) {
    struct sMcState *state = saveRec_session;
    state->operation = 1;
    state->step = 1;
    return saveRec_offsetCardError(mcReq_startCreate(str, unitCode, searchDir));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_startDelete);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

/**
 * Starts deleting a save (save-record operation 2, mcReq_startDelete).
 *
 * @param str  the save name
 * @param unitCode  card unit code, or -1 for any usable unit
 * @param searchDir  search direction
 * @return 0, or the request error + 100
 */
int saveRec_startDelete(char *str, int unitCode, int searchDir) {
    struct sMcState *state = saveRec_session;
    state->operation = 2;
    state->step = 2;
    return saveRec_offsetCardError(mcReq_startDelete(str, unitCode, searchDir));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_startReopen);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

extern int fBD70(char *, int, int, int) __asm__("saveRec_beginOpen");
/**
 * Starts reopening a save from parameters kept from an earlier open (operation 5): copies them, opens the save by its
 * name (+0x48) on its unit (+0x4); when the headers have been read, the record table's CRC must equal the kept one
 * (+0x60).
 *
 * @param savedParams  the kept 100-byte save parameters
 * @return 0, or the request error + 100
 */
int saveRec_startReopen(struct sMcParams *savedParams) {
    saveRec_session->params = *savedParams;
    return fBD70(savedParams->name, savedParams->w[1], -1, 5);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/saverec", saveRec_startOpen);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Starts opening a save and reading its record table (save-record operation 4, saveRec_beginOpen).
 *
 * @param saveName  the save name
 * @param unitCode  card unit code, or -1 for any usable unit
 * @param searchDir  search direction
 * @return 0, or the request error + 100
 */
int saveRec_startOpen(int saveName, int unitCode, int searchDir) { return saveRec_beginOpen(saveName, unitCode, searchDir, 4); }
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_startClose);
#ifdef SKIP_ASM
// FAKEMATCH: `*&` store of params.crc through its address (the target reloads saveRec_session); plain form 94.26%.
// Byte-identical and behaves like the plain form; landed marked under the 2026-11-14 ruling (portable,
// behaviour-preserving steering only); replace it when an honest spelling matches.
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */
extern struct sMcState *saveRec_session;

extern int mcReq_startClose(struct sMcParams *);
extern int saveRec_offsetCardError(int);
extern void func_003FBBE0b(int *) __asm__("saveRec_computeTableCrc");
/**
 * Starts closing an open save (save-record operation 3): stores the record table's CRC in the caller's parameters
 * (+0x60) and the manager's, clears the table and closes the file (mcReq_startClose).
 *
 * @param x  the save parameters
 * @return 0, or the request error + 100
 */
int saveRec_startClose(struct sMcParams *x) {
    struct sMcState *state;
    func_003FBBE0b(&x->crc);
    /* stored through a pointer (*&), not as a plain field store: the target reloads saveRec_session after this store */
    *&saveRec_session->params.crc = x->crc;
    state = saveRec_session;
    state->operation = 3;
    state->step = 3;
    state->nextOffset = 0;
    state->numRecords = 0;
    return saveRec_offsetCardError(mcReq_startClose(x));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/saverec", saveRec_startWriteRecord);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

// (prototype from their definition at line 3805)

/* sMcParams as this function's callers pass it: 8-byte aligned (the copy into the manager uses doubleword loads). */
typedef struct {
    int w[18];                          /* 0x00 */
    char name[24];                      /* 0x48 */
    int crc;                            /* 0x60 */
} __attribute__((aligned(8))) sMcParamsAligned;
extern int fBB50w(int, int, sDigestBlock **) __asm__("saveRec_computeCrc");
/**
 * Starts writing a record to an open save (save-record operation 6).
 *
 * Copies the save parameters, computes the data's CRC and either updates the @p recordIndex-th record with key @p recordKey or appends a
 * new one at the end of the file; recomputes the table CRC into @p saveParams +0x60 and seeks to the record's offset.
 * saveRec_writeRecord then writes it. Quirk: when the CRC computation fails it reaches its end without a return value.
 *
 * @param saveParams  the open save's parameters
 * @param recordKey  record key
 * @param recordIndex  index among the records with that key
 * @param recordBuf  the record data (a buffer from saveRec_allocBuffer)
 * @param recordSize  data size
 * @return 0, or the request error + 100
 */
int saveRec_startWriteRecord(sMcParamsAligned *saveParams, int recordKey, int recordIndex, int recordBuf, int recordSize) {
    sDigestBlock *digestBlock[4];
    int writeOffset;
    int status;
    struct sMcEnt *k;
    digestBlock[0] = 0;
    saveRec_session->operation = 6;
    saveRec_session->step = 5;
    __builtin_memcpy(saveRec_session, saveParams, 100);
    saveRec_session->recordSize = recordSize;
    saveRec_session->recordBuf = recordBuf;
    saveRec_session->recordKey = recordKey;
    k = saveRec_findTableEntry(recordKey, recordIndex);
    status = fBB50w(saveRec_session->recordBuf, saveRec_session->recordSize, digestBlock);
    if (status == 0) {
        saveRec_session->recordCrc = *(struct sMcKey *)digestBlock[0]->digest;
        if (k == 0) {
            writeOffset = saveRec_session->nextOffset;
            saveRec_appendTableEntry(recordKey, saveRec_session->recordSize, &saveRec_session->recordCrc);
        } else {
            writeOffset = k->a;
            saveRec_setEntryCrc(recordKey, recordIndex, &saveRec_session->recordCrc);
        }
        saveRec_computeTableCrc(&saveParams->crc);
        return saveRec_offsetCardError(mcReq_startSeek(saveParams, writeOffset, 0));
    }
    return status;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_startReadRecord);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

// (prototype from their definition at line 3805)

int saveRec_startReadRecord_impl(struct sMcParams *src, int a, int b, int c, int d) __asm__("saveRec_startReadRecord");
/**
 * Starts reading a record of an open save (save-record operation 8): finds the @p recordIndex-th record with key @p recordKey and seeks
 * to it. saveRec_readRecord then reads it and saveRec_verifyRecord checks it.
 *
 * @param src  the open save's parameters
 * @param recordKey  record key
 * @param recordIndex  index among the records with that key
 * @param recordBuf  the destination (a buffer from saveRec_allocBuffer)
 * @param recordSize  expected data size
 * @return 0; 7 when there is no such record, 110 when its size differs, or the request error + 100
 */
int saveRec_startReadRecord_impl(struct sMcParams *src, int recordKey, int recordIndex, int recordBuf, int recordSize) {
    struct sMcState *state = saveRec_session;
    struct sMcEnt *entry;
    int readOffset;
    state->operation = 8;
    state->step = 5;
    state->params = *src;
    saveRec_session->recordBuf = recordBuf;
    saveRec_session->recordKey = recordKey;
    saveRec_session->recordSize = recordSize;
    entry = saveRec_findTableEntry(recordKey, recordIndex);
    if (entry == 0) return 7;
    if (recordSize != entry->b) return 110;
    readOffset = entry->a;
    saveRec_session->readOffset = readOffset;
    return saveRec_offsetCardError(mcReq_startSeek(src, readOffset, 0));
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_countRecords);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

/**
 * Counts the records with key @p key in the open save.
 *
 * @param saveParams  the save parameters (only checked for 0)
 * @param key  record key
 * @param out  receives the count
 * @return 0; 2 when the manager is not open, 4 for a 0 argument
 */
int saveRec_countRecords(int saveParams, int key, int *out) {
    struct sMcState *state;
    struct sMcEnt *entry, *end;
    if (!saveRec_isOpen()) return 2;
    if (saveParams == 0) return 4;
    if (out == 0) return 4;
    *out = 0;
    state = saveRec_session;
    end = state->recordTable + state->numRecords;
    entry = state->recordTable;
    for (; entry < end; entry++) {
        if (key == entry->key) *out = *out + 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_getRecordSize);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */
// (prototype from their definition at line 3805)

/**
 * Returns the size of the @p recordIndex-th record with key @p recordKey in the open save.
 *
 * @param saveParams  the save parameters (only checked for 0)
 * @param recordKey  record key
 * @param recordIndex  index among the records with that key
 * @param out  receives the size (0 when not found)
 * @return 0; 7 when not found, 2 when the manager is not open, 4 for a 0 argument
 */
int saveRec_getRecordSize(int saveParams, int recordKey, int recordIndex, int *out) {
    int err = 0;
    struct sMcEnt *entry;
    if (!saveRec_isOpen()) return 2;
    if (saveParams == 0) return 4;
    if (out == 0) return 4;
    *out = 0;
    entry = saveRec_findTableEntry(recordKey, recordIndex);
    if (entry) *out = entry->b;
    else err = 7;
    return err;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_copySaveParams);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

/**
 * Copies the open save's 100-byte parameters (request body and table CRC) to @p dst.
 *
 * @param dst  destination
 * @return 0, or 4 when @p dst is 0
 */
int saveRec_copySaveParams(struct sMcParams *dst) {
    if (dst == 0) return 4;
    *dst = saveRec_session->params;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_update);
#ifdef SKIP_ASM
/* saveRec_session: the memory-card session (0xAC bytes, allocated by saveRec_open). params is the caller's 0x64-byte
   block; recordTable points to numRecords entries; cipher / crcIface are the two driver interfaces. */

extern int saveRec_offsetCipherError(int);
extern void fCA40_B9A0(int) __asm__("saveRec_restoreSentinel");

/**
 * Polls the save-record manager and runs the next step of its operation.
 *
 * Polls the request layer (mcReq_update). Write: after the seek writes the record (saveRec_writeRecord); after the write
 * checks the count, decrypts the data back and recomputes the table CRC. Read: after the seek reads the record
 * (saveRec_readRecord); after the read checks the count and verifies it (saveRec_verifyRecord). Open / reopen: after the open seeks
 * to the start; then reads header after header (saveRec_readNextHeader, saveRec_addReadHeader) until the file or the table ends (a
 * just-created save has none), and finishes with the table CRC (reopen: 9 when it differs from the kept one). Other
 * operations finish when the request does.
 *
 * @param st  receives 1 while running, 2 when finished
 * @param res  the request's result word; receives the record size after a read or write
 * @return 0 or an error code (request errors + 100)
 */
int saveRec_update(int *st, int *res) {
    int cardResult;
    int key;

    if (saveRec_isOpen() == 0) return 2;
    if (st == 0) return 4;
    if (res == 0) return 4;
    cardResult = mcReq_update(st, res);
    if (st[0] == 0) {
        if (saveRec_session->operation != 0) return 8;
    }
    if (st[0] != 2) return saveRec_offsetCardError(cardResult);
    if (cardResult != 0 && saveRec_session->operation != 4 && saveRec_session->operation != 5)
        return saveRec_offsetCardError(cardResult);
    if (saveRec_session->operation == 1 && cardResult == 0) saveRec_session->justCreated = 1;
    if (saveRec_session->operation != 1 && saveRec_session->operation != 4) saveRec_session->justCreated = 0;
    if (saveRec_session->operation == 6) {
        if (saveRec_session->step == 5) {
            *st = 1;
            return saveRec_writeRecord();
        }
        if (saveRec_session->step == 6) {
            int header = saveRec_getHeader(saveRec_session->recordBuf, 0);
            int stepError;
            fCA40_B9A0(header);
            if (saveRec_getBlockSize(saveRec_session->recordSize, 2) != *res) return 110;
            *res = saveRec_session->recordSize;
            stepError = saveRec_decrypt(saveRec_session->recordBuf, saveRec_session->recordSize);
            if (stepError != 0) return saveRec_offsetCipherError(stepError);
            if (cardResult == 0) saveRec_computeTableCrc((struct sMcKey *)&saveRec_session->params.crc);
        }
    }
    if (saveRec_session->operation == 8) {
        if (saveRec_session->step == 5) {
            *st = 1;
            return saveRec_readRecord();
        }
        if (saveRec_session->step == 10) {
            int header = saveRec_getHeader(saveRec_session->recordBuf, 0);
            int stepError;
            if (saveRec_getBlockSize(saveRec_session->recordSize, 1) == *res) {
                *res = saveRec_session->recordSize;
                stepError = saveRec_verifyRecord();
            } else {
                stepError = 110;
            }
            fCA40_B9A0(header);
            return stepError;
        }
    }
    if (saveRec_session->operation == 4 || saveRec_session->operation == 5) {
        if (saveRec_session->step == 4) {
            if (cardResult != 0) {
                saveRec_session->justCreated = 0;
                return saveRec_offsetCardError(cardResult);
            }
            mcReq_copyRequestBody((char *)saveRec_session);
            *st = 1;
            return saveRec_seekToStart();
        }
        if (saveRec_session->step == 9) {
            if (cardResult != 0) {
                saveRec_session->justCreated = 0;
                return saveRec_offsetCardError(cardResult);
            }
            if ((unsigned char)saveRec_session->justCreated != 0) {
                saveRec_session->justCreated = 0;
                *st = 2;
                return 0;
            }
            saveRec_session->justCreated = 0;
            *st = 1;
            return saveRec_readNextHeader();
        }
        if (saveRec_session->step == 7) {
            if (cardResult != 0 && cardResult != 10) {
                saveRec_session->justCreated = 0;
                return saveRec_offsetCardError(cardResult);
            }
            if (cardResult == 10 || saveRec_session->numRecords == saveRec_session->maxRecords) {
                *st = 2;
                fCA40_B9A0(saveRec_session->headerBuf);
                saveRec_computeTableCrc((struct sMcKey *)&key);
                if (saveRec_session->operation == 5)
                    return memcmp(&key, &saveRec_session->params.crc, 4) != 0 ? 9 : 0;
                saveRec_session->params.crc = key;
                return 0;
            }
            *st = 1;
            return saveRec_addReadHeader();
        }
        if (cardResult == 0) {
            *st = 1;
            return saveRec_readNextHeader();
        }
    } else if (*st == 2) {
        saveRec_session->operation = 0;
        saveRec_session->step = 0;
    }
    return saveRec_offsetCardError(cardResult);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_setSaveDescription);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int saveRec_offsetCardError(int);
/**
 * Hands the save description to the request layer (mcReq_setSaveDescription).
 *
 * @param saveDesc  the 976-byte save description
 * @return 0; 2 when the manager is not open, or the request error + 100
 */
int saveRec_setSaveDescription(sMcSaveParam *saveDesc) {
    int result;
    if (saveRec_isOpen()) {
        result = saveRec_offsetCardError(mcReq_setSaveDescription((char *)saveDesc));
    } else {
        result = 2;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_allocBuffer);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern void *TibExtMemAlloc(int, int, int);
extern char str_TAG_SENTINELTAG_SENTINELTAG_SENTINEL[];
/**
 * Allocates a save-record buffer: @p size bytes plus a 12-byte header holding "TAG_SENTINEL", zeroed.
 *
 * @param out  receives the address just past the header
 * @param allocator  heap
 * @param size  data size
 * @param memType  memory type (saveRec_getMemTypeAlignment)
 * @return 0; 4 when @p out is 0, 6 when the allocation fails
 */
int saveRec_allocBuffer(char** out, int allocator, int size, int memType) {
    int allocInfo[2];
    int n;
    allocInfo[0] = 4;
    allocInfo[1] = 1;
    saveRec_getMemTypeAlignment(memType, allocInfo, &allocInfo[1]);
    n = saveRec_getBlockSize(size, memType);
    if (out == 0) {
        return 4;
    }
    *out = TibExtMemAlloc(allocator, n, allocInfo[0]);
    if (*out != 0) {
        memset(*out, 0, n);
        __builtin_memcpy(*out, str_TAG_SENTINELTAG_SENTINELTAG_SENTINEL, 12);
        *out += 12;
        return 0;
    }
    return 6;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_freeBuffer);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern void TibExtMemFree(int, char *, int, int);
/**
 * Frees a save-record buffer from saveRec_allocBuffer (header included).
 *
 * @param userPtr  the buffer
 * @param allocator  heap
 * @param size  data size
 * @param memType  memory type
 * @return 0, or 4 when @p userPtr is 0
 */
int saveRec_freeBuffer(int userPtr, int allocator, int size, int memType) {
    int allocInfo[2];
    int result;
    allocInfo[0] = 4;
    allocInfo[1] = 1;
    saveRec_getMemTypeAlignment(memType, allocInfo, &allocInfo[1]);
    result = saveRec_getBlockSize(size, memType);
    if (userPtr) {
        TibExtMemFree(allocator, (char *)(userPtr - 0xC), result, allocInfo[0]);
        result = 0;
    } else {
        result = 4;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/saverec", saveRec_getStoredSize);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Returns the stored size of a save record: @p size plus its 12-byte header (saveRec_getBlockSize, type 2).
 *
 * @param size  data size
 * @param out  receives the stored size
 * @return 0, or 4 when @p out is 0
 */
int saveRec_getStoredSize(int size, int *out) {
    int result;
    if (out) {
        *out = saveRec_getBlockSize(size, 2);
        result = 0;
    } else {
        result = 4;
    }
    return result;
}
#endif
