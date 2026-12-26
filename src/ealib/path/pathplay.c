#include "common.h"
#include "ealib/shape.h"
#include "ealib/sst.h"
#include "ealib/pathlib.h"
#include "libc.h"

INCLUDE_ASM("ealib/path/pathplay", PATHI_executeEvent);

//100%
INCLUDE_ASM("ealib/path/pathplay", PATHI_appendItem);
#ifdef SKIP_ASM
typedef struct { int a, b, c, d; } E_0B18;
typedef struct { int p0, p1, p2; unsigned lo : 16; unsigned idx : 6; unsigned hi : 10; E_0B18 e[1]; } Q_0B18;

/**
 * Appends a 16-byte item to a path event: copies @p src to the item slot the event's 6-bit count (+0xC bits 16-21)
 * points at, after the 16-byte header, and increments the count. No bounds check.
 *
 * @param queue  the event (header followed by its items)
 * @param src  the item to append
 */
void PATHI_appendItem(Q_0B18 *queue, E_0B18 *src) {
    E_0B18 *arr = queue->e;
    unsigned i = queue->idx;
    queue->idx = i + 1;
    arr[i] = *src;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATHI_skipToBlockEnd);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Marks items of a path event as skipped (flag 0x4000000 in +0x8) between unmatched block ends.
 *
 * Walks the 16-byte items after @p base up to @p lim. Items of type 1 (byte +0x9) open a nested block when bits
 * 0x300000 of +0x8 are 0x100000 and close one when they are 0x200000 or 0x300000; a close at nesting depth 0 counts
 * @p n down. Every item reached while @p n is below 1 is flagged, and the walk stops once @p n is below 0: with
 * @p n = 0 it flags up to and including the first unmatched end, with 1 from after the first up to the second. The path
 * interpreter (PATHI_executeEvent) passes the current item's own skip bit as @p n.
 *
 * @param base  the current item
 * @param n  the number of unmatched block ends to pass before flagging
 * @param lim  the event's last item
 */
