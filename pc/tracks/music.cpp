// pc/tracks/music.cpp: an imported track's music (track import round T5B; notes/tracks/RECON_U.md 4, LOCATION22.md
// 2.5; round MI5: its music markers, docs/tracks/MUSIC.md 9). Host build only.
//
// Location 22 sits past the hubs' ids (17-21), so the radio counts it as a hub: cSSXAudio::StartLocationMusic plays the
// peak theme of GetLocationPeakBit(22), kPEAKBIT_None, which falls through to Peak 3's (sphub3.mus), and
// cSSXAudio::GetSongCategory gives it category 4, which no race song has. While a track holds location 22, the music's
// questions take the host event's location instead (the event the track was entered from: Snow Jam's race for the
// development selector), so a race plays the EA Trax race songs (category 0) as that event does:
//  - hook track_music_location: StartLocationMusic's hub test and GetSongCategory's location;
//  - hook track_music_peak: the mountain radio's peak ambience (Peak1Amb-Peak3Amb), the host's peak.
// The rest of the radio (the playlist, the request line, the DJ's lines, which keep location 22's own peak bit, none)
// is SSX 3's own. Retail locations and the classic route: no track holds location 22, nothing changes.
//
// Round MI5, the music markers. SSX 3's courses start their songs' zone parts from the world painter's music
// triggers (cSSXAudio::UpdateAudioWorldPainter -> func_0028D988: a rider event's start id, then its end id + 1;
// music state 9 before the finish); location 22 has no painter. SSX Tricky and SSX (2000) start theirs from their
// courses' race lines, whose music codes the importers leave out of the courses (presentation).
// tools/tracks/music_markers.py writes them into the pack's song folder (/DATA/AUDIO/TRICKY/ and
// /DATA/AUDIO/SSX2000/MARKERS.INF: per world, each marker's race line, source code and distance-left range), so the
// courses, their simulation ids and their boards' keys are untouched. PcTracksMusicLoad reads the world's markers when
// the world is picked (PcTracksRaceLoad). Each audio update in game, unpaused (hook music_ramp, pc/packmusic.cpp:
// cSSXAudio::Update's UpdateMusicRamp), PcTracksMusicTick follows the focus rider by the source game's rule and sends
// SSX 3's music states. Every song plays them as on SSX 3's courses: SSX Tricky's songs their events 1-6 and 9 (the
// breaks), SSX (2000)'s their event 8 from state 9 (the final stretch), SSX 3's own songs their zone parts 1-6 and 9
// (MUSIC.md 9: why every song).
//  - Which markers the rider is in: SSX 3's own path events' rule, which Tricky's line handler shares (Tricky's
//    0x118298; SSX 3's cRider::updateTrackPath, cRider_checkTrackPathEvents). An event of the rider's current track
//    path is current while its distance-left range meets the range the rider's lowest distance left (MinDistanceLeft)
//    moved over since the last update, or holds that distance when the rider did not move on. On a lap course the
//    markers repeat a lap length apart (the distance left carries the laps still to ride, pc/tracks/race.cpp).
//  - SSX Tricky's rule (its ELF). A code entered: 0 posts event 0, 8 event 9 (the handler 0x11a4dc). Zone k's start
//    region (code 2k - 1) entered with no zone running starts zone k (0x21c0a0: event 2k - 1); its end region (2k)
//    entered during zone k marks the end as pending. The start region left with nothing pending, or the end region left
//    with the end pending, ends the zone one second later (0x21c370: event 2k) unless the rider is back inside then.
//    One zone at a time. A zone's start goes into SSX 3's rider-event slot (mRiderMusicEvent, as
//    cSSXAudio::StartRiderMusicEvent: the long-air overlay waits while a zone runs), its end clears it.
//  - SSX (2000)'s rule (0x107798, 0x107920): a code 1-9 entered queues event code - 1. Code 1 (event 0) posts state 0
//    and code 9 (event 8) state 9; events 1-7 have no SSX 3 state in the converted songs (no course on the disc has
//    them).
//  - A pack's song gets every post, as its source game's queue does (Tricky's 0x225318, SSX (2000)'s 0x228138: a
//    second post of an event plays its part again): cSSXAudio::SetMusicState, or SendMusicEvent when the state is
//    already that one. SSX 3's own songs get what the painter sends on SSX 3's courses: the zone states and state 9,
//    through SetMusicState (only a change), never state 0.
//  - Riding ends (the finish, a restart) with a zone running: the slot is cleared and the song left alone (its ending
//    is not disturbed); when riding begins again in that zone's part, its end is sent (Tricky's 0x21c4d0 at the race's
//    audio setup).
//  - The focus rider is the music's (cSSXAudio::GetFocusRider(-1), the leading local human; hook snd_focus_rider: the
//    watched rider while spectating, in a race and in the replay viewer, as for the variants, pc/packmusic.cpp).
//    Another focus rider ends a running zone and goes on from where that rider is. Nothing is sent with the radio off
//    (as the painter's triggers), outside riding, or once the song plays its ending (states 10, 11, 18).
// Determinism: presentation only. The race state is only read (the focus rider's track path, lowest distance left and
// index, the AI tick, the lap gate); what changes is the sound system's (the music state, the rider-event slot: outside
// the rollback set and the state hash, pc/net/sndseam.cpp). classic = 1: no markers.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/rider.h"
#include "be/beintnewrace.h"
#include "main/game.h"
#include "main/gamestate.h"
#include "path/pathsys.h"
#include "path/trackpath.h"
#include "sound/ssxaudio.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "../classic.h"
#include "pc_hook.h"
#include "packs.h"
#include "tracks.h"

