// pc/monstertricks.cpp: subtle monster tricks (rounds MT and AU2, fork issue #86; docs/port/OPTIONS.md,
// docs/port/AUDIO.md). Host build only; never compiled by the PS2 build.
//
// A monster trick a local player lands (cRiderMetrix::checkForMonsterTrick matched a combo of gMonsterComboTable)
// shows and says a lot on the PS2:
//  - the HUD's MONSTER TRICK picture (icons[24], 132 x 36, element 0x4C at (320, 190): the middle of the screen) for
//    the HUD effect 50's 1.5 s, while the trick name's overlay at the bottom (element 0x1D: the FE font, yellow)
//    shows the monster's name ("Da Housecat");
//  - the arcade announcer's uber milestone (cSSXAudio::LandedMonsterCombo -> SpeakArcadeUberMilestone(rider, 8): the
//    speech event 8499, the file Arcade_Uber.dat, 8.7 s): a 0.77 s sting, then the announcer's voice-over cuts in over
//    the sting's tail. The speech system plays it on its one stream (stream 0), behind any line already playing there
//    (a DJ's, a character's, another arcade line: it waits its turn). The boost bar's fill tones that follow are any
//    big trick's, not the monster's.
// The setting subtle_monster_tricks (Game Options' entry "6"; default 0, the PS2's; classic = 1 forces 0) makes both
// quieter (round AU2: the user's tweaks to round MT's first version):
//  - nothing in the middle: the picture is not drawn. The monster's name at the bottom takes the picture's orange
//    (kOrange: the colour of the picture's letters) in place of the overlay's yellow;
//  - the sting plays at once on a stream of its own, at half the arcade announcer's volume, and fades out: as it is
//    to 650 ms, then down to silence at 940 ms (a cubic fade: -14 dB at the voice-over's start, 770 ms), when the
//    stream is purged. The stream (cStreamSys stream 1, which retail never creates: stream 0 is the speech's, 2 the
//    music's) is made with the game's own STREAM_Create the first time a monster trick needs it, and the line is
//    queued with the game's cSSXAudio::PlayPositional as the speech system would (its speech bank's file,
//    non-positional), so the speech system and its queue are left out: a line already playing goes on, the sting
//    does not wait for it. Without the stream or the bank, round MT's way serves: the speech system plays it on
//    stream 0 and that stream's volume control follows the same level (half, then the fade) while it plays.
// Presentation only: the HUD's drawing and the sound, read nowhere else. The simulation's calls into the sound
// (LandedMonsterCombo) are unchanged, so an online race's sound seam (pc/net/sndseam.cpp) records them and runs each
// once, never again in a re-simulation: this file acts inside the sound's own calls (SpeakArcadeUberMilestone, the
// speech driver's start, cSSXAudio::Update) and in the HUD's render. The stream's memory ("StreamBuffer", "Stream")
// is the sound subsystem's: with rollback on it comes from the presentation pool (host/plat/rollset.c), outside the
// rollback set.
#define SKIP_ASM 1
#define HOST 1
#include <stdio.h>
#include <string.h>

#include "fe/ovstatehud.h"
#include "sound/speechinstance.h"
#include "sound/speechsys.h"
#include "sound/streaminstance.h"
#include "sound/streamsys.h"
#include "pc_hook.h"

#include "classic.h"
#include "../host/plat/hostlog.h"
#include "../host/plat/settings.h"

extern "C" unsigned long long HostMonotonicNs(void);                // host/plat/eekernel.c
extern "C" int SPCH_GetBankLanguage(const char* name);              // sound/speechsys.cpp
extern char* gStrTrickNameMonster[];              // ai/ridermetrix.cpp: the monster tricks' names (gGenTrickName's last piece)
extern char str_pct_spct_spct_s_dat[];  // "%s%s%s.dat": cSpeechInstance_PlayEvent's file name
extern char str_data_b[];               // "data/"

