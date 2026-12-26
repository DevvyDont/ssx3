#include "common.h"
#include "ealib/shape.h"
#include "ealib/sst.h"
#include "pc_hook.h"
#include "ealib/pathlib.h"

#ifdef SKIP_ASM
extern int PATHI_findVoice(unsigned pathId);
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Frees voice slot idx: compacts the sample pool over it (fixing up the other
// slot pointers) or hands it to the release hook, then shifts the slot list down.
struct H_1BA8 { short h0; short h2; short h4; short h6; short h8; short hA; short hC; unsigned short hE; };

struct G_1BA8 { char pad[0xDC]; struct H_1BA8 *slots[17]; char data[0x91C - 0x120]; int n91C; };

extern struct G_1BA8 *PATHI_selectedPlayer_1BA8 __asm__("PATHI_selectedPlayer");
extern void (*PATHI_releaseCallback_1BA8)(struct H_1BA8 *, int) __asm__("PATHI_releaseCallback");
extern void func_0041605C_1BA8(void *, void *, int) __asm__("func_0041605C");
void PATHI_removeEvent(int idx, int mode);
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
int PATHI_runEventItems(int n);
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
extern unsigned int PATHI_tick;
int PATHI_serviceEvents(void);
extern struct sPath PATHI_players[4];
int PATH_getVoiceMonitor(unsigned pathId);
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_pickBranch);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* PATHI players: PATHI_players[4] (0x928 each), PATHI_selectedPlayer points at one (PATHI_selectPlayer). Layout
   from every use in this unit; field names are their offsets. */

struct R_37A0 { signed char lo; signed char hi; short v; };
/**
 * Picks the node that follows path node @p node for a selector value, from the node's branch table.
 *
 * The node record (selected player's data +0x34 at its +0x38 offset) names its voice (bits 16-20 of word 0). When that
 * voice is repeating this node (+0x2C), the selector becomes the voice's remaining repeat count (+0x20 low bits), which
 * is decremented for nodes with a repeat count (bits 28-31) and ends the repeat (+0x2C = -1) when it passes 0. The
 * branches (4 bytes each from record +0x10, count in bits 12-16 of word 1) hold a selector range and a target: the
 * first range containing the selector wins, else the branch with the nearest range edge.
 *
 * @param node  the current node
 * @param selector  the selector value (0..127)
 * @return the next node, or -1 when the node has no branches
 */
