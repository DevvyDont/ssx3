// pc/net/netglue.cpp: what the net session reads from the game (rounds N1B, N1C; docs/online/SESSION.md). Host build
// only. Kept apart from pc/net/netgame.cpp: the game's headers and <stdint.h> do not mix (pc/net/rollback.cpp's note).
#define SKIP_ASM 1
#define HOST 1
#include <string.h>

#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "be/beintnewrace.h"
#include "input/inputpad.h"
#include "main/game.h"
#include "main/gamestate.h"
#include "main/ssxapp.h"
#include "replay/replay.h"
#include "sound/pathfinderplat.h"
#include "sound/songinstance.h"
#include "sound/ssxaudio.h"
#include "ealib/sst.h"

#include "marathon.h"
#include "sndseam.h"
#include "watchsound.h"
#include "statehash.h"
#include "../tracks/tracks.h"
#include "../sitstart.h"
#include "../../host/gfx/nullgraphicsman.h"
#include "../../host/plat/audioout.h"
#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's

/**
 * Whether the simulation takes the human slots' inputs at this frame's tick: the race proper (from the countdown,
 * cGame's flow Gate and Riding, recording), exactly where the rollback ring runs (pc/net/rollback.cpp Eligible; round
 * PQ: not the finish line, by the flow as well as by the recording's end).
 * Before it (the pre-race) every machine feeds released pads, so nothing there can be mispredicted or rolled back.
 * @param game the game module (null: not)
 * @return 1 when inputs are live
 */
extern "C" int PcNetGlueInputsLive(struct cGame* game)
{
    const cAI* ai = game ? game->AI : 0;
    int replay = game && game->Replay ? game->Replay->State : kGameRecording;
    return ai && ai->CurrentAIState >= AIS_Countdown && game->mCurrentStateID >= kGFSM_Gate
           && game->mCurrentStateID < kGFSM_Finishline
           && (replay == kGameRecording || (replay >= kPreRace && replay <= kStartRace1));
}

/**
 * This machine's pad as the frame's cSSXApp::preUpdate left it (player 1's port): its 24 values.
 * @param v receives the values (zeros when there is no pad)
 */
extern "C" void PcNetGlueDevicePad(float* v)
{
    const cInputPad* dev = SSXApp ? SSXApp->InputPads[0] : 0;
    for (int k = 0; k < 24; k++)
        v[k] = dev && k < dev->NumButtons ? dev->Buttons[k].Value : 0.0f;
}

/**
 * The state hash the session compares: pc/net/statehash's groups without rand.bx, folded (FNV-1a 64). BXrandom is the
 * presentation's generator, drawn once per rendered frame: machines that render differently (a server's headless
 * frames, a client's uncapped ones) part there while the simulation agrees (docs/online/DETERMINISM.md section 6).
 * @param game   the game module
 * @param groups if not null, receives the kStateHashGroups group hashes, rand.bx's as 0 (a desync report's)
 * @return the hash, 0 without a race
 */
extern "C" unsigned long long PcNetGlueHash(struct cGame* game, unsigned int* groups)
{
    unsigned int g[kStateHashGroups];
    unsigned long long h = 14695981039346656037ull;
    if (!game || !game->AI)
        return 0;
    PcStateHash(game->AI, g);
    for (int i = 0; i < kStateHashGroups; i++) {
        if (!strcmp(PcStateHashGroupName(i), "rand.bx"))
            g[i] = 0;
    }
    if (groups)
        memcpy(groups, g, sizeof g);
    for (int i = 0; i < kStateHashGroups; i++) {
        if (!strcmp(PcStateHashGroupName(i), "rand.bx"))
            continue;
        for (int k = 0; k < 4; k++) {
            h ^= (g[i] >> (8 * k)) & 255u;
            h *= 1099511628211ull;
        }
    }
    return h;
}

namespace {

/** Race rider @p rider (cRider::mAIIndex) of @p game, or null. */
cRider* RiderOf(struct cGame* game, int rider)
{
    const cAI* ai = game ? game->AI : 0;
    if (!ai)
        return 0;
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6; i++)
        if (ai->Riders[i] && ai->Riders[i]->mAIIndex == rider)
            return ai->Riders[i];
    return 0;
}

/**
 * atan2 to about 0.005 rad (a polynomial: the bot steers with it; no C library math, which the determinism audit
 * keeps out of pc/ by name).
 */
float Atan2(float y, float x)
{
    float ax = x < 0 ? -x : x, ay = y < 0 ? -y : y, a, s, r;
    if (ax == 0.0f && ay == 0.0f)
        return 0.0f;
    a = ax > ay ? ay / ax : ax / ay;
    s = a * a;
    r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
    if (ay > ax)
        r = 1.57079637f - r;
    if (x < 0)
        r = 3.14159274f - r;
    return y < 0 ? -r : r;
}

/** An angle wrapped to -pi .. pi. */
float Wrap(float a)
{
    while (a > 3.14159265f)
        a -= 6.2831853f;
    while (a < -3.14159265f)
        a += 6.2831853f;
    return a;
}

