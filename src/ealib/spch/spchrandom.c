#include "common.h"
#include "ealib/ealib.h"
#include "ealib/spch.h"
#include "ealib/spchi.h"

// The speech library's random numbers, with a memory of what was drawn; and reading a row of a table.
// Matched in part in candidtheartist's (github.com/candidtheartist/ssx3) fork.

//100%
INCLUDE_ASM("ealib/spch/spchrandom", SPCHI_nextRandom);
#ifdef SKIP_ASM
// Advances the speech random generator and returns its top word.
unsigned int SPCHI_nextRandom(void) {
    unsigned int sum, carry, n;

    sum = SPCHI_randomState[5] + SPCHI_randomState[4];
    carry = 0;
    if (sum < SPCHI_randomState[5] || sum < SPCHI_randomState[4]) {
        carry = 1;
    }
    SPCHI_randomState[4] = sum;
    sum = sum + SPCHI_randomState[3] + carry;
    carry = sum < SPCHI_randomState[3];
    SPCHI_randomState[3] = sum;
    sum = sum + SPCHI_randomState[2] + carry;
    carry = sum < SPCHI_randomState[2];
    SPCHI_randomState[2] = sum;
    n = ++SPCHI_randomState[5];
    sum = sum + SPCHI_randomState[1] + carry;
    carry = sum < SPCHI_randomState[1];
    SPCHI_randomState[1] = sum;
    sum = sum + SPCHI_randomState[0] + carry;
    SPCHI_randomState[0] = sum;
    if (n == 0) {
        if (++SPCHI_randomState[4] == 0) {
            if (++SPCHI_randomState[3] == 0) {
                if (++SPCHI_randomState[2] == 0) {
                    if (++SPCHI_randomState[1] == 0) {
                        sum = ++SPCHI_randomState[0];
                    }
                }
            }
        }
    }
    return sum;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrandom", SPCHI_random);
#ifdef SKIP_ASM
// Returns a random number below range; with a key it tries to avoid the key's recent results.
int SPCHI_random(int range, int key) {
    int half = range / 2;
    int tries = 0;
    int done = 0;
    int kept;
    int draw;
    int best = -1;
    int n;
    int idx;
    int found;
    int i;
    int k;
    int stop;
    int kk;

    if (half >= 11) half = 10;
    kept = (SPCHI_nextRandom() >> 16) * range >> 16;
    if (key == -1) return kept;
    kk = key & 0xFFFF;
    do {
        draw = (SPCHI_nextRandom() >> 16) * range >> 16;
        n = half;
        if (n > 32) n = 32;
        idx = SPCHI_randomHistoryPos;
        found = -1;
        i = 0;
        k = 0;
        stop = 0;
        do {
            if (i < n) {
                if (SPCHI_randomHistory[idx].key == kk) {
                    i++;
                    if (SPCHI_randomHistory[idx].value == draw) {
                        stop = 1;
                        found = i - 1;
                    }
                }
            } else {
                stop = 1;
            }
            idx--;
            k++;
            if (idx < 0) idx += 32;
            if (k >= 33) stop = 1;
        } while (!stop);
        if (found == -1) {
            kept = draw;
            done = 1;
        } else if (found > best) {
            best = found;
            kept = draw;
        }
        tries++;
        if (tries >= 32) done = 1;
    } while (!done);
    SPCHI_randomHistoryPos++;
    if (SPCHI_randomHistoryPos >= 32) SPCHI_randomHistoryPos = 0;
    SPCHI_randomHistory[SPCHI_randomHistoryPos].value = kept;
    SPCHI_randomHistory[SPCHI_randomHistoryPos].key = kk;
    return draw;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrandom", SPCHI_seedRandom);
#ifdef SKIP_ASM
// Seeds the speech random generator from seed (SPCHI_randomState, six words from seed + (seed << 16) and fixed
// constants) and clears its 32-entry history (SPCHI_randomHistory, 0xFFFF) and position (SPCHI_randomHistoryPos).
void SPCHI_seedRandom(int seed) {
    int i;
    unsigned int state;

    for (i = 0; i < 32; i++) {
        SPCHI_randomHistory[i].value = 0xFFFF;
        SPCHI_randomHistory[i].key = 0xFFFF;
    }
    seed += seed << 16;
    state = seed + 0xF22D0E56;
    SPCHI_randomState[0] = state;
    state += 0x96041893;
    SPCHI_randomState[1] = state;
    state += 0x3DF3B646;
    SPCHI_randomState[2] = state;
    state += 0x40DDE76D;
    SPCHI_randomState[3] = state;
    state += 0x97327AE1;
    SPCHI_randomState[4] = state;
    state += 0xD1A9FBE7;
    SPCHI_randomHistoryPos = 0;
    SPCHI_randomState[5] = state;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrandom", SPCHI_readRow);
#ifdef SKIP_ASM
// Reads row idx of a speech table: its sample start, length and column tags; returns 1, or 0 for a row past the row
// count.
int SPCHI_readRow(SPCHTABLE *table, int idx, SPCHROWINFO *info) {
    unsigned char *row;
    unsigned char *next;
    int n, stride, i, scale, start, cnt;
    int res = 0;
    int done = 0;
    int end = 0;

    info->start = -1;
    info->len = 0;
    info->columns = 0;
    info->tags[0] = 0xFF;
    info->tags[1] = 0xFF;
    info->tags[2] = 0xFF;
    info->tags[3] = 0xFF;
    if (idx < table->rowCount) {
        row = table->rows;
        n = SPCHTABLE_COLUMNS(table);
        stride = n + 2;
        info->columns = n;
        row += idx * stride;
        for (i = 0; i < n; i++) {
            info->tags[i] = row[i + 2];
        }
        if (row[0] & 0x80) {
            idx = row[1];
            row = table->rows;
            row += idx * stride;
        }
        next = row + stride;
        idx++;
        scale = (table->startScale + 1) << 8;
        start = (row[0] << 8) + row[1];
        start *= scale;
        info->start = start;
        cnt = table->rowCount;
        while (done == 0) {
            if (idx >= cnt) {
                done = 1;
                end = table->totalLength * scale;
            } else if (next[0] & 0x80) {
                next += stride;
                idx++;
            } else {
                done = 1;
                end = (next[0] << 8) + next[1];
                end *= scale;
            }
        }
        info->len = end - start;
        res = 1;
    }
    return res;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrandom", SPCHI_resetRowInfo);
#ifdef SKIP_ASM
// Resets a speech row info: length 0, start -1, column count 0, tags 0xFF.
void SPCHI_resetRowInfo(SPCHROWINFO *info) {
    info->start = -1;
    info->len = 0;
    info->columns = 0;
    info->tags[0] = 0xFF;
    info->tags[1] = 0xFF;
    info->tags[2] = 0xFF;
    info->tags[3] = 0xFF;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrandom", SPCHI_getClock);
#ifdef SKIP_ASM
int SPCHI_getClock(void) {
    int now = 0;
    if (SPCHI_callbackBlock.getClock != 0) {
        now = SPCHI_callbackBlock.getClock();
    }
    return now;
}
#endif
