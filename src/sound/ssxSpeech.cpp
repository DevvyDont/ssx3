#include "common.h"
#include "fakematch.h"
#include "libc.h"
#include "pc_hook.h"
#include "vu0.h"
#include "ai/ai.h"
#include "ai/airpredictor.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "ai/ridermetrix.h"
#include "be/be.h"
#include "be/bedbprofile.h"
#include "be/beintaggression.h"
#include "be/beintnewrace.h"
#include "be/beintoption.h"
#include "be/beintplayer.h"
#include "be/beintreward.h"
#include "bx/bx.h"
#include "bx/ps2main.h"
#include "ealib/snd.h"
#include "ealib/spch.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/ssxapp.h"
#include "scripter/ssxscriptengine.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "sound/ssxaudiohelpers.h"

// cSSXAudio's speech: the riders' grunts and remarks, the DJ, the PA at the gate and the arcade announcer.
//
// A line has a number in the speech data (data/speech), and each line there has many recordings. AddRequest queues
// it; the library then gets the line's key and filters, sets of bits that say which recordings fit: the language, the
// speaker's or the subject's character, the peak, the place. Some lines' content is not known: those functions go by
// the number. Several functions were first matched in peak3project's fork (GitHub).

#ifdef SKIP_ASM
// The lines, named after what asks for them.
enum eSpeechLine {
    kLine_Bump = 8311,
    kLine_PunchedByFriend = 8312, kLine_PunchedByRival = 8318, kLine_Punched = 8335,
    kLine_PunchedFriend = 8334, kLine_PunchedRider = 8330,
    kLine_Overtaken = 8319, kLine_OvertakenByKnown = 8317, kLine_Overtake = 8321, kLine_OvertakeKnown = 8320,
    kLine_CheerPeak1 = 8322, kLine_CheerPeak2 = 8346, kLine_CheerPeak3 = 8348,
    kLine_UberCheerPeak1 = 8336, kLine_UberCheerPeak2 = 8347, kLine_UberCheerPeak3 = 8349,
    kLine_BigAirPeak1 = 8324, kLine_BigAirPeak2 = 8323, kLine_BigAirPeak3 = 8337,
    kLine_WipeoutPeak1 = 8328, kLine_WipeoutPeak2 = 8352, kLine_WipeoutPeak3 = 8353,
    kLine_ArcadeBoost = 8359, kLine_ArcadeResult = 8360, kLine_ArcadeCheckpoint = 8361, kLine_ArcadeUber = 8499,
    kLine_ArcadeMultiplier = 8517,
    kLine_OffBalance = 8376, kLine_Place = 8377, kLine_CharacterSelect = 8380, kLine_Customize = 8381,
    kLine_PAEventStart = 8384, kLine_PAPlace = 8388, kLine_PARiderPlace = 8389, kLine_PAResult = 8391,
    kLine_DJLocation = 8396, kLine_DJSong = 8399, kLine_DJChoice = 8421, kLine_DJWinner = 8450, kLine_DJRival = 8459,
    kLine_DJFrags = 8494, kLine_DJUberTricks = 8495
};

#define SPEECH_KEY(line) SPCH_makeKey(1, 0, line)

// Not a player on this machine.
static inline bool IsRemote(cRider* rider)
{
    return rider->isComputer() || !rider->isLocal();
}

