#include "common.h"
#include "ealib/eaxadecf.h"
#include "ealib/shape.h"
#include "ealib/sst.h"
#include "ealib/pathlib.h"
#include "seg/libgcc.h"

#ifdef SKIP_ASM
extern int PATHI_findVoice(unsigned pathId);
#endif
void func_003D16C8(void);
#ifdef SKIP_ASM
extern int PATHI_debugFlags_16D0[4] __asm__("PATHI_debugFlags");
int PATHI_getDebugFlags(void);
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
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_init);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* PATHI players: PATHI_players[4] (0x928 each), PATHI_selectedPlayer points at one (PATHI_selectPlayer). Layout
   from every use in this unit; field names are their offsets. */

extern struct sPath PATHI_players[4];

extern unsigned char PATHI_initializedFlag;

extern unsigned char PATHI_allPaused;

extern unsigned int PATHI_selectedId;

extern int PATHI_debugFlags;                  /* flags */


/**
 * Initialises the path library: clears the 4 players and marks the system ready.
 *
 * Returns -18 while a selection is active (PATHI_selectedId). Each player (PATHI_players, 0x928 bytes) gets its in-use flag
 * (+0x34), +0x924 and its 24 voice pointers (+0x58) cleared; then PATHI_initializedFlag = 1 (initialised), the debug flags
 * PATHI_debugFlags = 0x100, the selection PATHI_selectedPlayer and the global pause PATHI_allPaused are reset.
 *
 * @return 0, or -18
 */
int PATH_init(void) {
    int i, j;
    if (PATHI_selectedId != 0) return -18;
    for (i = 0; i < 4; i++) {
        PATHI_players[i].pathData = 0;
        PATHI_players[i].f924 = 0;
        for (j = 0; j < 24; j++) {
            PATHI_players[i].f58[j] = 0;
        }
    }
    PATHI_initializedFlag = 1;
    PATHI_debugFlags = 0x100;
    PATHI_selectedPlayer = 0;
    PATHI_allPaused = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_create);
#ifdef SKIP_ASM
/* A path file in memory ("PFDx" version 4): this header, then seven tables, each behind the last and 4-aligned. Offsets
   in the tables are in words from the header. Names ours but where the PATHI_ code around shows them. */
struct PathFile_2350 {
    int magic;
    unsigned char version;
    char pad5[7];
    unsigned char projectId;            /* 0x0C */
    unsigned char sampleCount;          /* 0x0D */
    unsigned char padE;
    unsigned char eventCount;           /* 0x0F */
    unsigned char rangeTable;           /* 0x10: the entry of the third table that is the sample table's offset */
    unsigned char pad11;
    unsigned short nodeCount;           /* 0x12 */
    char pad14[0xC];
    short nodeOffsets[1];               /* 0x20 */
};
struct PathPlayer_2350 {
    char pad0[0xC];
    int fC;
    int f10;
    int f14;
    int f18;
    char pad1C[0x30 - 0x1C];
    int pathId;                         /* 0x30: a bit for the player's instance, a bit for the project */
    struct PathFile_2350 *file;         /* 0x34 */
    short *nodeOffsets;                 /* 0x38 */
    short *f3C;
    short *eventOffsets;                /* 0x40 */
    int f44;
    int f48;
    int *f4C;
    int *f50;
    char *f54;
    char pad58[0xDC - 0x58];
    int voices[16];                     /* 0xDC */
    char pad11C[0x928 - 0x11C];
};
extern unsigned char PATHI_initializedFlag_2350 __asm__("PATHI_initializedFlag");
extern int PATHI_selectedId_2350 __asm__("PATHI_selectedId");
extern struct PathPlayer_2350 *PATHI_selectedPlayer_2350 __asm__("PATHI_selectedPlayer");
extern struct PathPlayer_2350 PATHI_players_2350[4] __asm__("PATHI_players");
extern void PATH_init_2350(void) __asm__("PATH_init");
extern int PATHI_selectPlayerById_2350(int) __asm__("PATHI_selectPlayerById");
extern void memset_2350(void *, int, int) __asm__("memset");
/**
 * Opens a path file on a free player and returns its project id (Pathfinder's PATH_create).
 *
 * Starts the path system if need be. Takes the first of the four players without a file; its id has a bit for how many
 * players had the project open already and one for the project. Then it finds the file's tables: each starts behind the
 * last record of the one before (a node record is 0x10 bytes and a word per part, an event 0x10 bytes and 0x10 an
 * entry), rounded up to 4. cMusicSys calls it with the music's map file.
 *
 * @param file  the path file, already in memory
 * @return the project id, -1 without a free player or for another format, -18 while a player is selected
 */
