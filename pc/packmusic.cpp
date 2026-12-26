/**
 * @file packmusic.cpp
 * @brief Song packs: other SSX games' interactive event songs, converted from the player's own discs, in SSX 3's song
 *        list (rounds MI and MI2; docs/tracks/MUSIC.md).
 *
 * A Track Pack converted from the player's SSX Tricky disc holds its songs (tools/tracks/convert_pack.py, after the
 * courses: music_convert.py convert_disc) in DATA/AUDIO/TRICKY/: <song>.MPF (the Pathfinder map converted from version
 * 3 to SSX 3's version 4), <song>.MUS (Tricky's EA-XA stream as it is) and MUSIC.INF (SSX 3's keys: TITLE, ARTIST,
 * ALBUM from Tricky's jukebox, PATHDATA, MUSDATA, BPM, PATHLEVEL, CATEGORY; [GLOBAL] FOLDER). The SSX (2000) pack
 * holds its songs the same way in DATA/AUDIO/SSX2000/ (music_og.py, round MO: version 1 maps, the streams' patches
 * realigned; the titles and artists from its credits; its gate drop restarts the intro, SSX (2000)'s own rule). The
 * packs are mounted at boot (host/plat/overlay.c: the installed Track Packs, SSX3_PACKS_DIR or SSX3_MOUNTS), and each
 * folder's MUSIC.INF is read through the overlay (kPackMusic). The race server's packs have no songs (convert_pack.py
 * --no-music): it never plays music.
 *
 * - music_songs (cMusicSys's constructor, at its end): the packs' songs join the list right after the front-end songs
 *   and are counted with them (mNumFESongs), so the custom playlist lists them (cFEStateRequestLine,
 *   cMusicSys::SetActiveSongs: the first mNumFESongs songs). Radio BIG's list (playlist.inf's SONG names,
 *   cSSXAudio::SelectPlayList) never names them: the default mode plays SSX 3's own songs only. The songs after the
 *   front-end ones (the menus' and the peaks' themes) move up; the game finds those by name (cMusicSys::StartSong).
 *   The host's song list holds kMaxSongs (128) songs, its masks two words (include/sound/songmask.h).
 * - music_song_path (cSongInstance's constructor): a pack song's files are "<folder><name>", plain names the overlay
 *   serves, instead of the music big's members.
 * - The playlist: the memory card profile's 64-bit words (iPlayList, iOwnedSongList) keep SSX 3's songs exactly as the
 *   PS2 saves them (SONG_PROFILE: tSongMask::sProfileBits, SSX 3's front-end songs); the packs' ticks are saved in the
 *   PC's settings (music_pack_songs: the songs' names, stable across conversions; one list for every character).
 *   music_playlist_load adds them where the profile's playlist is read; music_playlist_save writes them when the
 *   playlist screen closes.
 * - The playlist screen (cFEStateRequestLine) lists the packs' songs after SSX 3's (music_list_order), owned
 *   (music_owned_songs: ticked and unticked like any owned song, previewed, never a price or a purchase), outside the
 *   lodge and in it alike: there the screen runs as the store (mInStore: gInLodge, cRealFE::loadStartState's lodge
 *   state), whose rules count SSX 3's songs alone (SONG_STORE, include/sound/songmask.h: its 6 free songs while fewer
 *   are owned, their markers, the help, the buttons, the purchases; the prices and the cash are SSX 3's), round MI3.
 *   The audio options open the custom modes once a playlist exists (cFEStateAudioOptions::mCreatedRequestList: the
 *   profile's playlist has songs); a pack's ticked song counts too (music_playlist_created), so a playlist of pack
 *   songs alone can be played.
 * - music_active_songs: an empty list (a playlist of a pack's songs only, the pack since removed) gets Radio BIG's
 *   songs, where the PS2's next pick would loop for ever (cMusicSys::NextActiveSong finds no active song).
 * - The preview (music_preview: Square on a song in the playlist screen): SSX 3's own songs send their PREVIEW event to
 *   the menu song ("charsel", which cuts to a clip of the song and back); a pack song has no clip there, so it plays
 *   itself: the song's main part (event 0) at SSX Tricky's starting level (80), for kPreviewSeconds (SSX 3's clips run
 *   14-26 s, median 20), then its own fade (event 19: 3 s), then the menu song again (cSSXAudio::PlayCharSelSong). The
 *   menu song comes back at once when another song is previewed or the screen closes (an SSX 3 song's PREVIEW event
 *   then waits until the menu song plays, its path at a node: sent before, it silences the song, measured).
 * - The variants (music_ramp): SSX 3 drives its songs' selector by time, cSSXAudio::UpdateMusicRamp (0 to 127 over
 *   800-1,200 updates, back to 0 at a song's start, a wipeout and a reset: func_0028F108). A pack song's selector
 *   follows its own game's rule instead, which SSX Tricky (its ELF: 0x20ee58, 0x215220, 0x2117c4) and SSX (2000)
 *   (0x1f85a0, 0x1fcda0) share: at a song's start level 80; at the start of riding a random level 0-99 (their
 *   rand() % 100), as at a song's start while riding; then at every update while riding, with 2 riders or more, 99
 *   for the leader down to 0 for the last (99 - place * 99 / (riders - 1)), and alone, the boost meter
 *   (trunc(min(boost * 1.5, 1) * 99)). Both pass the level to Pathfinder as it is (Tricky 0x2c1288, SSX (2000)
 *   0x2280e8), here through the same selector (cMusicSys::SetVolume -> PATH_setVolume), written at every update in
 *   place of the ramp's. Both leave the level alone in one mode they number 10 (not identified; here the boost rule
 *   applies there too). The focus rider is the sound system's (GetFocusRider(-1); the watched rider while
 *   spectating: snd_focus_rider). Round MI5: the hook first runs an imported course's music markers, for every song
 *   (pc/tracks/music.cpp PcTracksMusicTick: the source course's race-line music codes, the zone and final-stretch
 *   states SSX 3's world painter sends on its own courses).
 * - Determinism: every hook here runs in the sound subsystem (presentation: outside the rollback set and the state
 *   hash). The game's state is only read (the riders' place and boost meter, the counts, the game state); the random
 *   level comes from this file's own generator (seeded once from BXrandom's state: read, never drawn). With or without
 *   a pack, cSSXAudio::PickRandomSong draws the same two numbers from BXrand (the song count only scales them).
 * - classic = 1: no pack's songs (the PS2's list); the empty-list guard stays (it only replaces an endless loop).
 * - Development switches: SSX3_DEV_SONG=<song> (every pick plays that song), SSX3_DEV_PREVIEW=<song>@<update>[,...]
 *   (cMusicSys::PreviewSong of that song at that audio update in the front end, "end" a pack song's preview's end as
 *   leaving the screen does: the preview's trace without the menus), SSX3_DEV_MUSIC_NODES=1 (the song's path nodes
 *   and the variants' level, logged as they change), SSX3_DEV_MUSIC_LEVEL=<0-99> (a pack song holds that level while
 *   riding, in place of the place / boost rules: 99 plays the leader's variants).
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
#include "ai/ai.h"
#include "ai/rider.h"
#include "main/game.h"
#include "main/gamestate.h"
#include "sound/ssxaudio.h"
#include "sound/songinstance.h"
#pragma clang diagnostic pop

#include "../host/plat/audioout.h"
#include "../host/plat/hostlog.h"
#include "../host/plat/overlay.h"
#include "../host/plat/settings.h"
#include "classic.h"
#include "pc_hook.h"

extern "C" void PcPackMusicDevPick(cMusicSys* m);
extern "C" void PcPackMusicSndUpdate(struct cSSXAudio* audio);
extern "C" void PcTracksMusicTick(struct cSSXAudio* audio, int pack);  // pc/tracks/music.cpp (round MI5)
extern "C" void SNDSYS_entercritical(void);
extern "C" void SNDSYS_leavecritical(void);
extern "C" unsigned char PATHI_players[];        // the Pathfinder players (4 x 0x928: src/ealib/snd/sserver.c)
extern "C" int PcRaceTick(void);                 // pc/net/race.cpp
extern "C" unsigned int BXrandom[6];             // bx/bxrandom.cpp: the presentation's generator (read only)
extern "C" cSSXAudio* cAudioInterface_bxAudio() __asm__("bxAudio__15cAudioInterface");
extern "C" cGame* cAudioInterface_getGame() __asm__("getGame__15cAudioInterface");
extern "C" void* cAudioInterface_getAI() __asm__("getAI__15cAudioInterface");
extern "C" int cAudioInterface_isInGame(void) __asm__("isInGame__15cAudioInterface");
cRider* cSSXAudio_GetFocusRider_p(void* self, int which) __asm__("GetFocusRider__9cSSXAudioi");

void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");

/** SONG_PROFILE's bits: every bit until a pack's songs take the places after SSX 3's front-end songs. */
unsigned long long tSongMask::sProfileBits = ~0ull;

