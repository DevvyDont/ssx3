/**
 * @file inputlog.h
 * @brief The race's input log (round L4, fork issue #20; docs/online/LEADERBOARDS.md section 12): every confirmed
 *        frame of a race as the race server closed it, with what a re-simulation needs to reproduce the race: the
 *        descriptor (the player names blanked), the build, the data and tables hashes, the epoch, the heats' first
 *        ticks, the host's end, each finish crossing and the server's state hashes. Slots only: no name, account,
 *        Discord id or address. The race server writes it into its runs/ folder (SSX3_NET_INPUT_LOG); the hub keeps the
 *        logs of top-10 runs; the race server re-runs one offline (SSX3_NET_REPLAY, tools/online/inputlog_check.py).
 *
 * The file: a text header, one "key value..." line each, ended by a line "." and followed by the payload (the
 * descriptor's text, the frames' encoding, the state hashes, then (version 2) the motion hashes: 8 bytes each,
 * little-endian, 0 for a tick not hashed):
 *
 *     ssx3inputlog 2                 (3: with careers)
 *     build <SSX3_BUILD_REV>         build_id <8 hex>       data <8 hex>      tables <8 hex>     epoch <id | ->
 *     slots <human slots>            ticks <frames: race ticks 0 .. N - 1>
 *     heats <N> <first tick of heat 1> ...                  end <closed tick> <end tick>  (-1 -1: no host's end)
 *     finish <heat> <slot> <race tick> <1: the bot drove it>   (one line per crossing, in order)
 *     hash_every <ticks>   hashes <count>   hash_version <state> <motion>   motion <count>
 *     career <slot> <bytes> <coded bytes>                 (version 3: one line per career, in slot order)
 *     test <NAME=value> ...          (only a log ridden with test knobs: round K14b, below)
 *     desc <bytes>   frames <bytes>   sum <FNV-1a 64 of the payload, 16 hex>
 *
 * Version 3 (round K3, docs/online/CTM3_TECH.md 5.2, 7.3): an online career segment's careers, the career files
 * (pc/ctm/record.h) its humans rode, each run-length coded as the frames are (the token scheme below, over its bytes),
 * after the motion hashes in the payload, so a re-run needs no career file (SSX3_NET_REPLAY). Written only for a log
 * with careers (every other race's stays version 2); a reader takes 1 to 3.
 *
 * Version 2 (round RP1, docs/online/REPLAYS.md 3.1): beside each state hash a motion hash (the riders' pos and vel
 * groups only, pc/net/statehash.h kMotionHashVersion), after the state hashes in the payload, and the definitions'
 * versions (hash_version): a later build whose state hash differs where the motion hash matches changed the hash, not
 * the race. A reader takes version 1 too (no motion hashes, hash_version 0 0).
 *
 * The test line (round K14b): the test switches set on the race server that change the simulation and are in neither
 * the descriptor nor the frames (SSX3_CTM_TEST_SCORES holds a rider's points, say: pc/net/netgame.cpp kTestKnobs). A
 * re-run without them rides another race, so inputlog_check.py refuses such a log unless it is told to set them. No
 * version of its own: a reader ignores a line it doesn't know.
 *
 * The frames' encoding: the slots' columns one after another (slot 0's flags byte over every tick, then its pad's 24
 * values, then slot 1's ...), run-length coded: a token n (LEB128) is followed by one byte repeated n >> 1 times when
 * n is odd, else by n >> 1 literal bytes. A 3-minute 6-rider race (10,800 ticks, 1.6 MB raw) is tens of KB.
 */
#ifndef PC_NET_INPUTLOG_H
#define PC_NET_INPUTLOG_H

#include <stdint.h>

#include "protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

enum {
    kPcInputLogVersion = 3,     ///< the newest version (round K3: careers); the writer writes 2 for a log without
                                ///< careers, so a race's log reads as before
    kPcInputLogCareerMax = 65536,   ///< a career file's largest size a log takes (pc/ctm/record.h kPcCtmFileMax: less)
    kPcInputLogOldest = 1,      ///< the oldest version a reader takes (round L4's: no motion hashes)
    kPcInputLogHeats = 8,       ///< heats a log can hold (a match has 1-3)
    kPcInputLogFinish = 64,     ///< finish crossings a log can hold (6 slots x 3 heats, and a rejoin's)
    kPcInputLogColumns = 1 + kNetButtons    ///< a slot's bytes per tick: its flags, then its pad
};

/** One finish crossing as the race server logged it ("slot S crossed the finish line at race tick T"; since round DR2
 *  also "slot S ran out of time at race tick T": its event ended with its rider out, pc/net/leaver.cpp). */
typedef struct PcInputLogFinish {
    int heat, slot, tick, bot;
} PcInputLogFinish;

