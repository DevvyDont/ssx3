#include "common.h"
#include "ealib/spch.h"

/* The marker SPCHI_initMagic holds while the driver is initialised (name ours): [U] SPCH_initDriver stores it last; the
   shutdown, the hook installers and the per-frame update test it. 0x01789A34 is 24681012 in decimal. */
#define SPEECH_INITIALISED_MARKER 24681012
/* A speech key (SPCH_makeKey packs one): a bank entry's id and the ids of the bank it belongs to. */
typedef struct SPCHKEY {
    unsigned short entryId;         /* 0x0 the entry's id (its first halfword) */
    unsigned char subId;            /* 0x2 the bank's sub id (SPCHBANKHDR::subId) */
    unsigned char bankId;           /* 0x3 the bank's id (SPCHBANKHDR::bankId) */
} SPCHKEY;

/* A speech bank's fixed header (SPCHI_registerBank registers banks). entryCount halfword entry offsets follow it (entry i
   lies entryOffsets[i] * 4 bytes from the bank), padded to 4 bytes, then usageCount usage bytes (SPCHI_resetBankUsage). */
typedef struct SPCHBANKHDR {
    unsigned short magic;           /* 0x00 3075 (0xC03): SPCHI_registerBank registers only such data */
    unsigned char pad02[6];
    unsigned char bankId;           /* 0x08 SPCHI_getBankIds; a key's byte 3 */
    unsigned char subId;            /* 0x09 SPCHI_getBankIds; a key's byte 2 */
    unsigned char pad0A[6];
    unsigned short entryCount;      /* 0x10 the entry offsets' count */
    unsigned char usageCount;       /* 0x12 the usage bytes' count */
    unsigned char pad13;
    unsigned short value14;         /* 0x14 SPCHI_getBankLengthLimit returns it (its meaning is not known) */
    unsigned short minPriority;     /* 0x16 SPCHI_pickRequest: in channel mode 1 a request below it is held back */
    unsigned short entryOffsets[1]; /* 0x18 */
} SPCHBANKHDR;

/* One of the 8 bank slots SPCHI_bankSlots (SPCHI_registerBank fills them, SPCHI_clearBanks clears them). */
typedef struct SPCHBANKSLOT {
    unsigned char *data;            /* the bank (SPCHBANKHDR first), 0 when the slot is free */
    unsigned int key;               /* the key (channel) it was registered under */
} SPCHBANKSLOT;

/* A speech table's header (the tables in the slot list SPCHI_tableSlots; SPCH_addTable adds them). */
typedef struct SPCHTABLEHDR {
    unsigned short id;              /* 0x0 SPCHI_findTableById / SPCHI_findTableBySubId match it */
    unsigned short subId;           /* 0x2 SPCHI_findTableBySubId */
    unsigned char flags;            /* 0x4 low 4 bits: the column count; 0x80: a random-subset table */
    unsigned char rowCount;         /* 0x5 */
    unsigned char historyLength;    /* 0x6 */
    unsigned char startScale;       /* 0x7 row starts are in units of (startScale + 1) * 256 (SPCHI_readRow) */
    unsigned short totalLength;     /* 0x8 the samples' total length, in those units */
    unsigned short entryCount;      /* 0xA SPCHI_isTableEntryInRange's range (0xFFFF: no limit) */
} SPCHTABLEHDR;

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_registerBank);
#ifdef SKIP_ASM
struct E_6498 { unsigned char *p; unsigned int x; };
extern struct E_6498 SPCHI_bankSlots_6498[] __asm__("SPCHI_bankSlots");

static __inline__ void clear_6498(ulong key) {
    int i, j;
    for (i = 0; i < 8; i++) {
        unsigned char *p = SPCHI_bankSlots_6498[i].p;
        if (p != 0 && SPCHI_bankSlots_6498[i].x == key) {
            unsigned char *q = p + (((*(unsigned short *)(p + 0x10) * 2 + 3) & 0xFFFFFFFC) + 0x18);
            for (j = 0; j < SPCHI_bankSlots_6498[i].p[0x12]; j++) {
                q[j] = 0xFF;
            }
        }
    }
}

