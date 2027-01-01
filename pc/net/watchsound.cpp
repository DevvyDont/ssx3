// pc/net/watchsound.cpp: the watched rider's own sounds while spectating and in the replay viewer (round SS, fork
// issue #105; docs/online/RACE.md section 17, docs/port/AUDIO.md "The watched rider's sounds"). Host build only; inert
// outside a descriptor race's spectating (offline games and the PS2 build keep the game's rule).
//
// The game's rule. The simulation calls the sound subsystem for every rider (a boost, a recover tap, a trick's points,
// a landed uber or monster trick), and the sound function decides: the player's own sounds (the points ticks, the
// boost loop and its chimes, the recover hits, the uber and monster lines, the walls, the icons...) play for a local
// human (mIsHuman and mIsLocal), non-positional, with their per-view state indexed by the rider's mViewIndex; the
// arcade voice's lines for the focus rider (cSSXAudio::GetFocusRider(-1), the leading local human). Spectating moves
// the camera and the listener, so the positional sounds already follow the watched rider by distance, but these stayed
// the local rider's: the replay viewer's slot rides on, and its ticks, boosts and lines played over the rider shown.
//
// The port's rule, the engine's own for a view: while this machine's view is on another rider W (the spectate choice
// of the simulated tick, pc/net/spectate.cpp; the replay viewer the same), W is the audio's player. Three hooks at the
// sound subsystem's own tests (src/sound/soundsys.cpp, host-only lines):
//  - snd_player, after each test of a local human in the player's own sounds: nonzero when this machine's answer
//    differs from the game's (W is the player, the local rider is not);
//  - snd_player_view, where those sounds index their per-view state by mViewIndex (W's is -2 or -1, no view here):
//    W's view is 0, the local rider's 1, a view a descriptor race never shows, so its state never disturbs W's;
//  - snd_focus_rider, after GetFocusRider(-1) in the arcade voice's checks, the 1st place chime and the super-uber
//    line: W.
// boost_bar_rider (pc/net/race.cpp) gives view 0 to W when it has a HUD boost bar. A computer has none: its
// cRiderMetrix gets HUD effects only for a rider with a view (cRiderMetrix::linkToRider), so the sounds the game ties
// to them (the points ticks, max power, the uber spin, the bar's ticks) never happen for it; its boosts, tweaks, uber
// landings and recover taps do. The music, the finish, the crowd, the ambience, the world triggers and the PA stay the
// local player's (rounds HS, MUS, ANN), except, since round RM1 (the user's 2026-12-21 list: a reset of the local
// rider's moved the music of the rider watched), what a rider's own riding does to them:
//  - the world painter's music triggers (the dynamic music zones), mix presets and ambience regions
//    (cSSXAudio::UpdateAudioWorldPainter, hook audio_world_painter: PcNetWatchSoundPainter) are queried at W's place
//    while the local rider rides (after its finish, the finish's music rules: round HS);
//  - the music's dip after a crash or a reset (func_0028F108: the music ramp from silence; cSSXAudio::Wipeout's crowd
//    fall cheer with it, cSSXAudio::PlayerResetEvent) and its duck in a long air (cSSXAudio::UpdateAirTimeVolume: the
//    wind, the song's base volume and overlay): W's, through snd_player, snd_player_view and snd_focus_rider there.
//
// Determinism. Every hooked function is void and changes only the sound object's members, monitors and speech
// requests (outside the rollback set: gSSXAudio is a kept range); the simulation reads none of it. The answers come
// from the choice by tick, so a re-simulated call that runs (pc/net/sndseam.cpp: no match) answers as its tick did, and
// a matched one is not run. The handover at a switch (PcNetWatchSoundTick: first runs only) runs in the seam's
// presentation scope (PcSndSeamPresentation), so it is never recorded or undone.
//
// Online, a watched remote human is predicted, like its pose: a press comes late by the rollback (once); a held input
// predicted on past its release can make a sound the corrected ticks do not (the seam stops it if still playing).
//
// Tests: SSX3_NET_WATCH_SOUND=0 keeps the game's rule (comparisons); SSX3_SND_PLAYER_TRACE=1 logs each hooked call
// while this machine watches another rider: the function, the rider, played or silent, the game's answer, and whether
// it ran in a re-simulation.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "ai/ai.h"
#include "ai/hudfx.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "ai/ridermetrix.h"
#include "worldpainter/worldpainterquery.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "sound/ssxaudio.h"
#include "pc_hook.h"

#include "../../host/plat/hostlog.h"
#include "feats.h"
#include "match.h"
#include "race.h"
#include "rollback.h"
#include "sndseam.h"
#include "spectate.h"
#include "watchsound.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's (as race.cpp)
extern "C" int atoi(const char* s);
extern "C" cSSXAudio* cAudioInterface_bxAudio() __asm__("bxAudio__15cAudioInterface");
extern "C" void func_0028D988(void* self, void* rider, const void* obj);  // the music triggers