int PATH_create(struct PathFile_2350 *file) {
    int ret;
    int slot;
    int projectId;
    int instances;
    int i;
    int j;
    struct PathPlayer_2350 *player;
    char *base;
    char *rec;
    char *end;
    int offset;

    ret = -1;
    slot = 4;
    if (PATHI_initializedFlag_2350 == 0) {
        PATH_init_2350();
    }
    if (PATHI_selectedId_2350 != 0) {
        return -18;
    }
    projectId = file->projectId;
    instances = 0;
    for (i = 0; i < 4; i++) {
        if (PATHI_players_2350[i].file == 0) {
            if (slot == 4) {
                slot = i;
            }
        } else if (PATHI_players_2350[i].file->projectId == projectId) {
            instances++;
        }
    }
    if (slot < 4 && file->magic == 0x50464478 && file->version == 4) {
        memset_2350(&PATHI_players_2350[slot], 0, sizeof(struct PathPlayer_2350));
        PATHI_players_2350[slot].file = file;
        PATHI_players_2350[slot].pathId = (0x10000000 << instances) | (0x01000000 << projectId);
        PATHI_selectPlayerById_2350(PATHI_players_2350[slot].pathId);
        player = PATHI_selectedPlayer_2350;
        base = (char *)player->file;
        player->nodeOffsets = player->file->nodeOffsets;
        player->f3C = player->nodeOffsets + player->file->nodeCount;

        rec = base + player->nodeOffsets[player->file->nodeCount - 1] * 4;
        rec += ((*(unsigned int *)(rec + 4) >> 12) & 0x1F) * 4;
        end = rec + 0x10 + 3;
        // FAKEMATCH: `offset` holds the table's address first; plain form (the address straight into eventOffsets)
        // 99.88.
        offset = (int)end & ~3;
        player->eventOffsets = (short *)offset;

        player->f44 = ((int)&player->eventOffsets[player->file->eventCount] + 3) & ~3;

        offset = player->eventOffsets[player->file->eventCount - 1];
        end = base + offset * 4;
        end += (*(unsigned short *)(end + 0xE) & 0x3F) * 0x10 + 0x10;
        end = (char *)(((int)end + 3) & ~3);
        player->f48 = (int)end;
        player->f4C = (int *)(base + ((int *)end)[player->file->rangeTable] * 4);
        player->f50 = player->f4C + player->file->sampleCount + 1;
        player->f54 = base + player->f4C[player->file->sampleCount] * 4;
        for (j = 15; j >= 0; j--) {
            player->voices[j] = 0;
        }
        PATHI_selectedPlayer_2350->fC = 50;
        PATHI_selectedPlayer_2350->f10 = 10;
        PATHI_selectedPlayer_2350->f14 = 1000;
        PATHI_selectedPlayer_2350->f18 = 1;
        ret = projectId;
    }
    PATHI_selectedId_2350 = 0;
    PATHI_selectedPlayer_2350 = 0;
    return ret;
}
#endif

INCLUDE_ASM("ealib/path/pathinit", PATH_openVoice);

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_closeVoice);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* PATHI players: PATHI_players[4] (0x928 each), PATHI_selectedPlayer points at one (PATHI_selectPlayer). Layout
   from every use in this unit; field names are their offsets. */




extern int f5450_2A68(int) __asm__("PATHI_selectPlayer");