/** The input bot's memory per rider (the server's only: no determinism needed). */
struct BotState {
    int slow, jump, fall, refTick;
    float refZ;
    int spells;                 ///< round BC1b: the stuck spells in a row without a step down the course
    float left;                 ///< the rider's lowest track distance left (MinDistanceLeft) as the first of them began
} sBot[6];

const float kBotStep = 3000.0f;         ///< cm down the course that end a row of stuck spells
/** Round BC1b: where a rider still stuck after the fall line's spell heads, from the way to its path ahead, a spell
 *  each: to the sides, back, on (the fall line only leads to the bottom of a hollow). */
const float kBotTurn[4] = {-1.57079637f, 1.57079637f, 3.14159265f, 0.0f};

} // namespace

/**
 * The server's input bot for an absent human (DESIGN 4.6.1; the debug autopilot of docs/port/MODES.md as its model):
 * the left stick toward the race's AI path ahead (cRider::IntersectPos, the look-ahead path point), stick up (tuck)
 * on the ground, a jump (Cross) after two seconds slow on the ground or, on an imported track, through the AI path's
 * jump zones (round TF2: PcTracksBotJump), and the fall line for ten seconds when the rider
 * has not dropped 400 units in ten seconds (stuck). Round BC1b: while it stays stuck (no 30 m down the course since),
 * a new way each ten seconds, to the sides, back and on (kBotTurn): the fall line only led back to the bottom of the
 * hollow on Tricky's Untracked, whose far side a tucked rider can't climb. No tricks. Round GS1: stick up at a Free
 * Ride's sit-down start, so the rider gets up (pc/sitstart.cpp). It reads the state after the previous tick.
 * @param game  the game module (null: no input)
 * @param rider the human's rider (cRider::mAIIndex)
 * @param v     receives the 24 pad values (cInputPad order)
 * @return 1 when it drove, 0 when the rider is missing or has finished (released pad)
 */
extern "C" int PcNetGlueBot(struct cGame* game, int rider, float* v)
{
    cRider* r = RiderOf(game, rider);
    memset(v, 0, 24 * sizeof *v);
    if (!r || rider < 0 || rider >= 6 || r->mFinishTime >= 0.0f)
        return 0;
    BotState& b = sBot[rider];
    int ms = r->getMotionState(), tick = game->AI->AITick;
    if (ms == 3) {                                      // the autopilot's hands-off motion state (a gate)
        if (PcSitStartWaiting(r))
            v[22] = 1.0f;   // round GS1: a Free Ride's sit-down start waits for its player's push up (stick up)
        return 1;
    }
    if (tick - b.refTick >= 600 || tick < b.refTick) {
        if (b.fall == 0 && b.refZ - r->mPosition.z < 400.0f && b.refTick != 0 && tick > b.refTick) {
            b.fall = 600;                               // stuck: the fall line for ten seconds
            if (b.spells == 0 || b.left - r->MinDistanceLeft > kBotStep) {
                b.spells = 0;
                b.left = r->MinDistanceLeft;
            }
            b.spells++;
        }
        if (tick < b.refTick)
            b.spells = 0;                               // (a new race, a heat, a restart)
        b.refTick = tick;
        b.refZ = r->mPosition.z;
    }
    float aim[2] = {r->IntersectPos.x, r->IntersectPos.y};
    const int run = PcNetMarathonBotTarget(r, b.fall > 0, aim);    // round MR2: a Marathon run's own (marathon.cpp)
    float tgt = Atan2(aim[1] - r->mPosition.y, aim[0] - r->mPosition.x);
    if (b.fall > 0) {
        b.fall--;
        if (!run)
            tgt = b.spells < 2 ? Atan2(r->mGroundNormal.y, r->mGroundNormal.x)
                               : Wrap(tgt + kBotTurn[(b.spells - 2) % 4]);
    }
    float lx = -Wrap(tgt - Atan2(r->mMatrix.row[1].y, r->mMatrix.row[1].x)) * 3.0f;
    lx = lx > 1.0f ? 1.0f : lx < -1.0f ? -1.0f : lx;
    lx = (float)(int)(lx * 2.0f + (lx < 0 ? -0.5f : 0.5f)) / 2.0f;
    float sp2 = r->mVelocity.x * r->mVelocity.x + r->mVelocity.y * r->mVelocity.y;
    int ground = ms == 0;
    b.slow = ground && sp2 < 300.0f * 300.0f ? b.slow + 1 : 0;
    if (b.jump > 0)
        b.jump--;
    if (b.slow > 120 && b.jump == 0)
        b.jump = 40;
    v[10] = b.jump > 20 ? 1.0f : 0.0f;                  // Cross (input.c's value order)
    if (ground && b.jump == 0 && PcTracksBotJump(r))
        v[10] = 1.0f;       // round TF2: held on the ground through an imported course's jump zone, the ollie at its
                            // end (aipath.cpp); never over the unstick jump above, whose release is its ollie
    if ((run || (ms == MS_Railslide && sp2 < 800.0f * 800.0f)) && b.fall > 0 && b.fall % 60 < 20)
        v[10] = 1.0f;       // round MR2: stuck in a Marathon run (a rail it stopped on, a hollow): a jump each second;
                            // round DR1: slow on a rail anywhere (Tricky's Elysium Alps: to and fro in a cable's dip)
    if (ground) {
        v[20] = lx < 0 ? -lx : 0.0f;                    // the left stick: x-, x+, y- (up: forward, the tuck)
        v[21] = lx > 0 ? lx : 0.0f;
        v[22] = 1.0f;
    }
    return 1;
}