namespace {

const int kBoostBarFx = 6;      ///< the boost bar's HUD effect (cSSXAudio::UpdateBoostBar reads HUDfx[6])

struct {
    int read;                   ///< the switches read
    int off;                    ///< SSX3_NET_WATCH_SOUND=0: the game's rule
    int trace;                  ///< SSX3_SND_PLAYER_TRACE=1
    int player;                 ///< the cAI::Riders index of the last handover's player (-1: the local rider)
    unsigned int played, silenced;  ///< while watching: the watched rider's calls played, the local rider's silenced
    int bar;                    ///< the trace: the watched rider's boost bar (tenths) last seen
} s = {0, 0, 0, -1, 0, 0, 0};

void Read()
{
    if (s.read)
        return;
    s.read = 1;
    const char* e = getenv("SSX3_NET_WATCH_SOUND");
    s.off = e && *e && !atoi(e);
    e = getenv("SSX3_SND_PLAYER_TRACE");
    s.trace = e && *e && atoi(e);
    if (s.off)
        HostLog("watchsound", "SSX3_NET_WATCH_SOUND=0: the player's sounds stay the local rider's (the game's rule)");
}

/**
 * The rider this machine's view is on, when it is not the local rider: the spectate choice of the simulated tick
 * (the newest at render time), whatever SSX3_NET_WATCH_SOUND says. @param local out: the local rider @return the
 * rider, or 0 (no descriptor race, no local slot, the local rider's own view)
 */
cRider* Shown(cRider** local)
{
    const int w = PcNetSpectateWatched();
    if (w < 0 || w >= kPcRaceSlots)
        return 0;
    cGame* game = SSXApp ? SSXApp->Game : 0;
    cAI* ai = game ? game->AI : 0;
    const int slot = PcRaceLocalSlot();
    if (!ai || slot < 0 || slot >= kPcRaceSlots || w >= ai->NumberOfRidersAllocated)
        return 0;
    cRider* r = ai->Riders[w];
    cRider* me = (cRider*)ai->Players[slot];
    if (!r || r == me)
        return 0;
    if (local)
        *local = me;
    return r;
}

/** The rider whose player sounds play in place of the local rider's (Shown, unless SSX3_NET_WATCH_SOUND=0), or 0. */
cRider* Watched(cRider** local = 0)
{
    Read();
    return s.off ? 0 : Shown(local);
}

/** @return @p r's cAI::Riders index, -1 when none */
int IndexOf(const cRider* r)
{
    cGame* game = SSXApp ? SSXApp->Game : 0;
    cAI* ai = game ? game->AI : 0;
    for (int i = 0; r && ai && i < ai->NumberOfRidersAllocated && i < kPcRaceSlots; i++)
        if (ai->Riders[i] == r)
            return i;
    return -1;
}

/** @return 1 when @p r has the HUD boost bar cSSXAudio::UpdateBoostBar reads (a human's; a computer has none) */
bool HasBar(const cRider* r)
{
    return r->mMetrix && r->mMetrix->HUDfx && r->mMetrix->NumHUDfx > kBoostBarFx;
}

/**
 * @return the boost bar's fill in tenths, as cSSXAudio::UpdateBoostBar reads it: CurDecay / MaxDecay (the fill is set
 * by cHUDFX::setAsync: CurDecay -fill, MaxDecay -1); 0 when none or not set yet
 */
int BarTenths(const cRider* r)
{
    const cHUDFX* fx = HasBar(r) ? &r->mMetrix->HUDfx[kBoostBarFx] : 0;
    if (!fx || fx->MaxDecay == 0.0f)
        return 0;
    const float v = fx->CurDecay / fx->MaxDecay * 10.0f;
    return v > 0.0f ? (int)v : 0;   // (truncation: floor for the bar's non-negative fill)
}

/**
 * The handover to player @p p (the watched rider, or the local rider when the view comes back): the old player's 2D
 * loops stop as cSSXAudio::StopRiderLoops stops them (the turbo, the uber spin), and the state the game keeps for the
 * player starts from @p p's, so the switch itself makes no tick, beep or line: the boost bar's last fill and the uber
 * timer's half-seconds (view 0), the points' last remainder (0: the first call after makes no tick), the recover hits'
 * progress, the uber level. A boost under way starts its loop, as its TurboOn would have.
 */
void Handover(cSSXAudio* a, cRider* p)
{
    const int was = PcSndSeamPresentation(1);
    if (a->mTurboRef > 0)
        a->BANKMONITOR_StopHandle(a->mTurboHandle, 1, 0.0f);
    a->mTurboRef = 0;
    a->EndUberSpin(0);
    a->mPointsLastValue = 0;
    a->mLastWipeoutRecoverPercent[0] = 0.0f;
    a->mLastUberLevel = p->mUberLevel;
    a->mBoostBarPreviousValue[0] = BarTenths(p);
    a->mUberSecPreviousValue[0] = p->mUberTimer > 0.0f ? (int)(p->mUberTimer * 2.0f) : 0;
    if (p->mBoostStrength > 0.0f && p->mFinishTime < 0.0f)
        a->TurboOn(p, false);
    PcSndSeamPresentation(was);
}

} // namespace