extern "C" cGame* cAudioInterface_getGame() __asm__("getGame__15cAudioInterface");
extern "C" void* cAudioInterface_getAI() __asm__("getAI__15cAudioInterface");
cRider* cSSXAudio_GetFocusRider_m(void* self, int which) __asm__("GetFocusRider__9cSSXAudioi");
extern char gPaths[];           // the race's cPathSys (path/pathsys): its track paths

/**
 * Hook track_music_location (cSSXAudio::StartLocationMusic, after it copies the race's location record;
 * cSSXAudio::GetSongCategory, after it reads the race's location): location 22, while a track holds it, is answered
 * as the host event's location. Round BC1: an event on a backcountry or Big Air course (both games' Untracked, Trick
 * Tutorial: PcPacksRaceKind) as Happiness or Crow's Nest, so its songs are the ones SSX 3 plays there
 * (GetSongCategory); a Free Ride keeps the host's.
 * @param location  the race's location id, replaced for location 22
 */
extern "C" void PcHook_track_music_location(int* location)
{
    const int host = PcTracksHostLocation();
    if (host < 0 || *location != kPcTracksLocation)
        return;
    const int kind = cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_FREERIDE ? (int)kPcCourseStandard
                                                                                : PcPacksRaceKind();
    *location = kind == kPcCourseBackcountry ? (int)kLOCATION_ABC1
                : kind == kPcCourseBigAir ? (int)kLOCATION_ABA1 : host;
}

/**
 * Hook track_music_peak (cSSXAudio::StartLocationMusic, the mountain radio): when the peak comes from the location
 * (@p type kPEAKBIT_FromLocation) and a track holds location 22, the ambience is the host event's peak
 * (cSSXAudio::GetLocationPeakBit of the host location).
 * @param audio  the sound system
 * @param peak   the ePeakBit just looked up for the race's location, replaced
 * @param type   the caller's ePeakBit, or kPEAKBIT_FromLocation
 */
extern "C" void PcHook_track_music_peak(struct cSSXAudio* audio, int* peak, int type)
{
    const int host = PcTracksHostLocation();
    if (host >= 0 && type == kPEAKBIT_FromLocation)
        *peak = audio->GetLocationPeakBit((unsigned int)host);
}

