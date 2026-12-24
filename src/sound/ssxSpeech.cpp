#include "pc_hook.h"
#include "common.h"
#include "vu0.h"
#include "bx/math3d.h"
#include "be/beinterface.h"
#include "be/bedbprofile.h"
#include "main/gamemode.h"
#include "ealib/snd.h"
#include "sound/bankmonitor.h"
#include "sound/bankmanager.h"
#include "sound/streamsys.h"
#include "main/game.h"
#include "sound/ps2soundman.h"
#include "sound/crowdsys.h"
#include "sound/banksys.h"
#include "sound/ssxaudio.h"
#include "be/beintoption.h"
#include "be/beintnewrace.h"
#include "be/beintreward.h"
#include "scripter/ssxscriptengine.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "ai/airpredictor.h"
#include "ai/riderhandler.h"
#include "object/instancenode.h"
#include "be/be.h"
#include "be/beintaggression.h"
#include "be/beintplayer.h"
#include "replay/replay.h"
#include "bx/bx.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "ealib/spch.h"
#include "fe/ovstate.h"
#include "sound/audiointerface.h"
#include "fakematch.h"

#ifdef SKIP_ASM
class cBankMonitorInstance;
static inline void snd0018AddVoice(void* vself, int a, int b)
{
    cBankSys* self = (cBankSys*)vself;
    cBankManager& m = *self;
    cBankMonitor& s = m;
    m.mInst++;
    s.mCurrent[m.mInst] = m.mDefault;
    m.mPosition[m.mInst] = 0;
    s.mPosStatic[m.mInst] = 0;
    s.mBaseVol[m.mInst] = s.mCurrent[m.mInst].vol;
    s.mVolControl[m.mInst] = 0;
    s.mCallback[m.mInst] = 0;
    s.mPtr[m.mInst] = 0;
    s.mViewport[m.mInst] = 0;
    s.mVanish[m.mInst] = 0;
    s.mRadius[m.mInst] = 0;
    s.mDelay[m.mInst].mCount = 0;
    s.mDelay[m.mInst].mTime = 100;
    s.mDelay[m.mInst].mFeedback = 90;
    s.mDelay[m.mInst].mLevel = 50;
    s.mExternalVol[m.mInst] = 0;
    s.mTwoPlayerPan[m.mInst] = 0;
    s.mTwoPlayerSide[m.mInst] = 0;
    s.mMapToMaxVol[m.mInst] = 0x7F;
    s.mCloseOnEnd[m.mInst] = 1;
    self->mBank[self->mInst] = a;
    self->mPatch[self->mInst] = b;
}

extern "C" int cSSXAudio_ReplayMode(void* self);
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void SNDSYS_entercritical();
extern "C" void SNDSYS_leavecritical();
extern "C" void cSSXAudio_SpeakBigAir(cSSXAudio* self, cRider* rider);
// The shared cBankManager reached through cSSXAudio's cStreamSys (cMusicSys's virtual-base pointer at 0x118, then
// cStreamSys's own, on the PS2), as the play-option setters after SFX_Begin reach it.
static inline cBankManager& streamBankManager(cSSXAudio& audio)
{
    cStreamSys& streamSys = audio;
    return streamSys;
}

extern "C" int* cBENewRaceInterface_getLocation(void*);
extern "C" void cSSXAudio_SpeakArcadeResult(cSSXAudio* self, cRider* obj, int flags);
extern "C" bool cSSXAudio_IsRivalTimeEvent(cSSXAudio* self);
extern "C" void cSSXAudio_SpeakOvertake(void* self, void* a, void* b);
extern "C" void cSSXAudio_SpeakArcadeUberMilestone(cSSXAudio* self, cRider* obj, int ev);
extern "C" void cSSXAudio_StartDJIntro(cSSXAudio* self);
extern "C" void cSSXAudio_SpeakPALine8387(cSSXAudio* self);
extern "C" bool cSSXAudio_IsRaceEvent(void* self);
extern "C" int cSSXAudio_IsSlopestyleEvent(cSSXAudio* self);
extern "C" void cSSXAudio_SpeakArcadeMultiplier(cSSXAudio* self, cRider* obj, int n);
extern "C" void* cAudioInterface_getAI();
extern "C" void* cBE_getBE();
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_OpenSpeechLanguage);
#ifdef SKIP_ASM
extern "C" int cSSXAudio_GetSpeechLanguage(cSSXAudio* self);
extern "C" void cSpeechSys_CreateInstance(void* self, int a, int b, char* name, float* volumeControl, int d, int e);
extern "C" void FILESYS_addbigsync(const char* name, int a, int b, void** h);
extern "C" void FILESYS_delbigsync(void* h, int a);

static inline void sndStreamLoad(const char* name, void** h)
{
    if (BXFILE_exists(name)) {
        FILESYS_addbigsync(name, 0, 100, h);
    }
}

/**
 * Opens the speech .big file of the language chosen in the options, and optionally restarts the speech system on it.
 *
 * Takes the language from cSSXAudio_GetSpeechLanguage and returns when it equals mSpeechLanguage (the language already open). With
 * @p restart set it first calls cSpeechSys_Shutdown on the speech system (SpeechSys, frees its bank buffer). The open stream
 * in mLanguageBigFile is closed (FILESYS_delbigsync(h, 100)), then "data/audio/french.big" (kSPEECHLANG_French),
 * "german.big" (kSPEECHLANG_German), "spanish.big" (kSPEECHLANG_Spanish) or "english.big" (otherwise) is opened into
 * mLanguageBigFile through FILESYS_addbigsync when BXFILE_exists finds it, and the language is recorded in
 * mSpeechLanguage. With @p restart set it then re-initialises the speech system (SPCH_Init) and starts speech instance
 * 0 on "CHAR" with the Character volume control cSSXAudio_GetCurrAppliedVolumePtr(self, 4, 0) (cSpeechSys_CreateInstance).
 *
 * @param restart  nonzero when the speech system is already running (the options screen); 0 from the constructor
 */
