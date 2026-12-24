#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "bx/math3d.h"
#include "camera/script/scriptalgorithms.h"
#include "camera/script/scriptcontroller.h"
#include "camera/camera.h"
#include "scripter/scriptobjcamera.h"
#include "scripter/ssxscriptengine.h"
#include "main/gameviewman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "inseq/scriptplayerentity.h"
#include "units.h"
#include "bx/cubicspline.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "scripter/scriptdbobject.h"

#ifdef SKIP_ASM
extern "C" cScriptAlgorithm* cScriptManualAlgorithm_cScriptManualAlgorithm(cScriptManualAlgorithm* self);
extern "C" cScriptAlgorithm* cScriptPointAlgorithm_cScriptPointAlgorithm(cScriptPointAlgorithm* self);
extern "C" cScriptAlgorithm* cScriptTargetAlgorithm_cScriptTargetAlgorithm(cScriptTargetAlgorithm* self);
extern "C" cScriptAlgorithm* cScriptRelativeAlgorithm_cScriptRelativeAlgorithm(cScriptRelativeAlgorithm* self);
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptAlgorithm_cScriptAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs the generic script camera algorithm base: default view, script controller of the first view.
 *
 * The cCameraAlgorithm part takes the default view (cCameraAlgorithm_getDefaultView), near 10 and far 30000; then the
 * type (+0xC) CAMERA_ALGORITHM_SCRIPT_GENERIC (0x55), no script object (+0x14), the controller (+0x18) from the first
 * view camera's script controller (+0xAC) and the target (+0x20) t4vect_Origin.
 */
cScriptAlgorithm::cScriptAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_SCRIPT_GENERIC;
    ScriptObj = 0;
    cGame* game = SSXApp->Game;
    cGameViewMan* viewMan = game->ViewMan;
    cCamera* camera = viewMan->PlayerCamera[0];
    Controller = camera->ScriptController;
    Target = t4vect_Origin;
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptAlgorithm_setScriptObj__FPvi);
#ifdef SKIP_ASM
/**
 * Sets the script camera object an algorithm follows.
 *
 * Stores @p val at +0x14 (On Tour cScriptAlgorithm::ScriptObj).
 *
 * @param val  the script camera object (On Tour cScriptObjCamera*)
 */
void cScriptAlgorithm::setScriptObj(cScriptObjCamera* val)
{
    ScriptObj = val;
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptAlgorithm_getScriptObj__FPv);
#ifdef SKIP_ASM
/**
 * Returns a script camera algorithm's script object (+0x14, set by cScriptAlgorithm_setScriptObj__FPvi).
 *
 * @return the script object (On Tour's cScriptObjCamera*); cScriptCameraController_update reads its time at +0x18
 */
cScriptObjCamera* cScriptAlgorithm::getScriptObj()
{
    return ScriptObj;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptManualAlgorithm_cScriptManualAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs a manual script camera algorithm (camera at a scripted position and orientation): on top of the
 * cScriptAlgorithm part and the jitterer, the position (+0x30) t4vect_Origin, the type (+0xC)
 * CAMERA_ALGORITHM_SCRIPT_MANUAL (0x56) and zero roll, heading and pitch.
 */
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
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptManualAlgorithm_snap);
#ifdef SKIP_ASM
/**
 * Snaps the camera into place by running a full update at once.
 *
 * Calls the object's virtual update() (vtable slot 5, cScriptManualAlgorithm_update).
 */
void cScriptManualAlgorithm::snap(int)
{
    update();
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptManualAlgorithm_snapCurrent);
#ifdef SKIP_ASM
/**
 * Snaps the camera onto its current subject: calls the virtual snap() with subject 0.
 *
 * Calls vtable slot 3 (cScriptManualAlgorithm_snap) with 0 as the subject id (cCameraAlgorithm::snap's argument in On
 * Tour), which the script algorithm's snap ignores.
 */
void cScriptManualAlgorithm::snapCurrent()
{
    snap(0);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptManualAlgorithm_update);
#ifdef SKIP_ASM

static inline float Length_169570(const t2Vector& v)
{
    return SqrtF(v.x * v.x + v.y * v.y);
}



/**
 * Updates the manual script camera: position and look-at point straight from the script, transformed to the world.
 *
 * The playing camera entity is ScriptObj (+0x14) -> mpCameraEntity (+0x14) -> mpEntity (+0x8); its header
 * (GetSSXCameraManualHeader, the entity's +0x20) gives Near (+0x4) and Far (+0x8), and GetSSXCameraManualFrame reads this frame's channel
 * values into FrameInfo (+0x4C, On Tour tSSXFrameCameraManual). FrameInfo angles are in degrees (converted with *
 * 0.0174533).
 *
 * View (+0x0) becomes fov (+0x68); Position (+0x30) is mBaseTransform (ScriptObj +0x30) times (posX, posY, posZ, 1)
 * (+0x4C); Roll (+0x40) is roll (+0x64) plus mBaseRotX (ScriptObj +0x70); Target (+0x20) is mBaseTransform times
 * (targetX, targetY, targetZ, 1) (+0x58). Heading (+0x44) and Pitch (+0x48) are the yaw and elevation of Target -
 * Position. Finally the jitterer (+0x74) is updated with jitterFocus (+0x6C) and jitterRoll (+0x70).
 *
 */
