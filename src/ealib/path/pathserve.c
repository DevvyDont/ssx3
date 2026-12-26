#include "common.h"
#include "ealib/ealib.h"
#include "ealib/pathi.h"
#include "ealib/pathlib.h"
#include "libc.h"
#include "seg/libgcc.h"

// Pathfinder's service: every tick, the voices that have little left queue their next node, found by walking the graph.
// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_pickBranch);
#ifdef SKIP_ASM
// The node a branch leads to for a selector. A repeating node lowers its voice's count and uses that instead, while
// there is one.
// When no branch has the selector in its range, the nearest one is taken.
int PATHI_pickBranch(int node, int selector) {
    PATHPLAYER *pathPlayer = PATHI_selectedPlayer;
    int nextNode = -1;
    PATHNODE *nodeRec = PATHI_NODE(pathPlayer, node);
    unsigned int w0 = PATHNODE_WORD(nodeRec);
    PATHVOICE *pathVoice = pathPlayer->voices[(w0 >> 16) & 0x1F];
    PATHBRANCH *branch = nodeRec->branches;
    unsigned int i;

    if (pathVoice->repeatnode == node) {
        selector = pathVoice->repeats & 0x7F;
        if ((int)w0 >> 28 > 0) {
            if (--pathVoice->repeats == -1) {
                pathVoice->repeatnode = -1;
            }
        }
    }
    for (i = 0; i < PATHNODE_NBRANCHES(nodeRec); i++) {
        if (selector >= branch[i].low && branch[i].high >= selector) {
            nextNode = branch[i].node;
            break;
        }
    }
    if (nextNode < 0) {
        int n = PATHNODE_NBRANCHES(nodeRec);
        if (n <= 0) {
            nextNode = -1;
        } else {
            PATHBRANCH *best = branch;
            int bestDist = 0x7F;
            int k;
            for (k = 0; k < n; k++) {
                int lowDist = branch[k].low - selector;
                int highDist = branch[k].high - selector;
                int dist;
                if (lowDist < 0) lowDist = -lowDist;
                if (highDist < 0) highDist = -highDist;
                dist = lowDist < highDist ? lowDist : highDist;
                if (dist < bestDist) {
                    bestDist = dist;
                    best = &branch[k];
                }
            }
            nextNode = (unsigned short)best->node;
        }
    }
    return nextNode;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathserve", PATHI_followPath);
#ifdef SKIP_ASM
// A random selector, from the time.
#define RANDOMSELECTOR() ((PATHI_tick / 23) & 0x7F)

// Walks from a node through those that play nothing to the next one that does. The head of a section becomes the
// voice's, and may fade the first voice of all in or out; the others count repeats, pick at random or post an event.
// id: the node it comes from, whose remap list holds for every step.
int PATHI_followPath(int id, int start, int selector) {
    // A PATHITEM and the head of a PATHEVENT; the match needs their bits in a long.
    struct {
        int id;
        int time;
        signed char section;
        unsigned char type;
        short unk;
        unsigned char level;
        ulong curve : 7;
        ulong up : 1;
        unsigned short duration;
    } fade;
    struct {
        int start;
        int timeout;
        int lastrun;
        ulong number : 12;
        ulong flags : 4;
        ulong nitems : 6;
        ulong unk : 10;
    } event;
    PATHNODE *nodeRec;
    PATHVOICE *pathVoice;
    unsigned int t;
    unsigned int w;
    short node;
    short type;
    int save;

    save = selector;
    node = PATHI_remapNode(id, start);
    nodeRec = PATHI_NODE(PATHI_selectedPlayer, node);
    pathVoice = PATHI_selectedPlayer->voices[PATHNODE_VOICE(nodeRec)];
    while (nodeRec->sample <= 0) {
        type = nodeRec->sample;
        if (type == kPATHNODE_HEAD) {
            pathVoice->head = nodeRec;
            if (nodeRec->link & kPATHNODE_FADEBITS) {
                memset_call(&event, 0, sizeof(event));
                memset_call(&fade, 0, sizeof(fade));
                t = PATHI_selectedPlayer->curves[PATHNODE_FADE(nodeRec) - 1];
                if (t & 0x80) {
                    fade.level = 100;
                } else {
                    fade.level = 0;
                }
                fade.up = (t >> 7) & 1;
                fade.type = kPATHITEM_FADE;
                fade.duration = 9632;
                fade.curve = PATHNODE_FADE(nodeRec) - 1;
                fade.section = -1;
                event.timeout = fade.duration;
                fade.time = PATHI_tick + fade.duration;
                fade.id = 0x1F000001;
                event.flags = 0;
                PATHI_appendItem((PATHEVENT *)&event, (PATHITEM *)&fade);
                PATHI_queueEvent(PATHI_players[0].id, PATHI_copyevent((PATHEVENT *)&event));
            }
            if ((nodeRec->form & kPATHNODE_RANDOMBITS) == 0x20000) {
                selector = RANDOMSELECTOR();
            }
            if (PATHI_nodeCallback != 0) {
                PATHI_nodeCallback(PATHI_selectedId, node);
            }
        } else if (type == kPATHNODE_REPEAT) {
            w = PATHNODE_WORD(nodeRec);
            if (w & 0xF0000000) {
                if (node != pathVoice->repeatnode) {
                    pathVoice->repeatnode = node;
                    pathVoice->repeats = w >> 28;
                }
            }
        } else if (type == kPATHNODE_RANDOM) {
            selector = RANDOMSELECTOR();
        } else if (type == kPATHNODE_EVENT) {
            PATHI_queueEvent(PATHI_selectedPlayer->id, PATHI_EVENT(PATHI_selectedPlayer, PATHNODE_EVENT(nodeRec)));
        }
        t = PATHI_pickBranch(node, selector);
        selector = save;
        node = PATHI_remapNode(id, t);
        nodeRec = PATHI_NODE(PATHI_selectedPlayer, node);
    }
    return (short)PATHI_remapNode(id, node);
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_remapNode);
#ifdef SKIP_ASM
// What a node becomes under the remap list of node id: each entry replaces one node (upper half) with another, in turn.
int PATHI_remapNode(int id, int value) {
    PATHPLAYER *pathPlayer;
    int *words;
    int k, start, n, w, i;
    int *remapList;
    int mapped = value;

    if (id < 0)
        return mapped;
    pathPlayer = PATHI_selectedPlayer;
    words = (int *)pathPlayer->file;
    k = PATHNODE_REMAPLIST((PATHNODE *)&words[pathPlayer->nodeoffsets[id]]);
    if (k == 0)
        return mapped;
    start = pathPlayer->remapends[k - 1];
    n = pathPlayer->remapends[k] - start;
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
// Moves a voice on to its next node and queues it. When that node belongs to another voice, an event starts it there;
// when it can't be queued, all is as before.
void PATHI_advanceVoice(int idx) {
    PATHVOICE save;
    PATHVOICE *pathVoice;
    PATHVOICE *other;
    PATHNODE *nodeRec;
    int nevents;
    int beat;
    int next;
    int n;
    int k;
    int queueResult;

    next = -1;
    nevents = PATHI_selectedPlayer->nevents;
    pathVoice = PATHI_selectedPlayer->voices[idx];
    save = *pathVoice;
    beat = -1;
    k = pathVoice->node;
    nodeRec = PATHI_NODE(PATHI_selectedPlayer, k);
    n = pathVoice->beat;
    if (pathVoice->bybeat) {
        beat = 1;
    }
    if (n > 0 && (nodeRec->flags & kPATHNODE_BYBEAT) && (int)PATHNODE_BEATS(nodeRec) >= n) {
        next = k;
        beat = n;
    } else if (pathVoice->node >= 0) {
        next = PATHI_pickBranch(pathVoice->node, pathVoice->selector);
    }
    if (next >= 0) {
        next = PATHI_followPath(pathVoice->node, next, pathVoice->selector);
    }
    nodeRec = PATHI_NODE(PATHI_selectedPlayer, next);
    other = PATHI_selectedPlayer->voices[PATHNODE_VOICE(nodeRec)];
    if (other != 0 && other != pathVoice) {
        pathVoice->node = -1;
        pathVoice->beat = beat;
        PATHI_postNodeStart(next);
        return;
    }
    pathVoice->node = next;
    pathVoice->beat = beat;
    queueResult = PATHI_queueNode(pathVoice);
    if (queueResult >= 0 || queueResult == kPATHERR_NOTYET) {
        return;
    }
    PATHI_selectedPlayer->nevents = nevents;
    *pathVoice = save;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_postNodeStart);
#ifdef SKIP_ASM
// Posts the event that starts a node on its own voice, just before the leading voice's node ends. The voice's id is
// always of the first class and group.
PATHEVENT *PATHI_postNodeStart(int node) {
    PATHITEM item;
    PATHITEM event;                     // the header of a PATHEVENT
    PATHSEGMENT timing;
    PATHPLAYER *pathPlayer = PATHI_selectedPlayer;
    PATHNODE *nodeRec = PATHI_NODE(pathPlayer, node);
    PATHEVENT *eventCopy = 0;
    int k, voiceId;

    if (nodeRec != 0) {
        k = PATHNODE_VOICE(nodeRec);
        if (pathPlayer->voices[k] != 0) {
            voiceId = (int)((1L << k) | 0x11000000);
            memset_call(&event, 0, sizeof(event));
            memset_call(&item, 0, sizeof(item));
            if (PATHI_selectedPlayer->leader >= 0) {
                PATHI_getVoiceSegment(PATHI_selectedPlayer->voices[PATHI_selectedPlayer->leader], &timing);
                item.what.b.type = kPATHITEM_WAIT;
                item.id = voiceId;
                item.data.value = timing.tonode - 10;
                PATHI_appendItem((PATHEVENT *)&event, &item);
            }
            item.what.b.type = kPATHITEM_BRANCHTO;
            item.id = voiceId;
            item.what.b.section = (PATHNODE_WORD(nodeRec) >> 21) & 0x3F;
            item.data.branch.node = node;
            item.data.branch.section = -1;
            PATHI_appendItem((PATHEVENT *)&event, &item);
            eventCopy = PATHI_copyevent((PATHEVENT *)&event);
            PATHI_queueEvent(voiceId, eventCopy);
        }
    }
    return eventCopy;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathserve", PATHI_queueNode);
#ifdef SKIP_ASM
static __inline__ void getSegment(PATHVOICE *pathVoice, PATHSEGMENT *timing) {
    if (PATHI_getVoiceSegment(pathVoice, timing) < 0) {
        timing->beatlength = 0;
        timing->tobeat = -1;
    }
}

static __inline__ int sampleOffset(PATHSAMPLE *samples, int i) {
    return *(int *)((char *)samples + i * sizeof(PATHSAMPLE));
}

// PATHI_getNodeLength, inline.
static __inline__ int nodeOffset(int i) {
    int offset = 0;
    PATHNODE *node;

    if (i < 0 || i >= PATHI_selectedPlayer->file->nnodes) {
        return 0;
    }
    node = PATHI_NODE(PATHI_selectedPlayer, i);
    if (node->sample > 0) {
        offset = sampleOffset(PATHI_selectedPlayer->samples, node->sample - 1);
    }
    return offset;
}

// Queues a voice's node on its player, and notes it as a request. A voice that plays by the beat comes in on a beat, a
// bar or the end of the leading voice's node, as the section's head says: it returns kPATHERR_NOTYET until that is
// near. A voice that has run dry is held until its next one is due.
// FAKEMATCH: the dead store `length = x` after `x += length`; plain form 97.64%. It keeps gcc from making a
// conditional move of the branch and changes nothing.
int PATHI_queueNode(PATHVOICE *pathVoice) {
    PATHSEGMENT leadTiming;
    PATHSEGMENT timing;
    unsigned int sync;
    int restart;
    unsigned int i;
    int volume;
    int beat;
    int queued;
    int startBeat;
    int total;
    int length;
    int offset;
    PATHVOICE *leader;
    int position;
    int first;
    int x;
    PATHNODE *node;
    PATHREQUEST *request;

    startBeat = 0;
    first = 0;
    restart = 0;
    queued = 0;
    leader = 0;
    if (PATHI_selectedPlayer->leader >= 0) {
        leader = PATHI_selectedPlayer->voices[PATHI_selectedPlayer->leader];
    }
    total = 0;
    if (pathVoice->node >= 0) {
        for (i = 0; i < pathVoice->nrequests; i++) {
            position = pathxSND_getRequestPosition(pathVoice->player, i);
            if (position >= 0) {
                total += position;
            }
        }
        node = PATHI_NODE(PATHI_selectedPlayer, pathVoice->node);
        if (pathVoice->bybeat == 0) {
            if (total <= 0) {
                restart = -1;
                if (pathVoice->holduntil == 0) {
                    pathVoice->holduntil = PATHI_tick;
                }
            }
            pathVoice->beat = -1;
        } else if (pathVoice->beat <= 0) {
            first = 1;
            startBeat = pathVoice->beat = PATHI_pickStartBeat(node, leader, &leadTiming);
            if (pathVoice->beat <= 0) {
                pathVoice->beat = 1;
            }
        }
        beat = pathVoice->beat;
        volume = pathVoice->level * 0.01 * pathVoice->nodevolume;
        if (volume < 0) {
            volume = pathxSND_getVolume(pathVoice->player);
        }
        pathVoice->head = PATHI_NODE(PATHI_selectedPlayer, PATHNODE_HEAD(node));
        pathVoice->beatlength = pathVoice->barlength = PATHI_selectedPlayer->samples[node->sample - 1].length;
        offset = nodeOffset(pathVoice->node);
        if (pathVoice->bybeat != 0) {
            if (leader != 0 && leader != pathVoice
                && ((sync = pathVoice->head->link & kPATHNODE_SYNCBITS) == kPATHSYNC_BEAT || sync == kPATHSYNC_NODE
                    || sync == kPATHSYNC_NOW)) {
                if (node->form & kPATHNODE_BARBITS) {
                    pathVoice->barlength /= PATHNODE_BARS(node);
                }
                if (node->form & kPATHNODE_BEATBITS) {
                    pathVoice->beatlength /= PATHNODE_BEATS(node);
                }
                if (first == 0) {
                    if (pathVoice->playat != 0) {
                        if (pathVoice->playat >= PATHI_tick + 5) {
                            return kPATHERR_NOTYET;
                        }
                        pathVoice->playat = 0;
                        getSegment(leader, &timing);
                        x = timing.tobeat;
                        if (timing.beatlength / 2 >= x) {
                            x = timing.tobeat + timing.beatlength;
                        }
                        pathVoice->syncat = x + PATHI_tick;
                    } else {
                        getSegment(leader, &timing);
                        x = timing.tobeat;
                        length = timing.beatlength;
                        if ((int)pathVoice->beatlength / 2 >= x) {
                            x += length;
                            length = x;
                        }
                        pathVoice->syncat = PATHI_tick + x;
                    }
                } else {
                    sync = pathVoice->head->link & kPATHNODE_SYNCBITS;
                    if (sync == kPATHSYNC_BEAT || sync == kPATHSYNC_NOW) {
                        pathVoice->syncat = 0;
                        x = leadTiming.tobeat;
                        pathVoice->playat = x + PATHI_tick;
                        pathVoice->playat -= pathVoice->playat % 10;
                        return kPATHERR_NOTYET;
                    } else if (sync == kPATHSYNC_NODE) {
                        if (startBeat < 0) {
                            startBeat = -startBeat;
                            x = leadTiming.tobeat + startBeat * leadTiming.beatlength;
                        } else {
                            x = leadTiming.tobeat;
                        }
                        pathVoice->syncat = PATHI_tick + x;
                    }
                }
                if (PATHI_tick - PATHI_lastSyncTick >= pathVoice->beatlength >> 1) {
                    queued = 1;
                    pathVoice->request = pathxSND_play(pathVoice->player, restart, pathVoice->filename, offset,
                                                       pathVoice->beatlength, volume, pathVoice->beat, 0);
                    PATHI_lastSyncTick = PATHI_tick;
                }
            } else {
                pathVoice->syncat = 0;
                pathVoice->request = pathxSND_play(pathVoice->player, restart, pathVoice->filename, offset,
                                                   pathVoice->beatlength, volume, pathVoice->beat, 0);
            }
            pathVoice->holduntil = 0;
            if (queued != 0) {
                if (!(pathVoice->beat++ < (int)PATHNODE_BEATS(node) && (node->flags & kPATHNODE_BYBEAT))) {
                    pathVoice->beat = 0;
                }
            }
        } else {
            pathVoice->request = pathxSND_play(pathVoice->player, restart, pathVoice->filename, offset,
                                               pathVoice->beatlength, volume, pathVoice->beat, 0);
        }
        if (pathVoice->request >= 0) {
            unsigned int n;
            request = &pathVoice->requests[pathVoice->nextrequest];
            node = PATHI_NODE(PATHI_selectedPlayer, pathVoice->node);
            request->handle = pathVoice->request;
            request->node = pathVoice->node;
            request->length = PATHI_selectedPlayer->samples[node->sample - 1].length;
            request->beat = beat;
            pathVoice->nextrequest++;
            if (pathVoice->nextrequest >= (n = pathVoice->nrequests)) {
                pathVoice->nextrequest = 0;
            }
        }
    } else {
        pathVoice->request = -1;
        pathVoice->beat = 0;
        pathVoice->node = -1;
        pathVoice->head = 0;
        return 0;
    }
    return pathVoice->request;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_getNodeLength);
#ifdef SKIP_ASM
// Where a node's sample starts in the stream; 0 for one that plays nothing.
int PATHI_getNodeLength(int node) {
    int offset;
    PATHPLAYER *pathPlayer;
    PATHFILE *file;
    PATHNODE *nodeRec;
    short sample;

    offset = 0;
    if (node < 0) return 0;
    pathPlayer = PATHI_selectedPlayer;
    file = pathPlayer->file;
    if (node >= file->nnodes) return 0;
    nodeRec = PATHI_NODE(pathPlayer, node);
    sample = nodeRec->sample;
    if (sample > 0) {
        offset = sampleOffset(pathPlayer->samples, sample - 1);
    }
    return offset;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_getTimeToSegmentEnd);
#ifdef SKIP_ASM
// Milliseconds to a voice's next beat; beatLengthOut may be 0.
int PATHI_getTimeToSegmentEnd(PATHVOICE *pathVoice, int *beatLengthOut) {
    PATHSEGMENT timing;

    if (PATHI_getVoiceSegment(pathVoice, &timing) < 0) {
        timing.beatlength = 0;
        timing.tobeat = -1;
    }
    if (beatLengthOut != 0) {
        *beatLengthOut = timing.beatlength;
    }
    return timing.tobeat;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_getQueuedAmount);
#ifdef SKIP_ASM
// Milliseconds a voice has queued.
int PATHI_getQueuedAmount(PATHVOICE *pathVoice) {
    int position;
    int total = 0;
    unsigned int i;

    for (i = 0; i < pathVoice->nrequests; i++) {
        position = pathxSND_getRequestPosition(pathVoice->player, i);
        if (position >= 0) {
            total += position;
        }
    }
    return total;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_findNearestBranch);
#ifdef SKIP_ASM
// The node of the branch whose range is nearest to a selector; -1 when there are none. PATHI_pickBranch has it inline.
int PATHI_findNearestBranch(int n, int selector, PATHBRANCH *branches) {
    int bestDist;
    PATHBRANCH *best = branches;
    int i;

    if (n <= 0) return -1;
    bestDist = 0x7F;
    for (i = 0; i < n; i++) {
        int lowDist = branches[i].low - selector;
        int highDist = branches[i].high - selector;
        int dist;
        if (lowDist <= -1) lowDist = -lowDist;
        if (highDist <= -1) highDist = -highDist;
        dist = lowDist < highDist ? lowDist : highDist;
        if (dist < bestDist) {
            bestDist = dist;
            best = &branches[i];
        }
    }
    return (unsigned short)best->node;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_getRequestTable);
#ifdef SKIP_ASM
// The parts of the voice an id names.
PATHPARTTABLE *PATHI_getRequestTable(unsigned int pathId) {
    unsigned int i, voiceBit;
    unsigned int classBits = PATHID_CLASS(pathId);
    unsigned int groupBits = PATHID_GROUP(pathId);
    unsigned int voiceBits = PATHID_VOICES(pathId);

    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        unsigned int id = PATHI_players[i].id;
        if (PATHI_players[i].parts != 0 && PATHI_players[i].file != 0 &&
            (id & classBits) && (id & groupBits)) {
            for (voiceBit = 0; voiceBit < kPATH_MAXVOICES; voiceBit++) {
                if ((voiceBits >> voiceBit) & 1)
                    return PATHI_players[i].parts[voiceBit];
            }
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_findLeadingVoice);
#ifdef SKIP_ASM
static inline int isPlaying(PATHVOICE *pathVoice) {
    return pathVoice->node >= 0 && pathVoice->head != 0;
}

void PATHI_findLeadingVoice(void) {
    int i;

    PATHI_selectedPlayer->leader = -1;
    PATHI_selectedPlayer->leaderahead = 0;
    PATHI_selectedPlayer->leadersection = 0;
    for (i = 0; i < kPATH_MAXVOICES; i++) {
        PATHVOICE *pathVoice = PATHI_selectedPlayer->voices[i];
        if (pathVoice != 0 && pathVoice->paused == 0 && isPlaying(pathVoice)
            && PATHI_selectedPlayer->leaderahead < pathVoice->queueahead) {
            PATHI_selectedPlayer->leaderahead = pathVoice->queueahead;
            PATHI_selectedPlayer->leader = i;
            PATHI_selectedPlayer->leadersection = (PATHNODE_WORD(pathVoice->head) >> 21) & 0x3F;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_selectPlayerById);
#ifdef SKIP_ASM
// PATHI_selectPlayer, inline.
static inline int select(int i) {
    if (PATHI_selectedId == 0) PATHI_selectedId = 0xFFFFFFFF;
    if ((unsigned int)i < kPATH_MAXPLAYERS && PATHI_players[i].file != 0) {
        PATHI_selectedId = PATHI_players[i].id;
        PATHI_selectedPlayer = &PATHI_players[i];
        return PATHI_selectedId;
    }
    if (i != -1) PATHI_selectedId = 0;
    return PATHI_selectedId;
}

int PATHI_selectPlayerById(unsigned int id) {
    int i;

    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        if (PATHI_players[i].file != 0 && PATHI_players[i].id == id) {
            return select(i);
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_sortPlayers);
#ifdef SKIP_ASM
// By id; free players stay where they are.
void PATHI_sortPlayers(void) {
    PATHPLAYER swapRec;
    int i;
    int j;

    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        if (PATHI_players[i].file != 0) {
            for (j = i + 1; j < kPATH_MAXPLAYERS; j++) {
                if (PATHI_players[j].file != 0 && PATHI_players[j].id < PATHI_players[i].id) {
                    swapRec = PATHI_players[i];
                    PATHI_players[i] = PATHI_players[j];
                    PATHI_players[j] = swapRec;
                }
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathserve", PATHI_serviceVoices);
#ifdef SKIP_ASM
// Steps the ramps of the selected player's voices, and moves on those whose next node is due. Voices that play by the
// beat are moved on in a pass of their own; the events run in the other one, before and, until there is nothing to do,
// after.
void PATHI_serviceVoices(void) {
    int beatPass = PATHI_servicePass == 'B';
    unsigned int lookahead;
    unsigned int i;
    PATHVOICE *pathVoice;
    unsigned int end;
    int playing;
    int queued;
    int wait;

    if (beatPass) {
        lookahead = PATHI_selectedPlayer->beatlookahead;
    } else {
        lookahead = PATHI_selectedPlayer->lookahead;
    }
    if (!beatPass) {
        PATHI_serviceEvents();
    }
    for (i = 0; i < kPATH_MAXVOICES; i++) {
        pathVoice = PATHI_selectedPlayer->voices[i];
        if (pathVoice == 0 || pathVoice->paused != 0) {
            continue;
        }
        playing = 0;
        end = PATHI_tick + pathVoice->queueahead;
        if (pathVoice->node >= 0) {
            playing = pathVoice->head != 0;
        }
        if (playing) {
            if (pathVoice->volumeramp.active >= 0) {
                PATHI_stepVolumeRamp(pathVoice);
            }
            if (pathVoice->fxramp.active >= 0) {
                PATHI_stepSendRamp(pathVoice);
            }
            if (pathVoice->dryramp.active >= 0) {
                PATHI_stepDryRamp(pathVoice);
            }
        }
        if ((pathVoice->bybeat != 0) != beatPass || !playing) {
            continue;
        }
        if (pathVoice->holduntil != 0) {
            if (PATHI_tick + (lookahead >> 1) >= pathVoice->holduntil) {
                pathxSND_releaseHold(pathVoice->player, 0);
                pathVoice->holduntil = 0;
            }
        } else if (pathxSND_isBusy(pathVoice->player) != 0) {
            queued = PATHI_getQueuedAmount(pathVoice);
            if (pathVoice->syncat != 0) {
                end += lookahead;
                wait = end < pathVoice->syncat;
            } else {
                wait = pathVoice->queueahead < queued;
            }
            if (!wait) {
                // a fade to silence that the driver has done
                if (pathVoice->volumeramp.to == 0 && pathxSND_getVolume(pathVoice->player) == 0) {
                    pathVoice->volumeramp.to = -1;
                }
                PATHI_advanceVoice(i);
            }
        }
    }
    while (!beatPass && PATHI_serviceEvents() != 0) {
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathserve", PATHI_serviceTick);
#ifdef SKIP_ASM
static inline unsigned int selectUsed(int i) {
    if ((unsigned int)i < kPATH_MAXPLAYERS) {
        PATHI_selectedPlayer = &PATHI_players[i];
        return PATHI_selectedId = PATHI_players[i].id;
    } else if (i != -1) {
        PATHI_selectedId = 0;
    }
    return PATHI_selectedId;
}

void PATHI_serviceTick(unsigned char pass) {
    unsigned char i;

    if (PATHI_allPaused != 0) return;
    if (PATHI_initializedFlag == 0) return;
    if (PATHI_selectedId != 0) return;
    PATHI_servicePass = pass;
    PATHI_selectedId = 0xFFFFFFFF;
    PATHI_tick = pathxSND_getTimeMs();
    pathxSND_refreshAll(0);
    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        if (PATHI_players[i].file == 0) continue;
        if (PATHI_selectedId == 0) PATHI_selectedId = 0xFFFFFFFF;
        if (selectUsed(i) != 0) {
            PATHI_findLeadingVoice();
            PATHI_serviceVoices();
        }
    }
    pathxSND_refreshAll(1);
    PATHI_selectedId = 0;
    PATHI_selectedPlayer = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_findVoice);
#ifdef SKIP_ASM
// The voice an id names: of the first player with its class and group bit, the one of its lowest voice bit.
PATHVOICE *PATHI_findVoice(unsigned int pathId) {
    unsigned int i, voiceBit;
    unsigned int classBits = PATHID_CLASS(pathId);
    unsigned int groupBits = PATHID_GROUP(pathId);
    unsigned int voiceBits = PATHID_VOICES(pathId);

    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        unsigned int id = PATHI_players[i].id;
        if (PATHI_players[i].file != 0 &&
            (id & classBits) && (id & groupBits)) {
            for (voiceBit = 0; voiceBit < kPATH_MAXVOICES; voiceBit++) {
                if ((voiceBits >> voiceBit) & 1)
                    return PATHI_players[i].voices[voiceBit];
            }
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_countVoices);
#ifdef SKIP_ASM
// EA's slip: it takes the group bits for the players' numbers.
int PATHI_countVoices(unsigned int mask) {
    int n = 0;
    int i;
    int j;

    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        if (mask & (0x1000000 << i)) {
            if (PATHI_players[i].file != 0) {
                for (j = 0; j < kPATH_MAXVOICES; j++) {
                    if (PATHI_players[i].voices[j] != 0) {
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
// The id of a group's voice that plays, the second player of the file before the first; 0 for none.
int PATH_getPlayingVoiceId(int groupIndex, int voiceIndex) {
    PATHSTATUS status;
    int i;
    int id;

    for (i = 1; i >= 0; i--) {
        id = ((0x10000000 << i) | (0x01000000 << groupIndex)) + (1 << voiceIndex);
        if (PATH_getVoiceMonitor(id) >= 0) {
            PATH_status(id, &status);
            if (status.node >= 0) return id;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathserve", PATHI_selectPlayer);
#ifdef SKIP_ASM
// Makes a player the one the rest works on, and returns its id; 0 when it is free. -1: marks the library as busy only.
unsigned int PATHI_selectPlayer(int i) {
    if (PATHI_selectedId == 0) PATHI_selectedId = 0xFFFFFFFF;
    if ((unsigned int)i < kPATH_MAXPLAYERS && PATHI_players[i].file != 0) {
        PATHI_selectedId = PATHI_players[i].id;
        PATHI_selectedPlayer = &PATHI_players[i];
        return PATHI_selectedId;
    }
    if (i != -1) PATHI_selectedId = 0;
    return PATHI_selectedId;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathserve", PATHI_serviceNormalPass);
#ifdef SKIP_ASM
void PATHI_serviceNormalPass(void) {
    PATHI_serviceTick(' ');
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathserve", PATHI_serviceBPass);
#ifdef SKIP_ASM
void PATHI_serviceBPass(void) {
    PATHI_serviceTick('B');
}
#endif
