#include "common.h"
#include "ealib/spch.h"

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

/* An id list {count, ids} (SPCHI_clearIdList clears one; SPCHI_pickRequest / SPCHI_isInIdList search one). */
typedef struct SPCHIDLIST {
    int count;
    unsigned short *ids;
} SPCHIDLIST;

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_getBankRegKey);
#ifdef SKIP_ASM
extern SPCHBANKSLOT SPCHI_bankSlots_82B0[] __asm__("SPCHI_bankSlots");

/**
 * Looks up the key the speech bank for a speech key was registered under (SPCHI_registerBank's key).
 *
 * The bank is the first of the 8 bank slots (SPCHI_bankSlots) whose ids (+0x9, +0x8) match key bytes 2 and 3.
 *
 * @param speechKey  the 4-byte speech key
 * @param regKeyOut  receives the bank's registration key when found
 * @return 1 when found, else 0
 */
int SPCHI_getBankRegKey(SPCHKEY *speechKey, int *regKeyOut) {
    SPCHBANKSLOT *res;
    SPCHBANKSLOT *bankSlot = SPCHI_bankSlots_82B0;
    int ret = 0;
    SPCHBANKSLOT **pres = &res;
    int found = 0;
    int i = 0;
    do {
        unsigned char *bankData = bankSlot->data;
        if (bankData != 0 && bankData[9] == speechKey->subId && bankData[8] == speechKey->bankId) {
            *pres = bankSlot;
            found = 1;
            goto done;
        }
        i++;
        bankSlot++;
    } while (i < 8);
done:
    if (found) {
        ret = 1;
        *regKeyOut = res->key;
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_clearBanks);
#ifdef SKIP_ASM
/**
 * Clears the 8 speech bank slots (SPCHI_bankSlots: data and key).
 */
void SPCHI_clearBanks(void) {
    int *var_2;
    int var_3;

    var_3 = 7;
    var_2 = SPCHI_bankSlots;
    do {
        var_2[0] = 0;
        var_3 -= 1;
        var_2[1] = 0;
        var_2 += 2;
    } while (var_3 >= 0);
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_getBankLengthLimit);
#ifdef SKIP_ASM
extern SPCHBANKSLOT SPCHI_bankSlots_82B0[] __asm__("SPCHI_bankSlots");

/**
 * Returns halfword +0x14 of the speech bank registered for a speech key (matched as in SPCHI_getBankRegKey), or 0.
 *
 * @param speechKey  the 4-byte speech key
 * @return the bank's +0x14 value, 0 when no bank matches
 */
unsigned short SPCHI_getBankLengthLimit(SPCHKEY *speechKey) {
    SPCHBANKSLOT *res;
    SPCHBANKSLOT *bankSlot = SPCHI_bankSlots_82B0;
    unsigned short ret = 0;
    SPCHBANKSLOT **pres = &res;
    int found = 0;
    int i = 0;
    do {
        unsigned char *bankData = bankSlot->data;
        if (bankData != 0 && bankData[9] == speechKey->subId && bankData[8] == speechKey->bankId) {
            *pres = bankSlot;
            found = 1;
            goto done;
        }
        i++;
        bankSlot++;
    } while (i < 8);
done:
    if (found) {
        ret = ((SPCHBANKHDR *)res->data)->value14;
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_getBankSubId);
#ifdef SKIP_ASM
extern SPCHBANKSLOT SPCHI_bankSlots_82B0[] __asm__("SPCHI_bankSlots");

/**
 * Looks up the sub id (+0x9) of the speech bank registered for a speech key (matched as in SPCHI_getBankRegKey).
 *
 * @param speechKey  the 4-byte speech key
 * @param subIdOut  receives the bank's +0x9 byte when found
 * @return 1 when found, else 0
 */
int SPCHI_getBankSubId(SPCHKEY *speechKey, int *subIdOut) {
    SPCHBANKSLOT *res;
    SPCHBANKSLOT *bankSlot = SPCHI_bankSlots_82B0;
    int ret = 0;
    SPCHBANKSLOT **pres = &res;
    int found = 0;
    int i = 0;
    do {
        unsigned char *bankData = bankSlot->data;
        if (bankData != 0 && bankData[9] == speechKey->subId && bankData[8] == speechKey->bankId) {
            *pres = bankSlot;
            found = 1;
            goto done;
        }
        i++;
        bankSlot++;
    } while (i < 8);
done:
    if (found) {
        ret = 1;
        *subIdOut = res->data[9];
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_getBankUsage);
#ifdef SKIP_ASM
extern SPCHBANKSLOT SPCHI_bankSlots_83B8[] __asm__("SPCHI_bankSlots");

/**
 * Looks up the usage bytes of the speech bank registered for a speech key (the area SPCHI_resetBankUsage resets).
 *
 * @param speechKey  the 4-byte speech key
 * @param usageOut  receives the bank's usage area when found
 * @return 1 when found, else 0
 */
int SPCHI_getBankUsage(SPCHKEY *speechKey, unsigned char **usageOut) {
    SPCHBANKSLOT *res;
    SPCHBANKSLOT *bankSlot = SPCHI_bankSlots_83B8;
    int ret = 0;
    SPCHBANKSLOT **pres = &res;
    int found = 0;
    int i = 0;
    do {
        unsigned char *bankData = bankSlot->data;
        if (bankData != 0 && bankData[9] == speechKey->subId && bankData[8] == speechKey->bankId) {
            *pres = bankSlot;
            found = 1;
            goto done;
        }
        i++;
        bankSlot++;
    } while (i < 8);
done:
    if (found) {
        unsigned char *bankBase = res->data;
        ret = 1;
        *usageOut = bankBase + (((((SPCHBANKHDR *)bankBase)->entryCount * 2 + 3) & 0xFFFFFFFC) + 0x18);
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_findEntryInBank);
#ifdef SKIP_ASM
/**
 * Returns the entry of a speech bank whose first halfword is @p key, or 0. The entries are reached through the word
 * offsets at +0x18 (count +0x10). The same search is inlined in SPCHI_findBankEntry.
 *
 * @param header  the speech bank data
 * @param key  the entry id
 * @return the entry, or 0
 */
unsigned short *SPCHI_findEntryInBank(void *header, int key) {
    int var_7;
    unsigned short *var_2;
    unsigned short *var_6;
    unsigned short temp_8;

    temp_8 = ((SPCHBANKHDR *)header)->entryCount;
    var_7 = 0;
    if (temp_8 != 0) {
        var_6 = header + 0x18;
loop_2:
        var_2 = header + (*var_6 * 4);
        var_7 += 1;
        if (*var_2 != key) {
            var_6 += 1;
            if (var_7 >= (int) temp_8) {
                goto block_4;
            }
            goto loop_2;
        }
    } else {
block_4:
        var_2 = 0;
    }
    return var_2;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_findBankSlot);
#ifdef SKIP_ASM
extern SPCHBANKSLOT SPCHI_bankSlots_84A0[] __asm__("SPCHI_bankSlots");

/**
 * Finds the speech bank slot (SPCHI_bankSlots) for a speech key: the first whose ids (+0x9, +0x8) match key bytes 2 and 3.
 * The same search is inlined in SPCHI_findBankEntry and its siblings.
 *
 * @param speechKey  the 4-byte speech key
 * @param pres  receives the slot when found
 * @return 1 when found, else 0
 */
int SPCHI_findBankSlot(SPCHKEY *speechKey, SPCHBANKSLOT **pres) {
    SPCHBANKSLOT *bankSlot = SPCHI_bankSlots_84A0;
    int found = 0;
    int i = 0;
    do {
        unsigned char *bankData = bankSlot->data;
        if (bankData != 0 && bankData[9] == speechKey->subId && bankData[8] == speechKey->bankId) {
            *pres = bankSlot;
            found = 1;
            goto done;
        }
        i++;
        bankSlot++;
    } while (i < 8);
done:
    return found;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_hasLatestRequest);
#ifdef SKIP_ASM
struct S_8500 { unsigned int z[8]; unsigned int a[8]; unsigned int b[8]; };
extern struct S_8500 SPCHI_requestState_8500 __asm__("SPCHI_requestState");
/**
 * Returns whether speech channel @p i has both request words (+0x20 and +0x40 [channel]) set, the test SPCH_playLatestRequest
 * makes before it plays the latest request.
 *
 * @param i  the channel
 * @return 1 when both are valid indices (below 16), else 0
 */
int SPCHI_hasLatestRequest(int i) {
    int valid = SPCHI_requestState_8500.a[i] < 0x10;
    if (SPCHI_requestState_8500.b[i] >= 0x10) valid = 0;
    return valid;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_clearIdList);
#ifdef SKIP_ASM
/**
 * Clears an id list {count, ids} as SPCHI_pickRequest takes it.
 *
 * @param idList  the list
 */
void SPCHI_clearIdList(SPCHIDLIST *idList) {
    idList->count = 0;
    idList->ids = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_isInIdList);
#ifdef SKIP_ASM
/**
 * Returns whether the low halfword of @p wantedId is in an id list {count, ids}: the test SPCHI_pickRequest inlines.
 *
 * @param wantedId  the id
 * @param list  the list
 * @return 1 when present, else 0
 */
int SPCHI_isInIdList(int wantedId, SPCHIDLIST *list) {
    unsigned key = wantedId & 0xFFFF;
    int i;
    int found = 0;
    for (i = 0; i < list->count; i++) {
        if (list->ids[i] == key) {
            found = 1;
            break;
        }
    }
    return found;
}
#endif