void cScriptManualAlgorithm::update()
{
    cScriptManualAlgorithm* self = this;
    char* cam = (char*)ScriptObj->mpCameraEntity->mpEntity;
    float* header = (float*)GetSSXCameraManualHeader(cam);
    char* baseTransform = (char*)&ScriptObj->mBaseTransform;
    self->Near = header[0];
    self->Far = header[1];
    GetSSXCameraManualFrame(cam, (float*)(&self->FrameInfo));
    self->View = deg2rad(self->FrameInfo.fov);
    self->Position = t4Vector(self->FrameInfo.posX, self->FrameInfo.posY, self->FrameInfo.posZ, 1.0f);
    self->Position = *(const t4Matrix*)baseTransform * self->Position;
    self->Roll = deg2rad(self->FrameInfo.roll) + ScriptObj->mBaseRotX;
    self->Target = *(const t4Matrix*)baseTransform * t4Vector(self->FrameInfo.targetX, self->FrameInfo.targetY,
            self->FrameInfo.targetZ, 1.0f);
    t4Vector delta = self->Target - self->Position;
    self->Heading = ATan2F(delta.y, delta.x);
    float horizontalLen = Length_169570(t2Vector(delta.x, delta.y));
    self->Pitch = ATan2F(delta.z, horizontalLen);
    Jitterer.updatePositionalJitter(self->FrameInfo.jitterFocus);
    Jitterer.updateRollJitter(self->FrameInfo.jitterRoll);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptManualAlgorithm_getPose);
#ifdef SKIP_ASM
extern "C" tPose tPose_tPose_9828(t4Matrix* m) __asm__("tPose_tPose");

static inline void RotAxis_9828(t4Matrix* m, const t4Vector& axis, float angle)
{
    t4Matrix r;
    float s;
    float c;
    float one = 1.0f;
    SinCos(angle, s, c);
    float t = one - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    ((float (*)[4])&r.row[0])[0][0] = tx * x + c;
    ((float (*)[4])&r.row[0])[1][0] = tx * y + sz;
    ((float (*)[4])&r.row[0])[2][0] = tx * z - sy;
    ((float (*)[4])&r.row[0])[0][1] = ty * x - sz;
    ((float (*)[4])&r.row[0])[1][1] = ty * y + c;
    ((float (*)[4])&r.row[0])[2][1] = ty * z + sx;
    ((float (*)[4])&r.row[0])[0][2] = tz * x + sy;
    ((float (*)[4])&r.row[0])[1][2] = tz * y - sx;
    ((float (*)[4])&r.row[0])[2][2] = tz * z + c;
    ((float (*)[4])&r.row[0])[3][0] = 0.0f;
    ((float (*)[4])&r.row[0])[3][1] = 0.0f;
    ((float (*)[4])&r.row[0])[3][2] = 0.0f;
    ((float (*)[4])&r.row[0])[0][3] = 0.0f;
    ((float (*)[4])&r.row[0])[1][3] = 0.0f;
    ((float (*)[4])&r.row[0])[2][3] = 0.0f;
    ((float (*)[4])&r.row[0])[3][3] = one;
    *m *= r;
}

/**
 * Returns the camera pose: Position plus jitter, turned by Roll, Pitch and Heading.
 *
 * Starts from t4mat_Identity translated to Position (+0x30) plus the jitterer's (+0x74) positional jitter for Heading
 * (+0x44) and Pitch (+0x48) (cCameraJitterer_getPositionalJitter, On Tour cCameraJitterer::getPositionalJitter), then rotates it about
 * t4vect_XAxis by Roll (+0x40) plus cCameraJitterer_getRollJitter, about t4vect_YAxis by -Pitch and about t4vect_ZAxis
 * by Heading, and splits the matrix into a position and a rotation quaternion with tPose_tPose. The four script
 * algorithms share this body; only the jitterer offset differs.
 *
 * @return the pose: position and rotation quaternion (On Tour tPose), returned by value
 */
tPose cScriptManualAlgorithm::getPose()
{
    t4Matrix mat;
    Mat4CopySetReorderVolatile(&mat, &t4mat_Identity);
    mat.translate(Position + Jitterer.getPositionalJitter(Heading, Pitch));
    RotAxis_9828(&mat, t4vect_XAxis, Roll + Jitterer.getRollJitter());
    RotAxis_9828(&mat, t4vect_YAxis, -Pitch);
    RotAxis_9828(&mat, t4vect_ZAxis, Heading);
    return tPose_tPose_9828(&mat);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptPointAlgorithm_cScriptPointAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs a point script camera algorithm (camera at a scripted point): on top of the cScriptAlgorithm part and the
 * jitterer, the position (+0x30) t4vect_Origin, the type (+0xC) CAMERA_ALGORITHM_SCRIPT_POINT (0x57) and zero roll,
 * heading and pitch.
 */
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
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptPointAlgorithm_snap);
#ifdef SKIP_ASM
/**
 * Snaps the camera into place by running a full update at once.
 *
 * Calls the object's virtual update() (vtable slot 5, cScriptPointAlgorithm_update).
 */