namespace {

enum {
    kSpeechEvent = 8499,        ///< the arcade announcer's uber milestones (SpeakArcadeUberMilestone)
    kMilestoneMonster = 8,      ///< its milestone for a monster trick (LandedMonsterCombo)
    kNameElem = 0x1D,           ///< the HUD's trick name element: the overlay at the bottom centre
    kMonsters = 32,             ///< a monster's number in a trick's descriptor: 5 bits
    kOwnStream = 1,             ///< the sting's own stream: one retail never creates (cSSXAudio has 3)
    kOwnBuffer = 0x20000,       ///< its buffer space: the speech stream's (cSpeechInstance's STREAM_Create)
    kUserInfo = 0xC,            ///< the speech request's identity (SpeakArcadeUberMilestone's AddRequest)
    kArcadeSpeech = 10          ///< the arcade announcer's volume class (keVolumeControl_ArcadeSpeech)
};

const float kFadeFromMs = 650.0f;   ///< the sting plays at its level up to here (its voice-over starts at 770 ms)
const float kFadeToMs = 940.0f;     ///< and is silent from here (round MT's cut: 690 ms)
const float kGain = 0.5f;           ///< the sting's level: half the arcade announcer's
const unsigned long long kWaitNs = 30000000000ull;   ///< a line that has not played by then is let go
const char kBank[] = "Arcade_Uber"; ///< event 8499's speech bank (one line, at offset 0 of its file)
/**
 * The MONSTER TRICK picture's orange, as the trick name's colour. The picture (icons[24]: the HUD bank's 256 x 256
 * atlas "UITPage", UV (0.443, 0.838) .. (0.986, 0.994)) has flat letters of one colour, (218, 109, 16), in a dark
 * brown outline (80, 48, 8), and the PS2 draws it as it is (cOVStateHUD1P::renderBitmap at element 0x4C's white:
 * the texel times 1.0). The trick name's overlay shows its definition's colour at 204 of 255 (its yellow (1, 1, 0) is
 * (204, 204, 0) on screen; the FE font's glyphs are full white, (128, 128, 128) at alpha 0x80), so the definition's
 * colour is the orange over 204: the name then shows the picture's (218, 109, 16). The atlas's texels are read from
 * the texture as uploaded (SSX3_TEX_DUMP): the game's memory no longer holds them once the frame is drawn.
 */
const float kOrange[3] = {218.0f / 204.0f, 109.0f / 204.0f, 16.0f / 204.0f};

/** The speech driver's event that cSpeechSys::PlayEvent starts (sBmArgs_04D8 in sound/speechsys.cpp). */
struct sSpeechEvent {
    int bankId;
    int fileOffset;
    int unk08;
    unsigned short requestKey;
};

/** The monster trick's sting: its stream and request, and the volume control we stand in for. */
struct sSting {
    int armed;                  ///< a request is noted
    int stream;                 ///< its cStreamSys stream: kOwnStream, or the speech's (round MT's way)
    int handle;                 ///< its request handle (cStreamInstance::GetCurrActiveSampleHandle while it plays)
    int seen;                   ///< it has been the stream's current request
    int own;                    ///< on our stream
    int fading;                 ///< its fade has started (logged)
    float* saved;               ///< the speech stream's own control, given back after (0: none)
    float* level;               ///< the game's level for an arcade line (UpdateSpeechVolume, class 10; 0: 1.0)
    unsigned long long since;   ///< when it was noted (HostMonotonicNs)
};

sSting sNow;
float sLevel;                   ///< the level the sting's stream plays at (the arcade level, kGain, the fade)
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
                    on ? "monster tricks: no picture, the name in its orange; the sting at once, at half its level, "
                         "faded out from 650 to 940 ms"
                       : "monster tricks as on the PS2");
        sOn = on;
    }
    return sOn != 0;
}

/** The stream system's stream @p stream (cStreamSys::mStreamInstance), or 0. */
cStreamInstance* Stream(int stream)
{
    cSpeechSys* speech = cSpeechSys_instance;
    if (!speech || stream < 0)
        return 0;
    cStreamSys* streams = speech;
    return streams->mStreamInstance && stream < streams->mNumStreams ? streams->mStreamInstance[stream] : 0;
}

/** The sting's level @p ms into it, of the arcade level: kGain to kFadeFromMs, a cubic fade to 0 at kFadeToMs. */
float Envelope(float ms)
{
    if (ms <= kFadeFromMs)
        return kGain;
    if (ms >= kFadeToMs)
        return 0.0f;
    const float x = 1.0f - (ms - kFadeFromMs) / (kFadeToMs - kFadeFromMs);
    return kGain * x * x * x;
}