void PATHI_skipToBlockEnd(char *base, int n, char *lim) {
    int depth = 0;
    char *item = base + 0x10;
    while (item <= lim && n >= 0) {
        if (((unsigned char *)item)[9] == 1) {
            unsigned blockBits = *(unsigned *)(item + 8) & 0x300000;
            if (blockBits == 0x100000) {
                depth++;
            } else if (blockBits == 0x300000) {
                if (depth-- < 1) {
                    n--;
                }
            } else if (blockBits == 0x200000) {
                if (depth-- < 1) {
                    n--;
                }
            }
        }
        if (n < 1) {
            *(unsigned *)(item + 8) |= 0x4000000;
        }
        item += 0x10;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATHI_skipToNextBlock);
#ifdef SKIP_ASM
/**
 * Marks the items after @p base as skipped (flag 0x4000000 in +0x8), up to the next item of type 1 (byte +0x9) or
 * @p limit. Called by the path interpreter (PATHI_executeEvent).
 *
 * @param base  the current item
 * @param limit  the event's last item
 */
void PATHI_skipToNextBlock(unsigned char *base, unsigned char *limit) {
    unsigned char *entry = base + 0x10;

    while (limit >= entry && entry[9] != 1) {
        *(unsigned int *)(entry + 8) |= 0x04000000;
        entry += 0x10;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATHI_skipNextItem);
#ifdef SKIP_ASM
/**
 * Marks the item right after @p base as skipped (flag 0x4000000 in +0x8), if it is not past @p limit.
 *
 * @param base  the current item
 * @param limit  the event's last item
 */
void PATHI_skipNextItem(int base, unsigned int limit) {
    unsigned int temp_4;

    temp_4 = base + 0x10;
    if (limit >= temp_4) {
        (*(int *)((char*)(temp_4) + 8)) = (int) ((*(int *)((char*)(temp_4) + 8)) | 0x04000000);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATH_getVoiceState);
#ifdef SKIP_ASM
extern int PATHI_computeVoiceState(int voice);
extern int PATHI_findVoice(unsigned pathId);

/**
 * Computes the play state of a path voice: PATHI_computeVoiceState on the voice PATHI_findVoice finds. Only
 * referenced from the unwind table.
 *
 * @param pathId  the voice id
 * @return the voice's play state
 */
int PATH_getVoiceState(unsigned pathId) {
    return PATHI_computeVoiceState(PATHI_findVoice(pathId));
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATHI_computeVoiceState);
#ifdef SKIP_ASM
extern int PATHI_getVoiceSegment_0CC8(char *, int *) __asm__("PATHI_getVoiceSegment");
extern int PATHI_tick_0CC8[] __asm__("PATHI_tick");
extern char *PATHI_selectedPlayer_0CC8[] __asm__("PATHI_selectedPlayer");
int PATHI_computeVoiceState_0CC8(char *arg0) __asm__("PATHI_computeVoiceState");

/**
 * Works out and stores a path voice's play state (+0x100): 2 idle, 3 waiting, 4 due, 7 playing, 5 near the end.
 *
 * A voice with a pending start tick (+0x4C) is 4 once the path tick PATHI_tick has reached it and 3 before. Otherwise a
 * voice with a current node (+0x36 >= 0) is 7, or 5 when PATHI_getVoiceSegment fills its timing and the voice's position
 * (+0x24) plus the selected player's +0xC has reached the node's end (field 6 of that result). Everything else is 2.
 *
 * @param pathVoice  the path voice (sPathVoice), or 0
 * @return the state, 1 for a null voice
 */
int PATHI_computeVoiceState_0CC8(char *pathVoice) {
    int buf[8];
    unsigned int startTick;
    int state;
    if (pathVoice == 0) {
        return 1;
    }
    {
        startTick = *(unsigned int *)(pathVoice + 0x4C);
        *(int *)(pathVoice + 0x100) = 2;
        if (startTick != 0) {
            if ((unsigned int)PATHI_tick_0CC8[0] >= startTick) {
                *(int *)(pathVoice + 0x100) = 4;
            } else {
                *(int *)(pathVoice + 0x100) = 3;
            }
            goto done;
        }
        if (*(short *)(pathVoice + 0x36) >= 0) {
            *(int *)(pathVoice + 0x100) = 7;
            if (PATHI_getVoiceSegment_0CC8(pathVoice, buf) >= 0
                && (unsigned int)(*(int *)(pathVoice + 0x24) + *(int *)(PATHI_selectedPlayer_0CC8[0] + 0xC)) >= (unsigned int)buf[6]) {
                *(int *)(pathVoice + 0x100) = 5;
            }
        }
done:
        state = *(int *)(pathVoice + 0x100);
    }
    return state;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATH_setVolume);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct E_0D70 { char b0; unsigned char b1; unsigned char b2; };
struct G_0D70 { char pad[0x58]; struct E_0D70 *list[24]; };
struct T_0D70 { char pad[0x30]; unsigned int pathId; int pathData; char pad2[0x928 - 0x38]; };
extern unsigned char PATHI_initializedFlag_0D70 __asm__("PATHI_initializedFlag");
extern int PATHI_selectedId_0D70 __asm__("PATHI_selectedId");
extern struct G_0D70 *PATHI_selectedPlayer_0D70 __asm__("PATHI_selectedPlayer");
extern struct T_0D70 PATHI_players_0D70[] __asm__("PATHI_players");
extern int PATHI_selectPlayer_0D70(int) __asm__("PATHI_selectPlayer");

static inline unsigned int has_0D70(unsigned int a, unsigned int b) { return a & b; }

/**
 * Sets a value on every voice of the path players a mask selects, keeping the previous one: +0x1 = @p val, old +0x1 to
 * +0x2.
 *
 * Returns -18 unless the path system is up (PATHI_initializedFlag) and idle (PATHI_selectedId clear, PATHI_selectPlayer(-1) non-zero). Only
 * values below 0x80 are applied; each of the 4 players (PATHI_players) that is in use (+0x34) and shares a class bit
 * (0xF0000000) and a group bit (0x0F000000) with @p mask is selected with PATHI_selectPlayer and all 24 of its voices
 * (+0x58) are updated, whatever the low mask bits say. Clears the selection (PATHI_selectedId, PATHI_selectedPlayer) at the end.
 * cSongInstance::SetVolume calls it for 0x11000001, passing its own second argument through.
 *
 * @param mask  the path id mask (class, group and voice bits)
 * @param val  the new value (0..0x7F)
 * @return 0, or -18 when the system is not ready
 */
int PATH_setVolume(unsigned int mask, unsigned int val) {
    int i, j;
    if (PATHI_initializedFlag_0D70 == 0 || PATHI_selectedId_0D70 != 0 || PATHI_selectPlayer_0D70(-1) == 0) {
        return -18;
    }
    if (val < 0x80) {
        for (i = 0; i < 4; i++) {
            unsigned int playerMask;
            if (PATHI_players_0D70[i].pathData == 0) continue;
            playerMask = PATHI_players_0D70[i].pathId;
            if (has_0D70(playerMask & 0xF0000000, mask) == 0) continue;
            if (has_0D70(playerMask & 0x0F000000, mask) == 0) continue;
            if (PATHI_selectPlayer_0D70(i & 0xFF) == 0) continue;
            for (j = 0; j < 24; j++) {
                struct E_0D70 *pathVoice = PATHI_selectedPlayer_0D70->list[j];
                if (pathVoice != 0) {
                    unsigned char oldValue = pathVoice->b1;
                    pathVoice->b1 = val;
                    pathVoice->b2 = oldValue;
                }
            }
        }
    }
    PATHI_selectedId_0D70 = 0;
    PATHI_selectedPlayer_0D70 = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATH_postPauseEvent);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct A_0ED0 { int v[4]; };
struct B_0ED0 { unsigned int f0; char pad4[4]; char b8; char b9; char padA[2]; short hC; char bE; char padF; };
struct T_0ED0 { char pad[0x30]; unsigned int pathId; int pathData; char pad2[0x928 - 0x38]; };
extern unsigned char PATHI_initializedFlag_0ED0 __asm__("PATHI_initializedFlag");
extern int PATHI_selectedId_0ED0 __asm__("PATHI_selectedId");
extern void *PATHI_selectedPlayer_0ED0 __asm__("PATHI_selectedPlayer");
extern struct T_0ED0 PATHI_players_0ED0[] __asm__("PATHI_players");
extern int PATHI_selectPlayer_0ED0(int) __asm__("PATHI_selectPlayer");
extern void memset_0ED0(void *, int, int) __asm__("memset");
extern void PATHI_appendItem_0ED0(struct A_0ED0 *, struct B_0ED0 *) __asm__("PATHI_appendItem");
extern int func_003D2068_0ED0(struct A_0ED0 *) __asm__("PATHI_copyevent");
extern void PATHI_queueEvent_0ED0(unsigned int, int) __asm__("PATHI_queueEvent");

static inline unsigned int has_0ED0(unsigned int a, unsigned int b) { return a & b; }

/**
 * Queues a type-4 item for the path players a mask selects: builds a one-item event and posts a copy to each.
 *
 * Returns -18 unless the path system is up and idle (PATHI_initializedFlag, PATHI_selectedId, PATHI_selectPlayer(-1)). The item gets
 * @p mask at +0x0, type 4 (+0x9), -1 at +0x8 and +0xE and @p val at +0xC; PATHI_appendItem appends it to a cleared 16-byte
 * event header. For each player in use whose class and group bits overlap @p mask, PATHI_selectPlayer selects it,
 * PATHI_copyevent copies the event into the player's buffer and PATHI_queueEvent schedules the copy. Clears the selection
 * at the end.
 *
 * @param mask  the path id mask
 * @param val  the value stored in the item (+0xC)
 * @return 0, or -18 when the system is not ready
 */
int PATH_postPauseEvent(unsigned int mask, int val) {
    struct B_0ED0 item;
    struct A_0ED0 eventHeader;
    unsigned int i;
    if (PATHI_initializedFlag_0ED0 == 0 || PATHI_selectedId_0ED0 != 0 || PATHI_selectPlayer_0ED0(-1) == 0) {
        return -18;
    }
    memset_0ED0(&eventHeader, 0, 16);
    memset_0ED0(&item, 0, 16);
    item.b9 = 4;
    item.f0 = mask;
    item.b8 = -1;
    item.bE = -1;
    item.hC = val;
    PATHI_appendItem_0ED0(&eventHeader, &item);
    for (i = 0; i < 4; i++) {
        unsigned int playerMask;
        if (PATHI_players_0ED0[i].pathData == 0) continue;
        playerMask = PATHI_players_0ED0[i].pathId;
        if (has_0ED0(playerMask & 0xF0000000, mask) == 0) continue;
        if (has_0ED0(playerMask & 0x0F000000, mask) == 0) continue;
        if (PATHI_selectPlayer_0ED0(i & 0xFF) == 0) continue;
        PATHI_queueEvent_0ED0(mask, func_003D2068_0ED0(&eventHeader));
    }
    PATHI_selectedId_0ED0 = 0;
    PATHI_selectedPlayer_0ED0 = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATH_setPaused);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct E_1038 { char pad[3]; unsigned char b3; char pad2[0x50]; int f54; };
struct G_1038 { char pad[0x58]; struct E_1038 *list[24]; };
struct T_1038 { char pad[0x30]; unsigned int pathId; int pathData; char pad2[0x928 - 0x38]; };
extern unsigned char PATHI_initializedFlag_1038 __asm__("PATHI_initializedFlag");
extern unsigned char PATHI_allPaused_1038 __asm__("PATHI_allPaused");
extern int PATHI_selectedId_1038 __asm__("PATHI_selectedId");
extern struct G_1038 *PATHI_selectedPlayer_1038 __asm__("PATHI_selectedPlayer");
extern struct T_1038 PATHI_players_1038[] __asm__("PATHI_players");
extern int PATHI_selectPlayer_1038(int) __asm__("PATHI_selectPlayer");

static inline unsigned int has_1038(unsigned int a, unsigned int b) { return a & b; }

/**
 * Pauses or resumes the voices of the path players a mask selects (pathxSND_setPaused on each voice's sound, +0x3 = @p val).
 *
 * Does nothing unless the path system is up and idle. A mask of -1 also stores @p val as the global state (PATHI_allPaused).
 * For each player in use whose class and group bits overlap @p mask (selected with PATHI_selectPlayer), every voice whose
 * bit is set in the low 24 bits of @p mask gets pathxSND_setPaused(+0x54, val) and +0x3 = val. Clears the selection at the
 * end. cSongInstance::Pause passes 1 after setting the stream pitch to 0, cSongInstance::Resume passes 0 after restoring it.
 *
 * @param mask  the path id mask
 * @param val  1 to pause, 0 to resume
 */
void PATH_setPaused(unsigned int mask, unsigned char val) {
    int i, j;
    if (PATHI_initializedFlag_1038 == 0) return;
    if (PATHI_selectedId_1038 != 0) return;
    if (PATHI_selectPlayer_1038(-1) == 0) return;
    if (mask == 0xFFFFFFFF) PATHI_allPaused_1038 = val;
    for (i = 0; i < 4; i++) {
        unsigned int playerMask;
        if (PATHI_players_1038[i].pathData == 0) continue;
        playerMask = PATHI_players_1038[i].pathId;
        if (has_1038(playerMask & 0xF0000000, mask) == 0) continue;
        if (has_1038(playerMask & 0x0F000000, mask) == 0) continue;
        if (PATHI_selectPlayer_1038(i & 0xFF) == 0) continue;
        for (j = 0; j < 24; j++) {
            struct E_1038 *pathVoice = PATHI_selectedPlayer_1038->list[j];
            if (pathVoice != 0 && (((mask >> j) ^ 1) & 1) == 0) {
                pathxSND_setPaused(pathVoice->f54, val);
                pathVoice->b3 = val;
            }
        }
    }
    PATHI_selectedId_1038 = 0;
    PATHI_selectedPlayer_1038 = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATH_status);
#ifdef SKIP_ASM
struct Info_11B8 {
    int a;
    int b;
    int c;
    unsigned int total;
    unsigned int f10;
    unsigned int f14;
    unsigned int len;
    unsigned int f1C;
    unsigned int f20;
    int f24;
    int f28;
};
struct Ent_11B8 { int a; int b; int c; int key; };
struct Rec_11B8 { int w0; unsigned int w; };
struct S_11B8 {
    char pad0[0x20];
    unsigned int pad20a : 14;
    unsigned int n : 5;
    unsigned int pad20b : 13;
    char pad24[0x36 - 0x24];
    short f36;
    char pad38[0x54 - 0x38];
    int f54;
    char pad58[0xDC - 0x58];
    char name[0xFC - 0xDC];
    struct Ent_11B8 *tbl;
};
struct G_11B8 {
    char pad0[0x34];
    char *hdr;
    short *a;
};
extern unsigned char PATHI_initializedFlag_11B8 __asm__("PATHI_initializedFlag");
extern int PATHI_selectedId_11B8 __asm__("PATHI_selectedId");
extern int PATHI_debugFlags_11B8 __asm__("PATHI_debugFlags");
extern struct G_11B8 *PATHI_selectedPlayer_11B8 __asm__("PATHI_selectedPlayer");
extern char D_00495B10_11B8[] __asm__("D_00495B10");
extern int f_5450_11B8(int) __asm__("PATHI_selectPlayer");
extern struct S_11B8 *f_5290_11B8(unsigned int) __asm__("PATHI_findVoice");
extern int f_F2F0_11B8(int, int *, int *, int) __asm__("pathxSND_getStatus");

int PATH_status_impl(unsigned int id, struct Info_11B8 *info) __asm__("PATH_status");
/**
 * Fills a status block for the path voice an id names: the current node, part and the position within it.
 *
 * Returns -18 unless the path system is up and idle. The block (11 words) starts as -1 for node, part and the last two
 * fields and 0 elsewhere. When PATHI_findVoice finds the voice and PATHI_selectPlayerById accepts its group, pathxSND_getStatus on the
 * voice's sound (+0x54) gives the current request, its offset and length: the block gets the length (+0x18), offset +
 * length (+0xC) and the voice's node (+0x36 to +0x24). The request is looked up in the voice's request table (+0xFC,
 * +0x20 bits 14-18 entries) for the node (+0x0) and part (+0x8); the node's format word gives a channel divisor (bits
 * 20-23) and multiplier (bits 24-27) for the per-channel totals (+0x10, +0x14) and the remainders of the length (+0x1C,
 * +0x20). When the request is not in the table it prints "( %.8s ) PATH_status - currentrequest %d not found"
 * (PATHI_debugPrintf, if PATHI_debugFlags has 0x100) with the voice's name.
 *
 * @param id  the path id
 * @param info  the status block to fill
 * @return the current request (also when it is missing from the table), -8 when there is no voice or request, a
 * negative pathxSND_getStatus error, or -18 when the system is not ready
 */
int PATH_status_impl(unsigned int id, struct Info_11B8 *info) {
    int ret;
    struct S_11B8 *pathVoice;
    struct G_11B8 *pathPlayer;
    struct Rec_11B8 *nodeFormat;
    unsigned int i;
    unsigned int total;
    unsigned int perChannel;
    int off;
    int len;

    ret = -8;
    if (PATHI_initializedFlag_11B8 == 0 || PATHI_selectedId_11B8 != 0 || f_5450_11B8(-1) == 0) {
        return -18;
    }
    info->a = -1;
    info->b = -1;
    info->c = -1;
    info->total = 0;
    info->f10 = 0;
    info->f14 = 0;
    info->len = 0;
    info->f20 = 0;
    info->f1C = 0;
    info->f24 = -1;
    info->f28 = -1;
    pathVoice = f_5290_11B8(id);
    if (pathVoice == 0) {
        goto done;
    }
    if (PATHI_selectPlayerById(id & 0xFF000000) != 0) {
        ret = f_F2F0_11B8(pathVoice->f54, &off, &len, 0);
        if (ret >= 0) {
            info->len = len;
            info->total = off + len;
            info->f24 = pathVoice->f36;
            for (i = 0; i < pathVoice->n; i++) {
                if (pathVoice->tbl[i].key == ret) {
                    pathPlayer = PATHI_selectedPlayer_11B8;
                    info->a = pathVoice->tbl[i].a;
                    total = info->total;
                    info->c = pathVoice->tbl[i].c;
                    nodeFormat = (struct Rec_11B8 *)(pathPlayer->hdr + pathPlayer->a[info->a] * 4);
                    perChannel = total;
                    if (nodeFormat->w & 0xF00000) {
                        info->f10 = total / ((nodeFormat->w >> 20) & 0xF);
                        perChannel = total / ((nodeFormat->w >> 20) & 0xF);
                        if (nodeFormat->w & 0xF000000) {
                            info->f14 = total / (((nodeFormat->w >> 24) & 0xF) * ((nodeFormat->w >> 20) & 0xF));
                            total = total / (((nodeFormat->w >> 24) & 0xF) * ((nodeFormat->w >> 20) & 0xF));
                        }
                    }
                    if (perChannel != 0) {
                        info->f1C = info->len % perChannel;
                    } else {
                        info->f1C = 0;
                    }
                    if (total != 0) {
                        info->f20 = info->len % total;
                    } else {
                        info->f20 = 0;
                    }
                    goto done;
                }
            }
            if (PATHI_debugFlags_11B8 & 0x100) {
                PATHI_debugPrintf(D_00495B10_11B8, pathVoice->name, ret);
            }
        }
    }
done:
    PATHI_selectedId_11B8 = 0;
    PATHI_selectedPlayer_11B8 = 0;
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATH_stopVoices);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct E_1470 { char pad[0x36]; short h36; char pad2[0x1C]; int f54; };
struct G_1470 { char pad[0x58]; struct E_1470 *list[24]; };
extern unsigned char PATHI_initializedFlag_1470 __asm__("PATHI_initializedFlag");
extern int PATHI_selectedId_1470 __asm__("PATHI_selectedId");
extern struct G_1470 *PATHI_selectedPlayer_1470 __asm__("PATHI_selectedPlayer");
struct T_1470 { char pad[0x30]; unsigned int pathId; int pathData; char pad2[0x928 - 0x38]; };
extern struct T_1470 PATHI_players_1470[] __asm__("PATHI_players");
extern int PATHI_selectPlayer_1470(int) __asm__("PATHI_selectPlayer");

static inline unsigned int has_1470(unsigned int a, unsigned int b) { return a & b; }

/**
 * Stops every voice of the path players a mask selects: pathxSND_stop on each voice's sound (+0x54) and node +0x36 =
 * -1.
 *
 * Does nothing unless the path system is up and idle. Players are matched by class and group bits only; all 24 voices
 * of each are stopped. Clears the selection (PATHI_selectedPlayer, PATHI_selectedId) at the end.
 *
 * @param mask  the path id mask
 */
void PATH_stopVoices(unsigned int mask) {
    int i, j;
    if (PATHI_initializedFlag_1470 == 0) return;
    if (PATHI_selectedId_1470 != 0) return;
    if (PATHI_selectPlayer_1470(-1) == 0) return;
    for (i = 0; i < 4; i++) {
        unsigned int playerMask;
        if (PATHI_players_1470[i].pathData == 0) continue;
        playerMask = PATHI_players_1470[i].pathId;
        if (has_1470(playerMask & 0xF0000000, mask) == 0) continue;
        if (has_1470(playerMask & 0x0F000000, mask) == 0) continue;
        if (PATHI_selectPlayer_1470(i) == 0) continue;
        for (j = 0; j < 24; j++) {
            struct E_1470 *pathVoice = PATHI_selectedPlayer_1470->list[j];
            if (pathVoice != 0) {
                pathxSND_stop(pathVoice->f54);
                pathVoice->h36 = -1;
            }
        }
    }
    PATHI_selectedPlayer_1470 = 0;
    PATHI_selectedId_1470 = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATH_setVoicePosition);
#ifdef SKIP_ASM
/**
 * Sets the play position (+0x24) of the path voice PATHI_findVoice finds to @p value & 0xFFFF.
 *
 * func_002B2140 calls it for 0x11000001, passing its own second argument through.
 *
 * @param mask  the path id
 * @param value  the new position
 * @return 0, or -8 when no voice matches
 */
int PATH_setVoicePosition(int mask, int value) {
    char *channel = (char *)PATHI_findVoice(mask);
    if (channel == 0) {
        return -8;
    }
    *(int *)(channel + 0x24) = value & 0xFFFF;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATHI_fatalError);
#ifdef SKIP_ASM
extern unsigned int PATHI_selectedId_1608[] __asm__("PATHI_selectedId");

/**
 * Fatal-error handler of the path library: sets PATHI_selectedId to -1 (busy, so every entry point refuses) and calls
 * exit(0), which exits. The printf-style arguments are ignored.
 *
 * @param format  the format string (ignored)
 */
void PATHI_fatalError(int format, ...) {
    PATHI_selectedId_1608[0] = 0xFFFFFFFF;
    exit(0);
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATHI_debugPrintf);
#ifdef SKIP_ASM
/**
 * Does nothing: the path library's debug print, compiled out (the format and arguments are ignored).
 *
 * Called with messages such as "PATHI_copyevent : can't add new event..." when PATHI_debugFlags enables them.
 *
 * @param fmt  the printf format (ignored)
 */
void PATHI_debugPrintf(const char *fmt, ...) {
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", func_003D1690);
#ifdef SKIP_ASM
/**
 * Does nothing: a second compiled-out printf-style debug hook of the path library.
 *
 * @param format  the format string (ignored)
 */
void func_003D1690(int format, ...) {
}
#endif

/**
 * Does nothing (an empty hook of the path library).
 */
void func_003D16C8(void) {
}

//100%
INCLUDE_ASM("ealib/path/pathplay", PATHI_getDebugFlags);
#ifdef SKIP_ASM
extern int PATHI_debugFlags_16D0[4] __asm__("PATHI_debugFlags");

/**
 * Returns the path library's debug-message flags (PATHI_debugFlags; 0x100 after PATH_init, 0x120 enables the
 * PATHI_copyevent message).
 *
 * @return the flags
 */
int PATHI_getDebugFlags(void) {
    return PATHI_debugFlags_16D0[0];
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", func_003D16E0);
#ifdef SKIP_ASM
/**
 * Returns @p value unchanged.
 *
 * @param value  any value
 * @return @p value
 */
int func_003D16E0(int value) {
    return value;
}
#endif