/**
 * Whether race rider @p rider has crossed the finish line (cRider::mFinishTime >= 0).
 * @return 1 when finished, 0 when racing or missing
 */
extern "C" int PcNetGlueRiderFinished(struct cGame* game, int rider)
{
    const cRider* r = RiderOf(game, rider);
    return r && r->mFinishTime >= 0.0f;
}

/**
 * Round R1 (docs/online/RANKED.md 5.2; logging only): whether race rider @p rider barely moves, its speed
 * (cRider::mVelocity, units a second, x y and z) under @p limit. Reads the state; changes nothing.
 * @return 1 when slower than @p limit, 0 when faster or missing
 */
extern "C" int PcNetGlueRiderSlow(struct cGame* game, int rider, float limit)
{
    const cRider* r = RiderOf(game, rider);
    if (!r)
        return 0;
    const float sp2 = r->mVelocity.x * r->mVelocity.x + r->mVelocity.y * r->mVelocity.y
                      + r->mVelocity.z * r->mVelocity.z;
    return sp2 < limit * limit;
}

/**
 * The forced desync test (SSX3_NET_DESYNC, pc/net/netgame.cpp): moves race rider @p rider by 2 units along x, a
 * simulation word the state hash covers, as a determinism bug would.
 */
extern "C" void PcNetGluePerturb(struct cGame* game, int rider)
{
    cRider* r = RiderOf(game, rider);
    if (r)
        r->mPosition.x += 2.0f;
}

/**
 * The catch-up's fast-forward: the frames' pictures are built and dropped (cNullGraphicsMan's discard) while @p on;
 * round RJ: 2 drops the game's picture but presents pc/ui's (setUiOnly: the loading screen over a catch-up).
 */
extern "C" void PcNetGlueDiscard(int on)
{
    cNullGraphicsMan::setDiscard(on != 0);
    cNullGraphicsMan::setUiOnly(on == 2);
}

extern "C" SNDSTREAMCHANNEL* SNDSTRMI_getstreamptr(int streamHandle);
extern "C" void SNDSYS_entercritical(void);
extern "C" void SNDSYS_leavecritical(void);

extern "C" int PATH_getVoiceMonitor(int id);
tPathPlayer* pathxSND_getPlayer(int slot);

/**
 * Round RJ: the channel of Pathfinder path @p id's stream (0x11000001 a song's main path, 0x11000002 its overlay: as
 * cSongInstance::GetStreamHandle finds the stream; then the stream's voice, SNDSTREAMCHANNEL::shandle), or -1. Under
 * the sound system's lock.
 */
static int PathChannel(int id)
{
    const int slot = PATH_getVoiceMonitor(id);
    const tPathPlayer* p = slot >= 0 ? pathxSND_getPlayer(slot) : 0;
    const SNDSTREAMCHANNEL* s = p && p->mHandle >= 0 ? SNDSTRMI_getstreamptr(p->mHandle) : 0;
    return s ? s->shandle : -1;
}

extern "C" int PcNetGlueMusicKeep(void);
static const unsigned long long kLoopFadeNs = 2000000000ull;   ///< round MU: the loading loop's fade out kept (2 s)

/**
 * Round RJ (fork issue #17): the music's channel handles into @p keep[3], which play on while a catch-up's sound
 * effects are muted (host/plat/audio.c PlatAudioMuteEffects): the current song's stream and its overlay stream
 * (cMusicSys' song: its Pathfinder paths), and the loading screen's loop (cSSXAudio's mLoadingLoopHandle; round MU:
 * for 2 s after its stop too, while it fades out); -1 where none. Read on the main thread, the sound system's state
 * under its lock.
 */
extern "C" void PcNetGlueMusicChannels(int* keep)
{
    keep[0] = keep[1] = keep[2] = -1;
    if (!gSSXAudio)
        return;
    SNDSYS_entercritical();
    if (static_cast<cMusicSys*>(gSSXAudio)->MUSIC_Current()) {
        keep[0] = PathChannel(0x11000001);
        keep[1] = PathChannel(0x11000002);
    }
    // round MU (fork issue #52): the loading screen's loop, and after its stop its fade out (cSSXAudio::StopLoadingLoop
    // fades it over 1 s in the sound driver's time, SNDautovol): before, the mute took it the moment its handle was
    // cleared, so the loading music stopped abruptly as the race's song began
    static int lastLoop = -1;
    static unsigned long long lastLoopNs;
    const unsigned long long now = HostMonotonicNs();
    keep[2] = gSSXAudio->mLoadingLoopHandle;
    if (keep[2] >= 0) {
        lastLoop = keep[2];
        lastLoopNs = now;
    } else if (lastLoop >= 0 && now - lastLoopNs < kLoopFadeNs && PcNetGlueMusicKeep()) {
        keep[2] = lastLoop;
    }
    SNDSYS_leavecritical();
}

