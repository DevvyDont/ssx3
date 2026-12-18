// pc/musicorder.cpp: the setting music_order, the order the playlist's songs come in: Shuffle (the default) or Classic
// (round SHF, fork issue #95; docs/port/AUDIO.md "The music order", docs/port/OPTIONS.md "Round SHF"). Host build only.
//
// The PS2's pick (cSSXAudio::PickRandomSong, src/sound/bankmanager.cpp): a random start among the songs, 1 to 10 steps
// to the next active song of the event's category, one more step if that is the song that last started
// (mLastPlaylistSong). Any song of the pool but the current one, so a song comes back two songs later about once in
// (pool - 1): 16 % in the backcountry's 7 songs, 12 % in Super Pipe's 9, 25 % with a 5-song playlist. Classic keeps it.
//
// Shuffle: a bag per pool. The pool is what the PS2's pick steps through (cMusicSys::NextActiveSong(1, category)): the
// active songs (the radio's, or the player's EA Trax playlist) of the event's category (cSSXAudio::GetSongCategory),
// or every active song when the playlist has none of that category. Its bag holds the songs not yet heard this cycle;
// the next song comes from the bag, so no song comes again until every other song of the pool has played; an empty
// bag is filled again with the whole pool. Never one of the last two songs heard when the pool has 3 songs or more
// (a new cycle never starts with the song that just played, nor with the one before it, and its second song is not
// the old cycle's last): no A-B-A either, across a refill too. A song that starts is struck from every bag holding it
// (a song heard in a race is not the next Slopestyle event's first). The bags last the session (this process).
// Which song: the PS2's own pick when the bag allows it, else one drawn at random from the bag with this file's own
// generator. A pool of one song (a request line's, or a playlist's only song of the category) keeps the PS2's pick.
// Every pick passes here: the race's (the countdown, the gate, a heat's), the career's transition spots' and Free
// Ride's reset switch (pc/freeridemusic.cpp: SwitchToNextSong picks), the radio's mode and playlist changes. The
// mountain radio (the peaks' ambience) and the stations' peak themes pick nothing: unchanged. So is the front end.
//
// Determinism: the hook (music_pick) runs at PickRandomSong's end, after the PS2's pick has drawn its two numbers from
// BXrand (cSoundSys_SndRand) as always, so Shuffle and Classic draw the same; the replacement comes from this file's
// generator (xorshift64*, seeded from BXrandom's state at the first pick: read, never drawn), and it writes only
// cMusicSys::mCurrentSongNum, the music system's, which lives with the sound subsystem in the presentation pool
// (outside the rollback set and the state hash). Online, each machine hears its own setting's songs: presentation.
// A pick is never run again in a re-simulation (the sound seam, pc/net/sndseam.cpp; the render's music triggers keep
// their own state); should one be, it gets the first run's song and the bags are left alone.
// classic = 1 gives Classic. The setting is read at each pick (the PC's Sound Options row applies at the next pick).
// SSX3_MUSIC_TRACE=0 (the music trace's switch, pc/net/netglue.cpp) silences the pick lines.
#define SKIP_ASM 1
#define HOST 1
#include <stdio.h>
#include <string.h>

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "sound/ssxaudio.h"
#pragma clang diagnostic pop

#include "../host/plat/hostlog.h"
#include "classic.h"
#include "net/rollback.h"
#include "pc_hook.h"

extern "C" char* getenv(const char* name);              // not <stdlib.h>: its ulong clashes with common.h's
extern "C" unsigned int BXrandom[6];                    // bx/bxrandom.cpp: the presentation's generator (read only)
extern "C" int PcRaceTick(void);                        // pc/net/race.cpp
extern "C" void PcPackMusicDevPick(cMusicSys* m);       // pc/packmusic.cpp

