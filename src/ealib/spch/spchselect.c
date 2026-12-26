#include "common.h"
#include "ealib/ealib.h"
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

/* A bank entry: one speech event (the bank's entry offsets lead to it). variantCount halfword variant offsets follow
   the header (variant i lies variantOffsets[i] * 4 bytes from the entry), padded to 4 bytes; then tagCount 3-byte tag
   entries {tag id, argument index, type} and constraintCount 3-byte constraints, each list padded to 4 bytes. With
   flag 0x8 a further halfword table follows (SPCHI_pickNextRequest), and with flag 0x10 the follow-up list {count,
       ids}. */
typedef struct SPCHEVENT {
    unsigned short id;              /* 0x0 a key's entryId */
    unsigned short lifetime;        /* 0x2 ticks a queued request lives (0: no limit) */
    unsigned short priority;        /* 0x4 */
    unsigned char variantCount;     /* 0x6 */
    unsigned char counts;           /* 0x7 SPCH_TAG_COUNT / SPCH_CONSTRAINT_COUNT */
    signed char maxRepeat;          /* 0x8 plays in a row allowed (SPCHI_canRepeatEntry; 0 or less: no limit) */
    signed char mode;               /* 0x9 100: a newer request flags the channel's queue (SPCHI_pruneChannelQueue) */
    unsigned char flags;            /* 0xA 0x1 held below the bank's minimum, 0x4 never pruned, 0x8 / 0x10 above */
    unsigned char pad0B;
    unsigned short variantOffsets[1]; /* 0xC */
} SPCHEVENT;

/* SPCHEVENT::counts holds the tag count in its low nibble and the constraint count in its high one (signed). */
#define SPCH_TAG_COUNT(counts) ((counts) & 0xF)
/* A bank entry's tag entry (SPCHI_reportEventTags, SPCHI_askTagConditions) or constraint (SPCHI_checkConstraints). */
typedef struct SPCHTAG {
    unsigned char id;               /* the tag id */
    unsigned char argIndex;         /* the request argument it reads */
    unsigned char type;
} SPCHTAG;

/* A tag entry widened to words, the copy the tag readers make of one. */
typedef struct SPCHTAGWORDS {
    int id;
    int argIndex;
    int type;
} SPCHTAGWORDS;

/* A request's 20 argument words, as SPCH_postRequest posts them: word 0 is the request's key, words 1 to 19 its
   arguments (the tags' argument indices pick them). */
typedef union SPCHARGS {
    SPCHKEY key;
    int words[20];
} SPCHARGS;

/* A queued speech request, one of 16 in the request state SPCHI_requestState (from +0x64). A request can chain continuation
   records (next), which carry continuation != 0. */
typedef struct SPCHREQUEST {
    unsigned int time;              /* 0x00 the tick it was queued */
    unsigned short seq;             /* 0x04 its sequence number */
    unsigned char active;           /* 0x06 */
    unsigned char channel;          /* 0x07 */
    short continuation;             /* 0x08 */
    short next;                     /* 0x0A the next chained record, -1 for none */
    SPCHEVENT *event;               /* 0x0C the bank entry it plays */
    SPCHARGS args;                  /* 0x10 */
} SPCHREQUEST;

/* The request state SPCHI_requestState (SPCHI_resetRequests resets it). */
typedef struct SPCHREQSTATE {
    int queued[8];                  /* 0x000 the chain heads queued per channel */
    int head[8];                    /* 0x020 per channel: a request index, -1 for none (SPCH_playLatestRequest) */
    int latest[8];                  /* 0x040 per channel: the latest request's index, -1 for none */
    int newerFlagged;               /* 0x060 SPCHI_pruneChannelQueue: a newer mode-100 request waits on the channel */
    SPCHREQUEST requests[16];       /* 0x064 */
} SPCHREQSTATE;

/* A speech table row as SPCHI_readRow reads it. */
struct sShapeInfo { int len; int start; int n; unsigned char col[4]; };

/* A phrase slot's selection: its table slot, candidates (start, len in the set's row list) and chosen candidate. */
struct sSel { short x; short y; unsigned char start; unsigned char len; unsigned char cur; unsigned char flag; };

/* A phrase's selection: one sSel per slot, the slot count, and the shared candidate row list. */
struct sSelSet { struct sSel ent[12]; unsigned char n; unsigned char ntbl; unsigned char tbl[200]; };

/* A phrase template (a bank entry's variant): +0x4 holds its kind (low 2 bits) and slot count (>> 2); the slot list
   (word offsets of the slots' conditions) starts at +0x8. */
/* numVars / varOffset (names ours): [U] SPCHI_checkVariables clears numVars variable words that start varOffset words after
   the slot list; SPCHI_findFittingCombination / SPCHI_chooseRows test numVars. */
struct sLayer {
    char pad[4];
    unsigned char cnt;
    unsigned char numVars;
    unsigned char varOffset;
    char pad7;
    unsigned char list[1];
};

