// pc/record/inputrecord.cpp: the per-tick input recorder (round N0d, docs/online/INPUT_STATS.md). Host build only.
//
// With the setting input_record = 1 (SSX3_INPUT_RECORD=1; off by default) every simulation tick of a race writes the
// human riders' pads exactly as that tick's cAI::update reads them: the 24 values of each player's cInputPad (the
// values cInputSync samples and sends online, main/inputsync.h), with the AI tick, the race clock and the AI state.
// One file per race (a restart starts a new one) in the save folder's input_records/ (SaveFsRoot); the AI tick
// restarts at the countdown within a file (cAI::commonInit), so a reader splits runs where it does not follow on.
// The online design (docs/online/DESIGN.md §4.4) uses them to measure how often a remote rider's input changes, so
// how often rollback would mispredict: tools/online/input_stats.py reads them.
//
// The recorder only reads the game's state: it never calls game code, allocates nothing from the game's heap and
// reads no EE clock (a lockstep run stays the same), so the race is the same with it on or off (the classic gate).
// It changes nothing in the game, so it reads its key with PlatSetting, not PcSettingOr (pc/README.md "Classic":
// features with no effect on the game are exempt) and still records with classic = 1. Its state is host data outside
// the game's: once online rollback (N0a) re-simulates ticks through this hook, it must record confirmed ticks only.
//
// The file (little-endian; version 1):
//   header, 64 bytes: "SSX3INP1", u16 version 1, u16 header size 64, u8 players recorded (1-2), u8 values per pad
//     (24), u8 flags (bit 0: the pad input came from SSX3_PAD_SCRIPT, a bot; bit 1: SSX3_LOCKSTEP), u8 0,
//     s32 location (cBERaceDB::iLocationIdx: 0 ARA1 Snow Jam ...), s32 game event (eBEGameEvent), s32 game mode,
//     s32 game path, s32 humans, s32 the first record's AI tick, u32 start time (seconds since 1970, UTC),
//     char build[16] (the fork commit, HostBuildCommit), 4 bytes 0;
//   then one record per tick and player: u32 AI tick, s32 race tick (cAI::EventTimerTick), u8 player, u8 AI state
//     (cAI::CurrentAIState: 2 free ride, 3 pre-race, 4 countdown, 5 race, 6 end of race), u8 flags (bit 0: the
//     rider is past the finish line), u8 0, u32 mask (bit k: value k differs from this player's previous record; the
//     first record compares with all zeros), then a float32 per set bit, in value order.
#include <stdio.h>
#include <string.h>
#include <time.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "be/beintnewrace.h"
#include "input/input.h"
#include "input/inputpad.h"
#include "main/game.h"

#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/savefs.h"
#include "../../host/plat/settings.h"
#include "recordenv.h"

extern cBERaceDB cBELibrary_raceDB;     // the race being run (cBENewRaceInterface::submit copies newRace into it)