static inline int isOff_2A68(unsigned int m, int b) { return ((m >> b) & 1) == 0; }
struct sPathVoice *PATH_closeVoice_impl(unsigned int mask) __asm__("PATH_closeVoice");
/**
 * Closes the first path voice a mask names, and shuts the player (and the path system) down when nothing is left.
 *
 * Returns 0 unless the path system is up and idle. Finds the first player in use whose class and group bits overlap
 * @p mask and, in it, the first voice whose bit is set in @p mask; the slot (+0x58) is cleared and pathxSND_closePlayer
 * releases the voice's sound (+0x54). When that player has no voices left (PATHI_countVoices) its in-use flag (+0x34) and
 * +0xB8 are cleared and PATHI_sortPlayers re-sorts the players; when no group has voices any more and a voice was closed,
 * pathxSND_shutdown stops the bank monitor's service and PATHI_initializedFlag is cleared. Likely bug: when nothing matches, the
 * "player empty" step still runs on the stale selection PATHI_selectedPlayer (the loop index is 4, so PATHI_countVoices finds no
 * voices). The music monitor closes 0x11000001 and 0x11000002 on destruction.
 *
 * @param mask  the path id mask
 * @return the closed voice, or 0
 */
struct sPathVoice *PATH_closeVoice_impl(unsigned int mask) {
    struct sPathVoice *pathVoice = 0;
    int i, j;
    unsigned int fl, classBits, groupBits;
    int st;
    if (PATHI_initializedFlag == 0) return 0;
    if (PATHI_selectedId != 0) return 0;
    if (f5450_2A68(-1) == 0) return 0;
    for (i = 0; i < 4; i++) {
        if (PATHI_players[i].pathData != 0) {
            fl = PATHI_players[i].pathId;
            classBits = fl & 0xF0000000;
            if ((classBits & mask) != 0) {
                groupBits = fl & 0x0F000000;
                if ((groupBits & mask) != 0 && f5450_2A68(i & 0xFF) != 0) {
                    for (j = 0; j < 24; j++) {
                        int handle;
                        pathVoice = PATHI_selectedPlayer->f58[j];
                        if (pathVoice == 0 || isOff_2A68(mask, j)) continue;
                        handle = pathVoice->f54;
                        PATHI_selectedPlayer->f58[j] = 0;
                        pathxSND_closePlayer(handle);
                        goto done;
                    }
                }
            }
        }
    }
done:
    if (PATHI_countVoices(0x1000000 << i) == 0) {
        PATHI_selectedPlayer->pathData = 0;
        PATHI_selectedPlayer->fB8 = 0;
        PATHI_sortPlayers();
    }
    st = PATHI_countVoices(0x0F000000);
    if (PATHI_initializedFlag != 0 && st == 0 && pathVoice != 0) {
        pathxSND_shutdown();
        PATHI_initializedFlag = 0;
    }
    PATHI_selectedId = 0;
    PATHI_selectedPlayer = 0;
    return pathVoice;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_getScaledSegmentRatio);
#ifdef SKIP_ASM
extern int PATHI_selectPlayer_2C20(int) __asm__("PATHI_selectPlayer");
extern char *PATHI_selectedPlayer_2C20[] __asm__("PATHI_selectedPlayer");
extern unsigned char PATHI_initializedFlag_2C20[] __asm__("PATHI_initializedFlag");
extern int PATHI_selectedId_2C20[] __asm__("PATHI_selectedId");

static inline int bitclear_2C20(int x) {
    return !(x & 1);
}

/**
 * Returns a rounded scale of a path voice's last stream-segment ratio: (int)(ratio * @p multiplier + 0.5).
 *
 * Returns -18 unless the path system is up and idle. PATHI_selectPlayerById selects the player with exactly @p pathId's top byte
 * (else 0). The voice is the lowest set bit of @p pathId's low 24 bits; past the data's voice count (byte +0xD of the path
 * data +0x34) it returns 0. For each entry pair of the voice's table (player +0x4C) the ratio is ((e[2] - e[0]) << 7) /
 * e[1]. Likely bug: the largest ratio is tracked but the last one is scaled; also both early returns of 0 leave the
 * busy flag PATHI_selectedId set, so later calls get -18.
 *
 * @param pathId  the path id
 * @param multiplier  the multiplier
 * @return the rounded product, 0 when the player or voice is missing, -18 when the system is not ready
 */