/** Gives the speech stream its own volume control back (when it is still ours) and forgets the sting. */
void Release(cStreamInstance* si)
{
    if (si && !sNow.own && si->mVolControl == &sLevel)
        si->mVolControl = sNow.saved;
    memset(&sNow, 0, sizeof sNow);
}

/** The sting's stream, made the first time (the game's STREAM_Create, sLevel its volume control), or 0. */
cStreamInstance* OwnStream()
{
    cSpeechSys* speech = cSpeechSys_instance;
    if (!speech)
        return 0;
    cStreamSys* streams = speech;
    if (!streams->mStreamInstance || streams->mNumStreams <= kOwnStream)
        return 0;
    cStreamInstance* si = streams->mStreamInstance[kOwnStream];
    if (!si) {
        sLevel = 0.0f;
        streams->STREAM_Create(kOwnStream, &sLevel, 0, kOwnBuffer);
        si = streams->mStreamInstance[kOwnStream];
        HostLog("pc", "subtle monster tricks: stream %d made for the sting (%s)", kOwnStream,
                si && si->mHandle >= 0 ? "ok" : "failed: the speech system plays it");
    }
    return si && si->mHandle >= 0 ? si : 0;
}

/**
 * The file of speech bank kBank as cSpeechInstance::PlayEvent names it ("data/", the big file of the bank's language,
 * the bank's path, ".dat"), into @p out; false when speech instance 0 has no such bank.
 */
bool BankFile(char* out, int size)
{
    cSpeechSys* speech = cSpeechSys_instance;
    cSpeechInstance* inst = speech && speech->mSpeechInstance ? speech->mSpeechInstance[0] : 0;
    for (int i = 0; inst && i < inst->mNumBanks && i < 500; i++) {
        const cSpeechBank* bank = inst->mBanks[i];
        if (!bank || !bank->mShortName || strcmp(bank->mShortName, kBank))
            continue;
        const int lang = SPCH_GetBankLanguage(bank->mName);
        snprintf(out, (size_t)size, str_pct_spct_spct_s_dat, str_data_b, speech->mBigFileName[lang], bank->mName);
        return true;
    }
    return false;
}

/** Plays the sting on its own stream now (one still fading there is cut short); false when it cannot. */
bool PlayOwn()
{
    char file[0x100];
    cStreamInstance* si = OwnStream();
    if (!si || !BankFile(file, sizeof file))
        return false;
    cSpeechSys* speech = cSpeechSys_instance;
    cStreamSys* streams = speech;
    if (si->Requests())
        streams->STREAM_Purge(kOwnStream);
    Release(Stream(sNow.stream));
    float* level = speech->UpdateSpeechVolume(0, kArcadeSpeech, kUserInfo);
    sLevel = (level ? *level : 1.0f) * kGain;
    si->mVolControl = &sLevel;
    const int handle = speech->PlayPositional(kOwnStream, file, 0, 0, 0, kUserInfo, 0.0f, 0, 0);
    if (handle < 0)
        return false;
    sNow.armed = 1;
    sNow.own = 1;
    sNow.stream = kOwnStream;
    sNow.handle = handle;
    sNow.level = level;
    sNow.since = HostMonotonicNs();
    HostLog("pc", "subtle monster tricks: the sting on stream %d at once (%s, request 0x%x)", kOwnStream, file,
            (unsigned)handle);
    return true;
}

/** True when @p text is a monster trick's name (one of gStrTrickNameMonster's, trailing spaces aside). */
bool MonsterName(const char* text)
{
    if (!text || !text[0])
        return false;
    size_t n = strlen(text);
    while (n && text[n - 1] == ' ')
        n--;
    for (int k = 1; k < kMonsters && gStrTrickNameMonster[k]; k++) {
        const char* name = gStrTrickNameMonster[k];
        size_t m = strlen(name);
        while (m && name[m - 1] == ' ')
            m--;
        if (m == n && !strncmp(text, name, n))
            return true;
    }
    return false;
}

} // namespace