namespace {

enum { kCategories = 5, kBags = 8 };     // kMaxSongs: include/sound/songmask.h (128 on the host: round MI2)

/** A pool's shuffle bag. */
struct sBag {
    tSongMask pool;             ///< the pool's songs, a bit each (none: a free slot)
    tSongMask heard;            ///< the songs heard this cycle (the rest of the pool is the bag)
    unsigned int cycle;         ///< refills so far (the first fill is cycle 0)
    unsigned int used;          ///< the pick count at its last use (the least used slot is taken for a new pool)
};

struct sOrder {
    sBag bags[kBags];
    int recent[2];              ///< the last two songs heard, newest first (-1: none)
    unsigned int picks;         ///< picks seen (Shuffle or Classic)
    uint64_t rng;               ///< the generator's state (0: not seeded yet)
    int shuffle;                ///< the setting as last logged (-1: not yet)
    int lastGame, lastChosen;   ///< the last first-run pick: the PS2's song and the one played (re-simulations)
    int trace;                  ///< SSX3_MUSIC_TRACE (-1: not read; 0: off)
};
sOrder s = {{}, {-1, -1}, 0, 0, -1, -1, -1, -1};

tSongMask Bit(int song)
{
    return tSongMask::Bit(song);        // none outside 0 .. kMaxSongs - 1
}

bool Any(const tSongMask& set)
{
    return !!set;
}

int Count(const tSongMask& set)
{
    return __builtin_popcountll(set.lo) + __builtin_popcountll(set.hi);
}

/** The generator's next number (xorshift64*), seeded from BXrandom's state at the first use (read, not drawn). */
uint64_t Next()
{
    if (!s.rng) {
        uint64_t seed = 0x9E3779B97F4A7C15ull;
        for (int i = 0; i < 6; i++)
            seed = (seed ^ BXrandom[i]) * 0xBF58476D1CE4E5B9ull;
        s.rng = seed ? seed : 0x2545F4914F6CDD1Dull;
    }
    s.rng ^= s.rng >> 12;
    s.rng ^= s.rng << 25;
    s.rng ^= s.rng >> 27;
    return s.rng * 0x2545F4914F6CDD1Dull;
}

/** One of the songs of @p set (not empty), each as likely. */
int Draw(tSongMask set)
{
    const uint64_t n = (uint64_t)Count(set);
    const uint64_t limit = ~0ull - ~0ull % n;       // no modulo bias
    uint64_t r;
    do
        r = Next();
    while (r >= limit);
    uint64_t k = r % n;
    for (int w = 0; w < 2; w++) {
        uint64_t word = w ? set.hi : set.lo;
        for (; word; word &= word - 1, k--)
            if (!k)
                return __builtin_ctzll(word) + 64 * w;
    }
    return -1;                                       // not reached: k < the set's count
}

/**
 * The pool PickRandomSong steps through (cMusicSys::NextActiveSong(1, category)): the active songs of @p category, or
 * every active song when none of that category is active.
 */
tSongMask Pool(cMusicSys* m, int category)
{
    const int n = m->mNumSongs < kMaxSongs ? m->mNumSongs : kMaxSongs;
    const bool filter = category >= 0 && category < kCategories && m->mCategoryCount[category] != 0;
    const tSongMask active = m->mActiveMap;
    tSongMask pool;
    for (int i = 0; i < n; i++)
        if (((active >> i) & 1) && (!filter || m->mCategory[i][category]))
            pool |= Bit(i);
    return pool;
}

/** @p pool's bag: its own, else a new one in the least used slot. */
sBag& BagOf(const tSongMask& pool)
{
    sBag* oldest = &s.bags[0];
    for (int i = 0; i < kBags; i++) {
        if (s.bags[i].pool == pool)
            return s.bags[i];
        if (s.bags[i].used < oldest->used)
            oldest = &s.bags[i];
    }
    *oldest = sBag();
    oldest->pool = pool;
    return *oldest;
}

/** The song that last started (mLastPlaylistSong) is heard: the newest of the last two, struck from every bag. */
void Heard(int song)
{
    if (song < 0 || song >= kMaxSongs || song == s.recent[0])
        return;
    s.recent[1] = s.recent[0];
    s.recent[0] = song;
    for (int i = 0; i < kBags; i++)
        if (Any(s.bags[i].pool & Bit(song)))
            s.bags[i].heard |= Bit(song);
}

/** The setting music_order: 1 Shuffle (the default), 0 Classic (classic = 1 too); logged when it changes. */
int ShuffleOn()
{
    const int on = strcmp(PcSettingOr("music_order", "classic"), "classic") != 0;
    if (on != s.shuffle)
        HostLog("music", "music_order %s: %s", on ? "shuffle" : "classic",
                on ? "no song again until the rest of its pool has played, never one of the last two"
                   : "the PS2's order (any song but the current one)");
    s.shuffle = on;
    return on;
}

/** The song's short name (the music .ini's section), or "-". */
const char* Name(cMusicSys* m, int song, char* out)
{
    if (song < 0 || song >= kMaxSongs || song >= m->mNumSongs)
        return "-";
    memcpy(out, m->mSongName[song], 11);
    out[11] = 0;
    return out;
}

bool Trace()
{
    if (s.trace < 0) {
        const char* e = getenv("SSX3_MUSIC_TRACE");
        s.trace = !(e && e[0] == '0');
    }
    return s.trace != 0;
}

}  // namespace

