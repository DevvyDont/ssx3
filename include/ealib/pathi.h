#ifndef EALIB_PATHI_H
#define EALIB_PATHI_H

// The inside of EA's Pathfinder, the interactive-music library (src/ealib/path; what the game calls is in pathlib.h).
//
// A path file ("PFDx") is a graph of nodes: each plays one sample of a stream, a few bars long, or decides where to go
// next.
// A player (PATHI_players) runs one file; each of its up to 24 voices is one track, a player of sound/pathfinderplat
// that queues node after node. Events, defined in the file or made by the library, wait at a player until their time
// or condition comes, and then branch, fade or pause its voices.
//
// Voices are named by an id: a class bit (0x10000000 << how many players had the same file open), a group bit
// (0x01000000 << the file's project number) and one bit for each voice. The type and member names are ours.

#include "layout.h"

#define kPATH_MAXPLAYERS 4
#define kPATH_MAXVOICES 24
#define kPATH_MAXEVENTS 16

#define PATHID_CLASS(id) ((id) & 0xF0000000)
#define PATHID_GROUP(id) ((id) & 0x0F000000)
#define PATHID_VOICES(id) ((id) & 0x00FFFFFF)

typedef struct PATHBRANCH {
    signed char low;                // 0x0 the selectors that take this branch, from low to high
    signed char high;               // 0x1
    short node;                     // 0x2
} PATHBRANCH;

typedef enum ePathNode {
    kPATHNODE_EVENT = -3,           // posts an event
    kPATHNODE_RANDOM = -2,          // branches at random
    kPATHNODE_REPEAT = -1,          // branches; the first times, counted by the voice, as the voice's count says
    kPATHNODE_HEAD = 0,             // the head of a section
    // more than 0: plays that sample, 1 for the first
} ePathNode;

typedef struct PATHNODE {
    short sample;                   // 0x0 (ePathNode)
    unsigned short voice;           // 0x2 voice:5, section:6, 1, repeats:4
    unsigned int form;              // 0x4 remap list:8, 4, branches:5, 3 (1: a random branch), bars:4, beats a bar:4, 4
    unsigned int link;              // 0x8 4, 4, sync:2, fade:5 (the curve, 1 up), 5, head:12
    unsigned int flags;             // 0xC 1, by the beat:1, event:12
    PATHBRANCH branches[1];         // 0x10
} PATHNODE;

#define PATHNODE_WORD(node) (*(unsigned int *)(node))       // the sample and the voice bits, read at once
#define PATHNODE_VOICE(node) ((node)->voice & 0x1F)
#define PATHNODE_REMAPLIST(node) (*(unsigned char *)&(node)->form)
#define PATHNODE_NBRANCHES(node) (((node)->form >> 12) & 0x1F)
#define PATHNODE_BARS(node) (((node)->form >> 20) & 0xF)
#define PATHNODE_BARBEATS(node) (((node)->form >> 24) & 0xF)
#define PATHNODE_BEATS(node) (PATHNODE_BARBEATS(node) * PATHNODE_BARS(node))
#define PATHNODE_FADE(node) (((node)->link >> 10) & 0x1F)
#define PATHNODE_HEAD(node) ((node)->link >> 20)
#define PATHNODE_EVENT(node) (((node)->flags >> 2) & 0xFFF)
#define kPATHNODE_RANDOMBITS 0xE0000                        // of form
#define kPATHNODE_BARBITS 0x00F00000
#define kPATHNODE_BEATBITS 0x0F000000
#define kPATHNODE_FADEBITS 0x7C00                            // of link
#define kPATHNODE_SYNCBITS 0x300
#define kPATHSYNC_BEAT 0x100                                // the next voice comes in on a beat of the one before
#define kPATHSYNC_NODE 0x200
#define kPATHSYNC_NOW 0x300
#define kPATHNODE_BYBEAT 2                                  // of flags: queued a beat at a time

typedef struct PATHSAMPLE {
    int offset;                     // 0x0 in the stream, in units of 128 bytes
    unsigned int length;            // 0x4 milliseconds
} PATHSAMPLE;

// What an item of an event does (PATHI_executeEvent).
typedef enum ePathItem {
    kPATHITEM_IF = 1,
    kPATHITEM_WAIT = 2,
    kPATHITEM_WAITSEGMENT = 3,
    kPATHITEM_BRANCHTO = 4,
    kPATHITEM_PAUSE = 5,
    kPATHITEM_FADE = 6,
    kPATHITEM_SETFX = 7,
    kPATHITEM_SETDRY = 8,
    kPATHITEM_SETVOLUME = 9,
    kPATHITEM_SETVALUE = 10,
    kPATHITEM_FADEFX = 11,
    kPATHITEM_POSTEVENT = 12,
    kPATHITEM_FADEDRY = 16
} ePathItem;