namespace {

/** The packs' song folders that may hold MARKERS.INF (pc/packmusic.cpp's kPackMusic). */
const char* const kFolders[] = {"TRICKY", "SSX2000"};
enum { kRuleNone = 0, kRuleTricky = 1, kRuleOg = 2 };
enum { kMaxMarks = 96, kMaxTimers = 8, kCodes = 10 };
const int kZoneEndTicks = 60;       ///< Tricky's 1000 ms monitor after a zone's region is left (0x21c348), in AI ticks
const int kStateFinish = 10, kStateStation = 11, kStateNextSong = 18;   ///< the song's ending states

/** A marker: an event of a music code on a race line. */
struct Mark {
    int line;               ///< the world's track path (the source's race line)
    int code;               ///< the source game's code
    float base;             ///< the line's distance left at its start (checked against the loaded path)
    float from, to;         ///< the event's distance-left range (from >= to)
};

/** Tricky's monitor after a zone's region is left (0x21c348 -> 0x21c370). */
struct Timer {
    int code;               ///< the region left
    int at;                 ///< the AI tick it is looked at
};

/** The picked world's markers and the rider followed. */
struct sMarkers {
    char world[24];
    char source[32];        ///< the file the markers came from (the log)
    int rule;               ///< kRuleTricky, kRuleOg (the file's RULE), kRuleNone
    Mark marks[kMaxMarks];
    int count;              ///< the world's markers (0: nothing runs)
    bool checked;           ///< the lines' bases compared with the loaded paths
    bool on;                ///< the markers run (the bases matched)
    bool riding;            ///< the last update was in riding
    int focus;              ///< the rider followed: its AI index (-1 none)
    int line;               ///< its track path at the last update
    float least;            ///< its lowest distance left at the last update
    unsigned int in;        ///< the codes it was in at the last update (a bit per code)
    int tick;               ///< the AI tick of the last update
    int shown;              ///< the race line last logged
    int zone, startIn, endIn, pending;      ///< Tricky's zone state (its sound object's 0x6E50, 0x6E5C, 0x6E60, 0x6E54)
    Timer timers[kMaxTimers];
    int timerCount;
    int dangling;           ///< the zone running when riding last ended (0x21c4d0 ends it when riding begins again)
    bool pack;              ///< the song playing is a pack's (its source game's queue; else SSX 3's own song)
    int sent;               ///< states sent this visit
} sM;

/** A hex number at @p p (blanks skipped); @p end gets the first character after it. */
unsigned int Hex(const char* p, const char** end)
{
    unsigned int v = 0;
    while (*p == ' ' || *p == '\t')
        p++;
    for (; (*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'f') || (*p >= 'A' && *p <= 'F'); p++)
        v = v * 16 + (unsigned int)(*p <= '9' ? *p - '0' : (*p | 0x20) - 'a' + 10);
    *end = p;
    return v;
}

/** A decimal number at @p p (blanks skipped, a sign); @p end gets the first character after it. */
int Int(const char* p, const char** end)
{
    int v = 0, neg = 0;
    while (*p == ' ' || *p == '\t')
        p++;
    if (*p == '-') {
        neg = 1;
        p++;
    }
    for (; *p >= '0' && *p <= '9'; p++)
        v = v * 10 + (*p - '0');
    *end = p;
    return neg ? -v : v;
}

/** The f32 whose bits are @p u. */
float Bits(unsigned int u)
{
    float f;
    memcpy(&f, &u, sizeof f);
    return f;
}

/** @return true when @p a and @p b are the same name, case ignored */
bool Same(const char* a, const char* b)
{
    for (; *a && *b; a++, b++)
        if ((*a | 0x20) != (*b | 0x20))
            return false;
    return *a == *b;
}

/** Folder @p folder's MARKERS.INF: world @p world's markers. @return 1 when the file has the world's section */
int Read(const char* folder, const char* world)
{
    static char text[48 * 1024];
    char path[48];
    snprintf(path, sizeof path, "/DATA/AUDIO/%s/MARKERS.INF", folder);
    if (!PlatOverlayMountOf(path))
        return 0;
    unsigned int size = 0;
    const long n = PlatOverlayReadPath(path, 0, text, sizeof text - 1, &size);
    if (n <= 0 || size >= sizeof text) {
        HostLog("music", "markers: %s: cannot read it (%u bytes)", path, size);
        return 0;
    }
    text[n] = 0;
    int rule = kRuleNone;
    bool mine = false, found = false;
    for (char* line = text; line && *line;) {
        char* next = strchr(line, '\n');
        if (next)
            *next++ = 0;
        if (char* c = strchr(line, ';'))
            *c = 0;
        const char* p = line;
        line = next;
        while (*p == ' ' || *p == '\t' || *p == '\r')
            p++;
        if (*p == '[') {
            const char* e = strchr(p, ']');
            if (!e)
                continue;
            char name[24];
            snprintf(name, sizeof name, "%.*s", (int)(e - p - 1), p + 1);
            mine = Same(name, world);
            found = found || mine;
            continue;
        }
        if (!strncmp(p, "RULE", 4)) {
            rule = strstr(p, "TRICKY") ? kRuleTricky : strstr(p, "SSX2000") ? kRuleOg : kRuleNone;
            continue;
        }
        const char* q = strchr(p, '=');
        if (!mine || strncmp(p, "MARK", 4) || !q || sM.count >= kMaxMarks)
            continue;
        Mark& m = sM.marks[sM.count];
        m.line = Int(q + 1, &q);
        m.code = Int(q, &q);
        m.base = Bits(Hex(q, &q));
        m.from = Bits(Hex(q, &q));
        m.to = Bits(Hex(q, &q));
        if (m.line >= 0 && m.code >= 0 && m.code < kCodes && m.from >= m.to)
            sM.count++;
    }
    if (!found)
        return 0;
    sM.rule = rule;
    snprintf(sM.source, sizeof sM.source, "%s", path);
    return 1;
}

/** Forgets the rider followed and Tricky's zone (riding begins, a restart, another focus rider). */
void Restart()
{
    sM.riding = false;
    sM.focus = -1;
    sM.line = -1;
    sM.least = 0.0f;
    sM.in = 0;
    sM.tick = 0;
    sM.zone = sM.startIn = sM.endIn = sM.pending = 0;
    sM.timerCount = 0;
}

/**
 * Music state @p state to the playing song. A pack's song gets it always (a state it holds already is sent again, as
 * its source game's queue posts it); SSX 3's own songs get the zone states and state 9 as the world painter sends them
 * (cSSXAudio::SetMusicState: only a change).
 */
void Post(cSSXAudio* audio, int state, const char* why)
{
    if (!audio->mSongPlaying || (!sM.pack && state == 0))
        return;
    const int changed = audio->SetMusicState(state);
    if (!changed && sM.pack)
        audio->SendMusicEvent(state);
    if (!changed && !sM.pack)
        return;
    sM.sent++;
    HostLog("music", "markers: %s: state %d (%s) at AI tick %d", sM.world, state, why,
            ((cAI*)cAudioInterface_getAI())->AITick);
}

/** Zone @p zone starts (Tricky's event 2k - 1), in SSX 3's rider-event slot as cSSXAudio::StartRiderMusicEvent. */
void ZoneStart(cSSXAudio* audio, int zone)
{
    char why[32];
    snprintf(why, sizeof why, "zone %d starts", zone);
    const int id = 2 * zone - 1;
    if (audio->mRiderMusicEvent && audio->mRiderMusicEvent != id)
        Post(audio, audio->mRiderMusicEvent + 1, "the rider event running ends");
    audio->mRiderMusicEvent = id;
    audio->mNextRiderMusicEvent = 0;
    Post(audio, id, why);
}

/** Zone @p zone's start in SSX 3's rider-event slot cleared (the long-air overlay may play again). */
void ZoneSlotClear(cSSXAudio* audio, int zone)
{
    if (audio->mRiderMusicEvent == 2 * zone - 1) {
        audio->mRiderMusicEvent = 0;
        audio->mNextRiderMusicEvent = 0;
    }
}

/** Zone @p zone ends (Tricky's event 2k), the rider-event slot cleared. */
void ZoneEnd(cSSXAudio* audio, int zone, const char* how)
{
    char why[64];
    snprintf(why, sizeof why, "zone %d ends: %s", zone, how);
    ZoneSlotClear(audio, zone);
    Post(audio, 2 * zone, why);
}

/** Tricky's one-second monitor for region @p code, left at AI tick @p tick. */
void AddTimer(int code, int tick)
{
    if (sM.timerCount < kMaxTimers) {
        sM.timers[sM.timerCount].code = code;
        sM.timers[sM.timerCount].at = tick + kZoneEndTicks;
        sM.timerCount++;
    }
}

/** SSX Tricky's 0x21c0a0: region @p code (1-6) entered (@p enter) or left by the rider followed at AI tick @p tick. */
void TrickyRegion(cSSXAudio* audio, int code, bool enter, int tick)
{
    const int k = (code + 1) / 2;
    const bool start = (code & 1) != 0;
    if (enter && start) {
        sM.startIn = k;
        if (sM.zone == 0) {
            sM.zone = k;
            ZoneStart(audio, k);
        }
    } else if (enter) {
        sM.endIn = k;
        if (sM.zone == k)
            sM.pending = k;
    } else if (start) {
        if (sM.startIn == k) {
            sM.startIn = 0;
            AddTimer(code, tick);
        }
    } else if (sM.pending == k) {
        sM.endIn = 0;
        AddTimer(code, tick);
    }
}

/** SSX Tricky's 0x21c370: the second after region @p code was left. */
void TrickyTimer(cSSXAudio* audio, int code)
{
    const int k = (code + 1) / 2;
    if (code & 1) {
        if (sM.startIn == k || sM.pending != 0)
            return;
        sM.zone = 0;
        ZoneEnd(audio, k, "a second after its start region");
    } else {
        if (sM.endIn == k)
            return;
        sM.zone = 0;
        ZoneEnd(audio, k, "a second after its end region");
        sM.pending = 0;
    }
}

/** The codes of line @p line's markers whose range meets [@p lo, @p hi] (a lap length apart on a lap course). */
unsigned int CodesIn(int line, float lo, float hi)
{
    float lap = 0.0f;
    const int passes = PcTracksLapPasses(&lap);
    unsigned int in = 0;
    for (int i = 0; i < sM.count; i++) {
        const Mark& m = sM.marks[i];
        if (m.line != line)
            continue;
        for (int j = 0; j < passes; j++) {
            const float add = (float)j * lap;
            if (m.from + add >= lo && m.to + add <= hi)
                in |= 1u << m.code;
        }
    }
    return in;
}

/** The markers' lines against the loaded track paths: each line there, with the base the markers were made for. */
bool Check()
{
    const cPathSys* paths = reinterpret_cast<const cPathSys*>(gPaths);
    for (int i = 0; i < sM.count; i++) {
        const Mark& m = sM.marks[i];
        if (m.line >= paths->NumTrackPaths || !paths->TrackPaths ||
            memcmp(&paths->TrackPaths[m.line].BaseDistanceLeft, &m.base, sizeof m.base) != 0) {
            HostLog("music", "markers: %s: race line %d is not the one the markers were made for (%d paths): "
                    "no markers (convert the pack again)", sM.world, m.line, paths->NumTrackPaths);
            return false;
        }
    }
    HostLog("music", "markers: %s: %d markers on the loaded race lines", sM.world, sM.count);
    return true;
}

/** The music codes @p entered and @p left by the rider followed (line @p line, @p least left) at AI tick @p tick. */
void Apply(cSSXAudio* audio, unsigned int entered, unsigned int left, int line, float least, int tick)
{
    for (int code = 0; code < kCodes; code++) {
        if (!(entered >> code & 1))
            continue;
        char why[64];
        snprintf(why, sizeof why, "line %d code %d entered, %d m left", line, code, (int)(least / 100.0f));
        if (sM.rule == kRuleTricky && code == 0)
            Post(audio, 0, why);
        else if (sM.rule == kRuleTricky && code == 8)
            Post(audio, 9, why);
        else if (sM.rule == kRuleTricky && code <= 6)
            TrickyRegion(audio, code, true, tick);
        else if (sM.rule == kRuleOg && code == 1)
            Post(audio, 0, why);
        else if (sM.rule == kRuleOg && code == 9)
            Post(audio, 9, why);
    }
    if (sM.rule == kRuleTricky)
        for (int code = 1; code <= 6; code++)
            if (left >> code & 1)
                TrickyRegion(audio, code, false, tick);
    for (int i = 0; i < sM.timerCount;) {
        if (tick < sM.timers[i].at) {
            i++;
            continue;
        }
        const int code = sM.timers[i].code;
        sM.timers[i] = sM.timers[--sM.timerCount];
        TrickyTimer(audio, code);
    }
}

} // namespace