/** Round RJ, hook mix_voice_out (MIX_audioslice; the sound thread): the catch-up's mute (PlatAudioMixVoice). */
extern "C" int PcHook_mix_voice_out(int voice, int frames, int offset)
{
    return PlatAudioMixVoice(voice, frames, offset);
}

/** Round AU, hook mix_voice_ramp (SNDMIXI_volramp; the sound thread): the same mute for a gain ramp's 16 frames. */
extern "C" int PcHook_mix_voice_ramp(struct SNDMIXVOICE* voice)
{
    return PlatAudioMixRamp(voice);
}

// ---- round AU (fork issue #41): the music while a catch-up runs out of sight --------------------------------------

namespace {

/**
 * The music's hold: while the sound effects are muted for a catch-up (behind the loading screen, under
 * RECONNECTING...), the song keeps the phase it has, the race's own state changes and the world's triggers wait.
 */
struct sMusicHold {
    int opt;                    ///< SSX3_NET_MUSIC_HOLD (1 default; 0: the music follows the catch-up, as before)
    int on;                     ///< the hold is on (or, opt 0, the catch-up is watched for the log)
    cSongInstance* song;        ///< the song the hold last saw
    int songState;              ///< the state that song's music plays (its first state: the hold lets no other in)
    int songs;                  ///< songs started under the hold
    int changes;                ///< the music state's changes (cMusicSys::mMusicState) under it
    int lastState;              ///< the music state at the last frame
    int painter;                ///< the world painter's calls left out (hook audio_world_painter)
    int ducks;                  ///< round MU: the volume ducks left out (hook audio_duck)
    float volMin, volMax;       ///< round MU: the music's volume control (cSSXAudio::mSoundVolume[1]) under the hold
    int fromTick;               ///< the race tick the hold began at
} gMusic = {-1, 0, 0, -1, 0, 0, -1, 0, 0, 0.0f, 0.0f, 0};

/** The game's music system, or null before the audio is up. */
cMusicSys* Music()
{
    return gSSXAudio ? static_cast<cMusicSys*>(gSSXAudio) : 0;
}

/** Round AU: what the hold sees each frame: a new song (its first state is the one it plays), a state change. */
void MusicWatch(cMusicSys* m)
{
    cSongInstance* song = m && m->mSongPlaying ? m->MUSIC_Current() : 0;
    const int state = m ? m->mMusicState : -1;
    if (song != gMusic.song) {
        gMusic.song = song;
        gMusic.songState = state;
        if (song) {
            gMusic.songs++;
            HostLog("music", "a song starts under the catch-up's %s (song %d, tag %d): its state %d", gMusic.opt
                    ? "hold" : "mute", m->mCurrentSongNum, m->GetSongTag(), state);
        }
    } else if (state != gMusic.lastState) {
        gMusic.changes++;
        if (gMusic.changes <= 8 || !gMusic.opt)
            HostLog("music", "the music state %d -> %d under the catch-up's %s%s", gMusic.lastState, state,
                    gMusic.opt ? "hold" : "mute", gMusic.opt ? " (held back)" : " (played)");
    }
    gMusic.lastState = state;
}

}  // namespace

static double PcNetGlueMusicSecs(void);   // round MU: the music trace's time (below)

/**
 * Round AU (fork issue #41): the music while a catch-up runs out of sight, each frame from pc/net's SfxMute (the
 * sound effects' mute). With @p on the song keeps the phase it has (a rejoin's: the race song's prepare phase, music
 * state 36, as cSSXAudio::InGameInit starts it before the gate): the game's own hold (cMusicSys::SetHoldEvents: only
 * forced events reach the song's Pathfinder players) keeps the race's state changes (the gate drop's, the air time's)
 * from it, and the world painter's music, mix and ambience triggers are left out (hook audio_world_painter), so no
 * variation changes and no song skips. At the end the song gets the race's present state (cMusicSys::mMusicState,
 * forced) and the world painter's next tick its region's. SSX3_NET_MUSIC_HOLD=0: the music follows the catch-up as
 * before (its state changes logged).
 * @param on 1 while the sound effects are muted for a catch-up
 * @param raceTick the race tick (the log)
 */
