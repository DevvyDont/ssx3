#include "common.h"
#include "scripter/scriptobjtransition.h"
#include "camera/camera.h"
#include "camera/cameracontroller.h"
#include "camera/script/scriptcontroller.h"
#include "visualfx/transitionobj.h"
#include "sound/ssxaudio.h"
#include "sound/streamsys.h"
#include "sound/bankmanager.h"
#include "ui/uiengine.h"
#include "scripter/scriptobjevent.h"
#include "scripter/scriptobjrider.h"
#include "ai/player.h"
#include "inseq/scriptplayerentity.h"
#include "scripter/scriptobjcamera.h"
#include "scripter/scriptobj.h"
#include "scripter/scsndmgr.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/computer.h"
#include "be/be.h"
#include "be/belibrary.h"
#include "camera/race/racecontroller.h"
#include "main/sectionman.h"
#include "visualfx/renderstateman.h"
#include "wscript/wscriptman.h"
#include "bx/memory.h"
#include "scripter/scriptdbobject.h"
#include "sound/audiointerface.h"
#include "sound/crowdsys.h"

#ifdef SKIP_ASM
extern "C" void Update__15cScriptObjEvent(cScriptObjEvent* self);
extern "C" tBELocationDB* getLocation__C19cBENewRaceInterface(void* iface);
tSSXScriptHeader* GetSSXScriptHeader(void* pPlayer) __asm__("GetSSXScriptHeader__FPv");
extern "C" void GetSSXGameEventFrame(void* pPlayer, tSSXFrameGameEvent* out);
#endif

//100%
INCLUDE_ASM("scripter/scriptobjevent", __15cScriptObjEvent);
#ifdef SKIP_ASM
/**
 * Constructs the event script object: a script entity plus a type-5 (event) script object with no abort scripts, no
 * speech state, no sound bank and its four sound slots empty (sound ID -1, handle -1, no end flag).
 */