#define kPATHITEM_SKIP 0x4000000                            // of PATHITEM::flags: done, or not to be done
#define kPATHITEM_BLOCKBITS 0x300000                        // of an IF: whether it opens or closes a block
#define kPATHITEM_BLOCKOPEN 0x100000
#define kPATHITEM_BLOCKELSE 0x200000
#define kPATHITEM_BLOCKCLOSE 0x300000

typedef struct PATHITEM {
    unsigned int id;                // 0x0 the voices it is for
    unsigned int time;              // 0x4 when at the latest; below the event's start: from now
    union {
        unsigned int flags;
        struct {
            signed char section;
            unsigned char type;     // ePathItem
            short unk;
        } b;
    } what;                         // 0x8
    union {
        int value;
        struct {                    // BRANCHTO
            short node;
            signed char section;    // -1: node is the node itself, else the node of that section to go to
            char unk;
        } branch;
        struct {                    // FADE
            unsigned int level : 8;
            unsigned int curve : 7;
            unsigned int up : 1;
            unsigned int duration : 16;
        } fade;
    } data;                         // 0xC
} PATHITEM;

#define PATHITEM_TYPE(item) ((item)->what.b.type)

typedef struct PATHEVENT {
    unsigned int start;             // 0x0 when it was posted
    unsigned int timeout;           // 0x4 dropped this long after; 0: never
    unsigned int lastrun;           // 0x8
    union {
        unsigned int word;
        struct {
            unsigned char number;
            unsigned char unk;
            unsigned short items;   // the upper half of f
        } b;
        struct {
            unsigned int number : 16;
            unsigned int nitems : 6;
            unsigned int curitem : 6;
            unsigned int unk : 4;
        } f;
    } c;                            // 0xC
    PATHITEM items[1];              // 0x10
} PATHEVENT;

#define kPATHEVENT_DISABLED 0x20000000                      // of c.word
#define PATHEVENT_NITEMS(event) ((event)->c.b.items & 0x3F)
#define PATHEVENT_SIZE(event) (PATHEVENT_NITEMS(event) * 0x10 + 0x10)

// A path file: this header, the nodes' offsets, and six more tables, each behind the last on a multiple of 4. Offsets
// are in words from the header.
typedef struct PATHFILE {
    int magic;                      // 0x00 "PFDx"
    unsigned char version;          // 0x04 4
    char unk_05[0x7];
    unsigned char project;          // 0x0C
    unsigned char ntracks;          // 0x0D
    unsigned char unk_0E;
    unsigned char nevents;          // 0x0F
    unsigned char nremaplists;      // 0x10
    unsigned char unk_11;
    unsigned short nnodes;          // 0x12
    char unk_14[0xC];
    short nodeoffsets[1];           // 0x20
} PATHFILE;

typedef enum ePathVoiceState {
    kPATHVOICE_NONE = 1,
    kPATHVOICE_IDLE = 2,
    kPATHVOICE_HELD = 3,
    kPATHVOICE_DUE = 4,
    kPATHVOICE_ENDING = 5,          // the next node is due within the look-ahead
    kPATHVOICE_PLAYING = 7
} ePathVoiceState;

// A volume or send level on its way.
typedef struct PATHRAMP {
    unsigned int start;             // 0x0 PATHI_tick
    signed char from;               // 0x4
    signed char active;             // 0x5 -1: at rest
    signed char to;                 // 0x6 -1: none
    char unk_07;
} PATHRAMP;

typedef struct PATHREQUEST {
    int node;                       // 0x0
    unsigned int length;            // 0x4
    int beat;                       // 0x8
    int handle;                     // 0xC of pathxSND_play; -1: none
} PATHREQUEST;

typedef struct sPathVoice {
    unsigned char index;            // 0x00
    unsigned char selector;         // 0x01 which branches it takes, 0..127
    unsigned char lastselector;     // 0x02
    unsigned char paused;           // 0x03
    signed char level;              // 0x04 percent, over the nodes' volume
    char unk_05[0x3];
    PATHRAMP volumeramp;            // 0x08
    PATHRAMP fxramp;                // 0x10
    PATHRAMP dryramp;               // 0x18
    int repeats : 4;                // 0x20 of the REPEAT node it is at
    int beat : 5;                   //      the next beat of a node queued by the beat; -1: plays whole nodes
    unsigned int unk_20 : 5;
    unsigned int nrequests : 5;
    unsigned int nextrequest : 5;
    unsigned int unk_20b : 8;
    int queueahead;                 // 0x24 milliseconds: the next node is queued when no more than this is left
    char unk_28[0x4];
    short repeatnode;               // 0x2C -1: none
    char unk_2E;
    unsigned char bybeat;           // 0x2F served in the beat pass
    PATHNODE* head;                 // 0x30 of the section it is in
    signed char nodevolume;         // 0x34 percent
    char unk_35;
    short node;                     // 0x36 -1: none
    char unk_38[0x8];
    unsigned int beatlength;        // 0x40
    unsigned int barlength;         // 0x44
    unsigned int syncat;            // 0x48 when what it queued comes in; 0: behind what is playing
    unsigned int holduntil;         // 0x4C 0: not held
    char unk_50[0x4];
    int player;                     // 0x54 of sound/pathfinderplat
    int request;                    // 0x58 the last one's handle
    char filename[0x80];            // 0x5C
    char name[0x20];                // 0xDC
    PATHREQUEST* requests;          // 0xFC
    int state;                      // 0x100 (ePathVoiceState)
    unsigned int bankbytes;         // 0x104
    unsigned int spubytes;          // 0x108
    unsigned int playat;            // 0x10C a node that waits for its beat; 0: none
} PATHVOICE;

