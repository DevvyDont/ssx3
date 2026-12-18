#ifndef SOUND_SONGMASK_H
#define SOUND_SONGMASK_H

// tSongMask: a set of songs of cMusicSys's song list, one bit per song (the active songs, the playlist, the owned
// songs). The PS2's is a 64-bit word (ulong), as retail's code has it: SSX 3's music.inf names 45 songs, at most 64.
// Round MI2 (docs/tracks/MUSIC.md; memory pc-raise-hardware-limits): the host build's song list holds 128 songs, SSX
// 3's and the song packs' (SSX Tricky's and SSX (2000)'s event songs, pc/packmusic.cpp), so its tSongMask is two
// words. The code spells a mask's bit SONG_BIT(i) and a mask read as the signed word some retail callers use
// SONG_MASK_S64(m); both are the PS2's own expressions there, so the PS2 build is byte-identical.
//   kMaxSongs        the song list's size: 64 on the PS2, 128 on the host
//   tSongMask        the mask (PS2: ulong); tSongMaskS: a mask passed where retail passes an int64_t
//   SONG_BIT(i)      the mask of song i alone (PS2: (ulong)1 << i; SONG_BIT_S64: (int64_t)1 << i)
//   SONG_MASK_S64(m) the mask m where retail reads it through an int64_t pointer (PS2: *(int64_t*)&m)
//   SONG_S64(m), SONG_U64(m)  the mask m where retail casts it to int64_t / ulong (PS2: (int64_t)m, (ulong)m)
//   SONG_PROFILE(m)  the memory card profile's 64-bit word of mask m (the character's iPlayList / iOwnedSongList:
//                    SSX 3's songs only, exactly as the PS2 saves them; the host's packs' songs are kept in the PC's
//                    settings by name: pc/packmusic.cpp). PS2: m.
//   SONG_STORE(m)    the mask m as the lodge's store counts it (round MI3): SSX 3's songs only. The playlist screen
//                    lists the packs' songs as owned, in the store too, but its free songs (the first 6 while fewer
//                    are owned), their markers, the buy buttons, the help and the purchases count SSX 3's owned
//                    songs alone, as on the PS2. PS2: m.
// A host mask reads like the PS2's word where the code tests a bit, (m >> i) & 1, and combines masks with | & ~ ^.
// It has no conversion to an integer, and a 64-bit word masked with it fails to compile, so no 64-bit use is missed.
// C++98 (the host build's gnu++98).

#include "common.h"

#if defined(HOST) && defined(__cplusplus)
enum { kMaxSongs = 128 };

struct tSongMask {
    unsigned long long lo;      ///< songs 0..63
    unsigned long long hi;      ///< songs 64..127

    /** The songs' bits the profile word keeps (pc/packmusic.cpp: SSX 3's own; all bits without packs). */
    static unsigned long long sProfileBits;

    tSongMask() : lo(0), hi(0) {}
    tSongMask(unsigned long long word) : lo(word), hi(0) {}    ///< a 64-bit word: songs 0..63 (a profile's, or 0)
    static tSongMask Bit(int i)
    {
        tSongMask m;
        if (i >= 0 && i < 64)
            m.lo = 1ull << i;
        else if (i >= 64 && i < 128)
            m.hi = 1ull << (i - 64);
        return m;
    }
    tSongMask operator>>(int n) const
    {
        tSongMask m;
        if (n <= 0)
            return *this;
        if (n < 64) {
            m.lo = lo >> n | hi << (64 - n);
            m.hi = hi >> n;
        } else if (n < 128) {
            m.lo = hi >> (n - 64);
        }
        return m;
    }
    tSongMask operator<<(int n) const
    {
        tSongMask m;
        if (n <= 0)
            return *this;
        if (n < 64) {
            m.hi = hi << n | lo >> (64 - n);
            m.lo = lo << n;
        } else if (n < 128) {
            m.hi = lo << (n - 64);
        }
        return m;
    }
    /** (m >> i) & 1: the low bits of the mask as an int (a bit test's result). */
    int operator&(int b) const { return (int)(lo & (unsigned long long)(unsigned int)b); }
    int operator&(unsigned int b) const { return (int)(lo & b); }
    tSongMask operator&(const tSongMask& b) const { tSongMask m; m.lo = lo & b.lo; m.hi = hi & b.hi; return m; }
    tSongMask operator|(const tSongMask& b) const { tSongMask m; m.lo = lo | b.lo; m.hi = hi | b.hi; return m; }
    tSongMask operator^(const tSongMask& b) const { tSongMask m; m.lo = lo ^ b.lo; m.hi = hi ^ b.hi; return m; }
    tSongMask operator~() const { tSongMask m; m.lo = ~lo; m.hi = ~hi; return m; }
    tSongMask& operator|=(const tSongMask& b) { lo |= b.lo; hi |= b.hi; return *this; }
    tSongMask& operator&=(const tSongMask& b) { lo &= b.lo; hi &= b.hi; return *this; }
    bool operator==(const tSongMask& b) const { return lo == b.lo && hi == b.hi; }
    bool operator!=(const tSongMask& b) const { return !(*this == b); }
    bool operator!() const { return !lo && !hi; }
    /** The profile word: songs 0..63 that are SSX 3's own (sProfileBits). */
    unsigned long long Profile() const { return lo & sProfileBits; }

private:                        // a 64-bit word is no mask (C++98's deleted functions: declared, never defined)
    int operator&(long long) const;
    int operator&(unsigned long long) const;
};
typedef tSongMask tSongMaskS;
#define SONG_BIT(i) tSongMask::Bit(i)
#define SONG_BIT_S64(i) tSongMask::Bit(i)
#define SONG_MASK_S64(m) (m)
#define SONG_S64(m) (m)
#define SONG_U64(m) (m)
#define SONG_PROFILE(m) ((m).Profile())
#define SONG_STORE(m) (tSongMask((m).Profile()))
#else
enum { kMaxSongs = 64 };
typedef ulong tSongMask;
typedef int64_t tSongMaskS;
#define SONG_BIT(i) ((ulong)1 << (i))
#define SONG_BIT_S64(i) ((int64_t)1 << (i))
#define SONG_MASK_S64(m) (*(int64_t*)&(m))
#define SONG_S64(m) ((int64_t)(m))
#define SONG_U64(m) ((ulong)(m))
#define SONG_PROFILE(m) (m)
#define SONG_STORE(m) (m)
#endif /* HOST && __cplusplus */

#endif /* SOUND_SONGMASK_H */