extern "C" void PcNetGlueMusicHold(int on, int raceTick)
{
    cMusicSys* m = Music();
    if (gMusic.opt < 0) {
        const char* e = getenv("SSX3_NET_MUSIC_HOLD");
        gMusic.opt = !(e && e[0] == '0');
    }
    if (on && !gMusic.on) {
        gMusic.on = 1;
        gMusic.song = m && m->mSongPlaying ? m->MUSIC_Current() : 0;
        gMusic.songState = gMusic.lastState = m ? m->mMusicState : -1;
        gMusic.songs = gMusic.changes = gMusic.painter = gMusic.ducks = 0;
        gMusic.volMin = gMusic.volMax = gSSXAudio ? gSSXAudio->mSoundVolume[1].appliedVolume : 0.0f;
        gMusic.fromTick = raceTick;
        HostLog("music", "%s at race tick %d: the song %s (state %d)", gMusic.opt ? "held for the catch-up: the race's "
                "state changes and the world's music triggers wait" : "SSX3_NET_MUSIC_HOLD=0: the music follows the "
                "catch-up", raceTick, gMusic.song ? "plays" : "has not started yet", gMusic.lastState);
    }
    if (!gMusic.on)
        return;
    MusicWatch(m);
    if (gSSXAudio) {            // round MU: the music's volume control under the hold (fork issue #52)
        const float v = gSSXAudio->mSoundVolume[1].appliedVolume;
        gMusic.volMin = v < gMusic.volMin ? v : gMusic.volMin;
        gMusic.volMax = v > gMusic.volMax ? v : gMusic.volMax;
    }
    if (on) {
        if (gMusic.opt && m)
            m->SetHoldEvents(1);    // (the current song's: a new song gets it here, after its first state)
        return;
    }
    gMusic.on = 0;
    if (!gMusic.opt) {
        HostLog("music", "the catch-up is over at race tick %d (from %d): %d state changes and %d songs played under "
                "it", raceTick, gMusic.fromTick, gMusic.changes, gMusic.songs);
        return;
    }
    cSongInstance* song = m && m->mSongPlaying ? m->MUSIC_Current() : 0;
    if (song)
        m->SetHoldEvents(0);
    const int now = m ? m->mMusicState : -1;
    const bool send = song && song == gMusic.song && now >= 0 && now != gMusic.songState;
    if (send && !song->mStreamsOpen)
        song->mPendingEvent = now;  // (its streams not open yet: the state it gets then, forced, as the game does)
    else if (send)
        song->SendMusicEvent(now, 1);
    HostLog("music", "released at race tick %d, %.2f s (held from %d): the song in state %d%s; %d state changes and %d "
            "world painter calls held back, %d songs started", raceTick, PcNetGlueMusicSecs(), gMusic.fromTick,
            send ? now : gMusic.songState, send ? " (the race's, was the held one's)" : "", gMusic.changes,
            gMusic.painter, gMusic.songs);
    HostLog("music", "the music's volume control under the hold: %.2f .. %.2f; %d volume ducks left out", gMusic.volMin,
            gMusic.volMax, gMusic.ducks);
}

/**
 * Round MU (fork issue #52), hook audio_duck (cSSXAudio::DuckVolume: the controls of @p mask ducked to @p level, the
 * music among them under a speech line, cSSXAudio::DuckToStream and DuckByRMS). Under the catch-up's music hold a duck
 * (a level below 1) is left out: the speech it makes room for is muted, and its fade, stepped per frame
 * (cSSXAudio::UpdateDuck) at up to 32 times the race's pace, cut the music in and out (a race's rejoin on loopback:
 * the music's control from 0.91 to 0.61, -3.5 dB, and back, twice in 0.8 s). An un-duck (level 1) still runs, so a
 * duck from before the hold ends.
 * SSX3_NET_MUSIC_KEEP=0: as before.
 * @return 1 to leave the duck out
 */
extern "C" int PcHook_audio_duck(struct cSSXAudio* audio, int mask, float level)
{
    (void)audio;
    (void)mask;
    if (!gMusic.on || !gMusic.opt || level >= 1.0f || !PcNetGlueMusicKeep())
        return 0;
    gMusic.ducks++;
    return 1;
}

/**
 * Round AU, hook audio_world_painter (cSSXAudio::UpdateAudioWorldPainter, a local rider's every tick): under the
 * catch-up's music hold the world painter's music, mix and ambience triggers are left out (the next tick after the
 * hold reads the rider's region afresh). Round RM1: else, while the view is on another rider, they are read at its
 * place (pc/net/watchsound.cpp).
 * @return 1 to leave them out
 */
extern "C" int PcHook_audio_world_painter(struct cSSXAudio* audio, struct cRider* rider)
{
    if (!gMusic.on || !gMusic.opt)
        return PcNetWatchSoundPainter(audio, rider);    // round RM1: spectating, at the watched rider's place
    gMusic.painter++;
    return 1;
}

// ---- round MU (fork issues #51-#53): the music's trace ------------------------------------------------------------