void cSSXAudio::OpenSpeechLanguage(int restart)
{
    int mode = GetSpeechLanguage();
    if (mode == mSpeechLanguage) {
        return;
    }
    if (restart) {
        cSpeechSys::Shutdown();
    }
    void** streamHandle = (void**)(&mLanguageBigFile);
    if (*streamHandle) {
        FILESYS_delbigsync(*streamHandle, 100);
    }
    if (mode == kSPEECHLANG_French) {
        sndStreamLoad("data/audio/french.big", streamHandle);
    } else if (mode == kSPEECHLANG_German) {
        sndStreamLoad("data/audio/german.big", streamHandle);
    } else if (mode == kSPEECHLANG_Spanish) {
        sndStreamLoad("data/audio/spanish.big", streamHandle);
    } else {
        sndStreamLoad("data/audio/english.big", streamHandle);
    }
    mSpeechLanguage = mode;
    if (restart) {
        SPCH_Init(static_cast<cSpeechSys*>(this));
        cSpeechSys_CreateInstance(static_cast<cSpeechSys*>(this), 0, 0, "CHAR",
                (float*)GetCurrAppliedVolumePtr(4, 0), 1, -1);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_GetSpeechVolumeIdentifier);
#ifdef SKIP_ASM
/**
 * Classifies a speech file by its name for speech instance 0, records the class in mSpeechVolumeID and returns it.
 *
 * Names starting "DJ_" give 2 (the DJ volume control) in game and 11 in the front end, "PA_" gives 3 (PA), "Arcade"
 * gives 10 (ArcadeSpeech) and anything else 4 (Character). Other instances return -1, as the cSpeechSys base does. It
 * fills slot 2 of cSSXAudio's cSpeechSys vtable (cSSXAudio_cSpeechSys_vtbl), where cSpeechSys has
 * cSpeechSys_GetSpeechVolumeIdentifier; cSSXAudio_UpdateSpeechVolume maps the class to a volume.
 *
 * @param instanceIndex  the speech instance (0 is the only one handled)
 * @param name  the speech file name
 * @return the volume class, or -1
 */
int cSSXAudio::GetSpeechVolumeIdentifier(int instanceIndex, char* name)
{
    if (instanceIndex == 0) {
        if (name[0] == 'D' && name[1] == 'J' && name[2] == '_') {
            if (cAudioInterface_isInGame() != 0) {
                mSpeechVolumeID = 2;
            } else {
                mSpeechVolumeID = 11;
            }
        } else if (name[0] == 'P' && name[1] == 'A' && name[2] == '_') {
            mSpeechVolumeID = 3;
        } else if (name[0] == 'A' && name[1] == 'r' && name[2] == 'c' && name[3] == 'a' && name[4] == 'd' && name[5] == 'e') {
            mSpeechVolumeID = 10;
        } else {
            mSpeechVolumeID = 4;
        }
        return mSpeechVolumeID;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_UpdateSpeechVolume);
#ifdef SKIP_ASM
/**
 * Returns the volume control a speech of a given class plays at, for speech instance 0 (0 for other instances).
 *
 * keVolumeControl_DJ also ducks stream 0 to 0.65 over about a second (cSSXAudio_DuckToStream(self, 0, 0.9999, 0.65)).
 * kFrontEndDJVolumeClass (a DJ line in the front end) returns &mFrontEndDJVolume, a fixed 1.0; every other class
 * returns cSSXAudio_GetCurrAppliedVolumePtr(self, type, a3), the applied volume of that control (per character for
 * keVolumeControl_Character). It fills slot 3 of cSSXAudio's cSpeechSys vtable (cSSXAudio_cSpeechSys_vtbl), where cSpeechSys has
 * cSpeechSys_UpdateSpeechVolume (which returns 0).
 *
 * @param instanceIndex  the speech instance (0 is the only one handled)
 * @param type  the volume class from cSSXAudio_GetSpeechVolumeIdentifier
 * @param charIndex  the character index passed on to cSSXAudio_GetCurrAppliedVolumePtr
 * @return a pointer to the volume (float), or 0
 */
float* cSSXAudio::UpdateSpeechVolume(int instanceIndex, int type, int charIndex)
{
    if (instanceIndex == 0) {
        if (type == keVolumeControl_DJ) {
            DuckToStream(0, 0.9999025f, 0.6499994f);
        }
        if (type == kFrontEndDJVolumeClass) {
            return &mFrontEndDJVolume;
        }
        return GetCurrAppliedVolumePtr(type, charIndex);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_GetLastSpeechVolumeID);
#ifdef SKIP_ASM
/**
 * Returns the speech volume class last recorded for speech instance 0 (mSpeechVolumeID, set by
 * cSSXAudio_GetSpeechVolumeIdentifier), else -1.
 *
 * cSSXAudio_ApplyRMSData reads it to pick the RMS duck level.
 *
 * @param instanceIndex  the speech instance
 * @return the class (2 DJ, 3 PA, 4 Character, 10 ArcadeSpeech, 11 front-end DJ), or -1 for other instances
 */
int cSSXAudio::GetLastSpeechVolumeID(int instanceIndex)
{
    if (instanceIndex == 0) {
        return mSpeechVolumeID;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsCharacterSpeechOn);
#ifdef SKIP_ASM
/**
 * Tells whether character speech is audible: the set volume of control 4 (Character) is not 0.
 *
 * Every character speech event (cSSXAudio_PlayGrunt, cSSXAudio_SpeakBigAir .. cSSXAudio_SpeakCustomize) checks it first.
 *
 * @return true when the Character volume (cSSXAudio_GetCurrSetVolume(self, 4)) is nonzero, else false
 */
bool cSSXAudio::IsCharacterSpeechOn()
{
    if (GetCurrSetVolume(keVolumeControl_Character) == 0.0f) {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsDJSpeechOn);
#ifdef SKIP_ASM
/**
 * Tells whether DJ speech may play: not replaying and the set volume of control 2 (DJ) is not 0.
 *
 * The DJ speech events cSSXAudio_SpeakDJLine8392 .. cSSXAudio_SpeakDJUberTricksResult check it first.
 *
 * @return true when allowed, else false
 */
bool cSSXAudio::IsDJSpeechOn()
{
    if (ReplayMode() != 0) {
        return false;
    }
    if (GetCurrSetVolume(keVolumeControl_DJ) == 0.0f) {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsPASpeechOn);
#ifdef SKIP_ASM
/**
 * Tells whether PA speech is audible: the set volume of control 3 (PA) is not 0.
 *
 * The PA speech events cSSXAudio_SpeakPAEventStart .. cSSXAudio_SpeakPALine8379 check it first.
 *
 * @return true when the PA volume (cSSXAudio_GetCurrSetVolume(self, 3)) is nonzero, else false
 */
bool cSSXAudio::IsPASpeechOn()
{
    if (GetCurrSetVolume(keVolumeControl_PA) == 0.0f) {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsArcadeSpeechOn);
#ifdef SKIP_ASM
/**
 * Tells whether arcade speech is audible: the set volume of control 10 (ArcadeSpeech) is not 0.
 *
 * The arcade announcer events cSSXAudio_SpeakArcadeBoost .. cSSXAudio_SpeakArcadeMultiplier check it first.
 *
 * @return true when the ArcadeSpeech volume (cSSXAudio_GetCurrSetVolume(self, 10)) is nonzero, else false
 */
bool cSSXAudio::IsArcadeSpeechOn()
{
    if (GetCurrSetVolume(keVolumeControl_ArcadeSpeech) == 0.0f) {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_GetSpeechLanguage);
#ifdef SKIP_ASM
// cBEOptionInterface_mOption as this function reads it (a tBEOptionDB, be/beintoption.h; reading its iLanguage
// bit-field directly changes the switch's code). bitFieldWord (name ours) is that struct's first word of bit-fields.
struct sSsOpts9F198 {
    unsigned int bitFieldWord;
    int data[0x288 / 4 - 1];
};
extern sSsOpts9F198 cBEOptionInterface_mOption_ss9F198 __asm__("cBEOptionInterface_mOption");

/**
 * Returns the speech language chosen in the options as a bit (eSpeechLanguageBit): 1 English, 2 French, 4 German,
 * 8 Spanish.
 *
 * Reads bits 22..24 of the first word of cBEOptionInterface_mOption (after cBE_getInterface(kind 4)), an
 * eOptionSpeechLanguage: kOPTLANG_English .. kOPTLANG_Spanish give kSPEECHLANG_English .. kSPEECHLANG_Spanish, anything
 * else kSPEECHLANG_English.
 *
 * @return the language bit
 */
int cSSXAudio::GetSpeechLanguage()
{
    cBE::getBE()->getInterface(4);
    sSsOpts9F198 optionCopy = cBEOptionInterface_mOption_ss9F198;
    unsigned languageIndex = optionCopy.bitFieldWord >> 22;
    languageIndex &= 7;
    switch (languageIndex) {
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
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_GetCharacterSpeechBit);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Returns the speech-filter bit of a character identity, or 0 for a cheat identity.
 *
 * With @p flag 0 the identities (eBECharacters) map to kCHAR_ELISE 0x1, kCHAR_MAC 0x2, kCHAR_MOBY 0x4, kCHAR_PSYMON
 * 0x8, kCHAR_KAORI 0x10, kCHAR_ZOE 0x20, kCHAR_NATE 0x40, kCHAR_VIGGO 0x80, kCHAR_GRIFF 0x100 and kCHAR_ALLEGRA 0x200
 * (cSSXAudio_LoadGruntBanks's grunt banks agree); other identities and a nonzero @p flag give 0.
 *
 * @param idx  the character identity (cRider_getIdentity)
 * @param flag  the cheat identity (cRider_getCheatIdentity); nonzero gives 0
 * @return the character's bit, or 0
 */
int cSSXAudio::GetCharacterSpeechBit(unsigned int idx, int flag)
{
    if (flag == 0) {
        switch (idx) {
        case kCHAR_ELISE: return 1;
        case kCHAR_MAC: return 2;
        case kCHAR_MOBY: return 4;
        case kCHAR_PSYMON: return 8;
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

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_GetRiderSpeechBit);
#ifdef SKIP_ASM
extern "C" int cRider_getIdentity(void*);

/**
 * Returns a rider's speech-filter bit: GetCharacterSpeechBit of its identity and cheat identity.
 *
 * Its only argument is the rider; the character speech events pass it.
 *
 * @param rider  the rider
 * @return the rider's speech bit, or 0 for a cheat identity
 */
int cSSXAudio::GetRiderSpeechBit(cRider* rider)
{
    int identity = rider->getIdentity();
    return GetCharacterSpeechBit(identity, rider->getCheatIdentity());
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_GetGruntCharacter);
#ifdef SKIP_ASM
/**
 * Returns the character whose grunt bank a rider uses.
 *
 * Without a cheat identity it is the rider's identity (cRider_getIdentity); cheat identities 14, 16 and 21 use 6 (eli)
 * and all other cheat identities 7 (nat).
 *
 * @param obj  the rider (cRider)
 * @return the character identity for the grunt bank
 */
int cSSXAudio::GetGruntCharacter(cRider* obj)
{
    switch (obj->getCheatIdentity()) {
    case 0:
        return obj->getIdentity();
    case 14:
    case 16:
    case 21:
        return 6;
    default:
        return 7;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_LoadGruntBanks);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int sprintf(char* buf, const char* fmt, ...);

/**
 * Loads the grunt banks: rider 0's character into bank slot 14 and the shared AI grunts into slot 15.
 *
 * Picks "data/audio/GRNT_<char>.bnk" from cSSXAudio_GetGruntCharacter for the cAI's rider 0 (eli, mac, mob, psy, kao, zoe, vig, nat,
 * grf or ari, "GRNT_none.bnk" for anything else) and "data/audio/GRNT_AI.bnk", and loads them with cBankManager_BANK_SyncLoad on the
 * cBankManager (synchronous, slot 14 and 15). cSSXAudio_InGameLoad calls it.
 */
void cSSXAudio::LoadGruntBanks()
{
    char buf[64];
    switch (GetGruntCharacter(((cAI*)cAudioInterface_getAI())->Riders[0])) {
    case kCHAR_ELISE: sprintf(buf, "%s%s", "data/audio/", "GRNT_eli.bnk"); break;
    case kCHAR_MAC: sprintf(buf, "%s%s", "data/audio/", "GRNT_mac.bnk"); break;
    case kCHAR_MOBY: sprintf(buf, "%s%s", "data/audio/", "GRNT_mob.bnk"); break;
    case kCHAR_PSYMON: sprintf(buf, "%s%s", "data/audio/", "GRNT_psy.bnk"); break;
    case kCHAR_KAORI: sprintf(buf, "%s%s", "data/audio/", "GRNT_kao.bnk"); break;
    case kCHAR_ZOE: sprintf(buf, "%s%s", "data/audio/", "GRNT_zoe.bnk"); break;
    case kCHAR_VIGGO: sprintf(buf, "%s%s", "data/audio/", "GRNT_vig.bnk"); break;
    case kCHAR_NATE: sprintf(buf, "%s%s", "data/audio/", "GRNT_nat.bnk"); break;
    case kCHAR_GRIFF: sprintf(buf, "%s%s", "data/audio/", "GRNT_grf.bnk"); break;
    case kCHAR_ALLEGRA: sprintf(buf, "%s%s", "data/audio/", "GRNT_ari.bnk"); break;
    default: sprintf(buf, "%s%s", "data/audio/", "GRNT_none.bnk"); break;
    }
    streamBankManager(*this).BANK_SyncLoad(0xE, buf, 0);
    sprintf(buf, "%s%s", "data/audio/", "GRNT_AI.bnk");
    streamBankManager(*this).BANK_SyncLoad(0xF, buf, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_UnloadGruntBanks);
#ifdef SKIP_ASM
/**
 * Unloads the grunt banks in bank slots 14 and 15 (cBankManager_BANK_UnLoad); cSSXAudio_InGamePurge calls it.
 */
void cSSXAudio::UnloadGruntBanks()
{
    streamBankManager(*this).BANK_UnLoad(0xE);
    streamBankManager(*this).BANK_UnLoad(0xF);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_GetGruntBank);
#ifdef SKIP_ASM
/**
 * Returns the bank slot of a rider's grunts: 14 (its own character bank) for rider 0, 15 (the AI grunts) otherwise.
 *
 * Tests the rider's AI index (cRider vtable slot 7). cSSXAudio_PlayGrunt uses it.
 *
 * @param obj  the rider (cRider)
 * @return 14 or 15
 */
int cSSXAudio::GetGruntBank(cRider* obj)
{
    if (obj->getAIIndex() == 0) {
        return 0xE;
    }
    return 0xF;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_PlayGrunt);
#ifdef SKIP_ASM
extern "C" bool cSSXAudio_IsCharacterSpeaking(cSSXAudio* self, int id);
extern "C" bool cSSXAudio_StopCharacterSpeech(cSSXAudio* self, int id);

/**
 * Plays a rider's grunt as a positional voice and records it in the play history (event 3).
 *
 * Skipped when speech is off, during a replay, after the rider has finished, or while another grunt plays; a
 * computer rider needs @p allowAI, or cSSXAudio_IsCharacterSpeaking() to allow it. The sample depends on the character and the
 * length (character kind 14 picks randomly for keCharGruntLength_Long and keCharGruntLength_Short, or cycles for other
 * lengths); local humans get a shorter range.
 *
 * @param vrider  the rider
 * @param length  grunt length (eCharGruntLength)
 * @param allowAI  nonzero to allow computer riders (On Tour allowAI)
 */
void cSSXAudio::PlayGrunt(cRider* vrider, eCharGruntLength length, bool allowAI)
{
    cSSXAudio* self = this;
    cRider* rider = (cRider*)vrider;
    if (self->IsCharacterSpeechOn() == 0) return;
    if (self->ReplayMode() != 0) return;
    int ok = rider->mIsHuman != 0 && rider->mIsLocal != 0;
    if (!ok && allowAI == 0) {
        if (self->IsCharacterSpeaking(rider->getIdentity()) != 0) return;
    }
    int past = rider->mFinishTime >= 0.0f;
    if (past) return;
    if (self->PlayHistoryExists(3, 0) != 0) return;
    self->StopCharacterSpeech(rider->getIdentity());
    int kind = self->GetGruntBank(rider);
    int prio;
    if (kind == 0xE) {
        if (length == keCharGruntLength_Long) {
            prio = ((unsigned int)SndRand() & 0x7FFF)
                   * 3 / 0x7FFF;
        } else if (length == keCharGruntLength_Short) {
            prio = ((unsigned int)SndRand() & 0x7FFF)
                   * 3 / 0x7FFF + 3;
        } else {
            prio = self->mGruntPatchCycle;
            self->mGruntPatchCycle = prio + 1;
            if (prio + 1 >= 6) {
                self->mGruntPatchCycle = 0;
            }
        }
    } else if (length == keCharGruntLength_Long) {
        prio = self->GetGruntCharacter(rider) * 2 + 1;
    } else {
        prio = self->GetGruntCharacter(rider) * 2;
    }
    int flag = 0;
    int ok2 = rider->mIsHuman != 0 && rider->mIsLocal != 0;
    if (ok2) {
        cBE::getBE()->getInterface(0);
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
            flag = cSSXAudio_ReplayMode(self) == 0;
        }
    }
    int vol = self->GetGruntVol(rider);
    snd0018AddVoice(self, kind, prio);
    cBankManager& curVoiceMgr = *self;
    cBankMonitor& curVoiceSub = curVoiceMgr;
    curVoiceSub.mBaseVol[curVoiceMgr.mInst] = vol;
    curVoiceSub.mCurrent[curVoiceMgr.mInst].vol =
        (curVoiceSub.mBaseVol[curVoiceSub.mInst] < 0x7F && curVoiceSub.mBaseVol[curVoiceSub.mInst] < 0)
            ? 0
            : (curVoiceSub.mBaseVol[curVoiceSub.mInst] < 0x7F
                   ? (unsigned char)curVoiceSub.mBaseVol[curVoiceSub.mInst]
                   : 0x7F);
    {
        cStreamSys& pq = *self;
        int closestCamera = self->GetClosestCamera1(rider);
        pq.mViewport[pq.mInst] = closestCamera;
    }
    {
        cStreamSys& pp = *self;
        float* volumePtr = (float*)self->GetCurrAppliedVolumePtr(4, rider->getIdentity());
        pp.mVolControl[pp.mInst] = volumePtr;
    }
    int ok3 = rider->mIsHuman != 0 && rider->mIsLocal != 0;
    if (ok3) {
        OPTS_Radius(29.997713f, -1.0f);
    } else {
        OPTS_Radius(100.0f, -1.0f);
    }
    {
        cStreamSys& pt = *self;
        t4Vector* pos = rider->getPosition();
        pt.mPosition[pt.mInst] = pos;
    }
    if (flag) {
        mTwoPlayerPan[mInst] = 1;
        mTwoPlayerSide[mInst] = rider->mViewIndex;
    }
    int sfxHandle = ((cBankSys*)self)->SFX_End();
    self->PlayHistoryAdd((void*)3, sfxHandle,
                             mCounter + 50, 0, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakBigAir);
#ifdef SKIP_ASM
extern "C" int cSSXAudio_IsInBackCountry(cSSXAudio* self);
extern "C" int cSSXAudio_GetLocationPeakBit(cSSXAudio* self, unsigned int a1);
extern "C" int cSpeechSys_AddRequest(void* self, int a, int b, cRider* rider, int d, int e, int refresh, float f);
extern "C" void* SPCH_makeKey(int a, int b, int c);
// PORT: SPCH_postRequestHook is called with 4 args here (the unit's later declaration has 3).
extern void (*SPCH_postRequestHook_4)(void*, int, int, int) __asm__("SPCH_postRequestHook");


/**
 * Requests a rider's big-air speech line when its predicted air time is at least about 4 seconds.
 *
 * Needs the Character volume on (cSSXAudio_IsCharacterSpeechOn), a location outside the back-country 14..16 (cSSXAudio_IsInBackCountry), no replay,
 * a rider not past the finish line, the air predictor's +0x98 (mAirPredictor) of at least 4.000256, and for a computer
 * or non-local rider that it is the focus rider. Then speech instance 0 must be ready (cSpeechSys_CanTakeSpeech) and the rider
 * within 30 units of a camera (cSSXAudio::speechCameraRange). Speech 8324, 8323 or 8337 (peak 1, 2 or 3 of the
 * location, from cSSXAudio_GetLocationPeakBit) is requested for the rider on speech instance 0
 * (cSpeechSys_AddRequest); when queued, the speech hook SPCH_postRequestHook gets its packed id (SPCH_makeKey(1, 0,
 * id)), 2 arguments, the rider's speech bit (cSSXAudio_GetRiderSpeechBit) and 3.
 * cSSXAudio_LiftWithAirTime calls it.
 *
 * @param rider  the rider
 */
void cSSXAudio::SpeakBigAir(cRider* rider)
{
    if (IsCharacterSpeechOn() == 0) return;
    if (IsInBackCountry() != 0) return;
    if (ReplayMode() != 0) return;
    int pos = rider->mFinishTime >= 0.0f;
    if (pos) return;
    if (rider->mAirPredictor->TotalAirTime < 4.000256f) return;
    int chk = 0;
    if (rider->isComputer() != 0 || rider->mIsLocal == 0) chk = 1;
    if (chk && GetFocusRider(-1) != rider) return;
    float finishTime = rider->mFinishTime;
    float zero = 0.0f;
    int pos2 = finishTime >= zero;
    if (pos2) return;
    cSpeechSys* snd = this;
    if (snd->CanTakeSpeech(0) == 0) return;
    int speakerBit = GetRiderSpeechBit(rider);
    if (CameraInRange(*rider->getPosition(), cSSXAudio::speechCameraRange) < 0) return;
    int sel = GetLocationPeakBit(*cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)));
    if (sel == kPEAKBIT_Peak1) {
        if (snd->AddRequest(0, 8324, rider, rider->getIdentity(), 0, 0, zero) != 0) {
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8324), 2, speakerBit, 3);
        }
    } else if (sel == kPEAKBIT_Peak2) {
        if (snd->AddRequest(0, 8323, rider, rider->getIdentity(), 0, 0, zero) != 0) {
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8323), 2, speakerBit, 3);
        }
    } else {
        if (snd->AddRequest(0, 8337, rider, rider->getIdentity(), 0, 0, zero) != 0) {
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8337), 2, speakerBit, 3);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakCheer);
#ifdef SKIP_ASM
extern void (*SPCH_postRequestHook_view)(void*, int, int) __asm__("SPCH_postRequestHook");


/**
 * Requests a rider's positive-reaction speech line (a cheer), the stronger set when @p alt is set.
 *
 * Needs the Character volume on (cSSXAudio_IsCharacterSpeechOn), no replay, a rider not past the finish line, and for a computer or
 * non-local rider that it is the focus rider; the rider must be within 30 units of a camera. By the location's peak
 * (cSSXAudio_GetLocationPeakBit: 1, 2, other) it requests speech 8336/8347/8349 with @p alt set, else 8322/8346/8348, for the rider on
 * speech instance 0 (cSpeechSys_AddRequest) and, when queued, passes the packed id and the rider's speech bit (cSSXAudio_GetRiderSpeechBit)
 * to the speech hook SPCH_postRequestHook. cRider_checkForReaction calls it for reaction types 1 (alt 0) and 2 (alt 1).
 *
 * @param rider  the rider (cRider)
 * @param alt  nonzero for the uber reaction (type 2)
 */
void cSSXAudio::SpeakCheer(cRider* rider, int alt)
{
    if (IsCharacterSpeechOn() == 0) return;
    if (ReplayMode() != 0) return;
    int pos = rider->mFinishTime >= 0.0f;
    if (pos) return;
    int chk = 0;
    if (rider->isComputer() != 0 || rider->mIsLocal == 0) chk = 1;
    if (chk && GetFocusRider(-1) != rider) return;
    int speakerBit = GetRiderSpeechBit(rider);
    if (CameraInRange(*rider->getPosition(), cSSXAudio::speechCameraRange) < 0) return;
    if (alt != 0) {
        int sel = GetLocationPeakBit(
                *cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)));
        if (sel == kPEAKBIT_Peak1) {
            if (AddRequest(0, 8336, rider, rider->getIdentity(), 0, 0, 0.0f) != 0) {
                SPCH_postRequestHook_view(SPCH_makeKey(1, 0, 8336), 1, speakerBit);
            }
        } else if (sel == kPEAKBIT_Peak2) {
            if (AddRequest(0, 8347, rider, rider->getIdentity(), 0, 0, 0.0f) != 0) {
                SPCH_postRequestHook_view(SPCH_makeKey(1, 0, 8347), 1, speakerBit);
            }
        } else {
            if (AddRequest(0, 8349, rider, rider->getIdentity(), 0, 0, 0.0f) != 0) {
                SPCH_postRequestHook_view(SPCH_makeKey(1, 0, 8349), 1, speakerBit);
            }
        }
    } else {
        int sel = GetLocationPeakBit(
                *cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)));
        if (sel == kPEAKBIT_Peak1) {
            if (AddRequest(0, 8322, rider, rider->getIdentity(), 0, 0, 0.0f) != 0) {
                SPCH_postRequestHook_view(SPCH_makeKey(1, 0, 8322), 1, speakerBit);
            }
        } else if (sel == kPEAKBIT_Peak2) {
            if (AddRequest(0, 8346, rider, rider->getIdentity(), 0, 0, 0.0f) != 0) {
                SPCH_postRequestHook_view(SPCH_makeKey(1, 0, 8346), 1, speakerBit);
            }
        } else {
            if (AddRequest(0, 8348, rider, rider->getIdentity(), 0, 0, 0.0f) != 0) {
                SPCH_postRequestHook_view(SPCH_makeKey(1, 0, 8348), 1, speakerBit);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakWipeout);
#ifdef SKIP_ASM
extern "C" int cSSXAudio_IsAtHub(cSSXAudio* self);
extern "C" bool cSSXAudio_IsFreeride(cSSXAudio* self);
// PORT: SPCH_postRequestHook is called with 4 args here (the unit's later declaration has 3).


/**
 * Requests a rider's wipeout speech line.
 *
 * Needs the Character volume on (cSSXAudio_IsCharacterSpeechOn), no replay, a rider not past the finish line, for a computer or
 * non-local rider that it is the focus rider, speech instance 0 ready (cSpeechSys_CanTakeSpeech) and the rider within 30 units of
 * a camera. By the location's peak (cSSXAudio_GetLocationPeakBit: 1, 2, other) it requests speech 8328, 8352 or 8353 for the rider
 * and, when queued, passes the packed id, the rider's speech bit and a mode to the speech hook SPCH_postRequestHook: 1 at the
 * locations 17..21 (cSSXAudio_IsAtHub) or in game mode 4 (cSSXAudio_IsFreeride), else 3. cWipeoutControl_loseFocus calls it.
 *
 * @param rider  the rider (cRider)
 */
void cSSXAudio::SpeakWipeout(cRider* rider)
{
    if (IsCharacterSpeechOn() == 0) return;
    if (ReplayMode() != 0) return;
    int pos = rider->mFinishTime >= 0.0f;
    if (pos) return;
    int chk = 0;
    if (rider->isComputer() != 0 || rider->mIsLocal == 0) chk = 1;
    if (chk && GetFocusRider(-1) != rider) return;
    if (CanTakeSpeech(0) == 0) return;
    int speakerBit = GetRiderSpeechBit(rider);
    int mode;
    if (IsAtHub() != 0 || IsFreeride() != 0) {
        mode = 1;
    } else {
        mode = 3;
    }
    if (CameraInRange(*rider->getPosition(), cSSXAudio::speechCameraRange) < 0) return;
    int sel = GetLocationPeakBit(*cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)));
    if (sel == kPEAKBIT_Peak1) {
        if (AddRequest(0, 8328, rider, rider->getIdentity(), 0, 0, 0.0f) != 0) {
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8328), 2, speakerBit, mode);
        }
    } else if (sel == kPEAKBIT_Peak2) {
        if (AddRequest(0, 8352, rider, rider->getIdentity(), 0, 0, 0.0f) != 0) {
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8352), 2, speakerBit, mode);
        }
    } else {
        if (AddRequest(0, 8353, rider, rider->getIdentity(), 0, 0, 0.0f) != 0) {
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8353), 2, speakerBit, mode);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakOvertake);
#ifdef SKIP_ASM
// cSpeechSys::AddRequest (sound/speechsys.h) takes the float last; the retail code here sets it up before the integer
// arguments, which this float-fifth order reproduces (on the PS2 it travels in $f12 wherever it sits). The host calls
// the member with the arguments in its order.
#ifdef HOST
static inline int cSpeechSys_AddRequest_f(cSpeechSys* self, int instIndex, int requestId, cRider* object, int identity,
        float requestValue, void (*callback)(int), int refresh)
{
    return self->AddRequest(instIndex, requestId, object, identity, callback, refresh, requestValue);
}
#else
int cSpeechSys_AddRequest_f(void* self, int a, int b, cRider* rider, int d, float f, int e,
        int refresh) __asm__("cSpeechSys_AddRequest");
#endif /* HOST */
// PORT: SPCH_postRequestHook is called with 4 and 5 args here (the unit's later declaration has 3).
extern void (*SPCH_postRequestHook_5)(void*, int, int, int, int) __asm__("SPCH_postRequestHook");
static inline int sndA30Mode0560(int m)
{
    return ScriptEngine->mPlayingNISList == m;
}



/**
 * Requests the speech of two riders when one overtakes the other fast enough: a taunt and a reply.
 *
 * Needs the Character volume on, no NIS playing (ScriptEngine->mPlayingNISList == 2), no replay, no cheat identity on
 * either rider, at least 600 AI ticks since mGruntCycle, neither rider past the finish line, and one of them the focus
 * rider or a local human. Speech instance 0 must be ready, @p passer within 30 units of a camera and @p passed in the same camera
 * range. The closing speed is @p passer's velocity minus @p passed's velocity along @p passed's heading (the angle at +0x4CC,
 * fSinCos); it must lie between 670.56 and 1788.16 (15 and 40 mph in cm/s), and from 1341.12 (30 mph) the mode is 2,
 * else 1. With the relation cSSXAudio_GetRiderRelation == 2, speech 8321 is requested for @p passer and 8319 for @p passed; with 0 or 1, 8320
 * for @p passer (its event also gets @p passed's character bit cSSXAudio_GetRiderSubjectBit ORed with 0x1000) and 8317 for @p passed. Each queued
 * request goes to the speech hook SPCH_postRequestHook with the speaker's bit and the mode.
 *
 * @param passer  the rider that passes
 * @param passed  the rider being passed
 */
void cSSXAudio::SpeakOvertake(cRider* passer, cRider* passed)
{
    if (IsCharacterSpeechOn() == 0) return;
    if (!sndA30Mode0560(2)) return;
    if (ReplayMode() != 0) return;
    if (passer->getCheatIdentity() != 0) return;
    if (passed->getCheatIdentity() != 0) return;
    if (cAudioInterface_getGame()->AI->AITick - mGruntCycle < 600) return;
    int posA = passer->mFinishTime >= 0.0f;
    if (posA) return;
    int posB = passed->mFinishTime >= 0.0f;
    if (posB) return;
    int chkA = 0;
    if (passer->isComputer() != 0 || passer->mIsLocal == 0) chkA = 1;
    int chkB = 0;
    if (passed->isComputer() != 0 || passed->mIsLocal == 0) chkB = 1;
    void* pl = GetFocusRider(-1);
    if (chkA && chkB && passer != pl && passed != pl) return;
    cSpeechSys* snd = this;
    if (snd->CanTakeSpeech(0) == 0) return;
    int okA = CameraInRange(*passer->getPosition(), cSSXAudio::speechCameraRange);
    if (okA < 0) return;
    int okB = CameraInRange(*passed->getPosition(), cSSXAudio::speechCameraRange);
    if (okA != okB) return;
    float headingSin, headingCos;
    fSinCos(&headingSin, &headingCos, passed->PathHeading);
    t4Vector headingDir;
    headingDir.x = headingCos;
    headingDir.y = headingSin;
    headingDir.z = 0;
    headingDir.w = 0;
    float closingSpeed = Vec4Dot(headingDir, *passer->getVelocity());
    closingSpeed -= Vec4Dot(headingDir, *passed->getVelocity());
    if (!(closingSpeed > 670.56f)) return;
    if (!(closingSpeed < 1788.1599f)) return;
    int mode = 1;
    int rA = GetRiderSpeechBit(passer);
    int passedBit = GetRiderSubjectBit(passed);
    int rB = GetRiderSpeechBit(passed);
    if (closingSpeed >= 1341.12f) mode = 2;
    unsigned sel = GetRiderRelation(passer, passed);
    if (sel == 2) {
        closingSpeed = 0.0f;
        if (cSpeechSys_AddRequest_f(snd, 0, 8321, passer, cRider_getIdentity(passer), closingSpeed, 0, 0) != 0) {
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8321), 2, rA, mode);
        }
        if (cSpeechSys_AddRequest_f(snd, 0, 8319, passed, cRider_getIdentity(passed), closingSpeed, 0, 0) != 0) {
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8319), 2, rB, mode);
        }
    } else if (sel < 2) {
        closingSpeed = 0.0f;
        if (cSpeechSys_AddRequest_f(snd, 0, 8320, passer, cRider_getIdentity(passer), closingSpeed, 0, 0) != 0) {
            passedBit |= 0x1000;
            SPCH_postRequestHook_5(SPCH_makeKey(1, 0, 8320), 3, rA, mode, passedBit);
        }
        if (cSpeechSys_AddRequest_f(snd, 0, 8317, passed, cRider_getIdentity(passed), closingSpeed, 0, 0) != 0) {
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8317), 2, rB, mode);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakRiderHit);
#ifdef SKIP_ASM
// PORT: SPCH_postRequestHook is called with 4 args here (the unit's later declaration has 3).
static inline int sndA30Mode(int m)
{
    return ScriptEngine->mPlayingNISList == m;
}