CHECK_OFFSET(PATHVOICE, volumeramp, 0x8);
CHECK_OFFSET(PATHVOICE, queueahead, 0x24);
CHECK_OFFSET(PATHVOICE, head, 0x30);
CHECK_OFFSET(PATHVOICE, node, 0x36);
CHECK_OFFSET(PATHVOICE, player, 0x54);
CHECK_OFFSET(PATHVOICE, requests, 0xFC);
CHECK_SIZE(PATHVOICE, 0x110);

typedef struct PATHRAMPSETTING {
    int duration;                   // 0x0 milliseconds
    unsigned int curve;             // 0x4 1: straight, 2: slow at first, 3: quick at first; else none
} PATHRAMPSETTING;

// The sound banks a voice may load on demand (PATH_requestPart).
typedef struct PATHPART {
    unsigned int priority;          // 0x0
    unsigned int bankbytes;         // 0x4
    unsigned int spubytes;          // 0x8
} PATHPART;

typedef struct PATHPARTTABLE {
    unsigned short nparts;          // 0x0
    unsigned short policy;          // 0x2 who makes room: 0 the oldest, 1 the one of least priority, 2 nobody
    unsigned int maxbankbytes;      // 0x4
    unsigned int maxspubytes;       // 0x8
    PATHPART parts[1];              // 0xC
} PATHPARTTABLE;

typedef struct sPath {
    int leader;                     // 0x000 the voice that queues furthest ahead; -1: none
    unsigned int leaderahead;       // 0x004
    unsigned int leadersection;     // 0x008
    unsigned int lookahead;         // 0x00C milliseconds
    unsigned int beatlookahead;     // 0x010 the same in the beat pass
    PATHRAMPSETTING volumeramp;     // 0x014
    PATHRAMPSETTING fxramp;         // 0x01C
    PATHRAMPSETTING dryramp;        // 0x024
    unsigned char selector;         // 0x02C a new voice's
    char unk_2D[0x3];
    unsigned int id;                // 0x030 its class and group bit
    PATHFILE* file;                 // 0x034 0: the player is free
    short* nodeoffsets;             // 0x038
    short* unk_3C;
    short* eventoffsets;            // 0x040
    int unk_44;
    int* remapends;                 // 0x048
    int* trackoffsets;              // 0x04C
    PATHSAMPLE* samples;            // 0x050
    unsigned int* curves;           // 0x054 how fades go; 0x80: up
    PATHVOICE* voices[24];          // 0x058
    int unk_B8;
    short values[16];               // 0x0BC what SETVALUE items keep, and BRANCHTO items use
    PATHEVENT* events[16];          // 0x0DC
    char eventbuf[0x800];           // 0x11C what PATHI_copyevent hands out
    int nevents;                    // 0x91C
    char unk_920[0x4];
    PATHPARTTABLE** parts;          // 0x924 by voice
} PATHPLAYER;

CHECK_OFFSET(PATHPLAYER, id, 0x30);
CHECK_OFFSET(PATHPLAYER, voices, 0x58);
CHECK_OFFSET(PATHPLAYER, events, 0xDC);
CHECK_OFFSET(PATHPLAYER, eventbuf, 0x11C);
CHECK_OFFSET(PATHPLAYER, nevents, 0x91C);
CHECK_SIZE(PATHPLAYER, 0x928);

#define PATHI_NODE(player, i) ((PATHNODE *)((int *)(player)->file + (player)->nodeoffsets[i]))
#define PATHI_EVENT(player, i) ((PATHEVENT *)((int *)(player)->file + (player)->eventoffsets[i]))