int PATHI_pickBranch(int node, int selector) {
    struct sPath *pathPlayer = PATHI_selectedPlayer;
    int nextNode = -1;
    unsigned int *nodeRec = pathPlayer->pathData + pathPlayer->f38[node];
    unsigned int w0 = nodeRec[0];
    struct sPathVoice *pathVoice = pathPlayer->f58[(w0 >> 16) & 0x1F];
    struct R_37A0 *branch = (struct R_37A0 *)(nodeRec + 4);
    unsigned int i;
    if (pathVoice->f2C == node) {
        selector = pathVoice->lo & 0x7F;
        if ((int)w0 >> 28 > 0) {
            if (--pathVoice->lo == -1) {
                pathVoice->f2C = -1;
            }
        }
    }
    for (i = 0; i < ((nodeRec[1] >> 12) & 0x1F); i++) {
        if (selector >= branch[i].lo && branch[i].hi >= selector) {
            nextNode = branch[i].v;
            break;
        }
    }
    if (nextNode < 0) {
        int n = (nodeRec[1] >> 12) & 0x1F;
        if (n <= 0) {
            nextNode = -1;
        } else {
            struct R_37A0 *best = branch;
            int bd = 0x7F;
            int k;
            for (k = 0; k < n; k++) {
                int loDist = branch[k].lo - selector;
                int hiDist = branch[k].hi - selector;
                int nearDist;
                if (loDist < 0) loDist = -loDist;
                if (hiDist < 0) hiDist = -hiDist;
                nearDist = loDist < hiDist ? loDist : hiDist;
                if (nearDist < bd) {
                    bd = nearDist;
                    best = &branch[k];
                }
            }
            nextNode = (unsigned short)best->v;
        }
    }
    return nextNode;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathserve", PATHI_followPath);
#ifdef SKIP_ASM
struct E_3900 {
    short type;
    unsigned short h2;
    unsigned int w4;
    unsigned int w8;
    unsigned int wC;
};
struct V_3900 {
    char pad0[0x20];
    unsigned int lo : 4;
    int ch : 5;
    unsigned int hi : 23;
    char pad24[0x2C - 0x24];
    short h2C;
    char pad2E[2];
    struct E_3900 *cur;
};
struct G_3900 {
    char pad0[0x30];
    unsigned int x30;
    char *hdr;
    short *a;
    char pad3C[4];
    short *b;
    char pad44[0x54 - 0x44];
    unsigned int *tab54;
    struct V_3900 *voices[32];
};
struct Ev_3900 {
    int w0;
    int w4;
    signed char b8;
    unsigned char b9;
    short pad;
    unsigned char bC;
    ulong f7 : 7;
    ulong f1 : 1;
    unsigned short hE;
};
struct Q_3900 {
    int p0;
    int p1;
    int p2;
    ulong lo : 12;
    ulong b : 4;
    ulong idx : 6;
    ulong hi : 10;
};
struct P_3900 { char pad[0x30]; unsigned int x30; char pad2[0x928 - 0x34]; };
extern struct G_3900 *PATHI_selectedPlayer_3900 __asm__("PATHI_selectedPlayer");
extern void (*PATHI_nodeCallback_3900)(int, int) __asm__("PATHI_nodeCallback");
extern int PATHI_selectedId_3900 __asm__("PATHI_selectedId");
extern unsigned int PATHI_tick_3900 __asm__("PATHI_tick");
extern struct P_3900 PATHI_players_3900[4] __asm__("PATHI_players");
extern void f6210_3900(void *, int, int) __asm__("memset");
extern void f0B18_3900(void *, void *) __asm__("PATHI_appendItem");
extern char *fcopy_3900(void *) __asm__("PATHI_copyevent");
extern int f1F80_3900(unsigned int, char *) __asm__("PATHI_queueEvent");

/**
 * Follows a path from node @p start through its control nodes until it reaches a playable node, and returns that node.
 *
 * Every node number is first remapped through node @p id's list (PATHI_remapNode). While the record's type (+0x0) is 0 or
 * less: type 0 makes it the voice's current record (+0x30); when its +0x8 bits 10-14 name a cue, a timed type-6 item
 * (time tick + 9632, cue index, flag from player table +0x54) is built (PATHI_appendItem), copied (PATHI_copyevent) and
 * queued (PATHI_queueEvent); a random-selector flag (+0x4 bits 17-19 == 2) draws the selector from the tick, and the
 * node-change callback PATHI_nodeCallback (PATH_setCallbacks) is called. Type -1 starts a repeat on its voice (+0x2C node, count
 * from bits 28-31), type -2 draws a random selector, type -3 queues the event its +0xC names. The next node is
 * PATHI_pickBranch's branch for the selector, which then reverts to @p vel.
 *
 * @param id  the node whose remap list applies
 * @param start  the first node
 * @param vel  the selector value
 * @return the playable node reached (remapped)
 */
int PATHI_followPath(int id, int start, int vel) {
    struct Ev_3900 ev;
    struct Q_3900 eventHeader;
    struct E_3900 *nodeRec;
    struct V_3900 *pathVoice;
    unsigned int t;
    unsigned int w;
    short k;
    short type;
    int save;

    save = vel;
    k = PATHI_remapNode(id, start);
    nodeRec = (struct E_3900 *)(PATHI_selectedPlayer_3900->hdr + PATHI_selectedPlayer_3900->a[k] * 4);
    pathVoice = PATHI_selectedPlayer_3900->voices[nodeRec->h2 & 0x1F];
    while (nodeRec->type <= 0) {
        type = nodeRec->type;
        if (type == 0) {
            pathVoice->cur = nodeRec;
            if (nodeRec->w8 & 0x7C00) {
                f6210_3900(&eventHeader, 0, 0x10);
                f6210_3900(&ev, 0, 0x10);
                t = PATHI_selectedPlayer_3900->tab54[((nodeRec->w8 >> 10) & 0x1F) - 1];
                if (t & 0x80) {
                    ev.bC = 100;
                } else {
                    ev.bC = 0;
                }
                ev.f1 = (t >> 7) & 1;
                ev.b9 = 6;
                ev.hE = 9632;
                ev.f7 = ((nodeRec->w8 >> 10) & 0x1F) - 1;
                ev.b8 = -1;
                eventHeader.p1 = ev.hE;
                ev.w4 = PATHI_tick_3900 + ev.hE;
                ev.w0 = 0x1F000001;
                eventHeader.b = 0;
                f0B18_3900(&eventHeader, &ev);
                f1F80_3900(PATHI_players_3900[0].x30, fcopy_3900(&eventHeader));
            }
            if ((nodeRec->w4 & 0xE0000) == 0x20000) {
                vel = (PATHI_tick_3900 / 23) & 0x7F;
            }
            if (PATHI_nodeCallback_3900 != 0) {
                PATHI_nodeCallback_3900(PATHI_selectedId_3900, k);
            }
        } else if (type == -1) {
            w = *(unsigned int *)nodeRec;
            if (w & 0xF0000000) {
                if (k != pathVoice->h2C) {
                    pathVoice->h2C = k;
                    pathVoice->lo = w >> 28;
                }
            }
        } else if (type == -2) {
            vel = (PATHI_tick_3900 / 23) & 0x7F;
        } else if (type == -3) {
            f1F80_3900(PATHI_selectedPlayer_3900->x30, (PATHI_selectedPlayer_3900->hdr + PATHI_selectedPlayer_3900->b[(nodeRec->wC >> 2) & 0xFFF] * 4));
        }
        t = PATHI_pickBranch(k, vel);
        vel = save;
        k = PATHI_remapNode(id, t);
        nodeRec = (struct E_3900 *)(PATHI_selectedPlayer_3900->hdr + PATHI_selectedPlayer_3900->a[k] * 4);
    }
    return (short)PATHI_remapNode(id, k);
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_remapNode);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Looks up id's remap list in the table at PATHI_selectedPlayer and returns what value maps to, or value.
struct T_3C90 { char pad[0x34]; int *words; short *index; char pad2[0xC]; int *ranges; };
extern struct T_3C90 *PATHI_selectedPlayer_3C90 __asm__("PATHI_selectedPlayer");
/**
 * Remaps a node number through node @p id's remap list; returns @p value unchanged when there is none.
 *
 * The list number is byte +0x4 of the node's record (selected player's data +0x34 at its +0x38 offset); 0 means no
 * list. The list's words lie between ranges (player +0x48) [k - 1] and [k]; each maps its high half to its low half,
 * applied in order, so mappings can chain. A negative @p id returns @p value.
 *
 * @param id  the node owning the list
 * @param value  the node number to remap
 * @return the remapped node number
 */
int PATHI_remapNode(int id, int value) {
    struct T_3C90 *pathPlayer;
    int *words;
    int k, start, n, w, i;
    int *remapList;
    int mapped = value;
    if (id < 0)
        return mapped;
    pathPlayer = PATHI_selectedPlayer_3C90;
    words = pathPlayer->words;
    k = *((unsigned char *)&words[pathPlayer->index[id]] + 4);
    if (k == 0)
        return mapped;
    start = pathPlayer->ranges[k - 1];
    n = pathPlayer->ranges[k] - start;
    remapList = &words[start];
    for (i = 0; i < n; i++) {
        w = remapList[i];
        if (mapped == (w >> 16))
            mapped = w & 0xFFFF;
    }
    return mapped;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathserve", PATHI_advanceVoice);
#ifdef SKIP_ASM
struct V_3D20 {
    char pad0;
    unsigned char b1;
    char pad2[0x20 - 2];
    unsigned int lo : 4;
    int ch : 5;
    unsigned int hi : 23;
    char pad24[0x2F - 0x24];
    unsigned char b2F;
    char pad30[6];
    short h36;
    char pad38[0x110 - 0x38];
};
struct E_3D20 { unsigned short h0; unsigned short h2; unsigned int w4; int w8; int wC; };
struct G_3D20 {
    char pad0[0x34];
    char *hdr;
    short *a;
    char pad3C[0x58 - 0x3C];
    struct V_3D20 *voices[32];
    char padD8[0x91C - 0xD8];
    int x91C;
};
extern struct G_3D20 *PATHI_selectedPlayer_3D20 __asm__("PATHI_selectedPlayer");
extern void f_4050_3D20(int) __asm__("PATHI_postNodeStart");
extern int f_41A8_3D20(struct V_3D20 *) __asm__("PATHI_queueNode");

/**
 * Moves path voice @p idx of the selected player on to its next node and queues it, or hands the path to another voice.
 *
 * Saves the voice and the pending-event count. A voice on a channel of a node with flag 2 (+0xC) stays on that node for
 * the next channel; otherwise PATHI_pickBranch picks the branch for its selector (+0x1), and PATHI_followPath walks the
 * control nodes. If the node reached belongs to another existing voice, this voice stops (+0x36 = -1) and PATHI_postNodeStart
 * posts the hand-over; otherwise the node becomes the voice's (+0x36) and PATHI_queueNode queues it. When that fails
 * (negative, other than -9999) the voice and the event count are restored.
 *
 * @param idx  the voice slot (0..23)
 */
void PATHI_advanceVoice(int idx) {
    struct V_3D20 save;
    struct V_3D20 *pathVoice;
    struct V_3D20 *w;
    struct E_3D20 *nodeRec;
    int old;
    int ch;
    int sel;
    int n;
    int k;
    int queueResult;

    sel = -1;
    old = PATHI_selectedPlayer_3D20->x91C;
    pathVoice = PATHI_selectedPlayer_3D20->voices[idx];
    save = *pathVoice;
    ch = -1;
    k = pathVoice->h36;
    nodeRec = (struct E_3D20 *)(PATHI_selectedPlayer_3D20->hdr + PATHI_selectedPlayer_3D20->a[k] * 4);
    n = pathVoice->ch;
    if (pathVoice->b2F) {
        ch = 1;
    }
    if (n > 0 && (nodeRec->wC & 2) && (int)(((nodeRec->w4 >> 24) & 0xF) * ((nodeRec->w4 >> 20) & 0xF)) >= n) {
        sel = k;
        ch = n;
    } else if (pathVoice->h36 >= 0) {
        sel = PATHI_pickBranch(pathVoice->h36, pathVoice->b1);
    }
    if (sel >= 0) {
        sel = PATHI_followPath(pathVoice->h36, sel, pathVoice->b1);
    }
    nodeRec = (struct E_3D20 *)(PATHI_selectedPlayer_3D20->hdr + PATHI_selectedPlayer_3D20->a[sel] * 4);
    w = PATHI_selectedPlayer_3D20->voices[nodeRec->h2 & 0x1F];
    if (w != 0 && w != pathVoice) {
        pathVoice->h36 = -1;
        pathVoice->ch = ch;
        f_4050_3D20(sel);
        return;
    }
    pathVoice->h36 = sel;
    pathVoice->ch = ch;
    queueResult = f_41A8_3D20(pathVoice);
    if (queueResult >= 0 || queueResult == -9999) {
        return;
    }
    PATHI_selectedPlayer_3D20->x91C = old;
    *pathVoice = save;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_postNodeStart);
#ifdef SKIP_ASM
extern void PATHI_appendItem_4050(void *, void *) __asm__("PATHI_appendItem");
extern void PATHI_queueEvent_4050(int, int) __asm__("PATHI_queueEvent");
extern int func_003D2068_4050(void *) __asm__("PATHI_copyevent");
extern void PATHI_getVoiceSegment_4050(int, void *) __asm__("PATHI_getVoiceSegment");
extern void *memset_4050(void *, int, int) __asm__("memset");
extern char *PATHI_selectedPlayer_4050[] __asm__("PATHI_selectedPlayer");
struct M_4050 {
    int w0;
    int w4;
    unsigned char b8;
    unsigned char b9;
    unsigned char ba, bb;
    short sc;
    char be;
    char bf;
};
struct G_4050 { char pad[0x58]; int a[1]; };
struct B_4050 { char pad[0x18]; int w18; char rest[4]; };

/**
 * Posts an event that starts path node @p idx on its own voice, after the current voice's segment when one is playing.
 *
 * Does nothing when the node's voice slot (record +0x2 bits 0-4) is empty. The event, for id 0x11000000 | (1 << voice)
 * (always class 1, group 0), gets a type-2 item timed 10 before the current voice's segment start (PATHI_getVoiceSegment on
 * voice player +0x0) when the player's current voice (+0x0) is set, then a type-4 item for node @p idx (+0xC) with the
 * node's bits 21-26 at +0x8. PATHI_copyevent copies it and PATHI_queueEvent queues the copy.
 *
 * @param idx  the node
 * @return the queued copy, or 0
 */
int PATHI_postNodeStart(int idx) {
    struct M_4050 item;
    struct M_4050 eventHeader;
    struct B_4050 buf;
    char *pathPlayer = PATHI_selectedPlayer_4050[0];
    char *nodeRec = *(char **)(pathPlayer + 0x34) + *(short *)(*(char **)(pathPlayer + 0x38) + idx * 2) * 4;
    int eventCopy = 0;
    int k, voiceMask;
    if (nodeRec != 0) {
        k = *(unsigned short *)(nodeRec + 2) & 0x1F;
        if (((struct G_4050 *)pathPlayer)->a[k] != 0) {
            voiceMask = (int)((1L << k) | 0x11000000);
            memset_4050(&eventHeader, 0, 0x10);
            memset_4050(&item, 0, 0x10);
            if (*(int *)PATHI_selectedPlayer_4050[0] >= 0) {
                PATHI_getVoiceSegment_4050(((struct G_4050 *)PATHI_selectedPlayer_4050[0])->a[*(int *)PATHI_selectedPlayer_4050[0]], &buf);
                item.b9 = 2;
                item.w0 = voiceMask;
                *(int *)&item.sc = buf.w18 - 10;
                PATHI_appendItem_4050(&eventHeader, &item);
            }
            item.b9 = 4;
            item.w0 = voiceMask;
            item.b8 = (*(unsigned int *)nodeRec >> 21) & 0x3F;
            item.sc = idx;
            item.be = -1;
            PATHI_appendItem_4050(&eventHeader, &item);
            eventCopy = func_003D2068_4050(&eventHeader);
            PATHI_queueEvent_4050(voiceMask, eventCopy);
        }
    }
    return eventCopy;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathserve", PATHI_queueNode);
#ifdef SKIP_ASM
// PORT: 64-bit double soft-float helpers called directly (EE has no double FPU).
struct E_41A8 {
    short h0;
    unsigned short h2;
    unsigned int w4;
    unsigned int w8;
    unsigned int wC;
};
struct T_41A8 { int a; unsigned int len; };
struct G_41A8 {
    int f0;
    char pad4[0x34 - 0x4];
    char *hdr;
    short *idx;
    char pad3C[0x50 - 0x3C];
    struct T_41A8 *tab;
    char pad54[0x58 - 0x54];
    int a58[1];
};
struct R_41A8 { int f0; unsigned int f4; int f8; int fC; };
struct V_41A8 {
    char pad0[0x4];
    signed char f4;
    char pad5[0x20 - 0x5];
    unsigned int lo : 4;
    int ch : 5;
    unsigned int b9 : 5;
    unsigned int count : 5;
    unsigned int idx : 5;
    unsigned int hi : 8;
    char pad24[0x2F - 0x24];
    unsigned char f2F;
    struct E_41A8 *f30;
    signed char f34;
    char pad35;
    short h36;
    char pad38[0x40 - 0x38];
    unsigned int f40;
    unsigned int f44;
    int f48;
    int f4C;
    char pad50[0x54 - 0x50];
    int f54;
    int f58;
    char f5C[0xFC - 0x5C];
    struct R_41A8 *fFC;
    char pad100[0x10C - 0x100];
    unsigned int f10C;
};
struct B_41A8 { int f0; int f4; int f8; int fC; int f10; int f14; int f18; int f1C; };
struct S_41A8 { int a0; int a4; int a8; int ac; unsigned int a10; int a14; int a18; int a1c; };

extern struct G_41A8 *D_0044F420_41A8 __asm__("PATHI_selectedPlayer");
extern unsigned int D_0044F438_41A8 __asm__("PATHI_tick");
extern unsigned int PATHI_lastSyncTick_41A8 __asm__("PATHI_lastSyncTick");
extern int func_002AE7A8_41A8(int, int, void *, int, unsigned int, signed char, int, int) __asm__("pathxSND_play");
extern int func_002AEAA8_41A8(int, unsigned int) __asm__("pathxSND_getRequestPosition");
extern int func_002AF428_41A8(int) __asm__("pathxSND_getVolume");
extern int func_003D32B8_41A8(int, struct S_41A8 *) __asm__("PATHI_getVoiceSegment");
extern unsigned PATHI_pickStartBeat_41A8(struct E_41A8 *, int, struct B_41A8 *) __asm__("PATHI_pickStartBeat");
extern double litodp_41A8(int) __asm__("litodp");
extern double func_00411FD8_41A8(double, double) __asm__("dpmul");
extern int dptoli_41A8(double) __asm__("dptoli");

static __inline__ struct E_41A8 *ent_41A8(int i) {
    return (struct E_41A8 *)(D_0044F420_41A8->hdr + D_0044F420_41A8->idx[i] * 4);
}

static __inline__ void info_41A8(int h, struct S_41A8 *p) {
    if (func_003D32B8_41A8(h, p) < 0) {
        p->a4 = 0;
        p->a10 = 0xFFFFFFFF;
    }
}

static __inline__ int get_41A8(struct T_41A8 *tab, int i) {
    return *(int *)((char *)tab + i * 8);
}

static __inline__ int start_41A8(int i) {
    int v = 0;
    struct E_41A8 *e;
    if (i < 0 || i >= *(unsigned short *)(D_0044F420_41A8->hdr + 0x12)) {
        return 0;
    }
    e = ent_41A8(i);
    if (e->h0 > 0) {
        v = get_41A8(D_0044F420_41A8->tab, e->h0 - 1);
    }
    return v;
}

// FAKEMATCH: the dead store `len = x` after `x += len`; plain form 97.64%. It keeps gcc from making a conditional move
// of the branch and changes nothing.
/**
 * Queues the sample of a path voice's node (+0x36) as the voice's next request, and records it.
 *
 * With node events (+0x2F) the first pass picks the repeat count (PATHI_pickStartBeat); the start tick (+0x48) of a node that
 * hands over from the player's current voice follows that voice's segment (PATHI_getVoiceSegment), and the request goes
 * out (pathxSND_play) only once half of the node's length has passed since the last one. Without them the node restarts
 * when nothing of the voice's requests is left to play. A request that is accepted takes the next slot of the voice's
 * request ring (+0xFC, +0x20 bits 14-18 of 19-23).
 *
 * @param a  the path voice
 * @return the request, negative when it was refused, 0 for a voice without a node, -9999 when it has to wait
 */
int PATHI_queueNode(struct V_41A8 *a) {
    struct B_41A8 buf;
    struct S_41A8 s;
    unsigned int m;
    int restart;
    unsigned int i;
    int pan;
    int chv;
    int fired;
    int vol;
    int sum;
    int len;
    int start;
    int prev;
    int r;
    int prog;
    int x;
    struct E_41A8 *e;
    struct R_41A8 *rec;

    vol = 0;
    prog = 0;
    restart = 0;
    fired = 0;
    prev = 0;
    if (D_0044F420_41A8->f0 >= 0) {
        prev = D_0044F420_41A8->a58[D_0044F420_41A8->f0];
    }
    sum = 0;
    if (a->h36 >= 0) {
        for (i = 0; i < a->count; i++) {
            r = func_002AEAA8_41A8(a->f54, i);
            if (r >= 0) {
                sum += r;
            }
        }
        e = ent_41A8(a->h36);
        if (a->f2F == 0) {
            if (sum <= 0) {
                restart = -1;
                if (a->f4C == 0) {
                    a->f4C = D_0044F438_41A8;
                }
            }
            a->ch = -1;
        } else if (a->ch <= 0) {
            prog = 1;
            vol = a->ch = PATHI_pickStartBeat_41A8(e, prev, &buf);
            if (a->ch <= 0) {
                a->ch = 1;
            }
        }
        chv = a->ch;
        pan = dptoli_41A8(func_00411FD8_41A8(func_00411FD8_41A8(litodp_41A8(a->f4), 0.01), litodp_41A8(a->f34)));
        if (pan < 0) {
            pan = func_002AF428_41A8(a->f54);
        }
        a->f30 = ent_41A8(e->w8 >> 20);
        a->f40 = a->f44 = D_0044F420_41A8->tab[e->h0 - 1].len;
        start = start_41A8(a->h36);
        if (a->f2F != 0) {
            if (prev != 0 && prev != (int)a
                && ((m = a->f30->w8 & 0x300) == 0x100 || m == 0x200 || m == 0x300)) {
                if (e->w4 & 0xF00000) {
                    a->f44 /= (e->w4 >> 20) & 0xF;
                }
                if (e->w4 & 0xF000000) {
                    a->f40 /= ((e->w4 >> 24) & 0xF) * ((e->w4 >> 20) & 0xF);
                }
                if (prog == 0) {
                    if (a->f10C != 0) {
                        if (a->f10C >= D_0044F438_41A8 + 5) {
                            return -9999;
                        }
                        a->f10C = 0;
                        info_41A8(prev, &s);
                        x = s.a10;
                        if (s.a4 / 2 >= x) {
                            x = s.a10 + s.a4;
                        }
                        a->f48 = x + D_0044F438_41A8;
                    } else {
                        info_41A8(prev, &s);
                        x = s.a10;
                        len = s.a4;
                        if ((int)a->f40 / 2 >= x) {
                            x += len;
                            len = x;
                        }
                        a->f48 = D_0044F438_41A8 + x;
                    }
                } else {
                    m = a->f30->w8 & 0x300;
                    if (m == 0x100 || m == 0x300) {
                        a->f48 = 0;
                        x = buf.f10;
                        a->f10C = x + D_0044F438_41A8;
                        a->f10C -= a->f10C % 10;
                        return -9999;
                    } else if (m == 0x200) {
                        if (vol < 0) {
                            vol = -vol;
                            x = buf.f10 + vol * buf.f4;
                        } else {
                            x = buf.f10;
                        }
                        a->f48 = D_0044F438_41A8 + x;
                    }
                }
                if (D_0044F438_41A8 - PATHI_lastSyncTick_41A8 >= a->f40 >> 1) {
                    fired = 1;
                    a->f58 = func_002AE7A8_41A8(a->f54, restart, a->f5C, start, a->f40, pan, a->ch, 0);
                    PATHI_lastSyncTick_41A8 = D_0044F438_41A8;
                }
            } else {
                a->f48 = 0;
                a->f58 = func_002AE7A8_41A8(a->f54, restart, a->f5C, start, a->f40, pan, a->ch, 0);
            }
            a->f4C = 0;
            if (fired != 0) {
                if (!(a->ch++ < (int)(((e->w4 >> 24) & 0xF) * ((e->w4 >> 20) & 0xF)) && (e->wC & 2))) {
                    a->ch = 0;
                }
            }
        } else {
            a->f58 = func_002AE7A8_41A8(a->f54, restart, a->f5C, start, a->f40, pan, a->ch, 0);
        }
        if (a->f58 >= 0) {
            unsigned int n;
            rec = &a->fFC[a->idx];
            e = ent_41A8(a->h36);
            rec->fC = a->f58;
            rec->f0 = a->h36;
            rec->f4 = D_0044F420_41A8->tab[e->h0 - 1].len;
            rec->f8 = chv;
            a->idx++;
            if (a->idx >= (n = a->count)) {
                a->idx = 0;
            }
        }
    } else {
        a->f58 = -1;
        a->ch = 0;
        a->h36 = -1;
        a->f30 = 0;
        return 0;
    }
    return a->f58;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_getNodeLength);
#ifdef SKIP_ASM
typedef struct E_4898 { short v; short w; } E_4898;
typedef struct B_4898 { E_4898 ent[0x40]; } B_4898;
typedef struct A_4898 { char pad0[0x34]; B_4898 *b; short *idx; char pad1[0x50 - 0x3C]; char *arr; } A_4898;
extern A_4898 *PATHI_selectedPlayer_F420[] __asm__("PATHI_selectedPlayer");

static inline int get_4898(char *arr, int i) {
    return *(int *)(arr + i * 8);
}

/**
 * Returns the first word of path node @p node's length entry, or 0.
 *
 * Valid nodes are below the path data's node count (+0x12); the record's +0x0 is the 1-based index into the player's
 * length table (+0x50, 8 bytes per entry), 0 meaning none.
 *
 * @param node  the node
 * @return the entry's first word, 0 for an invalid node or no entry
 */
int PATHI_getNodeLength(int node) {
    int var_7;
    A_4898 *pathPlayer;
    B_4898 *pathData;
    short lenIndex;

    var_7 = 0;
    if (node < 0) return 0;
    pathPlayer = PATHI_selectedPlayer_F420[0];
    pathData = pathPlayer->b;
    if (node >= *(unsigned short *)((char *)pathData + 0x12)) return 0;
    lenIndex = pathData->ent[pathPlayer->idx[node]].v;
    if (lenIndex > 0) {
        var_7 = get_4898(pathPlayer->arr, lenIndex - 1);
    }
    return var_7;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_getTimeToSegmentEnd);
#ifdef SKIP_ASM
struct S_4900 {
    int a0;
    int a4;
    int a8;
    int ac;
    unsigned int a10;
    int a14;
    int a18;
    int a1c;
};
extern int PATHI_getVoiceSegment(int, struct S_4900 *);

/**
 * Returns how far a path voice is from its next segment boundary, and optionally the segment length.
 *
 * Uses PATHI_getVoiceSegment's timing; a negative result there would give length 0 and -1.
 *
 * @param pathVoice  the path voice
 * @param segLenOut  receives the segment length, or 0
 * @return the distance to the next segment boundary
 */
int PATHI_getTimeToSegmentEnd(int pathVoice, int *segLenOut) {
    struct S_4900 timing;

    if (PATHI_getVoiceSegment(pathVoice, &timing) < 0) {
        timing.a4 = 0;
        timing.a10 = 0xFFFFFFFF;
    }
    if (segLenOut != 0) {
        *segLenOut = timing.a4;
    }
    return timing.a10;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_getQueuedAmount);
#ifdef SKIP_ASM
/**
 * Returns the total amount a path voice has queued on its sound monitor: the sum of pathxSND_getRequestPosition over the voice's
 * request entries (+0x20 bits 14-18), skipping negative results.
 *
 * @param pathVoice  the path voice
 * @return the total
 */
int PATHI_getQueuedAmount(char *pathVoice) {
    int temp_2;
    int total = 0;
    unsigned int i;

    for (i = 0; i < ((*(unsigned int *)(pathVoice + 0x20) >> 0xE) & 0x1F); i++) {
        temp_2 = pathxSND_getRequestPosition(*(int *)(pathVoice + 0x54), i);
        if (temp_2 >= 0) {
            total += temp_2;
        }
    }
    return total;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_findNearestBranch);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Returns v of the entry whose a/b byte is closest to t (first 127-or-better wins), -1 for an empty table.
struct E_49D0 { signed char a; signed char b; unsigned short v; };
/**
 * Returns the target of the branch whose selector range edge is nearest @p target, or -1 for an empty table.
 *
 * Each 4-byte entry holds a low and a high selector byte and a target; the distance is the smaller of the two edge
 * distances and the first entry under 0x7F that improves on the best wins. The same search is inlined in PATHI_pickBranch
 * as its fallback.
 *
 * @param n  the number of entries
 * @param target  the selector value
 * @param tab  the branch entries
 * @return the chosen target, -1 when @p n is 0 or less
 */
int PATHI_findNearestBranch(int n, int target, struct E_49D0 *tab) {
    int best;
    struct E_49D0 *bp = tab;
    int i;
    if (n <= 0) return -1;
    best = 0x7F;
    for (i = 0; i < n; i++) {
        int distA = tab[i].a - target;
        int distB = tab[i].b - target;
        int dist;
        if (distA <= -1) distA = -distA;
        if (distB <= -1) distB = -distB;
        dist = distA < distB ? distA : distB;
        if (dist < best) {
            best = dist;
            bp = &tab[i];
        }
    }
    return bp->v;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_getRequestTable);
#ifdef SKIP_ASM
struct E_4A50 { char pad[0x30]; unsigned mask; int pathData; char pad2[0x8EC]; int *tab; };
extern struct E_4A50 PATHI_players_4A50[] __asm__("PATHI_players");

/**
 * Returns the request table of the path voice an id names: player +0x924 [voice] for the lowest voice bit of
 * @p pathId, in the first player with tables, in use, sharing class and group bits.
 *
 * @param pathId  the path id
 * @return the voice's request table, or 0
 */
int PATHI_getRequestTable(unsigned pathId) {
    unsigned i, voiceBit;
    unsigned hi = pathId & 0xF0000000;
    unsigned mid = pathId & 0x0F000000;
    unsigned voiceBits = pathId & 0xFFFFFF;
    for (i = 0; i < 4; i++) {
        unsigned mk = PATHI_players_4A50[i].mask;
        if (PATHI_players_4A50[i].tab != 0 && PATHI_players_4A50[i].pathData != 0 &&
            (mk & hi) && (mk & mid)) {
            for (voiceBit = 0; voiceBit < 0x18; voiceBit++) {
                if ((voiceBits >> voiceBit) & 1)
                    return PATHI_players_4A50[i].tab[voiceBit];
            }
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_findLeadingVoice);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* PATHI players: PATHI_players[4] (0x928 each), PATHI_selectedPlayer points at one (PATHI_selectPlayer). Layout
   from every use in this unit; field names are their offsets. */


static inline int valid_4B00(struct sPathVoice *e) { return e->f36 >= 0 && e->f30 != 0; }

/**
 * Records the selected path player's leading voice: the active voice with the largest position (+0x24).
 *
 * Active means not paused (+0x3 == 0) with a node (+0x36 >= 0) and a record (+0x30). The player's +0x0 gets its index
 * (-1 when none), +0x4 its position and +0x8 bits 21-26 of its record's first word.
 */
void PATHI_findLeadingVoice(void) {
    int i;
    PATHI_selectedPlayer->f00 = -1;
    PATHI_selectedPlayer->f04 = 0;
    PATHI_selectedPlayer->f08 = 0;
    for (i = 0; i < 24; i++) {
        struct sPathVoice *pathVoice = PATHI_selectedPlayer->f58[i];
        if (pathVoice != 0 && pathVoice->f03 == 0 && valid_4B00(pathVoice) && PATHI_selectedPlayer->f04 < pathVoice->f24) {
            PATHI_selectedPlayer->f04 = pathVoice->f24;
            PATHI_selectedPlayer->f00 = i;
            PATHI_selectedPlayer->f08 = (*pathVoice->f30 >> 21) & 0x3F;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_selectPlayerById);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Finds the active entry whose id (f30) matches and selects it through the inlined PATHI_selectPlayer body.
struct E_4BB0 { char pad[0x30]; int pathId; int pathData; char pad2[0x928 - 0x38]; };
extern struct E_4BB0 PATHI_players_4BB0[] __asm__("PATHI_players");
extern unsigned int PATHI_selectedId_4BB0 __asm__("PATHI_selectedId");
extern struct E_4BB0 *PATHI_selectedPlayer_4BB0 __asm__("PATHI_selectedPlayer");
static inline int select_4BB0(int i) {
    if (PATHI_selectedId_4BB0 == 0) PATHI_selectedId_4BB0 = 0xFFFFFFFF;
    if ((unsigned int)i < 4 && PATHI_players_4BB0[i].pathData != 0) {
        PATHI_selectedId_4BB0 = PATHI_players_4BB0[i].pathId;
        PATHI_selectedPlayer_4BB0 = &PATHI_players_4BB0[i];
        return PATHI_selectedId_4BB0;
    }
    if (i != -1) PATHI_selectedId_4BB0 = 0;
    return PATHI_selectedId_4BB0;
}
/**
 * Selects the path player in use whose id (+0x30) equals @p id exactly (the inlined PATHI_selectPlayer).
 *
 * @param id  the player id (class and group byte)
 * @return the selected id, 0 when no player matches
 */
int PATHI_selectPlayerById(int id) {
    int i;
    for (i = 0; i < 4; i++) {
        if (PATHI_players_4BB0[i].pathData != 0 && PATHI_players_4BB0[i].pathId == id) {
            return select_4BB0(i);
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_sortPlayers);
#ifdef SKIP_ASM
struct E_4C40 {
    char pad0[0x30];
    unsigned int mask;
    void *hdr;
    char pad38[0x928 - 0x38];
};
extern struct E_4C40 PATHI_players_4C40[4] __asm__("PATHI_players");

/**
 * Sorts the path players (PATHI_players, 0x928 bytes each) that have path data (+0x34) by id (+0x30), lowest first, by
 * swapping whole records. Players without data stay where they are. Called by PATH_closeVoice when a player empties.
 */
void PATHI_sortPlayers(void) {
    struct E_4C40 swapRec;
    int i;
    int j;

    for (i = 0; i < 4; i++) {
        if (PATHI_players_4C40[i].hdr != 0) {
            for (j = i + 1; j < 4; j++) {
                if (PATHI_players_4C40[j].hdr != 0 && PATHI_players_4C40[j].mask < PATHI_players_4C40[i].mask) {
                    swapRec = PATHI_players_4C40[i];
                    PATHI_players_4C40[i] = PATHI_players_4C40[j];
                    PATHI_players_4C40[j] = swapRec;
                }
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathserve", PATHI_serviceVoices);
#ifdef SKIP_ASM
struct Str_4F10 {
    char pad00[0x3];
    unsigned char f3;
    char pad04[0xD - 0x4];
    signed char fD;
    signed char fE;
    char pad0F[0x15 - 0xF];
    signed char f15;
    char pad16[0x1D - 0x16];
    signed char f1D;
    char pad1E[0x24 - 0x1E];
    int f24;
    char pad28[0x2F - 0x28];
    unsigned char f2F;
    int f30;
    char pad34[0x36 - 0x34];
    short f36;
    char pad38[0x48 - 0x38];
    unsigned int f48;
    unsigned int f4C;
    char pad50[0x54 - 0x50];
    int f54;
};
struct Mgr_4F10 {
    char pad00[0xC];
    unsigned int fC;
    unsigned int f10;
    char pad14[0x58 - 0x14];
    struct Str_4F10 *slot[24];
};
extern struct Mgr_4F10 *PATHI_selectedPlayer_4F10 __asm__("PATHI_selectedPlayer");
extern unsigned char PATHI_servicePass_4F10 __asm__("PATHI_servicePass");
extern unsigned int PATHI_tick_4F10 __asm__("PATHI_tick");

/**
 * Services the voices of the selected path player for one pass: runs their ramps and moves due voices to their next
 * node.
 *
 * The pass kind is PATHI_servicePass ('B' or ' ', set by PATHI_serviceTick); its look-ahead is the player's +0x10 for 'B' and +0xC
 * otherwise, and a normal pass first services the pending events (PATHI_serviceEvents) and afterwards repeats that until it
 * does nothing. For each voice not paused (+0x3), one with a node and a record runs its three ramps (PATHI_stepVolumeRamp,
 * PATHI_stepSendRamp, PATHI_stepDryRamp when +0xD, +0x15, +0x1D are set). Voices of the other pass kind (+0x2F) or without a
 * node stop there. A voice with a release time (+0x4C) has its hold released (pathxSND_releaseHold) once tick + look-ahead / 2
 * reaches it. Otherwise, when its monitor is streaming (pathxSND_isBusy), it advances (PATHI_advanceVoice) once tick +
 * position + look-ahead passes its end time (+0x48), or, without one, once the queued amount (PATHI_getQueuedAmount) no longer
 * exceeds its position (+0x24); +0xE becomes -1 first when it was 0 and pathxSND_getVolume reports 0.
 */
void PATHI_serviceVoices(void) {
    int isB = PATHI_servicePass_4F10 == 'B';
    unsigned int step;
    unsigned int i;
    struct Str_4F10 *pathVoice;
    unsigned int end;
    int ok;
    int queued;
    int skip;

    if (isB) {
        step = PATHI_selectedPlayer_4F10->f10;
    } else {
        step = PATHI_selectedPlayer_4F10->fC;
    }
    if (!isB) {
        PATHI_serviceEvents();
    }
    for (i = 0; i < 24; i++) {
        pathVoice = PATHI_selectedPlayer_4F10->slot[i];
        if (pathVoice == 0 || pathVoice->f3 != 0) {
            continue;
        }
        ok = 0;
        end = PATHI_tick_4F10 + pathVoice->f24;
        if (pathVoice->f36 >= 0) {
            ok = pathVoice->f30 != 0;
        }
        if (ok) {
            if (pathVoice->fD >= 0) {
                PATHI_stepVolumeRamp(pathVoice);
            }
            if (pathVoice->f15 >= 0) {
                PATHI_stepSendRamp(pathVoice);
            }
            if (pathVoice->f1D >= 0) {
                PATHI_stepDryRamp(pathVoice);
            }
        }
        if ((pathVoice->f2F != 0) != isB || !ok) {
            continue;
        }
        if (pathVoice->f4C != 0) {
            if (PATHI_tick_4F10 + (step >> 1) >= pathVoice->f4C) {
                pathxSND_releaseHold(pathVoice->f54, 0);
                pathVoice->f4C = 0;
            }
        } else if (pathxSND_isBusy(pathVoice->f54) != 0) {
            queued = PATHI_getQueuedAmount(pathVoice);
            if (pathVoice->f48 != 0) {
                end += step;
                skip = end < pathVoice->f48;
            } else {
                skip = pathVoice->f24 < queued;
            }
            if (!skip) {
                if (pathVoice->fE == 0 && pathxSND_getVolume(pathVoice->f54) == 0) {
                    pathVoice->fE = -1;
                }
                PATHI_advanceVoice(i);
            }
        }
    }
    while (!isB && PATHI_serviceEvents() != 0) {
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathserve", PATHI_serviceTick);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct T_5128 { char pad[0x30]; unsigned int pathId; int pathData; char pad2[0x928 - 0x38]; };
extern unsigned char PATHI_initializedFlag_5128 __asm__("PATHI_initializedFlag");
extern unsigned char PATHI_allPaused_5128 __asm__("PATHI_allPaused");
extern unsigned char PATHI_servicePass_5128 __asm__("PATHI_servicePass");
extern unsigned int PATHI_selectedId_5128 __asm__("PATHI_selectedId");
extern int PATHI_tick_5128 __asm__("PATHI_tick");
extern struct T_5128 *PATHI_selectedPlayer_5128 __asm__("PATHI_selectedPlayer");
extern struct T_5128 PATHI_players_5128[] __asm__("PATHI_players");
extern int pathxSND_getTimeMs_5128(void) __asm__("pathxSND_getTimeMs");

static inline unsigned int select_5128(int i) {
    if ((unsigned int)i < 4) {
        PATHI_selectedPlayer_5128 = &PATHI_players_5128[i];
        return PATHI_selectedId_5128 = PATHI_players_5128[i].pathId;
    } else if (i != -1) {
        PATHI_selectedId_5128 = 0;
    }
    return PATHI_selectedId_5128;
}

void PATHI_serviceTick_impl(unsigned char k) __asm__("PATHI_serviceTick");
/**
 * Runs one service tick of the path system over every player in use, unless it is paused, down or busy.
 *
 * Does nothing when the global pause (PATHI_allPaused) is set, the system is not initialised (PATHI_initializedFlag) or a selection is
 * active (PATHI_selectedId). Stores the pass kind @p k in PATHI_servicePass, marks the system busy, reads the tick PATHI_tick from
 * pathxSND_getTimeMs and brackets the work with pathxSND_refreshAll(0) / (1). Each player in use is selected and gets
 * PATHI_findLeadingVoice (leading voice) and PATHI_serviceVoices (voice service). Clears the selection at the end.
 *
 * @param k  the pass kind: ' ' (PATHI_serviceNormalPass) or 'B' (PATHI_serviceBPass)
 */
void PATHI_serviceTick_impl(unsigned char k) {
    unsigned char i;
    if (PATHI_allPaused_5128 != 0) return;
    if (PATHI_initializedFlag_5128 == 0) return;
    if (PATHI_selectedId_5128 != 0) return;
    PATHI_servicePass_5128 = k;
    PATHI_selectedId_5128 = 0xFFFFFFFF;
    PATHI_tick_5128 = pathxSND_getTimeMs_5128();
    pathxSND_refreshAll(0);
    for (i = 0; i < 4; i++) {
        if (PATHI_players_5128[i].pathData == 0) continue;
        if (PATHI_selectedId_5128 == 0) PATHI_selectedId_5128 = 0xFFFFFFFF;
        if (select_5128(i) != 0) {
            PATHI_findLeadingVoice();
            PATHI_serviceVoices();
        }
    }
    pathxSND_refreshAll(1);
    PATHI_selectedId_5128 = 0;
    PATHI_selectedPlayer_5128 = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_findVoice);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* PATHI players: PATHI_players[4] (0x928 each), PATHI_selectedPlayer points at one (PATHI_selectPlayer). Layout
   from every use in this unit; field names are their offsets. */

/**
 * Returns the path voice an id names: in the first player in use whose id shares a class bit (0xF0000000) and a group
 * bit (0x0F000000) with @p pathId, the voice (+0x58) for the lowest set bit of the low 24 bits.
 *
 * Quirk: once a player matches, an empty slot for that bit returns 0 without trying other players.
 *
 * @param pathId  the path id
 * @return the voice (sPathVoice), or 0
 */
int PATHI_findVoice(unsigned pathId) {
    unsigned i, voiceBit;
    unsigned hi = pathId & 0xF0000000;
    unsigned mid = pathId & 0x0F000000;
    unsigned voiceBits = pathId & 0xFFFFFF;
    for (i = 0; i < 4; i++) {
        unsigned mk = PATHI_players[i].pathId;
        if (PATHI_players[i].pathData != 0 &&
            (mk & hi) && (mk & mid)) {
            for (voiceBit = 0; voiceBit < 0x18; voiceBit++) {
                if ((voiceBits >> voiceBit) & 1)
                    return (int)PATHI_players[i].f58[voiceBit];
            }
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_countVoices);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PATHI_players: an array of 0x928-byte records (the unit's other views read f30/f34 too).
struct E_5330 {
    char pad00[0x30]; unsigned int pathId; int pathData; char pad38[0x20]; int w[24]; char padB8[0x928 - 0xB8];
};
extern struct E_5330 PATHI_players_5330[] __asm__("PATHI_players");

/**
 * Counts the voices in use (+0x58, 24 slots) of the path players in use whose group bit (0x1000000 << player index) is
 * set in @p mask.
 *
 * @param mask  group bits, one per player slot
 * @return the number of voices
 */
int PATHI_countVoices(unsigned int mask) {
    int n = 0;
    int i;
    int j;
    for (i = 0; i < 4; i++) {
        if (mask & (0x1000000 << i)) {
            if (PATHI_players_5330[i].pathData != 0) {
                for (j = 0; j < 24; j++) {
                    if (PATHI_players_5330[i].w[j] != 0) {
                        n++;
                    }
                }
            }
        }
    }
    return n;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathserve", PATH_getPlayingVoiceId);
#ifdef SKIP_ASM
extern int PATH_status_53B8(int, int *) __asm__("PATH_status");

/**
 * Returns the id of a playing path voice for a group and voice slot, trying class 2 before class 1; 0 when neither has
 * a voice with a current node.
 *
 * The id is (0x10000000 << class) | (0x1000000 << @p groupIndex) | (1 << @p channelIndex); PATH_getVoiceMonitor must find a
 * voice and PATH_status must report a node.
 *
 * @param groupIndex  the player group (0..3)
 * @param channelIndex  the voice slot (0..23)
 * @return the id, or 0
 */
int PATH_getPlayingVoiceId(int groupIndex, int channelIndex) {
    int info[12];
    int i;
    int mask;

    for (i = 1; i >= 0; i--) {
        mask = ((0x10000000 << i) | (0x01000000 << groupIndex)) + (1 << channelIndex);
        if (PATH_getVoiceMonitor(mask) >= 0) {
            PATH_status_53B8(mask, info);
            if (info[0] >= 0) return mask;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_selectPlayer);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Selects entry i (0..3) of PATHI_players as current; any other i except -1 clears the current id.
struct E_5450 { char pad[0x30]; int pathId; int pathData; char pad2[0x928 - 0x38]; };
extern struct E_5450 PATHI_players_5450[] __asm__("PATHI_players");
extern unsigned int PATHI_selectedId_5450 __asm__("PATHI_selectedId");
extern struct E_5450 *PATHI_selectedPlayer_5450 __asm__("PATHI_selectedPlayer");
/**
 * Selects path player @p i (PATHI_selectedPlayer and its id in PATHI_selectedId), or with -1 just marks the system busy.
 *
 * A clear PATHI_selectedId becomes -1 first. A player index below 4 that is in use (+0x34) is selected and its id returned;
 * -1 leaves the busy mark; any other value clears PATHI_selectedId. Every path entry point calls it with -1 first and fails
 * with -18 when it returns 0 or the system was already busy.
 *
 * @param i  the player (0..3), or -1
 * @return the selected id, -1 for busy, 0 when the player is not in use
 */
int PATHI_selectPlayer(int i) {
    if (PATHI_selectedId_5450 == 0) PATHI_selectedId_5450 = 0xFFFFFFFF;
    if ((unsigned int)i < 4 && PATHI_players_5450[i].pathData != 0) {
        PATHI_selectedId_5450 = PATHI_players_5450[i].pathId;
        PATHI_selectedPlayer_5450 = &PATHI_players_5450[i];
        return PATHI_selectedId_5450;
    }
    if (i != -1) PATHI_selectedId_5450 = 0;
    return PATHI_selectedId_5450;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathserve", PATHI_serviceNormalPass);
#ifdef SKIP_ASM
extern void PATHI_serviceTick(int);

/**
 * Runs a normal path service tick: PATHI_serviceTick(' ').
 */
void PATHI_serviceNormalPass(void) {
    PATHI_serviceTick(0x20);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathserve", PATHI_serviceBPass);
#ifdef SKIP_ASM
/**
 * Runs a 'B' path service tick: PATHI_serviceTick('B'), which services only the voices flagged for it (+0x2F).
 */
void PATHI_serviceBPass(void) {
    PATHI_serviceTick(66);
}
#endif
