// pc/net/announcer.cpp: the PA announcer in an online race (round ANN; docs/port/AUDIO.md "The PA online"). Host build
// only; inert outside a descriptor race. Presentation only: speech is the sound subsystem's, outside the simulation.
//
// The game's speech has four voices, told apart by the identity a line's request asks for (cSpeechSys::AddRequest):
// the DJ (10, Radio Big: the songs, the locations, between events), the PA (11, the event's announcer:
// cSSXAudio::SpeakPAEventStart .. SpeakPALine8379, every one of them identity 11), the arcade voice (12: boosts, uber
// and monster tricks) and the riders (their character). The PA's lines and when the game asks for them:
//  - 8379 / 8387, the location's welcome (cSSXAudio::StartEvent on paths 1 and 2; the gate's drop of a last heat);
//  - 8388, "<rider> is in <place>" (SpeakPAPlace): world audio trigger 77 (kAUDIO_TRIGGER_PA_Trigger: the PA's spots
//    on a course) about the focus rider of the view, the local rider; and a non-race event's finish;
//  - 8389, "<rider> finishes in <place>" (SpeakPARiderPlace): cSSXAudio::OnFinishEvent, the local rider's finish in a
//    race (cSSXAudio::IsRaceEvent: a race course, a race or a time challenge);
//  - 8384-8386, 8391: the career's event start and result, by the event's scripts.
// The PS2's rules keep the PA off the backcountry: its events there are the rival race and jam (events 4 and 5), whose
// place lines go to the rider's own voice instead (a 1 s monitor, cSSXAudio::SpeakPlace: line 8377); the speech data
// has no welcome for locations 14-16 and the backcountry worlds no PA spot. A peak run (events 6-11) makes no 8388
// (SpeakPAPlace returns at once), but its finish still asks for 8389 (SpeakPARiderPlace has no such test).
//
// Online that went wrong in three places (measured with the speech requests logged: AUDIO.md):
//  1. Spectating. Trigger 77 fires where the camera is (cGame::update calls cWorldSound::TriggerWorldAudio with each
//     view camera's position), and pc/net/spectate.cpp moves the camera to the watched rider. Entering a PA spot with
//     the watched rider, or switching to a rider inside one, made a new trigger instance, which asked for 8388 about
//     the view's focus rider: the local rider, finished ("<your rider> is in 1st place"). Every switch in and out of a
//     spot made another (Snow Jam's spot near the end of the course: the spam the user heard).
//  2. The backcountry's Race (round EV: the online Race, game mode 0, at 14-16) is a race event: its finish asked for
//     8389, a line the PS2's backcountry never plays.
//  3. A Marathon run (round MR: the career's peak events 6-11 from a descriptor) asked for 8389 at its finish.
// The user's rules (2026-12-15): while spectating, no such line (or only about the watched rider, at its own events);
// no PA at all on the backcountry or in a Marathon run, the DJ and the music unchanged. So, in a descriptor race, the
// PA's requests (identity 11) are refused (hook speech_request): on the backcountry (the race's location 14-16, or an
// imported course of that kind since round BC1: PcNetBackcountry; any event: the Race, Backcountry Jam and Showoff,
// Free Ride), in a Marathon run (events 6-11), and once this machine has
// switched its view to another rider (PcNetSpectateStarted: to the race's end, the view back on the local rider
// included, so no switch ever speaks). A refused 8388 is as a played one for its trigger (SpeakPAPlace returns true:
// the trigger instance plays nothing more while the camera stays in the spot). The riders' own lines, the DJ and the
// arcade voice are untouched; offline games (no descriptor) keep the PS2's rules. Round RP1: none in a replay either.
//
// Tests: SSX3_SPEECH_TRACE=1 logs every speech request ("[speech] request <line> by <identity> at race tick T").
#include <stdio.h>
#include <stdlib.h>

#define SKIP_ASM 1
#define HOST 1
#include "be/beintnewrace.h"
#include "pc_hook.h"

#include "../../host/plat/hostlog.h"
#include "format.h"
#include "race.h"
#include "replayview.h"
#include "spectate.h"

namespace {

enum {
    kSpeakerDJ = 10,            ///< the DJ's lines' identity (cSSXAudio::SpeakDJLine8392 .. SpeakDJEventResult)
    kSpeakerPA = 11,            ///< the PA's (cSSXAudio::SpeakPAEventStart .. SpeakPALine8379)
    kSpeakerArcade = 12,        ///< the arcade voice's (cSSXAudio::SpeakArcadeBoost .. SpeakArcadeMultiplier)
    kLogMax = 40,               ///< refusals logged per race
};

struct {
    int trace;                  ///< SSX3_SPEECH_TRACE (read once; -1 not yet)
    int race;                   ///< the race (PcRaceNumber) the count is for
    int logged;                 ///< refusals logged in it
} s = {-1, -1, 0};

/** Why the PA has no place in this race now, or 0 (it speaks as on the PS2). */
const char* Silence()
{
    PcRaceDesc d;
    if (!PcRaceGetDesc(&d))
        return 0;
    if (d.gameEvent >= kGAMEEVENT_TIME_PEAK1 && d.gameEvent <= kGAMEEVENT_POINTS_PEAK3)
        return "a Marathon run";
    if (PcNetBackcountry(&d))       // (round BC1: both games' Untracked too)
        return "the backcountry";
    if (PcNetSpectateStarted())
        return "spectating";
    if (PcReplayViewOn())
        return "a replay";          // round RP1: the camera goes from rider to rider (docs/online/REPLAYS.md 5.3)
    if (PcRaceSpectator())
        return "a spectator";       // round SV1: as a replay (its camera goes from rider to rider)
    return 0;
}

const char* Speaker(int identity)
{
    switch (identity) {
    case kSpeakerDJ:
        return "the DJ";
    case kSpeakerPA:
        return "the PA";
    case kSpeakerArcade:
        return "the arcade voice";
    default:
        return "a rider";
    }
}

} // namespace

/**
 * Hook speech_request (cSpeechSys::AddRequest, first): speech instance @p instance asks for line @p requestId spoken
 * by @p identity. In a descriptor race the PA's lines are refused where the PA has no place (Silence).
 * @return 1: refused (AddRequest returns false), 0: the game's own request
 */
extern "C" int PcHook_speech_request(struct cSpeechSys* speech, int instance, int requestId, int identity)
{
    (void)speech;
    if (s.trace < 0) {
        const char* e = getenv("SSX3_SPEECH_TRACE");
        s.trace = e && *e == '1';
    }
    if (!PcRaceActive()) {
        if (s.trace)
            HostLog("speech", "request %d by %s (identity %d, instance %d), not in a descriptor race", requestId,
                    Speaker(identity), identity, instance);
        return 0;
    }
    const char* why = identity == kSpeakerPA ? Silence() : 0;
    if (s.trace)
        HostLog("speech", "request %d by %s (identity %d, instance %d) at race tick %d, watching %d%s%s", requestId,
                Speaker(identity), identity, instance, PcRaceTick(), PcNetSpectateWatched(), why ? ": refused, " : "",
                why ? why : "");
    if (!why)
        return 0;
    if (s.race != PcRaceNumber()) {
        s.race = PcRaceNumber();
        s.logged = 0;
    }
    if (!s.trace && s.logged < kLogMax) {
        s.logged++;
        HostLog("announcer", "the PA's line %d left out at race tick %d (%s)", requestId, PcRaceTick(), why);
    }
    return 1;
}
