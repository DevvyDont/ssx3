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

#ifdef SKIP_ASM
tSSXScriptHeader* GetSSXScriptHeader(void* pPlayer) __asm__("GetSSXScriptHeader__FPv");
tSSXHeaderActor* GetSSXActorHeader(void* pPlayer);
#endif

//100%
INCLUDE_ASM("scripter/scriptobjrider", cScriptObjRider_cScriptObjRider);
#ifdef SKIP_ASM
/**
 * Constructs a rider's script object: a script entity plus a cScriptObject of type 3 (rider) with an identity base
 * transform.
 *
 * Clears mpAnimBankInfo and mpSoundBankInfo, copies t4mat_Identity into mBaseTransform and zeroes mBaseRotX/Y/Z.
 * cRider_cRider builds the rider's embedded one with it.
 */
cScriptObjRider::cScriptObjRider() : cScriptObject(keScriptObjectType_Rider)
{
    mpAnimBankInfo = 0;
    mpSoundBankInfo = 0;
    Mat4CopySetReorderVolatile(&mBaseTransform, &t4mat_Identity);
    mBaseRotX = 0.0f;
    mBaseRotY = 0.0f;
    mBaseRotZ = 0.0f;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/scriptobjrider", cScriptObjRider_OnStartObjectUse);
#ifdef SKIP_ASM
// PORT: the real functions take (engine, id); the unit declares them with one parameter.
extern "C" void cSSXScriptEngine_GetAnchorOrientation(void* engine, int id, void* obj, void* pos, float* a, float* b, float* c);
extern float t4vect_XAxis_view[4] __asm__("t4vect_XAxis");
extern float t4vect_YAxis_view[4] __asm__("t4vect_YAxis");
extern float t4vect_ZAxis_view[4] __asm__("t4vect_ZAxis");

struct sMat_F9F8 {
    float m[4][4];
} __attribute__((aligned(16)));

struct sVec_F9F8 {
    float x, y, z, w;
    sVec_F9F8() {}
    sVec_F9F8(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
} __attribute__((aligned(16)));

// PORT: PS2-only VU0 inline asm (lqc2/sqc2 matrix copy of t4mat_Identity, the identity).
static inline void LoadIdentity_F9F8(void* dst)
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
        : "r"(dst), "r"(&t4mat_Identity)
        : "memory");
#else
    *(t4Matrix*)dst = t4mat_Identity;
#endif /* EE_INLINE_ASM */
}

// Fill r with the rotation about the unit vector `axis` whose sine and cosine are s and c.
static inline void MakeRot_F9F8(sMat_F9F8* r, float* axis, float s, float c)
{
    float t = 1.0f - c;
    float x = axis[0];
    float y = axis[1];
    float z = axis[2];
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    r->m[3][0] = 0.0f;
    r->m[3][1] = 0.0f;
    r->m[3][2] = 0.0f;
    r->m[0][3] = 0.0f;
    r->m[1][3] = 0.0f;
    r->m[2][3] = 0.0f;
    r->m[0][0] = tx * x + c;
    r->m[1][0] = tx * y + sz;
    r->m[2][0] = tx * z - sy;
    r->m[0][1] = ty * x - sz;
    r->m[1][1] = ty * y + c;
    r->m[2][1] = ty * z + sx;
    r->m[0][2] = tz * x + sy;
    r->m[1][2] = tz * y - sx;
    r->m[2][2] = tz * z + c;
}

#define ROTATE2_F9F8(mat, axis, angle) \
    { \
        float sinA; \
        float cosA; \
        fSinCos(&sinA, &cosA, angle); \
        sMat_F9F8 rot; \
        MakeRot_F9F8(&rot, axis, sinA, cosA); \
        rot.m[3][3] = 1.0f; \
        Mat4MulInPlaceSetReorderVolatile(mat, &rot); \
    }

// Each rotation matrix is a block-scoped temporary of the caller.
#define ROTATE_F9F8(mat, axis, angle) \
    { \
        float sinA; \
        float cosA; \
        fSinCos(&sinA, &cosA, angle); \
        sMat_F9F8 rot; \
        MakeRot_F9F8(&rot, axis, sinA, cosA); \
        rot.m[3][3] = 1.0f; \
        Mat4MulSetReorderVolatile(mat, mat, &rot); \
    }

// PORT: PS2-only VU0 inline asm (matrix-vector product into row 3).
static inline void Translate_F9F8(void* mat, const sVec_F9F8& v)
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
        : "r"(mat), "m"(v)
        : "memory");
#else
    ((t4Matrix*)mat)->row[3].x = ((t4Matrix*)mat)->row[0].x * v.x + ((t4Matrix*)mat)->row[1].x * v.y
        + ((t4Matrix*)mat)->row[2].x * v.z + ((t4Matrix*)mat)->row[3].x * v.w;
    ((t4Matrix*)mat)->row[3].y = ((t4Matrix*)mat)->row[0].y * v.x + ((t4Matrix*)mat)->row[1].y * v.y
        + ((t4Matrix*)mat)->row[2].y * v.z + ((t4Matrix*)mat)->row[3].y * v.w;
    ((t4Matrix*)mat)->row[3].z = ((t4Matrix*)mat)->row[0].z * v.x + ((t4Matrix*)mat)->row[1].z * v.y
        + ((t4Matrix*)mat)->row[2].z * v.z + ((t4Matrix*)mat)->row[3].z * v.w;
    ((t4Matrix*)mat)->row[3].w = ((t4Matrix*)mat)->row[0].w * v.x + ((t4Matrix*)mat)->row[1].w * v.y
        + ((t4Matrix*)mat)->row[2].w * v.z + ((t4Matrix*)mat)->row[3].w * v.w;
