#include "common.h"
#include "vu0.h"
#include "scripter/scriptobjtransition.h"
#include "camera/camera.h"
#include "camera/cameracontroller.h"
#include "camera/script/scriptcontroller.h"
#include "ui/uithing.h"
#include "visualfx/transitionobj.h"
#include "sound/ssxaudio.h"
#include "bx/math3d.h"
#include "ui/uiengine.h"
#include "scripter/scriptobjrider.h"
#include "scripter/scriptobjcammgr.h"
#include "ai/player.h"
#include "inseq/scriptplayerentity.h"
#include "inseq/scriptplayermain.h"
#include "ai/rider.h"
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
#include "units.h"
#include "be/belibrary.h"
#include "camera/race/racecontroller.h"
#include "wscript/wscriptman.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "scripter/scriptdbobject.h"

//100%
INCLUDE_ASM("scripter/scriptobjrider", __15cScriptObjRider);
#ifdef SKIP_ASM
/**
 * Constructs a rider's script object: a script entity plus a cScriptObject of type 3 (rider) with an identity base
 * transform.
 *
 * Clears mpAnimBankInfo and mpSoundBankInfo, copies t4mat_Identity into mBaseTransform and zeroes mBaseRotX/Y/Z.
 * cRider::cRider builds the rider's embedded one with it.
 */
