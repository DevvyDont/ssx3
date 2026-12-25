#include "common.h"
#include "sound/ssxaudio.h"
#include "scripter/scsndmgr.h"
#include "scripter/videngine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "visualfx/cutscenetransitionman.h"
#include "bx/memory.h"
#include "sound/audiointerface.h"

//100%
INCLUDE_ASM("scripter/scsndmgr", __23cScriptSoundBankManageriii);
#ifdef SKIP_ASM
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
    mpBankInfo = (tScriptSoundBankInfo*)operator_new(count * sizeof(tScriptSoundBankInfo), "tScriptSoundBankInfo",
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
extern "C" tScriptSoundBankInfo* GetBankInfo__23cScriptSoundBankManageri(cScriptSoundBankManager* self, int id);
extern "C" tScriptSoundBankInfo* GetEmptyBankInfo__23cScriptSoundBankManager(cScriptSoundBankManager* self);

/**
 * Links a script sound bank: loads its data into a free bank slot unless the user ID is already linked.
 *
 * When no used slot has @p id (cScriptSoundBankManager::GetBankInfo), it takes the first free slot (cScriptSoundBankManager::GetEmptyBankInfo), stores the ID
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
        cAudioInterface::bxAudio()->BANK_Attach(bankInfo->bankNum, data, dataSize);
    }
    return bankInfo->bankNum;
}
#endif

//100%
INCLUDE_ASM("scripter/scsndmgr", UnlinkBank1__23cScriptSoundBankManageri);
#ifdef SKIP_ASM
/**
 * Unlinks the sound bank with user ID @p id, if linked.
 *
 * Looks the bank up with cScriptSoundBankManager::GetBankInfo and passes it to the virtual UnlinkBank (the
 * UnlinkBank(tScriptSoundBankInfo*) overload). cSSXScriptEngine::OnDetachData calls it on mSoundBankManager.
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
INCLUDE_ASM("scripter/scsndmgr", UnlinkBanksAll__23cScriptSoundBankManager);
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
INCLUDE_ASM("scripter/scsndmgr", GetBankInfo__23cScriptSoundBankManageri);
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
INCLUDE_ASM("scripter/scsndmgr", UnlinkBank__23cScriptSoundBankManagerP20tScriptSoundBankInfo);
#ifdef SKIP_ASM
/**
 * Unloads one script sound bank from the audio system and frees its slot.
 *
 * Unloads the slot's bank number (+0x4) from the audio object's sound system (cAudioInterface::bxAudio() +0x118,
 * cBankManager::BANK_UnAttach), then sets the slot's user ID to -1 and its data to 0.
 *
 * @param pBankInfo  the bank's slot (On Tour tScriptSoundBankInfo* pBankInfo: userID, bankNum, pData)
 */
void cScriptSoundBankManager::UnlinkBank(tScriptSoundBankInfo* pBankInfo)
{
    cAudioInterface::bxAudio()->BANK_UnAttach(pBankInfo->bankNum);
    pBankInfo->userID = -1;
    pBankInfo->pData = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/scsndmgr", GetEmptyBankInfo__23cScriptSoundBankManager);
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
