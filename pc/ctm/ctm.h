// pc/ctm/ctm.h: online Conquer the Mountain, a career segment (round K1; docs/online/CTM3_TECH.md 6, 8.1, 11).
// Host build only. Everything is behind the race descriptor's "career 1" (pc/net/race.cpp): inert without it.
#ifndef PC_CTM_CTM_H
#define PC_CTM_CTM_H

#ifdef __cplusplus
extern "C" {
#endif

enum {
    kPcCtmSlots = 6,                ///< the descriptor's slots (pc/net/race.h kPcRaceSlots)
    kPcCtmHashBytes = 32,           ///< a career's hash: SHA-256 of its records and ext (career file 0x50)
    kPcCtmRecords = 10,             ///< a career's character records (cBECharProfileDB, one per character)
    kPcCtmRecordBytes = 0xF88,      ///< sizeof(cBECharProfileDB): the retail layout (include/be/bedbprofile.h)
    kPcCtmBoltsMapAt = 0x288,       ///< cBECharProfileDB::mpBoltsMap, a host pointer: zero in every career file
    kPcCtmCommitDefault = 18000,    ///< ticks between a world segment's commits: 5 minutes (CTM3_TECH.md 4.3)
    kPcCtmCommitMin = 60            ///< the shortest "career_commit" (a test's; one second)
};

/**
 * A descriptor's career lines (round K1; absent: all 0, a race as before). Text, written only when on:
 *   career 1                     a career segment: the humans ride their online careers (CTM3_TECH.md 5.2)
 *   career 2                     round K9: a co-op world segment, two humans, each on their own career, with
 *                                shared credit (CTM3_TECH.md 11: either one's collectible counts for both careers)
 *   career_rec <slot> <hex64>    that human's career, named by its hash (the career file's, 0x50; one per human)
 *   career_commit <ticks>        a world segment's commit interval (60 or more; absent: kPcCtmCommitDefault)
 *   career_podium 1              round COFLOW: a co-op Freestyle event's two podium riders are the sheet's first duo
 *                                (pc/ctm/event_trick.cpp; absent: the game's own two, as every kept log before it)
 */
typedef struct PcCtmDesc {
    int on;                                         ///< "career 1" (2: round K9's co-op world, two careers)
    unsigned int recSet;                            ///< a bit per slot with a career_rec line
    unsigned char rec[kPcCtmSlots][kPcCtmHashBytes];    ///< each human's career hash
    int commitTicks;                                ///< career_commit (0: the default)
    int skipCmd, skipLocation;                      ///< round K6: career_skip_station <cmd> <location> (cmd 0: none)
    int podiumPair;                                 ///< round COFLOW: career_podium
} PcCtmDesc;

struct PcRaceDesc;
struct cGame;

/**
 * A descriptor key (pc/net/race.cpp PcRaceParse): "career", "career_rec" or "career_commit" into @p c.
 * @return 1 parsed, 0 a bad value, -1 not a career key
 */
int PcCtmParseKey(const char* key, const char* value, PcCtmDesc* c);
/** Appends @p c's lines (none when off) to @p buf at @p n (PcRaceFormat). @return the new length */
int PcCtmFormat(const PcCtmDesc* c, char* buf, int size, int n);
/** A descriptor's career rules (PcRaceParse, after the rest): @return 1 when fine (or off), 0 with @p err set */
int PcCtmCheck(const struct PcRaceDesc* d, char* err, int errSize);

/**
 * The race's submit (pc/net/race.cpp Submit), right after the boot's profiles are copied in, before the looks, the
 * uber tricks and the attributes: with "career 1" each human's career file is read (SSX3_CAREER_DIR/<hash>.ssx3car),
 * checked and pinned into its profile (0: the solo career; profile 1 comes with co-op, round K9); the reward stream
 * is seeded. A career that cannot be pinned stops the process (no other career may ride in its place). Without
 * "career 1": the module is off for this race.
 */
void PcCtmLoad(const struct PcRaceDesc* d);
/** 1 while a career segment's records are pinned (from PcCtmLoad to PcCtmSegmentEnd), else 0. */
int PcCtmOn(void);
/** Round K9: 1 while a co-op world segment ("career 2": two humans, two careers in profiles 0 and 1) runs, else 0. */
int PcCtmCoop(void);
/** Round K9: career @p p's (0, 1) human slot and character while pinned; -1 when none. */
int PcCtmCareerSlot(int p);
int PcCtmCareerCharacter(int p);
/** tick_end (pc/hooks.cpp; re-simulated ticks too): a commit tick's commit (CTM3_TECH.md 8.1). */
void PcCtmTickEnd(struct cGame* game);
/**
 * The segment's end (pc/net/race.cpp UnpinProfiles, before the player's own profiles come back): the last commit at
 * the last simulated tick, then the module is off. Once per segment; nothing without one.
 */
void PcCtmSegmentEnd(const char* why);
/** The career page of the rollback set (the reward streams, the commit schedule); empty when off. */
void PcCtmRollRange(unsigned int* lo, unsigned int* hi);
/** The state hash's career word (pc/net/statehash.cpp, the clock group): 0 when off (no change to any race). */
unsigned int PcCtmSimHash(void);
/**
 * Round K3, the input log's careers (CTM3_TECH.md 7.3, pc/net/inputlog.h version 3): slot @p slot's career file as
 * the segment pinned it (the bytes as read), in @p data. @return its size, or 0 (no career pinned in that slot)
 */
int PcCtmCareerFile(int slot, const unsigned char** data);
/**
 * Round K3: a re-run's career (SSX3_NET_REPLAY: the log's bytes, pc/net/netgame.cpp ReplayOpen) for slot @p slot,
 * kept (copied) for the segment's load, which takes it in place of SSX3_CAREER_DIR's file (its hash still the
 * descriptor's). @return 1, or 0 (too large)
 */
int PcCtmProvide(int slot, const unsigned char* data, int size);
/**
 * Round K4: 1 when the ridden record (profile 0's career character) may travel to @p location (0-21): its peak open
 * (Peak 2 and 3: the record's peak passes); else 0 with @p why. A Transport's check (pc/ctm/world.cpp).
 */
int PcCtmTravelOk(int location, char* why, int size);
/**
 * Round K4, the hub's new career (CTM3_TECH.md 3.3: the server makes it from the box's disc): with
 * SSX3_CTM_NEW_CAREER=FILE the boot's profile 0 (pc/net/race.cpp PinBootProfiles: the game's own init and starting
 * gear) is written to FILE as a career (kind 0), the line "[ctm] new career <hash> file <path>" and each location's
 * totals (collectibles, Big Challenges, its peak: the completion's denominators, read from the game's tables) are
 * logged, and the process exits (0, or 3 when the file could not be written). Nothing without the variable.
 * @param profile0 the boot's profile 0 (ten records as copied)
 */
void PcCtmBootJob(const unsigned char* profile0);
/**
 * Round K4 (pc/net/netgame.cpp's server open: the session's holdAbsent): 1 for a solo career segment, whose absent human
 * holds the world instead of the server's bot riding the career (pc/ctm/world.h PcCtmDropHold); 0 for any other race
 * (round CTMDROP1: a co-op career's too: the partner rides on, the bot rides the absent one's rider),
 * or with SSX3_CTM_DROP_BOT=1 (tests: the bot rides on, as K3's tests had it).
 */
int PcCtmHoldsAbsent(const struct PcRaceDesc* d);
/**
 * Round K12 (a co-op rider's park, pc/ctm/world.cpp; in a simulated tick): the next commit at this tick's end (the
 * parked rider's progress to here). @return that commit's number
 */
unsigned int PcCtmCommitNow(void);
/** Round K4: a career world segment's descriptor start point (its "start": -1 the game's, -2 a course's bottom). */
int PcCtmStartPoint(void);
/**
 * Round K6 (pc/net/freeride.cpp, a world's station command): 1 when this station command passes without a boundary:
 * the descriptor's career_skip_station names it (the rider rode on from that station's menu: the hub's Continue) and
 * it is rider @p rider's first such command of the segment, before race tick kPcCtmStationSkipTicks. Simulation state (the rollback's).
 */
int PcCtmStationSkip(int rider, int cmd, int location);
enum { kPcCtmStationSkipTicks = 1800 };
/**
 * Round K6: career @p c's ten records into profile @p p (0-2) as a segment pins them (each record's bolt map pointer
 * kept, its visible flags restored), refused when a record does not fit this disc's records there (another disc or
 * build). @return 1, or 0 with @p err set
 */
int PcCtmPinRecords(int p, const struct PcCtmCareer* c, char* err, int errSize);
/** Round K5: profile @p profile's record of character @p character (0xF88 bytes) while a segment's careers are
 *  pinned (the career menus and the loading card read the online record there), else 0. */
const unsigned char* PcCtmRecordNow(int profile, int character);
/**
 * Round LODGE1 (CTM3_TECH.md 5.6): a co-op rider back from its lodge rides on in the running segment on the career the
 * lodge left it (gear, attributes, uber tricks, money). PcCtmSwapGive keeps the career file @p data as rider @p p's
 * (0, 1) @p ver th visit's (1 ..; the same one told again: fine), its hash and its fit to this disc checked as at a
 * segment's start. @return 1, or 0 with @p err set
 */
enum { kPcCtmSwaps = 16 };
int PcCtmSwapGive(int p, int ver, const unsigned char* data, unsigned int size, char* err, int errSize);
/** The visits' careers kept for rider @p p, and the one it rides at this tick (0: the segment's start's). */
int PcCtmSwapCount(int p);
int PcCtmSwapNow(int p);
/** Visit @p ver 's career of rider @p p as a career file in @p out (kPcCtmFileMax). @return its size, 0 none */
unsigned int PcCtmSwapFile(int p, int ver, unsigned char* out);
/** That career (0: the one its segment started on), 0 none. */
const struct PcCtmCareer* PcCtmSwapCareer(int p, int ver);
/** The segment's commits so far (simulation; the unpark's line for the hub). */
unsigned int PcCtmCommitsNow(void);
/** Rider @p p rides visit @p ver 's career from this tick's end (simulation: every machine at the unpark's tick; a
 *  re-run again). A parked rider's record earned nothing meanwhile: nothing is lost. @return 1 changed */
unsigned int PcCtmSwapApply(int p, int ver);
/** Round K5 (a test): SSX3_CTM_SAVE_TEST's dump number @p n of the game's own saves (@p why: where). @return 1 */
int PcCtmSaveDump(int n, const char* why);

#ifdef __cplusplus
}
#endif

#endif /* PC_CTM_CTM_H */
