/**
 * @file packmusic.cpp
 * @brief Song packs: SSX Tricky's interactive songs, converted from the player's own disc, in SSX 3's song list
 *        (round MI's prototype; the design: the round's DESIGN.md).
 *
 * A pack is a folder the file overlay mounts (host/plat/overlay.c: SSX3_MOUNTS or mounts.txt) holding
 * DATA/AUDIO/<PACK>/<song>.MPF and .MUS (tools/tracks/music_convert.py writes them from the player's own Tricky files:
 * the maps converted from Pathfinder version 3 to SSX 3's version 4, the EA-XA streams as they are) and a MUSIC.INF in
 * SSX 3's syntax, read here from the host path SSX3_DEV_MUSIC (a development switch while the packs have no installer;
 * round MI).
 *
 * - music_songs (cMusicSys's constructor, at its end): the pack's songs join the list right after the front-end songs
 *   and are counted with them (mNumFESongs). So the custom playlist (cFEStateRequestLine, cMusicSys::SetActiveSongs:
 *   the first mNumFESongs songs) lists them, off until the player ticks them; Radio BIG's list (playlist.inf's SONG
 *   names, cSSXAudio::SelectPlayList) never names them, so the default mode plays SSX 3's own songs only. The
 *   songs after the front-end ones (the menus' and the peaks' themes) move up: the game finds those by name
 *   (cMusicSys::StartSong). At most 64 songs in all: the song masks (the playlist, the profile's words) are 64 bits.
 * - music_song_path (cSongInstance's constructor): a pack song's files are "<folder><name>" (the pack's FOLDER, e.g.
 *   "data/audio/tricky/"), plain names the overlay serves, instead of the music big's members.
 * - music_owned_songs (cFEStateRequestLine's constructor): outside the store the pack's songs are owned (no
 *   purchase), so the playlist shows them with SSX 3's own and Cross toggles them. In the store they are left
 *   unowned: the store gives songs free while fewer than 6 are owned, and pack songs must not use that up.
 *   music_owned_save clears their bits before the screen stores the owned songs in the profile.
 * - SSX3_DEV_SONG=<song name> (a development switch): every pick (cSSXAudio::PickRandomSong, after the shuffle) plays
 *   that song, to test one song in any event.
 * Nothing happens without SSX3_DEV_MUSIC: the classic game is untouched.
 */
#define SKIP_ASM 1
#define HOST 1
#include <stdio.h>
#include <string.h>

extern "C" char* getenv(const char* name);              // not <stdlib.h>: its int64_t clashes with common.h's
extern "C" int atoi(const char* s);
extern "C" double atof(const char* s);

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "sound/ssxaudio.h"
#include "sound/songinstance.h"
#pragma clang diagnostic pop

#include "../host/plat/hostlog.h"
#include "pc_hook.h"

extern "C" void PcPackMusicDevPick(cMusicSys* m);
extern "C" void PcPackMusicTrace(void);
extern "C" void SNDSYS_entercritical(void);
extern "C" void SNDSYS_leavecritical(void);
extern "C" unsigned char PATHI_players[];        // the Pathfinder players (4 x 0x928: src/ealib/seg_2B4578.c)
extern "C" int PcRaceTick(void);                 // pc/net/race.cpp

void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");