/**
 * Round SHF, hook music_pick (cSSXAudio::PickRandomSong, at its end: the PS2's pick is in mCurrentSongNum, its random
 * draws taken): with Shuffle, the song may be replaced from the pool's bag (the file comment).
 */
extern "C" void PcHook_music_pick(struct cSSXAudio* audio)
{
    cMusicSys* m = audio;
    const int game = m->mCurrentSongNum;
    if (PcRollbackResimulating()) {             // not expected (the sound seam): the first run's song, bags untouched
        if (game == s.lastGame && s.lastChosen >= 0)
            m->mCurrentSongNum = s.lastChosen;
        HostLog("music", "pick in a re-simulation at race tick %d: song %d (the first run's)", PcRaceTick(),
                m->mCurrentSongNum);
        return;
    }
    s.picks++;
    Heard(audio->mLastPlaylistSong);
    const int shuffle = ShuffleOn();
    const int category = audio->GetSongCategory();
    const tSongMask pool = Pool(m, category);
    int chosen = game;
    const char* how = "the PS2's";
    sBag* bag = 0;
    if (!shuffle) {
        how = "classic";
    } else if (Count(pool) < 2) {
        how = "kept (a pool of one)";
    } else {
        bag = &BagOf(pool);
        bag->used = s.picks;
        tSongMask left = pool & ~bag->heard;
        if (!left) {                            // every song heard: a new cycle
            bag->heard = tSongMask();
            bag->cycle++;
            left = pool;
        }
        const tSongMask last = Bit(s.recent[0]), before = Bit(s.recent[1]);
        tSongMask candidates = left & ~(last | before);
        if (!candidates)
            candidates = left & ~last;
        if (!candidates)
            candidates = pool & ~last;
        if (Any(candidates & Bit(game))) {
            how = "kept";
        } else if (Any(candidates)) {
            chosen = Draw(candidates);
            how = "replaced";
        }
    }
    m->mCurrentSongNum = chosen;
    PcPackMusicDevPick(m);                      // SSX3_DEV_SONG (pc/packmusic.cpp, round MI)
    chosen = m->mCurrentSongNum;
    s.lastGame = game;
    s.lastChosen = chosen;
    if (Trace()) {
        char a[12], b[12];
        HostLog("music", "pick %u (%s): song %d '%s', %s (the PS2's %d '%s'); category %d, pool %d songs "
                "%016llx%016llx, "
                "%d left in the bag, cycle %u; last heard %d, %d; race tick %d", s.picks,
                shuffle ? "shuffle" : "classic", chosen, Name(m, chosen, a), how, game, Name(m, game, b), category,
                Count(pool), pool.hi, pool.lo, bag ? Count(pool & ~bag->heard) : -1, bag ? bag->cycle : 0u,
                s.recent[0], s.recent[1], PcRaceTick());
    }
}
