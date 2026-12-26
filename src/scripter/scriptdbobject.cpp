#include "vtable.h"
#include "common.h"
#include "scripter/scriptentity.h"
#include "scripter/scriptobjtransition.h"
#include "camera/camera.h"
#include "camera/cameracontroller.h"
#include "camera/script/scriptcontroller.h"
#include "ui/uithing.h"
#include "visualfx/transitionobj.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "scripter/scriptobjevent.h"
#include "scripter/scriptobjrider.h"
#include "ai/player.h"
#include "inseq/scriptplayerentity.h"
#include "inseq/scriptplayermain.h"
#include "scripter/scriptobjcamera.h"
#include "scripter/scriptobj.h"
#include "scripter/scriptdatabaseobject.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/computer.h"
#include "be/belibrary.h"
#include "camera/race/racecontroller.h"
#include "wscript/wscriptman.h"
#include "bx/memory.h"
#include "scripter/scriptdbobject.h"
#include "camera/script/scriptalgorithms.h"

#ifdef SKIP_ASM
extern "C" int AddObject__21cScriptDatabaseObjectP13cScriptObject(cScriptDatabaseObject* self, void* obj);
extern "C" int RemoveObject__21cScriptDatabaseObjecti(cScriptDatabaseObject* self, int idx);
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXScriptHeader__FP17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Returns the SSX script header of a script player (a cScriptPlayerMain): its mpDataHeader.
 *
 * Callers read the transition frame counts, the bank (+0x1C) and the first byte from it.
 *
 * @param pPlayer  the script player (a cScriptPlayerMain)
 * @return the header
 */
tSSXScriptHeader* GetSSXScriptHeader(cScriptPlayerMain* pPlayer)
{
    return (tSSXScriptHeader*)pPlayer->mpDataHeader;
}
#endif


//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXScriptHeader__FPCc);
#ifdef SKIP_ASM
/**
 * Returns the SSX script header of raw script data: cScriptPlayerMain_GetHeader.
 *
 * cSSXScriptEngine::OnAttachData and cSSXScriptEngine::OnDetachData read the bank's script index (+0x18) from it.
 *
 * @param pScriptData  the raw script data
 * @return the header, or 0 when the data has none
 */
