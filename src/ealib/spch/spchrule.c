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
#define SPCH_CONSTRAINT_COUNT(counts) ((signed char)(counts) >> 4)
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

/* A speech channel's current line, SPCHI_channelLines [8] (SPCHI_resetChannelLines resets it: entry id 0xFFFF, count 0). */
typedef struct SPCHCHANNEL {
    SPCHKEY line;                   /* 0x0 the line playing (entryId 0xFFFF: none) */
    int repeatCount;                /* 0x4 how many times in a row it played (SPCHI_playList; SPCHI_canRepeatEntry limits it) */
} SPCHCHANNEL;

/* A speech table row as SPCHI_readRow reads it. */
struct sShapeInfo { int len; int start; int n; unsigned char col[4]; };

/* A phrase slot's selection: its table slot, candidates (start, len in the set's row list) and chosen candidate. */
struct sSel { short x; short y; unsigned char start; unsigned char len; unsigned char cur; unsigned char flag; };

/* A phrase's selection: one sSel per slot, the slot count, and the shared candidate row list. */
struct sSelSet { struct sSel ent[12]; unsigned char n; unsigned char ntbl; unsigned char tbl[200]; };

struct sTblEnt { unsigned short a; unsigned short b; };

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
extern int D_0044FF9C[];
extern SPCHTABLEHDR **SPCHI_tableSlots_6CF8 __asm__("SPCHI_tableSlots");
int SPCHI_isTableEntryInRange(int slot, unsigned int entryIndex);
extern unsigned short **SPCHI_tableSlots_6D50 __asm__("SPCHI_tableSlots");
extern int SPCHI_tableSlotCount_6D50 __asm__("SPCHI_tableSlotCount");
int SPCHI_findTableById(unsigned short tableId);
extern unsigned short **SPCHI_tableSlots_6DB8 __asm__("SPCHI_tableSlots");
extern int SPCHI_tableSlotCount_6DB8 __asm__("SPCHI_tableSlotCount");
int SPCHI_findTableBySubId(unsigned short tableId, unsigned short subId);
int SPCHI_getHistoryRecency(unsigned char *node, int key);
void SPCHI_recordHistory(unsigned char *node, int key);
extern SPCHBANKSLOT SPCHI_bankSlots_82B0[] __asm__("SPCHI_bankSlots");
int SPCHI_getBankRegKey(SPCHKEY *speechKey, int *regKeyOut);
int SPCHI_getBankSubId(SPCHKEY *speechKey, int *subIdOut);
extern SPCHBANKSLOT SPCHI_bankSlots_83B8[] __asm__("SPCHI_bankSlots");
int SPCHI_getBankUsage(SPCHKEY *speechKey, unsigned char **usageOut);
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", func_003D8598);
#ifdef SKIP_ASM
/**
 * Asks the speech driver's approve hook D_0044FF9C whether a request may play; without a hook it may.
 *
 * SPCH_startNextRequest calls it before it starts a request.
 *
 * @return the hook's answer, 1 when none is installed
 */
int func_003D8598(void) {
    int (*approveHook)(void) = (int (*)(void))D_0044FF9C[0];
    int approved;
    // FAKEMATCH: the do-while (0), as of a macro that calls a hook; plain form 84.55.
    do {
        approved = 1;
        if (approveHook != 0)
            approved = approveHook();
    } while (0);
    return approved;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_meetsConditions);
#ifdef SKIP_ASM
/**
 * Returns whether a set of tag values meets a rule's column conditions (up to 4; a rule with 5 or more fails).
 *
 * For each condition i the value @p vals [i] must be below 32 and its bit must be in the rule's mask (+0x14 [i]). Its
 * kind (+0x8 [i]) then decides: 0 or 0xFE pass; 0xFF compares through +0x10 [i], either (bit 0x80) with the object's
 * variable word [low 7 bits] or with that byte of the usage area of the bank named by the key at @p tbl
 * (SPCHI_getBankUsage); any other kind needs the bit in argument word @p tbl [kind].
 *
 * @param obj  the phrase template (its variable words follow the slot list)
 * @param rule  the condition rule
 * @param tbl  the request arguments (word 0 is the speech key)
 * @param vals  the tag values to test
 * @return 1 when every condition holds, else 0
 */
int SPCHI_meetsConditions(unsigned char *obj, struct sCond *rule, SPCHARGS *tbl, unsigned char *vals) {
    int ok = 1;
    int n = rule->n;
    int i;

    if (n >= 5) {
        ok = 0;
    } else {
        for (i = 0; i < n; i++) {
            unsigned int value = vals[i];
            unsigned int mask;
            int k;
            unsigned int *mp;
            ok = 0;
            if (value < 32) {
                mask = 1 << value;
                k = rule->a[i];
                mp = &rule->m[i];
                if (mask & *mp) {
                    if (k == 0 || k == 0xFE) {
                        ok = 1;
                    } else if (k == 0xFF) {
                        unsigned int cond = rule->b[i];
                        if (cond & 0x80) {
                            unsigned char *maskTable;
                            cond &= 0x7F;
                            maskTable = obj + ((((obj[4] >> 2) + 3) & 0xFFFFFFFC) + 8) + ((obj[6] * 4 + 3) & 0xFFFFFFFC);
                            ok = 0;
                            if (mask & ((int *)maskTable)[cond]) ok = 1;
                        } else {
                            SPCHKEY key;
                            unsigned char *res;
                            key = tbl->key;
                            if (SPCHI_getBankUsage(&key, &res)) {
                                ok = 0;
                                if (value == res[cond]) ok = 1;
                            }
                        }
                    } else {
                        ok = 0;
                        if (mask & *(tbl->words + k)) ok = 1; /* pointer form: retail adds the index first */
                    }
                }
            } else {
                break;
            }
            if (!ok) break;
        }
    }
    return ok;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_isRowAllowed);