extern "C" int cSSXAudio_GetRiderRelation(cSSXAudio* self, cRider* a, cRider* b);

/**
 * Plays the victim's grunt for a rider-on-rider hit and, for a plain punch, the attacker's and victim's speech.
 *
 * Needs the Character volume on, no NIS playing, no replay, no cheat identity on either rider, neither past the finish
 * line and one of them the focus rider or a local human. Then @p victim grunts (cSSXAudio_PlayGrunt(self, b, 0, 1)). The
 * speech needs speech instance 0 ready, either rider within 30 units of a camera, and @p isBump and @p isHardHit both 0. By the
 * riders' relation (cSSXAudio_GetRiderRelation) it requests 8335 for @p victim and 8330 for @p attacker (2), 8318 and 8330 (1), or 8312 and 8334
 * (0); each queued request goes to the speech hook SPCH_postRequestHook with the speaker's bit and 3. cComputer's bump, knockdown
 * and punch reactions call it.
 *
 * @param attacker  the attacking rider
 * @param victim  the rider that was hit
 * @param isBump  1 for a bump, 0 for a punch
 * @param isHardHit  1 when the hit knocks the rider down (or is the harder kind), else 0
 */
void cSSXAudio::SpeakRiderHit(cRider* attacker, cRider* victim, int isBump, int isHardHit)
{
    if (IsCharacterSpeechOn() == 0) return;
    if (!sndA30Mode(2)) return;
    if (ReplayMode() != 0) return;
    if (attacker->getCheatIdentity() != 0) return;
    if (victim->getCheatIdentity() != 0) return;
    int posA = attacker->mFinishTime >= 0.0f;
    if (posA) return;
    int posB = victim->mFinishTime >= 0.0f;
    if (posB) return;
    int chkA = 0;
    if (attacker->isComputer() != 0 || attacker->mIsLocal == 0) chkA = 1;
    int chkB = 0;
    if (victim->isComputer() != 0 || victim->mIsLocal == 0) chkB = 1;
    void* pl = GetFocusRider(-1);
    if (chkA && chkB && attacker != pl && victim != pl) return;
    PlayGrunt((cRider*)victim, keCharGruntLength_Short, true);
    cSpeechSys* snd = this;
    if (snd->CanTakeSpeech(0) == 0) return;
    int okB = CameraInRange(*victim->getPosition(), cSSXAudio::speechCameraRange) >= 0;
    int okA = CameraInRange(*attacker->getPosition(), cSSXAudio::speechCameraRange) >= 0;
    if (!okB && !okA) return;
    int rA = GetRiderSpeechBit(attacker);
    int rB = GetRiderSpeechBit(victim);
    if (isHardHit != 0) return;
    if (isBump != 0) return;
    int sel = GetRiderRelation(attacker, victim);
    if (sel == 2) {
        if (cSpeechSys_AddRequest_f(snd, 0, 8335, victim, cRider_getIdentity(victim), 0.0f, 0, 0) != 0) {
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8335), 2, rB, 3);
        }
        if (cSpeechSys_AddRequest_f(snd, 0, 8330, attacker, cRider_getIdentity(attacker), 0.0f, 0, 0) != 0) {
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8330), 2, rA, 3);
        }
    } else if (sel == 1) {
        if (cSpeechSys_AddRequest_f(snd, 0, 8318, victim, cRider_getIdentity(victim), 0.0f, 0, 0) != 0) {
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8318), 2, rB, 3);
        }
        if (cSpeechSys_AddRequest_f(snd, 0, 8330, attacker, cRider_getIdentity(attacker), 0.0f, 0, 0) != 0) {
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8330), 2, rA, 3);
        }
    } else if (sel == 0) {
        if (cSpeechSys_AddRequest_f(snd, 0, 8312, victim, cRider_getIdentity(victim), 0.0f, 0, 0) != 0) {
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8312), 2, rB, 3);
        }
        if (cSpeechSys_AddRequest_f(snd, 0, 8334, attacker, cRider_getIdentity(attacker), 0.0f, 0, 0) != 0) {
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8334), 2, rA, 3);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakBump);
#ifdef SKIP_ASM
/**
 * Plays a rider's bump grunt and, for a local human when asked, its bump speech line (8311).
 *
 * Needs the Character volume on, no replay, for a computer or non-local rider that it is the focus rider, a rider not
 * past the finish line, speech instance 0 ready and the rider within 30 units of a camera. Plays
 * cSSXAudio_PlayGrunt(self, rider, 2, 0); with @p play set and a local human rider it then requests speech 8311 and,
 * when queued, passes its packed id and the rider's speech bit to the speech hook SPCH_postRequestHook.
 *
 * @param rider  the rider (cRider)
 * @param play  nonzero to also request the speech line
 */
void cSSXAudio::SpeakBump(cRider* rider, int play)
{
    if (IsCharacterSpeechOn() == 0) return;
    if (ReplayMode() != 0) return;
    int chk = 0;
    if (rider->isComputer() != 0 || rider->mIsLocal == 0) chk = 1;
    if (chk && GetFocusRider(-1) != rider) return;
    float finishTime = rider->mFinishTime;
    float zero = 0.0f;
    int pos = finishTime >= zero;
    if (pos) return;
    cSpeechSys* snd = this;
    if (snd->CanTakeSpeech(0) == 0) return;
    if (CameraInRange(*rider->getPosition(), cSSXAudio::speechCameraRange) < 0) return;
    PlayGrunt((cRider*)rider, keCharGruntLength_Cycle, false);
    if (play == 0) return;
    int ok = rider->mIsHuman != 0 && rider->mIsLocal != 0;
    if (!ok) return;
    int speakerBit = GetRiderSpeechBit(rider);
    if (snd->AddRequest(0, 8311, rider, rider->getIdentity(), 0, 0, zero) == 0) return;
    SPCH_postRequestHook_view(SPCH_makeKey(1, 0, 8311), 1, speakerBit);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_StopCharacterSpeech);
#ifdef SKIP_ASM
/**
 * Stops speech instance 0 when it is saying a line for the given character identity; returns whether nothing blocks.
 *
 * Maps speech instance 0's stream (cSpeechSys_GetStreamId) to a stream index (cStreamSys_STREAM_GetCurrActiveSampleHandle); none
 * (< 0) returns true. The bank monitor's voice for that index (cBankMonitor_BANKMONITOR_GetHandle(.., 3)) missing
 * returns false. When its mPtr equals @p id the speech is stopped (cSpeechSys_PurgeInstance) and true is returned, otherwise
 * false. cSSXAudio_PlayGrunt calls it.
 *
 * @param id  the character identity
 * @return true when no speech is playing or the character's speech was stopped, else false
 */
bool cSSXAudio::StopCharacterSpeech(int id)
{
    int idx = STREAM_GetCurrActiveSampleHandle(GetStreamId(0));
    if (idx < 0) {
        return true;
    }
    cBankMonitorInstance* voice =
        BANKMONITOR_GetHandle(idx, 3);
    if (voice == 0) {
        return false;
    }
    if ((int)voice->mPtr == id) {
        PurgeInstance(0);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsCharacterSpeaking);
#ifdef SKIP_ASM
/**
 * Tells whether speech instance 0 is saying a line for the given character identity.
 *
 * Maps speech instance 0's stream (cSpeechSys_GetStreamId) to a stream index (cStreamSys_STREAM_GetCurrActiveSampleHandle) and
 * compares the mPtr of the bank monitor's voice for it (cBankMonitor_BANKMONITOR_GetHandle(.., 3)) with @p id; no
 * stream or no voice gives false. cSSXAudio_PlayGrunt, cSSXAudio_SwitchToNextSong and cSSXAudio_IsScriptedDJLinePlaying (with 10) use it.
 *
 * @param id  the character identity
 * @return true when that character's speech is playing, else false
 */
bool cSSXAudio::IsCharacterSpeaking(int id)
{
    int idx = STREAM_GetCurrActiveSampleHandle(GetStreamId(0));
    if (idx < 0) {
        return false;
    }
    cBankMonitorInstance* voice =
        BANKMONITOR_GetHandle(idx, 3);
    if (voice == 0) {
        return false;
    }
    return (int)voice->mPtr == id;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakScriptEventType0);
#ifdef SKIP_ASM
// PORT: SPCH_postRequestHook is called with 5 args here (the unit's later declaration has 3).

/**
 * Requests speech line 8403 for a rider, about another rider (script speech event type 0).
 *
 * Needs the Character volume on and no replay; @p rider defaults to the cAI's rider 1 and @p subject to rider 0. The
 * rider must be within 30 units of a camera (position from getPosition). When the request is queued on speech instance
 * 0 (cSpeechSys_AddRequest), the speech hook SPCH_postRequestHook gets its packed id, 3 arguments, the rider's speech
 * bit (cSSXAudio_GetRiderSpeechBit), @p subject's character bit (cSSXAudio_GetRiderSubjectBit) and 4.
 * cSSXAudio_HandleSubjectSpeechEvent and cSSXAudio_PlayPendingDJLine call it.
 *
 * @param rider  the speaking rider, or 0 for rider 1
 * @param subject  the rider spoken about, or 0 for rider 0
 */
void cSSXAudio::SpeakScriptEventType0(cRider* rider, cRider* subject)
{
    if (IsCharacterSpeechOn() == 0) return;
    if (ReplayMode() != 0) return;
    cBE::getBE()->getInterface(0);
    if (rider == 0) rider = ((cAI*)cAudioInterface_getAI())->Riders[1];
    if (subject == 0) subject = ((cAI*)cAudioInterface_getAI())->Riders[0];
    if (CameraInRange(*rider->getPosition(), cSSXAudio::speechCameraRange) < 0) return;
    if (AddRequest(0, 8403, rider, rider->getIdentity(), 0, 0, 0.0f) == 0) return;
    int speakerBit = GetRiderSpeechBit(rider);
    int subjectBit = GetRiderSubjectBit(subject);
    SPCH_postRequestHook_5(SPCH_makeKey(1, 0, 8403), 3, speakerBit, subjectBit, 4);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakScriptEventType1);
#ifdef SKIP_ASM
// cSSXAudio_SpeakPAResult calls cSSXAudio::GetRiderSubjectBit by this C name.
int cSSXAudio_GetRiderSubjectBit_i(void* self, void* obj) __asm__("cSSXAudio_GetRiderSubjectBit");
// PORT: SPCH_postRequestHook is called with 4 args here (the unit's later declaration has 3).

/**
 * Requests speech line 8404 for a rider, about another rider (script speech event type 1).
 *
 * Needs the Character volume on, no replay and @p rider within 30 units of a camera. When the request is queued on
 * speech instance 0 (cSpeechSys_AddRequest), the speech hook SPCH_postRequestHook gets its packed id, the rider's
 * speech bit (cSSXAudio_GetRiderSpeechBit) and @p subject's character bit (cSSXAudio_GetRiderSubjectBit).
 * cSSXAudio_HandleSubjectSpeechEvent calls it.
 *
 * @param rider  the speaking rider
 * @param subject  the rider spoken about
 */
void cSSXAudio::SpeakScriptEventType1(cRider* rider, cRider* subject)
{
    if (IsCharacterSpeechOn() == 0) return;
    if (ReplayMode() != 0) return;
    if (CameraInRange(*rider->getPosition(), cSSXAudio::speechCameraRange) < 0) return;
    if (AddRequest(0, 8404, rider, rider->getIdentity(), 0, 0, 0.0f) == 0) return;
    int speakerBit = GetRiderSpeechBit(rider);
    int subjectBit = GetRiderSubjectBit(subject);
    SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8404), 2, speakerBit, subjectBit);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakPlaceCallback);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_SpeakPlace(void* self, cRider* rider);

/**
 * Monitor callback: requests the place speech line (cSSXAudio_SpeakPlace) for the rider whose index the monitor carries.
 *
 * The index is the monitor instance's +0x1C; one outside 0..NumberOfRidersAllocated - 1 uses rider 0.
 * cSSXAudio_SpeakPAPlace and cSSXAudio_SpeakPARiderPlace pass it to cMonitor_MONITOR_Create (cMonitor's create).
 *
 * @param obj  the monitor instance (cMonitorInstance)
 * @return 1
 */
int cSSXAudio::SpeakPlaceCallback(cMonitorInstance* obj)
{
    int i = obj->mData1;
    cRider* rider;
    if (i >= 0 && i < ((cAI*)cAudioInterface_getAI())->NumberOfRidersAllocated) {
        rider = ((cAI*)cAudioInterface_getAI())->Riders[i];
    } else {
        rider = ((cAI*)cAudioInterface_getAI())->Riders[0];
    }
    SpeakPlace(rider);
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakPlace);
#ifdef SKIP_ASM
extern "C" int cSSXAudio_GetRiderPlaceBit(void* self, cRider* rider);

