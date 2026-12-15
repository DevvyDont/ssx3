// pc/monstertricks.cpp: subtle monster tricks (round MT, fork issue #86; docs/port/OPTIONS.md, docs/port/AUDIO.md).
// Host build only; never compiled by the PS2 build.
//
// A monster trick a local player lands (cRiderMetrix::checkForMonsterTrick matched a combo of gMonsterComboTable)
// shows and says a lot on the PS2:
//  - the HUD's MONSTER TRICK picture (icons[24], 132 x 36, element 0x4C at (320, 190): the middle of the screen) for
//    the HUD effect 50's 1.5 s, while the trick name's overlay at the bottom (element 0x1D: the FE font, yellow)
//    shows the monster's name ("Da Housecat");
//  - the arcade announcer's uber milestone (cSSXAudio::LandedMonsterCombo -> SpeakArcadeUberMilestone(rider, 8): the
//    speech event 8499, the file Arcade_Uber.dat, 8.7 s): a 0.77 s sting, then the announcer's voice-over cuts in over
//    the sting's tail. The boost bar's fill tones that follow are any big trick's, not the monster's.
// The setting subtle_monster_tricks (Game Options' entry "6"; default 0, the PS2's; classic = 1 forces 0) makes both
// quieter:
//  - the picture is not drawn; MONSTER TRICK is written in the trick name's overlay instead (its font, colour and
//    layer), on the line above the trick's name, for the effect's time, fading out over its last fifth;
//  - the speech is faded out over 40 ms from 650 ms into it, before the voice-over (770 ms), and stays silent to its
//    end. Only its stream's volume changes (the stream's volume control points at a level of ours until its request
//    has ended): the stream, its queue and the speech system run on as on the PS2, so a line queued behind it starts
//    when it would have.
// Presentation only: the HUD's drawing and a stream's volume, both read nowhere else. The simulation's calls into the
// sound (LandedMonsterCombo) are unchanged, so an online race's sound seam (pc/net/sndseam.cpp) records and replays
// them as before; this file acts inside the sound's own calls (the speech driver's start, cSSXAudio::Update) and in
// the HUD's render.
#define SKIP_ASM 1
#define HOST 1
#include <math.h>
#include <string.h>

#include "ai/hudfx.h"
#include "ai/ridermetrix.h"
#include "fe/ovstatehud.h"
#include "render/font.h"
#include "sound/speechinstance.h"
#include "sound/speechsys.h"
#include "sound/streaminstance.h"
#include "sound/streamsys.h"
#include "pc_hook.h"

#include "classic.h"
#include "../host/plat/hostlog.h"
#include "../host/plat/settings.h"

extern "C" unsigned long long HostMonotonicNs(void);     // host/plat/eekernel.c

namespace {

enum {
    kSpeechEvent = 8499,        ///< the arcade announcer's uber milestones (SpeakArcadeUberMilestone)
    kMilestoneMonster = 8,      ///< its milestone for a monster trick (LandedMonsterCombo)
    kNameElem = 0x1D,           ///< the HUD's trick name element: the overlay at the bottom centre
    kNameFx = 0                 ///< the HUD effect that shows the trick's name (cRiderMetrix::addTrick)
};

const float kFadeFromMs = 650.0f;   ///< the speech's fade starts this far into it (its voice-over: 770 ms)
const float kFadeMs = 40.0f;        ///< and lasts this long: silent from the first frame past 690 ms
const float kShownFor = 0.8f;       ///< the words' fade starts at this part of the effect's time
const unsigned long long kWaitNs = 30000000000ull;   ///< a noted speech that has not played by then is let go
const char kWords[] = "MONSTER TRICK";

/** The speech driver's event that cSpeechSys::PlayEvent starts (sBmArgs_04D8 in sound/bankmonitor.cpp). */
struct sSpeechEvent {
    int bankId;
    int fileOffset;
    int unk08;
    unsigned short requestKey;
};

/** The monster trick's speech being cut: its stream and request, and the volume control we stand in for. */
struct sCut {
    int armed;                  ///< a request is noted
    int stream;                 ///< its cStreamSys stream
    int handle;                 ///< its request handle (cStreamInstance::GetCurrActiveSampleHandle while it plays)
    int seen;                   ///< it has been the stream's current request
    int muted;                  ///< the stream's volume control is sLevel
    float* saved;               ///< the control the game gave the stream (0: none, the base volume alone)
    unsigned long long since;   ///< when it was noted (HostMonotonicNs)
};

sCut sNow;
float sLevel;                   ///< the level the stream plays at while cut (the game's control times the fade)
int sPending;                   ///< the uber milestone queued last is a monster trick's

/** The setting subtle_monster_tricks (0 with classic = 1), read again when the settings change. */
bool On()
{
    static int sOn = -1;
    static unsigned int sGen;
    if (sOn < 0 || sGen != PlatSettingsGeneration()) {
        sGen = PlatSettingsGeneration();
        int on = PcSettingOr("subtle_monster_tricks", "0")[0] == '1';
        if (on != sOn)
            HostLog("pc", "subtle_monster_tricks %d: %s", on,
                    on ? "monster tricks: the words in the trick name's overlay, the speech cut before its voice-over"
                       : "monster tricks as on the PS2");
        sOn = on;
    }
    return sOn != 0;
}

/** Speech stream @p stream's instance (cStreamSys::mStreamInstance), or 0. */
cStreamInstance* Stream(int stream)
{
    cSpeechSys* speech = cSpeechSys_instance;
    if (!speech || stream < 0)
        return 0;
    cStreamSys* streams = speech;
    return streams->mStreamInstance ? streams->mStreamInstance[stream] : 0;
}

/** Gives the stream its own volume control back (when it is still ours) and forgets the request. */
void Release(cStreamInstance* si)
{
    if (si && sNow.muted && si->mVolControl == &sLevel)
        si->mVolControl = sNow.saved;
    memset(&sNow, 0, sizeof sNow);
}

/**
 * The lines the trick name's overlay draws now (cOVStateHUD1P::renderMultiText's wrap of the effect kNameFx's text
 * at element @p name's width and scale), 0 when it shows none.
 */
int NameLines(cFont* font, tHUDDef* name, cRiderMetrix* metrix)
{
    const char* text = 0;
    for (int i = 0; metrix && metrix->HUDfx && i < metrix->NumHUDfx; i++)
        if (metrix->HUDfx[i].ID == kNameFx && metrix->HUDfx[i].DisplayStr[0])
            text = metrix->HUDfx[i].DisplayStr;
    if (!text)
        return 0;
    float wrap[2], scale[2];
    name->getSize(wrap, 0);
    name->getScale(scale);
    const t2Vector was = font->Scale;
    font->Scale.x = font->BaseScale.x * scale[0];
    font->Scale.y = font->BaseScale.y * scale[1];
    char line[50];
    int n = 0;
    for (const char* rest = text; rest && n < 5; n++)
        rest = font->textSmartLimit(rest, line, 50, font->Scale.x, wrap[0]);
    font->Scale = was;
    return n;
}

} // namespace