namespace {

enum {
    kValues = 24,                       // cInputPad::Buttons (MaxButtons), cInputSync_PadSample::Buttons
    kMaxPlayers = 2,                    // cAI::Players
    kHeaderSize = 64,
    kBufSize = 64 * 1024,               // records waiting for the file
    kFlushBytes = 48 * 1024,            // write them out at this much ...
    kFlushTicks = 600,                  // ... or every 10 s of ticks, or when the AI state changes
};

/** The location codes (eBELocationID, be/beintnewrace.h), for the file names. */
const char* const kLocationCodes[] = {"ARA1", "BRA2", "CRA3", "DRA4", "ERA5", "ASS1", "DSS2", "ESS3",
                                      "ABA1", "CBA2", "EBA3", "BHP1", "CHP2", "EHP3", "ABC1", "DBC2",
                                      "EBC3", "HUBA", "HUBB", "HUBC", "HUBD", "HUBE", "DBG"};

/** The recorder's state: all zero at start (so it lives in .bss, the buffer included). */
struct Recorder {
    FILE* file;
    char path[kSaveFsPathMax];
    unsigned char buf[kBufSize];
    unsigned int len;                   // bytes in buf (whole records only: the exit handler may write them)
    const cAI* ai;                      // the race being recorded
    int lastAITick;
    int lastState;
    int ticksSinceFlush;
    float prev[kMaxPlayers][kValues];
    unsigned int races;                 // files started in this run
    // the cost, host time: opening the file (once, at the race's start), the ticks that only record, and the
    // ticks that also hand the waiting records to the file
    unsigned long long ticks, bytes, openNs, recordNs, recordMaxNs, flushes, flushNs, flushMaxNs;
};
Recorder sRec;
int sOn = -1;                           // -1 until the first tick reads the setting, then 1 on, 0 off

/** Appends the @p n low bytes of @p v at @p p, little-endian, and advances @p p. */
void Put(unsigned char*& p, unsigned int v, int n)
{
    for (int i = 0; i < n; i++, v >>= 8)
        *p++ = (unsigned char)v;
}

/** Writes the waiting records to the file (into the OS's cache: no disk flush, so it costs microseconds). */
void Flush()
{
    if (sRec.file && sRec.len) {
        if (fwrite(sRec.buf, 1, sRec.len, sRec.file) != sRec.len || fflush(sRec.file) != 0)
            HostLog("record", "write failed: %s (%s)", sRec.path, SaveFsError());
        sRec.bytes += sRec.len;
    }
    sRec.len = 0;
    sRec.ticksSinceFlush = 0;
}

/** Ends the current file: the waiting records, then a log line with its size and the recorder's cost. */
void Close()
{
    if (!sRec.file)
        return;
    Flush();
    fclose(sRec.file);
    sRec.file = 0;
    unsigned long long plain = sRec.ticks - sRec.flushes;
    HostLog("record", "%s: %llu ticks, %llu bytes; cost: a tick %.2f us mean (max %.1f), %llu writes %.1f us mean "
            "(max %.1f), the file's opening %.1f us", sRec.path, sRec.ticks, sRec.bytes + kHeaderSize,
            plain ? sRec.recordNs / 1000.0 / plain : 0.0, sRec.recordMaxNs / 1000.0, sRec.flushes,
            sRec.flushes ? sRec.flushNs / 1000.0 / sRec.flushes : 0.0, sRec.flushMaxNs / 1000.0, sRec.openNs / 1000.0);
}

void AtExit()
{
    Close();
}

/** Starts a file for the race @p ai (its header from the race description). */
void Open(const cAI* ai, int players)
{
    Close();
    sRec.ai = ai;
    sRec.ticks = sRec.bytes = sRec.openNs = sRec.recordNs = sRec.recordMaxNs = 0;
    sRec.flushes = sRec.flushNs = sRec.flushMaxNs = 0;
    sRec.len = 0;
    sRec.ticksSinceFlush = 0;
    memset(sRec.prev, 0, sizeof sRec.prev);
    const cBERaceDB& race = cBELibrary_raceDB;
    int loc = race.iLocationIdx;
    const char* code = loc >= 0 && loc < (int)(sizeof kLocationCodes / sizeof kLocationCodes[0])
                       ? kLocationCodes[loc] : "LOC";
    char dir[kSaveFsPathMax];
    snprintf(dir, sizeof dir, "%s%sinput_records", SaveFsRoot(), SAVEFS_SEP);
    SaveFsMkdirs(dir);
    time_t now = time(0);
    char stamp[32] = "0";
    struct tm* lt = localtime(&now);
    if (lt)
        strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", lt);
    snprintf(sRec.path, sizeof sRec.path, "%s%s%s_%s_e%d_%u.ssxin", dir, SAVEFS_SEP, stamp, code, race.cGameEvent,
             ++sRec.races);
    sRec.file = (FILE*)SaveFsOpen(sRec.path, "wb");
    if (!sRec.file) {
        HostLog("record", "cannot write %s (%s): recording off", sRec.path, SaveFsError());
        sOn = 0;
        return;
    }
    int script = PcRecordScriptedInput();
    unsigned char hdr[kHeaderSize] = {0};
    unsigned char* p = hdr;
    memcpy(p, "SSX3INP1", 8);
    p += 8;
    Put(p, 1, 2);
    Put(p, kHeaderSize, 2);
    Put(p, (unsigned int)players, 1);
    Put(p, kValues, 1);
    Put(p, (script ? 1u : 0u) | (HostLockstep() ? 2u : 0u), 1);
    Put(p, 0, 1);
    Put(p, (unsigned int)loc, 4);
    Put(p, (unsigned int)(int)race.cGameEvent, 4);
    Put(p, (unsigned int)(int)race.cGameMode, 4);
    Put(p, (unsigned int)(int)race.cGamePath, 4);
    Put(p, (unsigned int)race.iNumberHumans, 4);
    Put(p, (unsigned int)ai->AITick, 4);
    Put(p, (unsigned int)now, 4);
    strncpy((char*)p, HostBuildCommit(), 15);      // round VS: the commit (the build's id is longer)
    if (fwrite(hdr, 1, sizeof hdr, sRec.file) != sizeof hdr)
        HostLog("record", "write failed: %s", sRec.path);
    HostLog("record", "recording %s (%s, event %d, %d player%s%s)", sRec.path, code, race.cGameEvent, players,
            players == 1 ? "" : "s", script ? ", scripted pad input" : "");
}

/** The number of human riders to record, 0 while the race is not running yet (as plat/cheats.cpp's PlayerRider). */
int Players(const cAI* ai)
{
    if (!ai || ai->CurrentAIState <= AIS_GameInit || ai->CurrentAIState >= AIS_Shutdown)
        return 0;
    int n = ai->NumberOfPlayersAllocated < kMaxPlayers ? ai->NumberOfPlayersAllocated : kMaxPlayers;
    for (int i = 0; i < n; i++) {
        cPlayer* pl = ai->Players[i];
        if (!pl || pl->mLoadStep != cRider::kLoadStepDone || !pl->Input || !pl->Input->Pad)
            return 0;
    }
    return n;
}

/** Appends this tick's records: per player, the values that changed since its previous record. */
void Record(const cAI* ai, int players)
{
    if (sRec.len + players * (16 + 4 * kValues) > sizeof sRec.buf)
        Flush();
    unsigned char* p = sRec.buf + sRec.len;
    for (int i = 0; i < players; i++) {
        cPlayer* pl = ai->Players[i];
        const cInputPad* pad = pl->Input->Pad;
        int n = pad->NumButtons < kValues ? pad->NumButtons : kValues;
        float v[kValues] = {0};
        for (int k = 0; k < n; k++)
            v[k] = pad->Buttons[k].Value;
        unsigned int mask = 0;
        for (int k = 0; k < kValues; k++)
            if (memcmp(&v[k], &sRec.prev[i][k], sizeof v[k]))
                mask |= 1u << k;
        Put(p, (unsigned int)ai->AITick, 4);
        Put(p, (unsigned int)ai->EventTimerTick, 4);
        Put(p, (unsigned int)i, 1);
        Put(p, (unsigned int)ai->CurrentAIState, 1);
        Put(p, pl->mFinishTime >= 0.0f ? 1u : 0u, 1);
        Put(p, 0, 1);
        Put(p, mask, 4);
        for (int k = 0; k < kValues; k++)
            if (mask & (1u << k)) {
                unsigned int bits;
                memcpy(&bits, &v[k], 4);
                Put(p, bits, 4);
            }
        memcpy(sRec.prev[i], v, sizeof v);
    }
    sRec.len = (unsigned int)(p - sRec.buf);    // whole records only (AtExit may write them from another thread)
}

} // namespace

