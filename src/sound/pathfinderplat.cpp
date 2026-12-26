#include "common.h"
#include "ealib/snd.h"
#include "sound/ssxaudio.h"
#include "sound/songinstance.h"
#include "ai/rider.h"           // host build: cSpeechSys::ApplyRequest reads the request's rider
#include "sound/ps2soundman.h"
#include "sound/pathfinderplat.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "ealib/pathlib.h"
#include "ealib/timer.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "movie/movieplayer.h"
#include "seg/libgcc.h"
#include "sound/audiointerface.h"

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_getPlayer__Fi);
#ifdef SKIP_ASM
/**
 * Returns the Pathfinder sound back end's player-slot pointer pathxSND_players[slot] (24 slots).
 *
 * cSongInstance::GetStreamHandle reads its mHandle (the stream handle).
 *
 * @param slot  the slot index
 * @return the slot pointer (0 when the slot is unused)
 */
tPathPlayer* pathxSND_getPlayer(int slot)
{
    return pathxSND_players[slot];
}
#endif


//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_alloc);
#ifdef SKIP_ASM
extern char str_pathxSND[];

/**
 * Allocates memory through the Pathfinder back end's allocation hook: pathxSND_allocHook("pathxSND", size, 0).
 *
 * pathxSND_init installs MEM_alloc as the hook.
 *
 * @param size  the size in bytes
 * @return the block, or 0 when no hook is installed
 */
extern "C" void* pathxSND_alloc(int size)
{
    void* block = 0;
    if (pathxSND_allocHook != 0) {
        block = pathxSND_allocHook(str_pathxSND, size, 0);
    }
    return block;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_free__FPv);
#ifdef SKIP_ASM
/**
 * Frees a block with MEM_free; pathxSND_init installs it as the Pathfinder back end's free hook (pathxSND_freeHook).
 *
 * @return MEM_free's result
 */
void* pathxSND_free(void* self)
{
    return MEM_free(self);
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_syncTask);
#ifdef SKIP_ASM
/**
 * Sync task of the Pathfinder sound back end: calls the client callback pathxSND_syncCallback when one is set.
 *
 * pathxSND_init adds it with SYNCTASK_add(pathxSND_syncTask, 5, 100); pathxSND_shutdown removes it.
 *
 * @return 0
 */