/** Hook arcade_milestone: an uber milestone's speech is queued; @p ev 8 is a monster trick's. */
extern "C" void PcHook_arcade_milestone(int ev)
{
    sPending = ev == kMilestoneMonster;
}

/**
 * Hook speech_play: a speech has started on speech instance @p instance (@p event the speech driver's, @p handle its
 * stream request). The milestone speech of a monster trick is noted, to be cut when it plays (PcHook_snd_update).
 */
extern "C" void PcHook_speech_play(int instance, int event, int handle)
{
    const sSpeechEvent* e = (const sSpeechEvent*)(size_t)(unsigned int)event;
    if (!e || e->requestKey != kSpeechEvent)
        return;
    const int monster = sPending;
    sPending = 0;
    if (!monster || !On() || !cSpeechSys_instance)
        return;
    Release(Stream(sNow.stream));
    sNow.armed = 1;
    sNow.stream = cSpeechSys_instance->GetStreamId(instance);
    sNow.handle = handle;
    sNow.since = HostMonotonicNs();
}

/**
 * Hook snd_update: each frame, before the streams' volumes are applied (cController_Update). While the noted speech
 * plays, from kFadeFromMs on its stream plays at sLevel: the game's control's level, faded out over kFadeMs, then 0.
 * Once its request is over (ended, purged, or the next one playing) the stream's control is given back.
 */
extern "C" void PcHook_snd_update(struct cSSXAudio* audio)
{
    (void)audio;
    if (!sNow.armed)
        return;
    cStreamInstance* si = Stream(sNow.stream);
    if (!si) {
        Release(0);
        return;
    }
    const int current = si->GetCurrActiveSampleHandle();
    if (current != sNow.handle) {
        if (sNow.seen || HostMonotonicNs() - sNow.since > kWaitNs)
            Release(si);
        return;
    }
    sNow.seen = 1;
    const float ms = si->GetTime();
    if (ms < kFadeFromMs)
        return;
    if (si->mVolControl != &sLevel) {       // ours from now on (the game may set it again: ApplyVolumeCallback)
        sNow.saved = si->mVolControl;
        si->mVolControl = &sLevel;
        if (!sNow.muted)
            HostLog("pc", "subtle monster tricks: the speech fades out at %.0f ms (request 0x%x)", ms,
                    (unsigned)sNow.handle);
        sNow.muted = 1;
    }
    float g = 1.0f - (ms - kFadeFromMs) / kFadeMs;
    if (g < 0.0f)
        g = 0.0f;
    sLevel = (sNow.saved ? *sNow.saved : 1.0f) * g;
}

/**
 * Hook monster_trick_hud: the HUD effect 50's MONSTER TRICK picture is due (its progress @p p, 0 to 1). With the
 * setting on, kWords is drawn in the trick name's overlay instead: element kNameElem's font (the FE font), colour,
 * scale, layer and pivots, its bottom on the top of the trick name's lines (the name's own line when none shows),
 * mirrored for split screen's second player as the name is (@p riderIndex, renderMultiText's flags).
 * @return 1: drawn here (the picture is not); 0: the PS2's picture
 */
extern "C" int PcHook_monster_trick_hud(struct cOVStateHUD1P* hud, struct tHUDDef* defs, int riderIndex, float p,
                                        struct cRiderMetrix* metrix)
{
    if (!On() || !hud || !defs || !hud->mpFEFont)
        return 0;
    cFont* font = hud->mpFEFont;
    tHUDDef def[1];
    def[0] = defs[kNameElem];
    float scale[2];
    def[0].getScale(scale);
    const float lineH = (float)font->MaxCharHeight * font->BaseScale.y * scale[1];
    def[0].py = (short)lroundf((float)def[0].py - (float)NameLines(font, &defs[kNameElem], metrix) * lineH);
    if (p > kShownFor)
        def[0].a *= p < 1.0f ? (1.0f - p) / (1.0f - kShownFor) : 0.0f;
    hud->renderMultiText(font, def, 0, kWords, riderIndex, 0);
    return 1;
}