void cScriptPointAlgorithm::snap(int)
{
    update();
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptPointAlgorithm_snapCurrent);
#ifdef SKIP_ASM
/**
 * Snaps the camera onto its current subject: calls the virtual snap() with subject 0.
 *
 * Calls vtable slot 3 (cScriptPointAlgorithm_snap) with 0 as the subject id (cCameraAlgorithm::snap's argument in On
 * Tour), which the script algorithm's snap ignores.
 */
void cScriptPointAlgorithm::snapCurrent()
{
    snap(0);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptPointAlgorithm_update);
#ifdef SKIP_ASM

/**
 * Updates the point script camera: orbits a scripted point at a distance, heading and pitch.
 *
 * The playing camera entity is ScriptObj (+0x14) -> mpCameraEntity (+0x14) -> mpEntity (+0x8); its header
 * (GetSSXCameraTargetHeader, the entity's +0x20) gives Near (+0x4) and Far (+0x8), and GetSSXCameraTargetFrame reads this frame's channel
 * values into FrameInfo (+0x4C, On Tour tSSXFrameCameraTarget). FrameInfo angles are in degrees (converted with *
 * 0.0174533).
 *
 * Near and Far are stored a second time after the fill. View (+0x0) becomes fov (+0x68); Heading (+0x44) is heading
 * (+0x60) plus mBaseRotZ (ScriptObj +0x78), Pitch (+0x48) is pitch (+0x5C) plus mBaseRotY (+0x74) and Roll (+0x40) is
 * roll (+0x64) plus mBaseRotX (+0x70). Target (+0x20) is mBaseTransform (ScriptObj +0x30) times (targetX, targetY,
 * targetZ, 1) (+0x4C), and Position (+0x30) is Target minus the direction (cos Pitch cos Heading, cos Pitch sin
 * Heading, sin Pitch) times targetDistance (+0x58). Finally the jitterer (+0x74) is updated with jitterFocus (+0x6C)
 * and jitterRoll (+0x70).
 *
 */
void cScriptPointAlgorithm::update()
{
    cScriptPointAlgorithm* self = this;
    char* cam = (char*)ScriptObj->mpCameraEntity->mpEntity;
    float* header = (float*)GetSSXCameraTargetHeader(cam);
    char* baseTransform = (char*)&ScriptObj->mBaseTransform;
    self->Near = header[0];
    self->Far = header[1];
    GetSSXCameraTargetFrame(cam, (float*)(&self->FrameInfo));
    self->Near = header[0];
    self->Far = header[1];
    self->View = deg2rad(self->FrameInfo.fov);
    cScriptObjCamera* scriptObj = ScriptObj;
    self->Heading = deg2rad(self->FrameInfo.heading) + scriptObj->mBaseRotZ;
    self->Pitch = deg2rad(self->FrameInfo.pitch) + scriptObj->mBaseRotY;
    self->Roll = deg2rad(self->FrameInfo.roll) + scriptObj->mBaseRotX;
    self->Target = *(const t4Matrix*)baseTransform * t4Vector(self->FrameInfo.targetX, self->FrameInfo.targetY,
            self->FrameInfo.targetZ, 1.0f);
    float sinHead, cosHead, sinPitch, cosPitch;
    fSinCos(self->Heading, sinHead, cosHead);
    fSinCos(self->Pitch, sinPitch, cosPitch);
    t4Vector look(cosPitch * cosHead, cosPitch * sinHead, sinPitch, 0.0f);
    self->Position = self->Target - look * self->FrameInfo.targetDistance;
    Jitterer.updatePositionalJitter(self->FrameInfo.jitterFocus);
    Jitterer.updateRollJitter(self->FrameInfo.jitterRoll);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptPointAlgorithm_getPose);
#ifdef SKIP_ASM
extern "C" tPose tPose_tPose_9F88(t4Matrix* m) __asm__("tPose_tPose");

static inline void RotAxis_9F88(t4Matrix* m, const t4Vector& axis, float angle)
{
    t4Matrix r;
    float s;
    float c;
    float one = 1.0f;
    SinCos(angle, s, c);
    float t = one - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    ((float (*)[4])&r.row[0])[0][0] = tx * x + c;
    ((float (*)[4])&r.row[0])[1][0] = tx * y + sz;
    ((float (*)[4])&r.row[0])[2][0] = tx * z - sy;
    ((float (*)[4])&r.row[0])[0][1] = ty * x - sz;
    ((float (*)[4])&r.row[0])[1][1] = ty * y + c;
    ((float (*)[4])&r.row[0])[2][1] = ty * z + sx;
    ((float (*)[4])&r.row[0])[0][2] = tz * x + sy;
    ((float (*)[4])&r.row[0])[1][2] = tz * y - sx;
    ((float (*)[4])&r.row[0])[2][2] = tz * z + c;
    ((float (*)[4])&r.row[0])[3][0] = 0.0f;
    ((float (*)[4])&r.row[0])[3][1] = 0.0f;
    ((float (*)[4])&r.row[0])[3][2] = 0.0f;
    ((float (*)[4])&r.row[0])[0][3] = 0.0f;
    ((float (*)[4])&r.row[0])[1][3] = 0.0f;
    ((float (*)[4])&r.row[0])[2][3] = 0.0f;
    ((float (*)[4])&r.row[0])[3][3] = one;
    *m *= r;
}