int SPCHI_registerBank_6498(unsigned short *arg0, unsigned int arg1) __asm__("SPCHI_registerBank");
/**
 * Registers a speech bank in the first free of the 8 bank slots (SPCHI_bankSlots) under a key, unless one with the same ids
 * is already registered.
 *
 * Only data whose first halfword is 3075 (0xC03) is taken. Its two ids (bytes +0x8 and +0x9, read by SPCHI_getBankIds)
 * must not match a registered bank's. The slot gets the data and @p bankKey; then every bank registered under that key has
 * its usage bytes reset to 0xFF (the inlined SPCHI_resetBankUsage), even when no slot was free.
 *
 * @param bankData  the speech bank data
 * @param bankKey  the key (channel) it is registered under
 * @return 1 when registered, 0 otherwise
 */
int SPCHI_registerBank_6498(unsigned short *bankData, unsigned int bankKey) {
    int bankId, subId;
    int i;
    int ok = 0;
    if (*bankData == 3075) {
        SPCHI_getBankIds(bankData, &bankId, &subId);
        for (i = 0; i < 8; i++) {
            unsigned char *slotData = SPCHI_bankSlots_6498[i].p;
            if (slotData != 0 && slotData[9] == subId && slotData[8] == bankId) {
                goto out;
            }
        }
        for (i = 0; i < 8; i++) {
            if (SPCHI_bankSlots_6498[i].p == 0) {
                SPCHI_bankSlots_6498[i].p = (unsigned char *)bankData;
                SPCHI_bankSlots_6498[i].x = bankKey;
                ok = 1;
                break;
            }
        }
        clear_6498(bankKey);
    }
out:
    return ok;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_resetBankUsage);
#ifdef SKIP_ASM
extern SPCHBANKSLOT SPCHI_bankSlots_6618[] __asm__("SPCHI_bankSlots");

/**
 * Resets the usage bytes of every registered speech bank with a key: sets the +0x12 bytes that follow the bank's header
 * and its +0x10 halfword table (at ((+0x10 * 2 + 3) & ~3) + 0x18) to 0xFF.
 *
 * @param key  the key the banks were registered under
 */
