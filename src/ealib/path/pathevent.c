#include "common.h"
#include "ealib/shape.h"
#include "ealib/sst.h"
#include "pc_hook.h"
#include "ealib/pathlib.h"

#ifdef SKIP_ASM
void PATHI_debugPrintf(const char *fmt, ...);
#endif

/**
 * Does nothing (an empty hook of the path library).
 */
void func_003D16E8(void) {
}

//100%
INCLUDE_ASM("ealib/path/pathevent", PATH_postEvent);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct H_16F0 { int f0; int f4; int f8; };
struct E_16F0 { int w0; int w4; int w8; unsigned int wC; };
struct Hdr_16F0 { char pad[0xF]; unsigned char bF; };
struct G_16F0 { char pad[0x34]; struct Hdr_16F0 *hdr; char pad2[0x40 - 0x38]; short *idx; };
struct T_16F0 {
    char pad[0x30]; unsigned int pathId; int pathData; char pad2[0xDC - 0x38]; struct H_16F0 *list[16];
    char pad3[0x91C - 0x11C]; int n; char pad4[0x928 - 0x920];
};
extern unsigned char PATHI_initializedFlag_16F0 __asm__("PATHI_initializedFlag");
extern int PATHI_selectedId_16F0 __asm__("PATHI_selectedId");
extern struct G_16F0 *PATHI_selectedPlayer_16F0 __asm__("PATHI_selectedPlayer");
extern struct T_16F0 PATHI_players_16F0[] __asm__("PATHI_players");
extern int PATHI_selectPlayer_16F0(int) __asm__("PATHI_selectPlayer");
extern struct H_16F0 *func_003D2068_16F0(struct E_16F0 *) __asm__("PATHI_copyevent");
extern int pathxSND_getTimeMs_16F0(void) __asm__("pathxSND_getTimeMs");

static inline unsigned int has_16F0(unsigned int a, unsigned int b) { return a & b; }

/**
 * Posts a path event: copies event definition @p prog of the path data and queues it on every player of its group.
 *
 * Returns -18 unless the path system is up and idle. Bits 8-11 of @p prog pick the group (0x1000000 << n) and the low
 * byte the event. For each player in use that has that group bit and shares class and group bits with @p mask, it is
 * selected (PATHI_selectPlayer); an event number at or above the path data's event count (+0xF) fails with -13, and an event
 * whose definition (data +0x34, offsets +0x40) is disabled (0x20000000 in +0xC) is skipped. Otherwise PATHI_copyevent
 * copies it into the player's buffer and the copy, stamped with the current time (pathxSND_getTimeMs) at +0x0 and +0x8,
 * joins the pending list (+0xDC, count +0x91C) of every player in use with the same class and group byte (a full list
 * gives -13). Likely bug: PATHI_copyevent's 0 (buffer full) is not checked, so the stamp is written through a null
 * pointer. cSongInstance::SendMusicEvent posts the music events with mask -1.
 *
 * @param mask  the path id mask (-1 for all)
 * @param prog  the event: group in bits 8-11, event number in the low byte
 * @return 0, -8 when nothing was queued, -13 for a bad event or a full list, -18 when the system is not ready
 */