/**
 * Returns the camera pose: Position plus jitter, turned by Roll, Pitch and Heading.
 *
 * Starts from t4mat_Identity translated to Position (+0x30) plus the jitterer's (+0x74) positional jitter for Heading
 * (+0x44) and Pitch (+0x48) (cCameraJitterer_getPositionalJitter, On Tour cCameraJitterer::getPositionalJitter), then rotates it about
 * t4vect_XAxis by Roll (+0x40) plus cCameraJitterer_getRollJitter, about t4vect_YAxis by -Pitch and about t4vect_ZAxis
 * by Heading, and splits the matrix into a position and a rotation quaternion with tPose_tPose. The four script
 * algorithms share this body; only the jitterer offset differs.
 *
 * @return the pose: position and rotation quaternion (On Tour tPose), returned by value
 */
tPose cScriptPointAlgorithm::getPose()
{
    t4Matrix mat;
    Mat4CopySetReorderVolatile(&mat, &t4mat_Identity);
    mat.translate(Position + Jitterer.getPositionalJitter(Heading, Pitch));
    RotAxis_9F88(&mat, t4vect_XAxis, Roll + Jitterer.getRollJitter());
    RotAxis_9F88(&mat, t4vect_YAxis, -Pitch);
    RotAxis_9F88(&mat, t4vect_ZAxis, Heading);
    return tPose_tPose_9F88(&mat);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptTargetAlgorithm_cScriptTargetAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs a target script camera algorithm (camera looking at a scripted subject): on top of the cScriptAlgorithm
 * part and the jitterer, the position (+0x30) t4vect_Origin, the type (+0xC) CAMERA_ALGORITHM_SCRIPT_TARGET (0x58) and
 * zero roll, heading and pitch.
 */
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
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptTargetAlgorithm_snap);
#ifdef SKIP_ASM
/**
 * Snaps the camera into place by running a full update at once.
 *
 * Calls the object's virtual update() (vtable slot 5, cScriptTargetAlgorithm_update).
 */
void cScriptTargetAlgorithm::snap(int)
{
    update();
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptTargetAlgorithm_snapCurrent);
#ifdef SKIP_ASM
/**
 * Snaps the camera onto its current subject: calls the virtual snap() with subject 0.
 *
 * Calls vtable slot 3 (cScriptTargetAlgorithm_snap) with 0 as the subject id (cCameraAlgorithm::snap's argument in On
 * Tour), which the script algorithm's snap ignores.
 */
void cScriptTargetAlgorithm::snapCurrent()
{
    snap(0);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptTargetAlgorithm_update);
#ifdef SKIP_ASM

static inline t4Vector vec_16A510(char* p)
{
    return *(t4Vector*)p;
}

/**
 * A t4Vector member (a row of a rider's mMatrix, its model's ScaleVect) as this unit's vector type.
 *
 * @param v  the vector
 * @return a copy of v
 */
static inline t4Vector vec_16A510(const t4vect& v)
{
    return v;
}

struct sVec2_16A510 {
    float x, y;
    sVec2_16A510(float ax, float ay) : x(ax), y(ay) {}
};

static inline float Length_16A510(const sVec2_16A510& v)
{
    return SqrtF(v.x * v.x + v.y * v.y);
}




/**
 * Updates the target script camera: a scripted position that looks at the subject rider.
 *
 * The playing camera entity is ScriptObj (+0x14) -> mpCameraEntity (+0x14) -> mpEntity (+0x8); its header
 * (GetSSXCameraSubjectHeader, the entity's +0x20) gives Near (+0x4) and Far (+0x8), and GetSSXCameraSubjectFrame reads
 * this frame's channel values into FrameInfo (+0x4C, On Tour tSSXFrameCameraSubject). The subject rider is
 * cSSXScriptEngine_GetSubjectRider(ScriptEngine, the header's subject byte (+0x22, byte 34), the entity's script player
 * at +0x8), or the first rider (SSXApp->Game->AI->Riders[0]) when there is none. FrameInfo angles are in degrees
 * (converted with * 0.0174533).
 *
 * View (+0x0) becomes fov (+0x64) and Roll (+0x40) roll (+0x60) plus mBaseRotX (ScriptObj +0x70). Position (+0x30) is
 * mBaseTransform (ScriptObj +0x30) times (posX, posY, posZ) (+0x4C) with Position's previous w. Target (+0x20) is the
 * rider's position (virtual getPosition) plus its front row (mMatrix.row[1], retail +0x1B0) times targetLeadDistance
 * (+0x58) and its up row (mMatrix.getZAxis()) times targetLeadHeight (+0x5C), the two scaled by the rider model's
 * ScaleVect (.y for the distance, .x for the height). Heading (+0x44) and Pitch (+0x48) are the yaw and elevation of
 * Target - Position. Finally the jitterer (+0x70) is updated with jitterFocus (+0x68) and jitterRoll (+0x6C).
 *
 */