namespace {

/** The packs' song folders, under DATA/AUDIO/ of a mounted pack, in list order: SSX Tricky's, SSX (2000)'s. */
const char* const kPackMusic[] = {"TRICKY", "SSX2000"};
enum { kFolders = sizeof kPackMusic / sizeof kPackMusic[0] };
const int kPackBig = 0x50;              // mSongBig of a pack song (+ its folder): neither music.big (1) nor 2
const int kMaxPackSongs = 80;
const int kStartLevel = 80;             // SSX Tricky's level at a song's start (its ELF: 0x215220)
const int kEventMain = 0;               // the converted map's event 0: the part the intro flows into
const int kEventFade = 19;              // SSX 3's fade out: a 3000 ms ramp, a 3100 ms wait, the voice cut
const double kPreviewSeconds = 20.0;    // SSX 3's preview clips: 13.7-26.2 s, median 20 s (charsel.mpf)
const double kFadeSeconds = 3.2;
const unsigned int kRestartUpdates = 15; // the menu song restarted: its PREVIEW event once it plays, this much later
const unsigned int kRestartWait = 600;  // ... or given up (logged) after this many audio updates (10 s)
const char kSettingTicks[] = "music_pack_songs";

struct sPackSong {
    char section[11];
    char title[100], artist[100], album[100];
    char pathData[0x20], musData[0x20];
    float bpm;
    int pathLevel;
    int category[5];
    int folder;                         ///< kPackMusic's index
};

struct sPreview {
    int song;                           ///< the song previewed (-1: none)
    cSongInstance* instance;            ///< its instance (another one playing ends the preview)
    double start;                       ///< its start (Now())
    bool fading;
    int next;                           ///< an SSX 3 song's preview asked for during it (-1: none)
    unsigned int nextAt;                ///< the audio update that sends it (the menu song playing again)
};

struct sDrive {
    cSongInstance* instance;            ///< the song the level was last set for
    int state;                          ///< the game state at the last update
    int level;                          ///< the level last set (-1: none)
    int rule;                           ///< the rule last set (0 start, 1 random, 2 place, 3 boost, 4 dev; -1 none)
    unsigned long long rng;             ///< the random level's generator (0: not seeded)
};

struct sState {
    char folders[kFolders][0x40];       ///< each folder's FOLDER ("data/audio/tricky/")
    sPackSong songs[kMaxPackSongs];
    int count;
    int first, added;                   ///< the pack songs' places in the song list
    bool loaded;
    sPreview preview;
    sDrive drive;
    unsigned int updates;               ///< audio updates (SSX3_DEV_PREVIEW)
    int trace;                          ///< SSX3_DEV_MUSIC_NODES (-1: not read)
} s = {{}, {}, 0, 0, 0, false, {-1, 0, 0, false, -1, 0}, {0, -1, -1, -1, 0}, 0, -1};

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

bool Trace()
{
    if (s.trace < 0) {
        const char* e = getenv("SSX3_DEV_MUSIC_NODES");
        s.trace = e && *e && *e != '0';
    }
    return s.trace != 0;
}

/** Removes song @p i of s.songs. */
void Drop(int i)
{
    memmove(&s.songs[i], &s.songs[i + 1], (size_t)(s.count - i - 1) * sizeof s.songs[0]);
    s.count--;
}

/** Folder @p folder's MUSIC.INF from the mounts (SSX 3's keys; [GLOBAL]'s FOLDER). @return the songs added */
int Load(int folder)
{
    static char text[64 * 1024];
    char path[64];
    snprintf(path, sizeof path, "/DATA/AUDIO/%s/MUSIC.INF", kPackMusic[folder]);
    const int mount = PlatOverlayMountOf(path);
    if (!mount)
        return 0;
    unsigned int size = 0;
    const long n = PlatOverlayReadPath(path, 0, text, sizeof text - 1, &size);
    if (n <= 0) {
        HostLog("music", "packs: %s: cannot read it", path);
        return 0;
    }
    if (size >= sizeof text)
        HostLog("music", "packs: %s: %u bytes, the first %d read", path, size, (int)sizeof text - 1);
    text[n] = 0;
    snprintf(s.folders[folder], sizeof s.folders[0], "data/audio/%s/", kPackMusic[folder]);
    const int before = s.count;
    sPackSong* cur = 0;
    bool global = false;
    for (char* line = text; line && *line;) {
        char* next = strchr(line, '\n');
        if (next)
            *next++ = 0;
        char* hash = strchr(line, '#');
        if (hash)
            *hash = 0;
        char* p = Trim(line);
        line = next;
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
            cur->folder = folder;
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
                Copy(s.folders[folder], sizeof s.folders[0], val);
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
    for (int i = before; i < s.count; i++)
        if (!s.songs[i].pathData[0] || !s.songs[i].musData[0]) {
            HostLog("music", "packs: %s: song %s has no PATHDATA or MUSDATA, left out", path, s.songs[i].section);
            Drop(i--);
        }
    HostLog("music", "packs: %s: %d songs (folder %s, mount %d)", path, s.count - before, s.folders[folder], mount);
    return s.count - before;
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
    const tSongMask bit = SONG_BIT(to);
    m->mActiveMap = (m->mActiveMap & ~bit) | (((m->mActiveMap >> from) & 1) ? bit : tSongMask());
}

bool IsPackSong(int i)
{
    return s.added > 0 && i >= s.first && i < s.first + s.added;
}

/** The pack songs' bits. */
tSongMask PackBits()
{
    tSongMask bits;
    for (int j = 0; j < s.added; j++)
        bits |= SONG_BIT(s.first + j);
    return bits;
}

/** The current song's index when a pack song plays, else -1. */
int PlayingPackSong(cMusicSys* m)
{
    return m->mSongPlaying && m->mSongInstance && IsPackSong(m->mCurrentSongNum) ? m->mCurrentSongNum : -1;
}

/** Seconds: the audio output's clock (frames written over the rate), else audio updates at 60 a second. */
double Now()
{
    const double t = AudioOutSeconds();
    return t >= 0 ? t : s.updates / 60.0;
}

/** Is name @p name in the comma list @p list (the setting's)? */
bool Listed(const char* list, const char* name)
{
    const size_t n = strlen(name);
    for (const char* p = list; *p;) {
        const char* e = strchr(p, ',');
        const size_t len = e ? (size_t)(e - p) : strlen(p);
        if (len == n && n && !strncmp(p, name, n))
            return true;
        if (!e)
            break;
        p = e + 1;
    }
    return false;
}

/** The menu song again (cSSXAudio::PlayCharSelSong: charsel, its tag, the screen's music state). */
void EndPreview(const char* why)
{
    if (s.preview.song < 0)
        return;
    HostLog("music", "preview of song %d ends (%s): the menu song again", s.preview.song, why);
    s.preview.song = -1;
    cAudioInterface_bxAudio()->PlayCharSelSong();
}

/**
 * The variants' level @p level by rule @p rule, written at every update (as UpdateMusicRamp writes its own: any other
 * write to the selector, a song's start or a wipeout's, lasts one update); logged when the rule changes, and at every
 * change with the trace on.
 */
void SetLevel(cMusicSys* m, int level, int rule, const char* detail)
{
    if ((rule != s.drive.rule || (Trace() && level != s.drive.level)))
        HostLog("music", "variants: level %d (%s%s) at race tick %d", level,
                rule == 0 ? "a song's start" : rule == 1 ? "random" : rule == 2 ? "the place"
                : rule == 3 ? "the boost meter" : "SSX3_DEV_MUSIC_LEVEL",
                detail, PcRaceTick());
    s.drive.level = level;
    s.drive.rule = rule;
    m->SetVolume(level);
}

/** SSX3_DEV_MUSIC_LEVEL=<0-99> (a test switch): the level a pack song holds while riding (-1: the game's rules). */
int DevLevel()
{
    static int level = -2;
    if (level == -2) {
        const char* e = getenv("SSX3_DEV_MUSIC_LEVEL");
        level = e && *e ? atoi(e) : -1;
        level = level > 99 ? 99 : level < -1 ? -1 : level;
        if (level >= 0)
            HostLog("music", "SSX3_DEV_MUSIC_LEVEL: pack songs hold level %d while riding (a test switch)", level);
    }
    return level;
}

/** Tricky's rand() % 100, from this file's own generator (xorshift64*, seeded from BXrandom's state: read only). */
int RandomLevel()
{
    if (!s.drive.rng) {
        unsigned long long seed = 0xD1B54A32D192ED03ull;
        for (int i = 0; i < 6; i++)
            seed = (seed ^ BXrandom[i]) * 0xBF58476D1CE4E5B9ull;
        s.drive.rng = seed ? seed : 0x2545F4914F6CDD1Dull;
    }
    s.drive.rng ^= s.drive.rng >> 12;
    s.drive.rng ^= s.drive.rng << 25;
    s.drive.rng ^= s.drive.rng >> 27;
    return (int)(((s.drive.rng * 0x2545F4914F6CDD1Dull) >> 33) % 100);
}

/** SSX3_DEV_PREVIEW=<song>@<update>[,...]: cMusicSys::PreviewSong of that song at that audio update (front end). */
void DevPreview(cMusicSys* m)
{
    static const char* spec = (const char*)-1;
    if (spec == (const char*)-1)
        spec = getenv("SSX3_DEV_PREVIEW");
    if (!spec || !*spec || cAudioInterface_isInGame())
        return;
    for (const char* p = spec; p && *p;) {
        const char* at = strchr(p, '@');
        const char* end = strchr(p, ',');
        if (at && (!end || at < end) && (unsigned int)atoi(at + 1) == s.updates) {
            char name[16];
            const int len = (int)(at - p) < 15 ? (int)(at - p) : 15;
            snprintf(name, sizeof name, "%.*s", len, p);
            if (!strcmp(name, "end"))
                EndPreview("SSX3_DEV_PREVIEW's end");
            for (int i = 0; i < m->mNumSongs; i++)
                if (!NoCase(m->mSongName[i], name)) {
                    HostLog("music", "SSX3_DEV_PREVIEW: PreviewSong(%d) '%s' at update %u", i, name, s.updates);
                    m->PreviewSong(i);
                }
        }
        p = end ? end + 1 : 0;
    }
}

/**
 * The current song's Pathfinder node (its player's voice: the music system's path, id 0x11xxxxxx), -1 while it has
 * none (not started, or ended); @p type its record's type (> 0 a sample), @p group its part.
 */
int PathNode(int* type, int* group)
{
    int node = -1;
    *type = 0;
    *group = -1;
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
                *type = *(const short*)rec;
                *group = (*(const unsigned short*)(rec + 2) >> 5) & 0x3F;
            }
        }
        break;
    }
    SNDSYS_leavecritical();
    return node;
}