namespace {

/** What the trace last logged: the song (its start, number), the music state, the loading loop. */
struct sMusicTrace {
    int opt;                    ///< SSX3_MUSIC_TRACE (1 default; 0 off; 2 every state change; 3 also the volume)
    unsigned int starts;        ///< songs started (cMusicSys::StartSong, hook music_song)
    unsigned int logged;        ///< the starts the trace has logged
    int playing;                ///< cMusicSys::mSongPlaying
    int num;                    ///< cMusicSys::mCurrentSongNum (the next song once picked)
    int cur;                    ///< the playing song's number (at its start)
    char name[12];              ///< and its name
    int state;                  ///< cMusicSys::mMusicState
    int loading;                ///< cSSXAudio::mLoadingLoopHandle (>= 0: the loading screen's loop plays)
    int changes;                ///< state changes of this song
    unsigned long long t0;      ///< the clock at the first line (the times count from it when no audio plays)
} gTrace = {-1, 0, 0, 0, -1, -1, "-", -1, -1, 0, 0};

enum { kTraceStates = 24 };     ///< a song's state changes logged at most (opt 1); the rest counted at its end

/** The current song's short name (the music .ini's section, cMusicSys::mSongName), or "-". */
const char* SongName(cMusicSys* m)
{
    static char name[12];
    if (!m || m->mCurrentSongNum < 0 || m->mCurrentSongNum >= kMaxSongs || m->mCurrentSongNum >= m->mNumSongs)
        return "-";     // round MI3: the host's 128 songs (the themes after the packs' songs were "-")
    memcpy(name, m->mSongName[m->mCurrentSongNum], 11);
    name[11] = 0;
    return name;
}

/** The audio output's position (seconds written: a WAV's time), else the seconds since the trace's first line. */
double TraceSecs()
{
    const double out = AudioOutSeconds();
    const unsigned long long now = HostMonotonicNs();
    if (!gTrace.t0)
        gTrace.t0 = now;
    return out >= 0.0 ? out : (double)(now - gTrace.t0) / 1e9;
}

}  // namespace

/** Round MU: the music trace's time (TraceSecs: the audio output's seconds, a WAV's time), for the hold's lines. */
static double PcNetGlueMusicSecs(void)
{
    return TraceSecs();
}

extern "C" int PcRaceTick(void);

extern "C" void PcFreeRideMusicSongStart(void);     // pc/freeridemusic.cpp (round RM1)

/**
 * Round MU, hook music_song (cMusicSys::StartSong, at its end): a song starts (the trace's count). Round RM1: Free
 * Ride's least time per song counts from here.
 */
extern "C" void PcHook_music_song(struct cMusicSys* music)
{
    (void)music;
    gTrace.starts++;
    PcFreeRideMusicSongStart();
}

/**
 * Round MU: the music's trace, each game frame (pc/net/rollback.cpp, update_end; not a re-simulated frame's) and after
 * the music calls the sound seam sees (pc/net/sndseam.cpp): a song's start (its number and name: cMusicSys::StartSong,
 * hook music_song), a change of its music state (cMusicSys::mMusicState: 36 the prepare phase, 0 the event's, 37 a
 * later heat's, 10 the end, 18 a song switch's), its end (states 10, 11 and 18: the song plays out its ending and no
 * song is current), the loading screen's loop. One [music] line each, with the race tick and the audio output's
 * position in seconds (a WAV's time; with no audio, the seconds since the first line). SSX3_MUSIC_TRACE=0 turns it
 * off; 2 logs every state change (else a song's first 24); 3 also the music's volume control (cSSXAudio::mSoundVolume
 * [1]: its moves of 0.04 or more, with its duck and mix levels).
 * @param why the place it was called from (the log)
 */