void cScriptTargetAlgorithm::update()
{
    cScriptTargetAlgorithm* self = this;
    char* cam = (char*)ScriptObj->mpCameraEntity->mpEntity;
    float* header = (float*)GetSSXCameraSubjectHeader(cam);
    char* baseTransform = (char*)&ScriptObj->mBaseTransform;
    cRider* rider = (cRider*)ScriptEngine->GetSubjectRider(((signed char*)header)[34], *(cScriptPlayerMain**)(cam + 8));
    if (rider == 0) {
        rider = SSXApp->Game->AI->Riders[0];
    }
    self->Near = header[0];
    self->Far = header[1];
    GetSSXCameraSubjectFrame(cam, (float*)(&self->FrameInfo));
    cBeing& being = *rider;
    t4Vector rot = vec_16A510(rider->mAnimModel->ScaleVect);
    self->View = deg2rad(self->FrameInfo.fov);
    self->Roll = deg2rad(self->FrameInfo.roll) + ScriptObj->mBaseRotX;
    self->Position = t4Vector(self->FrameInfo.posX, self->FrameInfo.posY, self->FrameInfo.posZ,
                                                     self->Position.w);
    self->Position = *(const t4Matrix*)baseTransform * self->Position;
    t4Vector* rp = (t4Vector*)being.getPosition();
    cRider* subject = rider;
    self->Target = *rp + vec_16A510(subject->mMatrix.getYAxis()) * (self->FrameInfo.targetLeadDistance * rot.y)
            + vec_16A510(subject->mMatrix.getZAxis()) * (self->FrameInfo.targetLeadHeight * rot.x);
    t4Vector look = self->Target - self->Position;
    self->Heading = ATan2F(look.y, look.x);
    float horizontalLen = Length_16A510(sVec2_16A510(look.x, look.y));
    self->Pitch = ATan2F(look.z, horizontalLen);
    Jitterer.updatePositionalJitter(self->FrameInfo.jitterFocus);
    Jitterer.updateRollJitter(self->FrameInfo.jitterRoll);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptTargetAlgorithm_getPose);
#ifdef SKIP_ASM
extern "C" tPose tPose_tPose_A868(t4Matrix* m) __asm__("tPose_tPose");

static inline void RotAxis_A868(t4Matrix* m, const t4Vector& axis, float angle)
{
    t4Matrix r;
    float s;
    float c;
    float one = 1.0f;
    SinCos(angle, s, c);
    float t = one - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    ((float (*)[4])&r.row[0])[0][0] = tx * x + c;
    ((float (*)[4])&r.row[0])[1][0] = tx * y + sz;
    ((float (*)[4])&r.row[0])[2][0] = tx * z - sy;
    ((float (*)[4])&r.row[0])[0][1] = ty * x - sz;
    ((float (*)[4])&r.row[0])[1][1] = ty * y + c;
    ((float (*)[4])&r.row[0])[2][1] = ty * z + sx;
    ((float (*)[4])&r.row[0])[0][2] = tz * x + sy;
    ((float (*)[4])&r.row[0])[1][2] = tz * y - sx;
    ((float (*)[4])&r.row[0])[2][2] = tz * z + c;
    ((float (*)[4])&r.row[0])[3][0] = 0.0f;
    ((float (*)[4])&r.row[0])[3][1] = 0.0f;
    ((float (*)[4])&r.row[0])[3][2] = 0.0f;
    ((float (*)[4])&r.row[0])[0][3] = 0.0f;
    ((float (*)[4])&r.row[0])[1][3] = 0.0f;
    ((float (*)[4])&r.row[0])[2][3] = 0.0f;
    ((float (*)[4])&r.row[0])[3][3] = one;
    *m *= r;
}

/**
 * Returns the camera pose: Position plus jitter, turned by Roll, Pitch and Heading.
 *
 * Starts from t4mat_Identity translated to Position (+0x30) plus the jitterer's (+0x70) positional jitter for Heading
 * (+0x44) and Pitch (+0x48) (cCameraJitterer_getPositionalJitter, On Tour cCameraJitterer::getPositionalJitter), then rotates it about
 * t4vect_XAxis by Roll (+0x40) plus cCameraJitterer_getRollJitter, about t4vect_YAxis by -Pitch and about t4vect_ZAxis
 * by Heading, and splits the matrix into a position and a rotation quaternion with tPose_tPose. The four script
 * algorithms share this body; only the jitterer offset differs.
 *
 * @return the pose: position and rotation quaternion (On Tour tPose), returned by value
 */
tPose cScriptTargetAlgorithm::getPose()
{
    t4Matrix mat;
    Mat4CopySetReorderVolatile(&mat, &t4mat_Identity);
    mat.translate(Position + Jitterer.getPositionalJitter(Heading, Pitch));
    RotAxis_A868(&mat, t4vect_XAxis, Roll + Jitterer.getRollJitter());
    RotAxis_A868(&mat, t4vect_YAxis, -Pitch);
    RotAxis_A868(&mat, t4vect_ZAxis, Heading);
    return tPose_tPose_A868(&mat);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptRelativeAlgorithm_cScriptRelativeAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs a relative script camera algorithm (camera placed relative to an algorithmic subject): on top of the
 * cScriptAlgorithm part and the jitterer, the position (+0x30) t4vect_Origin, the type (+0xC)
 * CAMERA_ALGORITHM_SCRIPT_RELATIVE (0x59) and zero roll, heading and pitch.
 */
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
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptRelativeAlgorithm_snap);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 inline asm; needs a C fallback off-PS2.
extern "C" void GetSSXCameraAlgorithmicFrame(void* cam, void* out);