#endif /* EE_INLINE_ASM */
}

/**
 * Takes the rider's script object into use: builds its base transform from the actor header and the script's anchor and
 * binds the script's animation and sound banks.
 *
 * Runs the base cScriptObject::OnStartObjectUse (one more use). The actor header (GetSSXActorHeader of
 * the bound player entity, mpEntity) gives the base rotations in degrees (baseRotX/Y/Z, stored as radians in
 * mBaseRotX/Y/Z) and an offset (basePosX..Z) that form a local matrix (translate, then Rz(-z), Ry, Rx).
 * cSSXScriptEngine_GetAnchorOrientation (On Tour cSSXScriptEngine::GetAnchorOrientation) gives the anchor position and
 * angles for the header's anchor type (anchorPos); the base transform (mBaseTransform) becomes the anchor's translate
 * and rotations times the local matrix, and the anchor angles are added to the base rotations. Finally it binds
 * mpAnimBankInfo and mpSoundBankInfo to the script's bank (+0x1C of the GetSSXScriptHeader header) with
 * cSSXScriptEngine_GetAnimationBankInfo__FPv and cSSXScriptEngine_GetSoundBankInfo__FPv.
 *
 * @param playerID  the player that takes the object
 */
void cScriptObjRider::OnStartObjectUse(int playerID)
{
    cScriptObject::OnStartObjectUse(playerID);
    cScriptPlayerEntity* obj = mpEntity;
    t4Matrix* mat = &mBaseTransform;
    LoadIdentity_F9F8(mat);
    mBaseRotX = 0.0f;
    mBaseRotY = 0.0f;
    mBaseRotZ = 0.0f;
    tSSXHeaderActor* info = (tSSXHeaderActor*)GetSSXActorHeader(obj);
    mBaseRotX = deg2rad(info->baseRotX);
    mBaseRotY = deg2rad(info->baseRotY);
    mBaseRotZ = deg2rad(info->baseRotZ);
    sVec_F9F8 baseOffset(info->basePosX, info->basePosY, info->basePosZ, 1.0f);
    sMat_F9F8 localBaseTransform;
    LoadIdentity_F9F8(&localBaseTransform);
    Translate_F9F8(&localBaseTransform, baseOffset);
    ROTATE_F9F8(&localBaseTransform, t4vect_ZAxis_view, -mBaseRotZ);
    ROTATE_F9F8(&localBaseTransform, t4vect_YAxis_view, mBaseRotY);
    ROTATE_F9F8(&localBaseTransform, t4vect_XAxis_view, mBaseRotX);
    sVec_F9F8 pos;
    float rx, ry, rz;
    cSSXScriptEngine_GetAnchorOrientation(ScriptEngine, info->anchorPos, obj->mpOwner, &pos, &rx, &ry, &rz);
    Translate_F9F8(mat, pos);
    ROTATE2_F9F8(mat, t4vect_ZAxis_view, -rz);
    ROTATE2_F9F8(mat, t4vect_YAxis_view, ry);
    ROTATE2_F9F8(mat, t4vect_XAxis_view, rx);
    Mat4MulSetReorderVolatile(mat, mat, &localBaseTransform);
    mBaseRotX += rx;
    mBaseRotY += ry;
    mBaseRotZ += rz;
    tSSXScriptHeader* info2 = (tSSXScriptHeader*)GetSSXScriptHeader(obj->mpOwner);
    mpAnimBankInfo = (tScriptAnimBankInfo*)ScriptEngine->GetAnimationBankInfo(info2->bankNum);
    mpSoundBankInfo = (tScriptSoundBankInfo*)ScriptEngine->GetSoundBankInfo(info2->bankNum);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjrider", cScriptObjRider_OnEndObjectUse);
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
    Mat4CopySetReorderVolatile(&mBaseTransform, &t4mat_Identity);
    mBaseRotX = 0.0f;
    mBaseRotY = 0.0f;
    mBaseRotZ = 0.0f;
    mpAnimBankInfo = 0;
    mpSoundBankInfo = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjrider", cScriptObjRider_IsMatchingEntity);
#ifdef SKIP_ASM
extern "C" int cScriptObjRider_IsSuitableRole(cScriptObjRider* self, cRider* rider, int id, int a3);

/**
 * Tests whether a script player entity can be played by this rider script object.
 *
 * Only entity type keSSXEntityType_Actor matches. Gets the attached rider (the virtual GetAttachedRider), which
 * must be loaded (cRider_isLoaded), and its identity bit from kCharacterMappingTable[cRider_getIdentity(rider)]. The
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
    tSSXHeaderActor* info = (tSSXHeaderActor*)GetSSXActorHeader(pEntity);
    short charMask = info->character;
    if (charMask == 0 || (charMask & mask) != 0) {
        return IsSuitableRole(rider, info->role, pEntity->mpOwner);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjrider", cScriptObjRider_ScriptAnimIDToGameAnimInfo__FPviT0T0);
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
INCLUDE_ASM("scripter/scriptobjrider", cScriptObjRider_ScriptSoundIDToGameSoundInfo__FPviT0T0);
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
INCLUDE_ASM("scripter/scriptobjrider", cScriptObjRider_IsSuitableRole);
#ifdef SKIP_ASM
/**
 * Returns whether a rider suits role @p id of a script: role 0 takes any rider; roles 1-21 take only the subject rider
 * of slot @p id - 1 for the script player (cSSXScriptEngine_GetSubjectRider on ScriptEngine).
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
