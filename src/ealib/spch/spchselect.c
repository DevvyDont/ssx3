#include "common.h"
#include "ealib/ealib.h"
#include "ealib/spch.h"
#include "ealib/spchi.h"

// What a request can be said with: the conditions of a sentence template's slots, the rows that fit, the combinations
// of them; and the questions to the game about a tag. Most of it is inline in spchrule.c too.
// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_getBankIds);
#ifdef SKIP_ASM
void SPCHI_getBankIds(void *data, int *bankIdOut, int *subIdOut) {
    SPCHBANKHDR *bank = data;

    *bankIdOut = bank->bankId;
    *subIdOut = bank->subId;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCH_setClockOffset);
#ifdef SKIP_ASM
// Sets the speech clock offset SPCHI_clockOffset, added to the time source when SPCHI_pickRequest ages requests.
void SPCH_setClockOffset(int timeOffset) {
    SPCHI_clockOffset = timeOffset;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_getOptionWeight);
#ifdef SKIP_ASM
// Returns an option's weight from its first byte: the low 5 bits times the scale SPCHI_weightScaleTable [top 3 bits]
// (as in SPCHI_orderOptionsByWeight).
unsigned int SPCHI_getOptionWeight(unsigned int weightByte) {
    weightByte &= 0xFF;
    return (weightByte & 0x1F) * SPCHI_weightScaleTable[weightByte >> 5];
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_hasPlayList);
#ifdef SKIP_ASM
// Returns whether the speech play list belongs to channel x and holds phrases.
int SPCHI_hasPlayList(int channel) {
    int pending = 0;
    if (SPCHI_playListState.channel == channel)
        pending = SPCHI_playListState.phraseCount > 0;
    return pending;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_buildRequest);