/** SSX3_DEV_MUSIC_NODES: the song's main path's node, logged as it changes (the converted map's parts moving). */
void NodeTrace()
{
    static int last = -2;
    int type, group;
    const int node = PathNode(&type, &group);
    if (node == last)
        return;
    last = node;
    HostLog("music", "path node %d: %s %d, part %d at race tick %d", node, type > 0 ? "sample" : "control", type,
            group, PcRaceTick());
}

} // namespace

extern "C" void PcHook_music_songs(struct cMusicSys* m)
{
    if (s.loaded)
        return;
    s.loaded = true;
    if (PcClassic())
        return;
    for (int f = 0; f < kFolders; f++)
        Load(f);
    for (int j = 0; j < s.count; j++)                   // a name the list has already would shadow a song
        for (int i = 0; i < m->mNumSongs; i++)
            if (!NoCase(m->mSongName[i], s.songs[j].section)) {
                HostLog("music", "packs: song %s: SSX 3 has a song of that name, left out", s.songs[j].section);
                Drop(j--);
                break;
            }
    if (!s.count)
        return;
    const int fe = m->mNumFESongs, n = m->mNumSongs;
    const int room = kMaxSongs - n;
    const int k = s.count < room ? s.count : room;
    if (k < s.count)
        HostLog("music", "packs: %d of %d songs fit (%d songs in all: SSX 3 has %d)", k, s.count, kMaxSongs, n);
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
        c->mSongBig = kPackBig + p.folder;
        m->mSongConfig[i] = c;
        Copy(m->mSongName[i], sizeof m->mSongName[0], p.section);
        for (int q = 0; q < 5; q++)
            m->mCategory[i][q] = p.category[q];
        Copy(m->mDisplaySongName[i], sizeof m->mDisplaySongName[0], p.title);
        Copy(m->mDisplaySongArtist[i], sizeof m->mDisplaySongArtist[0], p.artist);
        Copy(m->mDisplaySongAlbum[i], sizeof m->mDisplaySongAlbum[0], p.album);
        m->mActiveMap |= SONG_BIT(i);
    }
    m->mNumSongs = n + k;
    m->mNumFESongs = fe + k;
    s.first = fe;
    s.added = k;
    tSongMask::sProfileBits = fe >= 64 ? ~0ull : (1ull << fe) - 1;
    HostLog("music", "packs: %d songs at %d..%d; front-end songs %d, songs %d", k, fe, fe + k - 1, m->mNumFESongs,
            m->mNumSongs);
}

