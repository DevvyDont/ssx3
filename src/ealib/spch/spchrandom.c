#include "common.h"
#include "ealib/ealib.h"
#include "ealib/spch.h"

/* A speech table row as SPCHI_readRow reads it. */
struct sShapeInfo { int len; int start; int n; unsigned char col[4]; };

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
int SPCHI_getClock(void);
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrandom", SPCHI_nextRandom);
#ifdef SKIP_ASM
/**
 * Advances the speech random generator and returns its top word.
 *
 * The state is six words at SPCHI_randomState: the last one is incremented every call and added, with carries, into the words
 * above it.
 *
 * @return the new top word
 */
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
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
typedef struct { unsigned short val; unsigned short key; } Hist_B5C0;
extern Hist_B5C0 SPCHI_randomHistory_B5C0[] __asm__("SPCHI_randomHistory");

/**
 * Returns a random number below @p range; with a key it tries to avoid the key's recent results.
 *
 * Without a key (-1) one draw is returned. Otherwise up to 32 draws are made until one is not among the last min(@p
 * range / 2, 10) results kept for that key in the 32-entry history (SPCHI_randomHistory), keeping the draw whose repeat is
 * oldest; the kept value is recorded under the key. Quirk: it returns the last draw rather than the kept value, so
 * after 32 repeating draws the history records a value that was not returned.
 *
 * @param range  the number of values
 * @param key  the history key (a table slot), or -1
 * @return the drawn value
 */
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
                if (SPCHI_randomHistory_B5C0[idx].key == kk) {
                    i++;
                    if (SPCHI_randomHistory_B5C0[idx].val == draw) {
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
    SPCHI_randomHistory_B5C0[SPCHI_randomHistoryPos].val = kept;
    SPCHI_randomHistory_B5C0[SPCHI_randomHistoryPos].key = kk;
    return draw;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrandom", SPCHI_seedRandom);
#ifdef SKIP_ASM
struct P_B790 {
    unsigned short a;
    unsigned short b;
};
extern struct P_B790 SPCHI_randomHistory_B790[32] __asm__("SPCHI_randomHistory");

/**
 * Seeds the speech random generator from @p seed (SPCHI_randomState, six words from seed + (seed << 16) and fixed constants)
 * and clears its 32-entry history (SPCHI_randomHistory, 0xFFFF) and position (SPCHI_randomHistoryPos).
 *
 * @param seed  the seed (SPCH_Init's "rNum")
 */
void SPCHI_seedRandom(int seed) {
    int i;
    unsigned int state;

    for (i = 0; i < 32; i++) {
        SPCHI_randomHistory_B790[i].a = 0xFFFF;
        SPCHI_randomHistory_B790[i].b = 0xFFFF;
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
/**
 * Reads row @p idx of a speech table: its sample start, length and column tags; returns 1, or 0 for a row past the row
 * count (+0x5).
 *
 * A row is 2 start bytes then one tag per column (+0x4 low nibble). An alias row (start bit 0x80) takes its start from
 * the row its second byte names. Starts are scaled by (+0x7 + 1) << 8; the length runs to the next row that is not an
 * alias, or to the table's total (+0x8) after the last row. @p info is reset first (start -1, tags 0xFF).
 *
 * @param shp  the speech table
 * @param idx  the row
 * @param info  receives length, start, column count and tags
 * @return 1 when the row exists, else 0
 */
int SPCHI_readRow(unsigned char *shp, int idx, struct sShapeInfo *info) {
    unsigned char *row;
    unsigned char *next;
    int n, stride, i, scale, start, cnt;
    int res = 0;
    int done = 0;
    int end = 0;

    info->start = -1;
    info->len = 0;
    info->n = 0;
    info->col[0] = 0xFF;
    info->col[1] = 0xFF;
    info->col[2] = 0xFF;
    info->col[3] = 0xFF;
    if (idx < shp[5]) {
        row = shp + 0xC;
        n = shp[4] & 0xF;
        stride = n + 2;
        info->n = n;
        row += idx * stride;
        for (i = 0; i < n; i++) {
            info->col[i] = row[i + 2];
        }
        if (row[0] & 0x80) {
            idx = row[1];
            row = shp + 0xC;
            row += idx * stride;
        }
        next = row + stride;
        idx++;
        scale = (shp[7] + 1) << 8;
        start = (row[0] << 8) + row[1];
        start *= scale;
        info->start = start;
        cnt = shp[5];
        while (done == 0) {
            if (idx >= cnt) {
                done = 1;
                end = ((SPCHTABLEHDR *)shp)->totalLength * scale;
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
/**
 * Resets a speech row info: length 0, start -1, column count 0, tags 0xFF.
 *
 * @param info  the row info
 */
void SPCHI_resetRowInfo(struct sShapeInfo *info) {
    info->start = -1;
    info->len = 0;
    info->n = 0;
    info->col[0] = 0xFF;
    info->col[1] = 0xFF;
    info->col[2] = 0xFF;
    info->col[3] = 0xFF;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrandom", SPCHI_getClock);
#ifdef SKIP_ASM
extern int (*D_0044FFB0[])();

/**
 * Returns the speech clock: the time source D_0044FFB0 (SPCHI_callbackBlock +0x8, TIMER_gettick from SPCH_Init), or 0 when none
 * is set.
 *
 * @return the time
 */
int SPCHI_getClock(void) {
    int now = 0;
    if (D_0044FFB0[0] != 0) {
        now = D_0044FFB0[0]();
    }
    return now;
}
#endif