/**
 * World @p world's music markers (round MI5), from the packs' song folders' MARKERS.INF (PcTracksRaceLoad, when the
 * world is picked). A world with none, or packs converted without their songs, has no markers: nothing is sent.
 * @param world  the world's name (<ENGINE>_F, _R or _S)
 */
extern "C" void PcTracksMusicLoad(const char* world)
{
    PcTracksMusicClear();
    snprintf(sM.world, sizeof sM.world, "%s", world);
    for (unsigned int f = 0; f < sizeof kFolders / sizeof kFolders[0]; f++)
        if (Read(kFolders[f], world))
            break;
    if (sM.source[0])
        HostLog("music", "markers: %s: %d from %s (%s's rule)", world, sM.count, sM.source,
                sM.rule == kRuleTricky ? "SSX Tricky" : sM.rule == kRuleOg ? "SSX (2000)" : "no");
    if (sM.rule == kRuleNone)
        sM.count = 0;
}

/** Leaving the track (PcTracksRaceClear): no markers until the next world is picked. */
extern "C" void PcTracksMusicClear(void)
{
    if (sM.count && sM.sent)
        HostLog("music", "markers: %s: %d states sent this visit", sM.world, sM.sent);
    memset(&sM, 0, sizeof sM);
    Restart();
    sM.shown = -1;
}

