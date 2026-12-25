#include "common.h"
#include "ai/missionrider.h"
#include "ai/ai.h"
#include "replay/replaycache.h"
#include "replay/replay.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "object/instancenode.h"
#include "pc_hook.h"
#include "be/beintmission.h"
#include "camera/camera.h"
#include "visualfx/avalanche.h"
#include "wscript/wscriptman.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "fe/ovstate.h"
#include "libc.h"

#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int c, int n);
extern "C" int HUFF_decode(void* src, int a, void* dst);
#endif

//100%
INCLUDE_ASM("replay/replaycache", __12cReplayCache);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label

/**
 * Constructs a replay input cache: allocates its 0x8000-byte command buffer ("CmdFrame", +0xC) and resets it.
 *
 * The buffer holds up to 0x1000 8-byte command chunks. cReplayCache::reset then zeroes the chunk count and read position.
 * cReplay::addCache calls it on a new 0x10-byte "ReplayCache" block.
 */
cReplayCache::cReplayCache()
{
    if (!PC_HOOK_HANDLED(replay_cache_new, this))  // PC: online, a larger buffer (pc/net/race.cpp; round N11)
        CmdFrame = (tControlCmd*)operator_new(0x8000, "CmdFrame", 0, 0);
    reset();
}
#endif

//100%
INCLUDE_ASM("replay/replaycache", _$_12cReplayCache);
#ifdef SKIP_ASM
extern "C" void purge__12cReplayCache(cReplayCache* self);

/**
 * Destroys a replay input cache: frees its command buffer (cReplayCache::purge) and the object itself when asked.
 *
 * cReplay::removeCache calls it with flags 3.
 */
cReplayCache::~cReplayCache()
{
    this->purge();
}
#endif

//100%
INCLUDE_ASM("replay/replaycache", purge__12cReplayCache);
#ifdef SKIP_ASM
/**
 * Frees the replay input cache's command buffer (+0xC), if any, and clears the pointer.
 *
 * cReplayCache::~cReplayCache calls it when the cache is destroyed.
 */
void cReplayCache::purge()
{
    void* buffer = CmdFrame;
    if (buffer != 0) {
        cMemMan_free(buffer);
        CmdFrame = 0;
    }
}
#endif

//100%
INCLUDE_ASM("replay/replaycache", reset__12cReplayCache);
#ifdef SKIP_ASM
/**
 * Empties a replay input cache: zeroes its chunk count (+0x0), read chunk index (+0x4) and ticks left in that chunk
 * (+0x8).
 *
 * The command buffer itself is kept. cReplay::init and cReplay::reset call it for each input cache.
 */
void cReplayCache::reset()
{
    RecordCursor = 0;
    PlaybackCursor = 0;
    PlaybackLeft = 0;
}
#endif

//100%
INCLUDE_ASM("replay/replaycache", updateControlCmd__12cReplayCacheR11tControlCmd);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int cReplayCache_addControlCmd(cReplayCache* self, tControlCmd* cmd);
extern "C" bool getControlCmd__12cReplayCacheR11tControlCmd(cReplayCache* self, tControlCmd* cmd);
/**
 * Records or plays back one frame's control command, depending on the replay state.
 *
 * Returns 0 at once when the cache has no command buffer (+0xC). In kGameRecording the command is appended with
 * cReplayCache_addControlCmd, unless the replay has EndReplay, Loaded or ReplayError set; in kPreRace, kStartRace,
 * kStartRace1 and kReplayPaused nothing happens and the result is 0. In kGamePlayback, kInstantPlayback and
 * kPlaybackStep the command is replaced by the next recorded one (cReplayCache::getControlCmd). Every other state
 * leaves it and returns 1. cPlayer::getControlCmd calls it each frame when a replay recorder is attached.
 *
 * @param controlCmd  the 8-byte control command: read when recording, overwritten during playback
 * @return 0 when recording or idle, cReplayCache::getControlCmd's result during playback, 1 in the other states
 */