/**
 * Requests a rider's place speech line (8377) with the place class from cSSXAudio_GetRiderPlaceBit.
 *
 * Needs the Character volume on, no replay and the rider within 30 units of a camera. When the request is queued on
 * speech instance 0, the speech hook SPCH_postRequestHook gets its packed id, the rider's speech bit and a mode: 1 when the place
 * bit is 1 (first), 2 when cSSXAudio_IsRivalEvent is nonzero or in the game path kGAMEPATH_MULTIPLAYER (newRace.cGamePath), 4
 * for the bits 2 and 4, else 2. cSSXAudio_SpeakPlaceCallback, cSSXAudio_HandleRiderSpeechMessage and cSSXAudio_PlayPendingDJLine call it.
 *
 * @param rider  the rider (cRider)
 */
void cSSXAudio::SpeakPlace(cRider* rider)
{
    if (IsCharacterSpeechOn() == 0) return;
    if (ReplayMode() != 0) return;
    if (CameraInRange(*rider->getPosition(), cSSXAudio::speechCameraRange) < 0) return;
    if (AddRequest(0, 8377, rider, rider->getIdentity(), 0, 0, 0.0f) == 0) return;
    int speakerBit = GetRiderSpeechBit(rider);
    int k = GetRiderPlaceBit(rider);
    cBE::getBE()->getInterface(0);
    int placeMode;
    if (k == 1) {
        placeMode = 1;
    } else if (IsRivalEvent() != 0) {
        placeMode = 2;
    } else if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        placeMode = 2;
    } else if (k == 2 || k == 4) {
        placeMode = 4;
    } else {
        placeMode = 2;
    }
    SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8377), 2, speakerBit, placeMode);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakOffBalance);
#ifdef SKIP_ASM
/**
 * Requests a rider's off-balance speech line (8376) during a press.
 *
 * Needs the Character volume on, no replay, for a computer or non-local rider that it is the focus rider, speech
 * instance 0 ready and the rider within 30 units of a camera. When queued, the speech hook SPCH_postRequestHook gets its packed
 * id and the rider's speech bit. The press-balance handler in ai/ai.cpp calls it while the press depth (mSlewed[11]) is
 * above 0.8 (its doc calls it the Whooh speech).
 *
 * @param rider  the rider (cRider)
 */
void cSSXAudio::SpeakOffBalance(cRider* rider)
{
    if (IsCharacterSpeechOn() == 0) return;
    if (ReplayMode() != 0) return;
    int check = 0;
    if (rider->isComputer() != 0 || rider->mIsLocal == 0) check = 1;
    if (check && GetFocusRider(-1) != rider) return;
    cSpeechSys* bm = this;
    if (bm->CanTakeSpeech(0) == 0) return;
    if (CameraInRange(*rider->getPosition(), cSSXAudio::speechCameraRange) < 0) return;
    if (bm->AddRequest(0, 8376, rider, rider->getIdentity(), 0, 0, 0.0f) == 0) return;
    int speakerBit = GetRiderSpeechBit(rider);
    SPCH_postRequestHook_view(SPCH_makeKey(1, 0, 8376), 1, speakerBit);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakCharacterSelect);
#ifdef SKIP_ASM
/**
 * Requests the character-select speech line (8380) for a character identity, outside the world-circuit game path.
 *
 * Needs the Character volume on, speech instance 0 ready and a game path (newRace.cGamePath) other than 0. The request has no
 * rider, the identity and refresh 1; when queued, the speech hook SPCH_postRequestHook gets its packed id and the identity's
 * speech bit (cSSXAudio_GetCharacterSpeechBit(identity, 0)). The front-end rider manager calls it.
 *
 * @param identity  the character identity
 */
void cSSXAudio::SpeakCharacterSelect(int identity)
{
    if (IsCharacterSpeechOn() != 0) {
        cSpeechSys* bm = this;
        if (bm->CanTakeSpeech(0) != 0) {
            cBE::getBE()->getInterface(0);
            if (cBENewRaceInterface_newRace.cGamePath != 0) {
                if (bm->AddRequest(0, 8380, 0, identity, 0, 1, 0.0f) != 0) {
                    int speakerBit = GetCharacterSpeechBit(identity, 0);
                    SPCH_postRequestHook_view(SPCH_makeKey(1, 0, 8380), 1, speakerBit);
                }
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakCustomize);
#ifdef SKIP_ASM
/**
 * Requests the customize speech line (8381) for a character identity.
 *
 * Needs the Character volume on and speech instance 0 ready. The request has no rider, the identity and refresh 1; when
 * queued, the speech hook SPCH_postRequestHook gets its packed id and the identity's speech bit (cSSXAudio_GetCharacterSpeechBit(identity, 0)). The
 * front-end rider manager calls it for the equip screen's customize request.
 *
 * @param identity  the character identity
 */
void cSSXAudio::SpeakCustomize(int identity)
{
    if (IsCharacterSpeechOn() != 0) {
        cSpeechSys* bm = this;
        if (bm->CanTakeSpeech(0) != 0) {
            if (bm->AddRequest(0, 8381, 0, identity, 0, 1, 0.0f) != 0) {
                int speakerBit = GetCharacterSpeechBit(identity, 0);
                SPCH_postRequestHook_view(SPCH_makeKey(1, 0, 8381), 1, speakerBit);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_GetRiderRelation);
#ifdef SKIP_ASM
/**
 * Returns the relation of two riders for their speech: 0 or 1 from their rivalry state, 2 for none.
 *
 * Gives 2 with only 2 riders allocated or when both are local humans. Otherwise, when both aggression levels
 * (cBEAggressionInterface_getAggression, each way between the riders' AI indices from cRider vtable slot 7) are below
 * 2, the state cBEAggressionInterface_getState(a, b) 0 or 1 is returned; anything else gives 2.
 *
 * @param firstRider  the first rider (the attacker or passer)
 * @param secondRider  the second rider
 * @return 0, 1 or 2
 */
int cSSXAudio::GetRiderRelation(cRider* firstRider, cRider* secondRider)
{
    if (((cAI*)cAudioInterface_getAI())->NumberOfRidersAllocated == 2) return 2;
    int oka = firstRider->mIsHuman != 0 && firstRider->mIsLocal != 0;
    if (oka) {
        int okb = secondRider->mIsHuman != 0 && secondRider->mIsLocal != 0;
        if (okb) return 2;
    }
    int relation = 2;
    int aggressionAB = ((cBEAggressionInterface*)cBEAggressionInterface_getThis())->getAggression(
            firstRider->getAIIndex(), secondRider->getAIIndex());
    int aggressionBA = ((cBEAggressionInterface*)cBEAggressionInterface_getThis())->getAggression(
            secondRider->getAIIndex(), firstRider->getAIIndex());
    if (aggressionAB < 2 && aggressionBA < 2) {
        int rivalState = ((cBEAggressionInterface*)cBEAggressionInterface_getThis())->getState(
                firstRider->getAIIndex(), secondRider->getAIIndex());
        if (rivalState == 0) relation = 0;
        else if (rivalState == 1) relation = 1;
    }
    return relation;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_PlayScriptSpeechEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cSSXAudio_SpeakPAEventStart(cSSXAudio* self);
extern "C" void cSSXAudio_SpeakPALine8385(cSSXAudio* self);
extern "C" void cSSXAudio_SpeakPALine8386(cSSXAudio* self);
extern "C" void cSSXAudio_SpeakDJLine8392(cSSXAudio* self);
extern "C" void cSSXAudio_SpeakDJLine8394(cSSXAudio* self);
extern "C" void cSSXAudio_SpeakDJCurrentLocation(cSSXAudio* self, int a1);
extern "C" void cSSXAudio_SpeakDJLine8378(cSSXAudio* self);
extern "C" void cSSXAudio_SpeakPALine8379(cSSXAudio* self);
extern "C" void cSSXAudio_SpeakPARiderPlace(cSSXAudio* self, cRider* rider);

/**
 * Plays a script-triggered speech event by id; returns whether the id is handled.
 *
 * 0: cSSXAudio_SpeakPAEventStart, and when no song is playing (MusicSys.mSongPlaying) cSSXAudio_PickRandomSong and a 10 ms monitor
 * (cMonitor_MONITOR_Create) with the callback cSSXAudio_PostMusicRequest and data (0, 3, 1, 0, 0);
 * 1: cSSXAudio_SpeakPALine8385; 2: cSSXAudio_SpeakPALine8386; 3:
 * cSSXAudio_SpeakPALine8387; 5: cSSXAudio_SpeakPARiderPlace for rider 0; 7: cSSXAudio_SpeakPAResult; 8: cSSXAudio_SpeakDJLine8392; 10: cSSXAudio_SpeakDJLine8394; 12:
 * cSSXAudio_SpeakDJCurrentLocation(self, -1); 14: cSSXAudio_SpeakDJLine8378; 15: cSSXAudio_SpeakPALine8379. The script engine's speech events call it.
 *
 * @param ev  the event id
 * @return true when handled, else false
 */
bool cSSXAudio::PlayScriptSpeechEvent(int ev)
{
    if (ev == 0) {
        SpeakPAEventStart();
        if (mSongPlaying == 0) {
            PickRandomSong();
            static_cast<cBankMonitor*>(this)->MONITOR_Create(10, (tMonitorCallback)&cSSXAudio::PostMusicRequest, 0, 3,
                                                             1, 0, 0);
        }
    } else if (ev == 1) {
        SpeakPALine8385();
    } else if (ev == 2) {
        SpeakPALine8386();
    } else if (ev == 3) {
        SpeakPALine8387();
    } else if (ev == 7) {
        cSSXAudio_SpeakPAResult(this);
    } else if (ev == 8) {
        SpeakDJLine8392();
    } else if (ev == 10) {
        SpeakDJLine8394();
    } else if (ev == 12) {
        SpeakDJCurrentLocation(-1);
    } else if (ev == 14) {
        SpeakDJLine8378();
    } else if (ev == 15) {
        SpeakPALine8379();
    } else if (ev == 5) {
        SpeakPARiderPlace((cRider*)((char*)((cAI*)cAudioInterface_getAI())->Riders[0]));
    } else {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_HandleRiderSpeechMessage);
#ifdef SKIP_ASM
/**
 * Handles a rider's anim speech message: 2 requests the place line (cSSXAudio_SpeakPlace) and returns true, others return
 * false.
 *
 * cRider sends it the event ids below 0x64.
 *
 * @param msg  the message id
 * @param rider  the rider
 * @return true when handled, else false
 */
bool cSSXAudio::HandleRiderSpeechMessage(int msg, cRider* rider)
{
    if (msg == 2) {
        SpeakPlace(rider);
        return true;
    }
    return false;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_HandleSubjectSpeechEvent);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_SpeakScriptEventType0(void* self, int a, int b);
extern "C" void cSSXAudio_SpeakScriptEventType1(void* self, int a, int b);

/**
 * Handles a script speech event about a subject rider: type 0 plays cSSXAudio_SpeakScriptEventType0, type 1 cSSXAudio_SpeakScriptEventType1.
 *
 * cRider passes the rider and the event's subject rider (cSSXScriptEngine_GetSubjectRider).
 *
 * @param type  the event type
 * @param rider  the speaking rider (as int)
 * @param otherRider  the subject rider (as int)
 * @return true when handled, else false
 */
bool cSSXAudio::HandleSubjectSpeechEvent(int type, int rider, int otherRider)
{
    if (type == 0) {
        cSSXAudio_SpeakScriptEventType0(this, rider, otherRider);
        return true;
    }
    if (type == 1) {
        cSSXAudio_SpeakScriptEventType1(this, rider, otherRider);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", func_002A1BD0__FPv);
#ifdef SKIP_ASM
/**
 * Returns 1; cRider_OnEndObjectUse and cScriptObjEvent_OnEndObjectUse call it when speech events fired during an NIS.
 *
 * @return 1
 */
int func_002A1BD0(void* self)
{
    return 0x1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_GetLocationSpeechBit);
#ifdef SKIP_ASM
/**
 * Returns the bit of a location for the location-dependent speech; the combined locations 17..21 also need a part.
 *
 * Locations 0..4 give 0x1..0x10 and 5..16 give 0x40..0x20000 (0x20 is skipped). For 17..21 @p subLocation picks the part (14, 15,
 * 16 or 17): 17 gives 0x1 / 0x40 / 0x200 for 14 / 15 / 16, 18 gives 0x2 / 0x1000 for 14 / 17, 19 gives 0x4 / 0x400 /
 * 0x2000 for 14 / 16 / 17, 20 gives 0x8 / 0x80 for 14 / 15, and 21 gives 0x10 / 0x100 / 0x800 / 0x4000 for 14 / 15 / 16
 * / 17. Anything else, or @p subLocation of -1, gives 0.
 *
 * @param location  the location id
 * @param subLocation  the part of a combined location, or -1
 * @return the bit, or 0
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int cSSXAudio::GetLocationSpeechBit(int location, int subLocation)
{
    switch (location) {
    case 0: return 0x1;
    case 1: return 0x2;
    case 2: return 0x4;
    case 3: return 0x8;
    case 4: return 0x10;
    case 5: return 0x40;
    case 6: return 0x80;
    case 7: return 0x100;
    case 8: return 0x200;
    case 9: return 0x400;
    case 10: return 0x800;
    case 11: return 0x1000;
    case 12: return 0x2000;
    case 13: return 0x4000;
    case 14: return 0x8000;
    case 15: return 0x10000;
    case 16: return 0x20000;
    }
    if (subLocation != -1) {
        if (location == 17) {
            if (subLocation == 0xE) return 0x1;
            if (subLocation == 0xF) return 0x40;
            if (subLocation == 0x10) return 0x200;
        } else if (location == 18) {
            if (subLocation == 0xE) return 0x2;
            if (subLocation == 17) return 0x1000;
        } else if (location == 19) {
            if (subLocation == 0xE) return 0x4;
            if (subLocation == 0x10) return 0x400;
            if (subLocation == 17) return 0x2000;
        } else if (location == 20) {
            if (subLocation == 0xE) return 0x8;
            if (subLocation == 0xF) return 0x80;
        } else if (location == 21) {
            if (subLocation == 0xE) return 0x10;
            if (subLocation == 0xF) return 0x100;
            if (subLocation == 0x10) return 0x800;
            if (subLocation == 17) return 0x4000;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_GetRiderSubjectBit);
#ifdef SKIP_ASM
/**
 * Returns the speech character bit of a rider spoken about: GetSubjectCharacterBit of its identity and cheat identity.
 *
 * @param rider  the rider
 * @return the rider's character bit, or 0x1000 for a cheat identity
 */
int cSSXAudio::GetRiderSubjectBit(cRider* rider)
{
    int identity = rider->getIdentity();
    return GetSubjectCharacterBit(identity, rider->getCheatIdentity());
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_GetSubjectCharacterBit);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Returns the character bit of an identity used for the rider spoken about, or 0x1000 for a cheat identity.
 *
 * With @p flag 0: kCHAR_ELISE gives 0x1, kCHAR_MAC 0x2, kCHAR_MOBY 0x4, kCHAR_PSYMON 0x8, kCHAR_KAORI 0x10, kCHAR_ZOE
 * 0x20, kCHAR_VIGGO 0x40, kCHAR_NATE 0x80, kCHAR_GRIFF 0x100, kCHAR_ALLEGRA 0x200 (unlike cSSXAudio_GetCharacterSpeechBit, kCHAR_VIGGO
 * and kCHAR_NATE swap bits); anything else gives 0x1000. The unit declares it void(void*, int, int).
 *
 * @param idx  the character identity
 * @param flag  the cheat identity; nonzero gives 0x1000
 * @return the character's bit
 */
int cSSXAudio::GetSubjectCharacterBit(unsigned int idx, int flag)
{
    if (flag == 0) {
        switch (idx) {
        case kCHAR_ELISE: return 1;
        case kCHAR_MAC: return 2;
        case kCHAR_MOBY: return 4;
        case kCHAR_PSYMON: return 8;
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
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_GetLocationPeakBit);
#ifdef SKIP_ASM
/**
 * Returns the peak bit (ePeakBit) of a location: kPEAKBIT_Peak1, kPEAKBIT_Peak2 or kPEAKBIT_Peak3, kPEAKBIT_None for
 * unknown ids.
 *
 * Peak 1: ARA1, BRA2, ASS1, ABA1, BHP1, ABC1, HUB_A, HUB_B; peak 2: CRA3, DRA4, DSS2, CBA2, CHP2, DBC2, HUB_C, HUB_D;
 * peak 3: ERA5, ESS3, EBA3, EHP3, EBC3, HUB_E (the *BC* locations are the peaks' back-country).
 *
 * @param x  the location id
 * @return the peak bit, or kPEAKBIT_None
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int cSSXAudio::GetLocationPeakBit(unsigned int x)
{
    switch (x) {
    case kLOCATION_ARA1: case kLOCATION_BRA2: case kLOCATION_ASS1: case kLOCATION_ABA1: case kLOCATION_BHP1:
    case kLOCATION_ABC1: case kLOCATION_HUB_A: case kLOCATION_HUB_B:
        return kPEAKBIT_Peak1;
    case kLOCATION_CRA3: case kLOCATION_DRA4: case kLOCATION_DSS2: case kLOCATION_CBA2: case kLOCATION_CHP2:
    case kLOCATION_DBC2: case kLOCATION_HUB_C: case kLOCATION_HUB_D:
        return kPEAKBIT_Peak2;
    case kLOCATION_ERA5: case kLOCATION_ESS3: case kLOCATION_EBA3: case kLOCATION_EHP3: case kLOCATION_EBC3:
    case kLOCATION_HUB_E:
        return kPEAKBIT_Peak3;
    }
    return kPEAKBIT_None;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_GetRiderPlaceBit);
#ifdef SKIP_ASM
extern int cGameModeMan_iRanking[];

/**
 * Returns a rider's place in the race as a bit (1 first, 2 second, ...), for the place speech.
 *
 * In the game path kGAMEPATH_MULTIPLAYER (newRace.cGamePath): when cSSXAudio_IsRaceEvent is nonzero, the rider's RaceRanking
 * (its place) 0..4 gives 1, 2, 4, 8, 0x10 and anything else 0x200; otherwise 1 for place 0 and 2 for the rest. In the
 * other paths rider 0's rank cGameModeMan_iRanking[0] gives 0: 1, 1: 2, 2: 4, 3: 8, 4: 0x10, 5: 0x200, 6: 0x40, 7:
 * 0x80, 8: 0x100, 9: 0x200, else 0 (the @p obj rider is not used there).
 *
 * @param obj  the rider (cRider)
 * @return the place bit
 */
int cSSXAudio::GetRiderPlaceBit(cRider* obj)
{
    int placeBit;
    int racePlace;

    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        if (IsRaceEvent() != 0) {
            racePlace = obj->RaceRanking;
            if (racePlace == 0) {
                placeBit = 1;
            } else if (racePlace == 1) {
                placeBit = 2;
            } else if (racePlace == 2) {
                placeBit = 4;
            } else if (racePlace == 3) {
                placeBit = 8;
            } else {
                placeBit = (racePlace == 4) ? 0x10 : 0x200;
            }
        } else {
            racePlace = obj->RaceRanking;
            placeBit = (racePlace == 0) ? 1 : 2;
        }
        return placeBit;
    } else {
        // Retail selects on a condition the compiler had folded to 1 (`li 1; movn` in case 5): a local flag that is
        // constant here, e.g. a feature toggle. Evaluating `mode != 2` instead gives a run-time xori (99.00).
        int notTwo = 1;
        switch (cGameModeMan_iRanking[0]) {
        case 0:
            placeBit = 1;
            break;
        case 1:
            placeBit = 2;
            break;
        case 2:
            placeBit = 4;
            break;
        case 3:
            placeBit = 8;
            break;
        case 4:
            placeBit = 0x10;
            break;
        case 5:
            placeBit = notTwo ? 0x200 : 0x20;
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
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_GetRiderCharacterGroup);
#ifdef SKIP_ASM
/**
 * Returns a character group of a rider for speech: 2 for kCHAR_KAORI, kCHAR_ALLEGRA, kCHAR_ZOE and kCHAR_ELISE, 1 for
 * the other six characters, else 0.
 *
 * A rider with a cheat identity gives 0. (By cSSXAudio_LoadGruntBanks's grunt banks 1, 2, 4, 6 are kao, ari, zoe, eli: the women.)
 *
 * @param obj  the rider (cRider)
 * @return 1, 2 or 0
 */
int cSSXAudio::GetRiderCharacterGroup(void *obj)
{
    if (((cRider*)obj)->getCheatIdentity() == 0) {
        switch (((cRider*)obj)->getIdentity()) {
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
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJLine8392);
#ifdef SKIP_ASM
// 4-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests DJ speech line 8392 with the language and the location's peak.
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn). The request goes to speech instance 0 with identity 10 (the DJ,
 * cSpeechSys_AddRequest); when queued, the speech hook SPCH_postRequestHook gets its packed id (SPCH_makeKey(1, 0, 8392)), the language
 * bit (cSSXAudio_GetSpeechLanguage) and the peak bit of the location (cSSXAudio_GetLocationPeakBit). cSSXAudio_PlayScriptSpeechEvent (event 8) and cSSXAudio_SpeakDJBetweenEvents (pick
 * 2) call it.
 */
void cSSXAudio::SpeakDJLine8392()
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8392, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int peakBit = GetLocationPeakBit(
                    *cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)));
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8392), 2, languageBit, peakBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJLine8393);
#ifdef SKIP_ASM
// 4-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests DJ speech line 8393 with the language and the location's peak.
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn); the request goes to speech instance 0 with identity 10 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit (cSSXAudio_GetSpeechLanguage) and the peak bit (cSSXAudio_GetLocationPeakBit).
 * cSSXAudio_SpeakDJBetweenEvents calls it (pick 7).
 */
void cSSXAudio::SpeakDJLine8393()
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8393, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int peakBit = GetLocationPeakBit(
                    *cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)));
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8393), 2, languageBit, peakBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJLine8394);
#ifdef SKIP_ASM
// 5-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests DJ speech line 8394 about rider 0's character, with the language and the location's peak.
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn); the request goes to speech instance 0 with identity 10 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit, rider 0's character bit (cSSXAudio_GetRiderSubjectBit) and the peak
 * bit. cSSXAudio_PlayScriptSpeechEvent (event 10) and cSSXAudio_SpeakDJBetweenEvents (pick 0) call it.
 */
void cSSXAudio::SpeakDJLine8394()
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8394, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int riderBit = GetRiderSubjectBit(((cAI*)cAudioInterface_getAI())->Riders[0]);
            int peakBit = GetLocationPeakBit(
                    *cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)));
            SPCH_postRequestHook_5(SPCH_makeKey(1, 0, 8394), 3, languageBit, riderBit, peakBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJLine8423);
#ifdef SKIP_ASM
// 4-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests DJ speech line 8423 with the language and the location's peak.
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn); the request goes to speech instance 0 with identity 10 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit and the peak bit. cSSXAudio_SpeakDJBetweenEvents calls it (pick 5).
 */
void cSSXAudio::SpeakDJLine8423()
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8423, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int peakBit = GetLocationPeakBit(
                    *cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)));
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8423), 2, languageBit, peakBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJLine8424);
#ifdef SKIP_ASM
// 4-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests DJ speech line 8424 with the language and the location's peak.
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn); the request goes to speech instance 0 with identity 10 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit and the peak bit. cSSXAudio_SpeakDJBetweenEvents calls it (pick 6).
 */
