#include "common.h"
#include "ealib/ealib.h"
#include "ealib/spch.h"
#include "ealib/spchi.h"

// The speech library's start and end, its banks and its tables.

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_registerBank);
#ifdef SKIP_ASM
// SPCHI_resetBankUsage, inline.
static __inline__ void clearUsage(ulong key) {
    int i, j;

    for (i = 0; i < kSPCH_MAXBANKS; i++) {
        SPCHBANKHDR *bank = SPCHI_bankSlots[i].data;
        if (bank != 0 && SPCHI_bankSlots[i].key == key) {
            unsigned char *usage = SPCHBANK_USAGE(bank);
            for (j = 0; j < SPCHI_bankSlots[i].data->usageCount; j++) {
                usage[j] = 0xFF;
            }
        }
    }
}

// Registers a speech bank in the first free of the 8 bank slots (SPCHI_bankSlots) under a key, unless one with the
// same ids is already registered.
int SPCHI_registerBank(void *data, unsigned int key) {
    SPCHBANKHDR *bank = data;
    int bankId, subId;
    int i;
    int ok = 0;

    if (bank->magic == kSPCH_BANKMAGIC) {
        SPCHI_getBankIds(bank, &bankId, &subId);
        for (i = 0; i < kSPCH_MAXBANKS; i++) {
            SPCHBANKHDR *other = SPCHI_bankSlots[i].data;
            if (other != 0 && other->subId == subId && other->bankId == bankId) {
                goto out;
            }
        }
        for (i = 0; i < kSPCH_MAXBANKS; i++) {
            if (SPCHI_bankSlots[i].data == 0) {
                SPCHI_bankSlots[i].data = bank;
                SPCHI_bankSlots[i].key = key;
                ok = 1;
                break;
            }
        }
        clearUsage(key);
    }
out:
    return ok;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_resetBankUsage);