static inline t4Vector vec_16AD98(const t4Vector& p)
{
    return p;
}

static inline float Length_16AD98(const t2Vector& v)
{
    return SqrtF(v.x * v.x + v.y * v.y);
}



/**
 * Snaps the relative script camera straight to its ideal place behind (or around) the subject rider.
 *
 * The playing camera entity is ScriptObj (+0x14) -> mpCameraEntity (+0x14) -> mpEntity (+0x8); its header
 * (GetSSXCameraAlgorithmicHeader, the entity's +0x20) gives Near (+0x4) and Far (+0x8), and GetSSXCameraAlgorithmicFrame reads this frame's channel
 * values into FrameInfo (+0x4C, On Tour tSSXFrameCameraAlgorithmic). The subject rider is
 * cSSXScriptEngine_GetSubjectRider(ScriptEngine, the header's subject byte (+0x1D), the entity's script player at
 * +0x8), or the first rider (SSXApp->Game->AI->Riders[0]) when there is none. FrameInfo angles are in degrees
 * (converted with * 0.0174533).
 *
 * View (+0x0) becomes fov (+0x64) and Roll (+0x40) roll (+0x60) plus mBaseRotX (ScriptObj +0x70). Target (+0x20) is the
 * rider's position (virtual getPosition) plus its front row (mMatrix +0x1B0) times targetLeadDistance (+0x4C) and its
 * up row (+0x1C0) times targetLeadHeight (+0x50), the two scaled by the rider model's scale vector (mAnimModel +0x140:
 * .y for the distance, .x for the height). When the header's areAnglesWorldRelative byte (+0x1E) is 0 the angles follow
 * the rider's front row: heading = optimalHeading (+0x5C) + its yaw, pitch = its elevation - optimalPitch (+0x58);
 * otherwise they are the two values as they are. mBaseRotZ (ScriptObj +0x78) is added to the heading and mBaseRotY
 * (+0x74) to the pitch. Position (+0x30) is Target minus the direction (cos pitch cos heading, cos pitch sin heading,
 * -sin pitch) times optimalTargetDistance (+0x54). Finally the jitterer (+0x70) is updated with jitterFocus (+0x68) and
 * jitterRoll (+0x6C).
 *
 * Unlike cScriptRelativeAlgorithm_update it does not recompute Heading (+0x44) and Pitch (+0x48), so a getPose straight
 * after a snap still uses the old angles.
 *
 */
void cScriptRelativeAlgorithm::snap(int)
{
    cScriptRelativeAlgorithm* self = this;
    cScriptPlayerEntity* cam = ScriptObj->mpCameraEntity->mpEntity;
    tSSXHeaderCameraAlgorithmic* header = GetSSXCameraAlgorithmicHeader(cam);
    GetSSXCameraAlgorithmicFrame(cam, &self->FrameInfo);
    self->Near = header->nearPlane;
    self->Far = header->farPlane;
    self->View = deg2rad(self->FrameInfo.fov);
    self->Roll = deg2rad(self->FrameInfo.roll) + ScriptObj->mBaseRotX;
    cRider* rider = (cRider*)ScriptEngine->GetSubjectRider(header->subject, cam->mpOwner);
    if (rider == 0) {
        rider = SSXApp->Game->AI->Riders[0];
    }
    cBeing& being = *rider;
    t4Vector rot = rider->mAnimModel->ScaleVect;
    t4Vector* rp = being.getPosition();
    self->Target = *rp + vec_16AD98(rider->mMatrix.getYAxis()) * (self->FrameInfo.targetLeadDistance * rot.y)
            + vec_16AD98(rider->mMatrix.getZAxis()) * (self->FrameInfo.targetLeadHeight * rot.x);
    float pitchAngle;
    float headingAngle;
    float k;
    if (header->areAnglesWorldRelative == 0) {
        t4Vector front = vec_16AD98(rider->mMatrix.getYAxis());
        t4Vector* pv = &front;
        float optPitch = deg2rad(self->FrameInfo.optimalPitch);
        pitchAngle = ATan2F(front.z, Length_16AD98(t2Vector(front.x, front.y))) - optPitch;
        float optHead = deg2rad(self->FrameInfo.optimalHeading);
        headingAngle = optHead + ATan2F(pv->y, pv->x);
        k = self->FrameInfo.optimalTargetDistance;
    } else {
        pitchAngle = deg2rad(self->FrameInfo.optimalPitch);
        headingAngle = deg2rad(self->FrameInfo.optimalHeading);
        k = self->FrameInfo.optimalTargetDistance;
    }
    float sinHead, cosHead, sinPitch, cosPitch;
    cScriptObjCamera* scriptObj = ScriptObj;
    headingAngle += scriptObj->mBaseRotZ;
    pitchAngle += scriptObj->mBaseRotY;
    fSinCos(headingAngle, sinHead, cosHead);
    fSinCos(pitchAngle, sinPitch, cosPitch);
    t4Vector look(cosPitch * cosHead, cosPitch * sinHead, -sinPitch, 0.0f);
    self->Position = self->Target - look * k;
    Jitterer.updatePositionalJitter(self->FrameInfo.jitterFocus);
    Jitterer.updateRollJitter(self->FrameInfo.jitterRoll);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptRelativeAlgorithm_snapCurrent);
