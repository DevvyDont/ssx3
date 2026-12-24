#include "common.h"
#include "vu0.h"
#include "scripter/scriptentity.h"
#include "scripter/scriptobjtransition.h"
#include "camera/camera.h"
#include "camera/cameracontroller.h"
#include "camera/script/scriptcontroller.h"
#include "ui/uithing.h"
#include "visualfx/transitionobj.h"
#include "sound/ssxaudio.h"
#include "bx/math3d.h"
#include "main/gameviewman.h"
#include "scripter/scriptentitycam.h"
#include "ui/uiengine.h"
#include "scripter/scriptobjrider.h"
#include "scripter/scriptobjcammgr.h"
#include "ai/player.h"
#include "inseq/scriptplayerentity.h"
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
#include "units.h"
#include "be/belibrary.h"
#include "camera/race/racecontroller.h"
#include "wscript/wscriptman.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "scripter/scriptdbobject.h"

#ifdef SKIP_ASM
extern "C" int cScriptObjCamera_IsInUseByPlayer(cScriptObjCamera* self, int val);
tSSXHeaderCameraManual* GetSSXCameraManualHeader(void* pPlayer);
tSSXHeaderCameraTarget* GetSSXCameraTargetHeader(void* pPlayer);
tSSXHeaderCameraSubject* GetSSXCameraSubjectHeader(void* pPlayer);
tSSXHeaderCameraAlgorithmic* GetSSXCameraAlgorithmicHeader(void* pPlayer);
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", cScriptObjCamera_cScriptObjCamera);
#ifdef SKIP_ASM
/**
 * Constructs a script camera object for one view.
 *
 * Builds the cScriptObject base with object type 1 (camera; g++ then installs cScriptObjCamera_vtbl), clears the
 * camera manager, camera entity and weight, sets the player ID to -1, copies t4mat_Identity into the base transform
 * (VU0 quad copy), zeroes the base rotations and stores the view index.
 *
 * @param viewIndex  the view (viewport) index
 */