extern "C" int pathxSND_syncTask()
{
    if (pathxSND_syncCallback != 0) {
        pathxSND_syncCallback();
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_init);
#ifdef SKIP_ASM
extern "C" void REAL_abortmessage();
void printf_view() __asm__("printf");
extern "C" void SYNCTASK_add(int (*fn)(), int a, int b);
extern void (*pathxSND_abortHook)();
extern void (*pathxSND_printHook)();

/**
 * Starts the Pathfinder sound back end ("pathxSND"): clears its slot tables and installs its hooks and clients.
 *
 * Clears the 24 player-slot pointers pathxSND_players and resets the 24 bank records pathxSND_banks (words 0, 1, 2 = -1, word 6 =
 * 0). Stores cb in pathxSND_syncCallback and client in pathxSND_timerClientId, registers client as a 100 Hz
 * sound-system client (SNDSYS_add100hzclient) and pathxSND_syncTask as a sync task (SYNCTASK_add(.., 5, 100)), and
 * installs the hooks
 * pathxSND_abortHook = REAL_abortmessage, pathxSND_printHook = printf, pathxSND_allocHook = MEM_alloc, pathxSND_resizeHook = resizeBlock,
 * pathxSND_freeHook = pathxSND_free. Called by the Pathfinder library (PATH_openVoice) when it opens its first player.
 *
 * @param cb  the callback the sync task pathxSND_syncTask calls
 * @param client  the 100 Hz client to register
 */
extern "C" void pathxSND_init(void (*cb)(), void (*client)())
{
    for (int i = 0; i < 24; i++) {
        pathxSND_players[i] = 0;
        pathxSND_banks[i].mPlayer = -1;
        pathxSND_banks[i].mHandle = -1;
        pathxSND_banks[i].mBankIndex = -1;
        pathxSND_banks[i].unk_18 = 0;
    }
    pathxSND_syncCallback = cb;
    pathxSND_timerClientId = client;
    SNDSYS_add100hzclient((void (*)(void))client);
    SYNCTASK_add(pathxSND_syncTask, 5, 100);
    pathxSND_abortHook = REAL_abortmessage;
    pathxSND_printHook = printf_view;
    pathxSND_allocHook = MEM_alloc;
    pathxSND_resizeHook = resizeBlock;
    pathxSND_freeHook = pathxSND_free;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_shutdown);
#ifdef SKIP_ASM
extern "C" void SYNCTASK_del(int (*fn)());
void SNDSYS_remove100hzclient_view(void (*client)()) __asm__("SNDSYS_remove100hzclient");

/**
 * Stops the Pathfinder sound back end: unregisters its 100 Hz client and sync task when a callback is installed.
 *
 * Calls SNDSYS_remove100hzclient(pathxSND_timerClientId) and SYNCTASK_del(pathxSND_syncTask), then clears pathxSND_syncCallback and pathxSND_timerClientId.
 * Called by the Pathfinder library (PATH_closeVoice) when its last player closes.
 */
extern "C" void pathxSND_shutdown()
{
    if (pathxSND_syncCallback != 0) {
        SNDSYS_remove100hzclient_view(pathxSND_timerClientId);
        SYNCTASK_del(pathxSND_syncTask);
        pathxSND_syncCallback = 0;
        pathxSND_timerClientId = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_initPlayer);
#ifdef SKIP_ASM
/**
 * Initialises a Pathfinder player slot (0x70 bytes): zeroes it, then sets the handles to -1 and the dirty flag.
 *
 * Words +0x0, +0x4, +0x8 and +0x5C become -1, byte +0x66 (the request count) -1 and byte +0x65 1. Called by
 * pathxSND_openPlayer on a newly claimed slot.
 */
extern "C" void pathxSND_initPlayer(tPathPlayer* self)
{
    memset(self, 0, sizeof(tPathPlayer));
    self->mHandle = -1;
    self->mPatch = -1;
    self->mRequestCount = -1;
    self->mCurrentRequest = -1;
    self->mFadeTarget = -1;
    self->mDirty = 1;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_forgetPlayer);
#ifdef SKIP_ASM
/**
 * Clears every entry of the 24 player-slot pointers pathxSND_players that points at the given slot.
 *
 * pathxSND_closePlayer calls it when it closes a slot.
 *
 * @param player  the player record to forget
 */
extern "C" void pathxSND_forgetPlayer(tPathPlayer* player)
{
    for (int i = 0; i < 24; i++) {
        if (pathxSND_players[i] == player) {
            pathxSND_players[i] = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_findFreePlayer);
#ifdef SKIP_ASM
/**
 * Returns the index of the first unused Pathfinder player slot (pathxSND_players entry 0), or -1 when all 24 are used.
 *
 * @return the slot index, or -1
 */
extern "C" int pathxSND_findFreePlayer(void)
{
    for (int i = 0; i < 24; i++) {
        if (pathxSND_players[i] == 0) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_clearBank);
#ifdef SKIP_ASM
/**
 * Clears a Pathfinder bank record (40 bytes of pathxSND_banks) and sets its first three words (bank, handle, slot) to -1.
 *
 * pathxSND_closePlayer calls it for each bank of a closed player slot.
 */
extern "C" void pathxSND_clearBank(tPathBank* self)
{
    memset(self, 0, sizeof(tPathBank));
    self->mPlayer = -1;
    self->mHandle = -1;
    self->mBankIndex = -1;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_findBank);
#ifdef SKIP_ASM
/**
 * Finds a Pathfinder bank record (pathxSND_banks, 24 records of 0x28 bytes).
 *
 * With bank < 0 it returns the first free record (word +0x8 < 0). Otherwise it returns the first record whose
 * player-slot word (+0x8) equals bank and, unless id < 0, whose bank-index word (+0x0) equals id.
 *
 * @param bank  the player-slot index to match (record +0x8), or < 0 to find a free record
 * @param id  the bank index within that slot (record +0x0), or < 0 for any
 * @return the record index, or -8 when none matches
 */
extern "C" int pathxSND_findBank(int bank, int id)
{
    tPathBank* record = pathxSND_banks;
    for (int i = 0; i < 24; i++, record++) {
        if (bank < 0) {
            if (record->mPlayer < 0) {
                // the do/while(0) wrapper (a compiled-out macro block) is needed to match register allocation
                do {
                    return i;
                } while (0);
            }
        } else if (record->mPlayer == bank) {
            if (id < 0 || record->mBankIndex == id)
                return i;
        }
    }
    return -8;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", func_002AE290);
#ifdef SKIP_ASM
/**
 * Returns 0 (a stub; no caller found).
 *
 * @return 0
 */
extern "C" int func_002AE290(void) {
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/pathfinderplat", pathxSND_addBank);
#ifdef SKIP_ASM
/**
 * Registers a loaded bank for a Pathfinder player slot: fills the slot's record for that bank, or a free record.
 *
 * Looks up the record with pathxSND_findBank(a, b), else a free one; marks it used (+0x1C = 1) and stores the slot (+0x8),
 * the bank index (+0x0) and the bank handle (+0x4). Called by the Pathfinder library (PATH_requestPart), which first
 * evicts the oldest bank (pathxSND_evictOldestBank) when memory runs short.
 *
 * @param slotIndex  the player-slot index
 * @param bankName  the bank's name (passed by the library, not used)
 * @param bankIndex  the bank index within the slot
 * @param bankHandle  the loaded bank handle
 * @return c, or -13 when no record is free
 */
extern "C" int pathxSND_addBank(int slotIndex, int bankName, int bankIndex, int bankHandle)
{
    int i = pathxSND_findBank(slotIndex, bankIndex);
    if (i >= 0 || (i = pathxSND_findBank(-1, -1)) >= 0) {
        tPathBank* record = &pathxSND_banks[i];
        record->mUsed = 1;
        record->mPlayer = slotIndex;
        record->mBankIndex = bankIndex;
        record->mHandle = bankHandle;
        return bankHandle;
    }
    return -13;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/pathfinderplat", pathxSND_removeBank);
#ifdef SKIP_ASM
/**
 * Unregisters a bank of a Pathfinder player slot: clears its record (pathxSND_banks) when it holds a bank handle.
 *
 * When the record's handle (+0x4) is set it calls SNDbankremove(-1) and resets the record (+0x14 = 0, +0x4, +0x8, +0x0,
 * +0x24 = -1, +0x1C = 0). Quirk: it passes -1 to SNDbankremove, not the record's handle. Called by pathxSND_evictOldestBank and
 * the Pathfinder library (PATH_releaseRequest).
 *
 * @param slotIndex  the player-slot index
 * @param bankIndex  the bank index within the slot
 * @return 0, or -1 when no record matches
 */
extern "C" int pathxSND_removeBank(int slotIndex, int bankIndex)
{
    int none = -1;
    int i = pathxSND_findBank(slotIndex, bankIndex);
    if (i < 0) {
        return -1;
    }
    tPathBank* record = &pathxSND_banks[i];
    if (record->mHandle >= 0) {
        SNDbankremove(-1);
        record->mMemory = 0;
        record->mHandle = none;
        record->mPlayer = none;
        record->mBankIndex = none;
        record->mUsed = 0;
        record->mLastPlayTime = none;
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/pathfinderplat", pathxSND_evictOldestBank);
#ifdef SKIP_ASM
// pathxSND_evictOldestBank's best index before any bank with a play time is found (name ours).
enum { kNoBankFound = -1 };

/**
 * Evicts the least recently played bank of a Pathfinder player slot.
 *
 * Walks bank indices 0, 1, .. while the slot has a record for them (pathxSND_findBank) and picks the one with the smallest
 * non-negative play time (+0x24, set by pathxSND_play from pathxSND_getTimeMs), then unregisters it with pathxSND_removeBank.
 * Called by the Pathfinder library (PATH_requestPart) before it registers a new bank.
 *
 * @param slotIndex  the player-slot index
 * @return 0 when no bank has a play time, otherwise pathxSND_removeBank's result
 */
extern "C" int pathxSND_evictOldestBank(int slotIndex)
{
    int best = 0x7FFFFFF;
    int bestIdx = kNoBankFound;
    int i = 0;
    tPathBank* tbl = pathxSND_banks;
    int id;
    while (i < 24 && (id = pathxSND_findBank(slotIndex, i)) >= 0) {
        int playTime = tbl[id].mLastPlayTime;
        if (playTime >= 0 && playTime < best) {
            best = playTime;
            bestIdx = i;
        }
        i++;
    }
    if (bestIdx == kNoBankFound) {
        return 0;
    }
    return pathxSND_removeBank(slotIndex, bestIdx);
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_getPlayerSize);
#ifdef SKIP_ASM
/**
 * Returns the memory a Pathfinder player slot needs: 0x70 + 12 per request, plus SNDSTRM_overhead for a stream.
 *
 * The stream overhead (SNDSTRM_overhead(n, m)) is added only when m > 0. The total is then rounded up to a multiple of
 * 16, always adding 1..16 bytes (an already aligned size grows by 16). Called by the Pathfinder library
 * (PATH_getPlayerMemSize).
 *
 * @param n  the number of queued requests
 * @param maxChunks  the packet-player chunk count (0 for a bank-only slot)
 * @return the size in bytes
 */
extern "C" int pathxSND_getPlayerSize(int n, int maxChunks)
{
    int size = n * 0xC + 0x70;
    if (maxChunks > 0) {
        size += SNDSTRM_overhead(n, maxChunks);
    }
    return size + (0x10 - (size & 0xF));
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_openPlayer);
#ifdef SKIP_ASM
extern "C" int SNDSTRM_create(void* desc, int n, int m, void* mem, int size);

/**
 * Opens a Pathfinder player slot in the given memory: a sound stream, or a bank player when m is 0.
 *
 * Claims a free slot (pathxSND_findFreePlayer; -13 when none), points pathxSND_players[slot] at mem, initialises the 0x70-byte header
 * (pathxSND_initPlayer) and places the request table (count x 12, handles -1) after it, 16-aligned. Copies desc (24 bytes of
 * play options) to +0x30, or SNDplaysetdef's defaults, clears byte +0x35 and stores "%s" of name (11 chars) at +0x1C.
 * For m > 0 it creates the stream with SNDSTRM_create(+0x30, count, m, rest of mem) into +0x0; otherwise it sets byte
 * +0x64 (bank player). Ends with the request count in byte +0x66, +0x14 = 127 and +0x10 = 0. Called by the Pathfinder
 * library (PATH_openVoice).
 *
 * @param name  the player name (11 characters kept)
 * @param desc  play options to copy, or 0 for the defaults
 * @param count  the number of queued requests
 * @param maxChunks  the packet-player chunk count; 0 makes a bank player
 * @param mem  the memory for the slot (pathxSND_getPlayerSize bytes)
 * @param size  its size in bytes
 * @return the slot index, -13 when none is free, or SNDSTRM_create's error
 */
extern "C" int pathxSND_openPlayer(char* name, SNDPLAYOPTS* desc, int count, int maxChunks, char* mem, int size)
{
    int slot = pathxSND_findFreePlayer();
    if (slot < 0)
        return -13;
    pathxSND_players[slot] = (tPathPlayer*)mem;
    mem += sizeof(tPathPlayer);
    pathxSND_initPlayer(pathxSND_players[slot]);
    tPathPlayer* player = pathxSND_players[slot];
    player->mRequests = (tPathRequest*)mem;
    mem = count * sizeof(tPathRequest) + mem;
    int off = mem - (char*)player;
    mem = mem + (0x10 - off % 16);
    size -= mem - (char*)player;
    int i;
    for (i = 0; i < count; i++)
        player->mRequests[i].mHandle = -1;
    if (desc)
        player->mPlayOpts = *desc;
    else
        SNDplaysetdef((struct SNDPLAYOPTS*)(&player->mPlayOpts));
    player->mPlayOpts.fxlevel0 = 0;
    sprintf(player->mName, "%.*s", 11, name);
    if (maxChunks > 0)
        player->mHandle = SNDSTRM_create(&player->mPlayOpts, count, maxChunks, mem, size);
    else
        player->mIsBankPlayer = 1;
    if (player->mHandle < 0 && player->mIsBankPlayer == 0)
        return player->mHandle;
    player->mRequestCount = count;
    player->mDryLevel = 0x7F;
    player->mFxLevel = 0;
    return slot;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/pathfinderplat", pathxSND_closePlayer);
#ifdef SKIP_ASM
/**
 * Closes a Pathfinder player slot: frees a bank player's banks or destroys the stream, then forgets the slot.
 *
 * For a bank player (byte +0x64) it walks the slot's bank records (pathxSND_findBank(idx, -1)), passes each record's memory
 * (+0x14) to the free hook pathxSND_freeHook and clears the record (pathxSND_clearBank); for a stream it calls SNDSTRM_destroy on
 * its handle. Then clears the slot pointer (pathxSND_forgetPlayer). Called by the Pathfinder library (PATH_closeVoice).
 *
 * @param idx  the player-slot index
 */
extern "C" void pathxSND_closePlayer(int idx)
{
    tPathPlayer* player = pathxSND_players[idx];
    if (player->mIsBankPlayer != 0) {
        int id = pathxSND_findBank(idx, -1);
        while (id >= 0) {
            tPathBank* record = &pathxSND_banks[id];
            if (pathxSND_freeHook != 0 && record->mMemory != 0) {
                pathxSND_freeHook(record->mMemory);
            }
            pathxSND_clearBank(record);
            id = pathxSND_findBank(idx, -1);
        }
    } else {
        SNDSTRM_destroy(player->mHandle);
    }
    pathxSND_forgetPlayer(player);
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_setPreload);
#ifdef SKIP_ASM
/**
 * Sets a stream player slot's preloaded data: slot +0x28 = a1 and +0x2C = a2.
 *
 * Only for an open stream slot (index < 24, not a bank player). pathxSND_play then queues offsets below that size from
 * memory (SNDSTRM_queueMemory) instead of the file. Called by the Pathfinder library (PATH_setPreload).
 *
 * @param idx  the player-slot index
 * @param preloadData  the preloaded data
 * @param preloadSize  its size in bytes
 */
extern "C" void pathxSND_setPreload(unsigned int idx, int preloadData, int preloadSize)
{
    if (idx < 24) {
        tPathPlayer* player = pathxSND_players[idx];
        if (player != 0 && player->mIsBankPlayer == 0) {
            player->mPreloadData = preloadData;
            player->mPreloadSize = preloadSize;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_play);
#ifdef SKIP_ASM
extern "C" int SNDBANK_play(int h, int id, void* desc);
// PORT: the unit declares SNDSTRM_purge as void; the caller leaves $v0 live (int return).

/**
 * Plays a sound on a Pathfinder player slot: a bank patch on a bank player, or a queued file section on a stream.
 *
 * A vol >= 0 is stored in the slot's play options (+0x30) and applied (pathxSND_setVolume). Bank player: key's high 16 bits
 * select the bank (record found with pathxSND_findBank; -1 when it has no handle), the patch is (key & 0xFFFF) + a6 - 1 (a6
 * <= -1 counts as 0); SNDBANK_play inside the critical section, the record's play time (+0x24) becomes pathxSND_getTimeMs()
 * and the slot's handle the bank's; request 0 gets the sound handle and a4.
 *
 * Stream: the file offset is key * 128. With a7 set it purges the stream (SNDSTRM_purge) and clears the older requests.
 * Offsets inside the preloaded data (+0x28/+0x2C, pathxSND_setPreload) are queued from memory (SNDSTRM_queueMemory), others with
 * SNDSTRM_queuefile(stream, a1, a2, offset); on success the request table shifts down one and request 0 gets the new
 * handle and a4. Both paths set the dirty byte (+0x65). Called by the Pathfinder library (PATHI_queueNode).
 *
 * @param idx  the player-slot index
 * @param holdTime  the hold time for a queued file (ms; -1 holds)
 * @param fileName  the file name to queue
 * @param key  bank << 16 | patch for a bank player, or the file offset in 128-byte units for a stream
 * @param requestLength  the request's length, kept in its table entry (+0x0)
 * @param vol  a new volume, or < 0 to keep it
 * @param patchOffset  added to the patch number (bank player)
 * @param purgeFirst  nonzero to purge the stream first
 * @return the sound or request handle, or a negative error
 */
extern "C" int pathxSND_play(int idx, int holdTime, int fileName, unsigned int key, int requestLength, signed char vol, int patchOffset, int purgeFirst)
{
    int bankHandle = -1;
    // NOTE: retail rematerialises `li v0,1` right before each 0x65 store (after unrelated loads):
    // a function-scope local set early whose pseudo gets no callee-saved register (all nine are taken),
    // so reload re-creates the constant at each use.
    signed char dirty = 1;
    tPathPlayer* player = pathxSND_players[idx];
    if (vol >= 0)
    {
        player->mPlayOpts.vol = vol;
        pathxSND_setVolume(idx, vol);
    }
    int playHandle;
    if (player->mIsBankPlayer != 0)
    {
        if (patchOffset <= bankHandle)
            patchOffset = 0;
        int bankRecord = pathxSND_findBank(idx, key >> 16);
        if (bankRecord >= 0)
            bankHandle = pathxSND_banks[bankRecord].mHandle;
        if (bankHandle < 0)
            return -1;
        player->mPatch = (key & 0xFFFF) + patchOffset - 1;
        SNDSYS_entercritical();
        playHandle = SNDBANK_play(bankHandle, player->mPatch, &player->mPlayOpts);
        SNDSYS_leavecritical();
        pathxSND_banks[bankRecord].mLastPlayTime = pathxSND_getTimeMs();
        player->mHandle = bankHandle;
        player->mRequests[0].mHandle = playHandle;
        player->mRequests[0].mLength = requestLength;
        player->mDirty = dirty;
    }
    else
    {
        unsigned int fileOffset = key << 7;
        int j;
        if (purgeFirst)
        {
            SNDSTRM_purge(player->mHandle);
            for (j = player->mRequestCount - 1; j > 0; j--)
            {
                player->mRequests[j - 1].mHandle = -1;
                player->mRequests[j - 1].mLength = -1;
            }
        }
        if (player->mPreloadData && fileOffset < player->mPreloadSize)
            playHandle = SNDSTRM_queueMemory(player->mHandle, holdTime, player->mPreloadData, fileOffset);
        else
            playHandle = SNDSTRM_queuefile(player->mHandle, holdTime, fileName, fileOffset);
        if (playHandle >= 0)
        {
            for (j = player->mRequestCount - 1; j > 0; j--)
                player->mRequests[j] = player->mRequests[j - 1];
            player->mRequests[0].mHandle = playHandle;
            player->mRequests[0].mLength = requestLength;
        }
        player->mDirty = dirty;
    }
    return playHandle;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_releaseHold);
#ifdef SKIP_ASM
/**
 * Sets the hold of the newest queued request of a stream player slot (SNDSTRM_modifyhold on request 0's handle).
 *
 * Nothing for a bank player. The Pathfinder library (PATHI_serviceVoices) calls it with (slot, 0), which starts
 * playback.
 *
 * @param i  the player-slot index
 * @param holdTime  the new hold (ms; 0 releases it)
 */
extern "C" void pathxSND_releaseHold(int i, int holdTime)
{
    tPathPlayer* player = pathxSND_players[i];
    if (player->mIsBankPlayer == 0) {
        SNDSTRM_modifyhold(player->mRequests[0].mHandle, holdTime);
    }
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_getPlayed);
#ifdef SKIP_ASM
/**
 * Returns a Pathfinder player slot's +0x50 status word, refreshing every slot's status first when this one is dirty.
 *
 * The refresh is pathxSND_refreshAll(0) (slot byte +0x65 set). No caller found.
 *
 * @param idx  the player-slot index
 * @return slot +0x50 (the played amount the status refresh sums)
 */
extern "C" int pathxSND_getPlayed(int idx)
{
    tPathPlayer* player = pathxSND_players[idx];
    if (player != 0) {
        if (player->mDirty != 0) {
            pathxSND_refreshAll(0);
        }
    }
    return pathxSND_players[idx]->mBuffered;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_getRequestPosition);
#ifdef SKIP_ASM
/**
 * Returns a request's progress on a Pathfinder player slot, refreshing the slots' status first when it is dirty.
 *
 * With sub < 0 it returns slot +0x54 (the total the refresh adds up); otherwise request sub's position (table entry
 * +0x8) when that request has a handle. Called by the Pathfinder library (PATHI_queueNode, PATHI_getQueuedAmount).
 *
 * @param idx  the player-slot index
 * @param sub  the request index, or < 0 for the slot total
 * @return the position, or -8 for an unknown or finished request
 */
extern "C" int pathxSND_getRequestPosition(int idx, int sub)
{
    tPathPlayer* player = pathxSND_players[idx];
    if (player != 0 && player->mDirty != 0) {
        pathxSND_refreshAll(0);
    }
    if (sub < 0) {
        return player->mPositionTotal;
    }
    if (sub < player->mRequestCount) {
        if (player->mRequests[sub].mHandle >= 0) {
            return player->mRequests[sub].mPosition;
        }
        return -8;
    }
    return -8;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_getHandlePosition);
#ifdef SKIP_ASM
/**
 * Returns the position of the request with the given handle on a Pathfinder player slot (-8 when not queued).
 *
 * Refreshes every slot's status first when this one is dirty (pathxSND_refreshAll(0)), then searches the request table for
 * handle key (entry +0x4) and returns its position (+0x8). No caller found.
 *
 * @param idx  the player-slot index
 * @param key  the request handle
 * @return the position, or -8
 */
extern "C" int pathxSND_getHandlePosition(int idx, int key)
{
    tPathPlayer* player = pathxSND_players[idx];
    if (player != 0 && player->mDirty != 0) {
        pathxSND_refreshAll(0);
    }
    for (int i = 0; i < player->mRequestCount; i++) {
        tPathRequest* request = &player->mRequests[i];
        if (request->mHandle == key) {
            return request->mPosition;
        }
    }
    return -8;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_isBusy);
#ifdef SKIP_ASM
/**
 * Returns whether a Pathfinder player slot is still busy (+0x58), refreshing the slots' status first when dirty.
 *
 * Called by the Pathfinder library (PATHI_serviceVoices).
 *
 * @param idx  the player-slot index
 * @return slot +0x58, or -8 for an unused slot
 */
extern "C" int pathxSND_isBusy(int idx)
{
    if (pathxSND_players[idx] != 0) {
        if (pathxSND_players[idx]->mDirty != 0) {
            pathxSND_refreshAll(0);
        }
        return pathxSND_players[idx]->mBusy;
    }
    return -8;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_markDirty);
#ifdef SKIP_ASM
/**
 * Marks a Pathfinder player slot dirty (+0x65 = 1) so the next query refreshes its status.
 *
 * Called by the Pathfinder library (PATHI_executeEvent).
 *
 * @param idx  the player-slot index
 * @return 1, or -8 for an unused slot
 */
extern "C" int pathxSND_markDirty(int idx)
{
    tPathPlayer* player = pathxSND_players[idx];
    if (player == 0) {
        return -8;
    }
    player->mDirty = 1;
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_refreshPlayer);
#ifdef SKIP_ASM
extern "C" int SNDBANK_readPatchHeader(int h, int sub, void* hdr, void* buf, unsigned int* pos);
// PORT: the unit declares SNDSTRM_requeststatus(int, int); the second argument is an out-pointer

struct sStrmInfo_EC58 {
    int count;
    int pad[3];
};

struct sStrmState_EC58 {
    int state;  // 0x0
    int a;      // 0x4
    int b;      // 0x8
    int c;      // 0xC
};

struct sStrmPos_EC58 {
    unsigned int samples;   // 0x0
    int pad[7];
};

struct sStrmHdr_EC58 {
    unsigned short rate;
    char pad[0xE];
};

/**
 * Refreshes one Pathfinder player slot's status and returns its play position through the two out-pointers.
 *
 * Same work as one iteration of pathxSND_refreshAll: a bank player reads the patch's sample position (SNDBANK_readPatchHeader) and the
 * time left (SNDtimeremaining x 10 ms); a stream reads SNDSTRM_status and each request's SNDSTRM_requeststatus, summing
 * positions into +0x54 and +0x50, updating busy (+0x58), the current handle (+0x5C) and the current volume (+0xC). Sets
 * +0x58 to 1 first, returns -1 for an unused slot and -2 for one without a handle.
 *
 * Likely bugs: in the stream path it tests the out-pointers themselves (outA == 0 && outB == 0) where pathxSND_refreshAll
 * tests the values, and at the end it stores the pointers, not the values, into +0x48/+0x4C. Called by the Pathfinder
 * library (PATHI_getVoiceSegment).
 *
 * @param idx  the player-slot index
 * @param outA  receives the elapsed time (ms)
 * @param outB  receives the remaining time or request position
 * @return 0, or -1 / -2 as above
 */
// PORT: the end of this function stores the out-pointers themselves into the slot (as in the original)
extern "C" int pathxSND_refreshPlayer(int idx, int* outA, int* outB)
{
    tPathPlayer* player = pathxSND_players[idx];
    *outA = 0;
    *outB = 0;
    if (player == 0) {
        return -1;
    }
    int statusResult = -8;
    player->mBusy = 1;
    if (player->mHandle < 0) {
        return -2;
    }
    player->mDirty = 1;
    SNDSYS_entercritical();
    sStrmInfo_EC58 info;
    sStrmState_EC58 st;
    sStrmHdr_EC58 hdr;
    char buf[0x70];
    sStrmPos_EC58 pos;
    if (player->mIsBankPlayer != 0) {
        if (player->mPatch >= 0 && player->mRequests->mHandle >= 0) {
            statusResult = SNDBANK_readPatchHeader(player->mHandle, player->mPatch, &hdr, buf, &pos.samples);
            if (statusResult >= 0) {
                *outB = SNDtimeremaining(player->mRequests->mHandle);
                if (*outB < 0) {
                    *outB = 0;
                    player->mRequests->mHandle = -1;
                    goto done;
                }
                *outB *= 10;
                *outA = (int)((float)pos.samples / (float)hdr.rate * 1000.0f) - *outB;
            }
            player->mRequests->mPosition = *outB;
            player->mBuffered = player->mRequests->mLength;
            player->mVolume = SND_getVolume(player->mRequests->mHandle);
            player->mCurrentRequest = player->mRequests->mHandle;
        }
    } else {
        statusResult = SNDSTRM_status(player->mHandle, (int*)(&info));
        player->mBuffered = 0;
        if (info.count >= player->mRequestCount) {
            player->mBusy = 0;
        }
        for (int j = 0; j < player->mRequestCount; j++) {
            player->mRequests[j].mPosition = 0;
            if (player->mRequests[j].mHandle < 0) {
                continue;
            }
            SNDSTRM_requeststatus(player->mRequests[j].mHandle, (int*)(&st));
            switch (st.state) {
            case kSNDREQUEST_Queued:
                player->mRequests[j].mPosition = player->mRequests[j].mLength;
                player->mPositionTotal += player->mRequests[j].mLength;
                player->mBuffered += st.c;
                player->mBusy = 0;
                player->mCurrentRequest = player->mRequests[j].mHandle;
                break;
            case kSNDREQUEST_NotParsed:
            case kSNDREQUEST_Playing:
                *outA = st.a;
                *outB = st.b;
                if (outA == 0 && outB == 0) {
                    *outA = 0;
                    *outB = player->mRequests[j].mLength;
                }
                player->mRequests[j].mPosition = *outB;
                player->mPositionTotal += *outB;
                player->mBuffered += st.c;
                if (st.c < st.b) {
                    player->mBusy = 0;
                }
                player->mCurrentRequest = player->mRequests[j].mHandle;
                break;
            default:
                player->mRequests[j].mHandle = -1;
                break;
            }
        }
        player->mVolume = SNDSTRM_getVolume(player->mHandle);
    }
done:
    player->mElapsedMs = (int)outA;
    player->mRemainingMs = (int)outB;
    player->mStatus = statusResult;
    player->mDirty = 0;
    SNDSYS_leavecritical();
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_refreshAll);
#ifdef SKIP_ASM
// PORT: the unit declares SNDSTRM_requeststatus(int, int); the second argument is an out-pointer

struct sStrmInfo_EFA8 {
    int count;
    int pad[3];
};

struct sStrmState_EFA8 {
    int state;  // 0x0
    int a;      // 0x4
    int b;      // 0x8
    int c;      // 0xC
};

struct sStrmPos_EFA8 {
    unsigned int samples;   // 0x0
    int pad[7];
};

struct sStrmHdr_EFA8 {
    unsigned short rate;
    char pad[0xE];
};

/**
 * Refreshes the status of all 24 Pathfinder player slots (or, with reset set, just marks them dirty).
 *
 * Inside the critical section. With reset != 0 each open slot gets +0x60 = 0 and the dirty byte. Otherwise for each
 * slot: a bank player reads its patch's sample position (SNDBANK_readPatchHeader) and remaining time (SNDtimeremaining x 10 ms),
 * giving the elapsed ms (+0x48) and remaining ms (+0x4C), and its volume (+0xC, SND_getVolume); a stream reads
 * SNDSTRM_status and each request's SNDSTRM_requeststatus, adding finished and playing requests into +0x54 / +0x50,
 * dropping unknown ones, and records the current volume (+0xC, SNDSTRM_getVolume). Clears busy (+0x58) when nothing is
 * pending, stores the status result in +0x60 and clears the dirty byte (+0x65).
 *
 * The slot queries (pathxSND_getPlayed, pathxSND_getRequestPosition, pathxSND_getHandlePosition, pathxSND_isBusy, pathxSND_getStatus, pathxSND_getVolume,
 * pathxSND_setVolume) call it with 0 when their slot is dirty; the Pathfinder library calls it too (PATHI_serviceTick).
 *
 * @param reset  nonzero to only mark the slots dirty
 */
extern "C" void pathxSND_refreshAll(int reset)
{
    SNDSYS_entercritical();
    for (int i = 0; i < 24; i++) {
        tPathPlayer* player = pathxSND_players[i];
        if (player == 0) {
            continue;
        }
        if (reset != 0) {
            player->mStatus = 0;
            player->mDirty = 1;
            continue;
        }
        int statusResult = -8;
        int elapsedMs = 0;
        int remainingMs = 0;
        player->mBusy = 1;
        if (player->mHandle >= 0) {
            sStrmInfo_EFA8 info;
            sStrmState_EFA8 st;
            sStrmHdr_EFA8 hdr;
            char buf[0x70];
            sStrmPos_EFA8 pos;
            if (player->mIsBankPlayer != 0) {
                if (player->mPatch >= 0 && player->mRequests->mHandle >= 0) {
                    statusResult = SNDBANK_readPatchHeader(player->mHandle, player->mPatch, &hdr, buf, &pos.samples);
                    if (statusResult >= 0) {
                        remainingMs = SNDtimeremaining(player->mRequests->mHandle);
                        if (remainingMs < 0) {
                            remainingMs = 0;
                            player->mRequests->mHandle = -1;
                            goto done;
                        }
                        remainingMs *= 10;
                        elapsedMs = (int)((float)pos.samples / (float)hdr.rate * 1000.0f) - remainingMs;
                    }
                    player->mRequests->mPosition = remainingMs;
                    player->mBuffered = player->mRequests->mLength;
                    player->mVolume = SND_getVolume(player->mRequests->mHandle);
                    player->mCurrentRequest = player->mRequests->mHandle;
                }
            } else {
                statusResult = SNDSTRM_status(player->mHandle, (int*)(&info));
                player->mBuffered = 0;
                if (info.count >= player->mRequestCount) {
                    player->mBusy = 0;
                }
                for (int j = 0; j < player->mRequestCount; j++) {
                    player->mRequests[j].mPosition = 0;
                    if (player->mRequests[j].mHandle < 0) {
                        continue;
                    }
                    SNDSTRM_requeststatus(player->mRequests[j].mHandle, (int*)(&st));
                    switch (st.state) {
                    case kSNDREQUEST_Queued:
                        player->mRequests[j].mPosition = player->mRequests[j].mLength;
                        player->mPositionTotal += player->mRequests[j].mLength;
                        player->mBuffered += st.c;
                        player->mBusy = 0;
                        player->mCurrentRequest = player->mRequests[j].mHandle;
                        break;
                    case kSNDREQUEST_NotParsed:
                    case kSNDREQUEST_Playing:
                        elapsedMs = st.a;
                        remainingMs = st.b;
                        if (elapsedMs == 0 && remainingMs == 0) {
                            elapsedMs = remainingMs;
                            remainingMs = player->mRequests[j].mLength;
                        }
                        player->mRequests[j].mPosition = remainingMs;
                        player->mPositionTotal += remainingMs;
                        player->mBuffered += st.c;
                        if (st.c < st.b) {
                            player->mBusy = 0;
                        }
                        player->mCurrentRequest = player->mRequests[j].mHandle;
                        break;
                    default:
                        player->mRequests[j].mHandle = -1;
                        break;
                    }
                }
                player->mVolume = SNDSTRM_getVolume(player->mHandle);
            }
        }
    done:
        player->mElapsedMs = elapsedMs;
        player->mRemainingMs = remainingMs;
        player->mStatus = statusResult;
        player->mDirty = 0;
    }
    SNDSYS_leavecritical();
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_getStatus);
#ifdef SKIP_ASM
/**
 * Returns a Pathfinder player slot's play position and status, refreshing the slots first when it is dirty.
 *
 * Called by the Pathfinder library (PATH_status).
 *
 * @param idx  the player-slot index
 * @param elapsedOut  receives the elapsed time (slot +0x48)
 * @param remainingOut  receives the remaining time (slot +0x4C)
 * @return the status result (+0x60) when nonzero, else the current handle (+0x5C); -8 for an unused slot
 */
extern "C" int pathxSND_getStatus(int idx, int* elapsedOut, int* remainingOut)
{
    tPathPlayer* player = pathxSND_players[idx];
    if (player == 0) {
        return -8;
    }
    if (player->mDirty != 0) {
        pathxSND_refreshAll(0);
    }
    *elapsedOut = player->mElapsedMs;
    *remainingOut = player->mRemainingMs;
    if (player->mStatus != 0) {
        return player->mStatus;
    }
    return player->mCurrentRequest;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_getTimeMs);
#ifdef SKIP_ASM
/**
 * Returns the current time in ms: TIMER_gettick() / TIMERhz[0] * 1000, converted to unsigned int (fptoui).
 *
 * pathxSND_play stamps bank play times with it, and the Pathfinder library reads it.
 *
 * @return the time in ms
 */
extern "C" unsigned int pathxSND_getTimeMs(void)
{
    return fptoui((float)TIMER_gettick() / (float)TIMERhz[0] * 1000.0f);
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_getBankHandle);
#ifdef SKIP_ASM
/**
 * Returns a bank player slot's current bank handle (slot +0x0), or -1 for an unused slot or a stream.
 *
 * @param slotIndex  the player-slot index
 * @return the handle, or -1
 */
extern "C" int pathxSND_getBankHandle(int slotIndex) {
    tPathPlayer* player = pathxSND_players[slotIndex];
    if (player != 0 && player->mIsBankPlayer != 0) {
        return player->mHandle;
    }
    return -1;
}
#endif
//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_getStreamHandle);
#ifdef SKIP_ASM
/**
 * Returns a stream player slot's stream handle (slot +0x0), or -1 for an unused slot or a bank player.
 *
 * @param slotIndex  the player-slot index
 * @return the handle, or -1
 */
extern "C" int pathxSND_getStreamHandle(int slotIndex) {
    tPathPlayer* player = pathxSND_players[slotIndex];
    if (player != 0 && player->mIsBankPlayer == 0) {
        return player->mHandle;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_getVolume);
#ifdef SKIP_ASM
/**
 * Returns a Pathfinder player slot's current volume (+0xC), refreshing the slots' status first when it is dirty.
 *
 * Called by the Pathfinder library (PATHI_queueNode, PATHI_serviceVoices, PATHI_settleFades, PATHI_startVolumeRamp).
 *
 * @param idx  the player-slot index
 * @return the volume, or -8 for an unused slot
 */
extern "C" int pathxSND_getVolume(int idx)
{
    if (pathxSND_players[idx] != 0) {
        if (pathxSND_players[idx]->mDirty != 0) {
            pathxSND_refreshAll(0);
        }
        return pathxSND_players[idx]->mVolume;
    }
    return -8;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_getDryLevel);
#ifdef SKIP_ASM
/**
 * Returns a Pathfinder player slot's dry level (+0x14, set by pathxSND_setDryLevel), or -8 for an unused slot.
 *
 * @param idx  the player-slot index
 * @return the dry level, or -8
 */
extern "C" int pathxSND_getDryLevel(int idx)
{
    tPathPlayer* player = pathxSND_players[idx];
    if (player != 0) {
        return player->mDryLevel;
    }
    return -8;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_getFxLevel);
#ifdef SKIP_ASM
/**
 * Returns a Pathfinder player slot's effect send level (+0x10, set by pathxSND_setFxLevel), or -8 for an unused slot.
 *
 * @param idx  the player-slot index
 * @return the effect level, or -8
 */
extern "C" int pathxSND_getFxLevel(int idx)
{
    tPathPlayer* player = pathxSND_players[idx];
    if (player != 0) {
        return player->mFxLevel;
    }
    return -8;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_setFxLevel);
#ifdef SKIP_ASM
/**
 * Sets a Pathfinder player slot's effect send level: SND_setFxLevel for a bank player, SNDSTRM_setFxLevel for a stream.
 *
 * Runs inside the critical section and records the level in slot +0x10. Called by the Pathfinder library
 * (PATHI_stepSendRamp) with bus 0.
 *
 * @param idx  the player-slot index
 * @param effectBus  the effect bus
 * @param sendLevel  the send level
 * @return the driver call's result, or -8 for an unused slot
 */
extern "C" int pathxSND_setFxLevel(int idx, int effectBus, int sendLevel)
{
    tPathPlayer* player = pathxSND_players[idx];
    int result = -8;
    if (player != 0) {
        SNDSYS_entercritical();
        if (player->mIsBankPlayer != 0) {
            result = SND_setFxLevel(player->mHandle, effectBus, sendLevel);
        } else {
            result = SNDSTRM_setFxLevel(player->mHandle, effectBus, sendLevel);
        }
        SNDSYS_leavecritical();
        player->mFxLevel = sendLevel;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_setDryLevel);
#ifdef SKIP_ASM
/**
 * Sets a Pathfinder player slot's dry level: SND_setDryLevel for a bank player, SNDSTRM_setDryLevel for a stream.
 *
 * Runs inside the critical section and records the level in slot +0x14. Called by the Pathfinder library
 * (PATHI_stepDryRamp).
 *
 * @param idx  the player-slot index
 * @param dryLevel  the dry level
 * @return the driver call's result, or -8 for an unused slot
 */
extern "C" int pathxSND_setDryLevel(int idx, int dryLevel)
{
    tPathPlayer* player = pathxSND_players[idx];
    int result = -8;
    if (player != 0) {
        SNDSYS_entercritical();
        if (player->mIsBankPlayer != 0) {
            result = SND_setDryLevel(player->mHandle, dryLevel);
        } else {
            result = SNDSTRM_setDryLevel(player->mHandle, dryLevel);
        }
        SNDSYS_leavecritical();
        player->mDryLevel = dryLevel;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_fadeVolume);
#ifdef SKIP_ASM
/**
 * Starts a volume fade on a Pathfinder player slot unless busy is set.
 *
 * Inside the critical section it records the target in slot +0x8 and fades a bank player's sound with
 * SNDautovol(handle, ms / 10 ticks, target) or a stream with SNDSTRM_fadeVolume(stream, ms, target). Called by the
 * Pathfinder library (PATHI_startVolumeFade).
 *
 * @param idx  the player-slot index
 * @param targetVolume  the target volume
 * @param fadeMs  the fade time in ms
 * @param busy  nonzero to do nothing
 * @return the driver call's result, or 0
 */
extern "C" int pathxSND_fadeVolume(int idx, int targetVolume, int fadeMs, char busy)
{
    tPathPlayer* player = pathxSND_players[idx];
    int driverResult = 0;
    if (busy == 0) {
        SNDSYS_entercritical();
        player->mFadeTarget = targetVolume;
        if (player->mIsBankPlayer != 0) {
            driverResult = SNDautovol(player->mRequests[0].mHandle, fadeMs / 10, targetVolume);
        } else {
            driverResult = SNDSTRM_fadeVolume(player->mHandle, fadeMs, targetVolume);
        }
        SNDSYS_leavecritical();
    }
    return driverResult;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_setVolume);
#ifdef SKIP_ASM
/**
 * Sets a Pathfinder player slot's volume when no fade is pending; only while the audio system's
 * mPathfinderCanChangeVolume is set.
 *
 * Returns 0 at once when gSSXAudio's mPathfinderCanChangeVolume (cAudioInterface::bxAudio) is 0. Refreshes the status
 * when the slot is dirty; when the fade target (+0x8) is unset or reached it clears it and, if v differs from the
 * current volume (+0xC) and both are >= 0, applies v with SNDvol (bank player) or SNDSTRM_setVolume (stream) inside the
 * critical section and stores it. A pending fade makes it return -8. Called by pathxSND_play and the Pathfinder
 * library.
 *
 * @param idx  the player-slot index
 * @param volume  the new volume
 * @return 0, or -8 while a fade is pending
 */
extern "C" int pathxSND_setVolume(int idx, int volume)
{
    tPathPlayer* player = pathxSND_players[idx];
    int result = 0;
    if (cAudioInterface::bxAudio()->mPathfinderCanChangeVolume == 0) return 0;
    if (player->mDirty != 0) {
        pathxSND_refreshAll(0);
    }
    int cur = player->mVolume;
    if (player->mFadeTarget < 0 || player->mFadeTarget == cur) {
        player->mFadeTarget = -1;
        if (cur != volume && volume >= 0 && cur >= 0) {
            SNDSYS_entercritical();
            if (player->mIsBankPlayer != 0) {
                SNDvol(player->mRequests[0].mHandle, volume);
            } else {
                SNDSTRM_setVolume(player->mHandle, volume);
            }
            SNDSYS_leavecritical();
            player->mVolume = volume;
        }
    } else {
        result = -8;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_setPaused);
#ifdef SKIP_ASM
/**
 * Pauses or resumes a Pathfinder player slot by its pitch multiplier.
 *
 * With reset set it saves the play options' pitchmult (+0x3C) in +0x18 and applies 0 (stops playback); otherwise it
 * applies the saved +0x18. Uses SNDpitchmult on a bank player's request-0 sound, SNDSTRM_pitchmult on a stream, inside
 * the critical section, then marks the slot dirty. Called by the Pathfinder library (PATH_setPaused).
 *
 * @param idx  the player-slot index
 * @param reset  nonzero to pause (pitch 0), 0 to restore the saved pitch
 * @return 0
 */
extern "C" int pathxSND_setPaused(int idx, int reset)
{
    tPathPlayer* player = pathxSND_players[idx];
    unsigned short pitchMult;
    if (reset != 0) {
        pitchMult = 0;
        player->mSavedPitchMult = player->mPlayOpts.pitchmult;
    } else {
        pitchMult = player->mSavedPitchMult;
    }
    SNDSYS_entercritical();
    if (player->mIsBankPlayer != 0) {
        SNDpitchmult(player->mRequests[0].mHandle, pitchMult);
    } else {
        SNDSTRM_pitchmult(player->mHandle, pitchMult);
    }
    SNDSYS_leavecritical();
    player->mDirty = 1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/pathfinderplat", pathxSND_stop);
#ifdef SKIP_ASM
/**
 * Stops a Pathfinder player slot: SNDstop on a bank player's request-0 sound, SNDSTRM_purge on a stream.
 *
 * Inside the critical section; then marks the slot dirty. Called by the Pathfinder library (PATH_stopVoices,
 * PATHI_settleFades).
 *
 * @param idx  the player-slot index
 * @return 0
 */
extern "C" int pathxSND_stop(int idx)
{
    tPathPlayer* player = pathxSND_players[idx];
    SNDSYS_entercritical();
    if (player->mIsBankPlayer != 0) {
        SNDstop(player->mRequests[0].mHandle);
    } else {
        SNDSTRM_purge(player->mHandle);
    }
    SNDSYS_leavecritical();
    player->mDirty = 1;
    return 0;
}
#endif