int PATH_getScaledSegmentRatio(int pathId, int multiplier) {
    float ratio, max;
    unsigned int i;
    char *pathPlayer;
    int *base;
    int *tab;
    int *segment;
    int rounded;

    ratio = 0.0f;
    max = 0.0f;
    if (PATHI_initializedFlag_2C20[0] == 0 || PATHI_selectedId_2C20[0] != 0 || PATHI_selectPlayer_2C20(-1) == 0) {
        return -18;
    }
    if (PATHI_selectPlayerById(pathId & 0xFF000000) == 0) {
        return 0;
    }
    i = 0;
    while (i < 24 && bitclear_2C20((int64_t)pathId >> i)) {
        i++;
    }
    pathPlayer = PATHI_selectedPlayer_2C20[0];
    base = *(int **)(pathPlayer + 0x34);
    if (*((unsigned char *)base + 0xD) < i) {
        return 0;
    }
    tab = *(int **)(pathPlayer + 0x4C);
    for (segment = base + tab[i]; segment < base + tab[i + 1] - 2; segment += 2) {
        ratio = (float)((unsigned int)(segment[2] - segment[0]) << 7) / (float)(unsigned int)segment[1];
        if (max < ratio) {
            max = ratio;
        }
    }
    rounded = dptoul(dpadd(fptodp(ratio * multiplier), 0.5));
    PATHI_selectedId_2C20[0] = 0;
    PATHI_selectedPlayer_2C20[0] = 0;
    return rounded;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_requestPart);
#ifdef SKIP_ASM
struct E_2DF8 { unsigned int f0; unsigned int f4; unsigned int f8; };
struct R_2DF8 { unsigned short n; unsigned short type; unsigned int f4; unsigned int f8; };
struct T_2DF8 { char pad[0x54]; int f54; char pad2[4]; char f5C[0x104 - 0x5C]; unsigned int f104; unsigned int f108; };
extern struct T_2DF8 *PATHI_findVoice_2DF8(int) __asm__("PATHI_findVoice");
extern int PATHI_selectPlayer_2DF8(int) __asm__("PATHI_selectPlayer");
extern struct R_2DF8 *PATHI_getRequestTable_2DF8(int) __asm__("PATHI_getRequestTable");
extern int pathxSND_addBank_2DF8(int, char *, int, int) __asm__("pathxSND_addBank");
extern int PATHI_selectedPlayer_2DF8[] __asm__("PATHI_selectedPlayer");
extern unsigned char PATHI_initializedFlag_2DF8[] __asm__("PATHI_initializedFlag");
extern int PATHI_selectedId_2DF8[] __asm__("PATHI_selectedId");

/**
 * Requests part @p idx on a path voice, first evicting a buffered part when the voice's limits would be exceeded.
 *
 * Returns -18 unless the path system is up and idle. With the voice (PATHI_findVoice) and its request table
 * (PATHI_getRequestTable: count +0x0, policy +0x2, limits +0x4 and +0x8, then 12-byte entries), a policy other than 2 checks
 * the voice's totals (+0x104, +0x108) plus the part's sizes against the limits: policy 1 releases the entry with the
 * smallest first word (PATH_releaseRequest) unless that is @p idx itself (then it returns 0), policy 0 lets pathxSND_evictOldestBank
 * free the oldest. Then pathxSND_addBank records the request on the voice's sound (+0x54) with +0x5C, @p idx and
 * @p userHandle. Likely bug: the early return for a self-eviction leaves the busy flag PATHI_selectedId set.
 *
 * @param pathId  the path id
 * @param idx  the part to request
 * @param userHandle  the caller's handle, stored with the request
 * @return pathxSND_addBank's result, 0 when nothing was requested, -18 when the system is not ready
 */
