#include "common.h"
#include "ealib/ealib.h"
#include "ealib/spch.h"
#include "ealib/spchi.h"

// Looking up banks and lists of ids.

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_getBankRegKey);
#ifdef SKIP_ASM
// Looks up the key the speech bank for a speech key was registered under (SPCHI_registerBank's key).
int SPCHI_getBankRegKey(SPCHKEY *speechKey, int *regKeyOut) {
    SPCHBANKSLOT *res;
    SPCHBANKSLOT *bankSlot = SPCHI_bankSlots;
    int ret = 0;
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
        ret = 1;
        *regKeyOut = res->key;
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_clearBanks);
#ifdef SKIP_ASM
// Clears the 8 speech bank slots (SPCHI_bankSlots: data and key).
void SPCHI_clearBanks(void) {
    SPCHBANKSLOT *slot;
    int i;

    i = 7;
    slot = SPCHI_bankSlots;
    do {
        slot->data = 0;
        i -= 1;
        slot->key = 0;
        slot++;
    } while (i >= 0);
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_getBankLengthLimit);
#ifdef SKIP_ASM
unsigned short SPCHI_getBankLengthLimit(SPCHKEY *speechKey) {
    SPCHBANKSLOT *res;
    SPCHBANKSLOT *bankSlot = SPCHI_bankSlots;
    unsigned short ret = 0;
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
        ret = res->data->lengthLimit;
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_getBankSubId);
#ifdef SKIP_ASM
// Looks up the sub id of the speech bank registered for a speech key (matched as in SPCHI_getBankRegKey).
int SPCHI_getBankSubId(SPCHKEY *speechKey, int *subIdOut) {
    SPCHBANKSLOT *res;
    SPCHBANKSLOT *bankSlot = SPCHI_bankSlots;
    int ret = 0;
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
        ret = 1;
        *subIdOut = res->data->subId;
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_getBankUsage);
#ifdef SKIP_ASM
// Looks up the usage bytes of the speech bank registered for a speech key (the area SPCHI_resetBankUsage resets).
int SPCHI_getBankUsage(SPCHKEY *speechKey, unsigned char **usageOut) {
    SPCHBANKSLOT *res;
    SPCHBANKSLOT *bankSlot = SPCHI_bankSlots;
    int ret = 0;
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
        SPCHBANKHDR *bankBase = res->data;
        ret = 1;
        *usageOut = SPCHBANK_USAGE(bankBase);
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_findEntryInBank);
#ifdef SKIP_ASM
// Returns the entry of a speech bank whose first halfword is key, or 0.
SPCHEVENT *SPCHI_findEntryInBank(SPCHBANKHDR *bank, int id) {
    unsigned short n = bank->entryCount;
    int i;

    for (i = 0; i < n; i++) {
        SPCHEVENT *event = (SPCHEVENT *)((int *)bank + bank->entryOffsets[i]);
        if (event->id == id) {
            return event;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_findBankSlot);
#ifdef SKIP_ASM
// Finds the speech bank slot (SPCHI_bankSlots) for a speech key: the first whose ids match key bytes 2 and 3.
int SPCHI_findBankSlot(SPCHKEY *speechKey, SPCHBANKSLOT **pres) {
    SPCHBANKSLOT *bankSlot = SPCHI_bankSlots;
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
    return found;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_hasLatestRequest);
#ifdef SKIP_ASM
// Returns whether speech channel i has both request words set, the test SPCH_playLatestRequest makes before it plays
// the latest request.
int SPCHI_hasLatestRequest(int i) {
    int valid = (unsigned int)SPCHI_requestState.head[i] < kSPCH_MAXREQUESTS;
    if ((unsigned int)SPCHI_requestState.latest[i] >= kSPCH_MAXREQUESTS) valid = 0;
    return valid;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_clearIdList);
#ifdef SKIP_ASM
// Clears an id list {count, ids} as SPCHI_pickRequest takes it.
void SPCHI_clearIdList(SPCHIDLIST *idList) {
    idList->count = 0;
    idList->ids = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchbank", SPCHI_isInIdList);
#ifdef SKIP_ASM
// Returns whether the low halfword of wantedId is in an id list {count, ids}: the test SPCHI_pickRequest inlines.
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