cScriptObjCamera::cScriptObjCamera(int viewIndex) : cScriptObject(keScriptObjectType_Camera)
{
    mPlayerID = -1;
    mpCameraManager = 0;
    mpCameraEntity = 0;
    mWeight = 0.0f;
    Mat4CopySetReorderVolatile(&mBaseTransform, &t4mat_Identity);
    mViewIndex = viewIndex;
    mBaseRotX = 0.0f;
    mBaseRotY = 0.0f;
    mBaseRotZ = 0.0f;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", cScriptObjCamera_SetCameraManager__FPvi);
#ifdef SKIP_ASM
/**
 * Sets a script camera object's camera manager (+0x10).
 *
 * @param val  the camera manager, or 0
 */
void cScriptObjCamera::SetCameraManager(cScriptObjCameraManager* val)
{
    mpCameraManager = val;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", cScriptObjCamera_SetCameraEntity);
#ifdef SKIP_ASM
/**
 * Binds a script camera object to camera entity @p anim, or unbinds it when @p anim is 0.
 *
 * Binding: the player using the entity (cScriptDatabaseObject_GetPlayerIDByEntity on the database) becomes the object's
 * player (mPlayerID); an entity already bound (mpCameraEntity) first ends its use (virtual OnEndObjectUse) for the old
 * player, and the new use starts with OnStartObjectUse. Unbinding a bound object resets the base transform to
 * t4mat_Identity and the base rotations to 0, ends the use (OnEndObjectUse), and clears the entity and player (-1).
 *
 * @param anim  the camera entity (cScriptEntityCamera), or 0
 */
void cScriptObjCamera::SetCameraEntity(cScriptEntityCamera* anim)
{
    if (anim != 0) {
        int id = cScriptDatabaseObject::GetDatabaseObject()->GetPlayerIDByEntity((cScriptEntity*)anim);
        if (mpCameraEntity != 0) {
            OnEndObjectUse(mPlayerID);
        }
        mpCameraEntity = anim;
        mPlayerID = id;
        OnStartObjectUse(id);
    } else if (mpCameraEntity != 0) {
        Mat4CopySetReorderVolatile(&mBaseTransform, &t4mat_Identity);
        mBaseRotX = 0.0f;
        mBaseRotY = 0.0f;
        mBaseRotZ = 0.0f;
        OnEndObjectUse(mPlayerID);
        mpCameraEntity = 0;
        mPlayerID = -1;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", cScriptObjCamera_SetCameraWeight__FPvf);
#ifdef SKIP_ASM
/**
 * Sets a script camera object's blend weight (float +0x18).
 *
 * @param val  the weight (0-1)
 */
void cScriptObjCamera::SetCameraWeight(float val)
{
    mWeight = val;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/scriptobjcam", cScriptObjCamera_IsInUseByPlayer);
#ifdef SKIP_ASM
/**
 * Returns whether the camera entity bound to this object (+0x14) is in use by player @p val
 * (cScriptDatabaseObject_IsEntityInUseByPlayer on the database with the entity's database ID).
 *
 * @param val  the player ID
 * @return true when it is, false otherwise or when no entity is bound
 */
bool cScriptObjCamera::IsInUseByPlayer(int val)
{
    if (mpCameraEntity == 0) {
        return false;
    }
    return cScriptDatabaseObject::GetDatabaseObject()->IsEntityInUseByPlayer(mpCameraEntity->mDBID, val);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", cScriptObjCamera_PauseObjScript);
#ifdef SKIP_ASM
/**
 * Pauses the camera object's script: calls its camera manager's PauseObjScript (virtual slot 2; retail reads the
 * manager's cScriptObject vptr at +0xC).
 */
void cScriptObjCamera::PauseObjScript()
{
    mpCameraManager->PauseObjScript();
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", cScriptObjCamera_ResumeObjScript);
#ifdef SKIP_ASM
/**
 * Resumes the camera object's script: calls its camera manager's ResumeObjScript (virtual slot 3; retail reads the
 * manager's cScriptObject vptr at +0xC).
 */
void cScriptObjCamera::ResumeObjScript()
{
    mpCameraManager->ResumeObjScript();
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", cScriptObjCamera_OnStartObjectUse);
#ifdef SKIP_ASM
extern "C" void cScriptObjCamera_CalculateBaseTransform(void* self, cScriptEntityCamera* cameraEntity);

/**
 * Starts using a script camera: hands it to the script camera controller of the camera it belongs to.
 *
 * First counts the use with cScriptObject's OnStartObjectUse (use count mInUse). Only while a game
 * exists: sets mWeight to 1.0, builds the camera's matrix and angles from its script record
 * (cScriptObjCamera_CalculateBaseTransform), adds this object to the ScriptController of the view manager's camera
 * mViewIndex, and makes controller 3 current on that camera when the controller is active (IsActive).
 *
 * @param playerID  the player starting to use it (passed on to cScriptObject)
 */
void cScriptObjCamera::OnStartObjectUse(int playerID)
{
    cScriptObject::OnStartObjectUse(playerID);
    if ((void*)SSXApp->Game != 0) {
        mWeight = 1.0f;
        cScriptObjCamera_CalculateBaseTransform(this, mpCameraEntity);
        cCamera* camera = SSXApp->Game->ViewMan->PlayerCamera[mViewIndex];
        camera->ScriptController->addCamera(this);
        if (camera->ScriptController->IsActive != 0) {
            camera->setCurrentController(3);
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", cScriptObjCamera_OnEndObjectUse);
#ifdef SKIP_ASM
/**
 * Releases a script camera when its sequence stops using it, returning the view's camera to the chase camera when
 * no script camera is left.
 *
 * Drops the use count (cScriptObject's OnEndObjectUse). During a game it clears mWeight, takes the camera of view
 * mViewIndex from the game's ViewMan, removes this object from the camera's ScriptController
 * (cScriptCameraController_removeCamera) and, when that controller is no longer active (IsActive 0), switches the
 * camera to controller 2 (chase), restarts the chase camera and calls the current Controller's slot 4 (snapCurrent).
 *
 * @param playerID  the player that stops using it (passed on to cScriptObject)
 */
void cScriptObjCamera::OnEndObjectUse(int playerID)
{
    cScriptObject::OnEndObjectUse(playerID);
    cSSXApp* app = SSXApp;
    if (app->Game != 0) {
        mWeight = 0.0f;
        cCamera* camera = app->Game->ViewMan->PlayerCamera[mViewIndex];
        camera->ScriptController->removeCamera(this);
        if (camera->ScriptController->IsActive == 0) {
            camera->setCurrentController(2);
            camera->ChaseController->switchCamera_Restart();
            camera->Controller->snapCurrent();
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", cScriptObjCamera_CalculateBaseTransform);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Matrix helpers and the camera script object shared by cScriptObjCamera_CalculateBaseTransform and
// cScriptObjRider_OnStartObjectUse.

struct sRotMat_SE {
    float m[4][4];
} __attribute__((aligned(16)));

struct sVec4_SE {
    sVec4_SE() {}
    void set(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
    float x, y, z, w;
} __attribute__((aligned(16)));


static inline void VSet_SE(sVec4_SE* v, float x, float y, float z, float w)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = w;
}

// PORT: PS2-only VU0 inline asm (4x4 matrix copy).
static inline void CopyMat_SE(sRotMat_SE* dst, const void* src)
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
    __builtin_memcpy(&*dst, &*(t4Matrix*)src, sizeof(sRotMat_SE));
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply: top = top * r).
static inline void MulTop_SE(sRotMat_SE* top, sRotMat_SE* r)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf4, 0x0(%0)\n"
        "lqc2      $vf5, 0x10(%0)\n"
        "lqc2      $vf6, 0x20(%0)\n"
        "lqc2      $vf7, 0x30(%0)\n"
        "lqc2      $vf8, 0x0(%1)\n"
        "lqc2      $vf9, 0x10(%1)\n"
        "lqc2      $vf10, 0x20(%1)\n"
        "lqc2      $vf11, 0x30(%1)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw  ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw  $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw  ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw  $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw  ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw  $vf15, $vf7, $vf11w\n"
        ".set reorder\n"
        :
        : "r"(top), "r"(r)
        : "memory");
    __asm__ __volatile__(
        ".set noreorder\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(top)
        : "memory");
#else
    sRotMat_SE result;
    for (int i = 0; i < 4; i++) {
        result.m[i][0] = top->m[0][0] * r->m[i][0] + top->m[1][0] * r->m[i][1] + top->m[2][0] * r->m[i][2]
            + top->m[3][0] * r->m[i][3];
        result.m[i][1] = top->m[0][1] * r->m[i][0] + top->m[1][1] * r->m[i][1] + top->m[2][1] * r->m[i][2]
            + top->m[3][1] * r->m[i][3];
        result.m[i][2] = top->m[0][2] * r->m[i][0] + top->m[1][2] * r->m[i][1] + top->m[2][2] * r->m[i][2]
            + top->m[3][2] * r->m[i][3];
        result.m[i][3] = top->m[0][3] * r->m[i][0] + top->m[1][3] * r->m[i][1] + top->m[2][3] * r->m[i][2]
            + top->m[3][3] * r->m[i][3];
    }
    *top = result;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply in one block: top = top * r).
static inline void MulMat_SE(sRotMat_SE* top, sRotMat_SE* r)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf4, 0x0(%0)\n"
        "lqc2      $vf5, 0x10(%0)\n"
        "lqc2      $vf6, 0x20(%0)\n"
        "lqc2      $vf7, 0x30(%0)\n"
        "lqc2      $vf8, 0x0(%1)\n"
        "lqc2      $vf9, 0x10(%1)\n"
        "lqc2      $vf10, 0x20(%1)\n"
        "lqc2      $vf11, 0x30(%1)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw  ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw  $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw  ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw  $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw  ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw  $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(top), "r"(r)
        : "memory");
#else
    sRotMat_SE result;
    for (int i = 0; i < 4; i++) {
        result.m[i][0] = top->m[0][0] * r->m[i][0] + top->m[1][0] * r->m[i][1] + top->m[2][0] * r->m[i][2]
            + top->m[3][0] * r->m[i][3];
        result.m[i][1] = top->m[0][1] * r->m[i][0] + top->m[1][1] * r->m[i][1] + top->m[2][1] * r->m[i][2]
            + top->m[3][1] * r->m[i][3];
        result.m[i][2] = top->m[0][2] * r->m[i][0] + top->m[1][2] * r->m[i][1] + top->m[2][2] * r->m[i][2]
            + top->m[3][2] * r->m[i][3];
        result.m[i][3] = top->m[0][3] * r->m[i][0] + top->m[1][3] * r->m[i][1] + top->m[2][3] * r->m[i][2]
            + top->m[3][3] * r->m[i][3];
    }
    *top = result;
#endif /* EE_INLINE_ASM */
}

// Multiply the matrix at TOP by a rotation of ANGLE about AXIS (an inlined Rotate():
// the axis argument is taken once on entry, before the sin/cos call).
#define ROTATE_SE(TOP, AXIS, ANGLE) \
    { \
        const float* axis = (AXIS); \
        sRotMat_SE rot; \
        float sinA; \
        float cosA; \
        fSinCos(&sinA, &cosA, (ANGLE)); \
        float oneMinusCos = 1.0f - cosA; \
        float x = axis[0]; \
        float y = axis[1]; \
        float z = axis[2]; \
        float tx = oneMinusCos * x; \
        float ty = oneMinusCos * y; \
        float tz = oneMinusCos * z; \
        float sx = sinA * x; \
        float sy = sinA * y; \
        float sz = sinA * z; \
        rot.m[0][0] = tx * x + cosA; \
        rot.m[1][0] = tx * y + sz; \
        rot.m[2][0] = tx * z - sy; \
        rot.m[0][1] = ty * x - sz; \
        rot.m[1][1] = ty * y + cosA; \
        rot.m[2][1] = ty * z + sx; \
        rot.m[0][2] = tz * x + sy; \
        rot.m[1][2] = tz * y - sx; \
        rot.m[2][2] = tz * z + cosA; \
        rot.m[3][0] = 0.0f; \
        rot.m[3][1] = 0.0f; \
        rot.m[3][2] = 0.0f; \
        rot.m[0][3] = 0.0f; \
        rot.m[1][3] = 0.0f; \
        rot.m[2][3] = 0.0f; \
        rot.m[3][3] = 1.0f; \
        MulTop_SE((TOP), &rot); \
    }

// PORT: PS2-only VU0 inline asm (matrix * vector into row 3).
static inline void Translate_SE(sRotMat_SE* top, sVec4_SE* v)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf4, 0x0(%0)\n"
        "lqc2         $vf5, 0x10(%0)\n"
        "lqc2         $vf6, 0x20(%0)\n"
        "lqc2         $vf7, 0x30(%0)\n"
        "lqc2         $vf8, %1\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(top), "m"(*v)
        : "memory");
#else
    top->m[3][0] = top->m[0][0] * v->x + top->m[1][0] * v->y + top->m[2][0] * v->z + top->m[3][0] * v->w;
    top->m[3][1] = top->m[0][1] * v->x + top->m[1][1] * v->y + top->m[2][1] * v->z + top->m[3][1] * v->w;
    top->m[3][2] = top->m[0][2] * v->x + top->m[1][2] * v->y + top->m[2][2] * v->z + top->m[3][2] * v->w;
    top->m[3][3] = top->m[0][3] * v->x + top->m[1][3] * v->y + top->m[2][3] * v->z + top->m[3][3] * v->w;
#endif /* EE_INLINE_ASM */
}

// The camera script object (cScriptObjCamera_CalculateBaseTransform and cScriptObjRider_OnStartObjectUse set up its
// matrix).
struct sScrCam_SE {
    char pad0[0x8];
    char* owner;            // 0x8
    char padC[0x1C - 0xC];
    void* f1C;              // 0x1C
    void* f20;              // 0x20
    char pad24[0x30 - 0x24];
    sRotMat_SE mat;         // 0x30
    float rx;               // 0x70
    float ry;               // 0x74
    float rz;               // 0x78
};

extern float t4vect_XAxis_D970[] __asm__("t4vect_XAxis");
extern float t4vect_YAxis_D970[] __asm__("t4vect_YAxis");
extern float t4vect_ZAxis_D970[] __asm__("t4vect_ZAxis");
extern "C" void cSSXScriptEngine_GetAnchorOrientation_f(void* self, int type, void* a2, sVec4_SE* out, float* roll, float* pitch, float* yaw) __asm__("cSSXScriptEngine_GetAnchorOrientation");

// One camera case: offset + euler angles from the record, then the player's frame on top.
#define CAMARM_SE(SELF, OWNER, REC) \
    { \
        sVec4_SE baseTranslation; \
        sRotMat_SE localBaseTransform; \
        (SELF)->rx = deg2rad(*(float*)((REC) + 0x1C)); \
        (SELF)->ry = deg2rad(*(float*)((REC) + 0x18)); \
        (SELF)->rz = deg2rad(*(float*)((REC) + 0x14)); \
        VSet_SE(&baseTranslation, *(float*)((REC) + 8), *(float*)((REC) + 0xC), *(float*)((REC) + 0x10), 1.0f); \
        sRotMat_SE* pLocalBase = &localBaseTransform; \
        CopyMat_SE(pLocalBase, &t4mat_Identity); \
        Translate_SE(pLocalBase, &baseTranslation); \
        ROTATE_SE(pLocalBase, t4vect_ZAxis_D970, -(SELF)->rz); \
        ROTATE_SE(pLocalBase, t4vect_YAxis_D970, (SELF)->ry); \
        ROTATE_SE(pLocalBase, t4vect_XAxis_D970, (SELF)->rx); \
        sVec4_SE anchorTranslation; \
        float roll; \
        float pitch; \
        float yaw; \
        cSSXScriptEngine_GetAnchorOrientation_f(ScriptEngine, *(char*)((REC) + 0x20), *(void**)((OWNER) + 8), &anchorTranslation, &roll, &pitch, &yaw); \
        Translate_SE(&(SELF)->mat, &anchorTranslation); \
        ROTATE_SE(&(SELF)->mat, t4vect_ZAxis_D970, -yaw); \
        ROTATE_SE(&(SELF)->mat, t4vect_YAxis_D970, pitch); \
        ROTATE_SE(&(SELF)->mat, t4vect_XAxis_D970, roll); \
        MulMat_SE(&(SELF)->mat, pLocalBase); \
        (SELF)->rx = (SELF)->rx + roll; \
        (SELF)->ry = (SELF)->ry + pitch; \
        (SELF)->rz = (SELF)->rz + yaw; \
    }

// Declared earlier in the unit as (void*, int).
extern "C" void cScriptObjCamera_CalculateBaseTransform_SE(sScrCam_SE* self, sScrCam_SE* cam) __asm__("cScriptObjCamera_CalculateBaseTransform");

/**
 * Builds a script camera object's base transform (+0x30) and base rotations (+0x70, +0x74, +0x78) from the header of
 * camera entity @p cam.
 *
 * Starts from t4mat_Identity and zero angles, then by the type (eSSXEntityType) of the entity's InSeq entity (+0x8,
 * cScriptPlayerEntity_GetType): - keSSXEntityType_CameraManual, CameraTarget and CameraSubject (header from
 * GetSSXCameraManualHeader, GetSSXCameraTargetHeader or GetSSXCameraSubjectHeader): the header's X, Y and Z angles in
 * degrees (+0x1C, +0x18, +0x14) and offset (+0x8-+0x10) form a local matrix (translate, then about Z by -z, Y, X). The
 * anchor of type header byte +0x20 (cSSXScriptEngine_GetAnchorOrientation for the entity's owner player) gives a
 * position and angles; the transform becomes the anchor's translate and rotations (Z by -angle, Y, X) times the local
 * matrix, and the anchor angles are added. - keSSXEntityType_CameraAlgorithmic (header from
 * GetSSXCameraAlgorithmicHeader): only the header's angles (baseRotX/Y/Z) as rotations about Z (negated), Y, X. Other
 * types keep the identity.
 *
 * @param cam  the camera entity (cScriptEntityCamera)
 */
extern "C" void cScriptObjCamera_CalculateBaseTransform_SE(sScrCam_SE* self, sScrCam_SE* cam)
{
    char* owner = cam->owner;
    CopyMat_SE(&self->mat, &t4mat_Identity);
    self->rx = 0.0f;
    self->ry = 0.0f;
    self->rz = 0.0f;
    switch (((cScriptPlayerEntity*)owner)->GetType()) {
    case keSSXEntityType_CameraManual: {
        char* rec = (char*)GetSSXCameraManualHeader(owner);
        CAMARM_SE(self, owner, rec);
        break;
    }
    case keSSXEntityType_CameraTarget: {
        char* rec = (char*)GetSSXCameraTargetHeader(owner);
        CAMARM_SE(self, owner, rec);
        break;
    }
    case keSSXEntityType_CameraSubject: {
        char* rec = (char*)GetSSXCameraSubjectHeader(owner);
        CAMARM_SE(self, owner, rec);
        break;
    }
    case keSSXEntityType_CameraAlgorithmic: {
        sRotMat_SE* mat = &self->mat;
        tSSXHeaderCameraAlgorithmic* rec = (tSSXHeaderCameraAlgorithmic*)GetSSXCameraAlgorithmicHeader(owner);
        self->rx = deg2rad(rec->baseRotX);
        self->ry = deg2rad(rec->baseRotY);
        self->rz = deg2rad(rec->baseRotZ);
        ROTATE_SE(mat, t4vect_ZAxis_D970, -self->rz);
        ROTATE_SE(mat, t4vect_YAxis_D970, self->ry);
        ROTATE_SE(mat, t4vect_XAxis_D970, self->rx);
        break;
    }
    }
}
#endif