#ifdef SKIP_ASM
// Builds speech request idx into the play list; returns the result, negative results as 0.
int SPCHI_buildRequest(int request) {
    SPCHARGS *reqArgs = &SPCHI_requestState.requests[request].args;
    int result;
    int i;
    int k;

    result = SPCHI_buildPhrase(reqArgs);
    if (result == 0 && SPCHI_hooks.retry != 0) {
        i = 0;
        do {
            k = SPCHI_hooks.retry(i, reqArgs);
            if (k >= 0) {
                result = SPCHI_buildPhrase(reqArgs);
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
// Binds a slot's variables: for each condition of kind 0xFE whose target has bit 0x80, ORs bit values [i] into the
// phrase template's variable word [target & 0x7F].
void SPCHI_bindVariables(SPCHPHRASE *phrase, SPCHSLOT *slot, unsigned char *values) {
    int i;
    signed char n;
    unsigned char cond;
    int *base;
    int *w;
    i = 0;
    n = slot->numTests;
    // A template's variable words follow its variable-length slot list, so their offset comes from the slot count
    // (a word's address is summed as an integer below: every pointer form reorders the add)
    base = SPCHPHRASE_VARS(phrase);
    if (n > 0) {
        unsigned char *entry = slot->var;
        do {
            if (entry[-8] == kSPCHTEST_BIND) {
                cond = entry[0];
                if (cond & kSPCHVAR_PHRASE) {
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
// Returns whether any of a slot's conditions is a bind (kind 0xFE).
int SPCHI_hasBindCondition(SPCHSLOT *slot) {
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
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_resolveSlotTable);
#ifdef SKIP_ASM
// Resolves a phrase slot's speech table from its reference; the out-of-line copy of the step SPCHI_buildCandidates
// inlines.
int SPCHI_resolveSlotTable(SPCHSLOT *slot, SPCHARG *args, SPCHSELECTION *out) {
    unsigned int idx = slot->argIndex;
    unsigned int kind = slot->tableBy;
    unsigned short id = slot->tableId;
    int handle;
    out->entry = -1;
    out->table = -1;
    switch (kind) {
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
    case kSPCHTABLEBY_ENTRY:
        handle = SPCHI_findTableById(id);
        if (SPCHI_isTableEntryInRange(handle, args[idx].word) != 0) {
            out->entry = args[idx].low;
        } else {
            handle = -1;
        }
        out->table = handle;
        break;
    }
    if (out->table > -1) return 1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_removeFromSubset);
#ifdef SKIP_ASM
// Clears row index's bit in a random-subset speech table's subset mask (marks it used), as SPCHI_sendPhraseLines does
// inline.
void SPCHI_removeFromSubset(SPCHTABLE *table, int index) {
    int colCount;
    int byteIndex;
    unsigned char *maskByte;

    colCount = SPCHTABLE_COLUMNS(table);
    byteIndex = index / 8;
    maskByte = SPCHTABLE_TAIL(table, table->rowCount, colCount)
               + (byteIndex + 1);
    *maskByte &= ~(1 << (index - byteIndex * 8));
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_testBit);
#ifdef SKIP_ASM
// Returns bit index of a byte-packed bit array (nonzero when set).
int SPCHI_testBit(unsigned char *bits, int index) {
    int temp_3 = index / 8;
    unsigned char mask = 1 << (index - temp_3 * 8);
    return bits[temp_3] & mask;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_isTransitionAllowed);
#ifdef SKIP_ASM
// Returns the transition bit for row bit after the previous row in a speech table's matrix: the test
// SPCHI_isRowAllowed inlines. 0 when the previous row is not below the entry count.
int SPCHI_isTransitionAllowed(SPCHSELECTION *selection, SPCHTABLE *table, int bit) {
    int current = selection->entry;
    int res = 0;
    if (current < table->entryCount) {
        int k = 0;
        unsigned char *matrix, *rowsEnd;
        unsigned char mask;
        int idx;
        bit += table->rowCount * current;
        rowsEnd = SPCHTABLE_TAIL(table, table->rowCount, SPCHTABLE_COLUMNS(table));
        if (table->flags & kSPCHTABLE_SUBSET) {
            k = (table->rowCount + 7) / 8 + 1;
        }
        matrix = rowsEnd + k;
        if (table->historyLength) {
            matrix += table->historyLength + 1;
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
// Appends a row to a selection set's candidate list.
int SPCHI_addCandidate(SPCHSELECTIONSET *list, int value) {
    int added = 0;
    if (list->numRows < 200U) {
        added = 1;
        list->rows[list->numRows] = value;
        list->numRows++;
    }
    return added;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_isTableSuitable);
#ifdef SKIP_ASM
// Returns whether a speech table suits a slot condition: for each table column whose condition kind names an argument
// word (not 0, 0xFE or 0xFF), the table's column mask (after its rows) must share a bit with that word.
int SPCHI_isTableSuitable(SPCHSLOT *slot, SPCHTABLE *table, int *args) {
    int *colMasks;
    int n;
    int ok;
    int i;
    unsigned char test;

    ok = 1;
    n = SPCHTABLE_COLUMNS(table);
    i = 0;
    colMasks = SPCHTABLE_MASKS(table, table->rowCount, n);
    if (n != 0) {
        do {
            test = slot->test[i];
            if (test != 0 && test != kSPCHTEST_BOUND && test != kSPCHTEST_BIND) {
                if (!(colMasks[i] & args[test])) {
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
// Returns a length as a percentage of the speech buffer size SPCHI_bufferSize (0 when the size is 0).
int SPCHI_lengthToPercent(int len) {
    int percent = 0;

    if (SPCHI_bufferSize != 0) {
        percent = len * 100 / SPCHI_bufferSize;
    }
    return percent;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_getSelectionPercent);
#ifdef SKIP_ASM
// Returns the total length of a selection's current rows as a percentage of the speech buffer size SPCHI_bufferSize;
// the out-of-line copy of the helper SPCHI_findFittingCombination inlines.
int SPCHI_getSelectionPercent(SPCHPHRASE *phrase, SPCHSELECTIONSET *selSet) {
    SPCHROWINFO rowInfo;
    int total = 0;
    int i;
    int pct;
    int cnt = SPCHPHRASE_NUMSLOTS(phrase);

    for (i = 0; i < cnt; i++) {
        if (SPCHI_readRow(SPCHI_tableSlots[selSet->slots[i].table], selSet->rows[selSet->slots[i].cur],
                                       &rowInfo)) {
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
// Returns whether a bank entry may play again on a channel: 0 when it is the channel's current line
// (SPCHI_channelLines) and its repeat limit has been reached.
int SPCHI_canRepeatEntry(SPCHEVENT *event, int channel) {
    int allowed = 1;
    if (event->id == SPCHI_channelLines[channel].line.entryId) {
        int maxRepeat = event->maxRepeat;
        if (maxRepeat > 0) {
            if (!(SPCHI_channelLines[channel].repeatCount < maxRepeat)) {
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
// Returns whether a phrase template's kind suits a request mode: kind 0 always, 1 only in mode 2, 2 in any other
// mode.
int SPCHI_isTemplateModeOk(SPCHPHRASE *phrase, int mode) {
    int kind;

    kind = phrase->kind & 3;
    if (((kind == 1) && (mode == 2)) || ((kind == 2) && (mode != kind))) {
        return 1;
    }
    return kind == 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_clearVariables);
#ifdef SKIP_ASM
// Clears a phrase template's variable words.
void SPCHI_clearVariables(SPCHPHRASE *phrase) {
    int *vars;
    int i;
    vars = (int *)SPCHPHRASE_VARS(phrase);
    for (i = 0; i < phrase->numVars; i++) {
        vars[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_hasRequiredVariables);
#ifdef SKIP_ASM
// Returns whether every variable a slot requires (kind 0xFF with target bit 0x80) is already set in the phrase
// template; the check SPCHI_buildCandidates inlines.
int SPCHI_hasRequiredVariables(SPCHPHRASE *phrase, SPCHSLOT *slot) {
    int ok = 1;
    int i;
    int *tab;
    int n = slot->numTests;
    int cond;
    for (i = 0; i < n; i++) {
        if (slot->test[i] == kSPCHTEST_BOUND) {
            cond = slot->var[i];
            if (cond != kSPCHVAR_NONE && (cond & kSPCHVAR_PHRASE)) {
                tab = SPCHPHRASE_VARS2(phrase);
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
// Shuffles each slot's candidate rows in a selection set (Fisher-Yates with SPCHI_random), as SPCHI_chooseRows does
// inline.
void SPCHI_shuffleCandidates(SPCHPHRASE *phrase, SPCHSELECTIONSET *selSet) {
    int i = 0;
    int j;
    int n = SPCHPHRASE_NUMSLOTS(phrase);
    SPCHSELECTION *entry;
    unsigned char *items;
    unsigned char *pick;
    unsigned char swap;

    for (; i < n; i++) {
        entry = &selSet->slots[i];
        items = &selSet->rows[entry->start];
        for (j = entry->len; j >= 2; j--) {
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
// Steps a selection's slots to the next combination of candidates, last slot fastest (an odometer); returns 1 when it
// wrapped past the last combination.
int SPCHI_nextCombination(SPCHPHRASE *phrase, SPCHSELECTION *slots) {
    int wrap = 0;
    int done = 0;
    int i = SPCHPHRASE_NUMSLOTS(phrase) - 1;
    SPCHSELECTION *slot = &slots[i];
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
// Picks a random candidate for a selection slot: current = first + SPCHI_random.
int SPCHI_pickRandomCandidate(SPCHSELECTION *selection) {
    selection->cur = (signed char)(selection->start + SPCHI_random(selection->len, selection->table));
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_storeBoundTags);
#ifdef SKIP_ASM
// Stores the chosen rows' tags for a phrase's bind columns (kind 0xFE without a variable) in the usage area of the
// bank for speechKey (SPCHI_getBankUsage); the step SPCHI_chooseRows inlines.
void SPCHI_storeBoundTags(SPCHKEY *speechKey, SPCHSELECTIONSET *selSet, SPCHPHRASE *phrase) {
    SPCHROWINFO rowInfo;
    unsigned char *out;
    int n;
    int i;
    int j;
    SPCHSLOT *slotCond;

    if (SPCHI_getBankUsage(speechKey, &out) != 0) {
        i = 0;
        n = SPCHPHRASE_NUMSLOTS(phrase);
        for (; i < n; i++) {
            slotCond = (SPCHSLOT *)((int *)phrase + phrase->slotOffsets[i]);
            for (j = 0; j < slotCond->numTests; j++) {
                if (slotCond->test[j] == kSPCHTEST_BIND && !(slotCond->var[j] & 0x80)) {
                    if (SPCHI_readRow(SPCHI_tableSlots[selSet->slots[i].table], selSet->rows[selSet->slots[i].cur],
                                           &rowInfo)) {
                        out[slotCond->var[j]] = rowInfo.tags[j];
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
void SPCHI_reportSlotTags(SPCHKEY *speechKey, SPCHEVENT *event, SPCHPHRASE *phrase, int firstLine) {
    SPCHROWINFO rowInfo;
    int bankSubId;
    int i;
    int j;
    int cnt;
    unsigned char *vars;
    SPCHTABLE *table;
    unsigned char tagRef;
    int tagId;
    unsigned int row;
    int64_t tagBit;

    if (SPCHI_hooks.reportTag != 0) {
        SPCHI_getBankSubId(speechKey, &bankSubId);
        cnt = SPCHPHRASE_NUMSLOTS(phrase);
        for (i = 0; i < cnt; i++) {
            vars = (unsigned char *)phrase + phrase->slotOffsets[i] * 4 + 0xC;
            for (j = 0; j < 4; j++) {
                tagRef = vars[j];
                if (tagRef != kSPCHVAR_NONE) {
                    tagId = SPCHI_getTagId(event, tagRef);
                    row = SPCHI_playListState.lines[i + firstLine].row;
                    table = SPCHI_tableSlots[SPCHI_playListState.lines[i + firstLine].table];
                    if (SPCHI_readRow(table, row, &rowInfo)) {
                        tagBit = 1 << rowInfo.tags[j];
                        SPCHI_hooks.reportTag(speechKey, tagId, (int)tagBit, bankSubId);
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
// Clears a selection set: both counts and the 12 slots' done flags.
void SPCHI_clearSelectionSet(SPCHSELECTIONSET *selSet) {
    int i;

    selSet->numRows = 0;
    selSet->numSlots = 0;
    for (i = 11; i >= 0; i--) {
        selSet->slots[i].done = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_rollChance);
#ifdef SKIP_ASM
int SPCHI_rollChance(SPCHPHRASE *phrase) {
    return SPCHI_random(100, -1) < (int)phrase->chance;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_reportEventTags);
#ifdef SKIP_ASM
void SPCHI_reportEventTags(SPCHKEY *key, SPCHEVENT *event, int variant, int *args) {
    SPCHTAGWORDS tag;
    int bankSubId;
    int count;
    int i;
    SPCHPHRASE *phrase;
    unsigned char *tags;
    if (SPCHI_hooks.reportTag != 0) {
        SPCHI_getBankSubId(key, &bankSubId);
        count = SPCH_TAG_COUNT(event->counts);
        phrase = (SPCHPHRASE *)((unsigned char *)event + event->variantOffsets[variant] * 4);
        tags = (unsigned char *)event + (((event->variantCount * 2 + 3) & 0x3FC) + 0xC);
        for (i = 0; i < count; i++) {
            int type;
            int tagId;
            int argIndex;
            tag.id = tags[i * 3]; // an SPCHTAG, by the byte: retail adds the index first
            tag.argIndex = tags[i * 3 + 1];
            tag.type = tags[i * 3 + 2];
            type = tag.type;
            tagId = tag.id;
            argIndex = tag.argIndex;
            switch (type) {
            case 0:
            case 3: {
                int n = SPCHPHRASE_NUMSLOTS(phrase);
                int found = 0;
                int k;
                for (k = 0; k < n; k++) {
                    unsigned char *slot = (unsigned char *)phrase + ((unsigned char *)phrase + k)[8] * 4; // an SPCHSLOT
                    int j;
                    if (slot[2] == argIndex) {
                        found = 1;
                        break;
                    }
                    for (j = 0; j < 4; j++) {
                        if ((slot + j)[8] == argIndex) {
                            found = 1;
                            break;
                        }
                    }
                }
                if (found)
                    SPCHI_hooks.reportTag(key, tagId, args[argIndex], bankSubId);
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
// Asks the condition hook about each of a bank event's tags; returns the bits of those that hold.
int SPCHI_askTagConditions(SPCHKEY *speechKey, SPCHEVENT *event, int *args, unsigned char *unknownMask) {
    SPCHTAGWORDS tagEnt;
    int bankSubId;
    int held = 0;
    unsigned char unknown = 0;
    int k = 1;
    int n;
    int j;
    int argValue;
    int hookResult;
    int bit;
    int tagId;
    unsigned char mask;
    SPCHTAG *tags;

    SPCHI_getBankSubId(speechKey, &bankSubId);
    n = SPCH_TAG_COUNT(event->counts);
    tags = (SPCHTAG *)((unsigned char *)event + (((event->variantCount * 2 + 3) & 0x3FC) + 0xC));
    for (; k <= kSPCH_MAXARGS; k++) {
        for (j = 0; j < n; j++) {
            bit = 0;
            tagEnt.id = tags[j].id;
            tagEnt.argIndex = tags[j].argIndex;
            tagEnt.type = tags[j].type;
            if (k == kSPCH_MAXARGS) {
                if (tagEnt.argIndex != 0) continue;
                argValue = 0;
            } else {
                if (tagEnt.argIndex != k) continue;
                argValue = args[k];
            }
            mask = 1 << (7 - j);
            tagId = tagEnt.id;
            if (SPCHI_hooks.askTag != 0) {
                hookResult = SPCHI_hooks.askTag(speechKey, tagId, argValue, bankSubId);
            } else {
                hookResult = -1;
            }
            if (hookResult == 0) {
                bit = 0;
            } else if (hookResult > 0) {
                bit = mask;
            } else {
                unknown |= mask;
            }
            held |= bit;
        }
    }
    *unknownMask = unknown;
    return held;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_matchFlags);
#ifdef SKIP_ASM
// Returns whether a request's flag byte matches a phrase template's flag value on its care bits minus ignoreMask.
int SPCHI_matchFlags(unsigned char flags, unsigned char ignoreMask, SPCHPHRASE *phrase) {
    int careMask = phrase->careFlags & ~ignoreMask;
    return ((phrase->flags ^ flags) & careMask) == 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_getTagId);
#ifdef SKIP_ASM
// Returns the tag id (first byte) of a bank event's tag entry idx, or -1 when idx is 8 or more.
int SPCHI_getTagId(SPCHEVENT *event, unsigned int index) {
    SPCHTAGWORDS tag;
    int result = -1;
    unsigned char *tags = (unsigned char *)event + (((event->variantCount * 2 + 3) & 0x3FC) + 0xC);

    if (index < 8) {
        unsigned char *entry = (unsigned char *)(index * 3 + (unsigned int)tags); // PORT: ptr in int
        tag.id = entry[0];
        tag.argIndex = entry[1];
        tag.type = entry[2];
        result = tag.id;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchselect", SPCHI_templateUsesArg);
#ifdef SKIP_ASM
// Returns whether any slot of a phrase template uses argument word wantedId, as its table argument or in one of its
// four condition kinds; the test SPCHI_reportEventTags inlines.
int SPCHI_templateUsesArg(SPCHPHRASE *phrase, int argIndex) {
    int i, j;
    int found = 0;
    int n = SPCHPHRASE_NUMSLOTS(phrase);
    unsigned char *node = (unsigned char *)phrase; // by the byte: see SPCHI_reportEventTags
    unsigned char *entry;
    for (i = 0; i < n; i++) {
        entry = node + *(node + i + 8) * 4;
        if (entry[2] == argIndex) {
            found = 1;
            break;
        }
        for (j = 0; j < 4; j++) {
            if (*(entry + j + 8) == argIndex) {
                found = 1;
                break;
            }
        }
    }
    return found;
}
#endif