extern "C" void PcHook_music_song_path(char* path, struct cSongConfiguration* config)
{
    const int folder = config ? config->mSongBig - kPackBig : -1;
    if (folder < 0 || folder >= kFolders)
        return;
    snprintf(path, 0x40, "%s", s.folders[folder]);
}

extern "C" void PcHook_music_owned_songs(struct tSongMask* owned)
{
    if (!s.added)
        return;
    *owned = (*owned & tSongMask(tSongMask::sProfileBits)) | PackBits();     // the store's counts: SONG_STORE
}

extern "C" void PcHook_music_playlist_load(struct tSongMask* playlist)
{
    if (!s.added)
        return;
    tSongMask m = *playlist & tSongMask(tSongMask::sProfileBits);     // the profile's word: SSX 3's songs
    const char* list = PlatSetting(kSettingTicks);
    cMusicSys* music = cAudioInterface_bxAudio();
    for (int j = 0; j < s.added; j++)
        if (Listed(list, music->mSongName[s.first + j]))
            m |= SONG_BIT(s.first + j);
    *playlist = m;
}

extern "C" void PcHook_music_list_order(int* order, int count)
{
    if (!s.added || count <= 0 || count > kMaxSongs)
        return;
    int packs[kMaxSongs];
    int n = 0, k = 0;
    for (int i = 0; i < count; i++) {                   // generatePlayList's order (owned, then the rest), kept
        if (IsPackSong(order[i]))
            packs[k++] = order[i];
        else
            order[n++] = order[i];
    }
    memcpy(order + n, packs, (size_t)k * sizeof order[0]);
}