void cSSXAudio::SpeakDJLine8424()
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8424, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int peakBit = GetLocationPeakBit(
                    *cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)));
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8424), 2, languageBit, peakBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJLine8425);
#ifdef SKIP_ASM
// 4-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

// cSSXAudio_SpeakDJLine8425's location argument for the current location (name ours). [U] it then reads the location from the
// new-race interface (cBENewRaceInterface_getLocation).
enum { kCurrentLocation = -1 };

/**
 * Requests DJ speech line 8425 with the language and the peak of a location (the current one for kCurrentLocation).
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn); the request goes to speech instance 0 with identity 10 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit and the peak bit (cSSXAudio_GetLocationPeakBit) of @p mode, or of the
 * current location when @p mode is -1. cSSXAudio_SpeakDJBetweenEvents (pick 1) and cSSXAudio_SpeakDJEventResult (a back-country location) call it.
 *
 * @param mode  a location id, or -1 for the current location
 */
void cSSXAudio::SpeakDJLine8425(int mode)
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8425, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int peakBit;
            if (mode == kCurrentLocation) {
                peakBit = GetLocationPeakBit(
                        *cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)));
            } else {
                peakBit = GetLocationPeakBit(mode);
            }
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8425), 2, languageBit, peakBit);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJLocation);
#ifdef SKIP_ASM
// 5-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests DJ speech line 8396 about a location, with mode 3.
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn); the request goes to speech instance 0 with identity 10 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit, the location bit cSSXAudio_GetLocationSpeechBit(@p location, -1) and 3.
 * cSSXAudio_SpeakDJEventResult calls it.
 *
 * @param location  the location id
 */
void cSSXAudio::SpeakDJLocation(int location)
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8396, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int locationBit = GetLocationSpeechBit(location, -1);
            SPCH_postRequestHook_5(SPCH_makeKey(1, 0, 8396), 3, languageBit, locationBit, 3);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJCurrentLocation);
#ifdef SKIP_ASM
// 5-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests DJ speech line 8396 about the current location (or a part of a combined location), with mode 3.
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn); the request goes to speech instance 0 with identity 10 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit, the bit cSSXAudio_GetLocationSpeechBit(current location, @p subLocation) and 3.
 * cSSXAudio_PlayScriptSpeechEvent (event 12, with -1) and cSSXAudio_PlayPendingDJLine (with mPendingLocationPart) call it.
 *
 * @param subLocation  the part of a combined location (cSSXAudio_GetLocationSpeechBit), or -1
 */
void cSSXAudio::SpeakDJCurrentLocation(int subLocation)
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8396, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int locationBit = GetLocationSpeechBit(
                    *cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)), subLocation);
            SPCH_postRequestHook_5(SPCH_makeKey(1, 0, 8396), 3, languageBit, locationBit, 3);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJLine8378);
#ifdef SKIP_ASM
// 4-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests DJ speech line 8378 with the language and the location's peak.
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn); the request goes to speech instance 0 with identity 10 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit and the peak bit. cSSXAudio_PlayScriptSpeechEvent (event 14) and
 * cSSXAudio_PlayPendingDJLine (pending flag mPendingPeakLine8378) call it.
 */
void cSSXAudio::SpeakDJLine8378()
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8378, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int peakBit = GetLocationPeakBit(
                    *cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)));
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8378), 2, languageBit, peakBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJChoiceLine);
#ifdef SKIP_ASM
// 5-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Interrupts speech instance 0 and requests DJ speech line 8421 with two yes/no choices.
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn). Stops speech instance 0 (cSpeechSys_PurgeInstance), then requests 8421 with identity
 * 10; when queued, clears mChoiceLineFirstTime and the speech hook SPCH_postRequestHook gets its packed id, the language bit, 1
 * when @p firstChoice is set (else 2) and 2 when @p secondChoice is set (else 1). The music code
 * (cSSXAudio_StartEventWithNoStartGate, cSSXAudio_HandleMusicRequest, cSSXAudio_HandleMusicEvent), cSSXAudio_StartDJIntro and cSSXAudio_PlayPendingDJLine call it, mostly
 * with (0, 0).
 *
 * @param firstChoice  the first choice
 * @param secondChoice  the second choice
 */
void cSSXAudio::SpeakDJChoiceLine(int firstChoice, int secondChoice)
{
    if (IsDJSpeechOn() != 0) {
        cSpeechSys* bm = this;
        bm->PurgeInstance(0);
        if (bm->AddRequest(0, 8421, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int x = 2;
            if (firstChoice) x = 1;
            if (mChoiceLineFirstTime != 0) {
                mChoiceLineFirstTime = 0;
            }
            int y = 2;
            if (!secondChoice) y = 1;
            SPCH_postRequestHook_5(SPCH_makeKey(1, 0, 8421), 3, languageBit, x, y);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJLine8422);
#ifdef SKIP_ASM
/**
 * Requests DJ speech line 8422 with the language.
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn); the request goes to speech instance 0 with identity 10 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id and the language bit. cSSXAudio_PlayPendingDJLine calls it for the pending flag
 * mPendingLine8422.
 */
void cSSXAudio::SpeakDJLine8422()
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8422, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            SPCH_postRequestHook_view(SPCH_makeKey(1, 0, 8422), 1, languageBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJSongAnnouncement);
#ifdef SKIP_ASM
// 6-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).
extern void (*SPCH_postRequestHook_6)(void*, int, int, int, int, int) __asm__("SPCH_postRequestHook");

/**
 * Requests the DJ's song announcement (speech 8399) for a song number.
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn); the request goes to speech instance 0 with identity 10 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, 4 arguments: the language bit, 3, and the song as one bit in two words: 1
 * << n in the first for n below 100, 1 << (n - 100) in the second from 100 on, none for a negative n or 999.
 * cSSXAudio_PlayPendingDJLine calls it with mSongAnnounceNum (the song value cSSXAudio_CountdownGateDrop and cSSXAudio_StartDJIntro store from
 * cMusicSys_GetCurrentSongSedValue).
 *
 * @param n  the song number, or -1 / 999 for none
 */
void cSSXAudio::SpeakDJSongAnnouncement(int n)
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8399, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int lo = 0;
            int hi = 0;
            if (n >= 0 && n != 999) {
                if (n < 100) {
                    lo = 1 << n;
                } else {
                    n -= 100;
                    hi = 1 << n;
                }
            }
            SPCH_postRequestHook_6(SPCH_makeKey(1, 0, 8399), 4, languageBit, 3, lo, hi);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJWinner);
#ifdef SKIP_ASM
// 5-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests DJ speech line 8450 about rider 0's character, with the language and the location's peak.
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn); the request goes to speech instance 0 with identity 10 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit, rider 0's character bit (cSSXAudio_GetRiderSubjectBit) and the peak
 * bit. cSSXAudio_SpeakDJEventResult calls it when rider 0 finished first.
 */
void cSSXAudio::SpeakDJWinner()
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8450, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int riderBit = GetRiderSubjectBit(((cAI*)cAudioInterface_getAI())->Riders[0]);
            int peakBit = GetLocationPeakBit(
                    *cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)));
            SPCH_postRequestHook_5(SPCH_makeKey(1, 0, 8450), 3, languageBit, riderBit, peakBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJRival);
#ifdef SKIP_ASM
// 4-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests DJ speech line 8459 about the race's rival character.
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn); the request goes to speech instance 0 with identity 10 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit and the character bit (cSSXAudio_GetSubjectCharacterBit) of
 * cBENewRaceInterface_getRival. cSSXAudio_SpeakDJBetweenEvents calls it (pick 3).
 */
void cSSXAudio::SpeakDJRival()
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8459, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int rivalBit = GetSubjectCharacterBit(
                    ((cBENewRaceInterface*)((cBE*)cAudioInterface_getBE())->getInterface(0))->getRival(), 0);
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8459), 2, languageBit, rivalBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJLine8491);
#ifdef SKIP_ASM
// 4-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests DJ speech line 8491 with the language and the location's peak.
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn); the request goes to speech instance 0 with identity 10 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit and the peak bit. cSSXAudio_PlayPendingDJLine calls it for the pending
 * flag mPendingPeakLine8491.
 */
void cSSXAudio::SpeakDJLine8491()
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8491, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int peakBit = GetLocationPeakBit(
                    *cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)));
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8491), 2, languageBit, peakBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJLine8492);
#ifdef SKIP_ASM
// 4-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests DJ speech line 8492, telling it whether it was played before (mLine8492Played), and marks it played.
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn); the request goes to speech instance 0 with identity 10 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit and mLine8492Played. mLine8492Played is then set to 1
 * even when the request was not queued. cSSXAudio_SpeakDJBetweenEvents (pick 4) and cSSXAudio_PlayPendingDJLine (pending flag mPendingLine8492) call
 * it.
 */
void cSSXAudio::SpeakDJLine8492()
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8492, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int playedBefore = mLine8492Played;
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8492), 2, languageBit, playedBefore);
        }
        mLine8492Played = 1;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJLine8493);
#ifdef SKIP_ASM
// 4-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests DJ speech line 8493 about the current location.
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn); the request goes to speech instance 0 with identity 10 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit and the location bit cSSXAudio_GetLocationSpeechBit(location, -1).
 * cSSXAudio_PlayPendingDJLine calls it for the pending flag mPendingLocationLine.
 */
void cSSXAudio::SpeakDJLine8493()
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8493, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int locationBit = GetLocationSpeechBit(
                    *cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)), -1);
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8493), 2, languageBit, locationBit);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJFragsResult);
#ifdef SKIP_ASM
// 4-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests DJ speech line 8494 about a location (rider 0's frags after an event).
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn); the request goes to speech instance 0 with identity 10 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit and the location bit cSSXAudio_GetLocationSpeechBit(@p location, -1).
 * cSSXAudio_SpeakDJEventResult calls it for the frag result (5 or more frags).
 *
 * @param location  the location id
 */
void cSSXAudio::SpeakDJFragsResult(int location)
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8494, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int locationBit = GetLocationSpeechBit(location, -1);
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8494), 2, languageBit, locationBit);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJUberTricksResult);
#ifdef SKIP_ASM
// 4-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests DJ speech line 8495 about a location (rider 0's uber tricks after an event).
 *
 * Needs DJ speech allowed (cSSXAudio_IsDJSpeechOn); the request goes to speech instance 0 with identity 10 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit and the location bit cSSXAudio_GetLocationSpeechBit(@p location, -1).
 * cSSXAudio_SpeakDJEventResult calls it for the uber-trick result.
 *
 * @param location  the location id
 */