#ifdef SKIP_ASM
/**
 * Returns whether row @p idx of a speech table may be picked, given the previous pick.
 *
 * Rows past the row count (+0x5) fail. When @p state [1] holds a previous row (not -1) below the entry count (+0xA),
 * the transition bit (previous * rows + @p idx) of the matrix after the subset area and history must be set. A
 * random-subset table (flag 0x80) also needs @p idx's bit in its current subset.
 *
 * @param state  the selection state; halfword +0x2 is the previous row or -1
 * @param node  the speech table
 * @param idx  the row
 * @return nonzero when allowed
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
int SPCHI_isRowAllowed(short *state, unsigned char *node, int idx) {
    int w = node[5];
    int result = 1;
    if (w < idx) {
        result = 0;
    } else {
        int current = state[1];
        if (current != -1) {
            int isSet = 0;
            if (current < ((SPCHTABLEHDR *)node)->entryCount) {
                int bit = w * current + idx;
                unsigned char flags = node[4];
                int colCount = flags & 0xF;
                int off = 0;
                unsigned char *rowsEnd = node + ((w * (colCount + 2) + 0xF) & 0x3FFC) + colCount * 4;
                unsigned char *matrix;
                int k;
                unsigned char mask;
                if (flags & 0x80) {
                    off = (w + 7) / 8 + 1;
                }
                matrix = rowsEnd + off;
                if (node[6] != 0) {
                    matrix += node[6] + 1;
                }
                k = bit / 8;
                mask = 1 << (bit - k * 8);
                isSet = matrix[k] & mask;
            }
            result = isSet;
            if (result == 0) {
                goto out;
            }
        }
        if (node[4] & 0x80) {
            int colCount = node[4] & 0xF;
            unsigned char *rowsEnd = node + ((node[5] * (colCount + 2) + 0xF) & 0x3FFC) + colCount * 4;
            int k = idx / 8;
            unsigned char mask = 1 << (idx - k * 8);
            result = (rowsEnd + k)[1] & mask;
        }
    }
out:
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", func_003D88C8);
#ifdef SKIP_ASM
extern unsigned char **SPCHI_tableSlots_88C8 __asm__("SPCHI_tableSlots");

/* Whether a condition of the rule stores its tag value in a variable (kind 0xFE). */
static __inline__ int storesVariable_88C8(struct sCond *rule) {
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

/* Whether the request's argument words have a bit of every column's mask (the masks lie after the table's rows). */
static __inline__ int columnsFit_88C8(struct sCond *rule, unsigned char *node, int *args) {
    int ok = 1;
    int i;
    int kind;
    int colCount;
    int *colMasks;
    colCount = node[4] & 0xF;
    colMasks = (int *)(node + ((node[5] * (colCount + 2) + 0xF) & 0x3FFC));
    for (i = 0; i < colCount; i++) {
        kind = rule->a[i];
        if (kind != 0 && kind != 0xFF && kind != 0xFE) {
            if (!(colMasks[i] & args[kind])) {
                ok = 0;
                goto out;
            }
        }
    }
out:
    return ok;
}

/* Appends a row to the shared candidate list; 1 when there was room. */
static __inline__ int addRow_88C8(struct sSelSet *self, int row) {
    int added = 0;
    if (self->ntbl < 200) {
        self->tbl[self->ntbl] = row;
        self->ntbl++;
        added = 1;
    }
    return added;
}

/* Sets the bits of the row's tag values in the template's variable words. */
static __inline__ void setVariables_88C8(unsigned char *hdr, struct sCond *rule, unsigned char *vals) {
    int i;
    int n;
    int *vars;
    vars = (int *)(hdr + ((((hdr[4] >> 2) + 3) & 0xFFFFFFFC) + 8) + ((hdr[6] * 4 + 3) & 0xFFFFFFFC));
    n = rule->n;
    for (i = 0; i < n; i++) {
        if (rule->a[i] == 0xFE) {
            int var = rule->b[i];
            if (var & 0x80) {
                var &= 0x7F;
                vars[var] |= 1 << vals[i];
            }
        }
    }
}

/* The same for the row that is taken as the last resort. */
static __inline__ void setVariablesLast_88C8(unsigned char *hdr, struct sCond *rule, unsigned char *vals) {
    int i;
    int n;
    int *vars;
    vars = (int *)(hdr + ((((hdr[4] >> 2) + 3) & ~3) + 8) + hdr[6] * 4);
    n = rule->n;
    for (i = 0; i < n; i++) {
        if (rule->a[i] == 0xFE && (rule->b[i] & 0x80)) {
            vars[rule->b[i] & 0x7F] |= 1 << vals[i];
        }
    }
}

/* A speech table's first row; a row is a halfword and then one tag value for each column. */
static __inline__ unsigned char *rows_88C8(unsigned char *node) {
    return node + 0xC;
}

/**
 * Adds a slot's candidate rows, those of its speech table that fit the request, to the shared row list.
 *
 * A row fits when its tag values meet the slot's conditions (SPCHI_meetsConditions) and the previous pick allows it
 * (SPCHI_isRowAllowed). Rows the table picked lately (SPCHI_getHistoryRecency) are left out; when only such rows fit,
 * the one picked the longest ago is added. For a condition of kind 0xFE the tag values of the added rows are noted in
 * the template's variable words.
 *
 * @param self  the phrase's selection with the shared row list (up to 200 rows)
 * @param hdr  the phrase template
 * @param slot  the slot; halfword +0x0 is its speech table
 * @param rule  the slot's conditions
 * @param tbl  the request arguments
 * @return the number of rows added
 */
int func_003D88C8(struct sSelSet *self, unsigned char *hdr, struct sSel *slot, struct sCond *rule,
                  struct sTblEnt *tbl) {
    int rowCount;
    int best;
    int count;
    int bestRow;
    int stride;
    int found;
    int i;
    unsigned char *node;
    unsigned char *vals;
    int recency;
    int ok;
    count = 0;
    best = 0;
    bestRow = -1;
    found = storesVariable_88C8(rule);
    node = SPCHI_tableSlots_88C8[slot->x];
    rowCount = node[5];
    if (columnsFit_88C8(rule, node, (int *)tbl)) {
        unsigned char *next;
        stride = (node[4] & 0xF) + 2;
        vals = rows_88C8(node);
        vals += 2;
        for (i = 0; i < rowCount; i++, vals = next) {
            ok = SPCHI_meetsConditions(hdr, rule, (SPCHARGS *)tbl, vals);
            next = vals + stride;
            if (ok && SPCHI_isRowAllowed((short *)slot, node, i)) {
                recency = SPCHI_getHistoryRecency(node, i);
                if (recency > 0) {
                    if (best < recency) {
                        best = recency;
                        bestRow = i;
                    }
                } else {
                    count += addRow_88C8(self, i);
                    if (found) {
                        setVariables_88C8(hdr, rule, vals);
                    }
                }
            }
        }
        if (count == 0 && bestRow != -1) {
            count = addRow_88C8(self, bestRow);
            if (found) {
                vals = rows_88C8(node) + bestRow * stride;
                vals += 2;
                setVariablesLast_88C8(hdr, rule, vals);
            }
        }
    }
    return count;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_orderOptionsByWeight);
#ifdef SKIP_ASM
#define WEIGHT_8CB0(p) ((*(p) & 0x1F) * SPCHI_weightScaleTable[*(p) >> 5])

/**
 * Orders the options of a set by weighted random draw, without repeats, into @p out.
 *
 * The set has +0x6 options reached through the halfword word-offsets at +0xC; an option's weight is its first byte's
 * low 5 bits times the scale SPCHI_weightScaleTable [its top 3 bits]. Options are drawn with SPCHI_random(total, -1) and removed
 * from the pool; the zero-weight options follow at the end.
 *
 * @param optionSet  the option set
 * @param out  receives the option indices in order
 */
void SPCHI_orderOptionsByWeight(SPCHEVENT *optionSet, unsigned char *out) {
    int w[100];
    int n = optionSet->variantCount;
    int total = 0;
    int k;
    int i;
    int pick;
    unsigned char *option;

    for (i = 0; i < n; i++) {
        // ORIGINAL-PTR: an entry's variants lie at the word offsets its variant table gives (a variable-length
        // record), so they have no fixed member
        option = (unsigned char *)optionSet + optionSet->variantOffsets[i] * 4;
        w[i] = WEIGHT_8CB0(option);
        total += WEIGHT_8CB0(option);
    }
    k = 0;
    while (total > 0) {
        pick = SPCHI_random(total, -1);
        for (i = 0; i < n; i++) {
            pick -= w[i];
            if (pick < 0) break;
        }
        out[k++] = i;
        total -= w[i];
        w[i] = 0;
    }
    for (i = 0; i < n; i++) {
        option = (unsigned char *)optionSet + optionSet->variantOffsets[i] * 4;
        if (WEIGHT_8CB0(option) == 0) {
            out[k++] = i;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_checkVariables);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern unsigned char **SPCHI_tableSlots_8E58 __asm__("SPCHI_tableSlots");      /* shape table, SPCHI_tableSlotCount entries */

/**
 * Checks a phrase's chosen rows against its shared variables: returns 1 when they agree, 0 on a conflict or an
 * unreadable row.
 *
 * Clears the template's variable words (+0x5 of them after the slot list) and each slot's done flag, then passes over
 * the slots until every one is done. For each condition column with a variable (+0x10 bit 0x80), kind 0xFE binds the
 * variable to the chosen row's tag bit (SPCHI_readRow) and kind 0xFF requires the tag bit in it; a slot that needs a
 * variable not bound yet waits for the next pass. Quirk: a variable no slot binds makes it loop forever.
 *
 * @param selSet  the selection set
 * @param phrase  the phrase template
 * @return 1 when consistent, else 0
 */
int SPCHI_checkVariables(struct sSelSet *selSet, struct sLayer *phrase) {
    struct sShapeInfo rowInfo;
    int ok = 1;
    int i;
    int varIndex;
    int j;
    int cnt;
    int redo;
    int n;
    int *tab;
    unsigned char *lp;
    struct sCond *slotCond;
    int bv;
    int varBits;

    // ORIGINAL-PTR: a template's variable words follow its variable-length slot list, so their offset comes from
    // the slot count
    tab = (int *)((unsigned char *)phrase + ((((phrase->cnt >> 2) + 3) & 0x7C) + 8) + phrase->varOffset * 4);
    for (varIndex = 0; varIndex < phrase->numVars; varIndex++) {
        tab[varIndex] = 0;
    }
    for (i = 11; i >= 0; i--) {
        selSet->ent[i].flag = 0;
    }
    cnt = phrase->cnt >> 2;
    do {
        redo = 1;
        i = 0;
        if (cnt != 0) {
            lp = phrase->list;
            do {
                if (selSet->ent[i].flag == 0) {
                    selSet->ent[i].flag = 1;
                    slotCond = (struct sCond *)((int *)phrase + lp[i]);
                    n = slotCond->n;
                    if (!SPCHI_readRow(SPCHI_tableSlots_8E58[selSet->ent[i].x], selSet->tbl[selSet->ent[i].cur], &rowInfo)) {
                        ok = 0;
                        goto out;
                    }
                    for (j = 0; j < n; j++) {
                        bv = slotCond->b[j];
                        if (bv == 0xFF) continue;
                        if (!(bv & 0x80)) continue;
                        bv &= 0x7F;
                        if (slotCond->a[j] == 0xFF) {
                            varBits = tab[bv];
                            if (varBits == 0) {
                                selSet->ent[i].flag = 0;
                                redo = 0;
                                continue;
                            }
                            if (!((varBits >> rowInfo.col[j]) & 1)) {
                                ok = 0;
                                goto out;
                            }
                        } else if (slotCond->a[j] == 0xFE) {
                            tab[bv] = 1 << rowInfo.col[j];
                        }
                    }
                }
                i++;
            } while (i < cnt);
        }
    } while (!redo);
out:
    return ok;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_buildCandidates);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


static __inline__ int modeOk_9088(void *arg0, int arg1) {
    int temp_3;

    temp_3 = (*(unsigned char *)((char*)(arg0) + (4))) & 3;
    if (((temp_3 == 1) && (arg1 == 2)) || ((temp_3 == 2) && (arg1 != temp_3))) {
        return 1;
    }
    return temp_3 == 0;
}

static __inline__ void clear_9088(unsigned char *arg0) {
    int *q;
    int i;
    q = (int *)(arg0 + ((((arg0[4] >> 2) + 3) & 0x7C) + 8) + (arg0[6] * 4));
    for (i = 0; i < arg0[5]; i++) {
        q[i] = 0;
    }
}

static __inline__ int check_9088(unsigned char *h, struct sCond *s) {
    int ok = 1;
    int i;
    int *tab;
    int n = s->n;
    int b;
    for (i = 0; i < n; i++) {
        if (s->a[i] == 0xFF) {
            b = s->b[i];
            if (b != 0xFF && (b & 0x80)) {
                tab = (int *)(h + ((((h[4] >> 2) + 3) & 0xFFFFFFFC) + 8) + ((h[6] * 4 + 3) & 0xFFFFFFFC));
                if (tab != 0) {
                    b &= 0x7F;
                    if (tab[b] == 0) {
                        ok = 0;
                        break;
                    }
                }
            }
        }
    }
    return ok;
}

static __inline__ int resolve_9088(struct sCond *p, struct sTblEnt *tbl, struct sSel *out) {
    unsigned short v = p->id;
    unsigned int mode = p->mode;
    unsigned int idx = p->idx;
    int r;
    out->y = -1;
    out->x = -1;
    switch (mode) {
    case 0:
        out->x = SPCHI_findTableById(v);
        break;
    case 1:
        if (idx >= 20) {
            out->x = -1;
        } else {
            out->x = SPCHI_findTableBySubId(v, tbl[idx].a);
        }
        break;
    case 2: {
        struct sTblEnt *e;
        int t = SPCHI_findTableById(v);
        e = (struct sTblEnt *)(idx * 4 + (int)tbl);
        if (SPCHI_isTableEntryInRange(t, *(int *)e) != 0) {
            out->y = e->a;
        } else {
            t = -1;
        }
        out->x = t;
        break;
    }
    }
    r = out->x;
    if (r <= -1)
        return 0;
    return 1;
}

/**
 * Builds the candidate rows of every slot of a phrase template for a request; returns 1 on success.
 *
 * Fails when the template has 13 or more slots (+0x4 >> 2), when its kind (+0x4 & 3) does not suit @p mode (1 needs
 * mode 2, 2 needs another mode, 0 suits any) or when @p flags fails its care mask (SPCHI_matchFlags). Each slot whose
 * required variables are set gets its speech table (by id, by id and an argument word, or by id with an entry check;
 * SPCHI_findTableById, SPCHI_findTableBySubId, SPCHI_isTableEntryInRange) and its candidates from func_003D88C8 into the shared row list. Up to
 * 200 passes are made until all slots resolve.
 *
 * @param hdr  the phrase template
 * @param tbl  the request arguments
 * @param flags  the request's flag byte
 * @param ignoreMask  flag bits not compared
 * @param mode  the request mode
 * @return 1 when every slot has candidates, else 0
 */
int SPCHI_buildCandidates(struct sSelSet *self, unsigned char *hdr, struct sTblEnt *tbl, int flags, int ignoreMask, int mode) {
    int ret = 1;
    int all;
    int tries = 200;
    int n = hdr[4] >> 2;
    unsigned char *lp;
    int i;

    if (n >= 13 || !modeOk_9088(hdr, mode) || !SPCHI_matchFlags(flags, ignoreMask, hdr)) {
        ret = 0;
    } else {
        clear_9088(hdr);
        self->n = n;
        do {
            all = 1;
            tries--;
            i = 0;
            if (n != 0) {
                lp = hdr + 8;
                do {
                    struct sSel *slot = &self->ent[i];
                    // ORIGINAL-PTR: the slot conditions lie at the word offsets the slot list gives (a
                    // variable-length record), so they have no fixed member
                    struct sCond *cond = (struct sCond *)(hdr + lp[i] * 4);
                    if (!check_9088(hdr, cond)) {
                        all = 0;
                    } else if (slot->flag == 0) {
                        int count;
                        slot->start = self->ntbl;
                        if (!resolve_9088(cond, tbl, slot)) {
                            ret = 0;
                            goto out;
                        }
                        count = func_003D88C8(self, hdr, slot, cond, tbl);
                        if (count == 0) {
                            ret = 0;
                            goto out;
                        }
                        slot->len = count;
                        slot->flag = 1;
                    }
                    i++;
                } while (i < n);
            }
        } while (!all && tries > 0);
        if (tries == 0) {
            ret = 0;
        }
    }
out:
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_findFittingCombination);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern unsigned char **SPCHI_tableSlots_93C0 __asm__("SPCHI_tableSlots");      /* shape table, SPCHI_tableSlotCount entries */
/* Combination search: reset every entry, then advance the odometer until the usage
   percentage fits under `thr` and the constraints (SPCHI_checkVariables) hold, or the odometer
   wraps. The helpers are the inline bodies of SPCHI_getSelectionPercent (usage percent) and
   SPCHI_nextCombination (next combination); the retail TU keeps their out-of-line copies at the
   end of the file. */

/* same body as SPCHI_getSelectionPercent */
static inline int usage_93C0(unsigned char *a0, struct sSelSet *h) {
    struct sShapeInfo o;
    int total = 0;
    int i;
    int r;
    int cnt = a0[4] >> 2;

    for (i = 0; i < cnt; i++) {
        if (SPCHI_readRow(SPCHI_tableSlots_93C0[h->ent[i].x], h->tbl[h->ent[i].cur], &o)) {
            total += o.len;
        }
    }
    r = 0;
    if (SPCHI_bufferSize != 0) {
        r = total * 100 / SPCHI_bufferSize;
    }
    return r;
}

/* same body as SPCHI_nextCombination */
static inline int next_93C0(unsigned char *h, struct sSel *e) {
    int wrap = 0;
    int done = 0;
    int i = (h[4] >> 2) - 1;
    struct sSel *p = &e[i];
    int t = p->len;
    int limit = p->start + t;
    do {
        if (++p->cur < limit) {
            done = 1;
        } else {
            p->cur = p->start;
            if (--i < 0) {
                done = 1;
                wrap = 1;
            }
            p = &e[i];
            t = p->len;
            limit = p->start + t;
        }
    } while (!done);
    return wrap;
}

/**
 * Searches the slots' candidate combinations for one that fits: returns 1 when found, 0 when all were tried.
 *
 * Starts each slot at its first candidate and steps through the combinations, last slot fastest (the inlined
 * SPCHI_nextCombination). A combination fits when its total length is at most @p thr percent of the buffer (SPCHI_bufferSize; the
 * inlined SPCHI_getSelectionPercent, skipped when @p thr is 0) and, for a template with variables, SPCHI_checkVariables accepts it.
 *
 * @param phrase  the phrase template
 * @param selSet  the selection set
 * @param thr  the length limit in percent of the buffer, 0 for none
 * @return 1 when a combination fits, else 0
 */
int SPCHI_findFittingCombination(struct sLayer *phrase, struct sSelSet *selSet, int thr) {
    int ok = 0;
    int of = 0;
    int i;
    int n;
    int pct;

    n = phrase->cnt >> 2;
    for (i = 0; i < n; i++) {
        selSet->ent[i].cur = selSet->ent[i].start;
    }
    do {
        ok = 1;
        pct = 0;
        if (thr != 0) {
            pct = usage_93C0((unsigned char *)phrase, selSet);
            if (thr < pct) ok = 0;
        }
        if (ok) {
            if (phrase->numVars != 0) {
                if (SPCHI_checkVariables(selSet, phrase) == 0) ok = 0;
            }
        }
        if (!ok) {
            of = next_93C0((unsigned char *)phrase, selSet->ent);
        }
    } while (!of && !ok);
    return ok;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_chooseRows);
#ifdef SKIP_ASM
extern unsigned char **SPCHI_tableSlots_95B8 __asm__("SPCHI_tableSlots");

static __inline__ void shuffle_95B8(struct sLayer *l, struct sSelSet *h) {
    int i = 0;
    int j;
    int n = l->cnt >> 2;
    struct sSel *e;
    unsigned char *p;
    unsigned char *q;
    unsigned char t;

    for (; i < n; i++) {
        e = &h->ent[i];
        p = &h->tbl[e->start];
        for (j = e->len; j >= 2; j--) {
            q = &p[SPCHI_random(j, -1)];
            t = p[j - 1];
            p[j - 1] = *q;
            *q = t;
        }
    }
}

static __inline__ void apply_95B8(SPCHKEY *a0, struct sSelSet *h, struct sLayer *l) {
    struct sShapeInfo o;
    unsigned char *out;
    int n;
    int i;
    int j;
    struct sCond *c;

    if (SPCHI_getBankUsage(a0, &out) != 0) {
        i = 0;
        n = l->cnt >> 2;
        for (; i < n; i++) {
            c = (struct sCond *)((int *)l + l->list[i]);
            for (j = 0; j < c->n; j++) {
                if (c->a[j] == 0xFE && !(c->b[j] & 0x80)) {
                    if (SPCHI_readRow(SPCHI_tableSlots_95B8[h->ent[i].x], h->tbl[h->ent[i].cur], &o)) {
                        out[c->b[j]] = o.col[j];
                    }
                }
            }
        }
    }
}

/**
 * Chooses the rows a phrase plays from its slots' candidates; returns 1 on success.
 *
 * In mode 1, or for a template with variables, each slot's candidates are shuffled (SPCHI_random) and the combinations
 * searched (SPCHI_findFittingCombination, with no length limit in mode 2). Otherwise each slot takes a random candidate (SPCHI_random
 * keyed by its table, so recent picks repeat less), and an empty slot fails. Bind columns without a variable (kind
 * 0xFE) then store the chosen tags in the bank's usage area (SPCHI_getBankUsage for @p speechKey).
 *
 * @param speechKey  the speech key
 * @param selSet  the selection set
 * @param phrase  the phrase template
 * @param mode  the request mode
 * @param thr  the length limit in percent of the buffer
 * @return 1 on success, else 0
 */
int SPCHI_chooseRows(SPCHKEY *speechKey, struct sSelSet *selSet, struct sLayer *phrase, int mode, int thr) {
    int ok;
    int i;
    int n;

    if (mode == 1 || phrase->numVars != 0) {
        shuffle_95B8(phrase, selSet);
        ok = SPCHI_findFittingCombination(phrase, selSet, mode != 2 ? thr : 0);
    } else {
        ok = 1;
        n = phrase->cnt >> 2;
        for (i = 0; i < n; i++) {
            if (selSet->ent[i].len == 0) {
                ok = 0;
                goto end;
            }
            selSet->ent[i].cur = selSet->ent[i].start + SPCHI_random(selSet->ent[i].len, selSet->ent[i].x);
        }
    }
    apply_95B8(speechKey, selSet, phrase);
end:
    return ok;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_sendPhraseLines);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern unsigned char **SPCHI_tableSlots_9830 __asm__("SPCHI_tableSlots");      /* shape table, SPCHI_tableSlotCount entries */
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
extern struct sFF90 SPCHI_hooks_9830 __asm__("SPCHI_hooks");
/* A play list line (SPCHI_playListState +0xC, 0x30 of them): its speech table slot, repeat index and row. */
struct sPlayLine { short x; short idx; unsigned short y; short d; };
struct G_9830 { int f0, f4, f8; struct sPlayLine q[0x30]; };
extern struct G_9830 SPCHI_playListState_9830 __asm__("SPCHI_playListState");

static __inline__ void clearBit_9830(unsigned char *s, int bit) {
    int n = s[4] & 0xF;
    int q = bit / 8;
    unsigned char *p = s + ((s[5] * (n + 2) + 0xF) & 0x3FFC) + n * 4 + (q + 1);
    *p &= ~(1 << (bit - q * 8));
}

/**
 * Sends a phrase's lines to the speech play callback and returns their total length as a percentage of the buffer.
 *
 * Does nothing without a play callback (SPCHI_hooks +0x0, SPCH_StartSpeechCallback). Each of the template's slots takes a play list
 * entry from @p firstEntry (SPCHI_playListState): table and row. A random-subset table drops the row from its subset when SPCHI_dropPlayedRowsFlag is
 * set. The message holds the table slot, the row's start (plus the repeat index times the table length when set), its
 * length, the key, the bank's sub id (SPCHI_getBankSubId) and registration key (SPCHI_getBankRegKey) and the table's +0x2
 * halfword. The row is then recorded in the table's history (SPCHI_recordHistory).
 *
 * @param phrase  the phrase template
 * @param k  the speech key
 * @param firstEntry  the first play list entry
 * @return the total length * 100 / SPCHI_bufferSize (0 without a buffer size)
 */
int SPCHI_sendPhraseLines(unsigned char *phrase, SPCHKEY *k, int firstEntry) {
    struct sShapeInfo rowInfo;
    struct sFF90Msg playMsg;
    int w30;
    int w34;
    int sum;
    int cnt;
    int n;
    int pct;
    int st;
    int tableLen;
    int x;
    int y;
    struct sPlayLine *listEntry;
    unsigned char *table;

    sum = 0;
    pct = 0;
    w34 = 0;
    if (SPCHI_hooks_9830.play != 0) {
        SPCHI_getBankSubId(k, &w30);
        SPCHI_getBankRegKey(k, &w34);
        n = phrase[4] >> 2;
        if (n != 0) {
            cnt = n;
            listEntry = SPCHI_playListState_9830.q + firstEntry;
            do {
                x = listEntry->x;
                table = SPCHI_tableSlots_9830[x];
                y = listEntry->y;
                if ((table[4] & 0x80) && SPCHI_dropPlayedRowsFlag != 0) {
                    clearBit_9830(table, y);
                }
                if (SPCHI_readRow(table, y, &rowInfo)) {
                    tableLen = ((SPCHTABLEHDR *)table)->totalLength * ((table[7] + 1) << 8);
                    st = rowInfo.start;
                    if (listEntry->idx != -1) {
                        st = listEntry->idx * tableLen + st;
                    }
                    playMsg.start = st;
                    playMsg.id = x;
                    sum += rowInfo.len;
                    playMsg.len = rowInfo.len;
                    playMsg.k = *k;
                    playMsg.bankSubId = w30;
                    playMsg.regKey = w34;
                    playMsg.tableSubId = ((SPCHTABLEHDR *)table)->subId;
                    SPCHI_hooks_9830.play(&playMsg);
                    SPCHI_recordHistory(table, y);
                }
                cnt--;
                listEntry++;
            } while (cnt != 0);
        }
        pct = 0;
        if (SPCHI_bufferSize != 0) {
            pct = sum * 100 / SPCHI_bufferSize;
        }
    }
    return pct;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_resetPlayList);
#ifdef SKIP_ASM
struct Q9A40 { short a, b, c, d; };
struct R9A40 {
    int eventEntry;
    int phrase;
    unsigned char variantIdx;
    unsigned char used;
    unsigned char ba;
    unsigned char bb;
    char pad[0x5C - 12];
};
/* names ours (SPCHI_appendPhrase's use) */
struct G9A40 {
    int channel, phraseCount, lineCount;
    struct Q9A40 q[0x30];
    struct R9A40 r[8];
};
extern struct G9A40 SPCHI_playListState_9A40 __asm__("SPCHI_playListState");

/**
 * Resets the speech play list (SPCHI_playListState): channel -1, both counts 0, the 8 phrase records cleared and the 0x30 line
 * entries set to (-1, -1, 0, 0).
 */
void SPCHI_resetPlayList(void) {
    int i;
    SPCHI_playListState_9A40.channel = -1;
    SPCHI_playListState_9A40.phraseCount = 0;
    SPCHI_playListState_9A40.lineCount = 0;
    for (i = 0; i < 8; i++) {
        SPCHI_playListState_9A40.r[i].eventEntry = 0;
        SPCHI_playListState_9A40.r[i].phrase = 0;
        SPCHI_playListState_9A40.r[i].variantIdx = 0;
        SPCHI_playListState_9A40.r[i].used = 0;
        SPCHI_playListState_9A40.r[i].bb = 0;
    }
    for (i = 0; i < 0x30; i++) {
        SPCHI_playListState_9A40.q[i].a = -1;
        SPCHI_playListState_9A40.q[i].b = -1;
        SPCHI_playListState_9A40.q[i].c = 0;
        SPCHI_playListState_9A40.q[i].d = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_appendPhrase);
#ifdef SKIP_ASM
struct Q_9AC8 { short a, b, c, d; };
struct R_9AC8 {
    int eventEntry;
    unsigned char *phrase;
    char variantIdx;
    unsigned char used;
    unsigned char ba;
    unsigned char bb;
    int data[20];
};
/* names ours, from use */
struct G_9AC8 {
    int channel, phraseCount, lineCount;
    struct Q_9AC8 q[0x30];
    struct R_9AC8 r[8];
};
struct E_9AC8 { unsigned short x; unsigned short y; unsigned short z; unsigned char idx; unsigned char pad; };
struct H_9AC8 { struct E_9AC8 ent[12]; char pad[2]; unsigned char tbl[1]; };
extern struct G_9AC8 SPCHI_playListState_9AC8 __asm__("SPCHI_playListState");

/**
 * Appends a built phrase to the speech play list (SPCHI_playListState) for channel @p id, when the list is free or already that
 * channel's.
 *
 * Takes phrase record n (count +0x4, at most 8): the channel, the bank event entry, the template, the variant index and
 * the request's 20 argument words, marked used (+0x9). Each template slot then appends a line entry (table slot, the
 * slot's index value, chosen row) after the existing ones (+0x8).
 *
 * @param selSet  the selection set holding the chosen rows
 * @param id  the channel
 * @param eventEntry  the bank event entry
 * @param phrase  the phrase template (the event's variant)
 * @param variantIdx  the variant index
 * @param reqArgs  the request's argument words
 */
void SPCHI_appendPhrase(struct H_9AC8 *selSet, int id, int eventEntry, unsigned char *phrase, int variantIdx, int *reqArgs) {
    int n;
    int i;
    int cnt;
    int j;

    if (SPCHI_playListState_9AC8.channel < 0 || SPCHI_playListState_9AC8.channel == id) {
        n = SPCHI_playListState_9AC8.phraseCount++;
        if (n < 8) {
            SPCHI_playListState_9AC8.channel = id;
            SPCHI_playListState_9AC8.r[n].eventEntry = eventEntry;
            SPCHI_playListState_9AC8.r[n].phrase = phrase;
            SPCHI_playListState_9AC8.r[n].variantIdx = variantIdx;
            for (i = 0; i < 20; i++) {
                SPCHI_playListState_9AC8.r[n].data[i] = reqArgs[i];
            }
            SPCHI_playListState_9AC8.r[n].used = 1;
            cnt = phrase[4] >> 2;
            j = SPCHI_playListState_9AC8.lineCount;
            for (i = 0; i < cnt; i++) {
                SPCHI_playListState_9AC8.q[j + i].a = selSet->ent[i].x;
                SPCHI_playListState_9AC8.q[j + i].b = selSet->ent[i].y;
                SPCHI_playListState_9AC8.q[j + i].c = selSet->tbl[selSet->ent[i].idx];
            }
            SPCHI_playListState_9AC8.lineCount += cnt;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_playList);
#ifdef SKIP_ASM
// FAKEMATCH: `*&` read of the record's key (key = *&...data.key) forms its address first; plain form 94.29%.
// Byte-identical and behaves like the plain form; landed marked under the 2026-11-14 ruling (portable,
// behaviour-preserving steering only); replace it when an honest spelling matches.
// From peak3project's fork (github.com/peak3project/ssx3).
                  /* 0x01789A34 while initialised (SPCH_initDriver) */
extern unsigned char **SPCHI_tableSlots_9BD8 __asm__("SPCHI_tableSlots");

extern struct sFF90 SPCHI_hooks;

extern SPCHCHANNEL SPCHI_channelLines[8];

struct s0700Req {
    int f0; unsigned char *f4; unsigned char b8; unsigned char b9; unsigned char ba; unsigned char bb; SPCHARGS data;
};

struct s0700 { int f0; int f4; int f8; struct sPlayLine q[0x30]; struct s0700Req r[8]; };

extern struct s0700 SPCHI_playListState;

// (prototype from their definition at line 1338)
int SPCHI_getBankSubId_9BD8(unsigned char *arg0, int *arg1) __asm__("SPCHI_getBankSubId");

// (prototype from their definition at line 1963)
int SPCHI_sendPhraseLines_9BD8(unsigned char *h, SPCHKEY *k, int a2) __asm__("SPCHI_sendPhraseLines");

// PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t/uint64_t off-PS2.
extern void SPCHI_reportEventTags_9BD8(SPCHKEY *, int, int, int *) __asm__("SPCHI_reportEventTags");
extern int SPCHI_getTagId_9BD8(int, int) __asm__("SPCHI_getTagId");

/* The body of SPCHI_reportSlotTags, inlined. */
static __inline__ void layerHits_9BD8(void *a0, int a1, struct sLayer *l, int a3) {
    struct sShapeInfo o;
    int out;
    int i;
    int j;
    int cnt;
    unsigned char *tbl;
    unsigned char *shp;
    unsigned char b;
    int h;
    unsigned yy;
    long m;

    if (SPCHI_hooks.f08 != 0) {
        SPCHI_getBankSubId_9BD8(a0, &out);
        cnt = l->cnt >> 2;
        for (i = 0; i < cnt; i++) {
            tbl = (unsigned char *)l + l->list[i] * 4 + 0xC;
            for (j = 0; j < 4; j++) {
                if ((b = tbl[j]) != 0xFF) {
                    h = SPCHI_getTagId_9BD8(a1, b);
                    yy = SPCHI_playListState.q[i + a3].y;
                    shp = SPCHI_tableSlots_9BD8[SPCHI_playListState.q[i + a3].x];
                    if (SPCHI_readRow(shp, yy, &o)) {
                        m = 1 << o.col[j];
                        SPCHI_hooks.f08(a0, h, (int)m, out);
                    }
                }
            }
        }
    }
}

/* SPCHI_hasPlayList, inlined. */
static __inline__ int reqOwned_9BD8(int x) {
    int r = 0;
    if (SPCHI_playListState.f0 == x)
        r = SPCHI_playListState.f4 > 0;
    return r;
}

int SPCHI_playList_impl(int id) __asm__("SPCHI_playList");
/**
 * Plays the speech play list when it belongs to channel @p id, then clears it (SPCHI_resetPlayList); returns the number of
 * lines sent.
 *
 * For each phrase record: the event hooks run for the event's tags (SPCHI_reportEventTags) and for each slot's chosen tags (the
 * inlined SPCHI_reportSlotTags), both through SPCHI_hooks +0x8, and SPCHI_sendPhraseLines sends the lines to the play callback. The
 * first phrase updates the channel's current line (SPCHI_channelLines): the same entry id counts a repeat, another one replaces
 * it with count 1.
 *
 * @param id  the channel
 * @return the number of lines sent, 0 when the list is not this channel's
 */
int SPCHI_playList_impl(int id) {
    SPCHKEY key;
    int ret = 0;
    int n;
    int k;

    if (reqOwned_9BD8(id)) {
        n = SPCHI_playListState.f4;
        for (k = 0; k < n; k++) {
            key = *&SPCHI_playListState.r[k].data.key; /* read through its address: retail forms it first */
            SPCHI_reportEventTags_9BD8(&key, SPCHI_playListState.r[k].f0, SPCHI_playListState.r[k].b8, SPCHI_playListState.r[k].data.words);
            layerHits_9BD8(&key, SPCHI_playListState.r[k].f0, (struct sLayer *)SPCHI_playListState.r[k].f4, ret);
            SPCHI_sendPhraseLines_9BD8(SPCHI_playListState.r[k].f4, &key, ret);
            ret += SPCHI_playListState.r[k].f4[4] >> 2;
            if (k == 0) {
                if (key.entryId == SPCHI_channelLines[id].line.entryId) {
                    SPCHI_channelLines[id].repeatCount++;
                } else {
                    SPCHI_channelLines[id].line = key;
                    SPCHI_channelLines[id].repeatCount = 1;
                }
            }
        }
    }
    SPCHI_resetPlayList();
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_checkConstraints);
#ifdef SKIP_ASM
/**
 * Returns whether a phrase template's set variables agree with the request: each set variable word i must share a bit
 * with request word @p masks [b] of the event's constraint i (3-byte entries after its tag events, count in the high
 * nibble of +0x7).
 *
 * @param eventEntry  the bank event entry
 * @param phrase  the phrase template
 * @param masks  the request's argument words
 * @return 1 when they agree, else 0
 */
int SPCHI_checkConstraints(SPCHEVENT *eventEntry, unsigned char *phrase, int *masks) {
    SPCHTAGWORDS constraint;
    int *varWords;
    SPCHTAG *constraints;
    int n, ok, i;

    n = SPCH_CONSTRAINT_COUNT(eventEntry->counts);
    ok = 1;
    if (n != 0) {
        // ORIGINAL-PTR: both lists sit after variable-length tables (the template's condition offsets, the entry's
        // variant offsets and tags), so their offsets come from those counts, not from a member
        varWords = (int *)(phrase + ((((phrase[4] >> 2) + 3) & 0xFFFFFFFC) + 8));
        constraints = (SPCHTAG *)((unsigned char *)eventEntry +
                                  ((((eventEntry->variantCount * 2) + 3) & 0xFFFFFFFC) + 0xC) +
                                  ((SPCH_TAG_COUNT(eventEntry->counts) * 3 + 3) & ~3));
        for (i = 0; i < n; i++) {
            constraint.id = constraints[i].id;
            constraint.argIndex = constraints[i].argIndex;
            constraint.type = constraints[i].type;
            if (varWords[i] != 0 && !(varWords[i] & masks[constraint.argIndex])) {
                ok = 0;
                break;
            }
        }
    }
    return ok;
}
#endif

INCLUDE_ASM("ealib/spch/spchrule", func_003D9FB0);