extern "C" void PcHook_music_playlist_created(int* created)
{
    if (*created || !s.added)
        return;
    const char* list = PlatSetting(kSettingTicks);
    cMusicSys* music = cAudioInterface_bxAudio();
    for (int j = 0; j < s.added && !*created; j++)
        *created = Listed(list, music->mSongName[s.first + j]);
}

extern "C" void PcHook_music_playlist_save(struct tSongMask* playlist)
{
    EndPreview("the playlist screen closes");
    s.preview.next = -1;
    if (!s.added)
        return;
    char list[512];
    int n = 0;
    list[0] = 0;
    cMusicSys* music = cAudioInterface_bxAudio();
    const char* old = PlatSetting(kSettingTicks);
    for (int j = 0; j < s.added; j++) {
        const char* name = music->mSongName[s.first + j];
        const int len = (int)strlen(name);
        if (((*playlist >> (s.first + j)) & 1) && !strpbrk(name, ",;") && n + len + 2 < (int)sizeof list)
            n += snprintf(list + n, sizeof list - n, "%s%s", n ? "," : "", name);
    }
    for (const char* p = old; *p;) {                    // a pack's ticks while it is not mounted are kept
        const char* e = strchr(p, ',');
        const int len = e ? (int)(e - p) : (int)strlen(p);
        char name[16];
        snprintf(name, sizeof name, "%.*s", len < 15 ? len : 15, p);
        bool loaded = false;
        for (int j = 0; j < s.added && !loaded; j++)
            loaded = !strcmp(music->mSongName[s.first + j], name);
        if (!loaded && *name && n + len + 2 < (int)sizeof list)
            n += snprintf(list + n, sizeof list - n, "%s%s", n ? "," : "", name);
        p = e ? e + 1 : p + len;
    }
    if (strcmp(list, old)) {
        PlatSettingSet(kSettingTicks, list);
        HostLog("music", "packs: the playlist's pack songs saved: %s", *list ? list : "(none)");
    }
}

