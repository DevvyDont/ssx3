// pc/net/netglue.cpp: what the net session reads from the game (rounds N1B, N1C; docs/online/SESSION.md). Host build
// only. Kept apart from pc/net/netgame.cpp: the game's headers and <stdint.h> do not mix (pc/net/rollback.cpp's note).
#define SKIP_ASM 1
#define HOST 1
#include <string.h>

#include "ai/ai.h"
#include "ai/rider.h"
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
#include "statehash.h"
#include "../../host/gfx/nullgraphicsman.h"
#include "../../host/plat/audioout.h"
#include "../../host/plat/hostlog.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's

/**
 * Whether the simulation takes the human slots' inputs at this frame's tick: the race proper (from the countdown,
 * cGame's flow Gate .. Finishline, recording), exactly where the rollback ring runs (pc/net/rollback.cpp Eligible).
 * Before it (the pre-race) every machine feeds released pads, so nothing there can be mispredicted or rolled back.
 * @param game the game module (null: not)
 * @return 1 when inputs are live
 */
extern "C" int PcNetGlueInputsLive(struct cGame* game)
{
    const cAI* ai = game ? game->AI : 0;
    int replay = game && game->Replay ? game->Replay->State : kGameRecording;
    return ai && ai->CurrentAIState >= AIS_Countdown && game->mCurrentStateID >= kGFSM_Gate
           && game->mCurrentStateID <= kGFSM_Finishline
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
} sBot[6];

} // namespace

/**
 * The server's input bot for an absent human (DESIGN 4.6.1; the debug autopilot of docs/port/MODES.md as its model):
 * the left stick toward the race's AI path ahead (cRider::IntersectPos, the look-ahead path point), stick up (tuck)
 * on the ground, a jump (Cross) after two seconds slow on the ground, and the fall line for ten seconds when the rider
 * has not dropped 400 units in ten seconds (stuck). No tricks. It reads the state after the previous tick.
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
    if (ms == 3)
        return 1;                                       // the autopilot's hands-off motion state
    if (tick - b.refTick >= 600 || tick < b.refTick) {
        if (b.fall == 0 && b.refZ - r->mPosition.z < 400.0f && b.refTick != 0 && tick > b.refTick)
            b.fall = 600;                               // stuck: the fall line for ten seconds
        b.refTick = tick;
        b.refZ = r->mPosition.z;
    }
    float aim[2] = {r->IntersectPos.x, r->IntersectPos.y};
    const int run = PcNetMarathonBotTarget(r, b.fall > 0, aim);    // round MR2: a Marathon run's own (marathon.cpp)
    float tgt = Atan2(aim[1] - r->mPosition.y, aim[0] - r->mPosition.x);
    if (b.fall > 0) {
        b.fall--;
        if (!run)
            tgt = Atan2(r->mGroundNormal.y, r->mGroundNormal.x);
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
    if (run && b.fall > 0 && b.fall % 60 < 20)
        v[10] = 1.0f;       // round MR2: stuck in a Marathon run (a rail it stopped on, a hollow): a jump each second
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

/**
 * Round RJ (fork issue #17): the music's channel handles into @p keep[3], which play on while a catch-up's sound
 * effects are muted (host/plat/audio.c PlatAudioMuteEffects): the current song's stream and its overlay stream
 * (cMusicSys' song: its Pathfinder paths), and the loading screen's loop (cSSXAudio's mLoadingLoopHandle); -1 where
 * none. Read on the main thread, the sound system's state under its lock.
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
    keep[2] = gSSXAudio->mLoadingLoopHandle;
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
    int fromTick;               ///< the race tick the hold began at
} gMusic = {-1, 0, 0, -1, 0, 0, -1, 0, 0};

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
        gMusic.songs = gMusic.changes = gMusic.painter = 0;
        gMusic.fromTick = raceTick;
        HostLog("music", "%s at race tick %d: the song %s (state %d)", gMusic.opt ? "held for the catch-up: the race's "
                "state changes and the world's music triggers wait" : "SSX3_NET_MUSIC_HOLD=0: the music follows the "
                "catch-up", raceTick, gMusic.song ? "plays" : "has not started yet", gMusic.lastState);
    }
    if (!gMusic.on)
        return;
    MusicWatch(m);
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
    HostLog("music", "released at race tick %d (held from %d): the song in state %d%s; %d state changes and %d world "
            "painter calls held back, %d songs started", raceTick, gMusic.fromTick, send ? now : gMusic.songState,
            send ? " (the race's, was the held one's)" : "", gMusic.changes, gMusic.painter, gMusic.songs);
}

/**
 * Round AU, hook audio_world_painter (cSSXAudio::UpdateAudioWorldPainter, a local rider's every tick): under the
 * catch-up's music hold the world painter's music, mix and ambience triggers are left out (the next tick after the
 * hold reads the rider's region afresh).
 * @return 1 to leave them out
 */
extern "C" int PcHook_audio_world_painter(struct cSSXAudio* audio, struct cRider* rider)
{
    (void)audio;
    (void)rider;
    if (!gMusic.on || !gMusic.opt)
        return 0;
    gMusic.painter++;
    return 1;
}
