// pc/freeridemusic.cpp: in Free Ride, a full reset to the start moves the music to the next song (round AU2, fork
// issue #92; round RM1; docs/tracks/FREERIDE.md 8, docs/port/AUDIO.md). Host build only; never compiled by the PS2
// build.
//
// The game's own rule, in the career's free ride: the world painter's music triggers (func_0028D988, a region the
// focus rider enters). A transition spot's trigger (value 18), in free ride and outside the peak challenges, once
// the last region was left (mMusicTriggerReady), records music state 18 (cSSXAudio::SetLastMusicState) and, when that
// state changed and the spot is not the last trigger, moves to the next song: cSSXAudio::SwitchToNextSong(0) sends
// the playing song its music state 18 (its ending), fades it out over 2 s (unless the DJ speaks), picks the next song
// of the playlist (PickRandomSong) and, 2 s later, starts it (PostMusicRequest -> HandleMusicRequest ->
// StartLocationMusic, music state 0); with an arcade line playing it tries once more 100 ms later. A bail or a reset
// (the reset button, an automatic reset: cRider::checkForReset) never changes the song there.
// Free Ride on one course has no such spots, so one song played for the whole session (the user's report, #92).
// Round RM1 (the user, 2026-12-21): only a full reset to the start asks for the same move: online's (and a
// descriptor's) Free Ride finish-zone reset (pc/net/freeride.cpp's Respawn: the reset button at a finish zone takes
// the rider back to its start as a new run), for the rider this machine shows. A bail, an automatic reset and the
// reset button away from a finish zone (back onto the course: Tab, the Share button) keep the song, as the game's
// own free ride does (round AU2 had moved on at each of them: the user's "the song changes every time you bail or
// respawn"). The next audio update (hook snd_update, inside cSSXAudio::Update: the sound subsystem's own call) makes
// the transition spot's move: SetLastMusicState(18) (so a spot right after the reset does not switch again), then
// SwitchToNextSong(0).
// Round RM1: a song plays at least kMinSongTicks (2 min 30 s of race ticks) from its start before a reset moves on
// (Super Pipe's and Big Air's runs reach their finish zones every 30-60 s); a reset before that keeps the song (the
// log says so). The song's start is any song's (the session's first, ours, or the next after a song's own end:
// hook music_song, PcFreeRideMusicSongStart). SSX3_FREERIDE_SONG_MIN=S (tests): S seconds instead.
// One switch at a time: a reset while a switch is under way (from SwitchToNextSong until the next song plays: the old
// song in its state 18, then no song until PostMusicRequest's start 2 s later) asks for nothing more; once the next
// song plays, the next reset moves on again. Two resets close together thus make one change, never a song skipped
// unheard. (A switch that never sees a song start, the music off, is over after kGiveUpTicks.)
// Round MUS (fork issue #95): a switch that waits for an arcade line (SwitchToNextSong's own retry every 100 ms,
// cSSXAudio::RetrySwitchToNextSong: ours, or a transition spot's) is under way too, and so is the gap after the
// switch, music state 18 with no song current (state 18 clears mSongPlaying). Before, a reset in either made one
// more SwitchToNextSong: two or three switches at once, each picking a song and each starting the last pick 2 s
// later (the song started again: 46 restarts in 71 songs over a 40,000-tick session with a reset every 5 s). With
// the radio off (the mountain radio: the peaks' ambience) a reset changes nothing, as a transition spot does
// (cSSXAudio::Update queries the music triggers only when IsMusicRadioMode).
// Online: presentation only, each machine's own music. The finish-zone reset asks only on a first-run tick. The
// career's free ride (Conquer the Mountain) and Track Packs' standalone free ride (offline: its finish ends the run, and
// its full reset is the game's own Restart, which starts the music afresh) keep the game's rule: the spots only.
#include <stdio.h>
#include <string.h>

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's (as race.cpp)
extern "C" int atoi(const char* s);

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/rider.h"
#include "be/beintnewrace.h"
#include "main/gamemode.h"
#include "sound/ssxaudio.h"
#pragma clang diagnostic pop