extern "C" int PcHook_music_preview(struct cMusicSys* m, int song)
{
    if (song < 0 || song >= m->mNumSongs)
        return 0;
    if (!IsPackSong(song)) {
        if (s.preview.song < 0)
            return 0;                   // its PREVIEW event goes to the menu song
        EndPreview("an SSX 3 song's preview");
        s.preview.next = song;          // sent once the menu song plays again (before, it silences it)
        s.preview.nextAt = s.updates + kRestartUpdates;
        return 1;
    }
    s.preview.next = -1;
    cSSXAudio* a = cAudioInterface_bxAudio();
    a->PlaySong(m->mSongName[song], 0xC, a->GetCurrAppliedVolumePtr(1, 0), 1);
    m->SetSongTag(kSONGTAG_CharSel);    // the front end's song, as the menu song is
    m->SetVolume(kStartLevel);
    m->SendMusicEvent(kEventMain);
    s.preview.song = song;
    s.preview.instance = m->mSongInstance;
    s.preview.start = Now();
    s.preview.fading = false;
    HostLog("music", "preview of song %d '%s' (\"%s\" by %s): its main part, level %d, %.0f s", song,
            m->mSongName[song], m->mDisplaySongName[song],
            m->mDisplaySongArtist[song][0] ? m->mDisplaySongArtist[song] : "-", kStartLevel, kPreviewSeconds);
    return 1;
}

