#include "vtable.h"
#include "common.h"
#include "sound/ssxaudio.h"
#include "scripter/scsndmgr.h"
#include "scripter/videngine.h"
#include "render/ps2graphicsman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "movie/movieplayer.h"

//100%
INCLUDE_ASM("scripter/scsndmgr", cScriptSoundBankManager_cScriptSoundBankManager);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator_new_tag(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern const char str_tScriptSoundBankInfo[];

/**
 * Constructs the script sound bank manager with a table of free bank slots numbered from a start bank.
 *
 * Stores @p flags and @p count, and allocates @p count 12-byte "tScriptSoundBankInfo" slots with those memory flags;
 * slot i gets user ID -1, bank number @p base + i and no data.
 *
 * @param flags  memory flags for the slot table, kept in mMemFlags (On Tour memFlags)
 * @param count  number of bank slots (On Tour maxBanks)
 * @param base  bank number of the first slot (On Tour startBankNum)
 */
cScriptSoundBankManager::cScriptSoundBankManager(int flags, int count, int base)
{
    mMemFlags = flags;
    mMaxBanks = count;
    mpBankInfo = (tScriptSoundBankInfo*)operator_new_tag(count * sizeof(tScriptSoundBankInfo), str_tScriptSoundBankInfo,
                                                         flags, 0);
    int idx = base;
    for (int i = 0; i < mMaxBanks; i++) {
        mpBankInfo[i].userID = -1;
        mpBankInfo[i].bankNum = idx++;
        mpBankInfo[i].pData = 0;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scsndmgr", _$_23cScriptSoundBankManager);
#ifdef SKIP_ASM
void cMemMan_free(void*);

/**
 * Destroys the script sound bank manager: unlinks every bank and frees its bank table.
 */
cScriptSoundBankManager::~cScriptSoundBankManager()
{
    UnlinkBanksAll();
    void* bankInfo = mpBankInfo;
    if (bankInfo != 0) {
        cMemMan_free(bankInfo);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scsndmgr", cScriptSoundBankManager_LinkBank);
#ifdef SKIP_ASM
struct sSndList;
extern "C" tScriptSoundBankInfo* cScriptSoundBankManager_GetBankInfo(cScriptSoundBankManager* self, int id);
extern "C" tScriptSoundBankInfo* cScriptSoundBankManager_GetEmptyBankInfo(cScriptSoundBankManager* self);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cBankManager_BANK_Attach(void* bank, int handle, void* data, int b);

/**
 * Links a script sound bank: loads its data into a free bank slot unless the user ID is already linked.
 *
 * When no used slot has @p id (cScriptSoundBankManager_GetBankInfo), it takes the first free slot (cScriptSoundBankManager_GetEmptyBankInfo), stores the ID
 * and data and loads the bank into the audio object's sound system under the slot's bank number
 * (cBankManager_BANK_Attach). There is no check for a full table: a null slot would be written through.
 *
 * @param id  the caller's bank ID (On Tour userID)
 * @param data  the bank data, kept by the slot
 * @param dataSize  size of the bank data in bytes
 * @return the slot's bank number
 */
int cScriptSoundBankManager::LinkBank(int id, void* data, int dataSize)
{
    tScriptSoundBankInfo* bankInfo = GetBankInfo(id);
    if (((char*)bankInfo) == 0) {
        bankInfo = GetEmptyBankInfo();
        bankInfo->userID = id;
        bankInfo->pData = (char*)data;
        cAudioInterface_bxAudio()->BANK_Attach(bankInfo->bankNum, data, dataSize);
    }
    return bankInfo->bankNum;
}
#endif

//100%
INCLUDE_ASM("scripter/scsndmgr", cScriptSoundBankManager_UnlinkBank1);
#ifdef SKIP_ASM
struct sSndList;
extern "C" tScriptSoundBankInfo* cScriptSoundBankManager_GetBankInfo(cScriptSoundBankManager* self, int id);

/**
 * Unlinks the sound bank with user ID @p id, if linked.
 *
 * Looks the bank up with cScriptSoundBankManager_GetBankInfo and passes it to the virtual UnlinkBank (the
 * UnlinkBank(tScriptSoundBankInfo*) overload). cSSXScriptEngine_OnDetachData calls it on mSoundBankManager.
 *
 * @param id  the bank's user ID
 */
void cScriptSoundBankManager::UnlinkBank1(int id)
{
    tScriptSoundBankInfo* bankInfo = GetBankInfo(id);
    if (bankInfo != 0) {
        UnlinkBank(bankInfo);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scsndmgr", cScriptSoundBankManager_UnlinkBanksAll);
#ifdef SKIP_ASM



/**
 * Unlinks every bank slot in use from the script sound bank manager.
 *
 * Calls the virtual UnlinkBank on each used slot of the bank table (On Tour mpBankInfo);
 * it releases the bank from the audio object's sound system and resets the slot's ID to -1.
 *
 */
void cScriptSoundBankManager::UnlinkBanksAll()
{
    cScriptSoundBankManager* self = this;
    int i;
    for (i = 0; i < self->mMaxBanks; i++) {
        if (((int)(self->mpBankInfo)[i].pData) != 0) {
            self->UnlinkBank(&(self->mpBankInfo)[i]);
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scsndmgr", cScriptSoundBankManager_GetBankInfo);
#ifdef SKIP_ASM
/**
 * Returns the linked sound bank record (user ID, bank number, data) with user ID @p id.
 *
 * Searches the manager's records (+0x8, count at +0x4) for one with data (+0x8) and that ID (+0x0).
 *
 * @param id  the bank's user ID
 * @return the record, or 0
 */
tScriptSoundBankInfo* cScriptSoundBankManager::GetBankInfo(int id)
{
    for (int i = 0; i < mMaxBanks; i++) {
        if (mpBankInfo[i].pData != 0 && mpBankInfo[i].userID == id) {
            return &mpBankInfo[i];
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("scripter/scsndmgr", cScriptSoundBankManager_UnlinkBank);
#ifdef SKIP_ASM
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cBankManager_BANK_UnAttach(void* bank, int handle);

/**
 * Unloads one script sound bank from the audio system and frees its slot.
 *
 * Unloads the slot's bank number (+0x4) from the audio object's sound system (cAudioInterface_bxAudio() +0x118,
 * cBankManager_BANK_UnAttach), then sets the slot's user ID to -1 and its data to 0.
 *
 * @param pBankInfo  the bank's slot (On Tour tScriptSoundBankInfo* pBankInfo: userID, bankNum, pData)
 */
void cScriptSoundBankManager::UnlinkBank(tScriptSoundBankInfo* pBankInfo)
{
    cAudioInterface_bxAudio()->BANK_UnAttach(pBankInfo->bankNum);
    pBankInfo->userID = -1;
    pBankInfo->pData = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/scsndmgr", cScriptSoundBankManager_GetEmptyBankInfo);
#ifdef SKIP_ASM
/**
 * Returns the first unused sound bank record (data pointer at +0x8 is 0) of the manager's records (+0x8, count at
 * +0x4).
 *
 * @return the record, or 0 when all are in use
 */
tScriptSoundBankInfo* cScriptSoundBankManager::GetEmptyBankInfo()
{
    for (int i = 0; i < mMaxBanks; i++) {
        if (mpBankInfo[i].pData == 0) {
            return &mpBankInfo[i];
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("scripter/scsndmgr", cVidEngine_cVidEngine);
#ifdef SKIP_ASM
/**
 * Constructs a video engine object: no player, not playing, no frame update, no pause, no saved display format and no
 * cut-scene mode to restore.
 */
cVidEngine::cVidEngine()
{
    mpPlayer = 0;
    mIsPlaying = 0;
    mFrameUpdated = 0;
    mNumPause = 0;
    mSavedDisplayFormat = 0;
    mRestoreCutSceneMode = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/scsndmgr", _$_10cVidEngine);
#ifdef SKIP_ASM
/**
 * Destroys the video engine: resets it (ResetVideoEngine).
 */
cVidEngine::~cVidEngine()
{
    ResetVideoEngine();
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
void operator_delete(int* ptr);
extern "C" void cVidEngine__cVidEngine(cVidEngine* self, int flags) __asm__("_$_10cVidEngine");
extern "C" void cVidEngine__cVidEngine(cVidEngine* self, int flags)
{
    self->cVidEngine::~cVidEngine();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("scripter/scsndmgr", cVidEngine_ResetVideoEngine);
#ifdef SKIP_ASM
extern "C" void _$_12cMoviePlayer(void* p, int flags);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_ResumeSFX(void* p);
extern "C" void cCutSceneTransitionMan_ForceToCutSceneMode(void* p);
extern int cPauseState_StackIdx;
extern int cPauseState_Flags;
extern int cPauseState_Stack[];
extern int cPauseState_FlagsTable[];


/**
 * Stops and deletes the video player and undoes the game-state changes made when playback started.
 *
 * When a player exists it is destroyed (cMoviePlayer::~cMoviePlayer, flags 3). If it was playing (+0x4), the pause-mode
 * stack (cPauseState_Stack, top cPauseState_StackIdx) is popped and cPauseState_Flags reloaded from cPauseState_FlagsTable, sound effects resume,
 * the graphics manager's virtual slot 40 gets the value saved at +0x10, and when +0x14 is set it is cleared
 * and cCutSceneTransitionMan_ForceToCutSceneMode() is called on the cutscene transition manager. The first four words are then cleared.
 */
void cVidEngine::ResetVideoEngine()
{
    if (mpPlayer != 0) {
        delete mpPlayer;
        if (mIsPlaying != 0) {
            cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
            cSSXAudio_ResumeSFX(cAudioInterface_bxAudio());
            GrMan->SetTVDisplayFormat(mSavedDisplayFormat);
            if (mRestoreCutSceneMode != 0) {
                mRestoreCutSceneMode = 0;
                cCutSceneTransitionMan_ForceToCutSceneMode(SSXApp->Game->CutSceneTransitionMan);
            }
        }
    }
    mpPlayer = 0;
    mIsPlaying = 0;
    mFrameUpdated = 0;
    mNumPause = 0;
}
#endif