extern "C" void PcNetGlueMusicTrace(const char* why)
{
    if (gTrace.opt < 0) {
        const char* e = getenv("SSX3_MUSIC_TRACE");
        gTrace.opt = e && *e ? (*e - '0') : 1;
    }
    cMusicSys* m = Music();
    if (gTrace.opt <= 0 || !m)
        return;
    const int playing = m->mSongPlaying, num = m->mCurrentSongNum, state = m->mMusicState;
    const int loading = gSSXAudio->mLoadingLoopHandle;
    if (gTrace.starts != gTrace.logged) {
        if (gTrace.changes > kTraceStates && gTrace.opt == 1)
            HostLog("music", "(the last song's state changed %d times in all)", gTrace.changes);
        HostLog("music", "song %d '%s' (tag %d) starts in state %d at race tick %d, %.2f s (%s)%s", num, SongName(m),
                m->GetSongTag(), state, PcRaceTick(), TraceSecs(), why,
                gTrace.starts - gTrace.logged > 1 ? " (after another start in the same frame)" : "");
        gTrace.logged = gTrace.starts;
        gTrace.changes = 0;
        gTrace.cur = num;
        memcpy(gTrace.name, SongName(m), sizeof gTrace.name);
    } else if (playing != gTrace.playing || (playing && state != gTrace.state)) {
        if (++gTrace.changes <= kTraceStates || gTrace.opt > 1 || !playing)
            HostLog("music", "song %d '%s': state %d -> %d%s at race tick %d, %.2f s (%s)", gTrace.cur,
                    gTrace.name, gTrace.state, state,
                    playing ? "" : !gTrace.playing ? " (no song is current)"
                    : state == 10 || state == 11 || state == 18 ? ": the song ends (it plays out its ending; no song "
                    "is current)" : ": the song stops", PcRaceTick(), TraceSecs(), why);
    } else if (playing && num != gTrace.num) {
        HostLog("music", "the next song is %d '%s' (picked; song %d plays on) at race tick %d, %.2f s (%s)", num,
                SongName(m), gTrace.cur, PcRaceTick(), TraceSecs(), why);
    }
    if ((loading >= 0) != (gTrace.loading >= 0))
        HostLog("music", "the loading screen's loop %s at race tick %d, %.2f s (%s)", loading >= 0 ? "plays" : "stops",
                PcRaceTick(), TraceSecs(), why);
    static float vol = -1.0f;
    const float v = gSSXAudio->mSoundVolume[1].appliedVolume;
    if (gTrace.opt >= 3 && (v - vol > 0.04f || vol - v > 0.04f)) {
        HostLog("music", "the music's volume %.2f (duck %.2f, mix %.2f) at race tick %d, %.2f s (%s)", v,
                gSSXAudio->mDuckLevel[1], gSSXAudio->mMixLevel[1], PcRaceTick(), TraceSecs(), why);
        vol = v;
    }
    gTrace.playing = playing;
    gTrace.num = num;
    gTrace.state = state;
    gTrace.loading = loading;
}

extern "C" int PcRaceActive(void);              // pc/net/race.cpp
extern "C" int PcRaceBeforeCountdown(void);

/**
 * Round MU: SSX3_NET_MUSIC_KEEP (1 default): an online event keeps one song from its opening into the event (fork
 * issue #51), through a rejoin's catch-up at a steady volume, the loading loop fading out (#52) and, in Big Air and
 * Super Pipe, through its heats (#53); 0 the music as before (0.5.0: tests).
 */
extern "C" int PcNetGlueMusicKeep(void)
{
    static int keep = -1;
    if (keep < 0) {
        const char* e = getenv("SSX3_NET_MUSIC_KEEP");
        keep = !(e && e[0] == '0');
    }
    return keep;
}

/**
 * Round MU (fork issues #51, #52), hook music_event (cSSXAudio::HandleMusicEvent: a script's music event @p id, the
 * opening's or the race's; @p transport set for the transport's 19 / 20). Events 21-25 change the song: a new one is
 * picked, the playing one fades out over 1 s and the new one starts 3 s later in its prepare phase (PostMusicRequest
 * kind 3). The career comes to an event with the transport's song playing ("pktrans": cSSXAudio::InGameInit leaves
 * it), so its opening's change starts the event's song, which carries on into the event. Online InGameInit has already
 * started the event's song in its prepare phase (music state 36), so the change gave a second song at the start; a
 * rejoin's opening, run fast behind the loading screen, gave it at the hand-back. Here, in a descriptor race, a change
 * is left out while a song of the playlist plays (tag kSONGTAG_None) and the event has not reached its countdown (its
 * load, opening and barrier; a later heat's too) or a catch-up's music hold is on: that song carries on. Every music
 * event of a descriptor race is logged.
 * @return 1 to leave the event out
 */
extern "C" int PcHook_music_event(struct cSSXAudio* audio, int id, int transport)
{
    cMusicSys* m = Music();
    (void)audio;
    if (!PcRaceActive() || !m)
        return 0;
    const bool change = id >= 21 && id <= 25;
    const bool before = PcRaceBeforeCountdown() != 0, held = gMusic.on && gMusic.opt;
    const bool keep = change && PcNetGlueMusicKeep() && m->mSongPlaying && m->GetSongTag() == kSONGTAG_None
                      && (before || held);
    HostLog("music", "music event %d%s at race tick %d, %.2f s (%s)%s", id, transport ? " (the transport's)" : "",
            PcRaceTick(), TraceSecs(), before ? "before the countdown" : held ? "under the catch-up's hold"
                                              : "the event", keep ? ": a song change, left out: the song carries on"
                                              : change ? ": a song change" : "");
    // round MA (fork issue #56): a Marathon run's helicopter is the career's first visit to the peak (its opening:
    // cGFTrackStartState::preloadInit, hook track_intro), whose transport end (19) would play the first visit's music:
    // on Peak 1 the peak theme ("Peak1", music state 12) with the music state 11 recorded as done, so the first
    // station's song change (the world painter's trigger 11) found it done and the theme played on to station B; on
    // Peaks 2 and 3 a new song and the DJ's welcome. A peak run is never a first visit in the career: the transport
    // end does what it does there (nothing, in a time or points challenge) and the event's song starts with the run
    // (PcNetGlueMusicPreEventDone).
    if (id == 19 && transport && audio && audio->mFirstTimeOnPeak && PcNetMarathonOn() && PcNetGlueMusicKeep()) {
        audio->mFirstTimeOnPeak = 0;
        HostLog("music", "the Marathon run's helicopter: not the career's first visit to the peak (its music after the "
                "drop left out)");
    }
    return keep;
}