void cSSXAudio::SpeakDJUberTricksResult(int location)
{
    if (IsDJSpeechOn() != 0) {
        if (AddRequest(0, 8495, 0, 10, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int locationBit = GetLocationSpeechBit(location, -1);
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8495), 2, languageBit, locationBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJBetweenEvents);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" bool cSSXAudio_SpeakDJEventResult(cSSXAudio* self);
// PORT: declared signed char elsewhere; the caller here sign-extends an int result itself.
int cBENewPlayerInterface_getRiderCharID_i(void* self, int riderIndex) __asm__("cBENewPlayerInterface_getRiderCharID__FPvi");
void cSpeechSys_StartNextSpeech(void* snd, int a1) __asm__("cSpeechSys_StartNextSpeech__FPvi");

/**
 * Picks and plays the DJ's next between-events line, avoiding lines already used.
 *
 * The first time (mPeakIntroDone and mBonusLineQueued both 0) it sets mPeakIntroDone, queues pick 3 for next time
 * (mQueuedBetweenEventsPick), marks pick 7 used in the mask mUsedBetweenEventsPicks, clears mFirstTimeOnPeak and plays
 * pick 0. Otherwise it returns at once when cSSXAudio_SpeakDJEventResult played an event-result line; a queued pick is used next (when
 * mBonusLineQueued is 0); else one of the first 8 picks (5 with
 * @p bonus) not yet set in mUsedBetweenEventsPicks is chosen at random (cSoundSys_SndRand). When all are used the mask
 * is cleared, and bit 3 is pre-set when the human rider's character holds both the medal 4 and 5 of the peak's track
 * 14, 15 or 16 (cBERewardInterface_getTrackMedal). The pick is marked in mUsedBetweenEventsPicks and played: 0
 * cSSXAudio_SpeakDJLine8394, 1 cSSXAudio_SpeakDJLine8425(-1), 2 cSSXAudio_SpeakDJLine8392, 3 cSSXAudio_SpeakDJRival, 4 cSSXAudio_SpeakDJLine8492, 5 cSSXAudio_SpeakDJLine8423, 6
 * cSSXAudio_SpeakDJLine8424, 7 cSSXAudio_SpeakDJLine8393. Finally cSpeechSys_StartNextSpeech(SpeechSys, 0). cSSXAudio_PlayPendingDJLine and cSSXAudio_SpeakDJEventResult call it.
 *
 * @param bonus  nonzero to choose among the first 5 lines only
 */
void cSSXAudio::SpeakDJBetweenEvents(int bonus)
{
    int pick = 0;
    if (mPeakIntroDone == 0 && mBonusLineQueued == 0) {
        mPeakIntroDone = 1;
        mQueuedBetweenEventsPick = 3;
        mUsedBetweenEventsPicks |= 0x80;
        mFirstTimeOnPeak = 0;
    } else {
        if (SpeakDJEventResult() != 0) {
            return;
        }
        int queued = mQueuedBetweenEventsPick;
        if (queued != -1 && mBonusLineQueued == 0) {
            pick = queued;
            mQueuedBetweenEventsPick = -1;
        } else {
            int n = bonus == 0 ? 8 : 5;
            int left = 0;
            for (int i = 0; i < n; i++) {
                left += ((mUsedBetweenEventsPicks >> i) ^ 1) & 1;
            }
            if (left == 0) {
                mUsedBetweenEventsPicks = (int)0;
                left = n;
                int track = kLOCATION_ABC1;
                cBENewPlayerInterface* players = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
                signed char ch = cBENewPlayerInterface_getRiderCharID_i(players, players->getHumanRider(false));
                int sel = GetLocationPeakBit(
                        *cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)));
                if (sel != kPEAKBIT_Peak1) {
                    track = sel == kPEAKBIT_Peak2 ? kLOCATION_DBC2 : kLOCATION_EBC3;
                }
                cBERewardInterface* rewards = (cBERewardInterface*)cBE::getBE()->getInterface(13);
                int gold =
                    rewards->getTrackMedal(0, ch, kGAMEEVENT_RIVALTIME, track) != kMEDAL_NONE;
                int plat =
                    rewards->getTrackMedal(0, ch, kGAMEEVENT_RIVALPOINTS, track) != kMEDAL_NONE;
                if (gold && plat) {
                    mUsedBetweenEventsPicks |= 8;
                }
            }
            int nthUnplayed =
                ((unsigned int)SndRand() & 0x7FFF)
                * left / 0x7FFF + 1;
            int cnt = 0;
            while (cnt < nthUnplayed) {
                cnt += ((mUsedBetweenEventsPicks >> pick) ^ 1) & 1;
                pick += cnt < nthUnplayed;
            }
        }
    }
    mUsedBetweenEventsPicks |= 1 << pick;
    cSpeechSys* snd = this;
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
    snd->StartNextSpeech(0);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_StartDJIntro);
#ifdef SKIP_ASM
/**
 * Starts the DJ intro of a race: DJ line 8421 with (0, 0), then queues the song announcement.
 *
 * Calls cSSXAudio_SpeakDJChoiceLine(self, 0, 0) and cSpeechSys_StartNextSpeech(SpeechSys, 0), then sets mSongAnnouncePending (pending
 * announcement) and stores the current song's value cMusicSys_GetCurrentSongSedValue in mSongAnnounceNum for cSSXAudio_PlayPendingDJLine /
 * cSSXAudio_SpeakDJSongAnnouncement. cSSXAudio_CountdownGateDrop calls it in game paths 1 and 2.
 */
void cSSXAudio::StartDJIntro()
{
    SpeakDJChoiceLine(0, 0);
    cSpeechSys_StartNextSpeech(static_cast<cSpeechSys*>(this), 0);
    mSongAnnouncePending = 1;
    mSongAnnounceNum = GetCurrentSongSedValue();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakPAEventStart);
#ifdef SKIP_ASM
// 4-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests PA speech line 8384 at the start of a single-player event's first heat.
 *
 * Needs PA speech audible (cSSXAudio_IsPASpeechOn), a game mode other than 4 (cSSXAudio_IsFreeride), game path 0 (newRace.cGamePath) and a
 * cGameModeMan iHeatNum below 2, with play-history event 0 not live. The request goes to speech instance 0 with
 * identity 11 (the PA); when queued, the speech hook SPCH_postRequestHook gets its packed id, the language bit and 1.
 * cSSXAudio_PlayScriptSpeechEvent (event 0) and two front-end functions call it.
 */
void cSSXAudio::SpeakPAEventStart()
{
    if (IsPASpeechOn() == 0) return;
    if (IsFreeride() != 0) return;
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGamePath != 0) return;
    if (*(int*)SSXApp->GameModeMan < 2) {
        if (PlayHistoryExists(0, 0) != 0) return;
        if (AddRequest(0, 8384, 0, 11, 0, 0, 0.0f) == 0) return;
        int languageBit = GetSpeechLanguage();
        SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8384), 2, languageBit, 1);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakPALine8385);
#ifdef SKIP_ASM
// 4-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests PA speech line 8385 about rider 0's character.
 *
 * Needs PA speech audible (cSSXAudio_IsPASpeechOn); the request goes to speech instance 0 with identity 11 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit and rider 0's character bit (cSSXAudio_GetRiderSubjectBit).
 * cSSXAudio_PlayScriptSpeechEvent calls it (event 1).
 */
void cSSXAudio::SpeakPALine8385()
{
    if (IsPASpeechOn() != 0) {
        if (AddRequest(0, 8385, 0, 11, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int riderBit = GetRiderSubjectBit(((cAI*)cAudioInterface_getAI())->Riders[0]);
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8385), 2, languageBit, riderBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakPALine8386);
#ifdef SKIP_ASM
// 4-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests PA speech line 8386 about rider 0's character.
 *
 * Needs PA speech audible (cSSXAudio_IsPASpeechOn); the request goes to speech instance 0 with identity 11 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit and rider 0's character bit (cSSXAudio_GetRiderSubjectBit).
 * cSSXAudio_PlayScriptSpeechEvent calls it (event 2).
 */
void cSSXAudio::SpeakPALine8386()
{
    if (IsPASpeechOn() != 0) {
        if (AddRequest(0, 8386, 0, 11, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int riderBit = GetRiderSubjectBit(((cAI*)cAudioInterface_getAI())->Riders[0]);
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8386), 2, languageBit, riderBit);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakPALine8387);
#ifdef SKIP_ASM
// 4-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests PA speech line 8387 about the current location.
 *
 * Needs PA speech audible (cSSXAudio_IsPASpeechOn) and no replay; the request goes to speech instance 0 with identity 11 and,
 * when queued, the speech hook SPCH_postRequestHook gets its packed id, the language bit and the location bit
 * cSSXAudio_GetLocationSpeechBit(location, -1). cSSXAudio_PlayScriptSpeechEvent (event 3) and cSSXAudio_CountdownGateDrop (the last heat) call it.
 */
void cSSXAudio::SpeakPALine8387()
{
    if (IsPASpeechOn() == 0) return;
    if (ReplayMode() != 0) return;
    if (AddRequest(0, 8387, 0, 11, 0, 0, 0.0f) == 0) return;
    int languageBit = GetSpeechLanguage();
    int locationBit = GetLocationSpeechBit(
            *cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)), -1);
    SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8387), 2, languageBit, locationBit);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakPAPlace);
#ifdef SKIP_ASM
// The callback is read through its D_ constant: with the compiler's own literal (&cSSXAudio::SpeakPlaceCallback) the
// rider and flag registers swap.
// A sound callback key as the monitor functions take it: the 8-byte tSndCallback constant read as one 64-bit word,
// unaligned (ldl/ldr), and passed in one register.
struct sSndKey8 {
    int64_t v;
} __attribute__((packed));
extern "C" int cMonitor_MONITOR_Create_i(void*, int, int64_t, void*, int, int, int,
        int) __asm__("cMonitor_MONITOR_Create");
extern sSndKey8 D_004A36E8_p[] __asm__("D_004A36E8");

/**
 * Requests the PA's place announcement (speech 8388) for a rider, or schedules it for the rival challenges.
 *
 * Returns true without speech when PA speech is muted or replaying. In the game events kGAMEEVENT_RIVALTIME and
 * kGAMEEVENT_RIVALPOINTS (cSSXAudio_IsRivalEvent) with a rider it creates a 1000 ms monitor (cMonitor_MONITOR_Create) with the
 * callback D_004A36E8 (cSSXAudio_SpeakPlaceCallback) and the rider's AI index, and returns true. Events 6..11 (cSSXAudio_IsPeakChallengeEvent) return
 * true. With @p flag set, speech instance 0 must be ready (cSpeechSys_CanTakeSpeech), else false is returned. Without a rider, the
 * location must pass cSSXAudio_IsRaceEvent and the game mode must not be kGAMEMODE_FREERIDE, and the focus rider of view @p
 * which is used, its place bit coming from RaceRanking (0..4: 1..0x10, 5: 0x200). Riders with a cheat identity give
 * true. When request 8388 (identity 11) is queued, the speech hook SPCH_postRequestHook gets its packed id, the language bit, the
 * rider's character bit (cSSXAudio_GetRiderSubjectBit) and the place bit (cSSXAudio_GetRiderPlaceBit for a given rider).
 *
 * @param rider  the rider, or 0 for the focus rider of @p which
 * @param flag  nonzero to require speech instance 0 to be ready
 * @param which  the view whose focus rider is used without a rider
 * @return false when speech instance 0 was busy, else true
 */