namespace {

const int kMaxSongs = 64;
const int kPackBig = 0x50;              // mSongBig of a pack song: neither music.big (1) nor music2.big (2)
const int kMaxPackSongs = 32;

struct sPackSong {
    char section[11];
    char title[100], artist[100], album[100];
    char pathData[0x20], musData[0x20];
    float bpm;
    int pathLevel;
    int category[5];
};

struct sState {
    char folder[0x40];                  // "data/audio/tricky/"
    sPackSong songs[kMaxPackSongs];
    int count;
    int first, added;                   // the pack songs' indices in the song list
    bool loaded;
} s;

int Lower(int c)
{
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

/** strcasecmp's result, ASCII only (no <strings.h>: the win32 runtime's spelling differs). */
int NoCase(const char* a, const char* b)
{
    while (*a && Lower(*a) == Lower(*b))
        a++, b++;
    return Lower((unsigned char)*a) - Lower((unsigned char)*b);
}

char* Trim(char* p)
{
    while (*p == ' ' || *p == '\t')
        p++;
    char* e = p + strlen(p);
    while (e > p && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n'))
        *--e = 0;
    if (*p == '"') {
        p++;
        char* q = strchr(p, '"');
        if (q)
            *q = 0;
    }
    return p;
}

void Copy(char* dst, int cap, const char* src)
{
    snprintf(dst, cap, "%s", src);
}

/** The pack's MUSIC.INF (SSX 3's keys: TITLE, ARTIST, ALBUM, PATHDATA, MUSDATA, BPM, PATHLEVEL, CATEGORY; [GLOBAL]'s
 *  FOLDER). */
bool Load(const char* path)
{
    FILE* f = fopen(path, "rb");
    if (!f) {
        HostLog("music", "packs: cannot read %s", path);
        return false;
    }
    Copy(s.folder, sizeof s.folder, "data/audio/tricky/");
    char line[512];
    sPackSong* cur = 0;
    bool global = false;
    while (fgets(line, sizeof line, f)) {
        char* hash = strchr(line, '#');
        if (hash)
            *hash = 0;
        char* p = Trim(line);
        if (!*p)
            continue;
        if (*p == '[') {
            char* e = strchr(p, ']');
            if (!e)
                continue;
            *e = 0;
            global = strcmp(p + 1, "GLOBAL") == 0;
            cur = 0;
            if (global)
                continue;
            if (s.count >= kMaxPackSongs) {
                HostLog("music", "packs: %s: more than %d songs, the rest left out", path, kMaxPackSongs);
                break;
            }
            cur = &s.songs[s.count++];
            memset(cur, 0, sizeof *cur);
            Copy(cur->section, sizeof cur->section, p + 1);
            cur->bpm = 120.0f;
            cur->pathLevel = 100;
            continue;
        }
        char* eq = strchr(p, '=');
        if (!eq)
            continue;
        *eq = 0;
        char* key = Trim(p);
        char* val = Trim(eq + 1);
        if (global) {
            if (!NoCase(key, "FOLDER"))
                Copy(s.folder, sizeof s.folder, val);
            continue;
        }
        if (!cur)
            continue;
        if (!NoCase(key, "TITLE"))
            Copy(cur->title, sizeof cur->title, val);
        else if (!NoCase(key, "ARTIST"))
            Copy(cur->artist, sizeof cur->artist, val);
        else if (!NoCase(key, "ALBUM"))
            Copy(cur->album, sizeof cur->album, val);
        else if (!NoCase(key, "PATHDATA"))
            Copy(cur->pathData, sizeof cur->pathData, val);
        else if (!NoCase(key, "MUSDATA"))
            Copy(cur->musData, sizeof cur->musData, val);
        else if (!NoCase(key, "BPM"))
            cur->bpm = (float)atof(val);
        else if (!NoCase(key, "PATHLEVEL"))
            cur->pathLevel = atoi(val);
        else if (!NoCase(key, "CATEGORY")) {
            int c = atoi(val);
            if (c >= 0 && c < 5)
                cur->category[c] = 1;
        }
    }
    fclose(f);
    for (int i = 0; i < s.count; i++)
        if (!s.songs[i].pathData[0] || !s.songs[i].musData[0]) {
            HostLog("music", "packs: %s: song %s has no PATHDATA or MUSDATA, left out", path, s.songs[i].section);
            memmove(&s.songs[i], &s.songs[i + 1], (size_t)(s.count - i - 1) * sizeof s.songs[0]);
            s.count--, i--;
        }
    return true;
}

/** Moves song @p from of the list to @p to (every per-song array and the active bit). */
void MoveSong(cMusicSys* m, int from, int to)
{
    m->mSongConfig[to] = m->mSongConfig[from];
    memcpy(m->mSongName[to], m->mSongName[from], sizeof m->mSongName[0]);
    memcpy(m->mCategory[to], m->mCategory[from], sizeof m->mCategory[0]);
    memcpy(m->mDisplaySongName[to], m->mDisplaySongName[from], sizeof m->mDisplaySongName[0]);
    memcpy(m->mDisplaySongArtist[to], m->mDisplaySongArtist[from], sizeof m->mDisplaySongArtist[0]);
    memcpy(m->mDisplaySongAlbum[to], m->mDisplaySongAlbum[from], sizeof m->mDisplaySongAlbum[0]);
    const ulong bit = (ulong)1 << to;
    m->mActiveMap = (m->mActiveMap & ~bit) | ((((ulong)m->mActiveMap >> from) & 1) << to);
}

bool IsPackSong(int i)
{
    return i >= s.first && i < s.first + s.added;
}

} // namespace

extern "C" void PcHook_music_songs(struct cMusicSys* m)
{
    const char* inf = getenv("SSX3_DEV_MUSIC");
    if (!inf || !*inf || s.loaded)
        return;
    s.loaded = true;
    if (!Load(inf) || !s.count)
        return;
    const int fe = m->mNumFESongs, n = m->mNumSongs;
    int room = kMaxSongs - n;
    int k = s.count < room ? s.count : room;
    if (k < s.count)
        HostLog("music", "packs: %d of %d songs fit (64 songs in all: SSX 3 has %d)", k, s.count, n);
    if (k <= 0)
        return;
    for (int i = n - 1; i >= fe; i--)       // the songs after the front-end ones move up by k
        MoveSong(m, i, i + k);
    for (int j = 0; j < k; j++) {
        const sPackSong& p = s.songs[j];
        const int i = fe + j;
        cSongConfiguration* c = new ("cSongConfiguration", 0, 0) cSongConfiguration;
        Copy(c->mPathData, sizeof c->mPathData, p.pathData);
        Copy(c->mMusData, sizeof c->mMusData, p.musData);
        c->mBPM = p.bpm;
        c->mPathlevel = p.pathLevel;
        c->mSongBig = kPackBig;
        m->mSongConfig[i] = c;
        Copy(m->mSongName[i], sizeof m->mSongName[0], p.section);
        for (int q = 0; q < 5; q++)
            m->mCategory[i][q] = p.category[q];
        Copy(m->mDisplaySongName[i], sizeof m->mDisplaySongName[0], p.title);
        Copy(m->mDisplaySongArtist[i], sizeof m->mDisplaySongArtist[0], p.artist);
        Copy(m->mDisplaySongAlbum[i], sizeof m->mDisplaySongAlbum[0], p.album);
        m->mActiveMap |= (ulong)1 << i;
    }
    m->mNumSongs = n + k;
    m->mNumFESongs = fe + k;
    s.first = fe;
    s.added = k;
    HostLog("music", "packs: %d songs from %s (folder %s) at %d..%d; front-end songs %d, songs %d", k, inf, s.folder,
            fe, fe + k - 1, m->mNumFESongs, m->mNumSongs);
}

extern "C" void PcHook_music_song_path(char* path, struct cSongConfiguration* config)
{
    if (!config || config->mSongBig != kPackBig)
        return;
    snprintf(path, 0x40, "%s", s.folder);
}

extern "C" void PcHook_music_owned_songs(unsigned long long* owned, int inStore)
{
    if (inStore)                        // the store's first songs are free while fewer than 6 are owned: not counted
        return;
    for (int j = 0; j < s.added; j++)
        *owned |= 1ull << (s.first + j);
}

extern "C" void PcHook_music_owned_save(unsigned long long* owned)
{
    for (int j = 0; j < s.added; j++)
        *owned &= ~(1ull << (s.first + j));
}

extern "C" void PcPackMusicDevPick(cMusicSys* m)
{
    static int song = -2;
    if (song == -2) {
        song = -1;
        const char* want = getenv("SSX3_DEV_SONG");
        if (want && *want) {
            for (int i = 0; i < m->mNumSongs; i++)
                if (!NoCase(m->mSongName[i], want))
                    song = i;
            HostLog("music", "packs: SSX3_DEV_SONG %s: song %d%s", want, song, song < 0 ? " (none: left alone)" : "");
        }
    }
    if (song >= 0) {
        HostLog("music", "packs: pick %d replaced by %d '%s'%s", m->mCurrentSongNum, song, m->mSongName[song],
                IsPackSong(song) ? " (a pack song)" : "");
        m->mCurrentSongNum = song;
    }
}

/**
 * SSX3_DEV_MUSIC_NODES=1 (a development switch, round MI): each game frame, the song's main path (Pathfinder player
 * 0x11000000: pathId +0x30, map +0x34, node offsets +0x38, voices +0x58) is read under the sound system's lock, and
 * each new node of voice 0 (+0x36) is logged with its part (the node's group, h2 bits 5-10) and sample: the converted
 * map's sections moving.
 */
extern "C" void PcPackMusicTrace(void)
{
    static int on = -1;
    static int last = -2;
    if (on < 0) {
        const char* e = getenv("SSX3_DEV_MUSIC_NODES");
        on = e && *e && *e != '0';
    }
    if (!on)
        return;
    int node = -1, type = 0, group = -1;
    SNDSYS_entercritical();
    for (int i = 0; i < 4; i++) {
        unsigned char* p = PATHI_players + i * 0x928;
        const unsigned int id = *(unsigned int*)(p + 0x30);
        char* map = *(char**)(p + 0x34);
        if (!map || (id & 0xFF000000u) != 0x11000000u)
            continue;
        unsigned char* v = *(unsigned char**)(p + 0x58);
        const short* offs = *(short**)(p + 0x38);
        if (v && offs) {
            node = *(short*)(v + 0x36);
            if (node >= 0) {
                const unsigned char* rec = (const unsigned char*)map + offs[node] * 4;
                type = *(const short*)rec;
                group = (*(const unsigned short*)(rec + 2) >> 5) & 0x3F;
            }
        }
        break;
    }
    SNDSYS_leavecritical();
    if (node == last)
        return;
    last = node;
    HostLog("music", "path node %d: %s %d, part %d at race tick %d", node, type > 0 ? "sample" : "control", type,
            group, PcRaceTick());
}