int cReplayCache::updateControlCmd(tControlCmd& controlCmd)
{
    if (CmdFrame == 0) {
        return 0;
    }
    int result = 1;
    switch (SSXApp->Game->Replay->State) {
    case kGameRecording: {
        cReplay* replay = SSXApp->Game->Replay;
        if (replay->EndReplay != 0 || replay->Loaded != 0 || replay->ReplayError != 0) {
            break;
        }
        addControlCmd(&controlCmd);
    }
        /* fall through */
    case kPreRace: case kStartRace: case kStartRace1: case kReplayPaused:
        result = 0;
        break;
    case kGamePlayback: case kInstantPlayback: case kPlaybackStep:
        result = this->getControlCmd(controlCmd);
        break;
    case kPlaybackInput: case kPlaybackUpdate: case kPlaybackStepUpdate: case kPlaybackStart: case kPlaybackLoad:
    case kStartAutoReplay: case kReplayEnd:
        break;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("replay/replaycache", cReplayCache_addCmdFrame);
#ifdef SKIP_ASM
/**
 * Appends control command @p chunkp to the cache as a new chunk with a repeat count of 1.
 *
 * The buffer (+0xC) holds 0x1000 8-byte chunks; the low 12 bits of a chunk's first word are its repeat count. When the
 * cache is full nothing is stored: the replay's ReplayError is set and ShowError set to 180 (frames of error display).
 *
 * @param chunkp  the command to append
 */
void cReplayCache::addCmdFrame(tControlCmd* chunkp)
{
    cReplayCache* self = this;
    if (PC_HOOK_HANDLED(replay_cache_add, self, chunkp))   // PC: online, a larger buffer's room (pc/net/race.cpp)
        return;
    if (self->RecordCursor >= 0x1000) {
        cReplay* replay = SSXApp->Game->Replay;
        replay->ReplayError = 1;
        replay->ShowError = 180;
        return;
    }
    self->CmdFrame[self->RecordCursor] = *chunkp;
    self->CmdFrame[self->RecordCursor].CruiseCmd.Count = 1;
    self->RecordCursor++;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/replaycache", cReplayCache_addControlCmd);
#ifdef SKIP_ASM
/**
 * Records one frame's control command, run-length encoded: repeats of the last command only bump its count.
 *
 * The last chunk is compared with @p chunk (8 bytes, with the last chunk's 12-bit count masked to 0 and the new
 * command's own low bits as given). When they match and the count is below 0xFFF it is incremented; otherwise
 * cReplayCache_addCmdFrame appends the command as a new chunk.
 *
 * @param chunk  the command to record
 * @return always 1
 */
int cReplayCache::addControlCmd(tControlCmd* chunk)
{
    if (RecordCursor > 0) {
        int i = RecordCursor - 1;
        tControlCmd last = CmdFrame[i];
        last.CruiseCmd.Count = 0;
        if (memcmp(&last, chunk, 8) == 0 && (int)CmdFrame[i].CruiseCmd.Count < 0xFFF) {
            CmdFrame[i].CruiseCmd.Count++;
        } else {
            addCmdFrame(chunk);
        }
    } else {
        addCmdFrame(chunk);
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("replay/replaycache", truncate__12cReplayCacheUi);
#ifdef SKIP_ASM
/**
 * Cuts the cache's recorded commands at tick @p pos: the chunk that holds that tick becomes the last one.
 *
 * Sums the chunks' 12-bit repeat counts until the total passes @p pos (or the chunks run out), then sets that chunk's
 * count to total - pos + 1 and the chunk count (+0x0) to its index + 1. The new count is the ticks from @p pos to the
 * chunk's end (the remaining count cReplayCache::moveTo computes), not the ticks before @p pos, which looks like a
 * likely bug. No retail caller was found.
 *
 * @param pos  the tick to cut at
 */
void cReplayCache::truncate(unsigned int pos)
{
    int n = RecordCursor;
    unsigned int sum = 0;
    tControlCmd* entry = CmdFrame;
    int i = 0;
    if (n > 0) {
        sum = entry->CruiseCmd.Count;
        entry++;
        if (pos >= sum) {
            do {
                i++;
                if (i >= n)
                    break;
                sum += entry->CruiseCmd.Count;
                entry++;
            } while (pos >= sum);
        }
    }
    CmdFrame[i].CruiseCmd.Count = sum - pos + 1;
    RecordCursor = i + 1;
}
#endif

//100%
INCLUDE_ASM("replay/replaycache", getControlCmd__12cReplayCacheR11tControlCmd);
#ifdef SKIP_ASM
/**
 * Plays back the next recorded control command into @p out; returns 0 when the recording is used up.
 *
 * Zeroes @p out first. While the read chunk index (+0x4) is below the chunk count (+0x0), copies that chunk (repeat
 * count bits included) into @p out; the ticks left in it (+0x8) are loaded from its count when they reach 0 and counted
 * down, moving to the next chunk at 0.
 *
 * @param out  receives the command
 * @return true when a command was read, false past the end
 */
bool cReplayCache::getControlCmd(tControlCmd& out)
{
    MEM_fill(&out, 0, 8);
    if (PlaybackCursor >= RecordCursor) {
        return false;
    }
    if (PlaybackLeft <= 0) {
        PlaybackLeft = CmdFrame[PlaybackCursor].CruiseCmd.Count;
    }
    out = CmdFrame[PlaybackCursor];
    if (--PlaybackLeft <= 0) {
        PlaybackCursor++;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("replay/replaycache", moveTo__12cReplayCacheUi);
#ifdef SKIP_ASM
struct sPlaybackChunk {
    unsigned int info;
    int data;
};

/**
 * Positions a replay input cache at a tick.
 *
 * Walks the cache's command chunks (+0xC; the low 12 bits of each chunk's first word are its tick count) until the
 * running total passes @p pos, then stores that chunk's index (+0x4) and the ticks left in it (+0x8). cReplay::rewind,
 * cReplay::rewindFrame, cReplay::lastFrame and cReplay::stepFrame call it for each InputCache with PlaybackTick.
 *
 * @param pos  the tick to move to
 * @return true on success, false when the tick lies past the recorded input
 */
bool cReplayCache::moveTo(unsigned int pos)
{
    int i = 0;
    sPlaybackChunk* chunk = (sPlaybackChunk*)CmdFrame;
    unsigned int total = 0;
    for (; i < RecordCursor; i++) {
        total += (chunk++)->info & 0xFFF;
        if (pos < total) {
            break;
        }
    }
    if (i >= RecordCursor) {
        return false;
    }
    PlaybackCursor = i;
    PlaybackLeft = total - pos;
    return true;
}
#endif

//100%
INCLUDE_ASM("replay/replaycache", load__12cReplayCachePPc);
#ifdef SKIP_ASM
/**
 * Loads a replay input cache from saved replay data.
 *
 * Reads the 8-byte save header from *@p pp (its second word goes to +0x0), then a 4-byte size, and decodes the
 * compressed commands into the cache buffer (+0xC) with HUFF_decode (On Tour HUFF_decode); advances *@p pp past all
 * of it. On Tour asserts the save type and size; retail does not check. Called by cReplay::load.
 *
 * @param pp  in/out: the read cursor in the save data
 * @return 1 (always)
 */
int cReplayCache::load(char** pp)
{
    struct {
        int tag;
        int value;
    } hdr;
    int size;
    MEM_copy(&hdr, *pp, 8);
    *pp += 8;
    *(int*)this = hdr.value;
    MEM_copy(&size, *pp, 4);
    *pp += 4;
    HUFF_decode(*pp, 0, CmdFrame);
    *pp += size;
    return 1;
}
#endif