extern "C" int PcHook_snd_player(struct cRider* rider, const char* site)
{
    cRider* me = 0;
    if (site && !strcmp(site, "LandedMonsterCombo"))
        PcNetFeatMonster(rider);    // round ACLOG: the race server's counters (pc/net/feats.cpp; inert elsewhere)
    Read();
    cRider* w = rider ? Shown(&me) : 0;
    if (!w)
        return 0;
    const bool game = rider->mIsHuman && rider->mIsLocal;
    const bool mine = s.off ? game : rider == w;
    if (mine && rider == w)
        s.played++;
    else if (game && !mine)
        s.silenced++;
    if (s.trace && (game || rider == w) && strcmp(site ? site : "", "UpdateBoostBar") != 0)  // (each frame: below)
        HostLog("watchsound", "race tick %d: %s, rider %d (%s): %s%s", PcRaceTick(), site ? site : "?",
                IndexOf(rider), rider == w ? "watched" : rider == me ? "local" : "another",
                mine ? "plays" : "silent", PcRollbackResimulating() ? " (re-simulated)" : "");
    return game != mine;
}

extern "C" void PcHook_snd_player_view(struct cRider* rider, int* view)
{
    cRider* me = 0;
    cRider* w = Watched(&me);
    if (!w)
        return;
    if (rider == w)
        *view = 0;
    else if (rider == me)
        *view = 1;
}

extern "C" void PcHook_snd_focus_rider(struct cRider** rider)
{
    if (cRider* w = Watched())
        *rider = w;
}

extern "C" void PcNetWatchSoundBoostBar(int view, struct cRider** rider)
{
    cRider* w = Watched();
    if (!w)
        return;
    *rider = view == 0 && HasBar(w) ? w : 0;
    const int bar = view == 0 ? BarTenths(w) : s.bar;
    if (s.trace && bar != s.bar && !s.off)  // the bar's tenths: a rise is UpdateBoostBar's tick
        HostLog("watchsound", "race tick %d: the watched rider %d's boost bar %d -> %d tenths%s", PcRaceTick(),
                IndexOf(w), s.bar, bar, *rider ? "" : " (no HUD bar: no ticks)");
    s.bar = bar;
}

extern "C" void PcNetWatchSoundTick(struct cGame* game)
{
    (void)game;
    if (PcRollbackResimulating())
        return;
    cRider* me = 0;
    cRider* w = Watched(&me);
    const int now = w ? IndexOf(w) : -1;
    if (now == s.player)
        return;
    if (!w) {                           // back to the local rider (or out of the race: its loops stop all the same)
        cGame* g = SSXApp ? SSXApp->Game : 0;
        const int slot = PcRaceLocalSlot();
        me = g && g->AI && slot >= 0 && slot < kPcRaceSlots ? (cRider*)g->AI->Players[slot] : 0;
    }
    cSSXAudio* a = cAudioInterface_bxAudio();
    cRider* p = w ? w : me;
    if (a && p)
        Handover(a, p);
    HostLog("watchsound", "race tick %d: the player's own sounds are rider %d's (%s); while watching so far: %u calls "
            "of the watched rider played, %u of the local rider silenced", PcRaceTick(), p ? IndexOf(p) : -1,
            w ? "the rider watched" : "the local rider", s.played, s.silenced);
    s.player = now;
}

extern "C" int PcNetWatchSoundPainter(struct cSSXAudio* audio, struct cRider* rider)
{
    cRider* me = 0;
    cRider* w = audio && rider ? Watched(&me) : 0;
    if (!w || rider != me || rider->mViewIndex != 0 || me->mFinishTime >= 0.0f)
        return 0;                       // the game's own (the local rider's region; after its finish, round HS's)
    // As cSSXAudio::UpdateAudioWorldPainter does at the local rider's place, at W's: the local rider stays the rider
    // passed, the focus rider the music, mix and ambience answer to (GetFocusRider(-1)), so the triggers' owner and
    // their memory (the last region: a switch to W reacts to W's region) stay the game's
    const t4Vector pos = *w->getPosition();
    const float k = -99999.0f;
    if (audio->IsMusicRadioMode()) {
        func_0028D988(audio, me, audio->mpMusicTriggerQuery[0]->queryPosition(pos.x, pos.y, k));
        audio->ReactToWPMixEvent(me, (tWPInGameData*)audio->mpMixQuery[0]->queryPosition(pos.x, pos.y, k));
    }
    if (audio->NeedWPAmbience())
        audio->ReactToWPAmbienceEvent(me, audio->mpAmbienceQuery[0]->queryPosition(pos.x, pos.y, k));
    return 1;
}