/**
 * Round MA (fork issue #56): the race layer closed the pre-event overlay at the start (pc/net/race.cpp, the intro's
 * skip: the overlay manager's "next overlay"). A Marathon run's overlay is the peak challenges' (game path 0:
 * cOVState_CHALLENGE_PREEVENT), whose accept (the player's Cross in the career: onWidgetEvent) also starts the event's
 * music: cSSXAudio::StartEventWithNoStartGate (the time and points challenges, which have no gate: the playing song to
 * its event phase, music state 0, or with none a new song in it, and the DJ's song announcement). Closed without that
 * press, the run had no event music. The song playing here is the helicopter's ("pktrans", kSONGTAG_PkTrans: a loop
 * of 1.6 s that no music state changes), which the career never carries into an event (it plays only for a first
 * visit's arrival, followed by the free ride's music): it ends at the start, so the call starts a song of the
 * location's playlist in its event phase, as a peak run's start does in the career.
 *
 * Round HB (fork issue #81): the other events on the backcountry (the Race and Backcountry Jam / Showoff, game path 2)
 * open with the same helicopter (pc/net/intro.cpp); at Happiness (14) the track start plays its song
 * (cGFTrackStartState_preloadUpdate: cSSXAudio::PlayPkTransSong, at 14 only). On path 2 nothing ended it: the
 * transport's end (music event 19) needs cSSXAudio::mInTransport, which only the career's first visit sets (path 0's
 * preloadInit); InGameInit had started the event's song at the load, and the helicopter's replaced it; the countdown
 * (CountdownBeep) replaces a peak theme or a character song only; and the Jam's overlay (cOVState_MULTI_PREEVENT::
 * onLoseFocus: StartEventWithNoStartGate) found a song playing, so it only set its music state 0. The loop played to
 * the finish. Round MA's fix ran in a Marathon run only. Now, at this point (the helicopter is over: the race layer
 * closes the overlay before the countdown), the helicopter's loop ends and the event's music starts as in any other
 * event: a Race gets a song of the player's playlist in its prepare phase (music state 36, as InGameInit starts it at
 * an event's load), which the gate's drop takes to its event phase (0); a Backcountry Jam or Showoff (mode 6) gets it
 * from its overlay's own call, which with no song playing picks one from the playlist and starts it in its event phase
 * with the DJ's song announcement. Ruthless (15) and The Throne (16) play no helicopter song: InGameInit's song carries
 * on there, as before.
 *
 * Presentation only: the calls run in the sound seam's presentation scope (never recorded with a frame).
 * SSX3_NET_MUSIC_KEEP=0: as before.
 */
extern "C" void PcNetGlueMusicPreEventDone(void)
{
    if (!gSSXAudio || !PcNetGlueMusicKeep())
        return;
    cMusicSys* m = Music();
    const int transport = m && m->mSongPlaying && m->GetSongTag() == kSONGTAG_PkTrans;
    if (!PcNetMarathonOn() && !transport)
        return;                         // no helicopter song: the event's song plays (InGameInit's)
    const int was = PcSndSeamPresentation(1);
    if (transport)
        m->StopSong();                  // the helicopter's loop ends with the drop
    const int mode = cBENewRaceInterface_newRace.cGameMode;
    const bool marathon = PcNetMarathonOn() != 0;
    const bool gate = !marathon && mode != kGAMEMODE_TIMECHALLENGE && mode != kGAMEMODE_PNTSCHALLENGE;
    if (marathon) {
        gSSXAudio->StartEventWithNoStartGate();
    } else if (gate) {
        gSSXAudio->PickRandomSong();    // as InGameInit (outside the World Circuit): the prepare phase to the gate
        gSSXAudio->StartLocationMusic(36, 0, kPEAKBIT_FromLocation, 0);
    }
    PcSndSeamPresentation(was);
    if (marathon)
        HostLog("music", "the Marathon run starts at race tick %d, %.2f s: the event's music, as the peak challenges' "
                "pre-event overlay starts it (cSSXAudio::StartEventWithNoStartGate%s)", PcRaceTick(), TraceSecs(),
                transport ? "; the helicopter's song ended first" : "");
    else
        HostLog("music", "the helicopter is over at race tick %d, %.2f s: its song ended; the event's music %s",
                PcRaceTick(), TraceSecs(),
                gate ? "starts in its prepare phase, as at any event's load (the gate's drop: its event phase)"
                     : "starts with the overlay's close (cSSXAudio::StartEventWithNoStartGate: its event phase)");
    PcNetGlueMusicTrace(marathon ? "StartEventWithNoStartGate__9cSSXAudio" : gate ? "StartLocationMusic__9cSSXAudioiiii"
                        : "StopSong__9cMusicSys");
}