/* A slot's condition: its table reference {id, argument index, kind} and up to 4 column rules. */
struct sCond {
    unsigned short id; unsigned char idx; unsigned char mode; signed char n; char pad5[3];
    unsigned char a[8]; unsigned char b[4]; unsigned int m[4];
};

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

#ifdef SKIP_ASM
extern SPCHTABLEHDR **SPCHI_tableSlots_6CF8 __asm__("SPCHI_tableSlots");
int SPCHI_isTableEntryInRange(int slot, unsigned int entryIndex);
extern unsigned short **SPCHI_tableSlots_6D50 __asm__("SPCHI_tableSlots");
extern int SPCHI_tableSlotCount_6D50 __asm__("SPCHI_tableSlotCount");
int SPCHI_findTableById(unsigned short tableId);
extern unsigned short **SPCHI_tableSlots_6DB8 __asm__("SPCHI_tableSlots");
extern int SPCHI_tableSlotCount_6DB8 __asm__("SPCHI_tableSlotCount");
int SPCHI_findTableBySubId(unsigned short tableId, unsigned short subId);
extern int SPCHI_clockOffset;
extern SPCHBANKSLOT SPCHI_bankSlots_82B0[] __asm__("SPCHI_bankSlots");
int SPCHI_getBankSubId(SPCHKEY *speechKey, int *subIdOut);
extern SPCHBANKSLOT SPCHI_bankSlots_83B8[] __asm__("SPCHI_bankSlots");
int SPCHI_getBankUsage(SPCHKEY *speechKey, unsigned char **usageOut);
/* shape table, SPCHI_tableSlotCount entries */
/* regKey (SPCHI_getBankRegKey), tableSubId (the table's subId) and bankSubId (SPCHI_getBankSubId): names ours, from use */
struct sFF90Msg { int id; int start; int len; SPCHKEY k; int regKey; int tableSubId; int bankSubId; };

struct sFF90 {
    int (*play)(struct sFF90Msg *);                 /* SPCHI_sendPhraseLines (name ours: the play callback) */
    int (*f04)(unsigned char *, int, int, int);     /* SPCHI_askTagConditions */
    void (*f08)(void *, int, int, int);             /* SPCHI_reportSlotTags, SPCHI_reportEventTags */
    int (*f0C)(SPCHKEY *);                     /* SPCH_startNextRequest */
    int (*f10)(int, void *);                        /* SPCHI_buildRequest */
    int f14;
};

/* A play list line (SPCHI_playListState +0xC, 0x30 of them): its speech table slot, repeat index and row. */
struct sPlayLine { short x; short idx; unsigned short y; short d; };
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_getBankIds);
#ifdef SKIP_ASM
/**
 * Reads a speech bank's two ids: bytes +0x8 and +0x9.
 *
 * @param data  the speech bank data
 * @param bankIdOut  receives the bank id (+0x8)
 * @param subIdOut  receives the sub id (+0x9)
 */
void SPCHI_getBankIds(void *data, int *bankIdOut, int *subIdOut) {
    *bankIdOut = ((SPCHBANKHDR *)data)->bankId;
    *subIdOut = ((SPCHBANKHDR *)data)->subId;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCH_setClockOffset);
#ifdef SKIP_ASM
/**
 * Sets the speech clock offset SPCHI_clockOffset, added to the time source when SPCHI_pickRequest ages requests.
 *
 * @param timeOffset  the offset
 */
void SPCH_setClockOffset(int timeOffset) {
    SPCHI_clockOffset = timeOffset;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_getOptionWeight);
#ifdef SKIP_ASM
/**
 * Returns an option's weight from its first byte: the low 5 bits times the scale SPCHI_weightScaleTable [top 3 bits] (as in
 * SPCHI_orderOptionsByWeight).
 *
 * @param weightByte  the option's first byte
 * @return the weight
 */
unsigned int SPCHI_getOptionWeight(unsigned int weightByte) {
    weightByte &= 0xFF;
    return (weightByte & 0x1F) * SPCHI_weightScaleTable[weightByte >> 5];
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_hasPlayList);
#ifdef SKIP_ASM
struct S_A3F0 { int a; int b; int c; };
extern struct S_A3F0 SPCHI_playListState_A3F0 __asm__("SPCHI_playListState");
/**
 * Returns whether the speech play list belongs to channel @p x and holds phrases.
 *
 * @param x  the channel
 * @return 1 when it has phrases for @p x, else 0
 */
int SPCHI_hasPlayList(int x) {
    int pending = 0;
    if (SPCHI_playListState_A3F0.a == x)
        pending = SPCHI_playListState_A3F0.b > 0;
    return pending;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_buildRequest);
#ifdef SKIP_ASM
struct G_A418 { int pad[4]; int (*cb)(int, void *); };
extern struct G_A418 SPCHI_hooks_A418 __asm__("SPCHI_hooks");
extern SPCHREQSTATE SPCHI_requestState_A418 __asm__("SPCHI_requestState");
extern int func_003D9FB0_A418(SPCHARGS *) __asm__("func_003D9FB0");

