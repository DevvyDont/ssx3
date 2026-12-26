#ifndef SCRIPTER_SCRIPTDBOBJECT_H
#define SCRIPTER_SCRIPTDBOBJECT_H

// What SSX puts into a sequence script (inseq/): the header of the script and of each entity, and an entity's values
// in the current frame. Which header and frame an entity has goes by its type (eSSXEntityType).

struct cScriptPlayerEntity;
struct cScriptPlayerMain;
struct tSSXFrameActor;
struct tSSXFrameCameraAlgorithmic;
struct tSSXFrameCameraManager;
struct tSSXFrameCameraManual;
struct tSSXFrameCameraSubject;
struct tSSXFrameCameraTarget;
struct tSSXFrameGameEvent;
struct tSSXFrameGameStateManager;
struct tSSXHeaderActor;
struct tSSXHeaderCameraAlgorithmic;
struct tSSXHeaderCameraManager;
struct tSSXHeaderCameraManual;
struct tSSXHeaderCameraSubject;
struct tSSXHeaderCameraTarget;
struct tSSXScriptHeader;

tSSXScriptHeader* GetSSXScriptHeader(cScriptPlayerMain* pPlayer);
tSSXScriptHeader* GetSSXScriptHeader(const char* pScriptData);

tSSXHeaderCameraManual* GetSSXCameraManualHeader(cScriptPlayerEntity* pPlayer);
tSSXHeaderCameraTarget* GetSSXCameraTargetHeader(cScriptPlayerEntity* pPlayer);
tSSXHeaderCameraSubject* GetSSXCameraSubjectHeader(cScriptPlayerEntity* pPlayer);
tSSXHeaderCameraAlgorithmic* GetSSXCameraAlgorithmicHeader(cScriptPlayerEntity* pPlayer);
tSSXHeaderCameraManager* GetSSXCameraManagerHeader(cScriptPlayerEntity* pPlayer);
tSSXHeaderActor* GetSSXActorHeader(cScriptPlayerEntity* pPlayer);
tSSXHeaderActor* GetSSXActorHeader(cScriptPlayerEntity* pPlayer, int variationIndex);

void GetSSXCameraManualFrame(cScriptPlayerEntity* pPlayer, tSSXFrameCameraManual* pFrame);
void GetSSXCameraTargetFrame(cScriptPlayerEntity* pPlayer, tSSXFrameCameraTarget* pFrame);
void GetSSXCameraSubjectFrame(cScriptPlayerEntity* pPlayer, tSSXFrameCameraSubject* pFrame);
void GetSSXCameraAlgorithmicFrame(cScriptPlayerEntity* pPlayer, tSSXFrameCameraAlgorithmic* pFrame);
void GetSSXCameraManagerFrame(cScriptPlayerEntity* pPlayer, tSSXFrameCameraManager* pFrame);
void GetSSXActorFrame(cScriptPlayerEntity* pPlayer, tSSXFrameActor* pFrame);
void GetSSXGameStateManagerFrame(cScriptPlayerEntity* pPlayer, tSSXFrameGameStateManager* pFrame);
void GetSSXGameEventFrame(cScriptPlayerEntity* pPlayer, tSSXFrameGameEvent* pFrame);

#endif // SCRIPTER_SCRIPTDBOBJECT_H
