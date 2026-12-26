#include "common.h"
#include "ealib/ealib.h"
#include "ealib/pathi.h"
#include "ealib/pathlib.h"
#include "libc.h"
#include "seg/libgcc.h"

// Pathfinder's start and end, its path files, and the calls that open, close and set up a voice. Matched in part in
// peak3project's (github.com/peak3project/ssx3) and candidtheartist's (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_init);
#ifdef SKIP_ASM
int PATH_init(void) {
    int i, j;

    if (PATHI_selectedId != 0) return kPATHERR_NOTREADY;
    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        PATHI_players[i].file = 0;
        PATHI_players[i].parts = 0;
        for (j = 0; j < kPATH_MAXVOICES; j++) {
            PATHI_players[i].voices[j] = 0;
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
// Opens a path file on a free player and returns its project number, or -1. The file's tables are found here: each
// starts behind the last entry of the one before.
int PATH_create(PATHFILE *file) {
    int ret;
    int slot;
    int project;
    int instances;
    int i;
    int j;
    PATHPLAYER *player;
    char *base;
    char *rec;
    char *end;
    int offset;

    ret = -1;
    slot = kPATH_MAXPLAYERS;
    if (PATHI_initializedFlag == 0) {
        PATH_init();
    }
    if (PATHI_selectedId != 0) {
        return kPATHERR_NOTREADY;
    }
    project = file->project;
    instances = 0;
    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        if (PATHI_players[i].file == 0) {
            if (slot == kPATH_MAXPLAYERS) {
                slot = i;
            }
        } else if (PATHI_players[i].file->project == project) {
            instances++;
        }
    }
    if (slot < kPATH_MAXPLAYERS && file->magic == 0x50464478 && file->version == 4) {     // "PFDx"
        memset_call(&PATHI_players[slot], 0, sizeof(PATHPLAYER));
        PATHI_players[slot].file = file;
        PATHI_players[slot].id = (0x10000000 << instances) | (0x01000000 << project);
        PATHI_selectPlayerById(PATHI_players[slot].id);
        player = PATHI_selectedPlayer;
        base = (char *)player->file;
        player->nodeoffsets = player->file->nodeoffsets;
        player->unk_3C = player->nodeoffsets + player->file->nnodes;
        rec = base + player->nodeoffsets[player->file->nnodes - 1] * 4;
        rec += PATHNODE_NBRANCHES((PATHNODE *)rec) * sizeof(PATHBRANCH);
        end = rec + 0x10 + 3;
        // FAKEMATCH: `offset` holds the table's address first; plain form (the address straight into eventoffsets)
        // 99.88.
        offset = (int)end & ~3;
        player->eventoffsets = (short *)offset;
        player->unk_44 = ((int)&player->eventoffsets[player->file->nevents] + 3) & ~3;
        offset = player->eventoffsets[player->file->nevents - 1];
        end = base + offset * 4;
        end += PATHEVENT_SIZE((PATHEVENT *)end);
        end = (char *)(((int)end + 3) & ~3);
        player->remapends = (int *)end;
        player->trackoffsets = (int *)(base + ((int *)end)[player->file->nremaplists] * 4);
        player->samples = (PATHSAMPLE *)(player->trackoffsets + player->file->ntracks + 1);
        player->curves = (unsigned int *)(base + player->trackoffsets[player->file->ntracks] * 4);
        for (j = kPATH_MAXEVENTS - 1; j >= 0; j--) {
            player->events[j] = 0;
        }
        PATHI_selectedPlayer->lookahead = 50;
        PATHI_selectedPlayer->beatlookahead = 10;
        PATHI_selectedPlayer->volumeramp.duration = 1000;
        PATHI_selectedPlayer->volumeramp.curve = 1;
        ret = project;
    }
    PATHI_selectedId = 0;
    PATHI_selectedPlayer = 0;
    return ret;
}
#endif

INCLUDE_ASM("ealib/path/pathinit", PATH_openVoice);

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_closeVoice);
#ifdef SKIP_ASM
static inline int isOff(unsigned int mask, int bit) {
    return ((mask >> bit) & 1) == 0;
}