int PATH_requestPart(int pathId, int idx, int userHandle) {
    int ret = 0;
    struct T_2DF8 *pathVoice;
    struct R_2DF8 *reqTable;
    struct E_2DF8 *reqEntry;

    if (PATHI_initializedFlag_2DF8[0] != 0) {
        if (PATHI_selectedId_2DF8[0] != 0) {
            return -18;
        }
        if (PATHI_selectPlayer_2DF8(-1) != 0) {
            goto ok;
        }
    }
    return -18;
ok:
    pathVoice = PATHI_findVoice_2DF8(pathId);
    if (pathVoice != 0) {
        reqTable = PATHI_getRequestTable_2DF8(pathId);
        reqEntry = (struct E_2DF8 *)(reqTable + 1);
        reqEntry += idx;
        if (reqTable != 0 && reqTable->type != 2) {
            if (reqTable->f4 < pathVoice->f104 + reqEntry->f4 || reqTable->f8 < pathVoice->f108 + reqEntry->f8) {
                if (reqTable->type == 1) {
                    unsigned int min = 0x7FFFFFFF;
                    int sel = -1;
                    int i;
                    reqEntry = (struct E_2DF8 *)(reqTable + 1);
                    for (i = 0; i < reqTable->n; i++, reqEntry++) {
                        if (reqEntry->f0 <= min) {
                            min = reqEntry->f0;
                            sel = i;
                        }
                    }
                    if (sel == idx) {
                        return 0;
                    }
                    PATH_releaseRequest(pathId, sel);
                } else if (reqTable->type == 0) {
                    pathxSND_evictOldestBank(pathId);
                }
            }
        }
        ret = pathxSND_addBank_2DF8(pathVoice->f54, pathVoice->f5C, idx, userHandle);
    }
    PATHI_selectedId_2DF8[0] = 0;
    PATHI_selectedPlayer_2DF8[0] = 0;
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", func_003D2FA0);
#ifdef SKIP_ASM
/**
 * Calls the empty hook func_003D16C8.
 */
void func_003D2FA0(void) {
    func_003D16C8();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathinit", func_003D2FC0);
#ifdef SKIP_ASM
/**
 * Calls PATHI_getDebugFlags (which reads the debug flags PATHI_debugFlags) and discards the value.
 */
void func_003D2FC0(void) {
    PATHI_getDebugFlags();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathinit", PATH_shutdown);
#ifdef SKIP_ASM
extern unsigned char PATHI_initializedFlag_2FE0 __asm__("PATHI_initializedFlag");
extern int PATHI_selectedId_2FE0 __asm__("PATHI_selectedId");
int PATH_closeVoice_view(int) __asm__("PATH_closeVoice");
/**
 * Shuts the path system down: PATH_closeVoice(-1), then clears the initialised (PATHI_initializedFlag) and busy (PATHI_selectedId) flags.
 * Quirk: PATH_closeVoice closes only the first voice it finds.
 *
 * @return 0
 */
int PATH_shutdown(void) {
    PATH_closeVoice_view(-1);
    PATHI_initializedFlag_2FE0 = 0;
    PATHI_selectedId_2FE0 = 0;
    return 0;
}
#endif

/**
 * Does nothing (an empty hook of the path library).
 */
void func_003D3010(void) {
}

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_setCallbacks);
#ifdef SKIP_ASM
extern int PATHI_nodeCallback_3018[4] __asm__("PATHI_nodeCallback");
extern int PATHI_releaseCallback_3018[4] __asm__("PATHI_releaseCallback");

/**
 * Installs the path library's two callbacks: the node-change callback (PATHI_nodeCallback, called by PATHI_followPath with the
 * selected id and the new node) and the event release callback (PATHI_releaseCallback, called by PATHI_removeEvent for events outside
 * the player's buffer).
 *
 * @param nodeCallback  the node-change callback, or 0
 * @param releaseCallback  the event release callback, or 0
 */
void PATH_setCallbacks(int nodeCallback, int releaseCallback) {
    PATHI_nodeCallback_3018[0] = nodeCallback;
    PATHI_releaseCallback_3018[0] = releaseCallback;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_getVoiceMonitor);
#ifdef SKIP_ASM
/**
 * Returns the sound-monitor index (+0x54) of the path voice PATHI_findVoice finds, or -8.
 *
 * cSongInstance::GetStreamHandle passes 0x11000001, PATH_getPlayingVoiceId its mask.
 *
 * @param pathId  the voice id
 * @return the voice's monitor index, or -8 when no voice matches
 */
int PATH_getVoiceMonitor(unsigned pathId) {
    char *temp_2;

    temp_2 = (char *)PATHI_findVoice(pathId);
    if (temp_2 == 0) {
        return -8;
    }
    return *(int *)(temp_2 + 0x54);
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_getPlayerMemSize);
#ifdef SKIP_ASM
/**
 * Returns the memory a path player needs for @p n voices: pathxSND_getPlayerSize's monitor size + 272 + 16 * n, rounded down to
 * 16 and plus 16 (the music monitor calls PATH_getPlayerMemSize(1, 0) for its "PathfinderOverlay" buffer).
 *
 * @param n  the number of voices
 * @param maxChunks  the packet-player chunk count, for pathxSND_getPlayerSize
 * @return the size in bytes
 */
int PATH_getPlayerMemSize(int n, int maxChunks) {
    int size = pathxSND_getPlayerSize(n, maxChunks) + 272;
    size += n * 0x10;
    return (size / 16) * 16 + 0x10;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_setPreload);
#ifdef SKIP_ASM
extern void *PATHI_findVoice_30A8(int) __asm__("PATHI_findVoice");
extern int PATHI_selectPlayer_30A8(int) __asm__("PATHI_selectPlayer");
extern int PATHI_selectedPlayer_30A8[] __asm__("PATHI_selectedPlayer");
extern unsigned char PATHI_initializedFlag_30A8[] __asm__("PATHI_initializedFlag");
extern int PATHI_selectedId_30A8[] __asm__("PATHI_selectedId");

/**
 * Gives a path voice's sound monitor a memory-resident copy of its data: pathxSND_setPreload(monitor index, @p memBuffer,
 * @p memLimit).
 *
 * The monitor index is the voice's +0x54 (-8 when PATHI_findVoice finds no voice, which pathxSND_setPreload rejects). Stream
 * requests below the limit are then read from the buffer instead of the file. Does nothing unless the path system is up
 * and idle; clears the selection at the end.
 *
 * @param pathId  the path id
 * @param memBuffer  the buffer
 * @param memLimit  the stream offset limit the buffer covers (in the monitor's units)
 */
void PATH_setPreload(int pathId, int memBuffer, int memLimit) {
    int var_4;
    void *temp_2;

    if ((PATHI_initializedFlag_30A8[0] != 0) && (PATHI_selectedId_30A8[0] == 0) && (PATHI_selectPlayer_30A8(-1) != 0)) {
        temp_2 = PATHI_findVoice_30A8(pathId);
        var_4 = -8;
        if (temp_2 != 0) {
            var_4 = (*(int *)((char*)(temp_2) + 0x54));
        }
        pathxSND_setPreload(var_4, memBuffer, memLimit);
        PATHI_selectedId_30A8[0] = 0;
        PATHI_selectedPlayer_30A8[0] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_releaseRequest);
#ifdef SKIP_ASM
extern char *PATHI_findVoice_3140(int) __asm__("PATHI_findVoice");
extern int PATHI_selectPlayer_3140(int) __asm__("PATHI_selectPlayer");
extern int PATHI_selectedPlayer_3140[] __asm__("PATHI_selectedPlayer");
extern unsigned char PATHI_initializedFlag_3140[] __asm__("PATHI_initializedFlag");
extern int PATHI_selectedId_3140[] __asm__("PATHI_selectedId");

/**
 * Releases request @p requestIndex of a path voice's sound monitor (pathxSND_removeBank on the voice's +0x54).
 *
 * Returns -18 unless the path system is up and idle; clears the selection at the end.
 *
 * @param pathId  the path id
 * @param requestIndex  the request index
 * @return pathxSND_removeBank's result, 0 when no voice matches, -18 when the system is not ready
 */
int PATH_releaseRequest(int pathId, int requestIndex) {
    int result;
    char *pathVoice;
    result = 0;
    if (PATHI_initializedFlag_3140[0] != 0) {
        if (PATHI_selectedId_3140[0] != 0) {
            return -18;
        }
        if (PATHI_selectPlayer_3140(-1) != 0) {
            goto ok;
        }
    }
    return -18;
ok:
    pathVoice = PATHI_findVoice_3140(pathId);
    if (pathVoice != 0) {
        result = pathxSND_removeBank(*(int *)(pathVoice + 0x54), requestIndex);
    }
    PATHI_selectedId_3140[0] = 0;
    PATHI_selectedPlayer_3140[0] = 0;
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_setLookAhead);
#ifdef SKIP_ASM
struct S_31E8 {
    char p0[0xC]; int f0c; int f10; char p1[0x1C]; unsigned int pathId; int pathData; char p2[0x928 - 0x38];
};
extern struct S_31E8 PATHI_players_31E8[] __asm__("PATHI_players");
extern unsigned char PATHI_initializedFlag_31E8[] __asm__("PATHI_initializedFlag");
extern int PATHI_selectedId_31E8[] __asm__("PATHI_selectedId");
extern int PATHI_selectedPlayer_31E8[] __asm__("PATHI_selectedPlayer");

/**
 * Sets the two look-ahead times of every path player in use whose group bits overlap @p pathMask: +0xC (used by the normal
 * service pass) and +0x10 (used by the 'B' pass of PATHI_serviceVoices).
 *
 * Does nothing unless the path system is up and idle; clears the selection at the end.
 *
 * @param pathMask  the path id mask (only the group bits 0x0F000000 count)
 * @param lookAhead  the look-ahead for +0xC
 * @param lookAheadB  the look-ahead for +0x10
 */
void PATH_setLookAhead(unsigned int pathMask, int lookAhead, int lookAheadB) {
    int i;
    if (PATHI_initializedFlag_31E8[0] != 0 && PATHI_selectedId_31E8[0] == 0) {
        if (PATHI_selectPlayer(-1)) {
            pathMask &= 0x0F000000;
            for (i = 0; i < 4; i++) {
                if (PATHI_players_31E8[i].pathData != 0 && (PATHI_players_31E8[i].pathId & pathMask) != 0) {
                    PATHI_players_31E8[i].f0c = lookAhead;
                    PATHI_players_31E8[i].f10 = lookAheadB;
                }
            }
            PATHI_selectedId_31E8[0] = 0;
            PATHI_selectedPlayer_31E8[0] = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_getBuildStamp);
#ifdef SKIP_ASM
extern int str_AUTHOR_Bjaques_Thursday_06_18PM_Sep_04_2_32A8[4] __asm__("str_AUTHOR_Bjaques_Thursday_06_18PM_Sep_04_2");

/**
 * Returns the address of str_AUTHOR_Bjaques_Thursday_06_18PM_Sep_04_2 (a 16-byte block of the path library).
 *
 * @return str_AUTHOR_Bjaques_Thursday_06_18PM_Sep_04_2
 */
int *PATH_getBuildStamp(void) {
    return str_AUTHOR_Bjaques_Thursday_06_18PM_Sep_04_2_32A8;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATHI_getVoiceSegment);
#ifdef SKIP_ASM
struct T_32B8 { int a; unsigned int len; };
struct E_32B8 {
    short h0;
    unsigned short h2;
    unsigned int w4;
    unsigned int w8;
    unsigned int wC;
};
struct V_32B8 {
    char pad0[0x20];
    unsigned int lo : 4;
    int ch : 5;
    unsigned int hi : 23;
    char pad24[0x36 - 0x24];
    short h36;
    char pad38[0x40 - 0x38];
    unsigned int x40;
    char pad44[0x54 - 0x44];
    int x54;
};
struct O_32B8 {
    unsigned int lo : 4;
    unsigned int f4 : 4;
    unsigned int n : 8;
    unsigned int rest : 16;
    int w4;
    int w8;
    unsigned int wC;
    int w10;
    int w14;
    int w18;
};
struct G_32B8 {
    char pad0[0x34];
    char *hdr;
    short *a;
    char pad3C[0x50 - 0x3C];
    struct T_32B8 *tab;
};
extern struct G_32B8 *PATHI_selectedPlayer_32B8 __asm__("PATHI_selectedPlayer");

int PATHI_getVoiceSegment_32B8(struct V_32B8 *v, struct O_32B8 *o) __asm__("PATHI_getVoiceSegment");

/**
 * Works out where a path voice is within its current node: returns the segment index and optionally fills the timing.
 *
 * The node record is the selected player's path data (+0x34) at 4 * its offset (+0x38 table) for the voice's node
 * (+0x36); its length entry is player table +0x50 [record +0x0 - 1]. The segment length is that length divided by the
 * node's channel count times multiplier (bits 24-27 and 20-23 of record +0x4) when the multiplier is set; the
 * per-channel length divides by bits 20-23 only. pathxSND_refreshPlayer gives the voice's stream positions (+0x54). For a voice
 * on a channel (+0x20 bits 4-8 > 0) of a node with flag 2 (+0xC) the start is offset by +0x40 per remaining channel and
 * the end is length - start. @p timing gets the multiplier (bits 0-3), record +0x8 bits 4-7, the segment index (bits 8-15),
 * the segment length (+0x4), per-channel length (+0x8), total (+0xC), the distance to the next segment boundary
 * (+0x10), per-channel length minus the end position (+0x14) and the start (+0x18).
 *
 * @param pathVoice  the path voice
 * @param timing  the timing to fill, or 0
 * @return the index of the segment the voice is in
 */
int PATHI_getVoiceSegment_32B8(struct V_32B8 *pathVoice, struct O_32B8 *timing) {
    struct E_32B8 *nodeRec;
    struct T_32B8 lenEntry;
    unsigned int end;
    unsigned int start;
    float len;
    float rate;
    float startPos;
    float endPos;
    float x;
    float p;
    float q;
    float toNextSeg;
    int n;

    nodeRec = (struct E_32B8 *)(PATHI_selectedPlayer_32B8->hdr + PATHI_selectedPlayer_32B8->a[pathVoice->h36] * 4);
    lenEntry = PATHI_selectedPlayer_32B8->tab[nodeRec->h0 - 1];
    len = lenEntry.len;
    if (nodeRec->w4 & 0x0F000000) {
        len /= (unsigned int)(((nodeRec->w4 >> 24) & 0xF) * ((nodeRec->w4 >> 20) & 0xF));
    }
    rate = (float)lenEntry.len / (float)((nodeRec->w4 >> 20) & 0xF);
    pathxSND_refreshPlayer(pathVoice->x54, &end, &start);
    if (pathVoice->ch > 0 && (nodeRec->wC & 2)) {
        startPos = (float)start + (float)pathVoice->x40 * (float)(unsigned int)(((nodeRec->w4 >> 24) & 0xF) * ((nodeRec->w4 >> 20) & 0xF) + (1 - pathVoice->ch));
        endPos = (float)lenEntry.len - startPos;
    } else {
        startPos = start;
        endPos = end;
    }
    x = endPos / len;
    n = (int)x;
    p = x * len;
    q = rate - p;
    toNextSeg = (float)(n + 1) * len - p;
    if (timing != 0) {
        timing->lo = (nodeRec->w4 >> 24) & 0xF;
        timing->f4 = (nodeRec->w8 >> 4) & 0xF;
        timing->w18 = (int)startPos;
        timing->wC = lenEntry.len;
        timing->w4 = (int)len;
        timing->w8 = (int)rate;
        timing->w14 = (int)q;
        timing->w10 = (int)toNextSeg;
        timing->n = n;
    }
    return n;
}
#endif

INCLUDE_ASM("ealib/path/pathinit", PATHI_pickStartBeat);