/** A race's input log, in memory. */
typedef struct PcInputLog {
    int version;                ///< the file's version (read; the writer writes kPcInputLogVersion, or 1 when 1 is
                                ///< asked with no motion hashes: the self test's old file)
    char build[80];             ///< the race server's SSX3_BUILD_REV
    uint32_t buildId;           ///< its build id (the connects' check)
    uint32_t dataHash;          ///< the simulation's disc data (pc/net/datahash.cpp)
    uint32_t tablesHash;        ///< the race tables (PcRaceTablesHash)
    char epoch[40];             ///< the records' epoch the hub gave the race (SSX3_NET_EPOCH); "-" none
    int slots;                  ///< human slots (the frames' slots 0 .. slots - 1)
    int ticks;                  ///< frames: race ticks 0 .. ticks - 1
    int heats;                  ///< heats started
    int heatFirst[kPcInputLogHeats];    ///< each heat's first race tick
    int endClosed, endTick;     ///< the host's end: after closing tick endClosed, the match ends at endTick (-1: at
                                ///< once, between heats); -1 -1: none
    int numFinish;
    PcInputLogFinish finish[kPcInputLogFinish];
    int hashEvery;              ///< kNetHashEvery
    int numHashes;              ///< hashes[k]: the state hash of race tick k * hashEvery (0: not hashed)
    uint64_t* hashes;
    int hashVersion;            ///< round RP1: the state hash's definition (pc/net/statehash.h; 0: version 1's log)
    int motionVersion;          ///< and the motion hash's (0: none)
    uint64_t* motion;           ///< round RP1: motion[k] the motion hash of race tick k * hashEvery (numHashes of
                                ///< them, 0 where not hashed; null: none, a version 1 log)
    char* desc;                 ///< the descriptor's text (NUL-terminated), the player names blank
    int descLen;
    PcNetFrameRec* frames;      ///< ticks frames (tick, flags and pads of slots 0 .. slots - 1)
    int numCareers;             ///< round K3 (version 3): careers in the log (0: none, versions 1-2)
    int careerSlot[kNetMaxSlots];       ///< each career's human slot
    int careerLen[kNetMaxSlots];        ///< and its file's size
    unsigned char* career[kNetMaxSlots];    ///< its file's bytes (read: allocated; written: the caller's)
    char test[240];             ///< round K14b: the test knobs the race rode with, "NAME=value ..." ("": none)
} PcInputLog;

/**
 * Writes @p log to @p path: into "<path>.tmp", then renamed over @p path (a reader never sees half a file).
 * @param bytes receives the file's size (may be null)
 * @return 1, or 0 with @p err set
 */
int PcInputLogWrite(const char* path, const PcInputLog* log, long* bytes, char* err, int errSize);

/**
 * Reads @p path into @p log (its arrays allocated: PcInputLogFree). A file whose payload's sum or sizes do not hold
 * is refused (damaged, or changed after the race server wrote it).
 * @return 1, or 0 with @p err set (and nothing allocated)
 */
int PcInputLogRead(const char* path, PcInputLog* log, char* err, int errSize);

/** Frees what PcInputLogRead allocated, and clears @p log. */
void PcInputLogFree(PcInputLog* log);

/**
 * The frames' encoding (the header's "frames"): @p ticks frames of @p slots slots into @p out (null: the size only).
 * @return the encoding's size in bytes
 */
long PcInputLogEncode(const PcNetFrameRec* frames, int ticks, int slots, unsigned char* out);

/**
 * Decodes @p n bytes of an encoding into @p ticks frames of @p slots slots (each frame's tick set; other slots 0).
 * @return 1, or 0 when the bytes are not exactly an encoding of that many frames
 */
int PcInputLogDecode(const unsigned char* in, long n, int ticks, int slots, PcNetFrameRec* frames);

/**
 * Round K3: @p n bytes run-length coded with the frames' tokens into @p out (null: the size only). @return the size
 */
long PcInputLogEncodeBytes(const unsigned char* in, long n, unsigned char* out);
/** Round K3: decodes @p n coded bytes into exactly @p want bytes at @p out. @return 1, or 0 when they are not that */
int PcInputLogDecodeBytes(const unsigned char* in, long n, unsigned char* out, long want);
/** FNV-1a 64 of @p n bytes, continued from @p h (start: 14695981039346656037). */
uint64_t PcInputLogFnv64(const void* data, long n, uint64_t h);

/**
 * Blanks the player names of descriptor text @p desc into @p out (@p size bytes): every slot line's name field to
 * zeros and every "name <slot> <text>" line left out; the rest as it was, line for line. @return 1, or 0 when it
 * does not fit
 */
int PcInputLogBlankNames(const char* desc, char* out, int size);

#ifdef __cplusplus
}
#endif

#endif  // PC_NET_INPUTLOG_H