bool cSSXAudio::SpeakPAPlace(cRider *rider, int flag, int which)
{
    int sel;
    int languageBit;
    int riderBit;
    int placeBit;

    if (IsPASpeechOn() == 0) {
        return true;
    }
    if (ReplayMode() != 0) {
        return true;
    }
    if (IsRivalEvent() != 0 && rider != 0) {
        sSndKey8 *key = &D_004A36E8_p[0];
        cBeing& being = *rider;
        cBankMonitor* dst = this;
        int idx = being.getAIIndex();
#ifdef HOST
        // The host passes the callback itself: D_004A36E8 holds it in g++ 2.95's member-pointer layout.
        dst->MONITOR_Create(1000, static_cast<tMonitorCallback>(&cSSXAudio::SpeakPlaceCallback), 0, idx, 0, 0, 0);
#else
        cMonitor_MONITOR_Create_i(dst, 1000, key->v, 0, idx, 0, 0, 0);
#endif /* HOST */
        return true;
    }
    if (IsPeakChallengeEvent() != 0) {
        return true;
    }
    if (flag != 0) {
        if (CanTakeSpeech(0) == 0) {
            return false;
        }
    }
    sel = 1;
    if (rider == 0) {
        if (IsRaceEvent() == 0) {
            return true;
        }
        if (IsFreeride() != 0) {
            return true;
        }
        sel = 0;
        rider = (cRider *)GetFocusRider(which);
    }
    if (rider->getCheatIdentity() != 0) {
        return true;
    }
    if (cSpeechSys_AddRequest_f(static_cast<cSpeechSys*>(this), 0, 8388, 0, 11, 0.0f, 0, 0) == 0) {
        return true;
    }
    languageBit = GetSpeechLanguage();
    riderBit = GetRiderSubjectBit(rider);
    if (sel != 0) {
        placeBit = GetRiderPlaceBit(rider);
    } else {
        switch ((unsigned int)rider->RaceRanking) {
        case 0:
            placeBit = 1;
            break;
        case 1:
            placeBit = 2;
            break;
        case 2:
            placeBit = 4;
            break;
        case 3:
            placeBit = 8;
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
    SPCH_postRequestHook_5(SPCH_makeKey(1, 0, 8388), 3, languageBit, riderBit, placeBit);
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakPARiderPlace);
#ifdef SKIP_ASM
// PORT: SPCH_postRequestHook is called with 5 args here (the unit's later declaration has 3).

/**
 * Requests the PA's speech line 8389 about a rider and its place, or schedules the place line for event types 4 and 5.
 *
 * Needs PA speech audible, no replay and no cheat identity. In game events 4 and 5 (cSSXAudio_IsRivalEvent) it only creates a
 * 1000 ms monitor (cMonitor_MONITOR_Create) with the callback cSSXAudio_SpeakPlaceCallback and the rider's AI index
 * (getAIIndex). Otherwise, when request 8389 (identity 11) is queued, the speech hook SPCH_postRequestHook gets its packed id,
 * the language bit, the rider's character bit (cSSXAudio_GetRiderSubjectBit) and its place bit (cSSXAudio_GetRiderPlaceBit).
 *
 * @param rider  the rider (cRider)
 */
void cSSXAudio::SpeakPARiderPlace(cRider* rider)
{
    if (IsPASpeechOn() == 0) return;
    if (ReplayMode() != 0) return;
    if (rider->getCheatIdentity() != 0) return;
    if (IsRivalEvent() != 0) {
        cBeing& being = *rider;
        cBankMonitor* bankMonitor = this;
        bankMonitor->MONITOR_Create(1000, static_cast<tMonitorCallback>(&cSSXAudio::SpeakPlaceCallback), 0,
                                    being.getAIIndex(), 0, 0, 0);
        return;
    }
    if (AddRequest(0, 8389, 0, 11, 0, 0, 0.0f) == 0) return;
    int languageBit = GetSpeechLanguage();
    int riderBit = GetRiderSubjectBit(rider);
    int placeBit = GetRiderPlaceBit(rider);
    SPCH_postRequestHook_5(SPCH_makeKey(1, 0, 8389), 3, languageBit, riderBit, placeBit);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakPAResult);
#ifdef SKIP_ASM
#include "fakematch.h"
#include "object/being.h"
extern "C" bool cSSXAudio_IsPASpeechOn(cSSXAudio* self);
extern "C" int cSSXAudio_GetSpeechLanguage(cSSXAudio* self);
// PORT: SPCH_postRequestHook is called with 5 args here (the unit's later declaration has 3).
extern void (*SPCH_postRequestHook_5)(void*, int, int, int, int) __asm__("SPCH_postRequestHook");
extern int cGameModeMan_iRanking[];

struct sSndRiderList3860 {
    void* r[8];
};

/**
 * Requests PA speech line 8391 announcing a result: the leading human rider's character and its place.
 *
 * Needs PA speech audible and no replay. In the multiplayer game path the second human is used when it ranks ahead
 * (cGameModeMan_iRanking[1] < cGameModeMan_iRanking[0]), else rider 0. When request 8391 (identity 11) is queued, the speech hook SPCH_postRequestHook
 * gets its packed id, the language bit, that rider's character bit (cSSXAudio_GetRiderSubjectBit, from cAI::Riders)
 * and a place value: 8 outside the multiplayer path when the reward interface's mLastEventMedal is 0, else 1, 2 or 4
 * for rank 0, 1 or 2 and 0 for any other rank. cSSXAudio_PlayScriptSpeechEvent calls it (event 7).
 */
// FAKEMATCH: FM_OPAQUE(lst) after `lst = cAI::Riders` (keeps combine from folding the member's +0x28 into the lw
// offset; retail computes addiu 0x28 / addu / lw 0); plain form 96.86%.
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
extern "C" void cSSXAudio_SpeakPAResult(cSSXAudio* self)
{
    if (cSSXAudio_IsPASpeechOn(self) == 0) return;
    if (cSSXAudio_ReplayMode(self) != 0) return;
    int n = 0;
    cBE_getInterface_Fv(cBE_getBE(), 0);
    signed char* newRaceBytes = (signed char*)((char*)&cBENewRaceInterface_newRace);
    if (newRaceBytes[0x49] == 2) {
        n = cGameModeMan_iRanking[1] < cGameModeMan_iRanking[0];
    }
    cSpeechSys& speechSys = *self;
    if (cSpeechSys_AddRequest((char*)&speechSys, 0, 8391, 0, 11, 0, 0, 0.0f) == 0) return;
    int languageBit = cSSXAudio_GetSpeechLanguage(self);
    sSndRiderList3860* lst = (sSndRiderList3860*)((cAI*)cAudioInterface_getAI())->Riders;
    FM_OPAQUE(lst);
    int riderBit = cSSXAudio_GetRiderSubjectBit_i(self, lst->r[n]);
    cBERewardInterface* reward = static_cast<cBERewardInterface*>(cBE_getInterface_Fv(cBE_getBE(), kInt_Reward));
    if (newRaceBytes[0x49] != 2 && reward->mLastEventMedal == 0) {
        n = 8;
    } else {
        n = cGameModeMan_iRanking[n];
        if (n == 0) {
            n = 1;
        } else if (n == 1) {
            n = 2;
        } else {
            int z = n != 2;
            n = 4;
            if (z) n = 0;
        }
    }
    SPCH_postRequestHook_5(SPCH_makeKey(1, 0, 8391), 3, languageBit, riderBit, n);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakPALine8379);
#ifdef SKIP_ASM
// 4-argument view of the SPCH_postRequestHook callback (the unit declares a 3-argument one).

/**
 * Requests PA speech line 8379 about the current location.
 *
 * Needs PA speech audible (cSSXAudio_IsPASpeechOn); the request goes to speech instance 0 with identity 11 and, when queued, the
 * speech hook SPCH_postRequestHook gets its packed id, the language bit and the location bit cSSXAudio_GetLocationSpeechBit(location, -1).
 * cSSXAudio_PlayScriptSpeechEvent (event 15) and cSSXAudio_StartEvent call it.
 */
void cSSXAudio::SpeakPALine8379()
{
    if (IsPASpeechOn() != 0) {
        if (AddRequest(0, 8379, 0, 11, 0, 0, 0.0f) != 0) {
            int languageBit = GetSpeechLanguage();
            int locationBit = GetLocationSpeechBit(
                    *cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)), -1);
            SPCH_postRequestHook_4(SPCH_makeKey(1, 0, 8379), 2, languageBit, locationBit);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_CheerOnStreamDoneCallback);
#ifdef SKIP_ASM
/**
 * Raises the crowd level 0 reaction when a monitored stream has finished; returns whether it did.
 *
 * Asks the sound driver for the status of the stream whose handle is at @p monitorInst + 0x1C (SNDSTRM_requeststatus
 * inside SNDSYS_entercritical / SNDSYS_leavecritical); a status word of kSNDREQUEST_Done calls cCrowdSys_PlayTrickCheer(self, 0,
 * 0) and returns true. The retail image has no direct reference to it.
 *
 * @param monitorInst  the monitor instance whose +0x1C holds the stream handle
 * @return true when the stream reported kSNDREQUEST_Done, else false
 */
bool cSSXAudio::CheerOnStreamDoneCallback(cMonitorInstance* monitorInst)
{
    int st[4];
    SNDSYS_entercritical();
    int status = SNDSTRM_requeststatus(monitorInst->mData1, st);
    SNDSYS_leavecritical();
    if (status >= 0) {
        if (st[0] == kSNDREQUEST_Done) {
            ((cCrowdSys*)this)->PlayTrickCheer(0, 0);
            return true;
        }
        return false;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakArcadeBoost);
#ifdef SKIP_ASM
/**
 * Raises arcade announcer event 8359 with a value, for the focus rider before the finish line.
 *
 * Needs ArcadeSpeech audible (cSSXAudio_IsArcadeSpeechOn), a rider that is the focus rider and not past the finish line, and no
 * replay. When request 8359 (speech instance 0, identity 12) is queued, the speech hook SPCH_postRequestHook gets its packed id
 * and @p eventValue. cRider_flagEventSpeedBoost and cRider_flagEventTrickBoost call it.
 *
 * @param obj  the rider (cRider)
 * @param eventValue  the value passed to the event
 */
void cSSXAudio::SpeakArcadeBoost(cRider* obj, int eventValue)
{
    if (IsArcadeSpeechOn() == 0) return;
    if (((void*)obj) == 0) return;
    int done = obj->mFinishTime >= 0.0f;
    if (done) return;
    cRider* focus = GetFocusRider(-1);
    PC_HOOK(snd_focus_rider, (struct cRider**)&focus); // PC: spectating, the watched rider (pc/net)
    if (((void*)obj) != focus) return;
    if (ReplayMode() != 0) return;
    if (AddRequest(0, 8359, 0, 0xC, 0, 0, 0.0f) != 0) {
        SPCH_postRequestHook_view(SPCH_makeKey(1, 0, 8359), 1, eventValue);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakArcadeResult);
#ifdef SKIP_ASM
/**
 * Raises arcade announcer event 8360 (an event result) for the focus rider.
 *
 * Needs ArcadeSpeech audible (cSSXAudio_IsArcadeSpeechOn), a rider that is the focus rider and no replay; unless @p resultBit is 2 the
 * rider must not be past the finish line. When request 8360 (speech instance 0, identity 12) is queued, the speech hook
 * SPCH_postRequestHook gets its packed id and @p resultBit. Values seen: 1 big challenge complete (cSSXAudio_BigChallengeComplete, rider 0), 2 time ran
 * out (cRider_updateFinishTest, after the did-not-finish finish), 4 / 8 / 0x10 max power at an uber level below 5, 5..9
 * or 10 (cSSXAudio_MaxPowerEvent).
 *
 * @param obj  the rider (cRider)
 * @param resultBit  the result bit passed to the event
 */
void cSSXAudio::SpeakArcadeResult(cRider* obj, int resultBit)
{
    if (IsArcadeSpeechOn() == 0) return;
    if (((void*)obj) == 0) return;
    if (resultBit != 2) {
        int done = obj->mFinishTime >= 0.0f;
        if (done) return;
    }
    cRider* focus = GetFocusRider(-1);
    PC_HOOK(snd_focus_rider, (struct cRider**)&focus); // PC: spectating, the watched rider (pc/net)
    if (((void*)obj) != focus) return;
    if (ReplayMode() != 0) return;
    if (AddRequest(0, 8360, 0, 0xC, 0, 0, 0.0f) != 0) {
        SPCH_postRequestHook_view(SPCH_makeKey(1, 0, 8360), 1, resultBit);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakArcadeCheckpoint);
#ifdef SKIP_ASM
/**
 * Raises arcade announcer event 8361 (a checkpoint reached) for a rider before the finish line.
 *
 * Needs ArcadeSpeech audible (cSSXAudio_IsArcadeSpeechOn), a rider not past the finish line, no replay and @p n nonzero; with
 * @p n other than 1 the rider must also be the focus rider. When request 8361 (speech instance 0, identity 12) is
 * queued, the speech hook SPCH_postRequestHook gets its packed id and @p n. cRiderMetrix_evCheckpoint calls it with 1 when a
 * checkpoint adds time (cGameModeMan_riderCheckpointHit).
 *
 * @param rider  the rider (cRider)
 * @param n  the value passed to the event (1 from the checkpoint); 0 does nothing
 */
void cSSXAudio::SpeakArcadeCheckpoint(cRider* rider, int n)
{
    float zero;
    if (IsArcadeSpeechOn() == 0) return;
    if (((char*)rider) == 0) return;
    float finishTime = rider->mFinishTime;
    zero = 0.0f;
    int done = finishTime >= zero;
    if (done) return;
    if (n != 1) {
        cRider* focus = GetFocusRider(-1);
        PC_HOOK(snd_focus_rider, (struct cRider**)&focus); // PC: spectating, the watched rider (pc/net)
        if (rider != focus) return;
    }
    if (ReplayMode() != 0) return;
    if (n == 0) return;
    if (AddRequest(0, 8361, 0, 0xC, 0, 0, zero) != 0) {
        SPCH_postRequestHook_view(SPCH_makeKey(1, 0, 8361), 1, n);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakArcadeUberMilestone);
#ifdef SKIP_ASM
/**
 * Raises arcade announcer event 8499 (an uber trick milestone) for a rider before the finish line.
 *
 * Needs ArcadeSpeech audible (cSSXAudio_IsArcadeSpeechOn), a rider not past the finish line and no replay. When request 8499 (speech
 * instance 0, identity 12) is queued, the speech hook SPCH_postRequestHook gets its packed id and @p ev: 1 when the landed uber
 * tricks pass 4 (cSSXAudio_LandedUberTrick), 2 when the focus rider's uber level reaches 10 (cSSXAudio_UpdateLandedUber), 8 for a
 * monster combo (cSSXAudio_LandedMonsterCombo).
 *
 * @param obj  the rider (cRider)
 * @param ev  the milestone bit passed to the event
 */
void cSSXAudio::SpeakArcadeUberMilestone(cRider* obj, int ev)
{
    if (IsArcadeSpeechOn() == 0) return;
    if (((void*)obj) == 0) return;
    int done = obj->mFinishTime >= 0.0f;
    if (done) return;
    if (ReplayMode() != 0) return;
    // PC: subtle monster tricks: a monster trick's sting at once, on a stream of its own (pc/monstertricks.cpp)
    if (PC_HOOK_HANDLED(monster_speech, (struct cSSXAudio*)this, ev)) return;
    if (AddRequest(0, 8499, 0, 0xC, 0, 0, 0.0f) != 0) {
        SPCH_postRequestHook_view(SPCH_makeKey(1, 0, 8499), 1, ev);
        PC_HOOK(arcade_milestone, ev); // PC: a monster trick's speech, cut short (pc/monstertricks.cpp)
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakArcadeMultiplier);
#ifdef SKIP_ASM
/**
 * Raises arcade announcer event 8517 (a multiplier icon collected) for a rider before the finish line.
 *
 * Needs ArcadeSpeech audible (cSSXAudio_IsArcadeSpeechOn), a rider not past the finish line and no replay. When request 8517 (speech
 * instance 0, identity 12) is queued, the speech hook SPCH_postRequestHook gets its packed id and @p ev. cSSXAudio_PlayIconSound
 * passes 1, 2, 4 or 8 for a multiplier icon of 2, 3, 5 or 10.
 *
 * @param obj  the rider (cRider)
 * @param ev  the multiplier bit passed to the event
 */
void cSSXAudio::SpeakArcadeMultiplier(cRider* obj, int ev)
{
    if (IsArcadeSpeechOn() == 0) return;
    if (((void*)obj) == 0) return;
    int done = obj->mFinishTime >= 0.0f;
    if (done) return;
    if (ReplayMode() != 0) return;
    if (AddRequest(0, 8517, 0, 0xC, 0, 0, 0.0f) != 0) {
        SPCH_postRequestHook_view(SPCH_makeKey(1, 0, 8517), 1, ev);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsAtHub);
#ifdef SKIP_ASM
extern "C" bool cSSXAudio_IsHubLocation(cSSXAudio* self, unsigned int a1);

/**
 * Tells whether the current location (cBENewRaceInterface_getLocation) is one of 17..21, the hubs kLOCATION_HUB_A ..
 * kLOCATION_HUB_E (cSSXAudio_IsHubLocation).
 *
 * @return 1 or 0
 */
int cSSXAudio::IsAtHub()
{
    return IsHubLocation(*cBENewRaceInterface_getLocation(cBE::getBE()->getInterface(0)));
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsHubLocation);
#ifdef SKIP_ASM
/**
 * Tells whether a location id is one of 17..21 (kLOCATION_HUB_A .. kLOCATION_HUB_E), the locations that span several
 * peaks (cSSXAudio_GetLocationSpeechBit splits them).
 *
 * @param location  the location id
 * @return true or false
 */
bool cSSXAudio::IsHubLocation(unsigned int location)
{
    return location - 17 < 5;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsInBackCountry);
#ifdef SKIP_ASM
extern "C" bool cSSXAudio_IsBackCountryLocation(cSSXAudio* self, unsigned int a1);

/**
 * Tells whether the current location (cBENewRaceInterface_getLocation) is one of 14..16, the back-country locations
 * kLOCATION_ABC1 .. kLOCATION_EBC3 (cSSXAudio_IsBackCountryLocation).
 *
 * @return 1 or 0
 */
int cSSXAudio::IsInBackCountry()
{
    return IsBackCountryLocation(*cBENewRaceInterface_getLocation(cBE::getBE()->getInterface(0)));
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsBackCountryLocation);
#ifdef SKIP_ASM
/**
 * Tells whether a location id is one of 14..16 (kLOCATION_ABC1 .. kLOCATION_EBC3), one per peak (cSSXAudio_GetLocationPeakBit gives
 * them peaks 1, 2 and 3).
 *
 * @param location  the location id
 * @return true or false
 */
bool cSSXAudio::IsBackCountryLocation(unsigned int location)
{
    return location - 0xe < 3;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsFreeride);
#ifdef SKIP_ASM
/**
 * Tells whether the race's game mode (cBENewRaceInterface_newRace.cGameMode) is kGAMEMODE_FREERIDE.
 *
 * @return true or false
 */
bool cSSXAudio::IsFreeride()
{
    cBE::getBE()->getInterface(0);
    return cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_FREERIDE;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsRaceEvent);
#ifdef SKIP_ASM
extern "C" bool cSSXAudio_IsRaceLocation(void* self, unsigned int a1);

/**
 * Tells whether the race is of the first kind: a location in 0..4 (the race courses, cSSXAudio_IsRaceLocation) or game mode
 * kGAMEMODE_RACE or kGAMEMODE_TIMECHALLENGE.
 *
 * @return true or false
 */
bool cSSXAudio::IsRaceEvent()
{
    if (IsRaceLocation(*cBENewRaceInterface_getLocation(cBE::getBE()->getInterface(0))) != 0) {
        return true;
    }
    if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_RACE) {
        return true;
    }
    return cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_TIMECHALLENGE;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsRaceLocation);
#ifdef SKIP_ASM
/**
 * Tells whether a location id is one of 0..4 (the race courses, which cSSXAudio_IsRaceEvent pairs with game modes
 * kGAMEMODE_RACE and kGAMEMODE_TIMECHALLENGE).
 *
 * @param location  the location id
 * @return true or false
 */
bool cSSXAudio::IsRaceLocation(unsigned int location)
{
    return location < 5;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsSlopestyleEvent);
#ifdef SKIP_ASM
extern "C" bool cSSXAudio_IsSlopestyleLocation(cSSXAudio* self, unsigned int a1);

/**
 * Tells whether the race is of the second kind: a location in 5..7 (the slopestyle courses, cSSXAudio_IsSlopestyleLocation) or game mode
 * kGAMEMODE_SLOPESTYLE or kGAMEMODE_PNTSCHALLENGE.
 *
 * @return 1 or 0
 */
int cSSXAudio::IsSlopestyleEvent()
{
    if (IsSlopestyleLocation(*cBENewRaceInterface_getLocation(cBE::getBE()->getInterface(0))) != 0) {
        return 1;
    }
    if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_SLOPESTYLE) {
        return 1;
    }
    int isMode6 = 0;
    if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_PNTSCHALLENGE) {
        isMode6 = 1;
    }
    return isMode6;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsSlopestyleLocation);
#ifdef SKIP_ASM
/**
 * Tells whether a location id is one of 5..7 (the slopestyle courses, which cSSXAudio_IsSlopestyleEvent pairs with game modes
 * kGAMEMODE_SLOPESTYLE and kGAMEMODE_PNTSCHALLENGE).
 *
 * @param location  the location id
 * @return true or false
 */
bool cSSXAudio::IsSlopestyleLocation(unsigned int location)
{
    return location - 5 < 3;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsBigAirEvent);
#ifdef SKIP_ASM
extern "C" bool cSSXAudio_IsBigAirLocation(void* self, unsigned int a1);

/**
 * Tells whether the race is of the third kind: a location in 8..10 (the big-air courses, cSSXAudio_IsBigAirLocation) or game mode
 * kGAMEMODE_BIGAIR.
 *
 * @return true or false
 */
bool cSSXAudio::IsBigAirEvent()
{
    if (IsBigAirLocation(*cBENewRaceInterface_getLocation(cBE::getBE()->getInterface(0))) != 0) {
        return true;
    }
    return cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_BIGAIR;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsBigAirLocation);
#ifdef SKIP_ASM
/**
 * Tells whether a location id is one of 8..10 (the big-air courses, which cSSXAudio_IsBigAirEvent pairs with game mode
 * kGAMEMODE_BIGAIR).
 *
 * @param location  the location id
 * @return true or false
 */
bool cSSXAudio::IsBigAirLocation(unsigned int location)
{
    return location - 8 < 3;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsHalfpipeEvent);
#ifdef SKIP_ASM
extern "C" bool cSSXAudio_IsHalfpipeLocation(void* self, unsigned int a1);

/**
 * Tells whether the race is of the fourth kind: a location in 11..13 (the half pipes, cSSXAudio_IsHalfpipeLocation) or game mode
 * kGAMEMODE_HALFPIPE.
 *
 * @return true or false
 */
bool cSSXAudio::IsHalfpipeEvent()
{
    if (IsHalfpipeLocation(*cBENewRaceInterface_getLocation(cBE::getBE()->getInterface(0))) != 0) {
        return true;
    }
    return cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_HALFPIPE;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsHalfpipeLocation);
#ifdef SKIP_ASM
/**
 * Tells whether a location id is one of 11..13 (the half pipes, which cSSXAudio_IsHalfpipeEvent pairs with game mode
 * kGAMEMODE_HALFPIPE).
 *
 * @param location  the location id
 * @return true or false
 */
bool cSSXAudio::IsHalfpipeLocation(unsigned int location)
{
    return location - 11 < 3;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsRivalEvent);
#ifdef SKIP_ASM
/**
 * Tells whether the race's game event (cBENewRaceInterface_newRace.cGameEvent) is kGAMEEVENT_RIVALTIME or
 * kGAMEEVENT_RIVALPOINTS.
 *
 * In those events the place lines are deferred through a monitor (cSSXAudio_SpeakPAPlace, cSSXAudio_SpeakPARiderPlace) and cSSXAudio_SpeakPlace uses
 * place mode 2.
 *
 * @return true or false
 */
bool cSSXAudio::IsRivalEvent()
{
    cBE::getBE()->getInterface(0);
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
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsRivalTimeEvent);
#ifdef SKIP_ASM
/**
 * Tells whether the race's game event (newRace.cGameEvent) is kGAMEEVENT_RIVALTIME; cSSXAudio_ChangePosition uses it
 * outside game mode kGAMEMODE_RACE.
 *
 * @return true or false
 */
bool cSSXAudio::IsRivalTimeEvent()
{
    cBE::getBE()->getInterface(0);
    return cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_RIVALTIME;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsPeakChallengeEvent);
#ifdef SKIP_ASM
/**
 * Tells whether the race's game event (newRace.cGameEvent) is one of 6..11, kGAMEEVENT_TIME_PEAK1 ..
 * kGAMEEVENT_POINTS_PEAK3 (cSSXAudio_IsPeakTimeEvent and cSSXAudio_IsPeakPointsEvent split them).
 *
 * In these events cSSXAudio_SpeakPAPlace makes no place announcement; the music code checks it too.
 *
 * @return true or false
 */
bool cSSXAudio::IsPeakChallengeEvent()
{
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGameEvent >= 6) {
        if (cBENewRaceInterface_newRace.cGameEvent <= 11) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsPeakTimeEvent);
#ifdef SKIP_ASM
/**
 * Tells whether the race's game event (newRace.cGameEvent) is one of 6..8, kGAMEEVENT_TIME_PEAK1 ..
 * kGAMEEVENT_TIME_PEAK3; cSSXAudio_GetSongCategory uses it.
 *
 * @return true or false
 */
bool cSSXAudio::IsPeakTimeEvent()
{
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGameEvent >= 6) {
        if (cBENewRaceInterface_newRace.cGameEvent <= 8) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsPeakPointsEvent);
#ifdef SKIP_ASM
/**
 * Tells whether the race's game event (newRace.cGameEvent) is one of 9..11, kGAMEEVENT_POINTS_PEAK1 ..
 * kGAMEEVENT_POINTS_PEAK3; cSSXAudio_GetSongCategory uses it.
 *
 * @return true or false
 */
bool cSSXAudio::IsPeakPointsEvent()
{
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGameEvent >= 9) {
        if (cBENewRaceInterface_newRace.cGameEvent <= 11) {
            return true;
        }
    }
    return false;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_PlayPendingDJLine);
#ifdef SKIP_ASM
/**
 * Plays the most urgent pending DJ line when speech instance 0 is free, then any pending place line.
 *
 * Fills slot 4 of cSSXAudio's cSpeechSys vtable (cSSXAudio_cSpeechSys_vtbl); cSpeechInstance_Update calls it while the speech instance is idle.
 * The first set pending flag, in this order, is cleared and its line played: mPendingChoiceLine cSSXAudio_SpeakDJChoiceLine(0, 0),
 * mPendingPeakLine8491 cSSXAudio_SpeakDJLine8491, mPendingPeakLine8378 cSSXAudio_SpeakDJLine8378, mPendingLine8492 cSSXAudio_SpeakDJLine8492,
 * mPendingLocationLine cSSXAudio_SpeakDJLine8493, mRiderRemarkPending cSSXAudio_SpeakScriptEventType0(0, 0), mSongAnnouncePending
 * cSSXAudio_SpeakDJSongAnnouncement(mSongAnnounceNum), mPendingBetweenEventsLine and mPendingBetweenEventsLine2 cSSXAudio_SpeakDJBetweenEvents(0),
 * mPendingBonusBetweenEventsLine cSSXAudio_SpeakDJBetweenEvents(1), mPendingLocationPartLine cSSXAudio_SpeakDJCurrentLocation(mPendingLocationPart),
 * mPendingLine8422 cSSXAudio_SpeakDJLine8422. Independently, mPendingPlaceLine requests the place line cSSXAudio_SpeakPlace for the cAI's
 * rider mPlaceLineRider (when there is one) and is cleared.
 */
void cSSXAudio::PlayPendingDJLine()
{
    if (mPendingChoiceLine != 0) {
        SpeakDJChoiceLine(0, 0);
        mPendingChoiceLine = 0;
    } else if (mPendingPeakLine8491 != 0) {
        SpeakDJLine8491();
        mPendingPeakLine8491 = 0;
    } else if (mPendingPeakLine8378 != 0) {
        SpeakDJLine8378();
        mPendingPeakLine8378 = 0;
    } else if (mPendingLine8492 != 0) {
        SpeakDJLine8492();
        mPendingLine8492 = 0;
    } else if (mPendingLocationLine != 0) {
        SpeakDJLine8493();
        mPendingLocationLine = 0;
    } else if (mRiderRemarkPending != 0) {
        SpeakScriptEventType0(0, 0);
        mRiderRemarkPending = 0;
    } else if (mSongAnnouncePending != 0) {
        SpeakDJSongAnnouncement(mSongAnnounceNum);
        mSongAnnouncePending = 0;
    } else if (mPendingBetweenEventsLine != 0) {
        SpeakDJBetweenEvents(0);
        mPendingBetweenEventsLine = 0;
    } else if (mPendingBetweenEventsLine2 != 0) {
        SpeakDJBetweenEvents(0);
        mPendingBetweenEventsLine2 = 0;
    } else if (mPendingBonusBetweenEventsLine != 0) {
        SpeakDJBetweenEvents(1);
        mPendingBonusBetweenEventsLine = 0;
    } else if (mPendingLocationPartLine != 0) {
        SpeakDJCurrentLocation(mPendingLocationPart);
        mPendingLocationPartLine = 0;
    } else if (mPendingLine8422 != 0) {
        SpeakDJLine8422();
        mPendingLine8422 = 0;
    }
    if (mPendingPlaceLine != 0) {
        cRider* rider = ((cAI*)cAudioInterface_getAI())->Riders[mPlaceLineRider];
        if (rider != 0) {
            SpeakPlace(rider);
        }
        mPendingPlaceLine = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_ClearPendingLines);
#ifdef SKIP_ASM
/**
 * Clears every pending DJ / place line flag that cSSXAudio_PlayPendingDJLine checks (mPendingLine8422 .. mRiderRemarkPending, plus
 * mPendingOtherLine).
 *
 * cSSXAudio_InGameDeInit, cSSXAudio_ResumeAudio and cSSXAudio_HandleMusicEvent call it.
 */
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
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_ResetEventResult);
#ifdef SKIP_ASM
/**
 * Resets the event-result tracking the DJ comments on after an event.
 *
 * Clears the pending flag mEventResultPending, the allow flag mEventFinished and the frag and uber-trick sums
 * (mEventResultFrags, mEventResultUberTricks), sets the place mEventResultPlace and the location mEventResultLocation
 * to -1, the last location mLastTransportTrack to 23 (none) and, with @p flag set, the last result line
 * mLastEventResultLine to -1. The constructor calls it with 1 and cSSXAudio_RecordHeatResult with 0 in heat 1.
 *
 * @param flag  nonzero to also forget the last result line played
 */
void cSSXAudio::ResetEventResult(int flag)
{
    mEventResultPending = 0;
    mEventFinished = 0;
    mEventResultFrags = 0;
    mEventResultUberTricks = 0;
    mEventResultPlace = -1;
    mEventResultLocation = -1;
    if (flag) {
        mLastEventResultLine = -1;
    }
    mLastTransportTrack = 23;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_RecordHeatResult);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_AddHeatResult(cSSXAudio* self, int id, int a, int b, int c);

/**
 * Records rider 0's result of the heat for the DJ's event-result lines (cSSXAudio_AddHeatResult).
 *
 * In the first heat (cGameModeMan iHeatNum kHeat1) it first resets the tracking (cSSXAudio_ResetEventResult(self, 0)). Passes rider
 * 0's rank cGameModeMan_iRanking[0], its frags (the metrix Totals.NumFrags, only when cSSXAudio_IsRaceEvent holds, else 0), its
 * uber tricks (Totals.NumUberTricks) and whether it finished (mDidNotFinish == 0). cSSXAudio_OnFinishEvent calls it.
 */
void cSSXAudio::RecordHeatResult()
{
    if (SSXApp->GameModeMan->iHeatNum == cGameModeMan::kHeat1) {
        ResetEventResult(0);
    }
    int id = cGameModeMan_iRanking[0];
    cRider* rider = ((cAI*)cAudioInterface_getAI())->Riders[0];
    int fragCount;
    if (IsRaceEvent() != 0) {
        fragCount = rider->mMetrix->Totals.NumFrags;
    } else {
        fragCount = 0;
    }
    AddHeatResult(id, fragCount, rider->mMetrix->Totals.NumUberTricks, rider->mDidNotFinish ^ 1);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_AddHeatResult);
#ifdef SKIP_ASM
/**
 * Adds one heat's result to the event-result tracking, and on the event's last heat marks the result as pending.
 *
 * On the last heat (bIsLastHeat, or iNextHeat not above iHeatNum) it sets mEventResultPending, sets mEventFinished when
 * @p finished is set and the heat is cGameModeMan::kFinalHeat, and stores the place (mEventResultPlace) and the current
 * location (mEventResultLocation). The frag and uber-trick counts are always added to mEventResultFrags and
 * mEventResultUberTricks. cSSXAudio_SpeakDJEventResult picks the line from these.
 *
 * @param rank  the rider's rank (0 = first)
 * @param frags  the frags of the heat
 * @param uberTricks  the uber tricks of the heat
 * @param finished  nonzero when the rider finished
 */
void cSSXAudio::AddHeatResult(int rank, int frags, int uberTricks, int finished)
{
    cGameModeMan* gameModeMan = SSXApp->GameModeMan;
    if (gameModeMan->bIsLastHeat != 0 || gameModeMan->iNextHeat <= gameModeMan->iHeatNum) {
        mEventResultPending = 1;
        if (finished != 0 && gameModeMan->iHeatNum == cGameModeMan::kFinalHeat) {
            mEventFinished = 1;
        }
        mEventResultPlace = rank;
        mEventResultLocation = *cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0));
    }
    mEventResultFrags += frags;
    mEventResultUberTricks += uberTricks;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_HasTransportTrackChanged);
#ifdef SKIP_ASM
/**
 * Tells whether the track recorded at the last transport start (mLastTransportTrack) is set (not kMAX_LOCATIONS) and
 * differs from the current one.
 *
 * cSSXAudio_HandleMusicEvent uses it.
 *
 * @return true or false
 */
bool cSSXAudio::HasTransportTrackChanged()
{
    int id = *cBENewRaceInterface_getLocation(cBE::getBE()->getInterface(0));
    int cur = mLastTransportTrack;
    if (id == cur || cur == kMAX_LOCATIONS) {
        return false;
    }
    return true;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_SpeakDJEventResult);
#ifdef SKIP_ASM
// bank-monitor method: returns BXrand()

/**
 * Plays the DJ's comment on the last event's result when one is pending; returns whether a line was played.
 *
 * With mEventResultPending set it is cleared and up to three results qualify when mEventFinished (the rider finished
 * the final heat) allows: first place (mEventResultPlace == 0), 5 or more frags (mEventResultFrags), or at least 27
 * uber tricks (24 outside the locations 0..7 and 11..13; mEventResultUberTricks). None qualifying: when mInTransport is
 * set and a last location mLastTransportTrack is known, it plays cSSXAudio_SpeakDJBetweenEvents(0) for locations 17..21, cSSXAudio_SpeakDJLine8425
 * for 14..16, else cSSXAudio_SpeakDJLocation, and returns true (false otherwise). With two or more, the result played last time
 * (mLastEventResultLine) is dropped. One is picked at random (cSoundSys_SndRand): cSSXAudio_SpeakDJWinner (first place),
 * cSSXAudio_SpeakDJFragsResult (frags) or cSSXAudio_SpeakDJUberTricksResult (uber tricks) with mEventResultLocation, and remembered in
 * mLastEventResultLine. cSSXAudio_SpeakDJBetweenEvents calls it before choosing a between-events line.
 *
 * @return true when a line was played, else false
 */
bool cSSXAudio::SpeakDJEventResult()
{
    if (mEventResultPending != 0) {
        mEventResultPending = 0;
        int flags[3];
        int i;
        for (i = 2; i >= 0; i--) {
            flags[i] = 0;
        }
        int n = 0;
        if (mEventFinished != 0) {
            if (mEventResultPlace == 0) {
                flags[0] = 1;
                n = 1;
            }
            if (mEventResultFrags >= 5) {
                flags[1] = 1;
                n++;
            }
            int lim;
            if (IsRaceLocation(mEventResultLocation)) {
                lim = 27;
            } else if (IsSlopestyleLocation(mEventResultLocation)) {
                lim = 27;
            } else {
                lim = IsHalfpipeLocation(mEventResultLocation) ? 27 : 0x18;
            }
            if (mEventResultUberTricks >= lim) {
                flags[2] = 1;
                n++;
            }
        }
        mEventFinished = 0;
        if (n == 0) {
            if (mInTransport != 0) {
                int cur = mLastTransportTrack;
                if (cur != kMAX_LOCATIONS) {
                    if (IsHubLocation(cur)) {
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
        if (n >= 2) {
            int last = mLastEventResultLine;
            if (last != -1 && flags[last] != 0) {
                flags[last] = 0;
                n--;
            }
        }
        int pick = -1;
        int k = ((unsigned int)SndRand() & 0x7FFF)
                * n / 0x7FFF + 1;
        while (k > 0) {
            pick++;
            if (flags[pick]) {
                k--;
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
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_BeginScriptedDJLine);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Marks a scripted DJ moment for 30 seconds: sets mScriptedDJLine and starts a 30000 ms monitor that clears it.
 *
 * The monitor (cMonitor_MONITOR_Create) has the callback cSSXAudio_EndScriptedDJLineCallback. While mScriptedDJLine is
 * set, cSSXAudio_IsScriptedDJLinePlaying reports a playing DJ line, so cSSXAudio_HandleMusicEvent leaves speech
 * instance 0 alone. The script command SectionFunc calls it with its action 3 (cGame_setState(game, 0xE, 2, 0)).
 */
void cSSXAudio::BeginScriptedDJLine()
{
    mScriptedDJLine = 1;
    static_cast<cBankMonitor*>(this)->MONITOR_Create(30000, (tMonitorCallback)&cSSXAudio::EndScriptedDJLineCallback,
                                                     0, 0, 0, 0, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_IsScriptedDJLinePlaying);
#ifdef SKIP_ASM
/**
 * Tells whether a scripted DJ line is playing: mScriptedDJLine is set (cSSXAudio_BeginScriptedDJLine) and speech instance 0 says
 * identity 10.
 *
 * Uses cSSXAudio_IsCharacterSpeaking(self, 10). cSSXAudio_HandleMusicEvent checks it before it interrupts the speech.
 *
 * @return true or false
 */
bool cSSXAudio::IsScriptedDJLinePlaying()
{
    if (mScriptedDJLine != 0) {
        return IsCharacterSpeaking(10) != 0;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_EndScriptedDJLineCallback);
#ifdef SKIP_ASM
/**
 * Monitor callback: ends the scripted DJ moment by clearing mScriptedDJLine; returns 1.
 *
 * cSSXAudio_BeginScriptedDJLine installs it with a 30 s delay.
 *
 * @return 1
 */
int cSSXAudio::EndScriptedDJLineCallback()
{
    mScriptedDJLine = 0;
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_ScheduleDJOpening);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Schedules the DJ's opening for the event in the world-circuit path, 2 ms later through cSSXAudio_HandleMusicChangeEvent.
 *
 * Only when mFirstTimeOnPeak is 0 and the game path (newRace.cGamePath) is 0. At the locations 17..21 (cSSXAudio_IsAtHub)
 * it sets mLastMusicState to 13 (cSSXAudio_SetLastMusicState) and creates a monitor (cMonitor_MONITOR_Create) with the callback
 * cSSXAudio_HandleMusicChangeEvent and kind 2; elsewhere the kind is 4 with the current song value
 * (cMusicSys_GetCurrentSongSedValue) as its argument. cSSXAudio_InGameInit calls it.
 */
void cSSXAudio::ScheduleDJOpening()
{
    cBE::getBE()->getInterface(0);
    if (mFirstTimeOnPeak == 0 && cBENewRaceInterface_newRace.cGamePath == 0) {
        if (IsAtHub() != 0) {
            SetLastMusicState(13);
            static_cast<cBankMonitor*>(this)->MONITOR_Create(2,
                static_cast<tMonitorCallback>(&cSSXAudio::HandleMusicChangeEvent), 0, 2, 0, 0, 0);
        } else {
            cBankMonitor* bankMonitor = this;
            bankMonitor->MONITOR_Create(2, static_cast<tMonitorCallback>(&cSSXAudio::HandleMusicChangeEvent), 0, 4,
                                        static_cast<cMusicSys*>(this)->GetCurrentSongSedValue(), 0, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSpeech", cSSXAudio_StopSpeechForPkTrans);
#ifdef SKIP_ASM
/**
 * Stops speech instance 0 (cSpeechSys_PurgeInstance) when the current song's tag (cMusicSys_GetSongTag) is kSONGTAG_PkTrans.
 *
 * cSSXAudio_HandleMusicEvent sets that tag when it starts the "pktrans" stream. cGFTrackStartState_gainFocus calls it.
 */
void cSSXAudio::StopSpeechForPkTrans()
{
    if (GetSongTag() == kSONGTAG_PkTrans) {
        PurgeInstance(0);
    }
}
#endif
