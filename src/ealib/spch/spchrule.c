#include "common.h"
#include "ealib/ealib.h"
#include "ealib/spch.h"
#include "ealib/spchi.h"

// Choosing what to say: a request's sentence template, a row for each of its slots; and the list of lines that then
// plays.
// Several of the inline functions here are also in spchselect.c, out of line.
// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_askApproveHook);
#ifdef SKIP_ASM
int SPCHI_askApproveHook(void) {
    int (*approveHook)(void) = (int (*)(void))SPCHI_hooks.approve;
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
// Returns whether a set of tag values meets a slot's tests (up to 4; a slot with 5 or more fails).
int SPCHI_meetsConditions(SPCHPHRASE *phrase, SPCHSLOT *slot, SPCHARGS *args, unsigned char *tags) {
    int ok = 1;
    int n = slot->numTests;
    int i;

    if (n >= 5) {
        ok = 0;
    } else {
        for (i = 0; i < n; i++) {
            unsigned int value = tags[i];
            unsigned int mask;
            int k;
            unsigned int *mp;
            ok = 0;
            if (value < 32) {
                mask = 1 << value;
                k = slot->test[i];
                mp = &slot->accept[i];
                if (mask & *mp) {
                    if (k == kSPCHTEST_NONE || k == kSPCHTEST_BIND) {
                        ok = 1;
                    } else if (k == kSPCHTEST_BOUND) {
                        unsigned int cond = slot->var[i];
                        if (cond & kSPCHVAR_PHRASE) {
                            int *vars;
                            cond &= 0x7F;
                            vars = SPCHPHRASE_VARS2(phrase);
                            ok = 0;
                            if (mask & vars[cond]) ok = 1;
                        } else {
                            SPCHKEY key;
                            unsigned char *usage;
                            key = args->key;
                            if (SPCHI_getBankUsage(&key, &usage)) {
                                ok = 0;
                                if (value == usage[cond]) ok = 1;
                            }
                        }
                    } else {
                        ok = 0;
                        if (mask & *(args->words + k)) ok = 1; // so spelled: retail adds the index first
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
// Returns whether a row of a speech table may be picked, given the previous pick.
int SPCHI_isRowAllowed(SPCHSELECTION *selection, SPCHTABLE *table, int row) {
    int w = table->rowCount;
    int result = 1;
    if (w < row) {
        result = 0;
    } else {
        int current = selection->entry;
        if (current != -1) {
            int isSet = 0;
            if (current < table->entryCount) {
                int bit = w * current + row;
                unsigned char flags = table->flags;
                int colCount = flags & 0xF;
                int off = 0;
                unsigned char *rowsEnd = SPCHTABLE_TAIL(table, w, colCount);
                unsigned char *matrix;
                int k;
                unsigned char mask;
                if (flags & kSPCHTABLE_SUBSET) {
                    off = (w + 7) / 8 + 1;
                }
                matrix = rowsEnd + off;
                if (table->historyLength != 0) {
                    matrix += table->historyLength + 1;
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
        if (table->flags & kSPCHTABLE_SUBSET) {
            int colCount = SPCHTABLE_COLUMNS(table);
            unsigned char *rowsEnd = SPCHTABLE_TAIL(table, table->rowCount, colCount);
            int k = row / 8;
            unsigned char mask = 1 << (row - k * 8);
            result = (rowsEnd + k)[1] & mask;
        }
    }
out:
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_findCandidates);
#ifdef SKIP_ASM
// SPCHI_hasBindCondition, inline.
static __inline__ int bindsVariable(SPCHSLOT *slot) {
    int i;
    int found = 0;
    int n = slot->numTests;
    for (i = 0; i < n; i++) {
        if (slot->test[i] == kSPCHTEST_BIND) {
            found = 1;
            break;
        }
    }
    return found;
}

// SPCHI_isTableSuitable, inline.
static __inline__ int columnsFit(SPCHSLOT *slot, SPCHTABLE *table, unsigned int *args) {
    int ok = 1;
    int i;
    int kind;
    int colCount;
    int *colMasks;
    colCount = SPCHTABLE_COLUMNS(table);
    colMasks = SPCHTABLE_MASKS(table, table->rowCount, colCount);
    for (i = 0; i < colCount; i++) {
        kind = slot->test[i];
        if (kind != 0 && kind != kSPCHTEST_BOUND && kind != kSPCHTEST_BIND) {
            if (!(colMasks[i] & args[kind])) {
                ok = 0;
                goto out;
            }
        }
    }
out:
    return ok;
}

// SPCHI_addCandidate, inline.
static __inline__ int addRow(SPCHSELECTIONSET *set, int row) {
    int added = 0;
    if (set->numRows < sizeof(set->rows)) {
        set->rows[set->numRows] = row;
        set->numRows++;
        added = 1;
    }
    return added;
}

// SPCHI_bindVariables, inline.
static __inline__ void setVariables(SPCHPHRASE *phrase, SPCHSLOT *slot, unsigned char *vals) {
    int i;
    int n;
    int *vars;
    vars = SPCHPHRASE_VARS2(phrase);
    n = slot->numTests;
    for (i = 0; i < n; i++) {
        if (slot->test[i] == kSPCHTEST_BIND) {
            int var = slot->var[i];
            if (var & kSPCHVAR_PHRASE) {
                var &= 0x7F;
                vars[var] |= 1 << vals[i];
            }
        }
    }
}

// The same for the row that is taken as the last resort.
static __inline__ void setVariablesLast(SPCHPHRASE *phrase, SPCHSLOT *slot, unsigned char *vals) {
    int i;
    int n;
    int *vars;
    vars = (int *)((unsigned char *)phrase + ((((phrase->kind >> 2) + 3) & ~3) + 8) + phrase->varOffset * 4);
    n = slot->numTests;
    for (i = 0; i < n; i++) {
        if (slot->test[i] == kSPCHTEST_BIND && (slot->var[i] & 0x80)) {
            vars[slot->var[i] & 0x7F] |= 1 << vals[i];
        }
    }
}

static __inline__ unsigned char *firstRow(SPCHTABLE *table) {
    return table->rows;
}

// Adds a slot's candidate rows, those of its speech table that fit the request, to the shared row list.
int SPCHI_findCandidates(SPCHSELECTIONSET *set, SPCHPHRASE *phrase, SPCHSELECTION *selection, SPCHSLOT *slot,
                  SPCHARG *args) {
    int rowCount;
    int best;
    int count;
    int bestRow;
    int stride;
    int found;
    int i;
    SPCHTABLE *table;
    unsigned char *vals;
    int recency;
    int ok;
    count = 0;
    best = 0;
    bestRow = -1;
    found = bindsVariable(slot);
    table = SPCHI_tableSlots[selection->table];
    rowCount = table->rowCount;
    if (columnsFit(slot, table, &args->word)) {
        unsigned char *next;
        stride = SPCHTABLE_COLUMNS(table) + 2;
        vals = firstRow(table);
        vals += 2;
        for (i = 0; i < rowCount; i++, vals = next) {
            ok = SPCHI_meetsConditions(phrase, slot, (SPCHARGS *)args, vals);
            next = vals + stride;
            if (ok && SPCHI_isRowAllowed(selection, table, i)) {
                recency = SPCHI_getHistoryRecency(table, i);
                if (recency > 0) {
                    if (best < recency) {
                        best = recency;
                        bestRow = i;
                    }
                } else {
                    count += addRow(set, i);
                    if (found) {
                        setVariables(phrase, slot, vals);
                    }
                }
            }
        }
        if (count == 0 && bestRow != -1) {
            count = addRow(set, bestRow);
            if (found) {
                vals = firstRow(table) + bestRow * stride;
                vals += 2;
                setVariablesLast(phrase, slot, vals);
            }
        }
    }
    return count;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_orderOptionsByWeight);
#ifdef SKIP_ASM
#define OPTION_WEIGHT(p) (((p)->weight & 0x1F) * SPCHI_weightScaleTable[(p)->weight >> 5])

// Orders the options of a set by weighted random draw, without repeats, into out.
void SPCHI_orderOptionsByWeight(SPCHEVENT *event, unsigned char *out) {
    int w[100];
    int n = event->variantCount;
    int total = 0;
    int k;
    int i;
    int pick;
    SPCHPHRASE *option;

    for (i = 0; i < n; i++) {
        option = (SPCHPHRASE *)((unsigned char *)event + event->variantOffsets[i] * 4);
        w[i] = OPTION_WEIGHT(option);
        total += OPTION_WEIGHT(option);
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
        option = (SPCHPHRASE *)((unsigned char *)event + event->variantOffsets[i] * 4);
        if (OPTION_WEIGHT(option) == 0) {
            out[k++] = i;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_checkVariables);
#ifdef SKIP_ASM
// Checks a phrase's chosen rows against its shared variables: returns 1 when they agree, 0 on a conflict or an
// unreadable row.
int SPCHI_checkVariables(SPCHSELECTIONSET *selSet, SPCHPHRASE *phrase) {
    SPCHROWINFO rowInfo;
    int ok = 1;
    int i;
    int varIndex;
    int j;
    int cnt;
    int settled;
    int n;
    int *vars;
    unsigned char *lp;
    SPCHSLOT *slotCond;
    int var;
    int varBits;

    vars = SPCHPHRASE_VARS(phrase);
    for (varIndex = 0; varIndex < phrase->numVars; varIndex++) {
        vars[varIndex] = 0;
    }
    for (i = 11; i >= 0; i--) {
        selSet->slots[i].done = 0;
    }
    cnt = SPCHPHRASE_NUMSLOTS(phrase);
    do {
        settled = 1;
        i = 0;
        if (cnt != 0) {
            lp = phrase->slotOffsets;
            do {
                if (selSet->slots[i].done == 0) {
                    selSet->slots[i].done = 1;
                    slotCond = (SPCHSLOT *)((int *)phrase + lp[i]);
                    n = slotCond->numTests;
                    if (!SPCHI_readRow(SPCHI_tableSlots[selSet->slots[i].table], selSet->rows[selSet->slots[i].cur],
                                       &rowInfo)) {
                        ok = 0;
                        goto out;
                    }
                    for (j = 0; j < n; j++) {
                        var = slotCond->var[j];
                        if (var == kSPCHVAR_NONE) continue;
                        if (!(var & kSPCHVAR_PHRASE)) continue;
                        var &= 0x7F;
                        if (slotCond->test[j] == kSPCHTEST_BOUND) {
                            varBits = vars[var];
                            if (varBits == 0) {
                                selSet->slots[i].done = 0;
                                settled = 0;
                                continue;
                            }
                            if (!((varBits >> rowInfo.tags[j]) & 1)) {
                                ok = 0;
                                goto out;
                            }
                        } else if (slotCond->test[j] == kSPCHTEST_BIND) {
                            vars[var] = 1 << rowInfo.tags[j];
                        }
                    }
                }
                i++;
            } while (i < cnt);
        }
    } while (!settled);
out:
    return ok;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_buildCandidates);
#ifdef SKIP_ASM
// SPCHI_isTemplateModeOk, inline.
static __inline__ int modeOk(SPCHPHRASE *phrase, int mode) {
    int kind;

    kind = phrase->kind & 3;
    if (((kind == 1) && (mode == 2)) || ((kind == 2) && (mode != kind))) {
        return 1;
    }
    return kind == 0;
}

// SPCHI_clearVariables, inline.
static __inline__ void clearVariables(SPCHPHRASE *phrase) {
    int *vars;
    int i;
    vars = SPCHPHRASE_VARS(phrase);
    for (i = 0; i < phrase->numVars; i++) {
        vars[i] = 0;
    }
}

// SPCHI_hasRequiredVariables, inline.
static __inline__ int hasRequiredVariables(SPCHPHRASE *phrase, SPCHSLOT *slot) {
    int ok = 1;
    int i;
    int *vars;
    int n = slot->numTests;
    int var;
    for (i = 0; i < n; i++) {
        if (slot->test[i] == kSPCHTEST_BOUND) {
            var = slot->var[i];
            if (var != kSPCHVAR_NONE && (var & kSPCHVAR_PHRASE)) {
                vars = SPCHPHRASE_VARS2(phrase);
                if (vars != 0) {
                    var &= 0x7F;
                    if (vars[var] == 0) {
                        ok = 0;
                        break;
                    }
                }
            }
        }
    }
    return ok;
}

// SPCHI_resolveSlotTable, inline.
static __inline__ int resolveSlotTable(SPCHSLOT *slot, SPCHARG *args, SPCHSELECTION *out) {
    unsigned short id = slot->tableId;
    unsigned int by = slot->tableBy;
    unsigned int idx = slot->argIndex;
    int r;
    out->entry = -1;
    out->table = -1;
    switch (by) {
    case kSPCHTABLEBY_ID:
        out->table = SPCHI_findTableById(id);
        break;
    case kSPCHTABLEBY_ARG:
        if (idx >= kSPCH_MAXARGS) {
            out->table = -1;
        } else {
            out->table = SPCHI_findTableBySubId(id, args[idx].low);
        }
        break;
    case kSPCHTABLEBY_ENTRY: {
        SPCHARG *arg;
        int table = SPCHI_findTableById(id);
        arg = (SPCHARG *)(idx * 4 + (int)args);
        if (SPCHI_isTableEntryInRange(table, arg->word) != 0) {
            out->entry = arg->low;
        } else {
            table = -1;
        }
        out->table = table;
        break;
    }
    }
    r = out->table;
    if (r <= -1)
        return 0;
    return 1;
}

// Builds the candidate rows of every slot of a phrase template for a request; returns 1 on success.
int SPCHI_buildCandidates(SPCHSELECTIONSET *set, SPCHPHRASE *phrase, SPCHARG *args, int flags, int ignoreMask,
                          int mode) {
    int ret = 1;
    int all;
    int tries = 200;
    int n = SPCHPHRASE_NUMSLOTS(phrase);
    unsigned char *lp;
    int i;

    if (n > kSPCH_MAXSLOTS || !modeOk(phrase, mode) || !SPCHI_matchFlags(flags, ignoreMask, phrase)) {
        ret = 0;
    } else {
        clearVariables(phrase);
        set->numSlots = n;
        do {
            all = 1;
            tries--;
            i = 0;
            if (n != 0) {
                lp = phrase->slotOffsets;
                do {
                    SPCHSELECTION *slot = &set->slots[i];
                    SPCHSLOT *cond = (SPCHSLOT *)((unsigned char *)phrase + lp[i] * 4);
                    if (!hasRequiredVariables(phrase, cond)) {
                        all = 0;
                    } else if (slot->done == 0) {
                        int count;
                        slot->start = set->numRows;
                        if (!resolveSlotTable(cond, args, slot)) {
                            ret = 0;
                            goto out;
                        }
                        count = SPCHI_findCandidates(set, phrase, slot, cond, args);
                        if (count == 0) {
                            ret = 0;
                            goto out;
                        }
                        slot->len = count;
                        slot->done = 1;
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
// SPCHI_getSelectionPercent, inline.
static inline int selectionPercent(SPCHPHRASE *phrase, SPCHSELECTIONSET *h) {
    SPCHROWINFO o;
    int total = 0;
    int i;
    int percent;
    int cnt = SPCHPHRASE_NUMSLOTS(phrase);

    for (i = 0; i < cnt; i++) {
        if (SPCHI_readRow(SPCHI_tableSlots[h->slots[i].table], h->rows[h->slots[i].cur], &o)) {
            total += o.len;
        }
    }
    percent = 0;
    if (SPCHI_bufferSize != 0) {
        percent = total * 100 / SPCHI_bufferSize;
    }
    return percent;
}

// SPCHI_nextCombination, inline.
static inline int nextCombination(SPCHPHRASE *phrase, SPCHSELECTION *slots) {
    int wrap = 0;
    int done = 0;
    int i = SPCHPHRASE_NUMSLOTS(phrase) - 1;
    SPCHSELECTION *p = &slots[i];
    int length = p->len;
    int limit = p->start + length;
    do {
        if (++p->cur < limit) {
            done = 1;
        } else {
            p->cur = p->start;
            if (--i < 0) {
                done = 1;
                wrap = 1;
            }
            p = &slots[i];
            length = p->len;
            limit = p->start + length;
        }
    } while (!done);
    return wrap;
}

// Searches the slots' candidate combinations for one that fits: returns 1 when found, 0 when all were tried. A
// combination fits when its total length is at most thr percent of the buffer (SPCHI_bufferSize; the inlined
// SPCHI_getSelectionPercent, skipped when thr is 0) and, for a template with variables, SPCHI_checkVariables accepts
// it.
int SPCHI_findFittingCombination(SPCHPHRASE *phrase, SPCHSELECTIONSET *selSet, int maxPercent) {
    int ok = 0;
    int wrapped = 0;
    int i;
    int n;
    int percent;

    n = SPCHPHRASE_NUMSLOTS(phrase);
    for (i = 0; i < n; i++) {
        selSet->slots[i].cur = selSet->slots[i].start;
    }
    do {
        ok = 1;
        percent = 0;
        if (maxPercent != 0) {
            percent = selectionPercent(phrase, selSet);
            if (maxPercent < percent) ok = 0;
        }
        if (ok) {
            if (phrase->numVars != 0) {
                if (SPCHI_checkVariables(selSet, phrase) == 0) ok = 0;
            }
        }
        if (!ok) {
            wrapped = nextCombination(phrase, selSet->slots);
        }
    } while (!wrapped && !ok);
    return ok;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_chooseRows);
#ifdef SKIP_ASM
// SPCHI_shuffleCandidates, inline.
static __inline__ void shuffleCandidates(SPCHPHRASE *phrase, SPCHSELECTIONSET *set) {
    int i = 0;
    int j;
    int n = SPCHPHRASE_NUMSLOTS(phrase);
    SPCHSELECTION *e;
    unsigned char *p;
    unsigned char *q;
    unsigned char t;

    for (; i < n; i++) {
        e = &set->slots[i];
        p = &set->rows[e->start];
        for (j = e->len; j >= 2; j--) {
            q = &p[SPCHI_random(j, -1)];
            t = p[j - 1];
            p[j - 1] = *q;
            *q = t;
        }
    }
}

// SPCHI_storeBoundTags, inline.
static __inline__ void storeBoundTags(SPCHKEY *key, SPCHSELECTIONSET *set, SPCHPHRASE *phrase) {
    SPCHROWINFO o;
    unsigned char *out;
    int n;
    int i;
    int j;
    SPCHSLOT *c;

    if (SPCHI_getBankUsage(key, &out) != 0) {
        i = 0;
        n = SPCHPHRASE_NUMSLOTS(phrase);
        for (; i < n; i++) {
            c = (SPCHSLOT *)((int *)phrase + phrase->slotOffsets[i]);
            for (j = 0; j < c->numTests; j++) {
                if (c->test[j] == kSPCHTEST_BIND && !(c->var[j] & kSPCHVAR_PHRASE)) {
                    if (SPCHI_readRow(SPCHI_tableSlots[set->slots[i].table], set->rows[set->slots[i].cur], &o)) {
                        out[c->var[j]] = o.tags[j];
                    }
                }
            }
        }
    }
}

// Chooses the rows a phrase plays from its slots' candidates; returns 1 on success.
int SPCHI_chooseRows(SPCHKEY *speechKey, SPCHSELECTIONSET *selSet, SPCHPHRASE *phrase, int mode, int maxPercent) {
    int ok;
    int i;
    int n;

    if (mode == 1 || phrase->numVars != 0) {
        shuffleCandidates(phrase, selSet);
        ok = SPCHI_findFittingCombination(phrase, selSet, mode != 2 ? maxPercent : 0);
    } else {
        ok = 1;
        n = SPCHPHRASE_NUMSLOTS(phrase);
        for (i = 0; i < n; i++) {
            if (selSet->slots[i].len == 0) {
                ok = 0;
                goto end;
            }
            selSet->slots[i].cur = selSet->slots[i].start + SPCHI_random(selSet->slots[i].len, selSet->slots[i].table);
        }
    }
    storeBoundTags(speechKey, selSet, phrase);
end:
    return ok;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_sendPhraseLines);
#ifdef SKIP_ASM
// SPCHI_removeFromSubset, inline.
static __inline__ void removeFromSubset(SPCHTABLE *table, int row) {
    int n = SPCHTABLE_COLUMNS(table);
    int q = row / 8;
    unsigned char *p = SPCHTABLE_TAIL(table, table->rowCount, n) + (q + 1);
    *p &= ~(1 << (row - q * 8));
}

// Sends a phrase's lines to the speech play callback and returns their total length as a percentage of the buffer.
int SPCHI_sendPhraseLines(SPCHPHRASE *phrase, SPCHKEY *key, int firstLine) {
    SPCHROWINFO rowInfo;
    SPCHLINE line;
    int bankSubId;
    int regKey;
    int total;
    int cnt;
    int n;
    int percent;
    int start;
    int tableLen;
    int slot;
    int row;
    SPCHPLAYLINE *listEntry;
    SPCHTABLE *table;

    total = 0;
    percent = 0;
    regKey = 0;
    if (SPCHI_hooks.play != 0) {
        SPCHI_getBankSubId(key, &bankSubId);
        SPCHI_getBankRegKey(key, &regKey);
        n = SPCHPHRASE_NUMSLOTS(phrase);
        if (n != 0) {
            cnt = n;
            listEntry = SPCHI_playListState.lines + firstLine;
            do {
                slot = listEntry->table;
                table = SPCHI_tableSlots[slot];
                row = listEntry->row;
                if ((table->flags & kSPCHTABLE_SUBSET) && SPCHI_dropPlayedRowsFlag != 0) {
                    removeFromSubset(table, row);
                }
                if (SPCHI_readRow(table, row, &rowInfo)) {
                    tableLen = table->totalLength * ((table->startScale + 1) << 8);
                    start = rowInfo.start;
                    if (listEntry->entry != -1) {
                        start = listEntry->entry * tableLen + start;
                    }
                    line.start = start;
                    line.table = slot;
                    total += rowInfo.len;
                    line.len = rowInfo.len;
                    line.key = *key;
                    line.bankSubId = bankSubId;
                    line.regKey = regKey;
                    line.tableSubId = table->subId;
                    SPCHI_hooks.play(&line);
                    SPCHI_recordHistory(table, row);
                }
                cnt--;
                listEntry++;
            } while (cnt != 0);
        }
        percent = 0;
        if (SPCHI_bufferSize != 0) {
            percent = total * 100 / SPCHI_bufferSize;
        }
    }
    return percent;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_resetPlayList);
#ifdef SKIP_ASM
// Resets the speech play list (SPCHI_playListState): channel -1, both counts 0, the 8 phrase records cleared and the
// 0x30 line entries set to (-1, -1, 0, 0).
void SPCHI_resetPlayList(void) {
    int i;
    SPCHI_playListState.channel = -1;
    SPCHI_playListState.phraseCount = 0;
    SPCHI_playListState.lineCount = 0;
    for (i = 0; i < kSPCH_MAXPHRASES; i++) {
        SPCHI_playListState.phrases[i].event = 0;
        SPCHI_playListState.phrases[i].phrase = 0;
        SPCHI_playListState.phrases[i].variant = 0;
        SPCHI_playListState.phrases[i].used = 0;
        SPCHI_playListState.phrases[i].unk_0B = 0;
    }
    for (i = 0; i < kSPCH_MAXPLAYLINES; i++) {
        SPCHI_playListState.lines[i].table = -1;
        SPCHI_playListState.lines[i].entry = -1;
        SPCHI_playListState.lines[i].row = 0;
        SPCHI_playListState.lines[i].unk_06 = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_appendPhrase);
#ifdef SKIP_ASM
// Appends a built phrase to the speech play list (SPCHI_playListState) for channel id, when the list is free or
// already that channel's.
void SPCHI_appendPhrase(SPCHSELECTIONSET *selSet, int channel, SPCHEVENT *event, SPCHPHRASE *phrase, int variant,
                        int *args) {
    int n;
    int i;
    int cnt;
    int j;

    if (SPCHI_playListState.channel < 0 || SPCHI_playListState.channel == channel) {
        n = SPCHI_playListState.phraseCount++;
        if (n < kSPCH_MAXPHRASES) {
            SPCHI_playListState.channel = channel;
            SPCHI_playListState.phrases[n].event = event;
            SPCHI_playListState.phrases[n].phrase = phrase;
            SPCHI_playListState.phrases[n].variant = variant;
            for (i = 0; i < kSPCH_MAXARGS; i++) {
                SPCHI_playListState.phrases[n].args.words[i] = args[i];
            }
            SPCHI_playListState.phrases[n].used = 1;
            cnt = SPCHPHRASE_NUMSLOTS(phrase);
            j = SPCHI_playListState.lineCount;
            for (i = 0; i < cnt; i++) {
                SPCHI_playListState.lines[j + i].table = selSet->slots[i].table;
                SPCHI_playListState.lines[j + i].entry = selSet->slots[i].entry;
                SPCHI_playListState.lines[j + i].row = selSet->rows[selSet->slots[i].cur];
            }
            SPCHI_playListState.lineCount += cnt;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrule", SPCHI_playList);
#ifdef SKIP_ASM
// FAKEMATCH: `*&` read of the record's key (key = *&...data.key) forms its address first; plain form 94.29%.

// SPCHI_reportSlotTags, inline.
static __inline__ void reportSlotTags(SPCHKEY *key, SPCHEVENT *event, SPCHPHRASE *phrase, int firstLine) {
    SPCHROWINFO o;
    int bankSubId;
    int i;
    int j;
    int cnt;
    unsigned char *vars;
    SPCHTABLE *table;
    unsigned char b;
    int tagId;
    unsigned int row;
    int64_t bit;

    if (SPCHI_hooks.reportTag != 0) {
        SPCHI_getBankSubId(key, &bankSubId);
        cnt = SPCHPHRASE_NUMSLOTS(phrase);
        for (i = 0; i < cnt; i++) {
            vars = (unsigned char *)phrase + phrase->slotOffsets[i] * 4 + 0xC;
            for (j = 0; j < 4; j++) {
                if ((b = vars[j]) != kSPCHVAR_NONE) {
                    tagId = SPCHI_getTagId(event, b);
                    row = SPCHI_playListState.lines[i + firstLine].row;
                    table = SPCHI_tableSlots[SPCHI_playListState.lines[i + firstLine].table];
                    if (SPCHI_readRow(table, row, &o)) {
                        bit = 1 << o.tags[j];
                        SPCHI_hooks.reportTag(key, tagId, (int)bit, bankSubId);
                    }
                }
            }
        }
    }
}

// SPCHI_hasPlayList, inline.
static __inline__ int hasPlayList(int channel) {
    int pending = 0;
    if (SPCHI_playListState.channel == channel)
        pending = SPCHI_playListState.phraseCount > 0;
    return pending;
}

// Plays the speech play list when it belongs to channel id, then clears it (SPCHI_resetPlayList); returns the number
// of lines sent.
int SPCHI_playList(int channel) {
    SPCHKEY key;
    int ret = 0;
    int n;
    int k;

    if (hasPlayList(channel)) {
        n = SPCHI_playListState.phraseCount;
        for (k = 0; k < n; k++) {
            key = *&SPCHI_playListState.phrases[k].args.key; // so spelled: retail forms the address first
            SPCHI_reportEventTags(&key, SPCHI_playListState.phrases[k].event, SPCHI_playListState.phrases[k].variant,
                                  SPCHI_playListState.phrases[k].args.words);
            reportSlotTags(&key, SPCHI_playListState.phrases[k].event, SPCHI_playListState.phrases[k].phrase, ret);
            SPCHI_sendPhraseLines(SPCHI_playListState.phrases[k].phrase, &key, ret);
            ret += SPCHI_playListState.phrases[k].phrase->kind >> 2;
            if (k == 0) {
                if (key.entryId == SPCHI_channelLines[channel].line.entryId) {
                    SPCHI_channelLines[channel].repeatCount++;
                } else {
                    SPCHI_channelLines[channel].line = key;
                    SPCHI_channelLines[channel].repeatCount = 1;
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
// Returns whether a phrase template's set variables agree with the request: each set variable word i must share a bit
// with request word masks [b] of the event's constraint i.
int SPCHI_checkConstraints(SPCHEVENT *event, SPCHPHRASE *phrase, int *args) {
    SPCHTAGWORDS constraint;
    int *bound;
    SPCHTAG *constraints;
    int n, ok, i;

    n = SPCH_CONSTRAINT_COUNT(event->counts);
    ok = 1;
    if (n != 0) {
        bound = (int *)((unsigned char *)phrase + ((((phrase->kind >> 2) + 3) & 0xFFFFFFFC) + 8));
        constraints = (SPCHTAG *)((unsigned char *)event +
                                  ((((event->variantCount * 2) + 3) & 0xFFFFFFFC) + 0xC) +
                                  ((SPCH_TAG_COUNT(event->counts) * 3 + 3) & ~3));
        for (i = 0; i < n; i++) {
            constraint.id = constraints[i].id;
            constraint.argIndex = constraints[i].argIndex;
            constraint.type = constraints[i].type;
            if (bound[i] != 0 && !(bound[i] & args[constraint.argIndex])) {
                ok = 0;
                break;
            }
        }
    }
    return ok;
}
#endif

INCLUDE_ASM("ealib/spch/spchrule", SPCHI_buildPhrase);