tSSXScriptHeader* GetSSXScriptHeader(const char* pScriptData)
{
    return (tSSXScriptHeader*)cScriptPlayerMain::GetHeader((tInSeqScriptHeader*)pScriptData);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraManualHeader__FP19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Returns the custom header of a camera script entity (a cScriptPlayerEntity): its mpHeader.
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @return the header
 */
tSSXHeaderCameraManual* GetSSXCameraManualHeader(cScriptPlayerEntity* pPlayer)
{
    return (tSSXHeaderCameraManual*)pPlayer->mpHeader;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraManualHeader1);
#ifdef SKIP_ASM
/**
 * Returns the custom header of variation @p variationIndex of a camera script entity's script
 * (cScriptPlayerEntity::GetHeader).
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @param variationIndex  the variation index
 * @return the header, or 0 when the variation has none
 */
extern "C" void* GetSSXCameraManualHeader1(void* pPlayer, int variationIndex)
{
    return ((cScriptPlayerEntity*)pPlayer)->GetHeader(variationIndex);
}
#endif
//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraManualHeader2);
#ifdef SKIP_ASM
/**
 * Returns the custom header of variation @p variationIndex of entity @p entityIndex in camera script data
 * @p pScriptData: finds the entity's block with cScriptPlayerMain_GetEntityScriptData and reads the header with
 * cScriptPlayerEntity_GetHeader1.
 *
 * @param pScriptData  the raw script data
 * @param entityIndex  the entity index
 * @param variationIndex  the variation index
 * @return the header, or 0 when the variation has none
 */
extern "C" void* GetSSXCameraManualHeader2(char* pScriptData, int entityIndex, int variationIndex) {
    return cScriptPlayerEntity_GetHeader1(cScriptPlayerMain_GetEntityScriptData(pScriptData, entityIndex),
                                          variationIndex);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraManualFrame__FP19cScriptPlayerEntityP21tSSXFrameCameraManual);
#ifdef SKIP_ASM
/**
 * Reads this frame's values of a camera script entity: @p out[i] is the current value of channel i for i = 0-9
 * (cScriptPlayerEntity::GetChannel, then the channel's virtual GetValue).
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @param out  receives 10 floats
 */
void GetSSXCameraManualFrame(cScriptPlayerEntity* pPlayer, tSSXFrameCameraManual* pFrame)
{
    pFrame->posX = *(float*)pPlayer->GetChannel(0)->GetValue();
    pFrame->posY = *(float*)pPlayer->GetChannel(1)->GetValue();
    pFrame->posZ = *(float*)pPlayer->GetChannel(2)->GetValue();
    pFrame->targetX = *(float*)pPlayer->GetChannel(3)->GetValue();
    pFrame->targetY = *(float*)pPlayer->GetChannel(4)->GetValue();
    pFrame->targetZ = *(float*)pPlayer->GetChannel(5)->GetValue();
    pFrame->roll = *(float*)pPlayer->GetChannel(6)->GetValue();
    pFrame->fov = *(float*)pPlayer->GetChannel(7)->GetValue();
    pFrame->jitterFocus = *(float*)pPlayer->GetChannel(8)->GetValue();
    pFrame->jitterRoll = *(float*)pPlayer->GetChannel(9)->GetValue();
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraTargetHeader__FP19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Returns the custom header of a camera script entity (a cScriptPlayerEntity): its mpHeader.
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @return the header
 */
tSSXHeaderCameraTarget* GetSSXCameraTargetHeader(cScriptPlayerEntity* pPlayer)
{
    return (tSSXHeaderCameraTarget*)pPlayer->mpHeader;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraTargetHeader1);
#ifdef SKIP_ASM
/**
 * Returns the custom header of variation @p variationIndex of a camera script entity's script
 * (cScriptPlayerEntity::GetHeader).
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @param variationIndex  the variation index
 * @return the header, or 0 when the variation has none
 */
extern "C" void* GetSSXCameraTargetHeader1(void* pPlayer, int variationIndex)
{
    return ((cScriptPlayerEntity*)pPlayer)->GetHeader(variationIndex);
}
#endif
//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraTargetHeader2);
#ifdef SKIP_ASM
/**
 * Returns the custom header of variation @p variationIndex of entity @p entityIndex in camera script data
 * @p pScriptData: finds the entity's block with cScriptPlayerMain_GetEntityScriptData and reads the header with
 * cScriptPlayerEntity_GetHeader1.
 *
 * @param pScriptData  the raw script data
 * @param entityIndex  the entity index
 * @param variationIndex  the variation index
 * @return the header, or 0 when the variation has none
 */
extern "C" void* GetSSXCameraTargetHeader2(char* pScriptData, int entityIndex, int variationIndex) {
    return cScriptPlayerEntity_GetHeader1(cScriptPlayerMain_GetEntityScriptData(pScriptData, entityIndex),
                                          variationIndex);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraTargetFrame__FP19cScriptPlayerEntityP21tSSXFrameCameraTarget);
#ifdef SKIP_ASM
/**
 * Reads this frame's values of a camera script entity: @p out[i] is the current value of channel i for i = 0-9
 * (cScriptPlayerEntity::GetChannel, then the channel's virtual GetValue).
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @param out  receives 10 floats
 */
void GetSSXCameraTargetFrame(cScriptPlayerEntity* pPlayer, tSSXFrameCameraTarget* pFrame)
{
    pFrame->targetX = *(float*)pPlayer->GetChannel(0)->GetValue();
    pFrame->targetY = *(float*)pPlayer->GetChannel(1)->GetValue();
    pFrame->targetZ = *(float*)pPlayer->GetChannel(2)->GetValue();
    pFrame->targetDistance = *(float*)pPlayer->GetChannel(3)->GetValue();
    pFrame->pitch = *(float*)pPlayer->GetChannel(4)->GetValue();
    pFrame->heading = *(float*)pPlayer->GetChannel(5)->GetValue();
    pFrame->roll = *(float*)pPlayer->GetChannel(6)->GetValue();
    pFrame->fov = *(float*)pPlayer->GetChannel(7)->GetValue();
    pFrame->jitterFocus = *(float*)pPlayer->GetChannel(8)->GetValue();
    pFrame->jitterRoll = *(float*)pPlayer->GetChannel(9)->GetValue();
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraSubjectHeader__FP19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Returns the custom header of a camera script entity (a cScriptPlayerEntity): its mpHeader.
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @return the header
 */
tSSXHeaderCameraSubject* GetSSXCameraSubjectHeader(cScriptPlayerEntity* pPlayer)
{
    return (tSSXHeaderCameraSubject*)pPlayer->mpHeader;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraSubjectHeader1);
#ifdef SKIP_ASM
/**
 * Returns the custom header of variation @p variationIndex of a camera script entity's script
 * (cScriptPlayerEntity::GetHeader).
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @param variationIndex  the variation index
 * @return the header, or 0 when the variation has none
 */
extern "C" void* GetSSXCameraSubjectHeader1(void* pPlayer, int variationIndex)
{
    return ((cScriptPlayerEntity*)pPlayer)->GetHeader(variationIndex);
}
#endif
//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraSubjectHeader2);
#ifdef SKIP_ASM
/**
 * Returns the custom header of variation @p variationIndex of entity @p entityIndex in camera script data
 * @p pScriptData: finds the entity's block with cScriptPlayerMain_GetEntityScriptData and reads the header with
 * cScriptPlayerEntity_GetHeader1.
 *
 * @param pScriptData  the raw script data
 * @param entityIndex  the entity index
 * @param variationIndex  the variation index
 * @return the header, or 0 when the variation has none
 */
extern "C" void* GetSSXCameraSubjectHeader2(char* pScriptData, int entityIndex, int variationIndex) {
    return cScriptPlayerEntity_GetHeader1(cScriptPlayerMain_GetEntityScriptData(pScriptData, entityIndex),
                                          variationIndex);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraSubjectFrame__FP19cScriptPlayerEntityP22tSSXFrameCameraSubject);
#ifdef SKIP_ASM
/**
 * Reads this frame's values of a camera script entity: @p out[i] is the current value of channel i for i = 0-8
 * (cScriptPlayerEntity::GetChannel, then the channel's virtual GetValue).
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @param out  receives 9 floats
 */
void GetSSXCameraSubjectFrame(cScriptPlayerEntity* pPlayer, tSSXFrameCameraSubject* pFrame)
{
    pFrame->posX = *(float*)pPlayer->GetChannel(0)->GetValue();
    pFrame->posY = *(float*)pPlayer->GetChannel(1)->GetValue();
    pFrame->posZ = *(float*)pPlayer->GetChannel(2)->GetValue();
    pFrame->targetLeadDistance = *(float*)pPlayer->GetChannel(3)->GetValue();
    pFrame->targetLeadHeight = *(float*)pPlayer->GetChannel(4)->GetValue();
    pFrame->roll = *(float*)pPlayer->GetChannel(5)->GetValue();
    pFrame->fov = *(float*)pPlayer->GetChannel(6)->GetValue();
    pFrame->jitterFocus = *(float*)pPlayer->GetChannel(7)->GetValue();
    pFrame->jitterRoll = *(float*)pPlayer->GetChannel(8)->GetValue();
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraAlgorithmicHeader__FP19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Returns the custom header of a camera script entity (a cScriptPlayerEntity): its mpHeader.
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @return the header
 */
tSSXHeaderCameraAlgorithmic* GetSSXCameraAlgorithmicHeader(cScriptPlayerEntity* pPlayer)
{
    return (tSSXHeaderCameraAlgorithmic*)pPlayer->mpHeader;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraAlgorithmicHeader1);
#ifdef SKIP_ASM
/**
 * Returns the custom header of variation @p variationIndex of a camera script entity's script
 * (cScriptPlayerEntity::GetHeader).
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @param variationIndex  the variation index
 * @return the header, or 0 when the variation has none
 */
extern "C" void* GetSSXCameraAlgorithmicHeader1(void* pPlayer, int variationIndex)
{
    return ((cScriptPlayerEntity*)pPlayer)->GetHeader(variationIndex);
}
#endif
//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraAlgorithmicHeader2);
#ifdef SKIP_ASM
/**
 * Returns the custom header of variation @p variationIndex of entity @p entityIndex in camera script data
 * @p pScriptData: finds the entity's block with cScriptPlayerMain_GetEntityScriptData and reads the header with
 * cScriptPlayerEntity_GetHeader1.
 *
 * @param pScriptData  the raw script data
 * @param entityIndex  the entity index
 * @param variationIndex  the variation index
 * @return the header, or 0 when the variation has none
 */
extern "C" void* GetSSXCameraAlgorithmicHeader2(char* pScriptData, int entityIndex, int variationIndex) {
    return cScriptPlayerEntity_GetHeader1(cScriptPlayerMain_GetEntityScriptData(pScriptData, entityIndex),
                                          variationIndex);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraAlgorithmicFrame__FP19cScriptPlayerEntityP26tSSXFrameCameraAlgorithmic);
#ifdef SKIP_ASM
/**
 * Reads this frame's values of a camera script entity: @p out[i] is the current value of channel i for i = 0-8
 * (cScriptPlayerEntity::GetChannel, then the channel's virtual GetValue).
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @param out  receives 9 floats
 */
void GetSSXCameraAlgorithmicFrame(cScriptPlayerEntity* pPlayer, tSSXFrameCameraAlgorithmic* pFrame)
{
    pFrame->targetLeadDistance = *(float*)pPlayer->GetChannel(0)->GetValue();
    pFrame->targetLeadHeight = *(float*)pPlayer->GetChannel(1)->GetValue();
    pFrame->optimalTargetDistance = *(float*)pPlayer->GetChannel(2)->GetValue();
    pFrame->optimalPitch = *(float*)pPlayer->GetChannel(3)->GetValue();
    pFrame->optimalHeading = *(float*)pPlayer->GetChannel(4)->GetValue();
    pFrame->roll = *(float*)pPlayer->GetChannel(5)->GetValue();
    pFrame->fov = *(float*)pPlayer->GetChannel(6)->GetValue();
    pFrame->jitterFocus = *(float*)pPlayer->GetChannel(7)->GetValue();
    pFrame->jitterRoll = *(float*)pPlayer->GetChannel(8)->GetValue();
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraManagerHeader__FP19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Returns the custom header of a camera script entity (a cScriptPlayerEntity): its mpHeader.
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @return the header
 */
tSSXHeaderCameraManager* GetSSXCameraManagerHeader(cScriptPlayerEntity* pPlayer)
{
    return (tSSXHeaderCameraManager*)pPlayer->mpHeader;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraManagerHeader1);
#ifdef SKIP_ASM
/**
 * Returns the custom header of variation @p variationIndex of a camera script entity's script
 * (cScriptPlayerEntity::GetHeader).
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @param variationIndex  the variation index
 * @return the header, or 0 when the variation has none
 */
extern "C" void* GetSSXCameraManagerHeader1(void* pPlayer, int variationIndex)
{
    return ((cScriptPlayerEntity*)pPlayer)->GetHeader(variationIndex);
}
#endif
//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraManagerHeader2);
#ifdef SKIP_ASM
/**
 * Returns the custom header of variation @p variationIndex of entity @p entityIndex in camera script data
 * @p pScriptData: finds the entity's block with cScriptPlayerMain_GetEntityScriptData and reads the header with
 * cScriptPlayerEntity_GetHeader1.
 *
 * @param pScriptData  the raw script data
 * @param entityIndex  the entity index
 * @param variationIndex  the variation index
 * @return the header, or 0 when the variation has none
 */
extern "C" void* GetSSXCameraManagerHeader2(char* pScriptData, int entityIndex, int variationIndex) {
    return cScriptPlayerEntity_GetHeader1(cScriptPlayerMain_GetEntityScriptData(pScriptData, entityIndex),
                                          variationIndex);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXCameraManagerFrame__FP19cScriptPlayerEntityP22tSSXFrameCameraManager);
#ifdef SKIP_ASM
/**
 * Reads this frame's values of a camera-manager script entity from its channel 0: numActiveCamera is the current
 * value (the channel's virtual GetValue) and pActiveCameraList its GetCustom (cScriptPlayerEntity::GetChannel).
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @param frame  the frame to fill (On Tour tSSXFrameCameraManager* pFrame)
 */
void GetSSXCameraManagerFrame(cScriptPlayerEntity* pPlayer, tSSXFrameCameraManager* pFrame)
{
    pFrame->numActiveCamera = *(int*)pPlayer->GetChannel(0)->GetValue();
    pFrame->pActiveCameraList = (tActiveCamera*)pPlayer->GetChannel(0)->GetCustom();
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXActorHeader__FP19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Returns the actor header of an actor script entity (a cScriptPlayerEntity): its mpHeader.
 *
 * Rider and script-object code read the anchor type, base rotations and offset and the role flags from it.
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @return the header
 */
tSSXHeaderActor* GetSSXActorHeader(cScriptPlayerEntity* pPlayer)
{
    return (tSSXHeaderActor*)pPlayer->mpHeader;
}
#endif


//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXActorHeader__FP19cScriptPlayerEntityi);
#ifdef SKIP_ASM
/**
 * Returns the custom header of variation @p variationIndex of an actor script entity's script
 * (cScriptPlayerEntity::GetHeader).
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @param variationIndex  the variation index
 * @return the header, or 0 when the variation has none
 */
tSSXHeaderActor* GetSSXActorHeader(cScriptPlayerEntity* pPlayer, int variationIndex)
{
    return (tSSXHeaderActor*)pPlayer->GetHeader(variationIndex);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXActorHeader2);
#ifdef SKIP_ASM
/**
 * Returns the custom header of variation @p variationIndex of entity @p entityIndex in actor script data
 * @p pScriptData: finds the entity's block with cScriptPlayerMain_GetEntityScriptData and reads the header with
 * cScriptPlayerEntity_GetHeader1.
 *
 * @param pScriptData  the raw script data
 * @param entityIndex  the entity index
 * @param variationIndex  the variation index
 * @return the header, or 0 when the variation has none
 */
extern "C" void* GetSSXActorHeader2(char* pScriptData, int entityIndex, int variationIndex) {
    return cScriptPlayerEntity_GetHeader1(cScriptPlayerMain_GetEntityScriptData(pScriptData, entityIndex),
                                          variationIndex);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXActorFrame__FP19cScriptPlayerEntityP14tSSXFrameActor);
#ifdef SKIP_ASM
/**
 * Samples an actor script entity's channels into an actor frame.
 *
 * For channels 0..2 (cScriptPlayerEntity::GetChannel) it stores the first word of the channel's GetValue and its
 * GetCustom (numMainAnim..pSpeechEventArray); channels 3..8 each give one float through GetValue (posX..rotZ).
 * cRider::OnStartObjectUse, cRider::OnInSeqUpdate and cRider::OnInSeqKeyEvent read the rider's scripted pose this way.
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @param frame  the actor frame to fill (On Tour tSSXFrameActor* pFrame)
 */
void GetSSXActorFrame(cScriptPlayerEntity* pPlayer, tSSXFrameActor* pFrame)
{
    pFrame->numMainAnim = *(int*)pPlayer->GetChannel(0)->GetValue();
    pFrame->pMainAnimList = (tMainAnim*)pPlayer->GetChannel(0)->GetCustom();
    pFrame->numSound = *(int*)pPlayer->GetChannel(1)->GetValue();
    pFrame->pSoundList = (tSound*)pPlayer->GetChannel(1)->GetCustom();
    pFrame->numSpeechEvent = *(int*)pPlayer->GetChannel(2)->GetValue();
    pFrame->pSpeechEventArray = (tSpeechEvent*)pPlayer->GetChannel(2)->GetCustom();
    pFrame->posX = *(float*)pPlayer->GetChannel(3)->GetValue();
    pFrame->posY = *(float*)pPlayer->GetChannel(4)->GetValue();
    pFrame->posZ = *(float*)pPlayer->GetChannel(5)->GetValue();
    pFrame->rotX = *(float*)pPlayer->GetChannel(6)->GetValue();
    pFrame->rotY = *(float*)pPlayer->GetChannel(7)->GetValue();
    pFrame->rotZ = *(float*)pPlayer->GetChannel(8)->GetValue();
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXGameStateManagerFrame__FP19cScriptPlayerEntityP25tSSXFrameGameStateManager);
#ifdef SKIP_ASM
/**
 * Reads this frame's values of a game-state script entity from its channel 0: numGameState is the current value
 * (the channel's virtual GetValue) and pGameStateList its GetCustom (cScriptPlayerEntity::GetChannel).
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @param out  the tSSXFrameGameStateManager to fill (On Tour pFrame)
 */
void GetSSXGameStateManagerFrame(cScriptPlayerEntity* pPlayer, tSSXFrameGameStateManager* pFrame)
{
    pFrame->numGameState = *(int*)pPlayer->GetChannel(0)->GetValue();
    pFrame->pGameStateList = (tGameState*)pPlayer->GetChannel(0)->GetCustom();
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetSSXGameEventFrame__FP19cScriptPlayerEntityP18tSSXFrameGameEvent);
#ifdef SKIP_ASM
/**
 * Reads this frame's values of a game-event script entity: for channels 0-4, @p out[2i] is the current value (virtual
 * GetValue) and @p out[2i + 1] its GetCustom (cScriptPlayerEntity::GetChannel).
 *
 * @param pPlayer  the script entity player (a cScriptPlayerEntity)
 * @param out  receives ten words
 */
void GetSSXGameEventFrame(cScriptPlayerEntity* pPlayer, tSSXFrameGameEvent* pFrame)
{
    pFrame->numWorldScriptEvent = *(int*)pPlayer->GetChannel(0)->GetValue();
    pFrame->pWorldScriptEventArray = (tWorldScriptEvent*)pPlayer->GetChannel(0)->GetCustom();
    pFrame->numMusicEvent = *(int*)pPlayer->GetChannel(1)->GetValue();
    pFrame->pMusicEventArray = (tMusicEvent*)pPlayer->GetChannel(1)->GetCustom();
    pFrame->numSpeechEvent = *(int*)pPlayer->GetChannel(2)->GetValue();
    pFrame->pSpeechEventArray = (tSpeechEvent*)pPlayer->GetChannel(2)->GetCustom();
    pFrame->numSound = *(int*)pPlayer->GetChannel(3)->GetValue();
    pFrame->pSoundList = (tSound*)pPlayer->GetChannel(3)->GetCustom();
    pFrame->numEnviroState = *(int*)pPlayer->GetChannel(4)->GetValue();
    pFrame->pEnviroStateList = (tEnviroState*)pPlayer->GetChannel(4)->GetCustom();
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", __21cScriptDatabaseObject);
#ifdef SKIP_ASM
/**
 * Constructs the script database and makes it the current one (cScriptDatabaseObject::mpDatabaseObject): no objects,
 * and every entity record empty (no entity, object or player, relation none, not reserved).
 */
cScriptDatabaseObject::cScriptDatabaseObject()
{
    cScriptDatabaseObject::mpDatabaseObject = this;
    for (int i = 19; i >= 0; i--) {
        mpObjectDatabase[i] = 0;
    }
    for (int i = 0; i < 30; i++) {
        mEntityDatabase[i].pEntity = 0;
        mEntityDatabase[i].objID = -1;
        mEntityDatabase[i].playerID = -1;
        mEntityDatabase[i].relation = keScriptEntityRelation_None;
        mEntityDatabase[i].reservedPlayerID = -1;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", _$_21cScriptDatabaseObject);
#ifdef SKIP_ASM
/**
 * Destroys the script database: removes every registered object (RemoveObjectAll) and clears the global database
 * pointer cScriptDatabaseObject::mpDatabaseObject (On Tour cScriptDatabaseObject::mpDatabaseObject, the object
 * cScriptDatabaseObject::GetDatabaseObject returns). ~cBXScriptEngine chains to it.
 */
cScriptDatabaseObject::~cScriptDatabaseObject()
{
    RemoveObjectAll();
    cScriptDatabaseObject::mpDatabaseObject = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", AddObject__21cScriptDatabaseObjectP13cScriptObject);
#ifdef SKIP_ASM
extern "C" int AddEntity__21cScriptDatabaseObjectiP13cScriptEntity(cScriptDatabaseObject* self, int idx, void* item);

/**
 * Adds a script object to the database and registers its script entities; returns the object's ID.
 *
 * Stores @p scriptObject in the first free of the 20 mpObjectDatabase slots, then registers each of its script entities
 * (its virtual GetScriptEntity, slot 7, for 0 to its slot 6 count) with cScriptDatabaseObject::AddEntity under that ID.
 *
 * Likely bug: with all 20 slots taken the object is not stored, yet its entities are registered under ID 20 and 20 is
 * returned.
 *
 * @param scriptObject  the script object
 * @return the object ID (slot index)
 */
int cScriptDatabaseObject::AddObject(cScriptObject* scriptObject)
{
    int i;
    for (i = 0; i < 20; i++) {
        if (mpObjectDatabase[i] == 0) {
            mpObjectDatabase[i] = scriptObject;
            break;
        }
    }
    int k = 0;
    int n = scriptObject->GetNumScriptEntities();
    for (; k < n; k++) {
        AddEntity(i, scriptObject->GetScriptEntity(k));
    }
    return i;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", RemoveObject__21cScriptDatabaseObjecti);
#ifdef SKIP_ASM
extern "C" int RemoveEntity__21cScriptDatabaseObjectP13cScriptEntity(cScriptDatabaseObject* self, void* msg);

// cScriptObject's virtual GetNumScriptEntities (slot 6; a pure virtual in cScriptObject).
static inline int scriptObjNumEntities(cScriptObject* obj)
{
    return obj->GetNumScriptEntities();
}

// cScriptObject's virtual GetScriptEntity (slot 7; a pure virtual in cScriptObject).
static inline cScriptEntity* scriptObjEntity(cScriptObject* obj, int i)
{
    return obj->GetScriptEntity(i);
}

/**
 * Removes the script object with ID @p idx from the database, unregistering its script entities.
 *
 * Each of the object's entities (its virtual GetScriptEntity, slot 7, for 0 to its slot 6 count) is removed with
 * cScriptDatabaseObject::RemoveEntity, then the mpObjectDatabase slot is cleared.
 *
 * @param idx  the object ID
 * @return true, or false when the slot was empty
 */
bool cScriptDatabaseObject::RemoveObject(int idx)
{
    cScriptObject* obj = mpObjectDatabase[idx];
    if (obj == 0) return false;
    int k = 0;
    int n = scriptObjNumEntities(obj);
    for (; k < n; k++) {
        RemoveEntity(scriptObjEntity(obj, k));
    }
    mpObjectDatabase[idx] = 0;
    return true;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", RemoveObjectAll__21cScriptDatabaseObject);
#ifdef SKIP_ASM
/**
 * Removes every object registered in the script object database.
 *
 * For each of the 20 mpObjectDatabase slots that holds an object it calls virtual slot 3 (vtable at +0x2A8) with
 * the slot index. cScriptDatabaseObject's own slot 3 (cScriptDatabaseObject::RemoveObject) unregisters the object's
 * script entities and clears the slot; cSSXScriptEngine overrides it with cSSXScriptEngine::RemoveObject.
 */
void cScriptDatabaseObject::RemoveObjectAll()
{
    int i;
    for (i = 0; i < 20; i++) {
        if (mpObjectDatabase[i] != 0) {
            RemoveObject(i);
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", MarkObjectAsReserved__21cScriptDatabaseObjectii);
#ifdef SKIP_ASM
extern "C" void MarkEntityAsReserved__21cScriptDatabaseObjectP13cScriptEntityi(cScriptDatabaseObject* self, void* a1, int a2);

/**
 * Reserves every script entity of object @p idx for player @p val (cScriptDatabaseObject::MarkEntityAsReserved on each
 * of the object's virtual GetScriptEntity results).
 *
 * Quirk: an empty object slot is dereferenced unchecked.
 *
 * @param idx  the object ID
 * @param val  the player ID
 */
void cScriptDatabaseObject::MarkObjectAsReserved(int idx, int val)
{
    cScriptObject* obj = mpObjectDatabase[idx];
    int i = 0;
    int n = obj->GetNumScriptEntities();
    for (; i < n; i++) {
        MarkEntityAsReserved(obj->GetScriptEntity(i), val);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", MarkObjectAsUnreserved__21cScriptDatabaseObjecti);
#ifdef SKIP_ASM
extern "C" void MarkEntityAsUnreserved__21cScriptDatabaseObjectP13cScriptEntity(cScriptDatabaseObject* self, void* a1);

/**
 * Clears the reservation of every script entity of object @p idx (cScriptDatabaseObject::MarkEntityAsUnreserved on each
 * of the object's virtual GetScriptEntity results).
 *
 * @param idx  the object ID
 */
void cScriptDatabaseObject::MarkObjectAsUnreserved(int idx)
{
    cScriptObject* obj = mpObjectDatabase[idx];
    int i = 0;
    int n = scriptObjNumEntities(obj);
    for (; i < n; i++) {
        MarkEntityAsUnreserved(scriptObjEntity(obj, i));
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", IsObjInUseByPlayer__21cScriptDatabaseObjectii);
#ifdef SKIP_ASM
extern "C" int IsEntityInUseByPlayer__21cScriptDatabaseObjectii(cScriptDatabaseObject* self, int i, int val);

// PORT: cSSXScriptEngine::IsObjInUseByPlayer declares cScriptDatabaseObject::IsObjInUseByPlayer as void; it really
// returns a bool.

/**
 * Returns whether any script entity of object @p idx is in use by player @p val
 * (cScriptDatabaseObject::IsEntityInUseByPlayer on each entity's database ID, mDBID).
 *
 * @param idx  the object ID
 * @param val  the player ID
 * @return true when one is
 */
bool cScriptDatabaseObject::IsObjInUseByPlayer(int idx, int val)
{
    cScriptObject* obj = mpObjectDatabase[idx];
    int i = 0;
    int n = scriptObjNumEntities(obj);
    for (; i < n; i++) {
        if (IsEntityInUseByPlayer(scriptObjEntity(obj, i)->mDBID,
                                                        val)) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", IsEntityInUseByPlayer__21cScriptDatabaseObjectii);
#ifdef SKIP_ASM
/**
 * Returns whether entity record @p i of the database (mEntityDatabase, 0x14 each) is used by player @p val (its player
 * ID, +0x8 of the record).
 *
 * @param i  the entity's database ID
 * @param val  the player ID
 * @return whether it is
 */
bool cScriptDatabaseObject::IsEntityInUseByPlayer(int i, int val)
{
    return mEntityDatabase[i].playerID == val;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetDatabaseObject__21cScriptDatabaseObject);
#ifdef SKIP_ASM
/**
 * Returns the current script database object, cScriptDatabaseObject::mpDatabaseObject (set by its constructor
 * cScriptDatabaseObject::cScriptDatabaseObject).
 *
 * @return the database
 */
cScriptDatabaseObject* cScriptDatabaseObject::GetDatabaseObject()
{
    return cScriptDatabaseObject::mpDatabaseObject;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetPlayerIDByEntity__21cScriptDatabaseObjectP13cScriptEntity);
#ifdef SKIP_ASM
/**
 * Returns the player using a script entity: its record's player ID (+0x8) when the record's relation (+0xC) is 1
 * (used), else -1. The record is mEntityDatabase[the entity's database ID, +0x4].
 *
 * @param entity  the script entity
 * @return the player ID, or -1
 */
int cScriptDatabaseObject::GetPlayerIDByEntity(cScriptEntity* entity)
{
    tScriptEntityRecord* record = &((&mEntityDatabase[0]))[entity->mDBID];
    if (record->relation != keScriptEntityRelation_InUse) {
        return -1;
    }
    return record->playerID;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetObject__21cScriptDatabaseObjecti);
#ifdef SKIP_ASM
/**
 * Returns the script object with ID @p i: mpObjectDatabase[@p i].
 *
 * @param i  the object ID
 * @return the object, or 0
 */
cScriptObject* cScriptDatabaseObject::GetObject(int i)
{
    return mpObjectDatabase[i];
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", AddEntity__21cScriptDatabaseObjectiP13cScriptEntity);
#ifdef SKIP_ASM
/**
 * Registers a script entity of object @p idx in the first free of the 30 entity records and gives the entity that
 * record's index as its database ID (mDBID).
 *
 * Likely bug: with all 30 records taken nothing is stored and 30 is returned, leaving the entity's ID unchanged.
 *
 * @param idx  the owning object's ID
 * @param item  the script entity
 * @return the record index
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int cScriptDatabaseObject::AddEntity(int idx, cScriptEntity* item)
{
    int i;
    for (i = 0; i < 30; i++) {
#if RETAIL_VTABLES
        int off = i * 20 + 80;
        if (*(void**)((char*)this + off) == 0) {
            *(int*)((char*)this + off + 4) = idx;
            *(void**)((char*)this + off) = item;
            ((int*)item)[1] = i;
            break;
        }
#else
        if (mEntityDatabase[i].pEntity == 0) {
            cScriptEntity* entity = static_cast<cScriptEntity*>(item);
            mEntityDatabase[i].objID = idx;
            mEntityDatabase[i].pEntity = entity;
            entity->mDBID = i;
            break;
        }
#endif /* RETAIL_VTABLES */
    }
    return i;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", RemoveEntity__21cScriptDatabaseObjectP13cScriptEntity);
#ifdef SKIP_ASM
/**
 * Unregisters a script entity: frees its record (mEntityDatabase[its database ID, +0x4]).
 *
 * An entity marked used (relation 1) is first cut off from its InSeq entity (DetachEntity). The entity's
 * database ID is set to -1 and the record cleared (no entity, object -1, player -1, relation 0, reserved -1).
 *
 * @param msg  the script entity
 * @return always 1
 */
int cScriptDatabaseObject::RemoveEntity(cScriptEntity* msg)
{
    cScriptEntity* entity = msg;
    tScriptEntityRecord* record = &mEntityDatabase[entity->mDBID];
    if (record->relation == keScriptEntityRelation_InUse) {
        entity->DetachEntity();
    }
    record->pEntity->mDBID = -1;
    record->objID = -1;
    record->pEntity = 0;
    record->playerID = -1;
    record->relation = keScriptEntityRelation_None;
    record->reservedPlayerID = -1;
    return 1;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", MarkEntityAsUsed__21cScriptDatabaseObjectP13cScriptEntityi);
#ifdef SKIP_ASM
/**
 * Marks a script entity as used by player @p value.
 *
 * When the entity's object is not yet in use by that player (the database's virtual slot 4, IsObjInUseByPlayer-style,
 * cScriptDatabaseObject::IsObjInUseByPlayer in the base), the object's own virtual slot 4 (OnStartObjectUse) is called
 * with the player. Then the record (mEntityDatabase[@p key's mDBID]) takes the player ID (playerID) and relation 1.
 *
 * @param key  the script entity
 * @param value  the player ID
 */
void cScriptDatabaseObject::MarkEntityAsUsed(cScriptEntity* key, int value)
{
    tScriptEntityRecord* record = &mEntityDatabase[key->mDBID];
    if (!IsObjInUseByPlayer(record->objID, value)) {
        mpObjectDatabase[record->objID]->OnStartObjectUse(value);
    }
    record->playerID = value;
    record->relation = keScriptEntityRelation_InUse;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", MarkEntityAsFree__21cScriptDatabaseObjectP13cScriptEntity);
#ifdef SKIP_ASM
/**
 * Marks a script entity as free again.
 *
 * Clears its record's player ID (-1) and relation (0); when the object is no longer in use by the old player (the
 * database's virtual slot 4, cScriptDatabaseObject::IsObjInUseByPlayer in the base), the object's virtual slot 5
 * (OnEndObjectUse) is called with that player.
 *
 * @param key  the script entity
 */
void cScriptDatabaseObject::MarkEntityAsFree(cScriptEntity* key)
{
    tScriptEntityRecord* record = &mEntityDatabase[key->mDBID];
    int old = record->playerID;
    record->playerID = -1;
    record->relation = keScriptEntityRelation_None;
    if (!IsObjInUseByPlayer(record->objID, old)) {
        mpObjectDatabase[record->objID]->OnEndObjectUse(old);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", MarkEntityAsReserved__21cScriptDatabaseObjectP13cScriptEntityi);
#ifdef SKIP_ASM
/**
 * Reserves a script entity for player @p playerId: its record's reserved player ID (+0x10).
 *
 * @param entity  the script entity
 * @param playerId  the player ID
 */
void cScriptDatabaseObject::MarkEntityAsReserved(cScriptEntity* entity, int playerId)
{
    int i = entity->mDBID;
    mEntityDatabase[i].reservedPlayerID = playerId;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", MarkEntityAsUnreserved__21cScriptDatabaseObjectP13cScriptEntity);
#ifdef SKIP_ASM
/**
 * Clears a script entity's reservation: its record's reserved player ID (+0x10) becomes -1.
 *
 * @param entity  the script entity
 */
void cScriptDatabaseObject::MarkEntityAsUnreserved(cScriptEntity* entity)
{
    int i = entity->mDBID;
    mEntityDatabase[i].reservedPlayerID = -1;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptdbobject", GetAvailableEntities__21cScriptDatabaseObjectiPP13cScriptEntityi);
#ifdef SKIP_ASM
/**
 * Lists up to @p max script entities available to player @p key: registered, not in use (relation not 1) and not
 * reserved for another player (reserved ID negative or @p key).
 *
 * @param key  the player ID
 * @param out  receives the entities
 * @param max  the most to list
 * @return the number listed
 */
int cScriptDatabaseObject::GetAvailableEntities(int key, cScriptEntity** out, int max)
{
    int n = 0;
    int i = 0;
    tScriptEntityRecord* record = ((&mEntityDatabase[0]));
    while (i < 30 && n != max) {
        if (record->pEntity != 0 && record->relation != keScriptEntityRelation_InUse
            && (record->reservedPlayerID < 0 || record->reservedPlayerID == key)) {
            *out++ = record->pEntity;
            n++;
        }
        i++;
        if (i < 30) record = &((&mEntityDatabase[0]))[i];
    }
    return n;
}
#endif