#ifdef SKIP_ASM
/**
 * Snaps the camera onto its current subject: calls the virtual snap() with subject 0.
 *
 * Calls vtable slot 3 (cScriptRelativeAlgorithm_snap) with 0 as the subject id (cCameraAlgorithm::snap's argument in On
 * Tour), which the script algorithm's snap ignores.
 */
void cScriptRelativeAlgorithm::snapCurrent()
{
    snap(0);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptRelativeAlgorithm_update);
#ifdef SKIP_ASM
static inline t4Vector vec_B180(const t4Vector& p)
{
    return p;
}

static inline float Length_B180(const t2Vector& v)
{
    return SqrtF(v.x * v.x + v.y * v.y);
}



/**
 * Updates the relative script camera: follows the subject rider, easing towards its ideal place at a capped speed.
 *
 * The playing camera entity is ScriptObj (+0x14) -> mpCameraEntity (+0x14) -> mpEntity (+0x8); its header
 * (GetSSXCameraAlgorithmicHeader, the entity's +0x20) gives Near (+0x4) and Far (+0x8), and GetSSXCameraAlgorithmicFrame reads this frame's channel
 * values into FrameInfo (+0x4C, On Tour tSSXFrameCameraAlgorithmic). The subject rider is
 * cSSXScriptEngine_GetSubjectRider(ScriptEngine, the header's subject byte (+0x1D), the entity's script player at
 * +0x8), or the first rider (SSXApp->Game->AI->Riders[0]) when there is none. FrameInfo angles are in degrees
 * (converted with * 0.0174533).
 *
 * View (+0x0) becomes fov (+0x64) and Roll (+0x40) roll (+0x60) plus mBaseRotX (ScriptObj +0x70). Target (+0x20) is the
 * rider's position (virtual getPosition) plus its front row (mMatrix +0x1B0) times targetLeadDistance (+0x4C) and its
 * up row (+0x1C0) times targetLeadHeight (+0x50), the two scaled by the rider model's scale vector (mAnimModel +0x140:
 * .y for the distance, .x for the height). When the header's areAnglesWorldRelative byte (+0x1E) is 0 the angles follow
 * the rider's front row: heading = optimalHeading (+0x5C) + its yaw, pitch = its elevation - optimalPitch (+0x58);
 * otherwise they are the two values as they are. mBaseRotZ (ScriptObj +0x78) is added to the heading and mBaseRotY
 * (+0x74) to the pitch. The ideal position is Target minus the direction (cos pitch cos heading, cos pitch sin heading,
 * -sin pitch) times optimalTargetDistance (+0x54).
 *
 * Position (+0x30) moves to ideal * stickiness + Position * (1 - stickiness) (header +0x14), with w 1, but by at most
 * maxSpeed / 60 per call (header +0x18; the step is compared at 60 per second). Heading (+0x44) and Pitch (+0x48) are
 * then the yaw and elevation of Target - Position, and the jitterer (+0x70) is updated with jitterFocus (+0x68) and
 * jitterRoll (+0x6C).
 *
 */
