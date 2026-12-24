#ifndef SCRIPTER_SCRIPTDBOBJECT_H
#define SCRIPTER_SCRIPTDBOBJECT_H

// scripter/scriptdbobject.cpp: its functions and data outside a class.

struct tSSXFrameActor;
struct tSSXFrameCameraManager;
struct tSSXFrameGameEvent;
struct tSSXHeaderActor;
struct tSSXHeaderCameraAlgorithmic;
struct tSSXHeaderCameraManual;
struct tSSXHeaderCameraSubject;
struct tSSXHeaderCameraTarget;
struct tSSXScriptHeader;

extern "C" void GetSSXActorFrame(void* pPlayer, tSSXFrameActor* frame);
extern "C" void GetSSXCameraManagerFrame(void* pPlayer, tSSXFrameCameraManager* frame);
extern "C" void GetSSXCameraManualFrame(void* pPlayer, float* out);
extern "C" void GetSSXCameraSubjectFrame(void* pPlayer, float* out);
extern "C" void GetSSXCameraTargetFrame(void* pPlayer, float* out);
extern "C" void GetSSXGameEventFrame(void* pPlayer, tSSXFrameGameEvent* out);
extern "C" void GetSSXGameStateManagerFrame(void* pPlayer, void* out);
tSSXHeaderActor* GetSSXActorHeader(void* pPlayer);
tSSXHeaderCameraAlgorithmic* GetSSXCameraAlgorithmicHeader(void* pPlayer) __asm__("GetSSXCameraAlgorithmicHeader__FPv");
tSSXHeaderCameraManual* GetSSXCameraManualHeader(void* pPlayer) __asm__("GetSSXCameraManualHeader__FPv");
tSSXHeaderCameraSubject* GetSSXCameraSubjectHeader(void* pPlayer) __asm__("GetSSXCameraSubjectHeader__FPv");
tSSXHeaderCameraTarget* GetSSXCameraTargetHeader(void* pPlayer) __asm__("GetSSXCameraTargetHeader__FPv");
tSSXScriptHeader* GetSSXScriptHeader(void* pPlayer) __asm__("GetSSXScriptHeader__FPv");
tSSXScriptHeader* GetSSXScriptHeader1(void* pScriptData);
void* GetSSXActorHeader1(void* pPlayer, int variationIndex) __asm__("GetSSXActorHeader1__FPv");

#endif // SCRIPTER_SCRIPTDBOBJECT_H