#include "../host/plat/hostlog.h"
#include "classic.h"
#include "net/freeride.h"
#include "net/rollback.h"
#include "pc_hook.h"
#include "tracks/tracks.h"

extern "C" cSSXAudio* cAudioInterface_bxAudio() __asm__("bxAudio__15cAudioInterface");
extern "C" int PcRaceTick(void);                        // pc/net/race.cpp

namespace {

enum { kMusicNextSong = 18 };   ///< SwitchToNextSong's music state, and the transition spots' (func_0028D988)
const int kGiveUpTicks = 600;   ///< a switch no song follows (the music off) is over after this many race ticks
const int kMinSongTicks = 150 * 60;     ///< round RM1: a song's least time before a reset moves on (2:30, race ticks)

/** Round RM1: kMinSongTicks, or SSX3_FREERIDE_SONG_MIN seconds (tests). */
int MinSongTicks(void)
{
    static int ticks = -1;
    if (ticks < 0) {
        const char* e = getenv("SSX3_FREERIDE_SONG_MIN");
        ticks = e && *e ? atoi(e) * 60 : kMinSongTicks;
        if (ticks < 0)
            ticks = kMinSongTicks;
        if (ticks != kMinSongTicks)
            HostLog("music", "free ride: a song plays at least %d s before a reset moves on (SSX3_FREERIDE_SONG_MIN)",
                    ticks / 60);
    }
    return ticks;
}

struct sMusic {
    const char* asked;          ///< a reset asked for the next song (what reset), 0: none
    int switching;              ///< a switch of ours waits for the next song
    int atTick;                 ///< its race tick
    int switches, held;         ///< switches made, resets that came during one
    int endTick;                ///< round MUS: the race tick music state 18 was first seen (-1: another state)
    int songTick;               ///< round RM1: the race tick the current song started (-1: none seen)
    int early;                  ///< round RM1: resets that came before kMinSongTicks
};
sMusic s = {0, 0, 0, 0, 0, -1, -1, 0};

/** True in a Free Ride this file serves (the file comment): not the career's. */
bool FreeRide()
{
    return cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_FREERIDE &&
           (PcFreeRideStandalone() || PcNetFreeRideOn());
}

/**
 * Round MUS: true while a switch waits for an arcade line: a cSSXAudio::RetrySwitchToNextSong callback is armed in the
 * monitor SwitchToNextSong arms it in (it calls SwitchToNextSong again every 100 ms until the line ends).
 */
bool RetryPending(cSSXAudio* audio)
{
    cBankMonitor* monitor = audio;
    const tMonitorCallback retry = (tMonitorCallback)&cSSXAudio::RetrySwitchToNextSong;
    for (int i = 0; i < 48; i++) {
        const cMonitorInstance& e = monitor->mMonitorInstance[i];
        if (e.mCountReset != cMonitorInstance::kFree && e.mCallback == retry)
            return true;
    }
    return false;
}

/**
 * Ends our switch once the next song plays (or a new race starts, or no song came after kGiveUpTicks); round MUS: not
 * while the switch still waits for an arcade line (the old song plays on in its state until the retry switches).
 */
void Follow(cSSXAudio* audio)
{
    const cMusicSys* music = audio;
    const int tick = PcRaceTick();
    if (s.switching && (tick < s.atTick || tick - s.atTick > kGiveUpTicks))
        s.switching = 0;                // a new race, or no song came (the music off)
    if (s.switching && music->mSongPlaying && music->mMusicState != kMusicNextSong && !RetryPending(audio))
        s.switching = 0;                // the next song plays
}

/** Round MUS, each audio update: since when the music state is 18 (s.endTick; -1 in another state). */
void TrackEnd(cSSXAudio* audio)
{
    const cMusicSys* music = audio;
    const int tick = PcRaceTick();
    if (music->mMusicState != kMusicNextSong)
        s.endTick = -1;
    else if (s.endTick < 0 || tick < s.endTick)
        s.endTick = tick;                   // first seen (or a new race's earlier tick)
}

/**
 * Why a switch is under way (0: none): one waiting for an arcade line (round MUS), the old song ending or the gap
 * before the next song (music state 18, mSongPlaying cleared; round MUS: at most kGiveUpTicks), the next song's
 * request, or ours waiting for the next song to start.
 */
const char* UnderWay(cSSXAudio* audio)
{
    const int tick = PcRaceTick();
    if (RetryPending(audio))
        return "it waits for an arcade line";
    if (s.endTick >= 0 && tick - s.endTick <= kGiveUpTicks)
        return "the song plays its ending";
    if (audio->mMusicRequestPending)
        return "the next song's request is pending";
    return s.switching ? "the next song has not started yet" : 0;
}

} // namespace

