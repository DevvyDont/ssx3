#ifndef EALIB_SPCHI_H
#define EALIB_SPCHI_H

// The inside of EA's speech library (src/ealib/spch; what the game calls is in spch.h): it turns a request, "the rider
// in front crashed", into a sentence put together from recorded pieces.
//
// A bank holds events. An event has variants, sentence templates (SPCHPHRASE) with up to 12 slots; a slot names a
// table of recorded pieces (SPCHTABLE), and what a row's tags must be for this request. Of a request's variants one is
// drawn by weight, then a row for each slot; a table remembers its last rows so that it repeats itself late. The lines
// go to the game through the hooks.
//
// The type and member names are ours: On Tour's DWARF has none of this library.

#include "layout.h"
#include "ealib/spch.h"

#define kSPCH_MAXBANKS 8
#define kSPCH_MAXCHANNELS 8
#define kSPCH_MAXREQUESTS 16
#define kSPCH_MAXARGS 20
#define kSPCH_MAXSLOTS 12
#define kSPCH_MAXPLAYLINES 0x30
#define kSPCH_MAXPHRASES 8

#define kSPCH_BANKMAGIC 3075            // 0xC03
#define kSPCH_INITMAGIC 24681012        // SPCHI_initMagic from SPCH_initDriver to SPCH_shutdown

// A bank. Behind the offsets, on a multiple of 4: usageCount bytes that slots can keep a tag in from one event to
// another.
typedef struct SPCHBANKHDR {
    unsigned short magic;           // 0x00 kSPCH_BANKMAGIC
    unsigned char unk_02[6];
    unsigned char bankId;           // 0x08
    unsigned char subId;            // 0x09
    unsigned char unk_0A[6];
    unsigned short entryCount;      // 0x10
    unsigned char usageCount;       // 0x12
    unsigned char unk_13;
    unsigned short lengthLimit;     // 0x14
    unsigned short minPriority;     // 0x16 in channel mode 1 an event below it waits, if it says so (kSPCHEVENT_HELD)
    unsigned short entryOffsets[1]; // 0x18 words from the bank to an SPCHEVENT
} SPCHBANKHDR;

#define SPCHBANK_USAGE(bank) ((unsigned char *)(bank) + ((((bank)->entryCount * 2 + 3) & 0xFFFFFFFC) + 0x18))

typedef struct SPCHBANKSLOT {
    SPCHBANKHDR* data;              // 0x0 0: free
    unsigned int key;               // 0x4 what SPCH_registerBank was given
} SPCHBANKSLOT;

typedef struct SPCHIDLIST {
    int count;
    unsigned short* ids;
} SPCHIDLIST;

// An event. Behind the variants' offsets, each on a multiple of 4: its tags and its constraints (SPCHTAG); if
// kSPCHEVENT_VARIANTDATA a word, 2 bits an argument (1: it counts if it is not 0, 2: if it is not -1), and a halfword a
// variant, the arguments that must count; if kSPCHEVENT_FOLLOWLIST the events that may follow it (SPCHFOLLOWLIST).
typedef struct SPCHEVENT {
    unsigned short id;              // 0x0
    unsigned short lifetime;        // 0x2 clock ticks a request waits; 0: for ever
    unsigned short priority;        // 0x4
    unsigned char variantCount;     // 0x6
    unsigned char counts;           // 0x7 SPCH_TAG_COUNT, SPCH_CONSTRAINT_COUNT
    signed char maxRepeat;          // 0x8 times in a row; 0 or less: no limit
    signed char mode;               // 0x9
    unsigned char flags;            // 0xA kSPCHEVENT_*
    unsigned char unk_0B;
    unsigned short variantOffsets[1]; // 0xC words from the event to an SPCHPHRASE
} SPCHEVENT;

enum {
    kSPCHEVENT_HELD = 0x1,          // waits while it is below its bank's minPriority
    kSPCHEVENT_KEEP = 0x4,          // stays in the queue when a later request plays
    kSPCHEVENT_VARIANTDATA = 0x8,
    kSPCHEVENT_FOLLOWLIST = 0x10
};

#define SPCH_TAG_COUNT(counts) ((counts) & 0xF)
#define SPCH_CONSTRAINT_COUNT(counts) ((signed char)(counts) >> 4)

typedef struct SPCHTAG {
    unsigned char id;
    unsigned char argIndex;         // of the request's argument it is about
    unsigned char type;
} SPCHTAG;

typedef struct SPCHTAGWORDS {       // the same in words, as the readers copy it
    int id;
    int argIndex;
    int type;
} SPCHTAGWORDS;