int PATH_postEvent(unsigned int mask, short prog) {
    int result = 0;
    unsigned int bit;
    unsigned int i;
    if (PATHI_initializedFlag_16F0 == 0 || PATHI_selectedId_16F0 != 0 || PATHI_selectPlayer_16F0(-1) == 0) {
        return -18;
    }
    bit = 0x1000000 << ((prog & 0xF00) >> 8);
    prog &= 0xFF;
    for (i = 0; i < 4; i++) {
        unsigned int playerMask;
        struct Hdr_16F0 *hdr;
        struct E_16F0 *event;
        struct H_16F0 *pending;
        unsigned int top;
        int k, err;
        if (PATHI_players_16F0[i].pathData == 0) continue;
        playerMask = PATHI_players_16F0[i].pathId;
        if (has_16F0(playerMask, bit) == 0) continue;
        if (has_16F0(playerMask & 0x0F000000, mask) == 0) continue;
        if (has_16F0(playerMask & 0xF0000000, mask) == 0) continue;
        if (PATHI_selectPlayer_16F0(i & 0xFF) == 0) continue;
        hdr = PATHI_selectedPlayer_16F0->hdr;
        if (prog >= hdr->bF) { result = -13; break; }
        event = (struct E_16F0 *)((char *)hdr + PATHI_selectedPlayer_16F0->idx[prog] * 4);
        if (event->wC & 0x20000000) continue;
        err = -8;
        event = (struct E_16F0 *)func_003D2068_16F0(event);
        top = PATHI_players_16F0[i].pathId;
        top &= 0xFF000000;
        for (k = 0; k < 4; k++) {
            int n;
            if (PATHI_players_16F0[k].pathData == 0) continue;
            if ((PATHI_players_16F0[k].pathId & top) != top) continue;
            n = PATHI_players_16F0[k].n;
            if (n >= 16) { result = -13; goto next; }
            err = 0;
            pending = (struct H_16F0 *)event;
            pending->f0 = pending->f8 = pathxSND_getTimeMs_16F0();
            PATHI_players_16F0[k].list[n] = pending;
            n++;
            PATHI_players_16F0[k].n = n;
        }
        result = err;
    next:;
    }
    PATHI_selectedId_16F0 = 0;
    PATHI_selectedPlayer_16F0 = 0;
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATH_cancelEvents);
#ifdef SKIP_ASM
extern int PATHI_selectPlayer_1940(int) __asm__("PATHI_selectPlayer");
extern int PATHI_selectedPlayer_1940[] __asm__("PATHI_selectedPlayer");
extern unsigned char PATHI_initializedFlag_1940[] __asm__("PATHI_initializedFlag");
extern int PATHI_selectedId_1940[] __asm__("PATHI_selectedId");
extern char PATHI_players_1940[] __asm__("PATHI_players");

struct P_1940 { char pad[0xDC]; int a[16]; };

/**
 * Cancels the pending events of the path players a mask selects (PATHI_removeEvent with mode 2).
 *
 * Does nothing unless the path system is up and idle. Players are matched by class and group bits. Likely bug:
 * PATHI_removeEvent shifts the pending list down over the removed slot, but the loop moves on to the next slot, so only
 * every other pending event is cancelled (PATHI_serviceEvents steps back after a removal). Clears the selection at the end.
 *
 * @param mask  the path id mask
 */