cScriptObjRider::cScriptObjRider() : cScriptObject(keScriptObjectType_Rider)
{
    mpAnimBankInfo = 0;
    mpSoundBankInfo = 0;
    mBaseTransform.setIdentity();
    mBaseRotX = 0.0f;
    mBaseRotY = 0.0f;
    mBaseRotZ = 0.0f;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/scriptobjrider", OnStartObjectUse__15cScriptObjRideri);
#ifdef SKIP_ASM
// The entity's own offset and angles, then its anchor's (as cScriptObjCamera::CalculateBaseTransform), and the banks
// its animations and sounds are in.
void cScriptObjRider::OnStartObjectUse(int playerID)
{
    cScriptObject::OnStartObjectUse(playerID);
    cScriptPlayerEntity* player = mpEntity;
    mBaseTransform.setIdentity();
    mBaseRotX = 0.0f;
    mBaseRotY = 0.0f;
    mBaseRotZ = 0.0f;
    tSSXHeaderActor* header = GetSSXActorHeader(player);
    mBaseRotX = deg2rad(header->baseRotX);
    mBaseRotY = deg2rad(header->baseRotY);
    mBaseRotZ = deg2rad(header->baseRotZ);
    t4Vector baseTranslation(header->basePosX, header->basePosY, header->basePosZ, 1.0f);
    t4Matrix localBaseTransform;
    localBaseTransform.setIdentity();
    localBaseTransform.translate(baseTranslation);
    localBaseTransform.rotate(t4vect_ZAxis, -mBaseRotZ);
    localBaseTransform.rotate(t4vect_YAxis, mBaseRotY);
    localBaseTransform.rotate(t4vect_XAxis, mBaseRotX);
    t4Vector anchorTranslation;
    float anchorRotX;
    float anchorRotY;
    float anchorRotZ;
    ScriptEngine->GetAnchorOrientation(header->anchorPos, player->mpOwner, anchorTranslation, anchorRotX, anchorRotY,
                                       anchorRotZ);
    mBaseTransform.translate(anchorTranslation);
    mBaseTransform.rotate(t4vect_ZAxis, -anchorRotZ);
    mBaseTransform.rotate(t4vect_YAxis, anchorRotY);
    mBaseTransform.rotate(t4vect_XAxis, anchorRotX);
    mBaseTransform *= localBaseTransform;
    mBaseRotX += anchorRotX;
    mBaseRotY += anchorRotY;
    mBaseRotZ += anchorRotZ;
    tSSXScriptHeader* scriptHeader = GetSSXScriptHeader(player->mpOwner);
    mpAnimBankInfo = (tScriptAnimBankInfo*)ScriptEngine->GetAnimationBankInfo(scriptHeader->bankNum);
    mpSoundBankInfo = (tScriptSoundBankInfo*)ScriptEngine->GetSoundBankInfo(scriptHeader->bankNum);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjrider", OnEndObjectUse__15cScriptObjRideri);
#ifdef SKIP_ASM
/**
 * Releases the rider's script object: drops one use and resets its base transform and bank bindings.
 *
 * Runs the base cScriptObject::OnEndObjectUse (one use less), copies t4mat_Identity into the base transform (+0x30),
 * zeroes the base rotations (+0x70..+0x78) and clears mpAnimBankInfo (+0x1C) and mpSoundBankInfo (+0x20).
 *
 * @param playerID  the player that stops using the object
 */
void cScriptObjRider::OnEndObjectUse(int playerID)
{
    cScriptObject::OnEndObjectUse(playerID);
    mBaseTransform.setIdentity();
    mBaseRotX = 0.0f;
    mBaseRotY = 0.0f;
    mBaseRotZ = 0.0f;
    mpAnimBankInfo = 0;
    mpSoundBankInfo = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjrider", IsMatchingEntity__15cScriptObjRiderP19cScriptPlayerEntityi);
#ifdef SKIP_ASM
extern "C" int IsSuitableRole__15cScriptObjRiderP6cRideriP17cScriptPlayerMain(cScriptObjRider* self, cRider* rider, int id, int a3);

/**
 * Tests whether a script player entity can be played by this rider script object.
 *
 * Only entity type keSSXEntityType_Actor matches. Gets the attached rider (the virtual GetAttachedRider), which
 * must be loaded (cRider::isLoaded), and its identity bit from kCharacterMappingTable[cRider::getIdentity(rider)]. The
 * entity's actor header (GetSSXActorHeader) holds a role byte and a short character mask (character): a zero mask or
 * one containing the rider's bit passes, and the final answer comes from IsSuitableRole(rider, role, the entity's
 * mpOwner).
 *
 * @param pEntity  the script player entity
 * @param type  the entity type asked for; only keSSXEntityType_Actor can match
 * @return whether the entity matches this rider
 */
bool cScriptObjRider::IsMatchingEntity(cScriptPlayerEntity* pEntity, int type)
{
    if (type != keSSXEntityType_Actor) return false;
    cRider* rider = GetAttachedRider();
    if (rider->isLoaded() == 0) return false;
    int team = rider->getIdentity();
    int mask = kCharacterMappingTable[team];
    tSSXHeaderActor* info = GetSSXActorHeader(pEntity);
    short charMask = info->character;
    if (charMask == 0 || (charMask & mask) != 0) {
        return IsSuitableRole(rider, info->role, pEntity->mpOwner);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjrider", ScriptAnimIDToGameAnimInfo__15cScriptObjRideriRiT2);
#ifdef SKIP_ASM
/**
 * Maps a script animation ID to the game animation index and bank of the rider's script anim bank.
 *
 * The anim bank info at +0x1C gives the bank number (+0x4) and the table of game animation IDs (+0x10), indexed by
 * @p scriptAnimId.
 *
 * @param scriptAnimId  the script animation ID
 * @param gameAnimIndex  receives the game animation index (int)
 * @param gameAnimBankId  receives the anim bank number (int)
 */
void cScriptObjRider::ScriptAnimIDToGameAnimInfo(int scriptAnimId, int& gameAnimIndex, int& gameAnimBankId)
{
    gameAnimBankId = mpAnimBankInfo->bankNum;
    gameAnimIndex = (mpAnimBankInfo->pTableAnimID)[scriptAnimId];
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjrider", ScriptSoundIDToGameSoundInfo__15cScriptObjRideriRiT2);
#ifdef SKIP_ASM
/**
 * Maps a script sound ID to the game sound index and bank of the rider's script sound bank: the index is the ID itself,
 * the bank is the bank number (bankNum) of the rider's sound bank info (mpSoundBankInfo).
 *
 * @param scriptSoundId  the script sound ID
 * @param gameSoundIndex  receives the game sound index (int)
 * @param gameSoundBankId  receives the sound bank number (int)
 */
void cScriptObjRider::ScriptSoundIDToGameSoundInfo(int scriptSoundId, int& gameSoundIndex, int& gameSoundBankId)
{
    gameSoundBankId = mpSoundBankInfo->bankNum;
    gameSoundIndex = scriptSoundId;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/scriptobjrider", IsSuitableRole__15cScriptObjRiderP6cRideriP17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Returns whether a rider suits role @p id of a script: role 0 takes any rider; roles 1-21 take only the subject rider
 * of slot @p id - 1 for the script player (cSSXScriptEngine::GetSubjectRider on ScriptEngine).
 *
 * @param rider  the rider
 * @param id  the role (0 any, 1-21 a subject slot)
 * @param playerMain  the script player (cScriptPlayerMain)
 * @return whether the rider suits the role (false also for negative or larger roles)
 */
bool cScriptObjRider::IsSuitableRole(cRider* rider, int id, cScriptPlayerMain* playerMain)
{
    if (id != 0) {
        if (id >= 0) {
            if (id < 22) {
                return ScriptEngine->GetSubjectRider(id - 1, playerMain) == ((void*)rider);
            }
        }
    } else {
        return true;
    }
    return false;
}
#endif