void cScriptRelativeAlgorithm::update()
{
    cScriptRelativeAlgorithm* self = this;
    cScriptPlayerEntity* cam = ScriptObj->mpCameraEntity->mpEntity;
    tSSXHeaderCameraAlgorithmic* header = GetSSXCameraAlgorithmicHeader(cam);
    cRider* rider = (cRider*)ScriptEngine->GetSubjectRider(header->subject, cam->mpOwner);
    if (rider == 0) {
        rider = SSXApp->Game->AI->Riders[0];
    }
    self->Near = header->nearPlane;
    self->Far = header->farPlane;
    GetSSXCameraAlgorithmicFrame(cam, &self->FrameInfo);
    self->View = deg2rad(self->FrameInfo.fov);
    self->Roll = deg2rad(self->FrameInfo.roll) + ScriptObj->mBaseRotX;
    float pitchAngle;
    float headingAngle;
    float k;
    if (header->areAnglesWorldRelative == 0) {
        t4Vector front = vec_B180(rider->mMatrix.getYAxis());
        t4Vector* pv = &front;
        float optPitch = deg2rad(self->FrameInfo.optimalPitch);
        pitchAngle = ATan2F(front.z, Length_B180(t2Vector(front.x, front.y))) - optPitch;
        float optHead = deg2rad(self->FrameInfo.optimalHeading);
        headingAngle = optHead + ATan2F(pv->y, pv->x);
        k = self->FrameInfo.optimalTargetDistance;
    } else {
        pitchAngle = deg2rad(self->FrameInfo.optimalPitch);
        headingAngle = deg2rad(self->FrameInfo.optimalHeading);
        k = self->FrameInfo.optimalTargetDistance;
    }
    cBeing& being = *rider;
    cScriptObjCamera* scriptObj = ScriptObj;
    pitchAngle += scriptObj->mBaseRotY;
    headingAngle += scriptObj->mBaseRotZ;
    t4Vector rot = rider->mAnimModel->ScaleVect;
    t4Vector* rp = being.getPosition();
    self->Target = *rp + vec_B180(rider->mMatrix.getYAxis()) * (self->FrameInfo.targetLeadDistance * rot.y)
            + vec_B180(rider->mMatrix.getZAxis()) * (self->FrameInfo.targetLeadHeight * rot.x);
    float sinHead, cosHead, sinPitch, cosPitch;
    fSinCos(headingAngle, sinHead, cosHead);
    fSinCos(pitchAngle, sinPitch, cosPitch);
    t4Vector look(cosPitch * cosHead, cosPitch * sinHead, -sinPitch, 0.0f);
    t4Vector idealPos = self->Target - look * k;
    t4Vector nt = idealPos * header->stickiness + self->Position * (1.0f - header->stickiness);
    nt.w = 1.0f;
    t4Vector dv = nt - self->Position;
    float maxd = header->maxSpeed;
    if (maxd < Vec4Length(dv) * 59.999996f) {
        self->Position = self->Position + Vec4Normalize(dv) * (maxd * (1.0f / 60.0f));
        self->Position.w = 1.0f;
    } else {
        self->Position = nt;
    }
    t4Vector toTarget = self->Target - self->Position;
    self->Heading = ATan2F(toTarget.y, toTarget.x);
    float horizontalLen = Length_B180(t2Vector(toTarget.x, toTarget.y));
    self->Pitch = ATan2F(toTarget.z, horizontalLen);
    Jitterer.updatePositionalJitter(self->FrameInfo.jitterFocus);
    Jitterer.updateRollJitter(self->FrameInfo.jitterRoll);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptalgorithms", cScriptRelativeAlgorithm_getPose);
#ifdef SKIP_ASM
struct sM_B7B8 {
    float m[4][4];
} __attribute__((aligned(16)));

extern sM_B7B8 t4mat_Identity_B7B8 __asm__("t4mat_Identity");
extern "C" tPose tPose_tPose_B7B8(sM_B7B8* m) __asm__("tPose_tPose");

// PORT: PS2-only VU0 inline asm (64-byte matrix copy).
static inline void vu0CopyMtx_B7B8(sM_B7B8* dst, const sM_B7B8* src)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf1, 0x0(%1)\n"
        "lqc2      $vf2, 0x10(%1)\n"
        "lqc2      $vf3, 0x20(%1)\n"
        "lqc2      $vf4, 0x30(%1)\n"
        "sqc2      $vf1, 0x0(%0)\n"
        "sqc2      $vf2, 0x10(%0)\n"
        "sqc2      $vf3, 0x20(%0)\n"
        "sqc2      $vf4, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(src)
        : "memory");
#else
    *dst = *src;
#endif /* EE_INLINE_ASM */
}

static inline void RotAxis_B7B8(sM_B7B8* m, const t4Vector& axis, float angle)
{
    sM_B7B8 r;
    float s;
    float c;
    float one = 1.0f;
    SinCos(angle, s, c);
    float t = one - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    r.m[0][0] = tx * x + c;
    r.m[1][0] = tx * y + sz;
    r.m[2][0] = tx * z - sy;
    r.m[0][1] = ty * x - sz;
    r.m[1][1] = ty * y + c;
    r.m[2][1] = ty * z + sx;
    r.m[0][2] = tz * x + sy;
    r.m[1][2] = tz * y - sx;
    r.m[2][2] = tz * z + c;
    r.m[3][0] = 0.0f;
    r.m[3][1] = 0.0f;
    r.m[3][2] = 0.0f;
    r.m[0][3] = 0.0f;
    r.m[1][3] = 0.0f;
    r.m[2][3] = 0.0f;
    r.m[3][3] = one;
    *(t4Matrix*)m *= *(t4Matrix*)&r;
}

/**
 * Returns the camera pose: Position plus jitter, turned by Roll, Pitch and Heading.
 *
 * Starts from t4mat_Identity translated to Position (+0x30) plus the jitterer's (+0x70) positional jitter for Heading
 * (+0x44) and Pitch (+0x48) (cCameraJitterer_getPositionalJitter, On Tour cCameraJitterer::getPositionalJitter), then rotates it about
 * t4vect_XAxis by Roll (+0x40) plus cCameraJitterer_getRollJitter, about t4vect_YAxis by -Pitch and about t4vect_ZAxis
 * by Heading, and splits the matrix into a position and a rotation quaternion with tPose_tPose. The four script
 * algorithms share this body; only the jitterer offset differs.
 *
 * @return the pose: position and rotation quaternion (On Tour tPose), returned by value
 */
tPose cScriptRelativeAlgorithm::getPose()
{
    sM_B7B8 mat;
    vu0CopyMtx_B7B8(&mat, &t4mat_Identity_B7B8);
    ((t4Matrix*)&mat)->translate(Position + Jitterer.getPositionalJitter(Heading, Pitch));
    RotAxis_B7B8(&mat, t4vect_XAxis, Roll + Jitterer.getRollJitter());
    RotAxis_B7B8(&mat, t4vect_YAxis, -Pitch);
    RotAxis_B7B8(&mat, t4vect_ZAxis, Heading);
    return tPose_tPose_B7B8(&mat);
}
#endif