typedef struct SPCHFOLLOWLIST {
    unsigned char count;
    unsigned char unk_01;
    unsigned short ids[1];
} SPCHFOLLOWLIST;

// An argument of a request: mostly a bit for each value it may be. As a number it picks a table or an entry of one.
typedef union SPCHARG {
    unsigned int word;
    unsigned short low;
} SPCHARG;

typedef union SPCHARGS {
    SPCHKEY key;                    // the first word
    int words[kSPCH_MAXARGS];
} SPCHARGS;

typedef struct SPCHREQUEST {
    unsigned int time;              // 0x00 when it was queued
    unsigned short seq;             // 0x04 which of one tick came first
    unsigned char active;           // 0x06
    unsigned char channel;          // 0x07
    short continuation;             // 0x08 it is part of another request
    short next;                     // 0x0A its next part; -1: none
    SPCHEVENT* event;               // 0x0C
    SPCHARGS args;                  // 0x10
} SPCHREQUEST;

typedef struct SPCHREQSTATE {
    int queued[kSPCH_MAXCHANNELS];  // 0x000 requests that wait
    int head[kSPCH_MAXCHANNELS];    // 0x020 a request; -1: none
    int latest[kSPCH_MAXCHANNELS];  // 0x040
    int newerWaits;                 // 0x060 a request of mode 100 came after the one that plays
    SPCHREQUEST requests[kSPCH_MAXREQUESTS]; // 0x064
} SPCHREQSTATE;

CHECK_SIZE(SPCHREQSTATE, 0x664);

typedef struct SPCHCHANNEL {
    SPCHKEY line;                   // 0x0 what it played last
    int repeatCount;                // 0x4 how many times in a row
} SPCHCHANNEL;

// A table of recorded pieces. A row is SPCHTABLE_ROWSIZE bytes: where the piece starts in the sound, in units of
// startScale (a big-endian halfword; bit 15: it is row [1]'s), then a tag a column. Behind the rows, on a multiple of
// 4: a mask of the tags of each column; the subset (kSPCHTABLE_SUBSET), a count and a bit a row; the history, a
// position and the last rows; the rows that may follow a row, a bit each.
typedef struct SPCHTABLE {
    unsigned short id;              // 0x0
    unsigned short subId;           // 0x2
    unsigned char flags;            // 0x4 columns:4, kSPCHTABLE_SUBSET
    unsigned char rowCount;         // 0x5
    unsigned char historyLength;    // 0x6
    unsigned char startScale;       // 0x7 (n + 1) * 256 bytes
    unsigned short totalLength;     // 0x8
    unsigned short entryCount;      // 0xA the sound has the whole table so many times over; 0xFFFF: once
    unsigned char rows[1];          // 0xC
} SPCHTABLE;

#define kSPCHTABLE_SUBSET 0x80      // only the rows of the seed's part of the table play
#define SPCHTABLE_COLUMNS(table) ((table)->flags & 0xF)
// What lies behind the rows: the masks, and what lies behind those.
#define SPCHTABLE_MASKS(table, nrows, columns) \
    ((int *)((unsigned char *)(table) + (((nrows) * ((columns) + 2) + 0xF) & 0x3FFC)))
#define SPCHTABLE_TAIL(table, nrows, columns) \
    ((unsigned char *)(table) + (((nrows) * ((columns) + 2) + 0xF) & 0x3FFC) + (columns) * 4)

// A piece of a table (SPCHI_readRow).
typedef struct SPCHROWINFO {
    int len;
    int start;
    int columns;
    unsigned char tags[4];          // 0xFF: none
} SPCHROWINFO;

// A sentence template, a variant of an event. Behind the slots' offsets, on a multiple of 4: the constraints'
// variables, then numVars variables that its slots set and test.
typedef struct SPCHPHRASE {
    unsigned char weight;           // 0x0 mantissa:5, exponent:3 (SPCHI_weightScaleTable)
    unsigned char chance;           // 0x1 percent
    unsigned char careFlags;        // 0x2 which of the tag conditions matter
    unsigned char flags;            // 0x3 what they must be
    unsigned char kind;             // 0x4 when it may play:2, slots:6
    unsigned char numVars;          // 0x5
    unsigned char varOffset;        // 0x6 words
    unsigned char unk_07;
    unsigned char slotOffsets[1];   // 0x8 words from the phrase to an SPCHSLOT
} SPCHPHRASE;