#ifdef SKIP_ASM
void SPCHI_resetBankUsage(ulong key) {
    int i, j;

    for (i = 0; i < kSPCH_MAXBANKS; i++) {
        SPCHBANKHDR *bank = SPCHI_bankSlots[i].data;
        if (bank != 0 && SPCHI_bankSlots[i].key == key) {
            unsigned char *usage = SPCHBANK_USAGE(bank);
            for (j = 0; j < SPCHI_bankSlots[i].data->usageCount; j++) {
                usage[j] = 0xFF;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_registerBank);
#ifdef SKIP_ASM
// Registers a speech bank under key key (SPCHI_registerBank) when the key is below 8.
int SPCH_registerBank(void *data, unsigned int key) {
    int registered = 0;
    if (key < 8) {
        registered = SPCHI_registerBank(data, key);
    }
    return registered;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_unregisterBank);
#ifdef SKIP_ASM
// Unregisters the speech bank registered with this data and key: clears its slot in SPCHI_bankSlots.
int SPCH_unregisterBank(void *bankData, unsigned int bankKey) {
    int i;
    if (bankData == 0) {
        return 0;
    }
    for (i = 0; i < 8; i++) {
        if (SPCHI_bankSlots[i].data == bankData && SPCHI_bankSlots[i].key == bankKey) {
            SPCHI_bankSlots[i].data = 0;
            return 1;
        }
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchinit", SPCH_registerBankKey0);
#ifdef SKIP_ASM
// Registers a speech bank under key 0 (SPCHI_registerBank) and discards the result.
void SPCH_registerBankKey0(void *data) {
    SPCHI_registerBank(data, 0);
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_getCallbackBlock);
#ifdef SKIP_ASM
// Returns the speech driver's callback block SPCHI_callbackBlock.
SPCHCALLBACKS *SPCH_getCallbackBlock(void) {
    return &SPCHI_callbackBlock;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_getBufferSize);
#ifdef SKIP_ASM
// Returns a speech buffer size in bytes: sampleRate * bitsPerSample / 8 bytes per second, then / 10 for mode 1 or * 2
// / 7 for mode 2 (SPCH_Init asks for 22050 Hz, 16 bits, mode 1).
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
// Shuts the speech driver down when it is initialised: clears the marker and the callback block SPCHI_hooks, then
// SPCHI_clearTableList and SPCHI_clearBanks (clears the bank slots).
void SPCH_shutdown(void) {
    if (SPCHI_initMagic == kSPCH_INITMAGIC) {
        SPCHI_initMagic = 0;
        SPCHI_hooks.play = 0;
        SPCHI_hooks.askTag = 0;
        SPCHI_hooks.reportTag = 0;
        SPCHI_clearTableList();
        SPCHI_clearBanks();
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_initDriver);
#ifdef SKIP_ASM
// Initialises the speech driver: installs the play callback and buffers, resets every table and sets the initialised
// marker.
int SPCH_initDriver(int (*playCallback)(SPCHLINE *), int seed, int bufferSize) {
    int i;
    int64_t j;
    SPCHI_hooks.play = playCallback;
    SPCHI_hooks.askTag = 0;
    SPCHI_hooks.reportTag = 0;
    SPCHI_callbackBlock.unk_00 = 0;
    SPCHI_callbackBlock.unk_04 = 0;
    SPCHI_callbackBlock.getClock = 0;
    SPCH_postRequestHook = SPCH_postRequest;
    SPCHI_seed = seed;
    SPCHI_bufferSize = bufferSize;
    SPCHI_seedRandom(seed);
    SPCHI_resetPlayList();
    SPCH_setClockOffset(0);
    for (i = 7; i >= 0; i--) {
        SPCHI_channelModes[i] = 0;
    }
    SPCHI_clearBanks();
    for (j = 0; j < 8; j++) {
        SPCHI_channelLines[(int)j].line.entryId = 0xFFFF;
        SPCHI_channelLines[(int)j].repeatCount = 0;
    }
    SPCHI_resetTableList();
    SPCHI_resetRequests();
    SPCHI_initMagic = kSPCH_INITMAGIC;
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_setTagHooks);
#ifdef SKIP_ASM
// Nothing calls it.
void SPCH_setTagHooks(int (*askTag)(SPCHKEY *, int, int, int), void (*reportTag)(SPCHKEY *, int, int, int)) {
    if (SPCHI_initMagic == kSPCH_INITMAGIC) {
        SPCHI_hooks.askTag = askTag;
        SPCHI_hooks.reportTag = reportTag;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_setRetryHook);
#ifdef SKIP_ASM
// Nothing calls it.
void SPCH_setRetryHook(int (*retry)(int, SPCHARGS *)) {
    if (SPCHI_initMagic == kSPCH_INITMAGIC) {
        SPCHI_hooks.retry = retry;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_setApproveHook);
#ifdef SKIP_ASM
// Nothing calls it.
void SPCH_setApproveHook(int (*approve)(SPCHKEY *)) {
    if (SPCHI_initMagic == kSPCH_INITMAGIC) {
        SPCHI_hooks.approve = approve;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_resetChannelLines);
#ifdef SKIP_ASM
// Resets the 8 speech channel entries of SPCHI_channelLines: id 0xFFFF and word 0.
void SPCHI_resetChannelLines(void) {
    int64_t i;
    for (i = 0; i < 8; i++) {
        SPCHI_channelLines[(int)i].line.entryId = 0xFFFF;
        SPCHI_channelLines[(int)i].repeatCount = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_addTable);
#ifdef SKIP_ASM
static inline int findFreeSlot(void) {
    int i, idx;

    idx = -1;
    for (i = 0; i < SPCHI_tableSlotCount; i++) {
        if (SPCHI_tableSlots[i] == 0) {
            idx = i;
            break;
        }
    }
    return idx;
}

static inline unsigned char *behindRows(SPCHTABLE *s) {
    int n = SPCHTABLE_COLUMNS(s);
    return SPCHTABLE_TAIL(s, s->rowCount, n);
}

// Adds a speech table (bank) to the driver's table list (SPCHI_tableSlots, SPCHI_tableSlotCount slots); returns its
// slot or -1.
int SPCH_addTable(unsigned char *data) {
    SPCHTABLE *table = (SPCHTABLE *)data;
    int ret;
    int i, j, w, extra, subsetCount, cnt, bit;
    unsigned char *history, *subsetArea;
    unsigned int subsetIndex, start, end, byte;

    ret = -1;
    if (SPCHI_tableSlots != 0) {
        if (table->historyLength != 0) {
            extra = 0;
            history = behindRows(table);
            if (table->flags & kSPCHTABLE_SUBSET) {
                extra = (table->rowCount + 7) / 8 + 1;
            }
            history += extra;
            if (*history != 0) {
                goto out;
            }
            for (i = 0; i < table->historyLength; i++) {
                if (history[i + 1] != 0xFF) {
                    goto out;
                }
            }
        }
        ret = findFreeSlot();
        if (ret >= 0) {
            if (table->flags & kSPCHTABLE_SUBSET) {
                subsetArea = behindRows(table);
                w = table->rowCount;
                subsetCount = *subsetArea;
                if (subsetCount > 0) {
                    subsetIndex = (unsigned int)SPCHI_seed % subsetCount;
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
            SPCHI_tableSlots[ret] = table;
        }
    }
out:
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_setSeed);
#ifdef SKIP_ASM
// Sets the speech driver's seed (SPCHI_seed) and re-draws the random subset of every registered random-subset table.
void SPCH_setSeed(int seed) {
    int i;
    SPCHTABLE *table;
    if (SPCHI_initMagic != 0) {
        SPCHI_seed = seed;
        if (SPCHI_tableSlots != 0) {
            for (i = 0; i < SPCHI_tableSlotCount; i++) {
                table = SPCHI_tableSlots[i];
                if (table != 0 && (table->flags & kSPCHTABLE_SUBSET)) {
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
// Returns the memory a speech table list of slotCount slots needs: 4 bytes each (SPCH_Init asks for 500).
int SPCH_getTableListSize(int slotCount) {
    return slotCount * 4;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_initTableList);
#ifdef SKIP_ASM
// Sets up the speech table list: SPCHI_tableSlotCount = slotCount slots at slotMem (SPCHI_tableSlots), all cleared.
void SPCH_initTableList(int slotCount, void *slotMem) {
    int i;

    SPCHI_tableSlotCount = slotCount;
    SPCHI_tableSlots = slotMem;
    if (slotMem != 0) {
        for (i = 0; i < SPCHI_tableSlotCount; i++) {
            SPCHI_tableSlots[i] = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_removeTable);
#ifdef SKIP_ASM
// Clears slot slot of the speech table list (the cSpeechBank destructor's release).
void SPCH_removeTable(int slot) {
    if (SPCHI_tableSlots != 0) {
        SPCHI_tableSlots[slot] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCH_getTable);
#ifdef SKIP_ASM
// Returns the speech table in slot slot, or 0 when the driver is not initialised or has no list.
SPCHTABLE *SPCH_getTable(int slot) {
    SPCHTABLE *table = 0;
    if (SPCHI_initMagic == kSPCH_INITMAGIC && SPCHI_tableSlots != 0) {
        table = SPCHI_tableSlots[slot];
    }
    return table;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_isTableEntryInRange);
#ifdef SKIP_ASM
// Returns whether entryIndex is below the entry count of the speech table in slot slot; 0 when the count is 0xFFFF,
// the slot is negative or there is no list.
int SPCHI_isTableEntryInRange(int slot, unsigned int entryIndex) {
    int inRange = 0;
    unsigned short *countPtr;

    if (SPCHI_tableSlots != 0 && slot >= 0) {
        countPtr = &SPCHI_tableSlots[slot]->entryCount;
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
// Forgets the speech table list (SPCHI_tableSlots and its count SPCHI_tableSlotCount cleared).
void SPCHI_clearTableList(void) {
    SPCHI_tableSlots = 0;
    SPCHI_tableSlotCount = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_resetTableList);
#ifdef SKIP_ASM
// Forgets the speech table list (SPCHI_tableSlots and its count SPCHI_tableSlotCount cleared); the same body as
// SPCHI_clearTableList, used by SPCH_initDriver at init.
void SPCHI_resetTableList(void) {
    SPCHI_tableSlots = 0;
    SPCHI_tableSlotCount = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_findTableById);
#ifdef SKIP_ASM
// Returns the slot of the first registered speech table whose id (first halfword) is tableId, or -1.
int SPCHI_findTableById(unsigned short tableId) {
    SPCHTABLE **slotPtr;
    short i;

    slotPtr = SPCHI_tableSlots;
    if (slotPtr != 0) {
        for (i = 0; i < SPCHI_tableSlotCount; i++) {
            if (*slotPtr != 0 && (*slotPtr)->id == tableId) {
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
// Returns the slot of the registered speech table whose two first halfwords are tableId and subId, or -1.
int SPCHI_findTableBySubId(unsigned short tableId, unsigned short subId) {
    short i;
    SPCHTABLE *table;

    if (SPCHI_tableSlots != 0) {
        for (i = 0; i < SPCHI_tableSlotCount; i++) {
            table = SPCHI_tableSlots[i];
            if (table != 0 && table->id == tableId && table->subId == subId) {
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
// Returns how recently a speech table picked key: 1 for the latest entry of its history ring, 2 the one before, ...;
// 0 when it is not in the history or the table keeps none.
int SPCHI_getHistoryRecency(SPCHTABLE *table, int row) {
    int cnt = table->historyLength;
    int recency = 0;
    if (cnt > 0) {
        unsigned char flags = table->flags;
        int off = 0;
        unsigned char w = table->rowCount;
        int colCount = flags & 0xF;
        unsigned char *rowsEnd, *history;
        int i, j;
        rowsEnd = SPCHTABLE_TAIL(table, w, colCount);
        if (flags & kSPCHTABLE_SUBSET)
            off = (w + 7) / 8 + 1;
        history = rowsEnd + off;
        i = 0;
        j = *history;
        history++;
        j -= 1;
        do {
            if (j <= -1)
                j = cnt - 1;
            if (history[j] == row) {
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
// Records key in a speech table's history ring and advances the position, wrapping at the length.
void SPCHI_recordHistory(SPCHTABLE *table, int row) {
    int colCount;
    int maskBytes;
    unsigned char *rowsEnd;
    unsigned char *history;
    unsigned char flags;
    unsigned char rowCount;
    unsigned char histLen;
    unsigned char pos;

    histLen = table->historyLength;
    maskBytes = 0;
    if (histLen != 0) {
        flags = table->flags;
        rowCount = table->rowCount;
        colCount = flags & 0xF;
        rowsEnd = SPCHTABLE_TAIL(table, rowCount, colCount);
        if (flags & kSPCHTABLE_SUBSET) {
            maskBytes = (rowCount + 7) / 8 + 1;
        }
        history = rowsEnd + maskBytes;
        pos = *history;
        if (pos < histLen) {
            history[pos + 1] = row;
        }
        pos++;
        if (pos >= table->historyLength) pos = 0;
        *history = pos;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchinit", SPCHI_markRandomSubset);
#ifdef SKIP_ASM
// Marks a random-subset speech table's current subset in its row bitmask.
void SPCHI_markRandomSubset(SPCHTABLE *table) {
    int j, w, subsetCount, cnt, bit;
    unsigned char *subsetArea;
    unsigned int subsetIndex, start, end, byte;
    int n = SPCHTABLE_COLUMNS(table);

    subsetArea = SPCHTABLE_TAIL(table, table->rowCount, n);
    w = table->rowCount;
    subsetCount = *subsetArea;
    if (subsetCount > 0) {
        subsetIndex = (unsigned int)SPCHI_seed % subsetCount;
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
// Clears a random-subset speech table's row bitmask, when its subset count is not 0.
void SPCHI_clearRandomSubset(SPCHTABLE *table) {
    int n = SPCHTABLE_COLUMNS(table);
    int rowCount = table->rowCount;
    unsigned char *rowsEnd = SPCHTABLE_TAIL(table, rowCount, n);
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
// Returns the first free slot of the speech table list, or -1.
int SPCHI_findFreeTableSlot(void) {
    int i;
    int freeSlot = -1;

    for (i = 0; i < SPCHI_tableSlotCount; i++) {
        if (SPCHI_tableSlots[i] == 0) {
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
static __inline__ SPCHEVENT *findEvent(SPCHBANKHDR *bank, unsigned short id) {
    unsigned short n = bank->entryCount;
    int j;

    for (j = 0; j < n; j++) {
        SPCHEVENT *event = (SPCHEVENT *)((unsigned char *)bank + bank->entryOffsets[j] * 4);
        if (event->id == id) {
            return event;
        }
    }
    return 0;
}

// Finds a speech event's entry in the speech bank registered for its ids: returns the entry or 0. eventKey holds the
// entry id and the bank ids.
SPCHEVENT *SPCHI_findBankEntry(SPCHKEY *speechKey) {
    SPCHBANKSLOT *res;
    SPCHBANKSLOT *bankSlot = SPCHI_bankSlots;
    SPCHEVENT *ret = 0;
    SPCHBANKSLOT **pres = &res;
    int found = 0;
    int i = 0;
    do {
        SPCHBANKHDR *bankData = bankSlot->data;
        if (bankData != 0 && bankData->subId == speechKey->subId && bankData->bankId == speechKey->bankId) {
            *pres = bankSlot;
            found = 1;
            goto done;
        }
        i++;
        bankSlot++;
    } while (i < 8);
done:
    if (found) {
        ret = findEvent(res->data, speechKey->entryId);
    }
    return ret;
}
#endif