/**
 * Hook monster_speech: an uber milestone's speech is due (cSSXAudio::SpeakArcadeUberMilestone, its checks passed). A
 * monster trick's (@p ev 8) with the setting on plays at once on the sting's own stream.
 * @return 1: played here (the speech system's request is not made); 0: the speech system's, as on the PS2
 */
extern "C" int PcHook_monster_speech(struct cSSXAudio* audio, int ev)
{
    if (!audio || ev != kMilestoneMonster || !On())
        return 0;
    return PlayOwn() ? 1 : 0;
}

/** Hook arcade_milestone: an uber milestone's speech request is queued; @p ev 8 is a monster trick's. */
extern "C" void PcHook_arcade_milestone(int ev)
{
    sPending = ev == kMilestoneMonster;
}

/**
 * Hook speech_play: a speech has started on speech instance @p instance (@p event the speech driver's, @p handle its
 * stream request). A monster trick's sting that the speech system plays (its own stream missing) is noted, to play at
 * the sting's level while it lasts (PcHook_snd_update).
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
 * Each audio update (hook snd_update, pc/hooks.cpp), before the streams' volumes are applied. While the sting plays,
 * its stream plays at sLevel: the arcade level, halved, faded out from kFadeFromMs to kFadeToMs (Envelope). Its own
 * stream is purged once the fade is over; the speech's gets its volume control back when the request is over (ended,
 * purged, or the next one playing).
 */
extern "C" void PcMonsterTricksSndUpdate(struct cSSXAudio* audio)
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
    const float ms = si->GetTime();
    if (!sNow.seen && sNow.own)
        HostLog("pc", "subtle monster tricks: the sting is current, %.1f ms after its request",
                (double)(HostMonotonicNs() - sNow.since) / 1e6);
    sNow.seen = 1;
    if (!sNow.own && si->mVolControl != &sLevel) {   // (the speech system's: the game may set it again)
        sNow.saved = si->mVolControl;
        sNow.level = si->mVolControl;
        si->mVolControl = &sLevel;
    }
    if (ms >= kFadeFromMs && !sNow.fading) {
        sNow.fading = 1;
        HostLog("pc", "subtle monster tricks: the sting fades out from %.0f ms (request 0x%x, stream %d)", ms,
                (unsigned)sNow.handle, sNow.stream);
    }
    sLevel = (sNow.level ? *sNow.level : 1.0f) * Envelope(ms);
    if (sNow.own && ms >= kFadeToMs) {
        cStreamSys* streams = cSpeechSys_instance;
        streams->STREAM_Purge(kOwnStream);
        HostLog("pc", "subtle monster tricks: the sting is over at %.0f ms: stream %d purged", ms, kOwnStream);
        Release(si);
    }
}

/**
 * Hook monster_trick_hud: the HUD effect 50's MONSTER TRICK picture is due (its progress @p p). With the setting on,
 * nothing is drawn in the middle: the monster's name at the bottom says it (PcHook_trick_name_hud).
 * @return 1: drawn here (nothing; the picture is not); 0: the PS2's picture
 */
extern "C" int PcHook_monster_trick_hud(struct cOVStateHUD1P* hud, struct tHUDDef* defs, int riderIndex, float p,
                                        struct cRiderMetrix* metrix)
{
    (void)defs, (void)riderIndex, (void)p, (void)metrix;
    return hud && On() ? 1 : 0;
}

/**
 * Hook trick_name_hud: the HUD effect 0 draws a trick's name @p text in the overlay at the bottom (element kNameElem
 * of @p defs, the FE font, for split screen's second player mirrored by @p riderIndex). With the setting on, a
 * monster trick's name is drawn in the MONSTER TRICK picture's orange (kOrange), the overlay's yellow otherwise.
 * @return 1: drawn here; 0: the PS2's drawing
 */
extern "C" int PcHook_trick_name_hud(struct cOVStateHUD1P* hud, struct tHUDDef* defs, int riderIndex, const char* text)
{
    if (!hud || !defs || !hud->mpFEFont || !On() || !MonsterName(text))
        return 0;
    tHUDDef def[1];
    def[0] = defs[kNameElem];
    def[0].r = kOrange[0];
    def[0].g = kOrange[1];
    def[0].b = kOrange[2];
    hud->renderMultiText(hud->mpFEFont, def, 0, text, riderIndex, 0);
    return 1;
}