extern "C" void PcHook_music_active_songs(struct cMusicSys* m)
{
    if (!!m->mActiveMap)
        return;
    tSongMask fe;
    for (int i = 0; i < m->mNumFESongs; i++)
        fe |= SONG_BIT(i);
    tSongMask use = m->mDefaultActiveMap & fe;
    if (!use)
        use = fe & tSongMask(tSongMask::sProfileBits);
    int n = 0;
    for (int i = 0; i < kMaxSongs; i++)
        n += (use >> i) & 1;
    m->mActiveMap = use;
    m->mNumActiveSongs = n;
    HostLog("music", "an empty song list (a playlist of songs no longer here): Radio BIG's %d songs instead", n);
}

extern "C" int PcHook_music_ramp(struct cSSXAudio* audio)
{
    cMusicSys* m = audio;
    PcTracksMusicTick(audio, PlayingPackSong(m) >= 0);  // round MI5: an imported course's music markers, every song
    if (PlayingPackSong(m) < 0) {
        s.drive.instance = 0;
        s.drive.level = -1;
        s.drive.rule = -1;
        return 0;
    }
    cGame* game = cAudioInterface_getGame();
    const int state = game ? game->mCurrentStateID : -1;
    const bool riding = state == kGFSM_Riding;
    if (m->mSongInstance != s.drive.instance) {         // a song's start (Tricky: 80, then random while riding)
        s.drive.instance = m->mSongInstance;
        s.drive.level = -1;
        SetLevel(m, kStartLevel, 0, "");
        if (riding)
            SetLevel(m, RandomLevel(), 1, ", the song started while riding");
    } else if (riding && s.drive.state != kGFSM_Riding) {
        SetLevel(m, RandomLevel(), 1, ", riding begins");
    }
    s.drive.state = state;
    if (!riding) {
        SetLevel(m, s.drive.level, s.drive.rule, "");      // held (the start's 80, or the random one)
        return 1;
    }
    if (DevLevel() >= 0) {
        SetLevel(m, DevLevel(), 4, "");
        return 1;
    }
    cAI* ai = (cAI*)cAudioInterface_getAI();
    cRider* r = cSSXAudio_GetFocusRider_p(audio, kFocusLeadingHuman);
    PC_HOOK(snd_focus_rider, (struct cRider**)&r);       // spectating: the watched rider
    if (!ai || !r)
        return 1;
    const int riders = ai->NumberOfPlayersAllocated + ai->NumberOfComputersAllocated;
    char detail[48];
    if (riders >= 2) {
        int level = 99 - r->RaceRanking * 99 / (riders - 1);
        level = level > 99 ? 99 : level < 0 ? 0 : level;
        snprintf(detail, sizeof detail, ": place %d of %d", r->RaceRanking + 1, riders);
        SetLevel(m, level, 2, detail);
    } else {
        float boost = r->BoostPowerBar * 1.5f;
        boost = boost >= 1.0f ? 1.0f : boost < 0.0f ? 0.0f : boost;
        snprintf(detail, sizeof detail, ": alone, boost %.2f", r->BoostPowerBar);
        SetLevel(m, (int)(boost * 99.0f), 3, detail);
    }
    return 1;
}