/**
 * The recorder's part of the hook tick_input (cGame::update, just before cAI::update; include/pc_hook.h, pc/hooks.cpp:
 * never for a re-simulated tick): with input_record on, records the human riders' pads for this tick, starting a file
 * when a race starts (or restarts). Off: returns at once.
 * @param game the game module whose AI is about to tick
 */
extern "C" void PcInputRecordTick(struct cGame* game)
{
    if (sOn < 0) {
        sOn = PlatSettingInt("input_record", 0) != 0;
        if (sOn) {
            PcRecordAtExit(AtExit);
            HostLog("record", "input_record on: a file per race in %s%sinput_records", SaveFsRoot(), SAVEFS_SEP);
        }
    }
    if (!sOn)
        return;
    unsigned long long t0 = HostMonotonicNs();
    const cAI* ai = game ? game->AI : 0;
    int players = Players(ai);
    if (!players)
        return;
    // a new race: another AI, or the AI tick restarted after the countdown began (a restart; cAI::commonInit also
    // zeroes it once between the pre-race intro and the countdown, which stays in the same file)
    if (!sRec.file || ai != sRec.ai || (ai->AITick <= sRec.lastAITick && sRec.lastState >= AIS_Countdown)) {
        Open(ai, players);
        if (!sOn)
            return;
        sRec.lastState = ai->CurrentAIState;
        unsigned long long t1 = HostMonotonicNs();
        sRec.openNs = t1 - t0;
        t0 = t1;
    }
    int flushed = ai->CurrentAIState != sRec.lastState || sRec.len >= kFlushBytes
                  || sRec.ticksSinceFlush >= kFlushTicks;
    if (flushed)
        Flush();
    sRec.lastAITick = ai->AITick;
    sRec.lastState = ai->CurrentAIState;
    Record(ai, players);
    sRec.ticks++;
    sRec.ticksSinceFlush++;
    unsigned long long dt = HostMonotonicNs() - t0;
    if (flushed) {
        sRec.flushes++;
        sRec.flushNs += dt;
        sRec.flushMaxNs = dt > sRec.flushMaxNs ? dt : sRec.flushMaxNs;
    } else {
        sRec.recordNs += dt;
        sRec.recordMaxNs = dt > sRec.recordMaxNs ? dt : sRec.recordMaxNs;
    }
}
