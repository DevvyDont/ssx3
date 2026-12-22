// pc/ctm/record.h: the career file, an online career's ten records in and out of a server session (round K1;
// docs/online/CTM3_TECH.md 6.2, "The career file"). Host build only; no game header: the records are bytes here.
#ifndef PC_CTM_RECORD_H
#define PC_CTM_RECORD_H

#include "ctm.h"

#ifdef __cplusplus
extern "C" {
#endif

enum {
    kPcCtmFileHeader = 0x80,        ///< the career file's header (below)
    kPcCtmFileFormat = 1,           ///< the records' layout: the retail cBECharProfileDB (0xF88, CHECK_SIZE-guarded)
    kPcCtmExtMax = 1024,            ///< the PC-only state after the records ("key value" lines, ASCII)
    kPcCtmCareerBytes = kPcCtmRecords * kPcCtmRecordBytes,     ///< 39,760
    kPcCtmFileMax = kPcCtmFileHeader + kPcCtmCareerBytes + kPcCtmExtMax
};

/** The career file's kind (header 0x1C). */
enum PcCtmKind {
    kPcCtmKindCareer = 0,           ///< a career: what the hub stores and names in a descriptor (or a new one)
    kPcCtmKindCommit = 1,           ///< a segment's commit at a commit tick (every few minutes)
    kPcCtmKindEnd = 2,              ///< a segment's last commit, at its end
    kPcCtmKindShopFile = 3          ///< round K6: a shop job's result (pc/ctm/shop.h kPcCtmKindShop), its base the order's
};

/**
 * One career (CTM3_TECH.md 6.1: the hub's careers row): the ten character records with each +0x288 zeroed, the
 * PC-only ext text, and their hash. The career file (little-endian, every field 4-byte aligned):
 *   0x00  char[8]   "SSX3CAR1"
 *   0x08  u32       the header's size, 0x80
 *   0x0C  u32       the records' format, 1 (the retail layout)
 *   0x10  u32       records, 10
 *   0x14  u32       a record's size, 0xF88
 *   0x18  u32       the ext's size (0 .. 1024)
 *   0x1C  u32       the kind (PcCtmKind)
 *   0x20  u32       a commit's number in its segment (1, 2, ...; the end's is the last); 0 for a career
 *   0x24  i32       a commit's race tick; -1 for a career
 *   0x28  i32       a commit's human slot; -1 for a career
 *   0x2C  i32       a commit's character (the one the segment rode); -1 for a career
 *   0x30  u8[32]    a commit's base: the hash of the career the segment started from (the hub's hash_before); 0s
 *   0x50  u8[32]    the hash: SHA-256 of the records then the ext (what a descriptor's career_rec names)
 *   0x70  u32       a commit's segment seed (the descriptor's seed); 0 for a career
 *   0x74  u8[12]    zero
 *   0x80  10 x 0xF88 the records, character 0 (Moby) .. 9 (Viggo), each +0x288 (mpBoltsMap) zero
 *   then  ext       "key value\n" lines, ASCII 32-126, keys in order, no duplicates
 * A commit's records and ext form a career: its hash is the career's next hash.
 */
typedef struct PcCtmCareer {
    unsigned char records[kPcCtmRecords][kPcCtmRecordBytes] __attribute__((aligned(16)));
    char ext[kPcCtmExtMax + 1];     ///< NUL-terminated
    int extSize;
    unsigned char hash[kPcCtmHashBytes];
} PcCtmCareer;

/** A commit's header fields (PcCtmFileWrite). */
typedef struct PcCtmCommitInfo {
    int kind;                       ///< PcCtmKind
    unsigned int seq;
    int tick, slot, character;
    unsigned int seed;
    unsigned char base[kPcCtmHashBytes];
} PcCtmCommitInfo;

/** SHA-256 of @p n bytes at @p p into @p out (FIPS 180-4; integer only). */
void PcCtmSha256(const void* p, unsigned int n, unsigned char out[kPcCtmHashBytes]);
/** @p c's hash (records then ext) into c->hash. */
void PcCtmCareerHash(PcCtmCareer* c);
/** @p h as 64 lowercase hex digits and a NUL (@p out: 65 bytes). */
void PcCtmHex(const unsigned char h[kPcCtmHashBytes], char* out);
/** 64 hex digits at @p s into @p h. @return 1, or 0 when malformed */
int PcCtmUnhex(const char* s, unsigned char h[kPcCtmHashBytes]);

/**
 * Parses a career file of @p n bytes into @p c, checking its header, its ext's text, every record's +0x288 (zero) and
 * its hash. @p info, if not null, gets the commit fields. @return 1, or 0 with @p err set
 */
int PcCtmFileParse(const unsigned char* file, unsigned int n, PcCtmCareer* c, PcCtmCommitInfo* info, char* err,
                   int errSize);
/** Builds @p c's career file with @p info's header fields (null: a career's) in @p out. @return its size */
unsigned int PcCtmFileBuild(const PcCtmCareer* c, const PcCtmCommitInfo* info, unsigned char out[kPcCtmFileMax]);

/**
 * Round K18 (CTM3_DESIGN.md 2.2 B; CTM3_TECH.md 6.1): one career per account. A record's bytes are the account's (the
 * wallet, the medals and bests, the peaks, the collectibles, the Big Challenges, the awards, the messages: the same in
 * all ten records of a career) or its rider's own (the attributes, the gear, the uber tricks, the difficulty and the
 * relations): PcCtmAccountRange lists the account's. The simulation rides the game's record as it is; the commits and
 * the shop job put the ridden record's account part into the other nine (PcCtmAccountShare) before the career's hash,
 * so whichever rider rides next finds it. @return range @p i's size with its start in *@p at, or 0 past the last
 */
int PcCtmAccountRange(int i, int* at);
/** Round K18: record @p character's account part into @p c's other nine records (the hash is the caller's to redo). */
void PcCtmAccountShare(PcCtmCareer* c, int character);

/**
 * Round K18b: the medals each rider won its item for (gear that can only be won is the rider's who wins it): the ext's
 * "items_won", ten hex masks in the characters' order, a bit per score type (0-25, cBELibrary_getScoreType: an event of
 * the career), set by that rider's first gold or platinum there. Absent: none. @return @p character's mask
 */
unsigned int PcCtmItemsWon(const PcCtmCareer* c, int character);
/** Sets @p character's mask in @p c's ext (nothing written while every rider's is 0). @return 1, or 0: ext full */
int PcCtmItemsWonSet(PcCtmCareer* c, int character, unsigned int mask);

/** The value of ext key @p key in @p c (null when absent), its length in *@p len. */
const char* PcCtmExtGet(const PcCtmCareer* c, const char* key, int* len);
/** Sets ext key @p key to @p value in @p c, keeping the lines in key order. @return 1, or 0 when it would not fit */
int PcCtmExtSet(PcCtmCareer* c, const char* key, const char* value);

#ifdef __cplusplus
}
#endif

#endif /* PC_CTM_RECORD_H */