extern "C" void PcPackMusicSndUpdate(struct cSSXAudio* audio)
{
    cMusicSys* m = audio;
    s.updates++;
    DevPreview(m);
    if (Trace())
        NodeTrace();
    if (s.preview.next >= 0 && s.updates >= s.preview.nextAt) {
        int type, group;
        const int song = s.preview.next;
        if (cAudioInterface_isInGame()) {
            s.preview.next = -1;
        } else if (PathNode(&type, &group) >= 0) {    // the menu song plays: sent before, the event silences it
            s.preview.next = -1;
            HostLog("music", "song %d's preview, the menu song playing again (%u updates)", song,
                    s.updates - s.preview.nextAt + kRestartUpdates);
            m->PreviewSong(song);
        } else if (s.updates >= s.preview.nextAt + kRestartWait) {
            s.preview.next = -1;
            HostLog("music", "song %d's preview dropped: the menu song did not start", song);
        }
    }
    if (s.preview.song < 0)
        return;
    if (cAudioInterface_isInGame() || m->mSongInstance != s.preview.instance || !m->mSongPlaying) {
        HostLog("music", "preview of song %d: another song took over", s.preview.song);
        s.preview.song = -1;
        return;
    }
    const double t = Now() - s.preview.start;
    if (!s.preview.fading && t >= kPreviewSeconds) {
        s.preview.fading = true;
        m->SendMusicEvent(kEventFade);
        HostLog("music", "preview of song %d: its fade at %.1f s", s.preview.song, t);
    } else if (s.preview.fading && t >= kPreviewSeconds + kFadeSeconds) {
        EndPreview("its time");
    }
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