static inline int IsPlayingNISList(int list)
{
    return ScriptEngine->mPlayingNISList == list;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", OpenSpeechLanguage__9cSSXAudioi);
#ifdef SKIP_ASM
static inline void OpenSpeechFile(const char* name, int* handle)
{
    if (BXFILE_exists(name)) {
        FILESYS_addbigsync(name, 0, 100, handle);
    }
}

// The speech of the language from the options. `restart` when the speech system already runs.
void cSSXAudio::OpenSpeechLanguage(int restart)
{
    int language = GetSpeechLanguage();
    if (language == mSpeechLanguage) {
        return;
    }
    if (restart) {
        cSpeechSys::Shutdown();
    }
    int* file = &mLanguageBigFile;
    if (*file) {
        FILESYS_delbigsync(*file, 100);
    }
    if (language == kSPEECHLANG_French) {
        OpenSpeechFile("data/audio/french.big", file);
    } else if (language == kSPEECHLANG_German) {
        OpenSpeechFile("data/audio/german.big", file);
    } else if (language == kSPEECHLANG_Spanish) {
        OpenSpeechFile("data/audio/spanish.big", file);
    } else {
        OpenSpeechFile("data/audio/english.big", file);
    }
    mSpeechLanguage = language;
    if (restart) {
        SPCH_Init(this);
        CreateInstance(0, 0, "CHAR", GetCurrAppliedVolumePtr(keVolumeControl_Character, 0), 1, -1);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", GetSpeechVolumeIdentifier__9cSSXAudioiPc);
#ifdef SKIP_ASM
// The volume control for a recording, by the beginning of its file name.
int cSSXAudio::GetSpeechVolumeIdentifier(int instanceIndex, char* name)
{
    if (instanceIndex == 0) {
        if (name[0] == 'D' && name[1] == 'J' && name[2] == '_') {
            if (cAudioInterface::isInGame()) {
                mSpeechVolumeID = keVolumeControl_DJ;
            } else {
                mSpeechVolumeID = kFrontEndDJVolumeClass;
            }
        } else if (name[0] == 'P' && name[1] == 'A' && name[2] == '_') {
            mSpeechVolumeID = keVolumeControl_PA;
        } else if (name[0] == 'A' && name[1] == 'r' && name[2] == 'c' && name[3] == 'a' && name[4] == 'd'
                   && name[5] == 'e') {
            mSpeechVolumeID = keVolumeControl_ArcadeSpeech;
        } else {
            mSpeechVolumeID = keVolumeControl_Character;
        }
        return mSpeechVolumeID;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", UpdateSpeechVolume__9cSSXAudioiii);
#ifdef SKIP_ASM
// The volume a line that starts will follow. The DJ also turns the music down.
float* cSSXAudio::UpdateSpeechVolume(int instanceIndex, int volumeID, int charIndex)
{
    if (instanceIndex == 0) {
        if (volumeID == keVolumeControl_DJ) {
            DuckToStream(0, 0.9999025f, 0.6499994f);
        }
        if (volumeID == kFrontEndDJVolumeClass) {
            return &mFrontEndDJVolume;
        }
        return GetCurrAppliedVolumePtr(volumeID, charIndex);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", GetLastSpeechVolumeID__9cSSXAudioi);
#ifdef SKIP_ASM
int cSSXAudio::GetLastSpeechVolumeID(int instanceIndex)
{
    if (instanceIndex == 0) {
        return mSpeechVolumeID;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsCharacterSpeechOn__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::IsCharacterSpeechOn()
{
    if (GetCurrSetVolume(keVolumeControl_Character) == 0.0f) {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsDJSpeechOn__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::IsDJSpeechOn()
{
    if (ReplayMode()) {
        return false;
    }
    if (GetCurrSetVolume(keVolumeControl_DJ) == 0.0f) {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsPASpeechOn__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::IsPASpeechOn()
{
    if (GetCurrSetVolume(keVolumeControl_PA) == 0.0f) {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsArcadeSpeechOn__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::IsArcadeSpeechOn()
{
    if (GetCurrSetVolume(keVolumeControl_ArcadeSpeech) == 0.0f) {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", GetSpeechLanguage__9cSSXAudio);
#ifdef SKIP_ASM
int cSSXAudio::GetSpeechLanguage()
{
    cBE::getBE()->getInterface(kInt_Option);
    tBEOptionDB options = cBEOptionInterface::mOption;
    unsigned int language = *(unsigned int*)&options >> 22;    // iLanguage, read from the word as retail does
    language &= 7;
    switch (language) {
    case kOPTLANG_English:
        return kSPEECHLANG_English;
    case kOPTLANG_French:
        return kSPEECHLANG_French;
    case kOPTLANG_German:
        return kSPEECHLANG_German;
    case kOPTLANG_Spanish:
        return kSPEECHLANG_Spanish;
    }
    return kSPEECHLANG_English;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", GetCharacterSpeechBit__9cSSXAudioUii);
#ifdef SKIP_ASM
// The filter for a line's speaker. A cheat character has none and says nothing.
int cSSXAudio::GetCharacterSpeechBit(unsigned int identity, int cheatIdentity)
{
    if (cheatIdentity == 0) {
        switch (identity) {
        case kCHAR_ELISE: return 0x1;
        case kCHAR_MAC: return 0x2;
        case kCHAR_MOBY: return 0x4;
        case kCHAR_PSYMON: return 0x8;
        case kCHAR_KAORI: return 0x10;
        case kCHAR_ZOE: return 0x20;
        case kCHAR_VIGGO: return 0x80;
        case kCHAR_NATE: return 0x40;
        case kCHAR_GRIFF: return 0x100;
        case kCHAR_ALLEGRA: return 0x200;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", GetRiderSpeechBit__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
int cSSXAudio::GetRiderSpeechBit(cRider* rider)
{
    int identity = rider->getIdentity();
    return GetCharacterSpeechBit(identity, rider->getCheatIdentity());
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", GetGruntCharacter__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// Whose grunts a rider has: most cheat characters borrow Nate's, three of them Elise's.
int cSSXAudio::GetGruntCharacter(cRider* rider)
{
    switch (rider->getCheatIdentity()) {
    case 0:
        return rider->getIdentity();
    case 14:
    case 16:
    case 21:
        return kCHAR_ELISE;
    default:
        return kCHAR_NATE;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", LoadGruntBanks__9cSSXAudioi);
#ifdef SKIP_ASM
// The player's character has a bank of grunts; all others share one.
void cSSXAudio::LoadGruntBanks(int)
{
    char path[64];
    switch (GetGruntCharacter(cAudioInterface::getAI()->getRider(0))) {
    case kCHAR_ELISE:
        sprintf(path, "%s%s", "data/audio/", "GRNT_eli.bnk");
        break;
    case kCHAR_MAC:
        sprintf(path, "%s%s", "data/audio/", "GRNT_mac.bnk");
        break;
    case kCHAR_MOBY:
        sprintf(path, "%s%s", "data/audio/", "GRNT_mob.bnk");
        break;
    case kCHAR_PSYMON:
        sprintf(path, "%s%s", "data/audio/", "GRNT_psy.bnk");
        break;
    case kCHAR_KAORI:
        sprintf(path, "%s%s", "data/audio/", "GRNT_kao.bnk");
        break;
    case kCHAR_ZOE:
        sprintf(path, "%s%s", "data/audio/", "GRNT_zoe.bnk");
        break;
    case kCHAR_VIGGO:
        sprintf(path, "%s%s", "data/audio/", "GRNT_vig.bnk");
        break;
    case kCHAR_NATE:
        sprintf(path, "%s%s", "data/audio/", "GRNT_nat.bnk");
        break;
    case kCHAR_GRIFF:
        sprintf(path, "%s%s", "data/audio/", "GRNT_grf.bnk");
        break;
    case kCHAR_ALLEGRA:
        sprintf(path, "%s%s", "data/audio/", "GRNT_ari.bnk");
        break;
    default:
        sprintf(path, "%s%s", "data/audio/", "GRNT_none.bnk");
        break;
    }
    BANK_SyncLoad(kBANK_PlayerGrunts, path, 0);
    sprintf(path, "%s%s", "data/audio/", "GRNT_AI.bnk");
    BANK_SyncLoad(kBANK_AIGrunts, path, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", UnloadGruntBanks__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::UnloadGruntBanks()
{
    BANK_UnLoad(kBANK_PlayerGrunts);
    BANK_UnLoad(kBANK_AIGrunts);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", GetGruntBank__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
int cSSXAudio::GetGruntBank(cRider* rider)
{
    if (rider->getAIIndex() == 0) {
        return kBANK_PlayerGrunts;
    }
    return kBANK_AIGrunts;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", PlayGrunt__9cSSXAudioP6cRider16eCharGruntLengthb);
#ifdef SKIP_ASM
// One grunt at a time. It cuts off what the character is saying; an AI rider waits instead, unless allowAI.
// The player's bank has three long and three short ones, the shared bank a short and a long one for each character.
void cSSXAudio::PlayGrunt(cRider* rider, eCharGruntLength length, bool allowAI)
{
    if (!IsCharacterSpeechOn()) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    if (!rider->isLocalHuman() && !allowAI) {
        if (IsCharacterSpeaking(rider->getIdentity())) {
            return;
        }
    }
    if (rider->isPastFinishLine()) {
        return;
    }
    if (PlayHistoryExists(kPlayEvent_Grunt, 0)) {
        return;
    }
    StopCharacterSpeech(rider->getIdentity());
    int bank = GetGruntBank(rider);
    int patch;
    if (bank == kBANK_PlayerGrunts) {
        if (length == keCharGruntLength_Long) {
            patch = ((unsigned int)SndRand() & 0x7FFF) * 3 / 0x7FFF;
        } else if (length == keCharGruntLength_Short) {
            patch = ((unsigned int)SndRand() & 0x7FFF) * 3 / 0x7FFF + 3;
        } else {
            patch = mGruntPatchCycle;
            mGruntPatchCycle++;
            if (mGruntPatchCycle >= 6) {
                mGruntPatchCycle = 0;
            }
        }
    } else if (length == keCharGruntLength_Long) {
        patch = GetGruntCharacter(rider) * 2 + 1;
    } else {
        patch = GetGruntCharacter(rider) * 2;
    }
    int splitScreen = 0;
    if (rider->isLocalHuman()) {
        CheckSplitScreen(this, splitScreen);
    }
    int volume = GetGruntVol(rider);
    SFX_Begin(bank, patch);
    OPTS_Vol(volume);
    OPTS_Viewport(GetClosestCamera(rider));
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_Character, rider->getIdentity()));
    if (rider->isLocalHuman()) {
        OPTS_Radius(29.997713f, -1.0f);
    } else {
        OPTS_Radius(BOARD_RADIUS, -1.0f);
    }
    OPTS_Position(rider->getPosition());
    if (splitScreen) {
        OPTS_TwoPlayerPan(true);
        OPTS_TwoPlayerSide(rider->getViewIndex());
    }
    int handle = SFX_End();
    PlayHistoryAdd(kPlayEvent_Grunt, handle, MONITOR_Counter() + 50, 0, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakBigAir__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// Said at the take-off, when the jump will last four seconds or more.
void cSSXAudio::SpeakBigAir(cRider* rider)
{
    if (!IsCharacterSpeechOn()) {
        return;
    }
    if (IsInBackCountry()) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    if (rider->isPastFinishLine()) {
        return;
    }
    if (rider->mAirPredictor->TotalAirTime < 4.000256f) {
        return;
    }
    if (IsRemote(rider) && GetFocusRider(kFocusLeadingHuman) != rider) {
        return;
    }
    if (rider->isPastFinishLine()) {
        return;
    }
    if (!CanTakeSpeech(0)) {
        return;
    }
    int speakerBit = GetRiderSpeechBit(rider);
    if (CameraInRange(*rider->getPosition(), speechCameraRange) < 0) {
        return;
    }
    int peak = GetLocationPeakBit(CurrentLocation());
    if (peak == kPEAKBIT_Peak1) {
        if (AddRequest(0, kLine_BigAirPeak1, rider, rider->getIdentity())) {
            SPCH_postRequestHook(SPEECH_KEY(kLine_BigAirPeak1), 2, speakerBit, 3);
        }
    } else if (peak == kPEAKBIT_Peak2) {
        if (AddRequest(0, kLine_BigAirPeak2, rider, rider->getIdentity())) {
            SPCH_postRequestHook(SPEECH_KEY(kLine_BigAirPeak2), 2, speakerBit, 3);
        }
    } else {
        if (AddRequest(0, kLine_BigAirPeak3, rider, rider->getIdentity())) {
            SPCH_postRequestHook(SPEECH_KEY(kLine_BigAirPeak3), 2, speakerBit, 3);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakCheer__9cSSXAudioP6cRideri);
#ifdef SKIP_ASM
// A rider is pleased, about a trick or a place.
void cSSXAudio::SpeakCheer(cRider* rider, int isUber)
{
    if (!IsCharacterSpeechOn()) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    if (rider->isPastFinishLine()) {
        return;
    }
    if (IsRemote(rider) && GetFocusRider(kFocusLeadingHuman) != rider) {
        return;
    }
    int speakerBit = GetRiderSpeechBit(rider);
    if (CameraInRange(*rider->getPosition(), speechCameraRange) < 0) {
        return;
    }
    if (isUber) {
        int peak = GetLocationPeakBit(CurrentLocation());
        if (peak == kPEAKBIT_Peak1) {
            if (AddRequest(0, kLine_UberCheerPeak1, rider, rider->getIdentity())) {
                SPCH_postRequestHook(SPEECH_KEY(kLine_UberCheerPeak1), 1, speakerBit);
            }
        } else if (peak == kPEAKBIT_Peak2) {
            if (AddRequest(0, kLine_UberCheerPeak2, rider, rider->getIdentity())) {
                SPCH_postRequestHook(SPEECH_KEY(kLine_UberCheerPeak2), 1, speakerBit);
            }
        } else {
            if (AddRequest(0, kLine_UberCheerPeak3, rider, rider->getIdentity())) {
                SPCH_postRequestHook(SPEECH_KEY(kLine_UberCheerPeak3), 1, speakerBit);
            }
        }
    } else {
        int peak = GetLocationPeakBit(CurrentLocation());
        if (peak == kPEAKBIT_Peak1) {
            if (AddRequest(0, kLine_CheerPeak1, rider, rider->getIdentity())) {
                SPCH_postRequestHook(SPEECH_KEY(kLine_CheerPeak1), 1, speakerBit);
            }
        } else if (peak == kPEAKBIT_Peak2) {
            if (AddRequest(0, kLine_CheerPeak2, rider, rider->getIdentity())) {
                SPCH_postRequestHook(SPEECH_KEY(kLine_CheerPeak2), 1, speakerBit);
            }
        } else {
            if (AddRequest(0, kLine_CheerPeak3, rider, rider->getIdentity())) {
                SPCH_postRequestHook(SPEECH_KEY(kLine_CheerPeak3), 1, speakerBit);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakWipeout__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::SpeakWipeout(cRider* rider)
{
    if (!IsCharacterSpeechOn()) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    if (rider->isPastFinishLine()) {
        return;
    }
    if (IsRemote(rider) && GetFocusRider(kFocusLeadingHuman) != rider) {
        return;
    }
    if (!CanTakeSpeech(0)) {
        return;
    }
    int speakerBit = GetRiderSpeechBit(rider);
    int moodBits;
    if (IsAtHub() || IsFreeride()) {
        moodBits = 1;
    } else {
        moodBits = 3;
    }
    if (CameraInRange(*rider->getPosition(), speechCameraRange) < 0) {
        return;
    }
    int peak = GetLocationPeakBit(CurrentLocation());
    if (peak == kPEAKBIT_Peak1) {
        if (AddRequest(0, kLine_WipeoutPeak1, rider, rider->getIdentity())) {
            SPCH_postRequestHook(SPEECH_KEY(kLine_WipeoutPeak1), 2, speakerBit, moodBits);
        }
    } else if (peak == kPEAKBIT_Peak2) {
        if (AddRequest(0, kLine_WipeoutPeak2, rider, rider->getIdentity())) {
            SPCH_postRequestHook(SPEECH_KEY(kLine_WipeoutPeak2), 2, speakerBit, moodBits);
        }
    } else {
        if (AddRequest(0, kLine_WipeoutPeak3, rider, rider->getIdentity())) {
            SPCH_postRequestHook(SPEECH_KEY(kLine_WipeoutPeak3), 2, speakerBit, moodBits);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakOvertake__9cSSXAudioP6cRiderT1);
#ifdef SKIP_ASM
// Both riders speak: a taunt and an answer. Not in the first ten seconds, and only at 15 to 40 mph more than the
// rider who is passed, along that rider's path.
void cSSXAudio::SpeakOvertake(cRider* passer, cRider* passed)
{
    if (!IsCharacterSpeechOn()) {
        return;
    }
    if (!IsPlayingNISList(2)) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    if (passer->getCheatIdentity() != 0) {
        return;
    }
    if (passed->getCheatIdentity() != 0) {
        return;
    }
    if (cAudioInterface::getGame()->AI->AITick - mGruntCycle < 600) {
        return;
    }
    if (passer->isPastFinishLine()) {
        return;
    }
    if (passed->isPastFinishLine()) {
        return;
    }
    int passerIsRemote = IsRemote(passer);
    int passedIsRemote = IsRemote(passed);
    cRider* focus = GetFocusRider(kFocusLeadingHuman);
    if (passerIsRemote && passedIsRemote && passer != focus && passed != focus) {
        return;
    }
    if (!CanTakeSpeech(0)) {
        return;
    }
    int passerView = CameraInRange(*passer->getPosition(), speechCameraRange);
    if (passerView < 0) {
        return;
    }
    int passedView = CameraInRange(*passed->getPosition(), speechCameraRange);
    if (passerView != passedView) {
        return;
    }
    float headingSin, headingCos;
    fSinCos(passed->PathHeading, headingSin, headingCos);
    t4Vector heading;
    heading.x = headingCos;
    heading.y = headingSin;
    heading.z = 0;
    heading.w = 0;
    float closingSpeed = Vec4Dot(heading, *passer->getVelocity());
    closingSpeed -= Vec4Dot(heading, *passed->getVelocity());
    if (!(closingSpeed > 670.56f)) {
        return;
    }
    if (!(closingSpeed < 1788.1599f)) {
        return;
    }
    int speedBit = 1;
    int passerBit = GetRiderSpeechBit(passer);
    int subjectBit = GetRiderSubjectBit(passed);
    int passedBit = GetRiderSpeechBit(passed);
    if (closingSpeed >= 1341.12f) {
        speedBit = 2;
    }
    unsigned int relation = GetRiderRelation(passer, passed);
    if (relation == kRelation_None) {
        if (AddRequest(0, kLine_Overtake, passer, passer->getIdentity())) {
            SPCH_postRequestHook(SPEECH_KEY(kLine_Overtake), 2, passerBit, speedBit);
        }
        if (AddRequest(0, kLine_Overtaken, passed, passed->getIdentity())) {
            SPCH_postRequestHook(SPEECH_KEY(kLine_Overtaken), 2, passedBit, speedBit);
        }
    } else if (relation < kRelation_None) {
        if (AddRequest(0, kLine_OvertakeKnown, passer, passer->getIdentity())) {
            subjectBit |= 0x1000;
            SPCH_postRequestHook(SPEECH_KEY(kLine_OvertakeKnown), 3, passerBit, speedBit, subjectBit);
        }
        if (AddRequest(0, kLine_OvertakenByKnown, passed, passed->getIdentity())) {
            SPCH_postRequestHook(SPEECH_KEY(kLine_OvertakenByKnown), 2, passedBit, speedBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakRiderHit__9cSSXAudioP6cRiderT1ii);
#ifdef SKIP_ASM
// One rider hits another, who grunts. After a plain punch both also speak.
void cSSXAudio::SpeakRiderHit(cRider* attacker, cRider* victim, int isBump, int isHardHit)
{
    if (!IsCharacterSpeechOn()) {
        return;
    }
    if (!IsPlayingNISList(2)) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    if (attacker->getCheatIdentity() != 0) {
        return;
    }
    if (victim->getCheatIdentity() != 0) {
        return;
    }
    if (attacker->isPastFinishLine()) {
        return;
    }
    if (victim->isPastFinishLine()) {
        return;
    }
    int attackerIsRemote = IsRemote(attacker);
    int victimIsRemote = IsRemote(victim);
    cRider* focus = GetFocusRider(kFocusLeadingHuman);
    if (attackerIsRemote && victimIsRemote && attacker != focus && victim != focus) {
        return;
    }
    PlayGrunt(victim, keCharGruntLength_Short, true);
    if (!CanTakeSpeech(0)) {
        return;
    }
    int victimInRange = CameraInRange(*victim->getPosition(), speechCameraRange) >= 0;
    int attackerInRange = CameraInRange(*attacker->getPosition(), speechCameraRange) >= 0;
    if (!victimInRange && !attackerInRange) {
        return;
    }
    int attackerBit = GetRiderSpeechBit(attacker);
    int victimBit = GetRiderSpeechBit(victim);
    if (isHardHit) {
        return;
    }
    if (isBump) {
        return;
    }
    int relation = GetRiderRelation(attacker, victim);
    if (relation == kRelation_None) {
        if (AddRequest(0, kLine_Punched, victim, victim->getIdentity())) {
            SPCH_postRequestHook(SPEECH_KEY(kLine_Punched), 2, victimBit, 3);
        }
        if (AddRequest(0, kLine_PunchedRider, attacker, attacker->getIdentity())) {
            SPCH_postRequestHook(SPEECH_KEY(kLine_PunchedRider), 2, attackerBit, 3);
        }
    } else if (relation == 1) {
        if (AddRequest(0, kLine_PunchedByRival, victim, victim->getIdentity())) {
            SPCH_postRequestHook(SPEECH_KEY(kLine_PunchedByRival), 2, victimBit, 3);
        }
        if (AddRequest(0, kLine_PunchedRider, attacker, attacker->getIdentity())) {
            SPCH_postRequestHook(SPEECH_KEY(kLine_PunchedRider), 2, attackerBit, 3);
        }
    } else if (relation == 0) {
        if (AddRequest(0, kLine_PunchedByFriend, victim, victim->getIdentity())) {
            SPCH_postRequestHook(SPEECH_KEY(kLine_PunchedByFriend), 2, victimBit, 3);
        }
        if (AddRequest(0, kLine_PunchedFriend, attacker, attacker->getIdentity())) {
            SPCH_postRequestHook(SPEECH_KEY(kLine_PunchedFriend), 2, attackerBit, 3);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakBump__9cSSXAudioP6cRideri);
#ifdef SKIP_ASM
void cSSXAudio::SpeakBump(cRider* rider, int speak)
{
    if (!IsCharacterSpeechOn()) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    if (IsRemote(rider) && GetFocusRider(kFocusLeadingHuman) != rider) {
        return;
    }
    if (rider->isPastFinishLine()) {
        return;
    }
    if (!CanTakeSpeech(0)) {
        return;
    }
    if (CameraInRange(*rider->getPosition(), speechCameraRange) < 0) {
        return;
    }
    PlayGrunt(rider, keCharGruntLength_Cycle, false);
    if (!speak) {
        return;
    }
    if (!rider->isLocalHuman()) {
        return;
    }
    int speakerBit = GetRiderSpeechBit(rider);
    if (!AddRequest(0, kLine_Bump, rider, rider->getIdentity())) {
        return;
    }
    SPCH_postRequestHook(SPEECH_KEY(kLine_Bump), 1, speakerBit);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", StopCharacterSpeech__9cSSXAudioi);
#ifdef SKIP_ASM
// Returns false when somebody else is speaking, or the line has only been queued.
bool cSSXAudio::StopCharacterSpeech(int speaker)
{
    int handle = STREAM_GetCurrActiveSampleHandle(GetStreamId(0));
    if (handle < 0) {
        return true;
    }
    cBankMonitorInstance* sound = BANKMONITOR_GetHandle(handle, MONITOR_STREAM);
    if (sound == 0) {
        return false;
    }
    if ((int)sound->mPtr == speaker) {
        PurgeInstance(0);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsCharacterSpeaking__9cSSXAudioi);
#ifdef SKIP_ASM
// The speaker is an eBECharacters, or one of kSpeaker_DJ, kSpeaker_PA and kSpeaker_Arcade.
bool cSSXAudio::IsCharacterSpeaking(int speaker)
{
    int handle = STREAM_GetCurrActiveSampleHandle(GetStreamId(0));
    if (handle < 0) {
        return false;
    }
    cBankMonitorInstance* sound = BANKMONITOR_GetHandle(handle, MONITOR_STREAM);
    if (sound == 0) {
        return false;
    }
    return (int)sound->mPtr == speaker;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakScriptEventType0__9cSSXAudioP6cRiderT1);
#ifdef SKIP_ASM
void cSSXAudio::SpeakScriptEventType0(cRider* rider, cRider* subject)
{
    if (!IsCharacterSpeechOn()) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    cBE::getBE()->getInterface(kInt_Newrace);
    if (rider == 0) {
        rider = cAudioInterface::getAI()->getRider(1);
    }
    if (subject == 0) {
        subject = cAudioInterface::getAI()->getRider(0);
    }
    if (CameraInRange(*rider->getPosition(), speechCameraRange) < 0) {
        return;
    }
    if (!AddRequest(0, 8403, rider, rider->getIdentity())) {
        return;
    }
    int speakerBit = GetRiderSpeechBit(rider);
    int subjectBit = GetRiderSubjectBit(subject);
    SPCH_postRequestHook(SPEECH_KEY(8403), 3, speakerBit, subjectBit, 4);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakScriptEventType1__9cSSXAudioP6cRiderT1);
#ifdef SKIP_ASM
void cSSXAudio::SpeakScriptEventType1(cRider* rider, cRider* subject)
{
    if (!IsCharacterSpeechOn()) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    if (CameraInRange(*rider->getPosition(), speechCameraRange) < 0) {
        return;
    }
    if (!AddRequest(0, 8404, rider, rider->getIdentity())) {
        return;
    }
    int speakerBit = GetRiderSpeechBit(rider);
    int subjectBit = GetRiderSubjectBit(subject);
    SPCH_postRequestHook(SPEECH_KEY(8404), 2, speakerBit, subjectBit);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakPlaceCallback__9cSSXAudioP16cMonitorInstance);
#ifdef SKIP_ASM
int cSSXAudio::SpeakPlaceCallback(cMonitorInstance* event)
{
    int i = event->mData1;
    cRider* rider;
    if (i >= 0 && i < cAudioInterface::getAI()->getNumRiders()) {
        rider = cAudioInterface::getAI()->getRider(i);
    } else {
        rider = cAudioInterface::getAI()->getRider(0);
    }
    SpeakPlace(rider);
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakPlace__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// A rider on their own place in the event: won (1), lost (2) or a medal (4).
void cSSXAudio::SpeakPlace(cRider* rider)
{
    if (!IsCharacterSpeechOn()) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    if (CameraInRange(*rider->getPosition(), speechCameraRange) < 0) {
        return;
    }
    if (!AddRequest(0, kLine_Place, rider, rider->getIdentity())) {
        return;
    }
    int speakerBit = GetRiderSpeechBit(rider);
    int placeBit = GetRiderPlaceBit(rider);
    cBE::getBE()->getInterface(kInt_Newrace);
    int resultBit;
    if (placeBit == 0x1) {
        resultBit = 1;
    } else if (IsRivalEvent()) {
        resultBit = 2;
    } else if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        resultBit = 2;
    } else if (placeBit == 0x2 || placeBit == 0x4) {
        resultBit = 4;
    } else {
        resultBit = 2;
    }
    SPCH_postRequestHook(SPEECH_KEY(kLine_Place), 2, speakerBit, resultBit);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakOffBalance__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// A rider nearly falls while pressing.
void cSSXAudio::SpeakOffBalance(cRider* rider)
{
    if (!IsCharacterSpeechOn()) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    if (IsRemote(rider) && GetFocusRider(kFocusLeadingHuman) != rider) {
        return;
    }
    if (!CanTakeSpeech(0)) {
        return;
    }
    if (CameraInRange(*rider->getPosition(), speechCameraRange) < 0) {
        return;
    }
    if (!AddRequest(0, kLine_OffBalance, rider, rider->getIdentity())) {
        return;
    }
    int speakerBit = GetRiderSpeechBit(rider);
    SPCH_postRequestHook(SPEECH_KEY(kLine_OffBalance), 1, speakerBit);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakCharacterSelect__9cSSXAudioi);
#ifdef SKIP_ASM
void cSSXAudio::SpeakCharacterSelect(int identity)
{
    if (IsCharacterSpeechOn()) {
        if (CanTakeSpeech(0)) {
            cBE::getBE()->getInterface(kInt_Newrace);
            if (cBENewRaceInterface_newRace.cGamePath != kGAMEPATH_WORLDCIRCUIT) {
                if (AddRequest(0, kLine_CharacterSelect, 0, identity, 0.0f, 0, 1)) {
                    int speakerBit = GetCharacterSpeechBit(identity, 0);
                    SPCH_postRequestHook(SPEECH_KEY(kLine_CharacterSelect), 1, speakerBit);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakCustomize__9cSSXAudioi);
#ifdef SKIP_ASM
void cSSXAudio::SpeakCustomize(int identity)
{
    if (IsCharacterSpeechOn()) {
        if (CanTakeSpeech(0)) {
            if (AddRequest(0, kLine_Customize, 0, identity, 0.0f, 0, 1)) {
                int speakerBit = GetCharacterSpeechBit(identity, 0);
                SPCH_postRequestHook(SPEECH_KEY(kLine_Customize), 1, speakerBit);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", GetRiderRelation__9cSSXAudioP6cRiderT1);
#ifdef SKIP_ASM
// How two riders stand to each other, for what they say. Riders who are angry with each other have no relation here.
int cSSXAudio::GetRiderRelation(cRider* rider, cRider* other)
{
    if (cAudioInterface::getAI()->getNumRiders() == 2) {
        return kRelation_None;
    }
    if (rider->isLocalHuman() && other->isLocalHuman()) {
        return kRelation_None;
    }
    int relation = kRelation_None;
    int aggression = cBEAggressionInterface_getThis()->getAggression(rider->getAIIndex(), other->getAIIndex());
    int othersAggression = cBEAggressionInterface_getThis()->getAggression(other->getAIIndex(), rider->getAIIndex());
    if (aggression < 2 && othersAggression < 2) {
        int state = cBEAggressionInterface_getThis()->getState(rider->getAIIndex(), other->getAIIndex());
        if (state == 0) {
            relation = 0;
        } else if (state == 1) {
            relation = 1;
        }
    }
    return relation;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", PlayScriptSpeechEvent__9cSSXAudioi);
#ifdef SKIP_ASM
// The lines a script can ask for by number. Returns false for a number it does not know.
bool cSSXAudio::PlayScriptSpeechEvent(int event)
{
    if (event == 0) {
        SpeakPAEventStart();
        if (!mSongPlaying) {
            PickRandomSong();
            MONITOR_Create(10, (tMonitorCallback)&cSSXAudio::PostMusicRequest, 0, kMusicRequest_SongAtState36, 1, 0, 0);
        }
    } else if (event == 1) {
        SpeakPALine8385();
    } else if (event == 2) {
        SpeakPALine8386();
    } else if (event == 3) {
        SpeakPALine8387();
    } else if (event == 7) {
        SpeakPAResult();
    } else if (event == 8) {
        SpeakDJLine8392();
    } else if (event == 10) {
        SpeakDJLine8394();
    } else if (event == 12) {
        SpeakDJCurrentLocation(-1);
    } else if (event == 14) {
        SpeakDJLine8378();
    } else if (event == 15) {
        SpeakPALine8379();
    } else if (event == 5) {
        SpeakPARiderPlace(cAudioInterface::getAI()->getRider(0));
    } else {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", HandleRiderSpeechMessage__9cSSXAudioiP6cRider);
#ifdef SKIP_ASM
bool cSSXAudio::HandleRiderSpeechMessage(int message, cRider* rider)
{
    if (message == 2) {
        SpeakPlace(rider);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", HandleSubjectSpeechEvent__9cSSXAudioiP6cRiderT2);
#ifdef SKIP_ASM
bool cSSXAudio::HandleSubjectSpeechEvent(int type, cRider* rider, cRider* subject)
{
    if (type == 0) {
        SpeakScriptEventType0(rider, subject);
        return true;
    }
    if (type == 1) {
        SpeakScriptEventType1(rider, subject);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", func_002A1BD0__FPv);
#ifdef SKIP_ASM
int func_002A1BD0(void* self)
{
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", GetLocationSpeechBit__9cSSXAudioii);
#ifdef SKIP_ASM
// The filter for a location. A station has a slope down to each of its events (part, the music state of the trigger
// there: 14 the race, 15 slopestyle, 16 big air, 17 the superpipe), and the filter is then that event's course.
int cSSXAudio::GetLocationSpeechBit(int location, int part)
{
    switch (location) {
    case kLOCATION_ARA1: return 0x1;
    case kLOCATION_BRA2: return 0x2;
    case kLOCATION_CRA3: return 0x4;
    case kLOCATION_DRA4: return 0x8;
    case kLOCATION_ERA5: return 0x10;
    case kLOCATION_ASS1: return 0x40;
    case kLOCATION_DSS2: return 0x80;
    case kLOCATION_ESS3: return 0x100;
    case kLOCATION_ABA1: return 0x200;
    case kLOCATION_CBA2: return 0x400;
    case kLOCATION_EBA3: return 0x800;
    case kLOCATION_BHP1: return 0x1000;
    case kLOCATION_CHP2: return 0x2000;
    case kLOCATION_EHP3: return 0x4000;
    case kLOCATION_ABC1: return 0x8000;
    case kLOCATION_DBC2: return 0x10000;
    case kLOCATION_EBC3: return 0x20000;
    }
    if (part != -1) {
        if (location == kLOCATION_HUB_A) {
            if (part == 14) return 0x1;
            if (part == 15) return 0x40;
            if (part == 16) return 0x200;
        } else if (location == kLOCATION_HUB_B) {
            if (part == 14) return 0x2;
            if (part == 17) return 0x1000;
        } else if (location == kLOCATION_HUB_C) {
            if (part == 14) return 0x4;
            if (part == 16) return 0x400;
            if (part == 17) return 0x2000;
        } else if (location == kLOCATION_HUB_D) {
            if (part == 14) return 0x8;
            if (part == 15) return 0x80;
        } else if (location == kLOCATION_HUB_E) {
            if (part == 14) return 0x10;
            if (part == 15) return 0x100;
            if (part == 16) return 0x800;
            if (part == 17) return 0x4000;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", GetRiderSubjectBit__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
int cSSXAudio::GetRiderSubjectBit(cRider* rider)
{
    int identity = rider->getIdentity();
    return GetSubjectCharacterBit(identity, rider->getCheatIdentity());
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", GetSubjectCharacterBit__9cSSXAudioUii);
#ifdef SKIP_ASM
// The filter for the character a line is about; 0x1000 for one it cannot name. (Viggo and Nate have each other's bit of
// GetCharacterSpeechBit.)
int cSSXAudio::GetSubjectCharacterBit(unsigned int identity, int cheatIdentity)
{
    if (cheatIdentity == 0) {
        switch (identity) {
        case kCHAR_ELISE: return 0x1;
        case kCHAR_MAC: return 0x2;
        case kCHAR_MOBY: return 0x4;
        case kCHAR_PSYMON: return 0x8;
        case kCHAR_KAORI: return 0x10;
        case kCHAR_ZOE: return 0x20;
        case kCHAR_VIGGO: return 0x40;
        case kCHAR_NATE: return 0x80;
        case kCHAR_GRIFF: return 0x100;
        case kCHAR_ALLEGRA: return 0x200;
        }
    }
    return 0x1000;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", GetLocationPeakBit__9cSSXAudioUi);
#ifdef SKIP_ASM
int cSSXAudio::GetLocationPeakBit(unsigned int location)
{
    switch (location) {
    case kLOCATION_ARA1:
    case kLOCATION_BRA2:
    case kLOCATION_ASS1:
    case kLOCATION_ABA1:
    case kLOCATION_BHP1:
    case kLOCATION_ABC1:
    case kLOCATION_HUB_A:
    case kLOCATION_HUB_B:
        return kPEAKBIT_Peak1;
    case kLOCATION_CRA3:
    case kLOCATION_DRA4:
    case kLOCATION_DSS2:
    case kLOCATION_CBA2:
    case kLOCATION_CHP2:
    case kLOCATION_DBC2:
    case kLOCATION_HUB_C:
    case kLOCATION_HUB_D:
        return kPEAKBIT_Peak2;
    case kLOCATION_ERA5:
    case kLOCATION_ESS3:
    case kLOCATION_EBA3:
    case kLOCATION_EHP3:
    case kLOCATION_EBC3:
    case kLOCATION_HUB_E:
        return kPEAKBIT_Peak3;
    }
    return kPEAKBIT_None;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", GetRiderPlaceBit__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// The filter for a rider's place: a bit for each, with sixth out of order. Outside multiplayer it is always the
// player's.
int cSSXAudio::GetRiderPlaceBit(cRider* rider)
{
    int placeBit;
    int place;
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        if (IsRaceEvent()) {
            place = rider->RaceRanking;
            if (place == 0) {
                placeBit = 0x1;
            } else if (place == 1) {
                placeBit = 0x2;
            } else if (place == 2) {
                placeBit = 0x4;
            } else if (place == 3) {
                placeBit = 0x8;
            } else {
                placeBit = (place == 4) ? 0x10 : 0x200;
            }
        } else {
            place = rider->RaceRanking;
            placeBit = (place == 0) ? 0x1 : 0x2;
        }
        return placeBit;
    } else {
        int isLast = 1;    // of six riders; retail's code still has the choice
        switch (cGameModeMan::iRanking[0]) {
        case 0:
            placeBit = 0x1;
            break;
        case 1:
            placeBit = 0x2;
            break;
        case 2:
            placeBit = 0x4;
            break;
        case 3:
            placeBit = 0x8;
            break;
        case 4:
            placeBit = 0x10;
            break;
        case 5:
            placeBit = isLast ? 0x200 : 0x20;
            break;
        case 6:
            placeBit = 0x40;
            break;
        case 7:
            placeBit = 0x80;
            break;
        case 8:
            placeBit = 0x100;
            break;
        case 9:
            placeBit = 0x200;
            break;
        default:
            placeBit = 0;
            break;
        }
    }
    return placeBit;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", GetRiderCharacterGroup__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// 1 the men, 2 the women, 0 a cheat character.
int cSSXAudio::GetRiderCharacterGroup(cRider* rider)
{
    if (rider->getCheatIdentity() == 0) {
        switch (rider->getIdentity()) {
        case kCHAR_KAORI:
        case kCHAR_ALLEGRA:
        case kCHAR_ZOE:
        case kCHAR_ELISE:
            return 2;
        case kCHAR_MOBY:
        case kCHAR_MAC:
        case kCHAR_GRIFF:
        case kCHAR_NATE:
        case kCHAR_PSYMON:
        case kCHAR_VIGGO:
            return 1;
        default:
            return 0;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJLine8392__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SpeakDJLine8392()
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, 8392, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int peakBit = GetLocationPeakBit(CurrentLocation());
            SPCH_postRequestHook(SPEECH_KEY(8392), 2, languageBit, peakBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJLine8393__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SpeakDJLine8393()
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, 8393, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int peakBit = GetLocationPeakBit(CurrentLocation());
            SPCH_postRequestHook(SPEECH_KEY(8393), 2, languageBit, peakBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJLine8394__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SpeakDJLine8394()
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, 8394, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int playerBit = GetRiderSubjectBit(cAudioInterface::getAI()->getRider(0));
            int peakBit = GetLocationPeakBit(CurrentLocation());
            SPCH_postRequestHook(SPEECH_KEY(8394), 3, languageBit, playerBit, peakBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJLine8423__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SpeakDJLine8423()
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, 8423, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int peakBit = GetLocationPeakBit(CurrentLocation());
            SPCH_postRequestHook(SPEECH_KEY(8423), 2, languageBit, peakBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJLine8424__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SpeakDJLine8424()
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, 8424, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int peakBit = GetLocationPeakBit(CurrentLocation());
            SPCH_postRequestHook(SPEECH_KEY(8424), 2, languageBit, peakBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJLine8425__9cSSXAudioi);
#ifdef SKIP_ASM
// About the peak of a location, -1 for where the player is.
void cSSXAudio::SpeakDJLine8425(int location)
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, 8425, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int peakBit;
            if (location == -1) {
                peakBit = GetLocationPeakBit(CurrentLocation());
            } else {
                peakBit = GetLocationPeakBit(location);
            }
            SPCH_postRequestHook(SPEECH_KEY(8425), 2, languageBit, peakBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJLocation__9cSSXAudioi);
#ifdef SKIP_ASM
void cSSXAudio::SpeakDJLocation(int location)
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, kLine_DJLocation, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int locationBit = GetLocationSpeechBit(location, -1);
            SPCH_postRequestHook(SPEECH_KEY(kLine_DJLocation), 3, languageBit, locationBit, 3);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJCurrentLocation__9cSSXAudioi);
#ifdef SKIP_ASM
void cSSXAudio::SpeakDJCurrentLocation(int part)
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, kLine_DJLocation, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int locationBit = GetLocationSpeechBit(CurrentLocation(), part);
            SPCH_postRequestHook(SPEECH_KEY(kLine_DJLocation), 3, languageBit, locationBit, 3);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJLine8378__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SpeakDJLine8378()
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, 8378, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int peakBit = GetLocationPeakBit(CurrentLocation());
            SPCH_postRequestHook(SPEECH_KEY(8378), 2, languageBit, peakBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJChoiceLine__9cSSXAudioii);
#ifdef SKIP_ASM
// The DJ's opening line. It has two choices, whose meaning is not known; it cuts off what is being said.
void cSSXAudio::SpeakDJChoiceLine(int firstChoice, int secondChoice)
{
    if (IsDJSpeechOn()) {
        PurgeInstance(0);
        if (AddRequest(0, kLine_DJChoice, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int firstBit = 2;
            if (firstChoice) {
                firstBit = 1;
            }
            if (mChoiceLineFirstTime) {
                mChoiceLineFirstTime = 0;
            }
            int secondBit = 2;
            if (!secondChoice) {
                secondBit = 1;
            }
            SPCH_postRequestHook(SPEECH_KEY(kLine_DJChoice), 3, languageBit, firstBit, secondBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJLine8422__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SpeakDJLine8422()
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, 8422, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            SPCH_postRequestHook(SPEECH_KEY(8422), 1, languageBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJSongAnnouncement__9cSSXAudioi);
#ifdef SKIP_ASM
// Which song this is, by its SED value: a bit of the first word, or from 100 on of the second.
void cSSXAudio::SpeakDJSongAnnouncement(int sedValue)
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, kLine_DJSong, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int songBit = 0;
            int songBit100 = 0;
            if (sedValue >= 0 && sedValue != 999) {
                if (sedValue < 100) {
                    songBit = 1 << sedValue;
                } else {
                    sedValue -= 100;
                    songBit100 = 1 << sedValue;
                }
            }
            SPCH_postRequestHook(SPEECH_KEY(kLine_DJSong), 4, languageBit, 3, songBit, songBit100);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJWinner__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SpeakDJWinner()
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, kLine_DJWinner, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int playerBit = GetRiderSubjectBit(cAudioInterface::getAI()->getRider(0));
            int peakBit = GetLocationPeakBit(CurrentLocation());
            SPCH_postRequestHook(SPEECH_KEY(kLine_DJWinner), 3, languageBit, playerBit, peakBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJRival__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SpeakDJRival()
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, kLine_DJRival, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int rivalBit = GetSubjectCharacterBit(
                ((cBENewRaceInterface*)cAudioInterface::getBE()->getInterface(kInt_Newrace))->getRival(), 0);
            SPCH_postRequestHook(SPEECH_KEY(kLine_DJRival), 2, languageBit, rivalBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJLine8491__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SpeakDJLine8491()
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, 8491, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int peakBit = GetLocationPeakBit(CurrentLocation());
            SPCH_postRequestHook(SPEECH_KEY(8491), 2, languageBit, peakBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJLine8492__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SpeakDJLine8492()
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, 8492, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int playedBit = mLine8492Played;    // 1 played before, 2 not
            SPCH_postRequestHook(SPEECH_KEY(8492), 2, languageBit, playedBit);
        }
        mLine8492Played = 1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJLine8493__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SpeakDJLine8493()
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, 8493, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int locationBit = GetLocationSpeechBit(CurrentLocation(), -1);
            SPCH_postRequestHook(SPEECH_KEY(8493), 2, languageBit, locationBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJFragsResult__9cSSXAudioi);
#ifdef SKIP_ASM
void cSSXAudio::SpeakDJFragsResult(int location)
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, kLine_DJFrags, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int locationBit = GetLocationSpeechBit(location, -1);
            SPCH_postRequestHook(SPEECH_KEY(kLine_DJFrags), 2, languageBit, locationBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJUberTricksResult__9cSSXAudioi);
#ifdef SKIP_ASM
void cSSXAudio::SpeakDJUberTricksResult(int location)
{
    if (IsDJSpeechOn()) {
        if (AddRequest(0, kLine_DJUberTricks, 0, kSpeaker_DJ)) {
            int languageBit = GetSpeechLanguage();
            int locationBit = GetLocationSpeechBit(location, -1);
            SPCH_postRequestHook(SPEECH_KEY(kLine_DJUberTricks), 2, languageBit, locationBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJBetweenEvents__9cSSXAudioi);
#ifdef SKIP_ASM
// getRiderCharID's result as an int: retail extends its sign here.
int getRiderCharID_int(cBENewPlayerInterface* players, int rider) __asm__("getRiderCharID__C21cBENewPlayerInterfacei");

// The DJ between two events: the last event's result if it is worth a word, else one of eight lines (five for a
// bonus) not used yet, by chance. The first two on a peak are fixed. The line about the rival is out when the player
// has beaten both of the rival's challenges here.
void cSSXAudio::SpeakDJBetweenEvents(int bonus)
{
    int pick = 0;
    if (!mPeakIntroDone && !mBonusLineQueued) {
        mPeakIntroDone = 1;
        mQueuedBetweenEventsPick = 3;
        mUsedBetweenEventsPicks |= 1 << 7;
        mFirstTimeOnPeak = 0;
    } else {
        if (SpeakDJEventResult()) {
            return;
        }
        if (mQueuedBetweenEventsPick != -1 && !mBonusLineQueued) {
            pick = mQueuedBetweenEventsPick;
            mQueuedBetweenEventsPick = -1;
        } else {
            int numLines = bonus == 0 ? 8 : 5;
            int numLeft = 0;
            for (int i = 0; i < numLines; i++) {
                numLeft += ((mUsedBetweenEventsPicks >> i) ^ 1) & 1;
            }
            if (numLeft == 0) {
                mUsedBetweenEventsPicks = 0;
                numLeft = numLines;
                int track = kLOCATION_ABC1;
                cBENewPlayerInterface* players = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
                signed char character = getRiderCharID_int(players, players->getHumanRider(false));
                int peak = GetLocationPeakBit(CurrentLocation());
                if (peak != kPEAKBIT_Peak1) {
                    track = peak == kPEAKBIT_Peak2 ? kLOCATION_DBC2 : kLOCATION_EBC3;
                }
                cBERewardInterface* rewards = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
                int wonTime = rewards->getTrackMedal(0, character, kGAMEEVENT_RIVALTIME, track) != kMEDAL_NONE;
                int wonPoints = rewards->getTrackMedal(0, character, kGAMEEVENT_RIVALPOINTS, track) != kMEDAL_NONE;
                if (wonTime && wonPoints) {
                    mUsedBetweenEventsPicks |= 1 << 3;
                }
            }
            int nth = ((unsigned int)SndRand() & 0x7FFF) * numLeft / 0x7FFF + 1;
            int numSeen = 0;
            while (numSeen < nth) {
                numSeen += ((mUsedBetweenEventsPicks >> pick) ^ 1) & 1;
                pick += numSeen < nth;
            }
        }
    }
    mUsedBetweenEventsPicks |= 1 << pick;
    switch (pick) {
    case 0:
        SpeakDJLine8394();
        break;
    case 1:
        SpeakDJLine8425(-1);
        break;
    case 2:
        SpeakDJLine8392();
        break;
    case 3:
        SpeakDJRival();
        break;
    case 4:
        SpeakDJLine8492();
        break;
    case 5:
        SpeakDJLine8423();
        break;
    case 6:
        SpeakDJLine8424();
        break;
    case 7:
        SpeakDJLine8393();
        break;
    }
    StartNextSpeech(0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", StartDJIntro__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::StartDJIntro()
{
    SpeakDJChoiceLine(0, 0);
    StartNextSpeech(0);
    mSongAnnouncePending = 1;
    mSongAnnounceNum = GetCurrentSongSedValue();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakPAEventStart__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SpeakPAEventStart()
{
    if (!IsPASpeechOn()) {
        return;
    }
    if (IsFreeride()) {
        return;
    }
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface_newRace.cGamePath != kGAMEPATH_WORLDCIRCUIT) {
        return;
    }
    if (SSXApp->GameModeMan->iHeatNum < cGameModeMan::kHeat2) {
        if (PlayHistoryExists(kPlayEvent_Start, 0)) {
            return;
        }
        if (!AddRequest(0, kLine_PAEventStart, 0, kSpeaker_PA)) {
            return;
        }
        int languageBit = GetSpeechLanguage();
        SPCH_postRequestHook(SPEECH_KEY(kLine_PAEventStart), 2, languageBit, 1);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakPALine8385__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SpeakPALine8385()
{
    if (IsPASpeechOn()) {
        if (AddRequest(0, 8385, 0, kSpeaker_PA)) {
            int languageBit = GetSpeechLanguage();
            int playerBit = GetRiderSubjectBit(cAudioInterface::getAI()->getRider(0));
            SPCH_postRequestHook(SPEECH_KEY(8385), 2, languageBit, playerBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakPALine8386__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SpeakPALine8386()
{
    if (IsPASpeechOn()) {
        if (AddRequest(0, 8386, 0, kSpeaker_PA)) {
            int languageBit = GetSpeechLanguage();
            int playerBit = GetRiderSubjectBit(cAudioInterface::getAI()->getRider(0));
            SPCH_postRequestHook(SPEECH_KEY(8386), 2, languageBit, playerBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakPALine8387__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SpeakPALine8387()
{
    if (!IsPASpeechOn()) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    if (!AddRequest(0, 8387, 0, kSpeaker_PA)) {
        return;
    }
    int languageBit = GetSpeechLanguage();
    int locationBit = GetLocationSpeechBit(CurrentLocation(), -1);
    SPCH_postRequestHook(SPEECH_KEY(8387), 2, languageBit, locationBit);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakPAPlace__9cSSXAudioP6cRiderii);
#ifdef SKIP_ASM
// The place a rider took, or without a rider the place the view's rider is in now. Against a rival the rider speaks
// instead, a second later. Returns false when the PA has to wait (needsSilence).
bool cSSXAudio::SpeakPAPlace(cRider* rider, int needsSilence, int view)
{
    if (!IsPASpeechOn()) {
        return true;
    }
    if (ReplayMode()) {
        return true;
    }
    if (IsRivalEvent() && rider != 0) {
        MONITOR_Create(1000, (tMonitorCallback)&cSSXAudio::SpeakPlaceCallback, 0, rider->getAIIndex(), 0, 0, 0);
        return true;
    }
    if (IsPeakChallengeEvent()) {
        return true;
    }
    if (needsSilence) {
        if (!CanTakeSpeech(0)) {
            return false;
        }
    }
    int isResult = 1;
    if (rider == 0) {
        if (!IsRaceEvent()) {
            return true;
        }
        if (IsFreeride()) {
            return true;
        }
        isResult = 0;
        rider = GetFocusRider(view);
    }
    if (rider->getCheatIdentity() != 0) {
        return true;
    }
    if (!AddRequest(0, kLine_PAPlace, 0, kSpeaker_PA)) {
        return true;
    }
    int languageBit = GetSpeechLanguage();
    int riderBit = GetRiderSubjectBit(rider);
    int placeBit;
    if (isResult) {
        placeBit = GetRiderPlaceBit(rider);
    } else {
        switch ((unsigned int)rider->RaceRanking) {
        case 0:
            placeBit = 0x1;
            break;
        case 1:
            placeBit = 0x2;
            break;
        case 2:
            placeBit = 0x4;
            break;
        case 3:
            placeBit = 0x8;
            break;
        case 4:
            placeBit = 0x10;
            break;
        case 5:
            placeBit = 0x200;
            break;
        default:
            placeBit = 0;
            break;
        }
    }
    SPCH_postRequestHook(SPEECH_KEY(kLine_PAPlace), 3, languageBit, riderBit, placeBit);
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakPARiderPlace__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::SpeakPARiderPlace(cRider* rider)
{
    if (!IsPASpeechOn()) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    if (rider->getCheatIdentity() != 0) {
        return;
    }
    if (IsRivalEvent()) {
        MONITOR_Create(1000, (tMonitorCallback)&cSSXAudio::SpeakPlaceCallback, 0, rider->getAIIndex(), 0, 0, 0);
        return;
    }
    if (!AddRequest(0, kLine_PARiderPlace, 0, kSpeaker_PA)) {
        return;
    }
    int languageBit = GetSpeechLanguage();
    int riderBit = GetRiderSubjectBit(rider);
    int placeBit = GetRiderPlaceBit(rider);
    SPCH_postRequestHook(SPEECH_KEY(kLine_PARiderPlace), 3, languageBit, riderBit, placeBit);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakPAResult__9cSSXAudio);
#ifdef SKIP_ASM
// The final result of the best placed player.
void cSSXAudio::SpeakPAResult()
{
    if (!IsPASpeechOn()) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    int player = 0;
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        player = cGameModeMan::iRanking[1] < cGameModeMan::iRanking[0];
    }
    if (!AddRequest(0, kLine_PAResult, 0, kSpeaker_PA)) {
        return;
    }
    int languageBit = GetSpeechLanguage();
    cRider** riders = cAudioInterface::getAI()->Riders;
    FM_OPAQUE(riders); // FAKEMATCH: keeps the array's address apart from the index, as in retail
    riders += player;
    int riderBit = GetRiderSubjectBit(*riders);
    cBERewardInterface* rewards = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    if (cBENewRaceInterface_newRace.cGamePath != kGAMEPATH_MULTIPLAYER && rewards->mLastEventMedal == kMEDAL_PLATINUM) {
        player = 0x8;
    } else {
        player = cGameModeMan::iRanking[player];
        if (player == 0) {
            player = 0x1;
        } else if (player == 1) {
            player = 0x2;
        } else {
            int other = player != 2;
            player = 0x4;
            if (other) player = 0;
        }
    }
    SPCH_postRequestHook(SPEECH_KEY(kLine_PAResult), 3, languageBit, riderBit, player);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakPALine8379__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SpeakPALine8379()
{
    if (IsPASpeechOn()) {
        if (AddRequest(0, 8379, 0, kSpeaker_PA)) {
            int languageBit = GetSpeechLanguage();
            int locationBit = GetLocationSpeechBit(CurrentLocation(), -1);
            SPCH_postRequestHook(SPEECH_KEY(8379), 2, languageBit, locationBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", CheerOnStreamDoneCallback__9cSSXAudioP16cMonitorInstance);
#ifdef SKIP_ASM
bool cSSXAudio::CheerOnStreamDoneCallback(cMonitorInstance* event)
{
    SNDREQUESTSTATUS status;
    SNDSYS_entercritical();
    int result = SNDSTRM_requeststatus(event->mData1, &status);
    SNDSYS_leavecritical();
    if (result >= 0) {
        if (status.state == kSNDREQUEST_Done) {
            PlayTrickCheer(0, 0);
            return true;
        }
        return false;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakArcadeBoost__9cSSXAudioP6cRideri);
#ifdef SKIP_ASM
void cSSXAudio::SpeakArcadeBoost(cRider* rider, int boostBit)
{
    if (!IsArcadeSpeechOn()) {
        return;
    }
    if (rider == 0) {
        return;
    }
    if (rider->isPastFinishLine()) {
        return;
    }
    if (rider != HeardRider(this)) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    if (AddRequest(0, kLine_ArcadeBoost, 0, kSpeaker_Arcade)) {
        SPCH_postRequestHook(SPEECH_KEY(kLine_ArcadeBoost), 1, boostBit);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakArcadeResult__9cSSXAudioP6cRideri);
#ifdef SKIP_ASM
// 1 a Big Challenge done, 2 the time is over, 4 the boost bar is full, 8 with uber tricks landed, 0x10 with all of
// them.
void cSSXAudio::SpeakArcadeResult(cRider* rider, int resultBit)
{
    if (!IsArcadeSpeechOn()) {
        return;
    }
    if (rider == 0) {
        return;
    }
    if (resultBit != 0x2) {
        if (rider->isPastFinishLine()) {
            return;
        }
    }
    if (rider != HeardRider(this)) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    if (AddRequest(0, kLine_ArcadeResult, 0, kSpeaker_Arcade)) {
        SPCH_postRequestHook(SPEECH_KEY(kLine_ArcadeResult), 1, resultBit);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakArcadeCheckpoint__9cSSXAudioP6cRideri);
#ifdef SKIP_ASM
// The arcade announcer's line at a checkpoint: bit 0x1 for any rider, the others only for the one that is heard.
void cSSXAudio::SpeakArcadeCheckpoint(cRider* rider, int checkpointBit)
{
    if (!IsArcadeSpeechOn()) {
        return;
    }
    if (rider == 0) {
        return;
    }
    if (rider->isPastFinishLine()) {
        return;
    }
    if (checkpointBit != 0x1) {
        if (rider != HeardRider(this)) {
            return;
        }
    }
    if (ReplayMode()) {
        return;
    }
    if (checkpointBit == 0) {
        return;
    }
    if (AddRequest(0, kLine_ArcadeCheckpoint, 0, kSpeaker_Arcade)) {
        SPCH_postRequestHook(SPEECH_KEY(kLine_ArcadeCheckpoint), 1, checkpointBit);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakArcadeUberMilestone__9cSSXAudioP6cRideri);
#ifdef SKIP_ASM
// 1 the fourth uber trick, 2 the highest uber level, 8 a monster trick.
void cSSXAudio::SpeakArcadeUberMilestone(cRider* rider, int milestoneBit)
{
    if (!IsArcadeSpeechOn()) {
        return;
    }
    if (rider == 0) {
        return;
    }
    if (rider->isPastFinishLine()) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    // PC: subtle monster tricks: a monster trick's sting at once, on a stream of its own (pc/monstertricks.cpp)
    if (PC_HOOK_HANDLED(monster_speech, this, milestoneBit)) {
        return;
    }
    if (AddRequest(0, kLine_ArcadeUber, 0, kSpeaker_Arcade)) {
        SPCH_postRequestHook(SPEECH_KEY(kLine_ArcadeUber), 1, milestoneBit);
        PC_HOOK(arcade_milestone, milestoneBit); // PC: a monster trick's speech, cut short (pc/monstertricks.cpp)
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakArcadeMultiplier__9cSSXAudioP6cRideri);
#ifdef SKIP_ASM
void cSSXAudio::SpeakArcadeMultiplier(cRider* rider, int multiplierBit)
{
    if (!IsArcadeSpeechOn()) {
        return;
    }
    if (rider == 0) {
        return;
    }
    if (rider->isPastFinishLine()) {
        return;
    }
    if (ReplayMode()) {
        return;
    }
    if (AddRequest(0, kLine_ArcadeMultiplier, 0, kSpeaker_Arcade)) {
        SPCH_postRequestHook(SPEECH_KEY(kLine_ArcadeMultiplier), 1, multiplierBit);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsAtHub__9cSSXAudio);
#ifdef SKIP_ASM
int cSSXAudio::IsAtHub()
{
    return IsHubLocation(NewRace()->getLocation()->locationID);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsHubLocation__9cSSXAudioUi);
#ifdef SKIP_ASM
bool cSSXAudio::IsHubLocation(unsigned int location)
{
    return location >= kLOCATION_HUB_A && location <= kLOCATION_HUB_E;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsInBackCountry__9cSSXAudio);
#ifdef SKIP_ASM
int cSSXAudio::IsInBackCountry()
{
    return IsBackCountryLocation(NewRace()->getLocation()->locationID);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsBackCountryLocation__9cSSXAudioUi);
#ifdef SKIP_ASM
bool cSSXAudio::IsBackCountryLocation(unsigned int location)
{
    return location >= kLOCATION_ABC1 && location <= kLOCATION_EBC3;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsFreeride__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::IsFreeride()
{
    cBE::getBE()->getInterface(kInt_Newrace);
    return cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_FREERIDE;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsRaceEvent__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::IsRaceEvent()
{
    if (IsRaceLocation(NewRace()->getLocation()->locationID)) {
        return true;
    }
    if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_RACE) {
        return true;
    }
    return cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_TIMECHALLENGE;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsRaceLocation__9cSSXAudioUi);
#ifdef SKIP_ASM
bool cSSXAudio::IsRaceLocation(unsigned int location)
{
    return location <= kLOCATION_ERA5;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsSlopestyleEvent__9cSSXAudio);
#ifdef SKIP_ASM
int cSSXAudio::IsSlopestyleEvent()
{
    if (IsSlopestyleLocation(NewRace()->getLocation()->locationID)) {
        return true;
    }
    if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_SLOPESTYLE) {
        return true;
    }
    int isChallenge = 0;
    if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_PNTSCHALLENGE) {
        isChallenge = 1;
    }
    return isChallenge;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsSlopestyleLocation__9cSSXAudioUi);
#ifdef SKIP_ASM
bool cSSXAudio::IsSlopestyleLocation(unsigned int location)
{
    return location >= kLOCATION_ASS1 && location <= kLOCATION_ESS3;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsBigAirEvent__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::IsBigAirEvent()
{
    if (IsBigAirLocation(NewRace()->getLocation()->locationID)) {
        return true;
    }
    return cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_BIGAIR;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsBigAirLocation__9cSSXAudioUi);
#ifdef SKIP_ASM
bool cSSXAudio::IsBigAirLocation(unsigned int location)
{
    return location >= kLOCATION_ABA1 && location <= kLOCATION_EBA3;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsHalfpipeEvent__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::IsHalfpipeEvent()
{
    if (IsHalfpipeLocation(NewRace()->getLocation()->locationID)) {
        return true;
    }
    return cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_HALFPIPE;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsHalfpipeLocation__9cSSXAudioUi);
#ifdef SKIP_ASM
bool cSSXAudio::IsHalfpipeLocation(unsigned int location)
{
    return location >= kLOCATION_BHP1 && location <= kLOCATION_EHP3;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsRivalEvent__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::IsRivalEvent()
{
    cBE::getBE()->getInterface(kInt_Newrace);
    switch (cBENewRaceInterface_newRace.cGameEvent) {
    case kGAMEEVENT_RIVALTIME:
        return true;
    case kGAMEEVENT_RIVALPOINTS:
        return true;
    default:
        return false;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsRivalTimeEvent__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::IsRivalTimeEvent()
{
    cBE::getBE()->getInterface(kInt_Newrace);
    return cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_RIVALTIME;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsPeakChallengeEvent__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::IsPeakChallengeEvent()
{
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface_newRace.cGameEvent >= kGAMEEVENT_TIME_PEAK1) {
        if (cBENewRaceInterface_newRace.cGameEvent <= kGAMEEVENT_POINTS_PEAK3) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsPeakTimeEvent__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::IsPeakTimeEvent()
{
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface_newRace.cGameEvent >= kGAMEEVENT_TIME_PEAK1) {
        if (cBENewRaceInterface_newRace.cGameEvent <= kGAMEEVENT_TIME_PEAK3) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsPeakPointsEvent__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::IsPeakPointsEvent()
{
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface_newRace.cGameEvent >= kGAMEEVENT_POINTS_PEAK1) {
        if (cBENewRaceInterface_newRace.cGameEvent <= kGAMEEVENT_POINTS_PEAK3) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", PlayPendingDJLine__9cSSXAudio);
#ifdef SKIP_ASM
// The speech system calls it when nobody speaks: the first of the lines that wait, the most urgent ahead.
void cSSXAudio::PlayPendingDJLine()
{
    if (mPendingChoiceLine) {
        SpeakDJChoiceLine(0, 0);
        mPendingChoiceLine = 0;
    } else if (mPendingPeakLine8491) {
        SpeakDJLine8491();
        mPendingPeakLine8491 = 0;
    } else if (mPendingPeakLine8378) {
        SpeakDJLine8378();
        mPendingPeakLine8378 = 0;
    } else if (mPendingLine8492) {
        SpeakDJLine8492();
        mPendingLine8492 = 0;
    } else if (mPendingLocationLine) {
        SpeakDJLine8493();
        mPendingLocationLine = 0;
    } else if (mRiderRemarkPending) {
        SpeakScriptEventType0(0, 0);
        mRiderRemarkPending = 0;
    } else if (mSongAnnouncePending) {
        SpeakDJSongAnnouncement(mSongAnnounceNum);
        mSongAnnouncePending = 0;
    } else if (mPendingBetweenEventsLine) {
        SpeakDJBetweenEvents(0);
        mPendingBetweenEventsLine = 0;
    } else if (mPendingBetweenEventsLine2) {
        SpeakDJBetweenEvents(0);
        mPendingBetweenEventsLine2 = 0;
    } else if (mPendingBonusBetweenEventsLine) {
        SpeakDJBetweenEvents(1);
        mPendingBonusBetweenEventsLine = 0;
    } else if (mPendingLocationPartLine) {
        SpeakDJCurrentLocation(mPendingLocationPart);
        mPendingLocationPartLine = 0;
    } else if (mPendingLine8422) {
        SpeakDJLine8422();
        mPendingLine8422 = 0;
    }
    if (mPendingPlaceLine) {
        cRider* rider = cAudioInterface::getAI()->getRider(mPlaceLineRider);
        if (rider != 0) {
            SpeakPlace(rider);
        }
        mPendingPlaceLine = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", ClearPendingLines__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::ClearPendingLines()
{
    mPendingLine8422 = 0;
    mPendingPlaceLine = 0;
    mPendingBetweenEventsLine = 0;
    mPendingBetweenEventsLine2 = 0;
    mPendingBonusBetweenEventsLine = 0;
    mPendingLocationPartLine = 0;
    mPendingOtherLine = 0;
    mPendingChoiceLine = 0;
    mPendingPeakLine8378 = 0;
    mPendingLocationLine = 0;
    mSongAnnouncePending = 0;
    mPendingLine8492 = 0;
    mPendingPeakLine8491 = 0;
    mRiderRemarkPending = 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", ResetEventResult__9cSSXAudioi);
#ifdef SKIP_ASM
void cSSXAudio::ResetEventResult(int forgetLastLine)
{
    mEventResultPending = 0;
    mEventFinished = 0;
    mEventResultFrags = 0;
    mEventResultUberTricks = 0;
    mEventResultPlace = -1;
    mEventResultLocation = -1;
    if (forgetLastLine) {
        mLastEventResultLine = -1;
    }
    mLastTransportTrack = kMAX_LOCATIONS;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", RecordHeatResult__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::RecordHeatResult()
{
    if (SSXApp->GameModeMan->iHeatNum == cGameModeMan::kHeat1) {
        ResetEventResult(0);
    }
    int place = cGameModeMan::iRanking[0];
    cRider* rider = cAudioInterface::getAI()->getRider(0);
    int frags;
    if (IsRaceEvent()) {
        frags = rider->mMetrix->Totals.NumFrags;
    } else {
        frags = 0;
    }
    AddHeatResult(place, frags, rider->mMetrix->Totals.NumUberTricks, rider->mDidNotFinish ^ 1);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", AddHeatResult__9cSSXAudioiiii);
#ifdef SKIP_ASM
// Gathers what happened in an event's heats; after the last the DJ has something to say about it.
void cSSXAudio::AddHeatResult(int place, int frags, int uberTricks, int finished)
{
    cGameModeMan* gameModeMan = SSXApp->GameModeMan;
    if (gameModeMan->bIsLastHeat || gameModeMan->iNextHeat <= gameModeMan->iHeatNum) {
        mEventResultPending = 1;
        if (finished && gameModeMan->iHeatNum == cGameModeMan::kFinalHeat) {
            mEventFinished = 1;
        }
        mEventResultPlace = place;
        mEventResultLocation = CurrentLocation();
    }
    mEventResultFrags += frags;
    mEventResultUberTricks += uberTricks;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", HasTransportTrackChanged__9cSSXAudio);
#ifdef SKIP_ASM
// Whether the transport before this one left from somewhere else.
bool cSSXAudio::HasTransportTrackChanged()
{
    int location = NewRace()->getLocation()->locationID;
    if (location == mLastTransportTrack || mLastTransportTrack == kMAX_LOCATIONS) {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", SpeakDJEventResult__9cSSXAudio);
#ifdef SKIP_ASM
// The DJ on the player's last event: first place, five riders knocked down, or many uber tricks. If more than one is
// true, it is not the subject of last time, and otherwise chance. Without a result the line is about where the
// transport came from. Returns whether there is a line.
bool cSSXAudio::SpeakDJEventResult()
{
    if (mEventResultPending) {
        mEventResultPending = 0;
        int fits[3];
        for (int i = 0; i < 3; i++) {
            fits[i] = 0;
        }
        int numFits = 0;
        if (mEventFinished) {
            if (mEventResultPlace == 0) {
                fits[0] = 1;
                numFits = 1;
            }
            if (mEventResultFrags >= 5) {
                fits[1] = 1;
                numFits++;
            }
            int manyUberTricks;
            if (IsRaceLocation(mEventResultLocation)) {
                manyUberTricks = 27;
            } else if (IsSlopestyleLocation(mEventResultLocation)) {
                manyUberTricks = 27;
            } else {
                manyUberTricks = IsHalfpipeLocation(mEventResultLocation) ? 27 : 24;
            }
            if (mEventResultUberTricks >= manyUberTricks) {
                fits[2] = 1;
                numFits++;
            }
        }
        mEventFinished = 0;
        if (numFits == 0) {
            if (mInTransport) {
                if (mLastTransportTrack != kMAX_LOCATIONS) {
                    if (IsHubLocation(mLastTransportTrack)) {
                        SpeakDJBetweenEvents(0);
                        return true;
                    }
                    if (IsBackCountryLocation(mLastTransportTrack)) {
                        SpeakDJLine8425(mLastTransportTrack);
                        return true;
                    }
                    SpeakDJLocation(mLastTransportTrack);
                    return true;
                }
            }
            return false;
        }
        if (numFits >= 2) {
            if (mLastEventResultLine != -1 && fits[mLastEventResultLine]) {
                fits[mLastEventResultLine] = 0;
                numFits--;
            }
        }
        int pick = -1;
        int nth = ((unsigned int)SndRand() & 0x7FFF) * numFits / 0x7FFF + 1;
        while (nth > 0) {
            pick++;
            if (fits[pick]) {
                nth--;
            }
        }
        switch (pick) {
        case 0:
            SpeakDJWinner();
            break;
        case 1:
            SpeakDJFragsResult(mEventResultLocation);
            break;
        case 2:
            SpeakDJUberTricksResult(mEventResultLocation);
            break;
        }
        mLastEventResultLine = pick;
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", BeginScriptedDJLine__9cSSXAudio);
#ifdef SKIP_ASM
// For 30 seconds a script has the DJ: until then IsScriptedDJLinePlaying protects the line.
void cSSXAudio::BeginScriptedDJLine()
{
    mScriptedDJLine = 1;
    MONITOR_Create(30000, (tMonitorCallback)&cSSXAudio::EndScriptedDJLineCallback, 0, 0, 0, 0, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", IsScriptedDJLinePlaying__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::IsScriptedDJLinePlaying()
{
    if (mScriptedDJLine) {
        return IsCharacterSpeaking(kSpeaker_DJ) != 0;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", EndScriptedDJLineCallback__9cSSXAudio);
#ifdef SKIP_ASM
int cSSXAudio::EndScriptedDJLineCallback()
{
    mScriptedDJLine = 0;
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", ScheduleDJOpening__9cSSXAudio);
#ifdef SKIP_ASM
// The DJ opens an event of the career, unless the peak's introduction comes first.
void cSSXAudio::ScheduleDJOpening()
{
    cBE::getBE()->getInterface(kInt_Newrace);
    if (!mFirstTimeOnPeak && cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_WORLDCIRCUIT) {
        if (IsAtHub()) {
            SetLastMusicState(13);
            MONITOR_Create(2, (tMonitorCallback)&cSSXAudio::HandleMusicChangeEvent, 0, kDJCue_Station, 0, 0, 0);
        } else {
            MONITOR_Create(2, (tMonitorCallback)&cSSXAudio::HandleMusicChangeEvent, 0, kDJCue_Song,
                           GetCurrentSongSedValue(), 0, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", StopSpeechForPkTrans__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::StopSpeechForPkTrans()
{
    if (GetSongTag() == kSONGTAG_PkTrans) {
        PurgeInstance(0);
    }
}
#endif