/**
 * Each audio update in game, unpaused (hook music_ramp, pc/packmusic.cpp): the focus rider against the picked world's
 * markers, by the source game's rule (the file comment).
 * @param audio  the sound system
 * @param pack   1 when the song playing is a pack's (pc/packmusic.cpp), 0 for SSX 3's own songs
 */
extern "C" void PcTracksMusicTick(struct cSSXAudio* audio, int pack)
{
    if (!sM.count || PcClassic() || !PcTracksActive())
        return;
    sM.pack = pack != 0;
    cGame* game = cAudioInterface_getGame();
    cAI* ai = (cAI*)cAudioInterface_getAI();
    if (!game || !ai || game->mCurrentStateID != kGFSM_Riding) {
        if (sM.riding) {        // the finish, a restart: the song's ending or the next run's start is not disturbed
            sM.dangling = sM.zone;
            if (sM.zone)
                ZoneSlotClear(audio, sM.zone);
            Restart();
        }
        return;
    }
    if (!sM.checked) {
        sM.checked = true;
        sM.on = Check();
    }
    cRider* r = cSSXAudio_GetFocusRider_m(audio, kFocusLeadingHuman);
    PC_HOOK(snd_focus_rider, (struct cRider**)&r);       // spectating: the watched rider
    if (!sM.on || !r || !r->TrackPath)
        return;
    const int tick = ai->AITick;
    const int line = reinterpret_cast<cPathSys*>(gPaths)->getTrackPathIndex(r->TrackPath);
    const float least = r->MinDistanceLeft;
    const bool begins = !sM.riding || tick < sM.tick;   // riding begins, or the race restarted
    if (begins || line != sM.shown || r->mAIIndex != sM.focus) {
        HostLog("music", "markers: %s: rider %d on race line %d, %d m left, at AI tick %d", sM.world, r->mAIIndex,
                line, (int)(least / 100.0f), tick);
        sM.shown = line;
    }
    if (begins || r->mAIIndex != sM.focus) {
        if (sM.zone)
            ZoneEnd(audio, sM.zone, begins ? "the run went back" : "another rider followed");
        else if (begins && sM.dangling && audio->mMusicState == 2 * sM.dangling - 1)
            Post(audio, 2 * sM.dangling, "the zone running when riding ended (0x21c4d0)");
        sM.dangling = 0;
        Restart();
        sM.riding = true;
        sM.focus = r->mAIIndex;
        if (!begins) {      // another rider: from where it is, nothing entered
            sM.line = line;
            sM.least = least;
            sM.in = CodesIn(line, least, least);
            sM.tick = tick;
            return;
        }
        sM.line = line;
        sM.least = least;
    }
    const float hi = line == sM.line && least < sM.least ? sM.least : least;
    const unsigned int in = CodesIn(line, least, hi);
    const int state = audio->mMusicState;
    if (audio->IsMusicRadioMode() && state != kStateFinish && state != kStateStation && state != kStateNextSong)
        Apply(audio, in & ~sM.in, sM.in & ~in, line, least, tick);
    sM.line = line;
    sM.least = least;
    sM.in = in;
    sM.tick = tick;
}