/**
 * Builds speech request @p idx into the play list (func_003D9FB0); returns the result, negative results as 0.
 *
 * When nothing gets built and the retry hook (SPCHI_hooks +0x10, installed by SPCH_setRetryHook) is set, the hook is called
 * with attempt 0, 1, ... and the request's argument words, and each non-negative answer is followed by another build,
 * while nothing is built and the hook returns more than 0.
 *
 * @param idx  the request record
 * @return the build result, at least 0
 */
int SPCHI_buildRequest(int idx) {
    SPCHARGS *reqArgs = &SPCHI_requestState_A418.requests[idx].args;
    int result;
    int i;
    int k;

    result = func_003D9FB0_A418(reqArgs);
    if (result == 0 && SPCHI_hooks_A418.cb != 0) {
        i = 0;
        do {
            k = SPCHI_hooks_A418.cb(i, reqArgs);
            if (k >= 0) {
                result = func_003D9FB0_A418(reqArgs);
            }
            i++;
        } while (result == 0 && k > 0);
    }
    if (result > -1) {
        return result;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_bindVariables);
#ifdef SKIP_ASM
/**
 * Binds a rule's variables: for each condition of kind 0xFE (+0x8 [i]) whose target (+0x10 [i]) has bit 0x80, ORs bit
 * @p values [i] into the phrase template's variable word [target & 0x7F].
 *
 * @param node  the phrase template
 * @param rule  the condition rule (count at +0x4)
 * @param values  the chosen tag values
 */
void SPCHI_bindVariables(unsigned char *node, struct sCond *rule, unsigned char *values) {
    int i;
    signed char n;
    unsigned char cond;
    unsigned char *base;
    int *w;
    i = 0;
    n = rule->n;
    // A template's variable words follow its variable-length slot list, so their offset comes from the slot count
    // (a word's address is summed as an integer below: every pointer form reorders the add)
    base = node + ((((node[4] >> 2) + 3) & 0x7C) + 8) + node[6] * 4;
    if (n > 0) {
        unsigned char *entry = rule->b;
        do {
            if (entry[-8] == 0xFE) {
                cond = entry[0];
                if (cond & 0x80) {
                    w = (int *)((cond & 0x7F) * 4 + (int)base);
                    *w |= 1 << values[i];
                }
            }
            i++;
            entry++;
        } while (i < n);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_hasBindCondition);
#ifdef SKIP_ASM
/**
 * Returns whether any of a rule's conditions (count +0x4, kinds from +0x8) is a bind (kind 0xFE).
 *
 * @param rule  the condition rule
 * @return 1 when it binds, else 0
 */
int SPCHI_hasBindCondition(struct sCond *rule) {
    int i;
    int found = 0;
    int n = rule->n;
    for (i = 0; i < n; i++) {
        if (rule->a[i] == 0xFE) {
            found = 1;
            break;
        }
    }
    return found;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_resolveSlotTable);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
enum E_A5C8 { E_A5C8_0, E_A5C8_1, E_A5C8_2 };
/* A request argument word; its low halfword alone is a table's sub id or an entry index. */
typedef union SPCHARGWORD {
    unsigned int word;
    unsigned short low;
} SPCHARGWORD;
/**
 * Resolves a phrase slot's speech table from its reference; the out-of-line copy of the step SPCHI_buildCandidates inlines.
 *
 * Kind @p ref [3] 0 finds the table by id (SPCHI_findTableById); 1 by id and the halfword of argument word [@p ref [2]]
 * (SPCHI_findTableBySubId, index below 20); 2 by id, with that argument word as an entry index that must be in range
 * (SPCHI_isTableEntryInRange) and is stored in @p out [1].
 *
 * @param ref  the slot reference {id, argument index, kind}
 * @param tbl  the request's argument words
 * @param out  receives the table slot and the entry index (-1 when unused)
 * @return 1 when a table was found, else 0
 */
int SPCHI_resolveSlotTable(struct sCond *ref, SPCHARGWORD *tbl, short *out) {
    unsigned int idx = ref->idx;
    int kind = ref->mode;
    unsigned short id = ref->id;
    int handle;
    out[1] = -1;
    out[0] = -1;
    switch ((enum E_A5C8)kind) {
    case 0:
        out[0] = SPCHI_findTableById(id);
        break;
    case 1:
        if (idx >= 20) {
            out[0] = -1;
        } else {
            out[0] = SPCHI_findTableBySubId(id, tbl[idx].low);
        }
        break;
    case 2:
        handle = SPCHI_findTableById(id);
        if (SPCHI_isTableEntryInRange(handle, tbl[idx].word) != 0) {
            out[1] = tbl[idx].low;
        } else {
            handle = -1;
        }
        out[0] = handle;
        break;
    }
    if (out[0] > -1) return 1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_removeFromSubset);
#ifdef SKIP_ASM
/**
 * Clears row @p index's bit in a random-subset speech table's subset mask (marks it used), as SPCHI_sendPhraseLines does
 * inline.
 *
 * @param node  the speech table
 * @param index  the row
 */
void SPCHI_removeFromSubset(unsigned char *node, int index) {
    int colCount;
    int byteIndex;
    unsigned char *maskByte;

    colCount = node[4] & 0xF;
    byteIndex = index / 8;
    maskByte = node + ((node[5] * (colCount + 2) + 0xF) & 0x3FFC) + colCount * 4 + (byteIndex + 1);
    *maskByte &= ~(1 << (index - byteIndex * 8));
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_testBit);
#ifdef SKIP_ASM
/**
 * Returns bit @p index of a byte-packed bit array (nonzero when set).
 *
 * @param bits  the bit array
 * @param index  the bit
 * @return the masked byte, nonzero when the bit is set
 */
int SPCHI_testBit(unsigned char *bits, int index) {
    int temp_3 = index / 8;
    unsigned char mask = 1 << (index - temp_3 * 8);
    return bits[temp_3] & mask;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_isTransitionAllowed);
#ifdef SKIP_ASM
/**
 * Returns the transition bit for row @p bit after the previous row (@p state +0x2) in a speech table's matrix: the test
 * SPCHI_isRowAllowed inlines. 0 when the previous row is not below the entry count (+0xA).
 *
 * @param state  the selection state
 * @param node  the speech table
 * @param bit  the row
 * @return nonzero when the transition is allowed
 */
int SPCHI_isTransitionAllowed(short *state, unsigned char *node, int bit) {
    int current = state[1];
    int res = 0;
    if (current < ((SPCHTABLEHDR *)node)->entryCount) {
        int k = 0;
        unsigned char *matrix, *rowsEnd;
        unsigned char mask;
        int idx;
        bit += node[5] * current;
        rowsEnd = node + ((node[5] * ((node[4] & 0xF) + 2) + 0xF) & 0x3FFC) + (node[4] & 0xF) * 4;
        if (node[4] & 0x80) {
            k = (node[5] + 7) / 8 + 1;
        }
        matrix = rowsEnd + k;
        if (node[6]) {
            matrix += node[6] + 1;
        }
        idx = bit / 8;
        mask = 1 << (bit - idx * 8);
        res = matrix[idx] & mask;
    }
    return res;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_addCandidate);
#ifdef SKIP_ASM
/**
 * Appends a row to a selection set's candidate list (count +0x61, at most 200; rows from +0x62).
 *
 * @param list  the selection set
 * @param value  the row
 * @return 1 when added, 0 when the list is full
 */
int SPCHI_addCandidate(struct sSelSet *list, int value) {
    int added = 0;
    if (list->ntbl < 200U) {
        added = 1;
        list->tbl[list->ntbl] = value;
        list->ntbl++;
    }
    return added;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_isTableSuitable);
#ifdef SKIP_ASM
/**
 * Returns whether a speech table suits a slot condition: for each table column whose condition kind (+0x8 [i]) names an
 * argument word (not 0, 0xFE or 0xFF), the table's column mask (after its rows) must share a bit with that word.
 *
 * @param sel  the slot condition
 * @param node  the speech table
 * @param masks  the request's argument words
 * @return 1 when it suits, else 0
 */
int SPCHI_isTableSuitable(struct sCond *sel, unsigned char *node, int *masks) {
    int *colMasks;
    int n;
    int ok;
    int i;
    unsigned char value;

    ok = 1;
    n = node[4] & 0xF;
    i = 0;
    // ORIGINAL-PTR: a speech table's column masks follow its variable-length rows, so their offset comes from the
    // row and column counts
    colMasks = (int *)(node + ((node[5] * (n + 2) + 0xF) & 0x3FFC));
    if (n != 0) {
        do {
            value = sel->a[i];
            if (value != 0 && value != 0xFF && value != 0xFE) {
                if (!(colMasks[i] & masks[value])) {
                    ok = 0;
                    break;
                }
            }
            i++;
        } while (i < n);
    }
    return ok;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_lengthToPercent);
#ifdef SKIP_ASM
/**
 * Returns a length as a percentage of the speech buffer size SPCHI_bufferSize (0 when the size is 0).
 *
 * @param len  the length
 * @return the percentage
 */
int SPCHI_lengthToPercent(int len) {
    int var_2;

    var_2 = 0;
    if (SPCHI_bufferSize != 0) {
        var_2 = (int) (len * 100) / (int) SPCHI_bufferSize;
    }
    return var_2;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_getSelectionPercent);
#ifdef SKIP_ASM
extern unsigned char **SPCHI_tableSlots_A910 __asm__("SPCHI_tableSlots");

/**
 * Returns the total length of a selection's current rows as a percentage of the speech buffer size SPCHI_bufferSize; the
 * out-of-line copy of the helper SPCHI_findFittingCombination inlines.
 *
 * @param phrase  the phrase template
 * @param selSet  the selection set
 * @return the percentage
 */
int SPCHI_getSelectionPercent(unsigned char *phrase, struct sSelSet *selSet) {
    struct sShapeInfo rowInfo;
    int total = 0;
    int i;
    int pct;
    int cnt = phrase[4] >> 2;

    for (i = 0; i < cnt; i++) {
        if (SPCHI_readRow(SPCHI_tableSlots_A910[selSet->ent[i].x], selSet->tbl[selSet->ent[i].cur], &rowInfo)) {
            total += rowInfo.len;
        }
    }
    pct = 0;
    if (SPCHI_bufferSize != 0) {
        pct = total * 100 / SPCHI_bufferSize;
    }
    return pct;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_canRepeatEntry);
#ifdef SKIP_ASM
struct E_A9C8 { unsigned short h; int w; };
extern struct E_A9C8 SPCHI_channelLines_A9C8[] __asm__("SPCHI_channelLines");

/**
 * Returns whether a bank entry may play again on a channel: 0 when it is the channel's current line (SPCHI_channelLines) and
 * its repeat limit (+0x8, when above 0) has been reached.
 *
 * @param eventEntry  the bank event entry
 * @param idx  the channel
 * @return 1 when allowed, else 0
 */
int SPCHI_canRepeatEntry(char *eventEntry, int idx) {
    int allowed = 1;
    if (*(unsigned short *)eventEntry == SPCHI_channelLines_A9C8[idx].h) {
        int maxRepeat = eventEntry[8];
        if (maxRepeat > 0) {
            if (!(SPCHI_channelLines_A9C8[idx].w < maxRepeat)) {
                allowed = 0;
            }
        }
    }
    return allowed;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_isTemplateModeOk);
#ifdef SKIP_ASM
/**
 * Returns whether a phrase template's kind (+0x4 & 3) suits a request mode: kind 0 always, 1 only in mode 2, 2 in any
 * other mode. The check SPCHI_buildCandidates inlines.
 *
 * @param node  the phrase template
 * @param mode  the request mode
 * @return 1 when it suits, else 0
 */
int SPCHI_isTemplateModeOk(struct sLayer *node, int mode) {
    int kind;

    kind = node->cnt & 3;
    if (((kind == 1) && (mode == 2)) || ((kind == 2) && (mode != kind))) {
        return 1;
    }
    return kind == 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_clearVariables);
#ifdef SKIP_ASM
/**
 * Clears a phrase template's variable words (+0x5 of them, after the slot list and +0x6 words).
 *
 * @param node  the phrase template
 */
void SPCHI_clearVariables(unsigned char *node) {
    int *maskTable;
    int i;
    // ORIGINAL-PTR: a template's variable words follow its variable-length slot list, so their offset comes from
    // the slot count
    maskTable = (int *)(node + ((((node[4] >> 2) + 3) & 0x7C) + 8) + (node[6] * 4));
    for (i = 0; i < node[5]; i++) {
        maskTable[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_hasRequiredVariables);
#ifdef SKIP_ASM
/**
 * Returns whether every variable a rule requires (kind 0xFF with target bit 0x80) is already set in the phrase
 * template; the check SPCHI_buildCandidates inlines.
 *
 * @param node  the phrase template
 * @param rule  the condition rule
 * @return 1 when all are set, else 0
 */
int SPCHI_hasRequiredVariables(unsigned char *node, struct sCond *rule) {
    int ok = 1;
    int i;
    int *tab;
    int n = rule->n;
    int cond;
    for (i = 0; i < n; i++) {
        if (rule->a[i] == 0xFF) {
            cond = rule->b[i];
            if (cond != 0xFF && (cond & 0x80)) {
                // ORIGINAL-PTR: a template's variable words follow its variable-length slot list, so their offset
                // comes from the slot count
                tab = (int *)(node + ((((node[4] >> 2) + 3) & 0xFFFFFFFC) + 8) + ((node[6] * 4 + 3) & 0xFFFFFFFC));
                if (tab != 0) {
                    cond &= 0x7F;
                    if (tab[cond] == 0) {
                        ok = 0;
                        break;
                    }
                }
            }
        }
    }
    return ok;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_shuffleCandidates);
#ifdef SKIP_ASM
struct E_AB58 { char pad[4]; unsigned char off; unsigned char cnt; char pad2[2]; };
struct H_AB58 { struct E_AB58 ent[12]; char pad[2]; unsigned char tbl[1]; };

/**
 * Shuffles each slot's candidate rows in a selection set (Fisher-Yates with SPCHI_random), as SPCHI_chooseRows does
 * inline.
 *
 * @param node  the phrase template (slot count in +0x4 >> 2)
 * @param selSet  the selection set
 */
void SPCHI_shuffleCandidates(unsigned char *node, struct H_AB58 *selSet) {
    int i = 0;
    int j;
    int n = node[4] >> 2;
    struct E_AB58 *entry;
    unsigned char *items;
    unsigned char *pick;
    unsigned char swap;

    for (; i < n; i++) {
        entry = &selSet->ent[i];
        items = &selSet->tbl[entry->off];
        for (j = entry->cnt; j >= 2; j--) {
            pick = &items[SPCHI_random(j, -1)];
            swap = items[j - 1];
            items[j - 1] = *pick;
            *pick = swap;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_nextCombination);
#ifdef SKIP_ASM
struct E_AC20 {
    int pad;
    unsigned char start;
    unsigned char len;
    unsigned char cur;
    unsigned char pad2;
};
/**
 * Steps a selection's slots to the next combination of candidates, last slot fastest (an odometer); returns 1 when it
 * wrapped past the last combination. The step SPCHI_findFittingCombination inlines.
 *
 * @param node  the phrase template (slot count in +0x4 >> 2)
 * @param slots  the selection slots
 * @return 1 on wrap, else 0
 */
int SPCHI_nextCombination(unsigned char *node, struct E_AC20 *slots) {
    int wrap = 0;
    int done = 0;
    int i = (node[4] >> 2) - 1;
    struct E_AC20 *slot = &slots[i];
    int length = slot->len;
    int limit = slot->start + length;
    do {
        if (++slot->cur < limit) {
            done = 1;
        } else {
            slot->cur = slot->start;
            if (--i < 0) {
                done = 1;
                wrap = 1;
            }
            slot = &slots[i];
            length = slot->len;
            limit = slot->start + length;
        }
    } while (!done);
    return wrap;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_pickRandomCandidate);
#ifdef SKIP_ASM
/**
 * Picks a random candidate for a selection slot: current (+0x6) = first (+0x4) + SPCHI_random(count +0x5, keyed by the
 * slot's table +0x0).
 *
 * @param selSlot  the selection slot
 * @return 1
 */
int SPCHI_pickRandomCandidate(struct sSel *selSlot) {
    selSlot->cur = (signed char)(selSlot->start + SPCHI_random(selSlot->len, selSlot->x));
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_storeBoundTags);
#ifdef SKIP_ASM
extern unsigned char **SPCHI_tableSlots_ACE8 __asm__("SPCHI_tableSlots");

/**
 * Stores the chosen rows' tags for a phrase's bind columns (kind 0xFE without a variable) in the usage area of the bank
 * for @p speechKey (SPCHI_getBankUsage); the step SPCHI_chooseRows inlines.
 *
 * @param speechKey  the speech key
 * @param selSet  the selection set
 * @param phrase  the phrase template
 */
void SPCHI_storeBoundTags(SPCHKEY *speechKey, struct sSelSet *selSet, struct sLayer *phrase) {
    struct sShapeInfo rowInfo;
    unsigned char *out;
    int n;
    int i;
    int j;
    struct sCond *slotCond;

    if (SPCHI_getBankUsage(speechKey, &out) != 0) {
        i = 0;
        n = phrase->cnt >> 2;
        for (; i < n; i++) {
            // ORIGINAL-PTR: a template's slot conditions lie at the word offsets its slot list gives (a variable-length
            // record), so they have no fixed member
            slotCond = (struct sCond *)((int *)phrase + phrase->list[i]);
            for (j = 0; j < slotCond->n; j++) {
                if (slotCond->a[j] == 0xFE && !(slotCond->b[j] & 0x80)) {
                    if (SPCHI_readRow(SPCHI_tableSlots_ACE8[selSet->ent[i].x], selSet->tbl[selSet->ent[i].cur],
                                           &rowInfo)) {
                        out[slotCond->b[j]] = rowInfo.col[j];
                    }
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_reportSlotTags);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern unsigned char **SPCHI_tableSlots_AE48 __asm__("SPCHI_tableSlots");      /* shape table, SPCHI_tableSlotCount entries */
extern struct sFF90 SPCHI_hooks_AE48 __asm__("SPCHI_hooks");
struct G_AE48 { int f0, f4, f8; struct sPlayLine q[0x30]; };
extern struct G_AE48 SPCHI_playListState_AE48 __asm__("SPCHI_playListState");
extern int SPCHI_getTagId_AE48(int, int) __asm__("SPCHI_getTagId");

/**
 * Reports a phrase's tag hits to the event hook SPCHI_hooks +0x8 (installed by SPCH_setTagHooks); SPCHI_playList inlines it.
 *
 * For each slot of @p phrase and each of the 4 tag bytes at its condition's +0xC that is not 0xFF, the event entry's tag
 * (SPCHI_getTagId) is reported with the bit of the matching column of the slot's chosen row (the play list entry
 * @p firstEntry + slot) and the bank's sub id (SPCHI_getBankSubId).
 *
 * @param speechKey  the speech key
 * @param eventEntry  the bank event entry
 * @param phrase  the phrase template
 * @param firstEntry  the phrase's first play list entry
 */
void SPCHI_reportSlotTags(void *speechKey, int eventEntry, struct sLayer *phrase, int firstEntry) {
    struct sShapeInfo rowInfo;
    int out;
    int i;
    int j;
    int cnt;
    unsigned char *tbl;
    unsigned char *shp;
    unsigned char tagRef;
    int tagId;
    unsigned yy;
    int64_t tagBit;

    if (SPCHI_hooks_AE48.f08 != 0) {
        SPCHI_getBankSubId(speechKey, &out);
        cnt = phrase->cnt >> 2;
        for (i = 0; i < cnt; i++) {
            // ORIGINAL-PTR: a template's slot conditions lie at the word offsets its slot list gives (a variable-length
            // record), so they have no fixed member
            tbl = (unsigned char *)phrase + phrase->list[i] * 4 + 0xC;
            for (j = 0; j < 4; j++) {
                tagRef = tbl[j];
                if (tagRef != 0xFF) {
                    tagId = SPCHI_getTagId_AE48(eventEntry, tagRef);
                    yy = SPCHI_playListState_AE48.q[i + firstEntry].y;
                    shp = SPCHI_tableSlots_AE48[SPCHI_playListState_AE48.q[i + firstEntry].x];
                    if (SPCHI_readRow(shp, yy, &rowInfo)) {
                        tagBit = 1 << rowInfo.col[j];
                        SPCHI_hooks_AE48.f08(speechKey, tagId, (int)tagBit, out);
                    }
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_clearSelectionSet);
#ifdef SKIP_ASM
/**
 * Clears a selection set: both counts (+0x60, +0x61) and the 12 slots' done flags.
 *
 * @param selSet  the selection set
 */
void SPCHI_clearSelectionSet(struct sSelSet *selSet) {
    int i;

    selSet->ntbl = 0;
    selSet->n = 0;
    for (i = 11; i >= 0; i--) {
        selSet->ent[i].flag = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_rollChance);
#ifdef SKIP_ASM
/**
 * Rolls a percentage chance: returns 1 when SPCHI_random(100, -1) is below byte +0x1 of @p chanceRec.
 *
 * @param chanceRec  the record holding the chance in percent at +0x1
 * @return 1 when the roll passes, else 0
 */
int SPCHI_rollChance(unsigned char *chanceRec) {
    return SPCHI_random(100, -1) < (int) chanceRec[1];
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_reportEventTags);
#ifdef SKIP_ASM
struct S_B040 {
    int a;
    int b;
    void (*cb)(SPCHKEY *, int, int, int);
};
extern struct S_B040 SPCHI_hooks_B040 __asm__("SPCHI_hooks");


/**
 * Reports a bank event's tag events to the event hook SPCHI_hooks +0x8 (installed by SPCH_setTagHooks).
 *
 * Does nothing without the hook. The event's tag entries (3 bytes: tag id, argument index, type; count in the low
 * nibble of +0x7, after the +0x6 variant offsets) of type 0 or 3 are reported when variant @p idx's template uses that
 * argument (the test SPCHI_templateUsesArg makes): hook(key, tag id, argument word, the bank's sub id from SPCHI_getBankSubId).
 *
 * @param ctx  the speech key
 * @param data  the bank event entry
 * @param idx  the variant index
 * @param tbl  the request's argument words
 */
void SPCHI_reportEventTags(SPCHKEY *ctx, unsigned char *data, int idx, int *tbl) {
    SPCHTAGWORDS ev;
    int time;
    int count;
    int i;
    unsigned char *track;
    unsigned char *events;
    if (SPCHI_hooks_B040.cb != 0) {
        SPCHI_getBankSubId(ctx, &time);
        count = data[7] & 0xF;
        track = data + ((SPCHEVENT *)data)->variantOffsets[idx] * 4;
        events = data + (((data[6] * 2 + 3) & 0x3FC) + 0xC);
        for (i = 0; i < count; i++) {
            int type;
            int tagId;
            int argIndex;
            /* 3-byte tag entries (id, argument index, type) read straight off the subscript: retail adds index first */
            ev.id = events[i * 3];
            ev.argIndex = events[i * 3 + 1];
            ev.type = events[i * 3 + 2];
            type = ev.type;
            tagId = ev.id;
            argIndex = ev.argIndex;
            switch (type) {
            case 0:
            case 3: {
                int n = track[4] >> 2;
                int found = 0;
                int k;
                for (k = 0; k < n; k++) {
                    unsigned char *ent = track + (track + k)[8] * 4;
                    int condIdx;
                    if (ent[2] == argIndex) {
                        found = 1;
                        break;
                    }
                    for (condIdx = 0; condIdx < 4; condIdx++) {
                        if ((ent + condIdx)[8] == argIndex) {
                            found = 1;
                            break;
                        }
                    }
                }
                if (found)
                    SPCHI_hooks_B040.cb(ctx, tagId, tbl[argIndex], time);
                break;
            }
            case 1:
            case 2:
            case 4:
            case 5:
                break;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_askTagConditions);
#ifdef SKIP_ASM
struct F_B208 { int pad; int (*cb)(SPCHKEY *, int, int, int); int pad2[3]; };
extern struct F_B208 SPCHI_hooks_B208 __asm__("SPCHI_hooks");

/**
 * Asks the condition hook (SPCHI_hooks +0x4) about each of a bank event's tags; returns the bits of those that hold.
 *
 * Tags are taken by argument index 1 to 19 (the hook gets that argument word), then those with index 0 (value 0). Tag j
 * answers in bit 7 - j: a positive answer sets it in the result; a negative one, or no hook, sets it in
 * @p negmask instead.
 *
 * @param speechKey  the speech key
 * @param eventEntry  the bank event entry
 * @param vals  the request's argument words
 * @param negmask  receives the bits of tags the hook could not answer
 * @return the bits of the tags that hold
 */
int SPCHI_askTagConditions(SPCHKEY *speechKey, SPCHEVENT *eventEntry, int *vals, unsigned char *negmask) {
    SPCHTAGWORDS tagEnt;
    int out;
    int res = 0;
    unsigned char neg = 0;
    int k = 1;
    int n;
    int j;
    int argValue;
    int hookResult;
    int bit;
    int tagId;
    unsigned char mask;
    SPCHTAG *tbl;

    SPCHI_getBankSubId(speechKey, &out);
    n = SPCH_TAG_COUNT(eventEntry->counts);
    // ORIGINAL-PTR: the tags follow the variable-length variant-offset table, so their offset comes from its count
    tbl = (SPCHTAG *)((unsigned char *)eventEntry + (((eventEntry->variantCount * 2 + 3) & 0x3FC) + 0xC));
    for (; k < 21; k++) {
        for (j = 0; j < n; j++) {
            bit = 0;
            tagEnt.id = tbl[j].id;
            tagEnt.argIndex = tbl[j].argIndex;
            tagEnt.type = tbl[j].type;
            if (k == 20) {
                if (tagEnt.argIndex != 0) continue;
                argValue = 0;
            } else {
                if (tagEnt.argIndex != k) continue;
                argValue = vals[k];
            }
            mask = 1 << (7 - j);
            tagId = tagEnt.id;
            if (SPCHI_hooks_B208.cb != 0) {
                hookResult = SPCHI_hooks_B208.cb(speechKey, tagId, argValue, out);
            } else {
                hookResult = -1;
            }
            if (hookResult == 0) {
                bit = 0;
            } else if (hookResult > 0) {
                bit = mask;
            } else {
                neg |= mask;
            }
            res |= bit;
        }
    }
    *negmask = neg;
    return res;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_matchFlags);
#ifdef SKIP_ASM
/**
 * Returns whether a request's flag byte matches a phrase template's flag value (+0x3) on its care bits (+0x2) minus
 * @p ignoreMask.
 *
 * @param flags  the request's flag byte
 * @param ignoreMask  bits not compared
 * @param node  the phrase template
 * @return 1 when they match, else 0
 */
int SPCHI_matchFlags(unsigned char flags, unsigned char ignoreMask, unsigned char *node) {
    int careMask = node[2] & ~ignoreMask;
    return ((node[3] ^ flags) & careMask) == 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_getTagId);
#ifdef SKIP_ASM
/**
 * Returns the tag id (first byte) of a bank event's tag entry @p idx, or -1 when @p idx is 8 or more.
 *
 * @param header  the bank event entry
 * @param idx  the tag entry
 * @return the tag id, or -1
 */
int SPCHI_getTagId(SPCHEVENT *header, unsigned int idx) {
    int triple[3];
    int result = -1;
    // ORIGINAL-PTR: the tags follow the variable-length variant-offset table, so their offset comes from its count
    unsigned char *tbl = (unsigned char *)header + (((header->variantCount * 2 + 3) & 0x3FC) + 0xC);

    if (idx < 8) {
        unsigned char *entry = (unsigned char *)(idx * 3 + (unsigned)tbl); // PORT: ptr in int
        triple[0] = entry[0];
        triple[1] = entry[1];
        triple[2] = entry[2];
        result = triple[0];
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_templateUsesArg);
#ifdef SKIP_ASM
/**
 * Returns whether any slot of a phrase template uses argument word @p wantedId, as its table argument (+0x2) or in one
 * of its four condition kinds (+0x8); the test SPCHI_reportEventTags inlines.
 *
 * @param node  the phrase template
 * @param wantedId  the argument index
 * @return 1 when used, else 0
 */
int SPCHI_templateUsesArg(unsigned char *node, int wantedId) {
    int i, j;
    int found = 0;
    int n = node[4] >> 2;
    unsigned char *entry;
    for (i = 0; i < n; i++) {
        entry = node + *(node + i + 8) * 4;
        if (entry[2] == wantedId) {
            found = 1;
            break;
        }
        for (j = 0; j < 4; j++) {
            if (*(entry + j + 8) == wantedId) {
                found = 1;
                break;
            }
        }
    }
    return found;
}
#endif
