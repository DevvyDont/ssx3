#include "common.h"
#include "camera/script/scriptalgorithms.h"

#include "ai/ai.h"
#include "ai/rider.h"
#include "animation/animmodel.h"
#include "bx/mathconst.h"
#include "camera/camera.h"
#include "camera/script/scriptcontroller.h"
#include "eefpu.h"
#include "inseq/scriptplayerentity.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "scripter/scriptdbobject.h"
#include "scripter/scriptentitycam.h"
#include "scripter/scriptobjcamera.h"
#include "scripter/ssxscriptengine.h"
#include "units.h"

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", __16cScriptAlgorithm);
#ifdef SKIP_ASM
cScriptAlgorithm::cScriptAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_SCRIPT_GENERIC;
    ScriptObj = 0;
    Controller = SSXApp->Game->ViewMan->PlayerCamera[0]->ScriptController;
    Target = t4vect_Origin;
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", setScriptObj__16cScriptAlgorithmP16cScriptObjCamera);
#ifdef SKIP_ASM
void cScriptAlgorithm::setScriptObj(cScriptObjCamera* scriptObj)
{
    ScriptObj = scriptObj;
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", getScriptObj__16cScriptAlgorithm);
#ifdef SKIP_ASM
cScriptObjCamera* cScriptAlgorithm::getScriptObj()
{
    return ScriptObj;
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", __22cScriptManualAlgorithm);
#ifdef SKIP_ASM
cScriptManualAlgorithm::cScriptManualAlgorithm()
{
    Position = t4vect_Origin;
    AlgorithmType = CAMERA_ALGORITHM_SCRIPT_MANUAL;
    Heading = 0.0f;
    Pitch = 0.0f;
    Roll = 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", snap__22cScriptManualAlgorithmi);
#ifdef SKIP_ASM
void cScriptManualAlgorithm::snap(int subjectID)
{
    update();
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", snapCurrent__22cScriptManualAlgorithm);
#ifdef SKIP_ASM
void cScriptManualAlgorithm::snapCurrent()
{
    snap(0);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", update__22cScriptManualAlgorithm);
#ifdef SKIP_ASM
void cScriptManualAlgorithm::update()
{
    cScriptPlayerEntity* player = ScriptObj->GetCameraEntity()->GetPlayer();
    tSSXHeaderCameraManual* header = GetSSXCameraManualHeader(player);
    const t4Matrix& baseTransform = *ScriptObj->GetBaseTransform();
    Near = header->nearPlane;
    Far = header->farPlane;
    GetSSXCameraManualFrame(player, &FrameInfo);
    View = deg2rad(FrameInfo.fov);
    Position = t4Vector(FrameInfo.posX, FrameInfo.posY, FrameInfo.posZ, 1.0f);
    Position = baseTransform * Position;
    Roll = deg2rad(FrameInfo.roll) + ScriptObj->GetBaseRotX();
    Target = baseTransform * t4Vector(FrameInfo.targetX, FrameInfo.targetY, FrameInfo.targetZ, 1.0f);
    t4Vector toTarget = Target - Position;
    Heading = ATan2F(toTarget.y, toTarget.x);
    Pitch = ATan2F(toTarget.z, ~t2Vector(toTarget));
    Jitterer.updatePositionalJitter(FrameInfo.jitterFocus);
    Jitterer.updateRollJitter(FrameInfo.jitterRoll);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", getPose__22cScriptManualAlgorithm);
#ifdef SKIP_ASM
tPose cScriptManualAlgorithm::getPose()
{
    t4Matrix mat;
    mat.setIdentity();
    mat.translate(Position + Jitterer.getPositionalJitter(Heading, Pitch));
    mat.rotate(t4vect_XAxis, Roll + Jitterer.getRollJitter());
    mat.rotate(t4vect_YAxis, -Pitch);
    mat.rotate(t4vect_ZAxis, Heading);
    return tPose(mat);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", __21cScriptPointAlgorithm);
#ifdef SKIP_ASM
cScriptPointAlgorithm::cScriptPointAlgorithm()
{
    Position = t4vect_Origin;
    AlgorithmType = CAMERA_ALGORITHM_SCRIPT_POINT;
    Roll = 0.0f;
    Heading = 0.0f;
    Pitch = 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", snap__21cScriptPointAlgorithmi);
#ifdef SKIP_ASM
void cScriptPointAlgorithm::snap(int subjectID)
{
    update();
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", snapCurrent__21cScriptPointAlgorithm);
#ifdef SKIP_ASM
void cScriptPointAlgorithm::snapCurrent()
{
    snap(0);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", update__21cScriptPointAlgorithm);
#ifdef SKIP_ASM
void cScriptPointAlgorithm::update()
{
    cScriptPlayerEntity* player = ScriptObj->GetCameraEntity()->GetPlayer();
    tSSXHeaderCameraTarget* header = GetSSXCameraTargetHeader(player);
    const t4Matrix& baseTransform = *ScriptObj->GetBaseTransform();
    Near = header->nearPlane;
    Far = header->farPlane;
    GetSSXCameraTargetFrame(player, &FrameInfo);
    Near = header->nearPlane;
    Far = header->farPlane;
    View = deg2rad(FrameInfo.fov);
    Heading = deg2rad(FrameInfo.heading) + ScriptObj->GetBaseRotZ();
    Pitch = deg2rad(FrameInfo.pitch) + ScriptObj->GetBaseRotY();
    Roll = deg2rad(FrameInfo.roll) + ScriptObj->GetBaseRotX();
    Target = baseTransform * t4Vector(FrameInfo.targetX, FrameInfo.targetY, FrameInfo.targetZ, 1.0f);
    float sinHeading, cosHeading, sinPitch, cosPitch;
    fSinCos(Heading, sinHeading, cosHeading);
    fSinCos(Pitch, sinPitch, cosPitch);
    t4Vector look(cosPitch * cosHeading, cosPitch * sinHeading, sinPitch, 0.0f);
    Position = Target - look * FrameInfo.targetDistance;
    Jitterer.updatePositionalJitter(FrameInfo.jitterFocus);
    Jitterer.updateRollJitter(FrameInfo.jitterRoll);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", getPose__21cScriptPointAlgorithm);
#ifdef SKIP_ASM
tPose cScriptPointAlgorithm::getPose()
{
    t4Matrix mat;
    mat.setIdentity();
    mat.translate(Position + Jitterer.getPositionalJitter(Heading, Pitch));
    mat.rotate(t4vect_XAxis, Roll + Jitterer.getRollJitter());
    mat.rotate(t4vect_YAxis, -Pitch);
    mat.rotate(t4vect_ZAxis, Heading);
    return tPose(mat);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", __22cScriptTargetAlgorithm);
#ifdef SKIP_ASM
cScriptTargetAlgorithm::cScriptTargetAlgorithm()
{
    Position = t4vect_Origin;
    AlgorithmType = CAMERA_ALGORITHM_SCRIPT_TARGET;
    Roll = 0.0f;
    Heading = 0.0f;
    Pitch = 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", snap__22cScriptTargetAlgorithmi);
#ifdef SKIP_ASM
void cScriptTargetAlgorithm::snap(int subjectID)
{
    update();
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", snapCurrent__22cScriptTargetAlgorithm);
#ifdef SKIP_ASM
void cScriptTargetAlgorithm::snapCurrent()
{
    snap(0);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", update__22cScriptTargetAlgorithm);
#ifdef SKIP_ASM
void cScriptTargetAlgorithm::update()
{
    cScriptPlayerEntity* player = ScriptObj->GetCameraEntity()->GetPlayer();
    tSSXHeaderCameraSubject* header = GetSSXCameraSubjectHeader(player);
    const t4Matrix& baseTransform = *ScriptObj->GetBaseTransform();
    cRider* rider = ScriptEngine->GetSubjectRider(header->subject, player->mpOwner);
    if (rider == 0) rider = SSXApp->Game->AI->Riders[0];
    Near = header->nearPlane;
    Far = header->farPlane;
    GetSSXCameraSubjectFrame(player, &FrameInfo);
    t4Vector scale = rider->mAnimModel->ScaleVect;
    View = deg2rad(FrameInfo.fov);
    Roll = deg2rad(FrameInfo.roll) + ScriptObj->GetBaseRotX();
    Position = t4Vector(FrameInfo.posX, FrameInfo.posY, FrameInfo.posZ, Position.w);
    Position = baseTransform * Position;
    Target = *rider->getPosition() + rider->getFront() * (FrameInfo.targetLeadDistance * scale.y)
        + rider->getUp() * (FrameInfo.targetLeadHeight * scale.x);
    t4Vector toTarget = Target - Position;
    Heading = ATan2F(toTarget.y, toTarget.x);
    Pitch = ATan2F(toTarget.z, ~t2Vector(toTarget));
    Jitterer.updatePositionalJitter(FrameInfo.jitterFocus);
    Jitterer.updateRollJitter(FrameInfo.jitterRoll);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", getPose__22cScriptTargetAlgorithm);
#ifdef SKIP_ASM
tPose cScriptTargetAlgorithm::getPose()
{
    t4Matrix mat;
    mat.setIdentity();
    mat.translate(Position + Jitterer.getPositionalJitter(Heading, Pitch));
    mat.rotate(t4vect_XAxis, Roll + Jitterer.getRollJitter());
    mat.rotate(t4vect_YAxis, -Pitch);
    mat.rotate(t4vect_ZAxis, Heading);
    return tPose(mat);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", __24cScriptRelativeAlgorithm);
#ifdef SKIP_ASM
cScriptRelativeAlgorithm::cScriptRelativeAlgorithm()
{
    Position = t4vect_Origin;
    AlgorithmType = CAMERA_ALGORITHM_SCRIPT_RELATIVE;
    Roll = 0.0f;
    Heading = 0.0f;
    Pitch = 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", snap__24cScriptRelativeAlgorithmi);
#ifdef SKIP_ASM
// Straight to its place. It leaves Heading and Pitch to the next update.
void cScriptRelativeAlgorithm::snap(int subjectID)
{
    cScriptPlayerEntity* player = ScriptObj->GetCameraEntity()->GetPlayer();
    tSSXHeaderCameraAlgorithmic* header = GetSSXCameraAlgorithmicHeader(player);
    GetSSXCameraAlgorithmicFrame(player, &FrameInfo);
    Near = header->nearPlane;
    Far = header->farPlane;
    View = deg2rad(FrameInfo.fov);
    Roll = deg2rad(FrameInfo.roll) + ScriptObj->GetBaseRotX();
    cRider* rider = ScriptEngine->GetSubjectRider(header->subject, player->mpOwner);
    if (rider == 0) rider = SSXApp->Game->AI->Riders[0];
    t4Vector scale = rider->mAnimModel->ScaleVect;
    Target = *rider->getPosition() + rider->getFront() * (FrameInfo.targetLeadDistance * scale.y)
        + rider->getUp() * (FrameInfo.targetLeadHeight * scale.x);
    float heading;
    float pitch;
    float distance;
    if (!header->areAnglesWorldRelative) {
        t4Vector front = rider->getFront();
        const t4Vector& frontRef = front;       // (retail's code comes only with x and y read through a reference)
        float optimalPitch = deg2rad(FrameInfo.optimalPitch);
        pitch = ATan2F(front.z, ~t2Vector(front)) - optimalPitch;
        float optimalHeading = deg2rad(FrameInfo.optimalHeading);
        heading = optimalHeading + ATan2F(frontRef.y, frontRef.x);
        distance = FrameInfo.optimalTargetDistance;
    } else {
        pitch = deg2rad(FrameInfo.optimalPitch);
        heading = deg2rad(FrameInfo.optimalHeading);
        distance = FrameInfo.optimalTargetDistance;
    }
    heading += ScriptObj->GetBaseRotZ();
    pitch += ScriptObj->GetBaseRotY();
    float sinHeading, cosHeading, sinPitch, cosPitch;
    fSinCos(heading, sinHeading, cosHeading);
    fSinCos(pitch, sinPitch, cosPitch);
    t4Vector look(cosPitch * cosHeading, cosPitch * sinHeading, -sinPitch, 0.0f);
    Position = Target - look * distance;
    Jitterer.updatePositionalJitter(FrameInfo.jitterFocus);
    Jitterer.updateRollJitter(FrameInfo.jitterRoll);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", snapCurrent__24cScriptRelativeAlgorithm);
#ifdef SKIP_ASM
void cScriptRelativeAlgorithm::snapCurrent()
{
    snap(0);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", update__24cScriptRelativeAlgorithm);
#ifdef SKIP_ASM
// Eases to where snap would put it, no faster than the script allows.
void cScriptRelativeAlgorithm::update()
{
    cScriptPlayerEntity* player = ScriptObj->GetCameraEntity()->GetPlayer();
    tSSXHeaderCameraAlgorithmic* header = GetSSXCameraAlgorithmicHeader(player);
    cRider* rider = ScriptEngine->GetSubjectRider(header->subject, player->mpOwner);
    if (rider == 0) rider = SSXApp->Game->AI->Riders[0];
    Near = header->nearPlane;
    Far = header->farPlane;
    GetSSXCameraAlgorithmicFrame(player, &FrameInfo);
    View = deg2rad(FrameInfo.fov);
    Roll = deg2rad(FrameInfo.roll) + ScriptObj->GetBaseRotX();
    float heading;
    float pitch;
    float distance;
    if (!header->areAnglesWorldRelative) {
        t4Vector front = rider->getFront();
        const t4Vector& frontRef = front;       // (retail's code comes only with x and y read through a reference)
        float optimalPitch = deg2rad(FrameInfo.optimalPitch);
        pitch = ATan2F(front.z, ~t2Vector(front)) - optimalPitch;
        float optimalHeading = deg2rad(FrameInfo.optimalHeading);
        heading = optimalHeading + ATan2F(frontRef.y, frontRef.x);
        distance = FrameInfo.optimalTargetDistance;
    } else {
        pitch = deg2rad(FrameInfo.optimalPitch);
        heading = deg2rad(FrameInfo.optimalHeading);
        distance = FrameInfo.optimalTargetDistance;
    }
    pitch += ScriptObj->GetBaseRotY();
    heading += ScriptObj->GetBaseRotZ();
    t4Vector scale = rider->mAnimModel->ScaleVect;
    Target = *rider->getPosition() + rider->getFront() * (FrameInfo.targetLeadDistance * scale.y)
        + rider->getUp() * (FrameInfo.targetLeadHeight * scale.x);
    float sinHeading, cosHeading, sinPitch, cosPitch;
    fSinCos(heading, sinHeading, cosHeading);
    fSinCos(pitch, sinPitch, cosPitch);
    t4Vector look(cosPitch * cosHeading, cosPitch * sinHeading, -sinPitch, 0.0f);
    t4Vector idealPos = Target - look * distance;
    t4Vector newPos = idealPos * header->stickiness + Position * (1.0f - header->stickiness);
    newPos.w = 1.0f;
    t4Vector step = newPos - Position;
    float maxSpeed = header->maxSpeed;
    if (maxSpeed < Vec4Length(step) * (1.0f / (1.0f / 60.0f))) {
        Position = Position + Vec4Normalize(step) * (maxSpeed * (1.0f / 60.0f));
        Position.w = 1.0f;
    } else {
        Position = newPos;
    }
    t4Vector toTarget = Target - Position;
    Heading = ATan2F(toTarget.y, toTarget.x);
    Pitch = ATan2F(toTarget.z, ~t2Vector(toTarget));
    Jitterer.updatePositionalJitter(FrameInfo.jitterFocus);
    Jitterer.updateRollJitter(FrameInfo.jitterRoll);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", getPose__24cScriptRelativeAlgorithm);
#ifdef SKIP_ASM
tPose cScriptRelativeAlgorithm::getPose()
{
    t4Matrix mat;
    mat.setIdentity();
    mat.translate(Position + Jitterer.getPositionalJitter(Heading, Pitch));
    mat.rotate(t4vect_XAxis, Roll + Jitterer.getRollJitter());
    mat.rotate(t4vect_YAxis, -Pitch);
    mat.rotate(t4vect_ZAxis, Heading);
    return tPose(mat);
}
#endif