void SPCHI_resetBankUsage(ulong key) {
    int i, j;
    for (i = 0; i < 8; i++) {
        unsigned char *bankData = SPCHI_bankSlots_6618[i].data;
        if (bankData != 0 && SPCHI_bankSlots_6618[i].key == key) {
            unsigned char *usage = bankData + (((((SPCHBANKHDR *)bankData)->entryCount * 2 + 3) & 0xFFFFFFFC) + 0x18);
            for (j = 0; j < SPCHI_bankSlots_6618[i].data[0x12]; j++) {
                usage[j] = 0xFF;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_registerBank);
#ifdef SKIP_ASM
int SPCHI_registerBank_66C0(void *arg0, unsigned int arg1) __asm__("SPCHI_registerBank");

/**
 * Registers a speech bank under key @p key (SPCHI_registerBank) when the key is below 8.
 *
 * @param data  the speech bank data
 * @param key  the key, 0..7
 * @return 1 when registered, 0 otherwise
 */
int SPCH_registerBank(void *data, unsigned int key) {
    int registered = 0;
    if (key < 8) {
        registered = SPCHI_registerBank_66C0(data, key);
    }
    return registered;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_unregisterBank);
#ifdef SKIP_ASM
/**
 * Unregisters the speech bank registered with this data and key: clears its slot in SPCHI_bankSlots.
 *
 * @param bankData  the speech bank data (0 does nothing)
 * @param bankKey  the key it was registered under
 * @return 1 when found, 0 otherwise
 */
int SPCH_unregisterBank(int bankData, int bankKey) {
    int i;
    if (bankData == 0) {
        return 0;
    }
    for (i = 0; i < 8; i++) {
        if (SPCHI_bankSlots[i * 2] == bankData && SPCHI_bankSlots[i * 2 + 1] == bankKey) {
            SPCHI_bankSlots[i * 2] = 0;
            return 1;
        }
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchinit", SPCH_registerBankKey0);
#ifdef SKIP_ASM
extern void SPCHI_registerBank(int, int);

/**
 * Registers a speech bank under key 0 (SPCHI_registerBank) and discards the result.
 *
 * @param data  the speech bank data
 */
void SPCH_registerBankKey0(int data) {
    SPCHI_registerBank(data, 0);
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_getCallbackBlock);
#ifdef SKIP_ASM
/**
 * Returns the speech driver's callback block SPCHI_callbackBlock (+0x8 is the time source; SPCH_Init stores TIMER_gettick
 * there).
 *
 * @return SPCHI_callbackBlock
 */
int *SPCH_getCallbackBlock(void) {
    return SPCHI_callbackBlock;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_getBufferSize);
#ifdef SKIP_ASM
/**
 * Returns a speech buffer size in bytes: @p sampleRate * @p bitsPerSample / 8 bytes per second, then / 10 for mode 1 or * 2 / 7 for
 * mode 2 (SPCH_Init asks for 22050 Hz, 16 bits, mode 1).
 *
 * @param sampleRate  the sample rate
 * @param bitsPerSample  the bits per sample
 * @param mode  0 one second, 1 a tenth, 2 two sevenths
 * @return the size in bytes
 */
int SPCH_getBufferSize(int sampleRate, int bitsPerSample, unsigned int mode) {
    int result = sampleRate * bitsPerSample / 8;
    switch (mode) {
    case 0:
        break;
    case 1:
        result = result / 10;
        break;
    case 2:
        result = result * 2 / 7;
        break;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_shutdown);
#ifdef SKIP_ASM
struct S_67F8 { int a; int b; int c; };
extern struct S_67F8 SPCHI_hooks_67F8 __asm__("SPCHI_hooks");

/**
 * Shuts the speech driver down when it is initialised (SPCHI_initMagic == 0x01789A34): clears the marker and the callback
 * block SPCHI_hooks, then SPCHI_clearTableList and SPCHI_clearBanks (clears the bank slots).
 */
void SPCH_shutdown(void) {
    if (SPCHI_initMagic == SPEECH_INITIALISED_MARKER) {
        SPCHI_initMagic = 0;
        SPCHI_hooks_67F8.a = 0;
        SPCHI_hooks_67F8.b = 0;
        SPCHI_hooks_67F8.c = 0;
        SPCHI_clearTableList();
        SPCHI_clearBanks();
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_initDriver);
#ifdef SKIP_ASM
struct S_6840 { int a; int b; int c; };
struct E_6840 { unsigned short h; int w; };
extern struct S_6840 SPCHI_hooks_6840 __asm__("SPCHI_hooks");
extern struct S_6840 SPCHI_callbackBlock_6840 __asm__("SPCHI_callbackBlock");
extern struct E_6840 SPCHI_channelLines_6840[] __asm__("SPCHI_channelLines");
extern int SPCHI_seed_6840 __asm__("SPCHI_seed");

/**
 * Initialises the speech driver: installs the play callback and buffers, resets every table and sets the initialised
 * marker.
 *
 * SPCHI_hooks gets @p playCallback as its first word (the rest cleared) and SPCHI_callbackBlock is cleared; SPCH_postRequestHook = SPCH_postRequest,
 * SPCHI_seed = @p seed, SPCHI_bufferSize = @p workBuf. SPCHI_seedRandom seeds its tables with @p seed, then SPCHI_resetPlayList,
 * SPCH_setClockOffset(0), the 8 words at SPCHI_channelModes, SPCHI_clearBanks (bank slots), the 8 entries of SPCHI_channelLines (0xFFFF, 0),
 * SPCHI_resetTableList and SPCHI_resetRequests are reset. Finally SPCHI_initMagic = 0x01789A34.
 *
 * @param playCallback  the play callback (SPCH_Init passes SPCH_StartSpeechCallback)
 * @param seed  the seed (SPCH_Init's "rNum")
 * @param workBuf  the work buffer from SPCH_getBufferSize
 * @return 1
 */
int SPCH_initDriver(int playCallback, int seed, int workBuf) {
    int i;
    int64_t j;
    SPCHI_hooks_6840.a = playCallback;
    SPCHI_hooks_6840.b = 0;
    SPCHI_hooks_6840.c = 0;
    SPCHI_callbackBlock_6840.a = 0;
    SPCHI_callbackBlock_6840.b = 0;
    SPCHI_callbackBlock_6840.c = 0;
    SPCH_postRequestHook = (void *)SPCH_postRequest;
    SPCHI_seed_6840 = seed;
    SPCHI_bufferSize = workBuf;
    SPCHI_seedRandom(seed);
    SPCHI_resetPlayList();
    SPCH_setClockOffset(0);
    for (i = 7; i >= 0; i--) {
        SPCHI_channelModes[i] = 0;
    }
    SPCHI_clearBanks();
    for (j = 0; j < 8; j++) {
        SPCHI_channelLines_6840[(int)j].h = 0xFFFF;
        SPCHI_channelLines_6840[(int)j].w = 0;
    }
    SPCHI_resetTableList();
    SPCHI_resetRequests();
    SPCHI_initMagic = SPEECH_INITIALISED_MARKER;
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_setTagHooks);
#ifdef SKIP_ASM
struct S_6940 { int pad0; int a; int b; };
extern struct S_6940 SPCHI_hooks_6940 __asm__("SPCHI_hooks");
/**
 * Installs the speech driver's two hooks, when it is initialised (SPCHI_initMagic == 0x01789A34): SPCHI_hooks +0x4, the
 * condition hook SPCHI_askTagConditions asks, and +0x8, the tag event hook SPCHI_reportEventTags and SPCHI_reportSlotTags call. No callers.
 *
 * @param x  the condition hook (+0x4)
 * @param y  the tag event hook (+0x8)
 */
void SPCH_setTagHooks(int x, int y) {
    if (SPCHI_initMagic == SPEECH_INITIALISED_MARKER) {
        SPCHI_hooks_6940.a = x;
        SPCHI_hooks_6940.b = y;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_setRetryHook);
#ifdef SKIP_ASM
extern int D_0044FFA0[];

/**
 * Installs the speech driver's retry hook D_0044FFA0 (SPCHI_hooks +0x10, called by SPCHI_buildRequest when a request builds
 * nothing) when the driver is initialised. No callers.
 *
 * @param hookFunc  the hook
 */
void SPCH_setRetryHook(int hookFunc) {
    if (SPCHI_initMagic == SPEECH_INITIALISED_MARKER) {
        D_0044FFA0[0] = hookFunc;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_setApproveHook);
#ifdef SKIP_ASM
extern int D_0044FF9C[];

/**
 * Installs the speech driver's approve hook D_0044FF9C (SPCHI_hooks +0xC, asked by SPCH_startNextRequest before a request plays)
 * when the driver is initialised. No callers.
 *
 * @param hookFunc  the hook
 */
void SPCH_setApproveHook(int hookFunc) {
    if (SPCHI_initMagic == SPEECH_INITIALISED_MARKER) {
        D_0044FF9C[0] = hookFunc;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_resetChannelLines);
#ifdef SKIP_ASM
struct E_69A8 { unsigned short h; int w; };
extern struct E_69A8 SPCHI_channelLines_69A8[] __asm__("SPCHI_channelLines");

/**
 * Resets the 8 speech channel entries of SPCHI_channelLines: id 0xFFFF and word 0.
 */
void SPCHI_resetChannelLines(void) {
    int64_t i;
    for (i = 0; i < 8; i++) {
        SPCHI_channelLines_69A8[(int)i].h = 0xFFFF;
        SPCHI_channelLines_69A8[(int)i].w = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_addTable);
#ifdef SKIP_ASM
extern unsigned char **SPCHI_tableSlots_69F0 __asm__("SPCHI_tableSlots");
extern int SPCHI_tableSlotCount_69F0 __asm__("SPCHI_tableSlotCount");
extern unsigned int SPCHI_seed_69F0 __asm__("SPCHI_seed");

static inline int findfree_69F0(void) {
    int i, idx;

    idx = -1;
    for (i = 0; i < SPCHI_tableSlotCount_69F0; i++) {
        if (SPCHI_tableSlots_69F0[i] == 0) {
            idx = i;
            break;
        }
    }
    return idx;
}

static inline unsigned char *tail_69F0(unsigned char *s) {
    int n = s[4] & 0xF;
    return s + ((s[5] * (n + 2) + 0xF) & 0x3FFC) + n * 4;
}

/**
 * Adds a speech table (bank) to the driver's table list (SPCHI_tableSlots, SPCHI_tableSlotCount slots); returns its slot or -1.
 *
 * A table with a history (byte +0x6) is refused while its history area is in use (position byte not 0 or an entry not
 * 0xFF). It goes into the first free slot; a table with the random-subset flag (0x80 in +0x4) first gets the rows of
 * subset (seed SPCHI_seed % subset count) marked in its row bitmask (the inlined SPCHI_markRandomSubset). The table layout: +0x4
 * low nibble column count, +0x5 row count, rows of count + 2 bytes and 4 bytes per column, then the subset count and
 * bitmask, then the history.
 *
 * @param shp  the speech table
 * @return the slot, or -1 (no list, no free slot or history in use)
 */
int SPCH_addTable(unsigned char *shp) {
    int ret;
    int i, j, w, extra, subsetCount, cnt, bit;
    unsigned char *history, *subsetArea;
    unsigned int subsetIndex, start, end, byte;

    ret = -1;
    if (SPCHI_tableSlots_69F0 != 0) {
        if (shp[6] != 0) {
            extra = 0;
            history = tail_69F0(shp);
            if (shp[4] & 0x80) {
                extra = (shp[5] + 7) / 8 + 1;
            }
            history += extra;
            if (*history != 0) {
                goto out;
            }
            for (i = 0; i < shp[6]; i++) {
                if (history[i + 1] != 0xFF) {
                    goto out;
                }
            }
        }
        ret = findfree_69F0();
        if (ret >= 0) {
            if (shp[4] & 0x80) {
                subsetArea = tail_69F0(shp);
                w = shp[5];
                subsetCount = *subsetArea;
                if (subsetCount > 0) {
                    subsetIndex = SPCHI_seed_69F0 % subsetCount;
                    start = subsetIndex * w / subsetCount;
                    end = (subsetIndex + 1) * w / subsetCount;
                    bit = start & 7;
                    byte = (start >> 3) + 1;
                    cnt = end - start;
                    for (j = 0; j < cnt; j++) {
                        subsetArea[byte] |= 1 << bit;
                        bit++;
                        if (bit == 8) {
                            bit = 0;
                            byte++;
                        }
                    }
                }
            }
            SPCHI_tableSlots_69F0[ret] = shp;
        }
    }
out:
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_setSeed);
#ifdef SKIP_ASM
extern unsigned char **SPCHI_tableSlots_6BC0 __asm__("SPCHI_tableSlots");
extern int SPCHI_tableSlotCount_6BC0 __asm__("SPCHI_tableSlotCount");
extern int SPCHI_seed_6BC0 __asm__("SPCHI_seed");
void SPCHI_markRandomSubset(unsigned char *p);

/**
 * Sets the speech driver's seed (SPCHI_seed) and re-draws the random subset of every registered random-subset table.
 *
 * For tables with flag 0x80 (+0x4) SPCHI_clearRandomSubset clears the row bitmask and SPCHI_markRandomSubset marks the new subset. Does
 * nothing when the driver is not initialised (SPCHI_initMagic == 0).
 *
 * @param seed  the new seed
 */
void SPCH_setSeed(int seed) {
    int i;
    unsigned char *table;
    if (SPCHI_initMagic != 0) {
        SPCHI_seed_6BC0 = seed;
        if (SPCHI_tableSlots_6BC0 != 0) {
            for (i = 0; i < SPCHI_tableSlotCount_6BC0; i++) {
                table = SPCHI_tableSlots_6BC0[i];
                if (table != 0 && (table[4] & 0x80)) {
                    SPCHI_clearRandomSubset(table);
                    SPCHI_markRandomSubset(table);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_getTableListSize);
#ifdef SKIP_ASM
/**
 * Returns the memory a speech table list of @p slotCount slots needs: 4 bytes each (SPCH_Init asks for 500).
 *
 * @param slotCount  the number of slots
 * @return the size in bytes
 */
int SPCH_getTableListSize(int slotCount) {
    return slotCount * 4;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_initTableList);
#ifdef SKIP_ASM
extern int *SPCHI_tableSlots_6C60 __asm__("SPCHI_tableSlots");
extern int SPCHI_tableSlotCount_6C60 __asm__("SPCHI_tableSlotCount");

/**
 * Sets up the speech table list: SPCHI_tableSlotCount = @p slotCount slots at @p slotMem (SPCHI_tableSlots), all cleared.
 *
 * @param slotCount  the number of slots
 * @param slotMem  the slot memory (SPCH_getTableListSize bytes), or 0
 */
void SPCH_initTableList(int slotCount, int *slotMem) {
    int i;

    SPCHI_tableSlotCount_6C60 = slotCount;
    SPCHI_tableSlots_6C60 = slotMem;
    if (slotMem != 0) {
        for (i = 0; i < SPCHI_tableSlotCount_6C60; i++) {
            SPCHI_tableSlots_6C60[i] = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_removeTable);
#ifdef SKIP_ASM
extern int *SPCHI_tableSlots_6CA0 __asm__("SPCHI_tableSlots");

/**
 * Clears slot @p slot of the speech table list (the cSpeechBank destructor's release). No range check.
 *
 * @param slot  the slot
 */
void SPCH_removeTable(int slot) {
    if (SPCHI_tableSlots_6CA0 != 0) {
        SPCHI_tableSlots_6CA0[slot] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_getTable);
#ifdef SKIP_ASM
extern int *SPCHI_tableSlots_6CC0 __asm__("SPCHI_tableSlots");

/**
 * Returns the speech table in slot @p slot, or 0 when the driver is not initialised or has no list. No range check.
 *
 * @param slot  the slot
 * @return the table, or 0
 */
int SPCH_getTable(int slot) {
    int table = 0;
    if (SPCHI_initMagic == SPEECH_INITIALISED_MARKER && SPCHI_tableSlots_6CC0 != 0) {
        table = SPCHI_tableSlots_6CC0[slot];
    }
    return table;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_isTableEntryInRange);
#ifdef SKIP_ASM
extern SPCHTABLEHDR **SPCHI_tableSlots_6CF8 __asm__("SPCHI_tableSlots");

/**
 * Returns whether @p entryIndex is below the entry count (halfword +0xA) of the speech table in slot @p slot; 0 when the
 * count is 0xFFFF, the slot is negative or there is no list.
 *
 * @param slot  the slot
 * @param entryIndex  the entry index to check
 * @return 1 when in range, else 0
 */
int SPCHI_isTableEntryInRange(int slot, unsigned int entryIndex) {
    int inRange = 0;
    unsigned short *countPtr;

    if (SPCHI_tableSlots_6CF8 != 0 && slot >= 0) {
        countPtr = &SPCHI_tableSlots_6CF8[slot]->entryCount;
        if (*countPtr != 0xFFFF) {
            inRange = entryIndex < *countPtr;
        }
    }
    return inRange;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_clearTableList);
#ifdef SKIP_ASM
extern int SPCHI_tableSlots;
extern int SPCHI_tableSlotCount;

/**
 * Forgets the speech table list (SPCHI_tableSlots and its count SPCHI_tableSlotCount cleared). Used by SPCH_shutdown at shutdown.
 */
void SPCHI_clearTableList(void) {
    SPCHI_tableSlots = 0;
    SPCHI_tableSlotCount = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_resetTableList);
#ifdef SKIP_ASM
/**
 * Forgets the speech table list (SPCHI_tableSlots and its count SPCHI_tableSlotCount cleared); the same body as SPCHI_clearTableList, used by
 * SPCH_initDriver at init.
 */
void SPCHI_resetTableList(void) {
    SPCHI_tableSlots = 0;
    SPCHI_tableSlotCount = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_findTableById);
#ifdef SKIP_ASM
extern unsigned short **SPCHI_tableSlots_6D50 __asm__("SPCHI_tableSlots");
extern int SPCHI_tableSlotCount_6D50 __asm__("SPCHI_tableSlotCount");

/**
 * Returns the slot of the first registered speech table whose id (first halfword) is @p tableId, or -1.
 *
 * @param tableId  the table id
 * @return the slot, or -1
 */
int SPCHI_findTableById(unsigned short tableId) {
    unsigned short **slotPtr;
    short i;

    slotPtr = SPCHI_tableSlots_6D50;
    if (slotPtr != 0) {
        for (i = 0; i < SPCHI_tableSlotCount_6D50; i++) {
            if (*slotPtr != 0 && **slotPtr == tableId) {
                return i;
            }
            slotPtr++;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_findTableBySubId);
#ifdef SKIP_ASM
extern unsigned short **SPCHI_tableSlots_6DB8 __asm__("SPCHI_tableSlots");
extern int SPCHI_tableSlotCount_6DB8 __asm__("SPCHI_tableSlotCount");

/**
 * Returns the slot of the registered speech table whose two first halfwords are @p tableId and @p subId, or -1.
 *
 * @param tableId  the table id
 * @param subId  the second halfword (a sub id)
 * @return the slot, or -1
 */
int SPCHI_findTableBySubId(unsigned short tableId, unsigned short subId) {
    short i;
    unsigned short *table;

    if (SPCHI_tableSlots_6DB8 != 0) {
        for (i = 0; i < SPCHI_tableSlotCount_6DB8; i++) {
            table = SPCHI_tableSlots_6DB8[i];
            if (table != 0 && table[0] == tableId && table[1] == subId) {
                return i;
            }
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_getHistoryRecency);
#ifdef SKIP_ASM
/**
 * Returns how recently a speech table picked @p key: 1 for the latest entry of its history ring, 2 the one before, ...;
 * 0 when it is not in the history or the table keeps none (byte +0x6).
 *
 * @param node  the speech table
 * @param key  the row it picked
 * @return the recency, 0 when absent
 */
int SPCHI_getHistoryRecency(unsigned char *node, int key) {
    int cnt = node[6];
    int recency = 0;
    if (cnt > 0) {
        unsigned char flags = node[4];
        int off = 0;
        unsigned char w = node[5];
        int colCount = flags & 0xF;
        unsigned char *rowsEnd, *history;
        int i, j;
        rowsEnd = node + ((w * (colCount + 2) + 0xF) & 0x3FFC) + colCount * 4;
        if (flags & 0x80)
            off = (w + 7) / 8 + 1;
        history = rowsEnd + off;
        i = 0;
        j = *history;
        history++;
        j -= 1;
        do {
            if (j <= -1)
                j = cnt - 1;
            if (history[j] == key) {
                recency = i + 1;
                break;
            }
            i += 1;
            j -= 1;
        } while (i < cnt);
    }
    return recency;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_recordHistory);
#ifdef SKIP_ASM
/**
 * Records @p key in a speech table's history ring (length byte +0x6; position byte, then the entries) and advances the
 * position, wrapping at the length. Tables without a history are left alone.
 *
 * @param node  the speech table
 * @param key  the row just picked
 */
void SPCHI_recordHistory(unsigned char *node, int key) {
    int colCount;
    int maskBytes;
    unsigned char *rowsEnd;
    unsigned char *history;
    unsigned char flags;
    unsigned char rowCount;
    unsigned char histLen;
    unsigned char pos;

    histLen = node[6];
    maskBytes = 0;
    if (histLen != 0) {
        flags = node[4];
        rowCount = node[5];
        colCount = flags & 0xF;
        rowsEnd = node + (((rowCount * (colCount + 2)) + 0xF) & 0x3FFC) + colCount * 4;
        if (flags & 0x80) {
            maskBytes = (rowCount + 7) / 8 + 1;
        }
        history = rowsEnd + maskBytes;
        pos = *history;
        if (pos < histLen) {
            history[pos + 1] = key;
        }
        pos++;
        if (pos >= node[6]) pos = 0;
        *history = pos;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_markRandomSubset);
#ifdef SKIP_ASM
extern unsigned int SPCHI_seed_6F80 __asm__("SPCHI_seed");

/**
 * Marks a random-subset speech table's current subset in its row bitmask.
 *
 * With c the subset count (first byte after the rows), subset r = seed SPCHI_seed % c covers rows r * rows / c up to (r
 * + 1) * rows / c, whose bits are set. Nothing when c is 0.
 *
 * @param shp  the speech table
 */
void SPCHI_markRandomSubset(unsigned char *shp) {
    int j, w, subsetCount, cnt, bit;
    unsigned char *subsetArea;
    unsigned int subsetIndex, start, end, byte;
    int n = shp[4] & 0xF;

    subsetArea = shp + ((shp[5] * (n + 2) + 0xF) & 0x3FFC) + n * 4;
    w = shp[5];
    subsetCount = *subsetArea;
    if (subsetCount > 0) {
        subsetIndex = SPCHI_seed_6F80 % subsetCount;
        start = subsetIndex * w / subsetCount;
        end = (subsetIndex + 1) * w / subsetCount;
        bit = start & 7;
        byte = (start >> 3) + 1;
        cnt = end - start;
        for (j = 0; j < cnt; j++) {
            subsetArea[byte] |= 1 << bit;
            bit++;
            if (bit == 8) {
                bit = 0;
                byte++;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_clearRandomSubset);
#ifdef SKIP_ASM
/**
 * Clears a random-subset speech table's row bitmask, when its subset count is not 0.
 *
 * @param node  the speech table
 */
void SPCHI_clearRandomSubset(unsigned char *node) {
    int n = node[4] & 0xF;
    int rowCount = node[5];
    unsigned char *rowsEnd = node + ((rowCount * (n + 2) + 0xF) & 0x3FFC) + n * 4;
    if (*rowsEnd != 0) {
        int cnt = (rowCount + 7) / 8;
        if (cnt != 0) {
            int i = 1;
            do {
                rowsEnd[i] = 0;
                i++;
            } while (i <= cnt);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_findFreeTableSlot);
#ifdef SKIP_ASM
extern int *SPCHI_tableSlots_4824 __asm__("SPCHI_tableSlots");
extern int SPCHI_tableSlotCount_4828 __asm__("SPCHI_tableSlotCount");

/**
 * Returns the first free slot of the speech table list, or -1.
 *
 * @return the slot, or -1
 */
int SPCHI_findFreeTableSlot(void) {
    int i;
    int freeSlot = -1;

    for (i = 0; i < SPCHI_tableSlotCount_4828; i++) {
        if (SPCHI_tableSlots_4824[i] == 0) {
            freeSlot = i;
            break;
        }
    }
    return freeSlot;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_findBankEntry);
#ifdef SKIP_ASM
extern SPCHBANKSLOT SPCHI_bankSlots_7110[] __asm__("SPCHI_bankSlots");

static __inline__ unsigned short *lookup_7110(unsigned char *base, unsigned short id) {
    unsigned short n = *(unsigned short *)(base + 0x10);
    int j;
    for (j = 0; j < n; j++) {
        unsigned short *r = (unsigned short *)(base + ((unsigned short *)(base + 0x18))[j] * 4);
        if (*r == id) {
            return r;
        }
    }
    return 0;
}

/**
 * Finds a speech event's entry in the speech bank registered for its ids: returns the entry or 0.
 *
 * @p eventKey holds the entry id (halfword +0x0) and the bank ids (+0x2 and +0x3, compared with bank bytes +0x9 and +0x8).
 * The first of the 8 bank slots (SPCHI_bankSlots) that matches is searched: its entries (count +0x10, word offsets at +0x18)
 * are compared on their first halfword.
 *
 * @param eventKey  the 4-byte key {entry id, bank ids}
 * @return the bank entry, or 0
 */
unsigned short *SPCHI_findBankEntry(SPCHKEY *eventKey) {
    SPCHBANKSLOT *res;
    SPCHBANKSLOT *bankSlot = SPCHI_bankSlots_7110;
    unsigned short *ret = 0;
    SPCHBANKSLOT **pres = &res;
    int found = 0;
    int i = 0;
    do {
        unsigned char *bankData = bankSlot->data;
        if (bankData != 0 && bankData[9] == eventKey->subId && bankData[8] == eventKey->bankId) {
            *pres = bankSlot;
            found = 1;
            goto done;
        }
        i++;
        bankSlot++;
    } while (i < 8);
done:
    if (found) {
        ret = lookup_7110(res->data, eventKey->entryId);
    }
    return ret;
}
#endif