/**
 * A full reset to the start in Free Ride (@p why: what reset, for the log; round RM1: the finish-zone reset of the
 * rider this machine shows) asks for the next song, made at the next audio update (PcFreeRideMusicSndUpdate).
 * Elsewhere, in the game's own replay or with classic = 1: nothing.
 */
extern "C" void PcFreeRideMusicReset(const char* why)
{
    if (PcClassic() || !FreeRide())
        return;
    cSSXAudio* audio = cAudioInterface_bxAudio();
    if (!audio || audio->ReplayMode())
        return;
    s.asked = why;
}

/**
 * Round RM1, hook music_song (cMusicSys::StartSong, at its end; pc/net/netglue.cpp calls it): a song starts, any song
 * (the session's first, a switch's, the next after a song's own end): kMinSongTicks count from here.
 */
extern "C" void PcFreeRideMusicSongStart(void)
{
    const int tick = PcRaceTick();
    s.songTick = tick < 0 ? 0 : tick;       // (before the race's first tick: its start)
}

/**
 * Each audio update (hook snd_update, pc/hooks.cpp): the next song a reset asked for, as a transition spot moves to
 * it (the file comment), unless a switch is under way. Round MUS: not in a re-simulated frame's render (when an online
 * rollback runs one, cSSXAudio::Update included, its race tick, earlier than the switch's, read as a new race and
 * ended the switch).
 */
extern "C" void PcFreeRideMusicSndUpdate(struct cSSXAudio* audio)
{
    if (PcRollbackResimulating())
        return;                         // round MUS: a re-simulated frame's render (the function comment)
    if (audio)
        TrackEnd(audio);
    if (s.switching && audio)
        Follow(audio);
    if (!s.asked)
        return;
    const char* why = s.asked;
    s.asked = 0;
    if (!audio || !FreeRide())
        return;
    const cMusicSys* music = audio;
    if (!audio->IsMusicRadioMode()) {
        HostLog("music", "free ride: the rider's %s at race tick %d: the radio plays no music (the mountain radio): no "
                "other song", why, PcRaceTick());
        return;
    }
    if (const char* busy = UnderWay(audio)) {
        s.held++;
        HostLog("music", "free ride: the rider's %s at race tick %d: a switch is under way (%s): no other song", why,
                PcRaceTick(), busy);
        return;
    }
    const int tick = PcRaceTick();
    if (s.songTick >= 0 && tick >= s.songTick && tick - s.songTick < MinSongTicks()) {
        s.early++;                      // round RM1: the song has played less than 2:30
        HostLog("music", "free ride: the rider's %s at race tick %d: the song started at race tick %d, %d s ago (under "
                "%d s): no other song (%d kept so)", why, tick, s.songTick, (tick - s.songTick) / 60,
                MinSongTicks() / 60, s.early);
        return;
    }
    const int was = music->mSongPlaying ? music->mMusicState : -1;
    audio->SetLastMusicState(kMusicNextSong);
    const int ok = audio->SwitchToNextSong(0);
    s.switching = 1;
    s.atTick = PcRaceTick();
    s.switches++;
    HostLog("music", "free ride: the rider's %s at race tick %d: the next song (music state %d; SwitchToNextSong %s; "
            "switch %d, %d held)", why, s.atTick, was, ok ? "started" : "waits for the arcade line: retried",
            s.switches, s.held);
}