cScriptObjEvent::cScriptObjEvent() : cScriptObject(keScriptObjectType_Event)
{
    mNumAbortWorldScripts = 0;
    mHasTriggeredSpeechEvents = 0;
    mCheckForStopOnSpeechEnd = 0;
    mpSoundBankInfo = 0;
    for (int i = 0; i < 4; i++) {
        tScriptObjEventSound* trigger = &((&mSounds[0]))[i];
        trigger->soundID = -1;
        trigger->soundHandle = -1;
        trigger->endSound = 0;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjevent", Update__15cScriptObjEvent);
#ifdef SKIP_ASM
/**
 * Per-frame update of the script event object: stops or forgets its event sounds and handles a pending stop on speech
 * end.
 *
 * For each of the 4 sound slots (+0xBC; ID, count, target; On Tour mSounds) holding a sound ID (>= 0): a slot whose
 * count word is non-zero is stopped (cBankMonitor_BANKMONITOR_StopHandle on the audio system's bank monitor,
 * cAudioInterface::bxAudio() +0x118 then +0x1D8) and cleared; any other slot is cleared once
 * cBankMonitor_BANKMONITOR_GetHandle no longer finds the sound. If the flag at +0xF4 (On Tour mCheckForStopOnSpeechEnd)
 * is set it is cleared, and when cSpeechSys::CanTakeSpeech(audio + 0x5560, 0) returns non-zero the playing NIS list's scripts are
 * skipped (cSSXScriptEngine_SkipNISListScripts).
 */
void cScriptObjEvent::Update()
{
    cSSXAudio* snd = cAudioInterface::bxAudio();
    for (int i = 0; i < 4; i++) {
        tScriptObjEventSound* soundSlot = &((&mSounds[0]))[i];
        if (soundSlot->soundHandle >= 0) {
            if (soundSlot->endSound != 0) {
                snd->BANKMONITOR_StopHandle(
                        soundSlot->soundHandle, 1, 0.0f);
                soundSlot->soundID = -1;
                soundSlot->soundHandle = -1;
                soundSlot->endSound = 0;
            } else if (snd->BANKMONITOR_GetHandle(
                                                       soundSlot->soundHandle, 1) == 0) {
                soundSlot->soundID = -1;
                soundSlot->soundHandle = -1;
                soundSlot->endSound = 0;
            }
        }
    }
    if (mCheckForStopOnSpeechEnd != 0) {
        mCheckForStopOnSpeechEnd = 0;
        if (snd->CanTakeSpeech(0) != 0) {
            ScriptEngine->SkipNISListScripts(ScriptEngine->mPlayingNISList, 1, true);
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjevent", OnStartObjectUse__15cScriptObjEventi);
#ifdef SKIP_ASM
// PORT: cSSXScriptEngine::GetSoundBankInfo is declared (void*) but forwards a key in $5.


/**
 * Takes the script event object into use: resets its event state and binds the script's sound bank.
 *
 * Runs the base cScriptObject::OnStartObjectUse (one more use), clears mNumAbortWorldScripts,
 * mHasTriggeredSpeechEvents and mCheckForStopOnSpeechEnd, binds the sound bank info (mpSoundBankInfo) with
 * cSSXScriptEngine::GetSoundBankInfo for the bank of the playing script (+0x1C of the GetSSXScriptHeader header)
 * and empties the 4 sound slots at +0xBC (ID -1, count 0, target -1).
 *
 * @param playerID  the player that takes the object
 */
void cScriptObjEvent::OnStartObjectUse(int playerID)
{
    int i;
    cScriptObject::OnStartObjectUse(playerID);
    mNumAbortWorldScripts = 0;
    mHasTriggeredSpeechEvents = 0;
    mCheckForStopOnSpeechEnd = 0;
    tSSXScriptHeader* info = (tSSXScriptHeader*)((char*)GetSSXScriptHeader(mpEntity->mpOwner));
    int key = info->bankNum;
    mpSoundBankInfo = (tScriptSoundBankInfo*)ScriptEngine->GetSoundBankInfo(key);
    tScriptObjEventSound* soundSlot = ((&mSounds[0]));
    for (i = 3; i >= 0; i--) {
        soundSlot->soundID = -1;
        soundSlot->soundHandle = -1;
        soundSlot->endSound = 0;
        soundSlot++;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/scriptobjevent", OnEndObjectUse__15cScriptObjEventi);
#ifdef SKIP_ASM
extern void* cWScriptMan_TheWScriptMan;

/**
 * Takes the script event object out of use: runs its abort world scripts, stops its sounds and clears its event state.
 *
 * After the base cScriptObject::OnEndObjectUse (one use less): runs each recorded abort world script (+0x1C, On
 * Tour mAbortWorldScripts: hash, world section; count +0xEC, mNumAbortWorldScripts) with cWScriptMan::runFunc; when
 * speech was triggered (+0xF0, mHasTriggeredSpeechEvents) calls func_002A1BD0 on the audio interface; stops each of the
 * 4 sound slots (+0xBC, mSounds) holding a handle (cBankMonitor_BANKMONITOR_StopHandle on the audio system's bank
 * monitor) and resets all four (handle -1, end flag 0, sound ID -1). When the entity's game-event frame
 * (GetSSXGameEventFrame) has an enviro-state list (+0x24), the render-state flag cRenderStateMan::m_indoor is cleared.
 * Finally clears +0xEC, +0xF0, +0xF4 (mCheckForStopOnSpeechEnd) and the sound bank info (+0xF8).
 *
 * @param playerID  the player that stops using the object
 */
void cScriptObjEvent::OnEndObjectUse(int playerID)
{
    tSSXFrameGameEvent info;
    cScriptObject::OnEndObjectUse(playerID);
    for (int i = 0; i < mNumAbortWorldScripts; i++) {
        ((cWScriptMan*)cWScriptMan_TheWScriptMan)->runFunc(mAbortWorldScripts[i].worldSectionID,
                                                           mAbortWorldScripts[i].hashID);
    }
    if (mHasTriggeredSpeechEvents != 0) {
        func_002A1BD0(cAudioInterface::bxAudio());
    }
    for (int i = 0; i < 4; i++) {
        int id = mSounds[i].soundHandle;
        if (id >= 0) {
            cAudioInterface::bxAudio()->BANKMONITOR_StopHandle(
                    id, 1, 0.0f);
        }
        tScriptObjEventSound* soundSlot = &mSounds[i];
        soundSlot->soundID = -1;
        soundSlot->soundHandle = -1;
        soundSlot->endSound = 0;
    }
    GetSSXGameEventFrame(mpEntity, &info);
    if (info.pEnviroStateList != 0) {
        cRenderStateMan::m_indoor = 0;
    }
    mNumAbortWorldScripts = 0;
    mHasTriggeredSpeechEvents = 0;
    mCheckForStopOnSpeechEnd = 0;
    mpSoundBankInfo = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjevent", IsMatchingEntity__15cScriptObjEventP19cScriptPlayerEntityi);
#ifdef SKIP_ASM
/**
 * Returns whether the script event object takes an InSeq entity: only a game event entity (type 7).
 *
 * @param pEntity  the InSeq player entity (unused)
 * @param type  the entity type
 * @return whether it is a game event entity
 */
bool cScriptObjEvent::IsMatchingEntity(cScriptPlayerEntity* pEntity, int type)
{
    return type == keSSXEntityType_GameEvent;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjevent", OnInSeqKeyEvent__15cScriptObjEventP19cScriptPlayerEntityifi);
#ifdef SKIP_ASM
// PORT: the unit declares cSSXScriptEngine::GetTransportWorldSectionID with no parameters; this caller passes the
// engine in $a0.
int cSSXScriptEngine_GetTransportWorldSectionID_08E8(void* engine) __asm__("GetTransportWorldSectionID__16cSSXScriptEngine");
// The "no link" hash: a const global with a dynamic initializer (set by the scripter's static init).
// const with a dynamic initializer: set once by __sti__all_in_one_scripter_cpp (=
extern const int kNoScriptHashID_view __asm__("kNoScriptHashID");
                             //       GetHashValue32(str_NoScript))

struct sSfxEnt_08E8 {
    int id;                  // 0x0
    int when;                // 0x4
    char pad8[0xC - 0x8];
    int slot;                // 0xC
    char pad10[0x1C - 0x10];
    signed char* vol;        // 0x1C
    sSfxEnt_08E8* next;      // 0x20
};


struct sSeCmd_08E8 {
    int id;
    int pad;
};



/**
 * Handles an in-sequence key event for the script event object: runs the frame's world script events, music and speech
 * events, and starts or marks its sounds.
 *
 * Reads the entity's game-event frame (GetSSXGameEventFrame; On Tour tSSXFrameGameEvent). The world section is the
 * transport section (cSSXScriptEngine::GetTransportWorldSectionID) when the script header's first byte
 * (GetSSXScriptHeader on the entity's player) is set, else the section of the BE new-race location
 * (cSectionMan_getWorldSectionIDFromBELocationID). Then: - each world script event runs with
 * cWScriptMan::runFunc(section, event ID); its abort-script hash, unless kNoScriptHashID (no script), is recorded once
 * per (hash, section) in mAbortWorldScripts (count mNumAbortWorldScripts); - event bit 8 clears and bit 4 sets the
 * render-state flag cRenderStateMan::m_indoor; - each music event (kMusicEventID_None skipped) goes to
 * cSSXAudio::HandleMusicEvent on the audio interface; each speech event goes to cSSXAudio::PlayScriptSpeechEvent and
 * sets mHasTriggeredSpeechEvents, except kSpeechEventID_None (skipped) and kSpeechEventID_StopOnSpeechEnd, which sets
 * mCheckForStopOnSpeechEnd; - bit 2: every sound slot holding a handle
 * gets its end flag set, then the slots of the frame's sounds clear it; - bit 1: walks the frame's sound list until a
 * sound whose start frame is before @p when; a sound whose slot (track index) is free, or holds a different sound
 * (stopped first), is started: bank and index from cScriptObjEvent::ScriptSoundIDToGameSoundInfo, a new SFX record on
 * the audio system's bank monitor with default settings, the sound's volume (clamped to 0-127), the volume setting
 * cSSXAudio_GetCurrAppliedVolumePtr(4, 0), then cBankSys::SFX_End, whose handle goes into the slot.
 *
 * Likely bug: the abort list holds 20 entries and its count is never checked.
 *
 * @param obj  the InSeq player entity
 * @param entityType  the entity type (unused)
 * @param when  the current frame
 * @param flags  the event bits
 */
void cScriptObjEvent::OnInSeqKeyEvent(cScriptPlayerEntity* obj, int entityType, float when, int flags)
{
    tSSXFrameGameEvent info;
    GetSSXGameEventFrame(obj, &info);
    void* iface0 = cBE::getBE()->getInterface(0);
    int owner;
    if (*(signed char*)GetSSXScriptHeader(obj->mpOwner) != 0) {
        owner = cSSXScriptEngine_GetTransportWorldSectionID_08E8(ScriptEngine);
    } else {
        cSectionMan* mgr = SSXApp->Game->SectionMan;
        owner = mgr->getWorldSectionIDFromBELocationID(getLocation__C19cBENewRaceInterface(iface0)->locationID);
    }
    int i;
    for (i = 0; i < info.numWorldScriptEvent; i++) {
        tWorldScriptEvent* worldEvent = &(info.pWorldScriptEventArray)[i];
        ((cWScriptMan*)cWScriptMan_TheWScriptMan)->runFunc(owner, worldEvent->eventID);
        int id = *((int*)worldEvent->pCustom);
        if (id != kNoScriptHashID_view) {
            int found = 0;
            int j;
            for (j = 0; j < mNumAbortWorldScripts; j++) {
                if (id == mAbortWorldScripts[j].hashID && owner == mAbortWorldScripts[j].worldSectionID) {
                    found = 1;
                    break;
                }
            }
            if (!found) {
                mAbortWorldScripts[mNumAbortWorldScripts].hashID = id;
                mAbortWorldScripts[mNumAbortWorldScripts].worldSectionID = owner;
                mNumAbortWorldScripts++;
            }
        }
    }
    if (flags & 8) {
        cRenderStateMan::m_indoor = 0;
    }
    if (flags & 4) {
        cRenderStateMan::m_indoor = 1;
    }
    cSSXAudio* snd = cAudioInterface::bxAudio();
    for (i = 0; i < info.numMusicEvent; i++) {
        sSeCmd_08E8* audioEvent = &((sSeCmd_08E8*)info.pMusicEventArray)[i];
        int id = audioEvent->id;
        if (id != tMusicEvent::kMusicEventID_None) {
            snd->HandleMusicEvent(id, 0);
        }
    }
    for (i = 0; i < info.numSpeechEvent; i++) {
        sSeCmd_08E8* audioEvent = &((sSeCmd_08E8*)info.pSpeechEventArray)[i];
        int id = audioEvent->id;
        if (id != tSpeechEvent::kSpeechEventID_None) {
            if (id == tSpeechEvent::kSpeechEventID_StopOnSpeechEnd) {
                mCheckForStopOnSpeechEnd = 1;
            } else {
                snd->PlayScriptSpeechEvent(id);
                mHasTriggeredSpeechEvents = 1;
            }
        }
    }
    if (flags & 2) {
        for (i = 0; i < 4; i++) {
            if (mSounds[i].soundHandle >= 0) {
                mSounds[i].endSound = 1;
            }
        }
        for (sSfxEnt_08E8* soundEntry = ((sSfxEnt_08E8*)info.pSoundList); soundEntry != 0; soundEntry = soundEntry->next) {
            mSounds[soundEntry->slot].endSound = 0;
        }
    }
    if (flags & 1) {
        for (sSfxEnt_08E8* soundEntry = ((sSfxEnt_08E8*)info.pSoundList); soundEntry != 0; soundEntry = soundEntry->next) {
            if ((float)soundEntry->when < when)
                break;
            int slot = soundEntry->slot;
            int play = 1;
            if (mSounds[slot].soundHandle >= 0) {
                play = 0;
                if (mSounds[slot].soundID != soundEntry->id) {
                    snd->BANKMONITOR_StopHandle(mSounds[slot].soundHandle, 1, 0.0f);
                    play = 1;
                }
            }
            if (play) {
                int gameSoundIndex, type;
                ScriptSoundIDToGameSoundInfo(soundEntry->id, gameSoundIndex, type);
                snd->SFX_Begin(type, gameSoundIndex);
                snd->OPTS_Vol(*soundEntry->vol);
                snd->OPTS_VolControl(snd->GetCurrAppliedVolumePtr(keVolumeControl_Character, 0));
                snd->OPTS_Viewport(0);
                mSounds[slot].soundHandle = snd->SFX_End();
                mSounds[slot].soundID = soundEntry->id;
                mSounds[slot].endSound = 0;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjevent", ScriptSoundIDToGameSoundInfo__15cScriptObjEventiRiT2);
#ifdef SKIP_ASM
/**
 * Maps a script sound ID to the game sound index and bank of the event object's sound bank: the index is the ID itself,
 * the bank is the bank number (bankNum) of the event object's sound bank info (mpSoundBankInfo).
 *
 * @param scriptSoundId  the script sound ID
 * @param gameSoundIndex  receives the game sound index (int)
 * @param gameSoundBankId  receives the sound bank number (int)
 */
void cScriptObjEvent::ScriptSoundIDToGameSoundInfo(int scriptSoundId, int& gameSoundIndex, int& gameSoundBankId)
{
    gameSoundBankId = mpSoundBankInfo->bankNum;
    gameSoundIndex = scriptSoundId;
}
#endif