// Closes the first voice of a mask and returns it, its caller's memory. Its player is free after the last voice, and
// the library shuts down after the last one of all.
PATHVOICE *PATH_closeVoice(int mask) {
    PATHVOICE *pathVoice = 0;
    int i, j;
    unsigned int id, classBits, groupBits;
    int left;

    if (PATHI_initializedFlag == 0) return 0;
    if (PATHI_selectedId != 0) return 0;
    if (PATHI_selectPlayer(-1) == 0) return 0;
    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        if (PATHI_players[i].file != 0) {
            id = PATHI_players[i].id;
            classBits = PATHID_CLASS(id);
            if ((classBits & mask) != 0) {
                groupBits = PATHID_GROUP(id);
                if ((groupBits & mask) != 0 && PATHI_selectPlayer(i & 0xFF) != 0) {
                    for (j = 0; j < kPATH_MAXVOICES; j++) {
                        int player;
                        pathVoice = PATHI_selectedPlayer->voices[j];
                        if (pathVoice == 0 || isOff(mask, j)) continue;
                        player = pathVoice->player;
                        PATHI_selectedPlayer->voices[j] = 0;
                        pathxSND_closePlayer(player);
                        goto done;
                    }
                }
            }
        }
    }
done:
    if (PATHI_countVoices(0x1000000 << i) == 0) {
        PATHI_selectedPlayer->file = 0;
        PATHI_selectedPlayer->unk_B8 = 0;
        PATHI_sortPlayers();
    }
    left = PATHI_countVoices(0x0F000000);
    if (PATHI_initializedFlag != 0 && left == 0 && pathVoice != 0) {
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
static inline int isEven(int x) {
    return !(x & 1);
}

// The rate of a voice's last sample, from its size and length in the file, times multiplier. The highest one is worked
// out too, and not used. EA's slip: with no such player or track it returns with the library marked as busy.
int PATH_getScaledSegmentRatio(int pathId, int multiplier) {
    float ratio, max;
    unsigned int i;
    PATHPLAYER *pathPlayer;
    int *base;
    int *tracks;
    PATHSAMPLE *sample;
    int rounded;

    ratio = 0.0f;
    max = 0.0f;
    if (PATHI_initializedFlag == 0 || PATHI_selectedId != 0 || PATHI_selectPlayer(-1) == 0) {
        return kPATHERR_NOTREADY;
    }
    if (PATHI_selectPlayerById(pathId & 0xFF000000) == 0) {
        return 0;
    }
    i = 0;
    while (i < kPATH_MAXVOICES && isEven((int64_t)pathId >> i)) {
        i++;
    }
    pathPlayer = PATHI_selectedPlayer;
    base = (int *)pathPlayer->file;
    if (pathPlayer->file->ntracks < i) {
        return 0;
    }
    tracks = pathPlayer->trackoffsets;
    for (sample = (PATHSAMPLE *)(base + tracks[i]); (int *)sample < base + tracks[i + 1] - 2; sample++) {
        ratio = (float)((unsigned int)(sample[1].offset - sample[0].offset) << 7) / (float)sample[0].length;
        if (max < ratio) {
            max = ratio;
        }
    }
    rounded = dptoul(dpadd(fptodp(ratio * multiplier), 0.5));
    PATHI_selectedId = 0;
    PATHI_selectedPlayer = 0;
    return rounded;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_requestPart);
#ifdef SKIP_ASM
// Gives a voice the bank of one of its parts. When that would take more memory than its table allows, another part
// makes room. EA's slip: when the part of least priority is this one, it returns with the library marked as busy.
int PATH_requestPart(int pathId, int idx, int userHandle) {
    int ret = 0;
    PATHVOICE *pathVoice;
    PATHPARTTABLE *table;
    PATHPART *part;

    if (PATHI_initializedFlag != 0) {
        if (PATHI_selectedId != 0) {
            return kPATHERR_NOTREADY;
        }
        if (PATHI_selectPlayer(-1) != 0) {
            goto ok;
        }
    }
    return kPATHERR_NOTREADY;
ok:
    pathVoice = PATHI_findVoice(pathId);
    if (pathVoice != 0) {
        table = PATHI_getRequestTable(pathId);
        part = table->parts;
        part += idx;
        if (table != 0 && table->policy != 2) {
            if (table->maxbankbytes < pathVoice->bankbytes + part->bankbytes
                || table->maxspubytes < pathVoice->spubytes + part->spubytes) {
                if (table->policy == 1) {
                    unsigned int min = 0x7FFFFFFF;
                    int least = -1;
                    int i;
                    part = table->parts;
                    for (i = 0; i < table->nparts; i++, part++) {
                        if (part->priority <= min) {
                            min = part->priority;
                            least = i;
                        }
                    }
                    if (least == idx) {
                        return 0;
                    }
                    PATH_releaseRequest(pathId, least);
                } else if (table->policy == 0) {
                    pathxSND_evictOldestBank(pathId);
                }
            }
        }
        ret = pathxSND_addBank(pathVoice->player, pathVoice->filename, idx, userHandle);
    }
    PATHI_selectedId = 0;
    PATHI_selectedPlayer = 0;
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", func_003D2FA0);
#ifdef SKIP_ASM
void func_003D2FA0(void) {
    func_003D16C8();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathinit", func_003D2FC0);
#ifdef SKIP_ASM
void func_003D2FC0(void) {
    PATHI_getDebugFlags();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathinit", PATH_shutdown);
#ifdef SKIP_ASM
// EA's slip: only the first voice is closed.
int PATH_shutdown(void) {
    PATH_closeVoice(-1);
    PATHI_initializedFlag = 0;
    PATHI_selectedId = 0;
    return 0;
}
#endif

void func_003D3010(void) {
}

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_setCallbacks);
#ifdef SKIP_ASM
// nodeCallback: called at the head of each section; releaseCallback: for events that are not in a player's buffer.
void PATH_setCallbacks(void (*nodeCallback)(int, int), void (*releaseCallback)(PATHEVENT *, int)) {
    PATHI_nodeCallback = nodeCallback;
    PATHI_releaseCallback = releaseCallback;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_getVoiceMonitor);
#ifdef SKIP_ASM
// The pathxSND player of a voice.
int PATH_getVoiceMonitor(unsigned int pathId) {
    PATHVOICE *pathVoice = PATHI_findVoice(pathId);

    if (pathVoice == 0) {
        return kPATHERR_NOVOICE;
    }
    return pathVoice->player;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_getPlayerMemSize);
#ifdef SKIP_ASM
// The memory a voice needs, for n requests.
int PATH_getPlayerMemSize(int n, int maxChunks) {
    int size = pathxSND_getPlayerSize(n, maxChunks) + sizeof(PATHVOICE);
    size += n * sizeof(PATHREQUEST);
    return (size / 16) * 16 + 0x10;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_setPreload);
#ifdef SKIP_ASM
// Gives a voice's player the first part of its stream in memory (pathxSND_setPreload).
void PATH_setPreload(int pathId, int memBuffer, int memLimit) {
    int player;
    PATHVOICE *pathVoice;

    if (PATHI_initializedFlag != 0 && PATHI_selectedId == 0 && PATHI_selectPlayer(-1) != 0) {
        pathVoice = PATHI_findVoice(pathId);
        player = kPATHERR_NOVOICE;
        if (pathVoice != 0) {
            player = pathVoice->player;
        }
        pathxSND_setPreload(player, memBuffer, memLimit);
        PATHI_selectedId = 0;
        PATHI_selectedPlayer = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_releaseRequest);
#ifdef SKIP_ASM
int PATH_releaseRequest(int pathId, int requestIndex) {
    int result;
    PATHVOICE *pathVoice;

    result = 0;
    if (PATHI_initializedFlag != 0) {
        if (PATHI_selectedId != 0) {
            return kPATHERR_NOTREADY;
        }
        if (PATHI_selectPlayer(-1) != 0) {
            goto ok;
        }
    }
    return kPATHERR_NOTREADY;
ok:
    pathVoice = PATHI_findVoice(pathId);
    if (pathVoice != 0) {
        result = pathxSND_removeBank(pathVoice->player, requestIndex);
    }
    PATHI_selectedId = 0;
    PATHI_selectedPlayer = 0;
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_setLookAhead);
#ifdef SKIP_ASM
// Milliseconds, for a group's players.
void PATH_setLookAhead(unsigned int pathMask, int lookahead, int beatlookahead) {
    int i;

    if (PATHI_initializedFlag != 0 && PATHI_selectedId == 0) {
        if (PATHI_selectPlayer(-1)) {
            pathMask &= 0x0F000000;
            for (i = 0; i < kPATH_MAXPLAYERS; i++) {
                if (PATHI_players[i].file != 0 && (PATHI_players[i].id & pathMask) != 0) {
                    PATHI_players[i].lookahead = lookahead;
                    PATHI_players[i].beatlookahead = beatlookahead;
                }
            }
            PATHI_selectedId = 0;
            PATHI_selectedPlayer = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATH_getBuildStamp);
#ifdef SKIP_ASM
// The library's build stamp.
char *PATH_getBuildStamp(void) {
    return str_AUTHOR_Bjaques_Thursday_06_18PM_Sep_04_2;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathinit", PATHI_getVoiceSegment);
#ifdef SKIP_ASM
// Works out where a voice is in its node, for timing if that is not 0, and returns the beat.
int PATHI_getVoiceSegment(PATHVOICE *pathVoice, PATHSEGMENT *timing) {
    PATHNODE *node;
    PATHSAMPLE sample;
    unsigned int elapsed;
    unsigned int left;
    float beatlength;
    float barlength;
    float leftOfNode;
    float position;
    float beats;
    float passed;
    float leftOfBar;
    float leftOfBeat;
    int beat;

    node = PATHI_NODE(PATHI_selectedPlayer, pathVoice->node);
    sample = PATHI_selectedPlayer->samples[node->sample - 1];
    beatlength = sample.length;
    if (node->form & kPATHNODE_BEATBITS) {
        beatlength /= PATHNODE_BEATS(node);
    }
    barlength = (float)sample.length / (float)PATHNODE_BARS(node);
    pathxSND_refreshPlayer(pathVoice->player, &elapsed, &left);
    if (pathVoice->beat > 0 && (node->flags & kPATHNODE_BYBEAT)) {
        // each beat is a request of its own
        leftOfNode = (float)left + (float)pathVoice->beatlength * (float)(PATHNODE_BEATS(node) + (1 - pathVoice->beat));
        position = (float)sample.length - leftOfNode;
    } else {
        leftOfNode = left;
        position = elapsed;
    }
    beats = position / beatlength;
    beat = (int)beats;
    passed = beats * beatlength;
    leftOfBar = barlength - passed;
    leftOfBeat = (float)(beat + 1) * beatlength - passed;
    if (timing != 0) {
        timing->barbeats = PATHNODE_BARBEATS(node);
        timing->unk_00 = (node->link >> 4) & 0xF;
        timing->tonode = (int)leftOfNode;
        timing->nodelength = sample.length;
        timing->beatlength = (int)beatlength;
        timing->barlength = (int)barlength;
        timing->tobar = (int)leftOfBar;
        timing->tobeat = (int)leftOfBeat;
        timing->beat = beat;
    }
    return beat;
}
#endif

INCLUDE_ASM("ealib/path/pathinit", PATHI_pickStartBeat);