void PATH_cancelEvents(unsigned int mask) {
    int i, j;
    unsigned int fl, classBits, groupBits;
    if (PATHI_initializedFlag_1940[0] != 0) {
        if (PATHI_selectedId_1940[0] == 0) {
            if (PATHI_selectPlayer_1940(-1) != 0) {
                for (i = 0; i < 4; i++) {
                    if (*(int *)(PATHI_players_1940 + 0x34 + i * 0x928) != 0) {
                        fl = *(unsigned int *)(PATHI_players_1940 + 0x30 + i * 0x928);
                        classBits = fl & 0xF0000000;
                        if ((classBits & mask) != 0 && (groupBits = fl & 0x0F000000, (groupBits & mask) != 0)) {
                            if (PATHI_selectPlayer_1940(i & 0xFF) != 0) {
                                for (j = 0; j < 0x10; j++) {
                                    if (((struct P_1940 *)PATHI_selectedPlayer_1940[0])->a[j] != 0) {
                                        PATHI_removeEvent(j, 2);
                                    }
                                }
                            }
                        }
                    }
                }
                PATHI_selectedPlayer_1940[0] = 0;
                PATHI_selectedId_1940[0] = 0;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATH_countPendingEvents);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct E_1A88 { char pad[0x30]; unsigned int pathId; int pathData; char pad2[0x928 - 0x38]; };
struct G_1A88 { char pad[0xDC]; void *arr[16]; };
extern unsigned char PATHI_initializedFlag_1A88 __asm__("PATHI_initializedFlag");
extern int PATHI_selectedId_1A88 __asm__("PATHI_selectedId");
extern struct G_1A88 *PATHI_selectedPlayer_1A88 __asm__("PATHI_selectedPlayer");
extern struct E_1A88 PATHI_players_1A88[] __asm__("PATHI_players");
extern int PATHI_selectPlayer_1A88(int) __asm__("PATHI_selectPlayer");

/**
 * Returns the number of pending events of the first path player in use whose group bits overlap @p mask.
 *
 * Returns -18 unless the path system is up and idle; counts the non-null slots of the player's pending list (+0xDC, 16
 * entries) and clears the selection.
 *
 * @param mask  the path id mask (only the group bits 0x0F000000 count)
 * @return the number of pending events, or -18
 */
int PATH_countPendingEvents(unsigned int mask) {
    int cnt = 0;
    int i, j;
    if (PATHI_initializedFlag_1A88 == 0 || PATHI_selectedId_1A88 != 0 || PATHI_selectPlayer_1A88(-1) == 0) {
        return -18;
    }
    mask &= 0x0F000000;
    for (i = 0; i < 4; i++) {
        if (PATHI_players_1A88[i].pathData == 0) continue;
        if ((PATHI_players_1A88[i].pathId & mask) == 0) continue;
        if (PATHI_selectPlayer_1A88(i & 0xFF)) {
            for (j = 0; j < 16; j++) {
                if (PATHI_selectedPlayer_1A88->arr[j]) cnt++;
            }
            break;
        }
    }
    PATHI_selectedId_1A88 = 0;
    PATHI_selectedPlayer_1A88 = 0;
    return cnt;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATHI_removeEvent);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Frees voice slot idx: compacts the sample pool over it (fixing up the other
// slot pointers) or hands it to the release hook, then shifts the slot list down.
struct H_1BA8 { short h0; short h2; short h4; short h6; short h8; short hA; short hC; unsigned short hE; };
struct G_1BA8 { char pad[0xDC]; struct H_1BA8 *slots[17]; char data[0x91C - 0x120]; int n91C; };
extern struct G_1BA8 *PATHI_selectedPlayer_1BA8 __asm__("PATHI_selectedPlayer");
extern void (*PATHI_releaseCallback_1BA8)(struct H_1BA8 *, int) __asm__("PATHI_releaseCallback");
extern void func_0041605C_1BA8(void *, void *, int) __asm__("func_0041605C");

/**
 * Removes pending event @p idx from the selected path player (PATHI_selectedPlayer), freeing its storage.
 *
 * An event stored in the player's own event buffer (+0x11C..+0x91C) is removed by moving the rest of the buffer down
 * over it (func_0041605C) and adjusting the other 17 slot pointers that lay above it; any other event goes to the
 * release hook PATHI_releaseCallback (if set) with @p mode. The slot list (+0xDC) is then shifted down and the count (+0x91C)
 * decremented.
 *
 * @param idx  the pending slot (0..15)
 * @param mode  why it ends, passed to the release hook (1 timed out, 2 cancelled, 3 finished)
 */
void PATHI_removeEvent(int idx, int mode) {
    struct H_1BA8 *event = PATHI_selectedPlayer_1BA8->slots[idx];
    int size = (event->hE & 0x3F) * 16 + 16;
    struct H_1BA8 save;
    char *end;
    struct G_1BA8 *pathPlayer;
    unsigned int i;
    save = *event; /* dead copy, kept: retail copies the header to the stack */
    end = (char *)PATHI_selectedPlayer_1BA8 + 0x91C;
    if ((char *)event >= (char *)PATHI_selectedPlayer_1BA8 + 0x11C && (char *)event < end) {
        func_0041605C_1BA8(event, (char *)event + size, end - (char *)event);
        for (i = 0; i < 17; i++) {
            struct H_1BA8 *slotEvent = PATHI_selectedPlayer_1BA8->slots[i];
            if (slotEvent > event && (char *)slotEvent < end)
                PATHI_selectedPlayer_1BA8->slots[i] = (struct H_1BA8 *)((char *)slotEvent - size);
        }
    } else if (PATHI_releaseCallback_1BA8) {
        PATHI_releaseCallback_1BA8(event, mode);
    }
    pathPlayer = PATHI_selectedPlayer_1BA8;
    pathPlayer->slots[idx] = 0;
    for (idx++; idx < 16; idx++) pathPlayer->slots[idx - 1] = pathPlayer->slots[idx];
    PATHI_selectedPlayer_1BA8->n91C--;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathevent", PATHI_runEventItems);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct P_1D28 { unsigned int f0; unsigned int f4; unsigned int f8; unsigned int fC; };
struct E_1D28 {
    unsigned int f0; unsigned int f4; unsigned int f8;
    unsigned int lo:16; unsigned int cnt:6; unsigned int idx:6; unsigned int hi:4;
    struct P_1D28 p[1];
};
struct G_1D28 { char pad[0xDC]; struct E_1D28 *arr[16]; };
extern struct G_1D28 *PATHI_selectedPlayer_1D28 __asm__("PATHI_selectedPlayer");
extern unsigned int PATHI_tick_1D28 __asm__("PATHI_tick");
extern int PATHI_executeEvent_1D28(struct E_1D28 *, struct P_1D28 *) __asm__("PATHI_executeEvent");

/**
 * Runs the due items of pending event @p n of the selected path player; returns how many it got through.
 *
 * From the event's current item (+0xC bits 22-27) to its item count (bits 16-21): an item time (+0x4) earlier than the
 * event's start (+0x0) is made absolute by adding the path tick PATHI_tick, and an item whose time has passed is
 * flagged skipped (0x4000000 in +0x8). Items not skipped are executed by PATHI_executeEvent; the first that returns 0 (not
 * ready yet) stops the walk. Each item passed advances the current index and stamps the event's +0x8 with the tick.
 *
 * @param n  the pending slot
 * @return the number of items executed or skipped
 */
int PATHI_runEventItems(int n) {
    struct E_1D28 *event = PATHI_selectedPlayer_1D28->arr[n];
    unsigned int i = event->idx;
    int ret = 0;
    struct P_1D28 *item;
    if (i < event->cnt) {
        do {
            item = &event->p[i];
            if (item->f4 != 0) {
                if (item->f4 < event->f0) item->f4 += PATHI_tick_1D28;
                if (item->f4 < PATHI_tick_1D28) item->f8 |= 0x4000000;
            }
            if (!(item->f8 & 0x4000000)) {
                if (!PATHI_executeEvent_1D28(event, item)) break;
            }
            ret++;
            i++;
            event->f8 = PATHI_tick_1D28;
            event->idx++;
        } while (i < event->cnt);
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATHI_serviceEvents);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* PATHI players: PATHI_players[4] (0x928 each), PATHI_selectedPlayer points at one (PATHI_selectPlayer). Layout
   from every use in this unit; field names are their offsets. */
struct sPathVoice {                 /* 0x110, sPath.f58[] */
    char pad00;
    unsigned char f01;
    unsigned char f02;
    unsigned char f03;
    signed char f04;
    char pad05[0x8 - 0x5];
    int f08;
    signed char f0C;
    signed char f0D;
    signed char f0E;
    char pad0F;
    int f10;
    signed char f14;
    signed char f15;
    signed char f16;
    char pad17;
    int f18;
    signed char f1C;
    signed char f1D;
    signed char f1E;
    char pad1F;
    int lo : 4;
    int ch : 5;
    unsigned int hi : 23;
    int f24;
    char pad28[0x2C - 0x28];
    short f2C;
    char pad2E;
    unsigned char f2F;
    unsigned int *f30;
    signed char f34;
    char pad35;
    short f36;
    char pad38[0x48 - 0x38];
    unsigned int f48;
    unsigned int f4C;
    char pad50[0x54 - 0x50];
    int f54;
    char pad58[0x110 - 0x58];
};

struct sPathEvent {                 /* sPath.f0DC[] */
    unsigned int f00;
    unsigned int f04;
    unsigned int f08;
    union {
        unsigned int w;
        struct {
            unsigned int pad : 16;
            unsigned int end : 6;   /* number of 16-byte items after the header */
            unsigned int start : 6;
            unsigned int rest : 4;
        } b;
    } f0C;
};

struct sPathRamp { int dur; unsigned int mode; };

struct sPath {                      /* 0x928 */
    int f00;
    unsigned int f04;
    unsigned int f08;
    unsigned int f0C;
    unsigned int f10;
    struct sPathRamp f14[3];
    char pad2C[0x30 - 0x2C];
    unsigned int pathId;            /* (name ours) the id, class and group bits: PATHI_selectPlayerById finds the
                                       player whose pathId equals an id, the others test it against a mask; the
                                       per-function views of PATHI_players below use the same two names */
    unsigned int *pathData;         /* (name ours) the loaded path data (32-bit words); nonzero = player in use */
    short *f38;                     /* word offsets of its nodes */
    short *f3C;
    short *f40;
    short *f44;
    int *f48;
    int *f4C;
    char *f50;
    unsigned int *f54;
    struct sPathVoice *f58[24];
    int fB8;
    char padBC[0xDC - 0xBC];
    struct sPathEvent *f0DC[16];
    char buf[0x91C - 0x11C];
    int f91C;
    char pad920[0x924 - 0x920];
    int *f924;
};

extern struct sPath *PATHI_selectedPlayer;

extern unsigned int PATHI_tick;         /* tick */


/**
 * Services the selected path player's pending events: drops finished and timed-out ones and runs the rest.
 *
 * Slots at or past the count (+0x91C) are cleared. An event whose current item reached its item count is removed with
 * mode 3 (PATHI_removeEvent), one with a timeout (+0x4) whose start (+0x0) plus timeout is before the tick PATHI_tick with
 * mode 1, and the loop steps back to re-check the slot; others run through PATHI_runEventItems.
 *
 * @return the total number of items processed
 */
int PATHI_serviceEvents(void) {
    int i;
    int sum = 0;
    struct sPathEvent *event;
    int st;
    unsigned int itemCounts;
    for (i = 0; i < 16; i++) {
        if (i >= PATHI_selectedPlayer->f91C) {
            PATHI_selectedPlayer->f0DC[i] = 0;
            continue;
        }
        event = PATHI_selectedPlayer->f0DC[i];
        if (event == 0) break;
        itemCounts = event->f0C.w;
        st = ((itemCounts >> 22) & 0x3F) < ((itemCounts >> 16) & 0x3F) ? 0 : 3;
        if (event->f04 != 0) {
            if (event->f00 + event->f04 < PATHI_tick) st = 1;
        }
        if (st != 0) {
            PATHI_removeEvent(i, st);
            i--;
        } else {
            sum += PATHI_runEventItems(i);
        }
    }
    return sum;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATHI_queueEvent);
#ifdef SKIP_ASM
struct P_1F80 { char pad[0x30]; unsigned int m_a; int m_b; char pad2[0xDC - 0x38]; char *ptrs[16]; char pad3[0x91C - 0x11C]; int count; char pad4[0x928 - 0x920]; };
extern int f2AF370_1F80(void) __asm__("pathxSND_getTimeMs");
extern struct P_1F80 D_7610_1F80[4] __asm__("PATHI_players");

/**
 * Queues an already copied path event on every player in use whose class and group bits include @p mask's top byte.
 *
 * The event's start (+0x0) and last-run (+0x8) times are set to the current time (pathxSND_getTimeMs) and it is appended to
 * each matching player's pending list (+0xDC, count +0x91C).
 *
 * @param mask  the path id mask (only the top byte counts)
 * @param entry  the event (from PATHI_copyevent)
 * @return 0, -8 when no player matched, -13 at once when a list is full
 */
int PATHI_queueEvent(unsigned int mask, char *entry) {
    unsigned int groupMask = mask & 0xFF000000;
    int i, ret = -8;
    for (i = 0; i < 4; i++) {
        if (D_7610_1F80[i].m_b != 0 && (D_7610_1F80[i].m_a & groupMask) == groupMask) {
            int slot = D_7610_1F80[i].count;
            if (slot >= 0x10) return -13;
            ret = 0;
            {
                int nowTime = f2AF370_1F80();
                *(int *)(entry + 8) = nowTime;
                *(int *)entry = nowTime;
            }
            D_7610_1F80[i].ptrs[slot] = entry;
            slot++;
            D_7610_1F80[i].count = slot;
        }
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATHI_copyevent);
#ifdef SKIP_ASM
extern int PATHI_selectedPlayer_2068[] __asm__("PATHI_selectedPlayer");
extern int PATHI_debugFlags_2068[] __asm__("PATHI_debugFlags");
extern char str_PATHI_copyevent_can_t_add_new_event_size_2068[] __asm__("str_PATHI_copyevent_can_t_add_new_event_size");
extern void func_0041605C_2068(unsigned int, void *, int) __asm__("func_0041605C");

/**
 * Copies a path-interpreter event into free space of the event buffer, after the events the 16 slots already
 * use.
 *
 * The event's size is 16 bytes per unit in the low 6 bits of its word at +0xE, plus 16.
 *
 * @param event  the event to copy
 * @return the copy's address, or 0 (with a debug message when enabled) when the buffer is full
 */
unsigned int PATHI_copyevent(void *event) {
    int temp_9;
    unsigned int *eventSlot;
    unsigned int temp_3;
    unsigned int temp_6;
    unsigned int cur;
    unsigned int i;

    temp_6 = PATHI_selectedPlayer_2068[0] + 2332;
    cur = PATHI_selectedPlayer_2068[0] + 284;
    eventSlot = (unsigned int*)(PATHI_selectedPlayer_2068[0] + 0xDC);
    temp_9 = (((*(unsigned short*)((char*)event + 0xE)) & 0x3F) * 0x10) + 0x10;
    for (i = 0; i < 0x10; i++, eventSlot++) {
        temp_3 = *eventSlot;
        if (temp_3 >= cur) {
            if (temp_3 < temp_6) {
                int sz = (((*(unsigned short*)((char*)temp_3 + 0xE)) & 0x3F) * 0x10) + 0x10;
                cur += sz;
            }
        }
    }
    if (cur + temp_9 < temp_6) {
        func_0041605C_2068(cur, event, temp_9);
        return cur;
    }
    if (PATHI_debugFlags_2068[0] & 0x120) {
        PATHI_debugPrintf(str_PATHI_copyevent_can_t_add_new_event_size_2068, temp_9, temp_6 - cur);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATHI_isPendingItemSkipped);
#ifdef SKIP_ASM
struct I2138 { int w0; int w4; unsigned int w8; int wC; };
struct E2138 { char pad[0xC]; unsigned char b; char padd; unsigned short h; struct I2138 items[1]; };
extern struct E2138 **PATHI_selectedPlayer_2138[] __asm__("PATHI_selectedPlayer");

/**
 * Returns the skip bit of the first item of a given type in the selected player's pending events of the same number.
 *
 * Looks through the 16 pending slots for an event whose number (byte +0xC) matches @p event's and whose items include
 * one of type @p itemType (byte +0x9); returns bit 26 (0x4000000, skipped) of that item's +0x8, else 0.
 *
 * @param event  an event (its number at +0xC)
 * @param itemType  the item type to look for
 * @return 1 when that item is skipped, 0 otherwise or when not found
 */
int PATHI_isPendingItemSkipped(char *event, int itemType) {
    int i;
    unsigned int j;
    struct E2138 *pending;
    struct I2138 *it;
    for (i = 0; i < 16; i++) {
        pending = *(struct E2138 **)((char *)PATHI_selectedPlayer_2138[0] + 0xDC + i * 4);
        if (pending != 0 && pending->b == *(unsigned char *)(event + 0xC)) {
            for (j = 0; j < (pending->h & 0x3F); j++) {
                it = &pending->items[j];
                if (((unsigned char *)it)[9] == itemType) {
                    return (it->w8 >> 26) & 1;
                }
            }
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATHI_setEventDisabled);
#ifdef SKIP_ASM
extern char *PATHI_selectedPlayer_f420[] __asm__("PATHI_selectedPlayer");

/**
 * Enables or disables an event definition in the selected player's path data: sets bit 29 (0x20000000) of its +0xC to
 * @p disable & 1.
 *
 * The definition is found through the event number at @p event +0xC: path data (+0x34) plus 4 times the event's offset
 * (+0x40 table). PATH_postEvent skips disabled events; PATHI_enableAllEvents re-enables them all.
 *
 * @param event  an event (its number at +0xC)
 * @param disable  1 to disable, 0 to enable
 */
void PATHI_setEventDisabled(char *event, int disable) {
    char *pathPlayer = PATHI_selectedPlayer_f420[0];
    char *eventDef = *(char **)(pathPlayer + 0x34) + (*(short *)(*(char **)(pathPlayer + 0x40) + *(unsigned char *)(event + 0xC) * 2) * 4);
    if (eventDef != 0) {
        *(unsigned *)(eventDef + 0xC) = (*(unsigned *)(eventDef + 0xC) & 0xDFFFFFFF) | ((disable & 1) << 29);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATHI_enableAllEvents);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* PATHI players: PATHI_players[4] (0x928 each), PATHI_selectedPlayer points at one (PATHI_selectPlayer). Layout
   from every use in this unit; field names are their offsets. */

struct E_2218 { int w0; int w4; int w8; unsigned int wC; };

/**
 * Re-enables every event definition in the selected player's path data: clears bit 29 (0x20000000) of each one's +0xC,
 * for the event count at data byte +0xF.
 */
void PATHI_enableAllEvents(void) {
    int i;
    for (i = 0; i < ((unsigned char *)PATHI_selectedPlayer->pathData)[0xF]; i++) {
        struct E_2218 *eventDef = (struct E_2218 *)(PATHI_selectedPlayer->pathData + PATHI_selectedPlayer->f40[i]);
        if (eventDef != 0) {
            eventDef->wC &= 0xDFFFFFFF;
        }
    }
}
#endif
