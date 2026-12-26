#include "common.h"
#include "ealib/ealib.h"
#include "ealib/pathi.h"
#include "ealib/pathlib.h"
#include "libc.h"

// Pathfinder's calls on voices (pause, stop, status) and the interpreter of its events. Matched in part in
// peak3project's (github.com/peak3project/ssx3) and candidtheartist's (github.com/candidtheartist/ssx3) forks.

INCLUDE_ASM("ealib/path/pathplay", PATHI_executeEvent);

//100%
INCLUDE_ASM("ealib/path/pathplay", PATHI_appendItem);
#ifdef SKIP_ASM
void PATHI_appendItem(PATHEVENT *event, PATHITEM *item) {
    PATHITEM *items = event->items;
    unsigned i = event->c.f.nitems;
    event->c.f.nitems = i + 1;
    items[i] = *item;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATHI_skipToBlockEnd);
#ifdef SKIP_ASM
// Skips the items behind this one once n blocks have ended that were open at it.
void PATHI_skipToBlockEnd(PATHITEM *item, int n, PATHITEM *last) {
    int depth = 0;

    item++;
    while (item <= last && n >= 0) {
        if (PATHITEM_TYPE(item) == kPATHITEM_IF) {
            unsigned blockBits = item->what.flags & kPATHITEM_BLOCKBITS;
            if (blockBits == kPATHITEM_BLOCKOPEN) {
                depth++;
            } else if (blockBits == kPATHITEM_BLOCKCLOSE) {
                if (depth-- < 1) {
                    n--;
                }
            } else if (blockBits == kPATHITEM_BLOCKELSE) {
                if (depth-- < 1) {
                    n--;
                }
            }
        }
        if (n < 1) {
            item->what.flags |= kPATHITEM_SKIP;
        }
        item++;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATHI_skipToNextBlock);
#ifdef SKIP_ASM
// Skips the items behind this one up to the next IF.
void PATHI_skipToNextBlock(PATHITEM *item, PATHITEM *last) {
    item++;
    while (last >= item && PATHITEM_TYPE(item) != kPATHITEM_IF) {
        item->what.flags |= kPATHITEM_SKIP;
        item++;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATHI_skipNextItem);
#ifdef SKIP_ASM
void PATHI_skipNextItem(PATHITEM *item, PATHITEM *last) {
    item++;
    if (last >= item) {
        item->what.flags |= kPATHITEM_SKIP;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATH_getVoiceState);
#ifdef SKIP_ASM
// (ePathVoiceState) Nothing calls it.
int PATH_getVoiceState(unsigned int pathId) {
    return PATHI_computeVoiceState(PATHI_findVoice(pathId));
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATHI_computeVoiceState);
#ifdef SKIP_ASM
int PATHI_computeVoiceState(PATHVOICE *pathVoice) {
    PATHSEGMENT timing;
    unsigned int holduntil;
    int state;

    if (pathVoice == 0) {
        return kPATHVOICE_NONE;
    }
    holduntil = pathVoice->holduntil;
    pathVoice->state = kPATHVOICE_IDLE;
    if (holduntil != 0) {
        if (PATHI_tick >= holduntil) {
            pathVoice->state = kPATHVOICE_DUE;
        } else {
            pathVoice->state = kPATHVOICE_HELD;
        }
        goto done;
    }
    if (pathVoice->node >= 0) {
        pathVoice->state = kPATHVOICE_PLAYING;
        if (PATHI_getVoiceSegment(pathVoice, &timing) >= 0
            && pathVoice->queueahead + PATHI_selectedPlayer->lookahead >= (unsigned int)timing.tonode) {
            pathVoice->state = kPATHVOICE_ENDING;
        }
    }
done:
    state = pathVoice->state;
    return state;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATH_setVolume);
#ifdef SKIP_ASM
static inline unsigned int has(unsigned int a, unsigned int b) {
    return a & b;
}

// Sets which branches the voices take: the game passes the music's volume, how intense it is to be, 0..127.
int PATH_setVolume(unsigned int mask, unsigned int val) {
    int i, j;

    if (PATHI_initializedFlag == 0 || PATHI_selectedId != 0 || PATHI_selectPlayer(-1) == 0) {
        return kPATHERR_NOTREADY;
    }
    if (val < 0x80) {
        for (i = 0; i < kPATH_MAXPLAYERS; i++) {
            unsigned int id;
            if (PATHI_players[i].file == 0) continue;
            id = PATHI_players[i].id;
            if (has(PATHID_CLASS(id), mask) == 0) continue;
            if (has(PATHID_GROUP(id), mask) == 0) continue;
            if (PATHI_selectPlayer(i & 0xFF) == 0) continue;
            for (j = 0; j < kPATH_MAXVOICES; j++) {
                PATHVOICE *pathVoice = PATHI_selectedPlayer->voices[j];
                if (pathVoice != 0) {
                    unsigned char lastselector = pathVoice->selector;
                    pathVoice->selector = val;
                    pathVoice->lastselector = lastselector;
                }
            }
        }
    }
    PATHI_selectedId = 0;
    PATHI_selectedPlayer = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATH_postPauseEvent);
#ifdef SKIP_ASM
// Makes the voices of a mask branch to a node, by an event.
int PATH_postPauseEvent(unsigned int mask, int node) {
    PATHITEM item;
    PATHITEM event;                     // the head of a PATHEVENT
    unsigned int i;

    if (PATHI_initializedFlag == 0 || PATHI_selectedId != 0 || PATHI_selectPlayer(-1) == 0) {
        return kPATHERR_NOTREADY;
    }
    memset_call(&event, 0, sizeof(event));
    memset_call(&item, 0, sizeof(item));
    item.what.b.type = kPATHITEM_BRANCHTO;
    item.id = mask;
    item.what.b.section = -1;
    item.data.branch.section = -1;
    item.data.branch.node = node;
    PATHI_appendItem((PATHEVENT *)&event, &item);
    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        unsigned int id;
        if (PATHI_players[i].file == 0) continue;
        id = PATHI_players[i].id;
        if (has(PATHID_CLASS(id), mask) == 0) continue;
        if (has(PATHID_GROUP(id), mask) == 0) continue;
        if (PATHI_selectPlayer(i & 0xFF) == 0) continue;
        PATHI_queueEvent(mask, PATHI_copyevent((PATHEVENT *)&event));
    }
    PATHI_selectedId = 0;
    PATHI_selectedPlayer = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATH_setPaused);
#ifdef SKIP_ASM
// Pauses or resumes the voices of a mask; -1 is all of them, and the service with them.
void PATH_setPaused(unsigned int mask, unsigned char val) {
    int i, j;

    if (PATHI_initializedFlag == 0) return;
    if (PATHI_selectedId != 0) return;
    if (PATHI_selectPlayer(-1) == 0) return;
    if (mask == 0xFFFFFFFF) PATHI_allPaused = val;
    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        unsigned int id;
        if (PATHI_players[i].file == 0) continue;
        id = PATHI_players[i].id;
        if (has(PATHID_CLASS(id), mask) == 0) continue;
        if (has(PATHID_GROUP(id), mask) == 0) continue;
        if (PATHI_selectPlayer(i & 0xFF) == 0) continue;
        for (j = 0; j < kPATH_MAXVOICES; j++) {
            PATHVOICE *pathVoice = PATHI_selectedPlayer->voices[j];
            if (pathVoice != 0 && (((mask >> j) ^ 1) & 1) == 0) {
                pathxSND_setPaused(pathVoice->player, val);
                pathVoice->paused = val;
            }
        }
    }
    PATHI_selectedId = 0;
    PATHI_selectedPlayer = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATH_status);
#ifdef SKIP_ASM
// Tells which node the voice an id names is playing, and how much is left of it, its bar and its beat. Returns the
// playing request's handle, or an error.
int PATH_status(unsigned int id, PATHSTATUS *status) {
    int ret;
    PATHVOICE *pathVoice;
    PATHPLAYER *pathPlayer;
    PATHNODE *node;
    unsigned int i;
    unsigned int beatlength;
    unsigned int barlength;
    int elapsed;
    int left;

    ret = kPATHERR_NOVOICE;
    if (PATHI_initializedFlag == 0 || PATHI_selectedId != 0 || PATHI_selectPlayer(-1) == 0) {
        return kPATHERR_NOTREADY;
    }
    status->node = -1;
    status->length = -1;
    status->beat = -1;
    status->nodelength = 0;
    status->barlength = 0;
    status->beatlength = 0;
    status->left = 0;
    status->leftofbeat = 0;
    status->leftofbar = 0;
    status->curnode = -1;
    status->unk_28 = -1;
    pathVoice = PATHI_findVoice(id);
    if (pathVoice == 0) {
        goto done;
    }
    if (PATHI_selectPlayerById(id & 0xFF000000) != 0) {
        ret = pathxSND_getStatus(pathVoice->player, &elapsed, &left, 0);
        if (ret >= 0) {
            status->left = left;
            status->nodelength = elapsed + left;
            status->curnode = pathVoice->node;
            for (i = 0; i < pathVoice->nrequests; i++) {
                if (pathVoice->requests[i].handle == ret) {
                    pathPlayer = PATHI_selectedPlayer;
                    status->node = pathVoice->requests[i].node;
                    beatlength = status->nodelength;
                    status->beat = pathVoice->requests[i].beat;
                    node = PATHI_NODE(pathPlayer, status->node);
                    barlength = beatlength;
                    if (node->form & kPATHNODE_BARBITS) {
                        status->barlength = beatlength / PATHNODE_BARS(node);
                        barlength = beatlength / PATHNODE_BARS(node);
                        if (node->form & kPATHNODE_BEATBITS) {
                            status->beatlength = beatlength / PATHNODE_BEATS(node);
                            beatlength = beatlength / PATHNODE_BEATS(node);
                        }
                    }
                    if (barlength != 0) {
                        status->leftofbar = status->left % barlength;
                    } else {
                        status->leftofbar = 0;
                    }
                    if (beatlength != 0) {
                        status->leftofbeat = status->left % beatlength;
                    } else {
                        status->leftofbeat = 0;
                    }
                    goto done;
                }
            }
            if (PATHI_debugFlags & 0x100) {
                PATHI_debugPrintf(D_00495B10, pathVoice->name, ret);
            }
        }
    }
done:
    PATHI_selectedId = 0;
    PATHI_selectedPlayer = 0;
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATH_stopVoices);
#ifdef SKIP_ASM
// Stops all voices of a mask's players, whatever its voice bits.
void PATH_stopVoices(unsigned int mask) {
    int i, j;

    if (PATHI_initializedFlag == 0) return;
    if (PATHI_selectedId != 0) return;
    if (PATHI_selectPlayer(-1) == 0) return;
    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        unsigned int id;
        if (PATHI_players[i].file == 0) continue;
        id = PATHI_players[i].id;
        if (has(PATHID_CLASS(id), mask) == 0) continue;
        if (has(PATHID_GROUP(id), mask) == 0) continue;
        if (PATHI_selectPlayer(i) == 0) continue;
        for (j = 0; j < kPATH_MAXVOICES; j++) {
            PATHVOICE *pathVoice = PATHI_selectedPlayer->voices[j];
            if (pathVoice != 0) {
                pathxSND_stop(pathVoice->player);
                pathVoice->node = -1;
            }
        }
    }
    PATHI_selectedPlayer = 0;
    PATHI_selectedId = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATH_setVoicePosition);
#ifdef SKIP_ASM
// Sets how far ahead a voice queues its next node, in milliseconds.
int PATH_setVoicePosition(int mask, int value) {
    PATHVOICE *pathVoice = PATHI_findVoice(mask);

    if (pathVoice == 0) {
        return kPATHERR_NOVOICE;
    }
    pathVoice->queueahead = value & 0xFFFF;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATHI_fatalError);
#ifdef SKIP_ASM
void PATHI_fatalError(int format, ...) {
    PATHI_selectedId = 0xFFFFFFFF;
    exit(0);
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", PATHI_debugPrintf);
#ifdef SKIP_ASM
// Compiled out in the retail build, as the next one.
void PATHI_debugPrintf(const char *fmt, ...) {
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", func_003D1690);
#ifdef SKIP_ASM
void func_003D1690(int format, ...) {
}
#endif

void func_003D16C8(void) {
}

//100%
INCLUDE_ASM("ealib/path/pathplay", PATHI_getDebugFlags);
#ifdef SKIP_ASM
int PATHI_getDebugFlags(void) {
    return PATHI_debugFlags;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathplay", func_003D16E0);
#ifdef SKIP_ASM
int func_003D16E0(int value) {
    return value;
}
#endif