#define SPCHPHRASE_NUMSLOTS(phrase) ((phrase)->kind >> 2)
#define SPCHPHRASE_SLOT(phrase, i) ((SPCHSLOT *)((int *)(phrase) + (phrase)->slotOffsets[i]))
// Two spellings of where the slots' variables are; which one is the match's business.
#define SPCHPHRASE_VARS(phrase) \
    ((int *)((unsigned char *)(phrase) + ((((phrase)->kind >> 2) + 3 & 0x7C) + 8) + (phrase)->varOffset * 4))
#define SPCHPHRASE_VARS2(phrase) \
    ((int *)((unsigned char *)(phrase) + ((((phrase)->kind >> 2) + 3 & 0xFFFFFFFC) + 8) \
             + ((phrase)->varOffset * 4 + 3 & 0xFFFFFFFC)))

typedef struct SPCHSLOT {
    unsigned short tableId;         // 0x00
    unsigned char argIndex;         // 0x02
    unsigned char tableBy;          // 0x03 kSPCHTABLEBY_*
    signed char numTests;           // 0x04 a test a column
    char unk_05[3];
    unsigned char test[8];          // 0x08 kSPCHTEST_*
    unsigned char var[4];           // 0x10 for BIND and BOUND
    unsigned int accept[4];         // 0x14 a bit for each tag that is fine
} SPCHSLOT;

enum {
    kSPCHTABLEBY_ID = 0,
    kSPCHTABLEBY_ARG = 1,           // the argument is the table's subId
    kSPCHTABLEBY_ENTRY = 2          // the argument is the entry of the table
};
enum {
    kSPCHTEST_NONE = 0,             // more: the tag must be of that argument
    kSPCHTEST_BIND = 0xFE,          // the variable becomes the tag
    kSPCHTEST_BOUND = 0xFF          // the tag must be the variable's
};
#define kSPCHVAR_PHRASE 0x80        // of the phrase; else of the bank (SPCHBANK_USAGE)
#define kSPCHVAR_NONE 0xFF

// What a slot may play, and does.
typedef struct SPCHSELECTION {
    short table;                    // 0x0 of SPCHI_tableSlots; -1: none
    short entry;                    // 0x2 of the table; -1: any
    unsigned char start;            // 0x4 its rows in SPCHSELECTIONSET::rows
    unsigned char len;              // 0x5
    unsigned char cur;              // 0x6 the one that plays
    unsigned char done;             // 0x7
} SPCHSELECTION;

typedef struct SPCHSELECTIONSET {
    SPCHSELECTION slots[kSPCH_MAXSLOTS];
    unsigned char numSlots;
    unsigned char numRows;
    unsigned char rows[200];
} SPCHSELECTIONSET;

typedef struct SPCHPLAYLINE {
    short table;                    // 0x0
    short entry;                    // 0x2
    unsigned short row;             // 0x4
    short unk_06;
} SPCHPLAYLINE;

typedef struct SPCHPLAYPHRASE {
    SPCHEVENT* event;               // 0x00
    SPCHPHRASE* phrase;             // 0x04
    unsigned char variant;          // 0x08
    unsigned char used;             // 0x09
    unsigned char unk_0A;
    unsigned char unk_0B;
    SPCHARGS args;                  // 0x0C
} SPCHPLAYPHRASE;

typedef struct SPCHPLAYLIST {
    int channel;                    // 0x000 -1: empty
    int phraseCount;                // 0x004
    int lineCount;                  // 0x008
    SPCHPLAYLINE lines[kSPCH_MAXPLAYLINES]; // 0x00C
    SPCHPLAYPHRASE phrases[kSPCH_MAXPHRASES]; // 0x18C
} SPCHPLAYLIST;

CHECK_SIZE(SPCHPLAYLIST, 0x46C);

// The game's functions; 0: none. value: the request's argument.
typedef struct SPCHHOOKS {
    int (*play)(SPCHLINE* line);    // 0x00
    int (*askTag)(SPCHKEY* key, int tagId, int value, int bankSubId); // 0x04 0: no, more: yes, less: don't know
    void (*reportTag)(SPCHKEY* key, int tagId, int value, int bankSubId); // 0x08 what a line that plays says
    int (*approve)(SPCHKEY* key);   // 0x0C 1: the request may play
    int (*retry)(int tries, SPCHARGS* args); // 0x10 nothing fits: may change the arguments; more than 0: go on asking
    int unk_14;
} SPCHHOOKS;

typedef struct SPCHPICK {
    unsigned short value;
    unsigned short key;             // SPCHI_random's
} SPCHPICK;