// Where a voice is in its node (PATHI_getVoiceSegment); milliseconds.
typedef struct PATHSEGMENT {
    unsigned int barbeats : 4;      // 0x00
    unsigned int unk_00 : 4;
    unsigned int beat : 8;
    unsigned int unk_00b : 16;
    int beatlength;                 // 0x04
    int barlength;                  // 0x08
    unsigned int nodelength;        // 0x0C
    unsigned int tobeat;            // 0x10
    int tobar;                      // 0x14
    int tonode;                     // 0x18
    int unk_1C;
} PATHSEGMENT;

CHECK_SIZE(PATHSEGMENT, 0x20);

#define kPATHERR_NOVOICE (-8)
#define kPATHERR_BAD (-13)          // a bad event number, or no room
#define kPATHERR_NOTREADY (-18)     // not started, or called from inside the library
#define kPATHERR_NOTYET (-9999)

int PATHI_queueNode(PATHVOICE* pathVoice);
unsigned int PATHI_pickStartBeat(PATHNODE* node, PATHVOICE* leader, struct PATHSEGMENT* timing);

int PATH_init(void);
void func_003D16C8(void);

extern char str_AUTHOR_Bjaques_Thursday_06_18PM_Sep_04_2[];
extern char D_00495B10[];     // the voice's name, a request's handle
extern char str_PATHI_copyevent_can_t_add_new_event_size[];
extern PATHPLAYER PATHI_players[4];
extern PATHPLAYER* PATHI_selectedPlayer;
extern unsigned int PATHI_selectedId;       // of the selected player; -1: busy, none selected; 0: idle
extern unsigned int PATHI_tick;             // milliseconds
extern unsigned int PATHI_lastSyncTick;
extern int PATHI_debugFlags;
extern unsigned char PATHI_initializedFlag;
extern unsigned char PATHI_allPaused;
extern unsigned char PATHI_servicePass;     // ' ', or 'B' for the voices that play by the beat
extern signed char PATHI_masterLevel;
extern void (*PATHI_nodeCallback)(int playerId, int node);
extern void (*PATHI_releaseCallback)(PATHEVENT* event, int reason);

int PATHI_executeEvent(PATHEVENT* event, PATHITEM* item);
void PATHI_appendItem(PATHEVENT* event, PATHITEM* item);
void PATHI_skipToBlockEnd(PATHITEM* item, int n, PATHITEM* last);
void PATHI_skipToNextBlock(PATHITEM* item, PATHITEM* last);
void PATHI_skipNextItem(PATHITEM* item, PATHITEM* last);
int PATHI_computeVoiceState(PATHVOICE* pathVoice);
void PATHI_debugPrintf(const char* fmt, ...);
int PATHI_getDebugFlags(void);

void PATHI_removeEvent(int idx, int reason);
int PATHI_runEventItems(int n);
int PATHI_serviceEvents(void);
int PATHI_queueEvent(unsigned int mask, PATHEVENT* event);
PATHEVENT* PATHI_copyevent(PATHEVENT* event);

int PATHI_getVoiceSegment(PATHVOICE* pathVoice, PATHSEGMENT* timing);
int PATHI_pickBranch(int node, int selector);
int PATHI_followPath(int id, int start, int selector);
int PATHI_remapNode(int id, int value);
void PATHI_advanceVoice(int idx);
PATHEVENT* PATHI_postNodeStart(int node);
int PATHI_getNodeLength(int node);
int PATHI_getQueuedAmount(PATHVOICE* pathVoice);
PATHPARTTABLE* PATHI_getRequestTable(unsigned int pathId);
void PATHI_findLeadingVoice(void);
int PATHI_selectPlayerById(unsigned int id);
void PATHI_sortPlayers(void);
void PATHI_serviceVoices(void);
void PATHI_serviceTick(unsigned char pass);
PATHVOICE* PATHI_findVoice(unsigned int pathId);
int PATHI_countVoices(unsigned int mask);
unsigned int PATHI_selectPlayer(int i);
void PATHI_serviceNormalPass(void);
void PATHI_serviceBPass(void);

void PATHI_stepVolumeRamp(PATHVOICE* pathVoice);
void PATHI_stepSendRamp(PATHVOICE* pathVoice);
void PATHI_stepDryRamp(PATHVOICE* pathVoice);
void PATHI_startVolumeRamp(PATHVOICE* pathVoice, int targetVol, int rampFlag);
void PATHI_startSendRamp(PATHVOICE* pathVoice, int targetLevel, int rampFlag);
void PATHI_startDryRamp(PATHVOICE* pathVoice, int targetLevel, int rampFlag);
void PATHI_setVoiceLevel(PATHVOICE* pathVoice, signed char level);
void PATHI_startVolumeFade(PATHVOICE* pathVoice, int level, int fadeMs, int curve);
void PATHI_setVoiceSendTarget(PATHVOICE* pathVoice, int sendTarget, int unused, int rampFlag);

#endif // EALIB_PATHI_H