extern SPCHBANKSLOT SPCHI_bankSlots[kSPCH_MAXBANKS];
extern SPCHTABLE** SPCHI_tableSlots;
extern int SPCHI_tableSlotCount;
extern SPCHREQSTATE SPCHI_requestState;
extern SPCHCHANNEL SPCHI_channelLines[kSPCH_MAXCHANNELS];
extern int SPCHI_channelModes[kSPCH_MAXCHANNELS];
extern SPCHPLAYLIST SPCHI_playListState;
extern SPCHHOOKS SPCHI_hooks;
extern SPCHCALLBACKS SPCHI_callbackBlock;
extern SPCHPICK SPCHI_randomHistory[32];
extern int SPCHI_randomHistoryPos;
extern unsigned int SPCHI_randomState[6];
extern unsigned int SPCHI_weightScaleTable[8];
extern int SPCHI_seed;
extern int SPCHI_bufferSize;        // what a phrase may be long, in bytes of sound; lengths are percent of it
extern int SPCHI_clockOffset;
extern int SPCHI_dropPlayedRowsFlag;
extern int SPCHI_initMagic;
extern int SPCHI_inUpdateFlag;

int SPCHI_registerBank(void* data, unsigned int key);
void SPCHI_clearBanks(void);
void SPCHI_getBankIds(void* data, int* bankIdOut, int* subIdOut);
int SPCHI_findBankSlot(SPCHKEY* speechKey, SPCHBANKSLOT** slotOut);
int SPCHI_getBankRegKey(SPCHKEY* speechKey, int* regKeyOut);
unsigned short SPCHI_getBankLengthLimit(SPCHKEY* speechKey);
int SPCHI_getBankSubId(SPCHKEY* speechKey, int* subIdOut);
int SPCHI_getBankUsage(SPCHKEY* speechKey, unsigned char** usageOut);
SPCHEVENT* SPCHI_findBankEntry(SPCHKEY* speechKey);

void SPCHI_clearTableList(void);
void SPCHI_resetTableList(void);
int SPCHI_findTableById(unsigned short tableId);
int SPCHI_findTableBySubId(unsigned short tableId, unsigned short subId);
int SPCHI_isTableEntryInRange(int slot, unsigned int entryIndex);
void SPCHI_markRandomSubset(SPCHTABLE* table);
void SPCHI_clearRandomSubset(SPCHTABLE* table);
int SPCHI_getHistoryRecency(SPCHTABLE* table, int row);
void SPCHI_recordHistory(SPCHTABLE* table, int row);
int SPCHI_readRow(SPCHTABLE* table, int row, SPCHROWINFO* info);
int SPCHI_isRowAllowed(SPCHSELECTION* slot, SPCHTABLE* table, int row);

void SPCHI_resetRequests(void);
void SPCHI_resetChannelLines(void);
int SPCHI_queueRequest(SPCHARGS* args);
int SPCHI_pickRequest(SPCHIDLIST* list, int channel);
int SPCHI_pickNextRequest(int channel);
void SPCHI_freeRequest(unsigned int request);
void SPCHI_pruneChannelQueue(int request);
int SPCHI_buildRequest(int request);
int SPCHI_buildPhrase(SPCHARGS* args);

int SPCHI_matchFlags(unsigned char flags, unsigned char ignoreMask, SPCHPHRASE* phrase);
int SPCHI_meetsConditions(SPCHPHRASE* phrase, SPCHSLOT* slot, SPCHARGS* args, unsigned char* tags);
int SPCHI_findCandidates(SPCHSELECTIONSET* set, SPCHPHRASE* phrase, SPCHSELECTION* selection, SPCHSLOT* slot,
                         SPCHARG* args);
int SPCHI_checkVariables(SPCHSELECTIONSET* set, SPCHPHRASE* phrase);
int SPCHI_findFittingCombination(SPCHPHRASE* phrase, SPCHSELECTIONSET* set, int maxPercent);

int SPCHI_hasPlayList(int channel);
int SPCHI_playList(int channel);
void SPCHI_resetPlayList(void);
int SPCHI_sendPhraseLines(SPCHPHRASE* phrase, SPCHKEY* key, int firstLine);
int SPCHI_askTagConditions(SPCHKEY* speechKey, SPCHEVENT* event, int* args, unsigned char* unknownMask);
int SPCHI_getTagId(SPCHEVENT* event, unsigned int index);
void SPCHI_reportEventTags(SPCHKEY* key, SPCHEVENT* event, int variant, int* args);

int SPCHI_getClock(void);
void SPCHI_seedRandom(int seed);
unsigned int SPCHI_nextRandom(void);
int SPCHI_random(int range, int key);

#endif // EALIB_SPCHI_H
