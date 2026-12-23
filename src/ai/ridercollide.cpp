#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "pc_hook.h"
#include "ai/riderhandler.h"
#include "be/beinterface.h"
#include "be/beintoption.h"
#include "intersect/bxnash.h"
#include "animation/rideranimbase.h"
#include "world/instancerecord.h"
#include "animation/animsequencer.h"
#include "animation/gameanimmap.h"
#include "fe/ferider.h"
#include "animation/animmodel.h"
#include "ai/focusbox.h"
#include "ai/dangerman.h"
#include "ai/rideranim.h"
#include "camera/trigger/cameratriggerman.h"
#include "sound/ssxaudio.h"
#include "ai/computer.h"
#include "ai/controlcmd.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "world/worldrecords.h"
#include "replay/bxreplayframe.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "main/game.h"
#include "ai/ai.h"
#include "intersect/riderspheretree.h"
#include "object/instancenode.h"
#include "ai/airpredictor.h"
#include "path/aipath.h"

//100%
INCLUDE_ASM("ai/ridercollide", cRider_objectIntersect);
#ifdef SKIP_ASM
#include "intersect/worldinttypes.h"
#include "world/patchrecord.h"

// A tIntersectInfo with its empty constructor ([O] On Tour calls tIntersectInfo::tIntersectInfo(void)): retail runs
// the empty construction loop over the 64 hits below.
struct tIntersectInfoCtor : tIntersectInfo {
    tIntersectInfoCtor() {}
};

extern t4Vector t4vect_Zero_4E70 __asm__("t4vect_Zero");
extern "C" int cOverlapList_staticObjectIntersect_4E70(void*, cWorldIntersectType*, tIntersectInfo*, int, int)
    __asm__("cOverlapList_staticObjectIntersect");

static inline int IsWall_4E70(const tIntersectInfo& h)
{
    tCollideSurface* t = &h.Inst->m_pCollideRecord->Surfaces[h.Mesh];
    int r = 0;
    if ((t->Flags & 1) && t->Bounce != 0.0f)
        r = 1;
    return r;
}

static inline int Facing_4E70(cRider* self, const tIntersectInfo& h)
{
    int r = 1;
    if (!(Vec4Dot(Vec4SubNoClobber(h.Ipos, self->mSphereTree->boundCen), h.Inorm) < 0.0f))
        r = 0;
    return r;
}

// Whether hit h wins a distance tie against the current pick: the lower surface id, a surface over none, or (neither
// has one) the lower owner order. (Passing hits[i] to an inline function keeps retail's index-first address add.)
static inline int WinsTie_4E70(const tIntersectInfo& h, const tIntersectInfo& pick)
{
    int take;
    if (h.Inst) {
        if (!pick.Inst)
            take = 1;
        else
            take = h.Inst->m_RID < pick.Inst->m_RID;
    } else {
        if (pick.Inst)
            take = 0;
        else
            take = h.Patch->m_RID < pick.Patch->m_RID;
    }
    return take;
}

/**
 * Tests the rider against static objects and returns the distance of the contact it picks.
 *
 * Gets up to 64 hits from cOverlapList_staticObjectIntersect (on mOverlapList); returns -1.0 when there are none.
 * The distinct instance ids (Inst->m_RID) of the hits are kept in mVisitedIds, ended by 0xFFFFFFFF
 * (cRider_isIntersecting reads them). The pick prefers wall hits (the mesh's tCollideSurface has Flags bit 0 and a
 * nonzero Bounce), then hits whose normal points back towards the rider's sphere-tree centre
 * (mSphereTree->boundCen), then the smallest |Iparam - ideal| (the query's GetIdealParam); ties go to the lower
 * instance id, or the lower patch id (Patch->m_RID) when neither hit an instance. The pick is copied to @p out; with
 * two or more hits its normal becomes the normalized sum of the wall hits' normals (when longer than 0.001). Then the
 * instance's active node gets the hit (cInstanceNode::updateIntersectInfo).
 *
 * @param sc  the intersection query
 * @param out  receives the chosen hit
 * @return the chosen hit's distance, or -1.0 when nothing was hit
 */
float cRider::objectIntersect(cWorldIntersectType* sc, tIntersectInfo* out)
{
    // mVisitedIds is written as *(mVisitedIds + k): the subscript form keeps &mVisitedIds in a register (retail
    // adds the index to this and stores at 0x5B8 off that).
    int nIds = 0;
    tIntersectInfoCtor hits[64];
    int n = cOverlapList_staticObjectIntersect_4E70(mOverlapList, sc, hits, 64, 0);
    PC_HOOK(track_object_hits, this, hits, n);  // PC: Tricky's Cracked panes read every hit (pc/tracks/hits.cpp)
    PC_HOOK(jam_object_hits, this, hits, &n);   // PC: a Jam rider's own taken pickups are not hit (pc/net/jampickups)
    if (n == 0)
        return -1.0f;
    if (hits[0].Inst)
        *(mVisitedIds + nIds++) = hits[0].Inst->m_RID;
    int best = 0;
    float hgt = sc->GetIdealParam();
    float bestD = AbsF(hits[0].Iparam - hgt);
    int bestWall = IsWall_4E70(hits[0]);
    int bestFacing = Facing_4E70(this, hits[0]);
    for (int i = 1; i < n; i++) {
        if (hits[i].Inst) {
            int j;
            for (j = 0; j < nIds; j++) {
                if (*(mVisitedIds + j) == hits[i].Inst->m_RID)
                    break;
            }
            if (j >= nIds)
                *(mVisitedIds + nIds++) = hits[i].Inst->m_RID;
        }
        float dd = AbsF(hits[i].Iparam - hgt);
        int wall = IsWall_4E70(hits[i]);
        if (wall && !bestWall) {
            best = i;
            bestD = dd;
            bestWall = 1;
            continue;
        }
        else if (bestWall && !wall)
            continue;
        int facing = Facing_4E70(this, hits[i]);
        if (facing && !bestFacing) {
            best = i;
            bestD = dd;
            bestFacing = 1;
            continue;
        }
        else if (bestFacing && !facing)
            continue;
        if (dd < bestD) {
            best = i;
            bestD = dd;
            continue;
        }
        if (dd == bestD) {
            if (WinsTie_4E70(hits[i], hits[best]))
                best = i;
        }
    }
    *out = hits[best];
    if (n >= 2) {
        t4Vector sum = t4vect_Zero_4E70;
        for (int k = 0; k < n; k++) {
            if (IsWall_4E70(hits[k]))
                Vec4AddInPlaceSplitNoClobber(sum, hits[k].Inorm);
        }
        float len = Vec4Length(sum);
        if (len > 0.0010000000474974513f)
            out->Inorm = Vec4DivNoClobber(sum, len);
    }
    *(mVisitedIds + nIds) = 0xFFFFFFFF;
    if (out->Inst && out->Inst->m_pActiveNode)
        out->Inst->m_pActiveNode->updateIntersectInfo(*out);
    return out->Iparam;
}
#endif

// Declared again in the block below; this first declaration gives the host the retail name.
int cRider_getMotionState(void*) __asm__("cRider_getMotionState__FPv");

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridercollide", cRider_checkObjectCollisions);
#ifdef SKIP_ASM
// FAKEMATCH: the scope object's address goes through a copy `ps` to one call while the destructor gets `&sc`
// (an inconsistently used address copy); plain `&sc` scores 99.98%. Landed 2026-10-18 from a saved result before
// this was noticed; marked under the 2026-11-14 ruling (portable, behaviour-preserving steering only).

struct sTri_5398 {
    int a;
    float b;
    unsigned short flags;
    unsigned short pad;
};

struct sMat_5398 {
    char pad[0x10];
    sTri_5398 tris[1];
};




struct cScope_5398 {
    char data[0x320];
    cScope_5398(void* tree, int flag) __asm__("cWorldRider_cWorldRider");
};

int cRider_getControlState_5398(void*) __asm__("cRider_getControlState__FPv");
int cRider_getMotionState(void*);
extern "C" void cRider_checkRailBodyCollisions(void*);
extern "C" float cRider_objectIntersect_5398(char*, cScope_5398*, tIntersectInfo*) __asm__("cRider_objectIntersect");
extern "C" int cRider_isGroundNormalValid(void*);
extern "C" void cRider_doObjectCollision_5398(char*, tInstanceRecord*, tCollideInfo*, tIntersectInfo*, float) __asm__("cRider_doObjectCollision");
extern "C" void cSSXAudio_CollisionSound_5398(void*, char*, tInstanceRecord*, int) __asm__("cSSXAudio_CollisionSound");
extern "C" void cCameraTriggerMan_checkCollisions(void*, void*);
extern "C" void cWorldRider__cWorldRider(void* self, int flags) __asm__("_$_11cWorldRider");
extern char* gSSXAudio_5398 __asm__("gSSXAudio");

// PORT: PS2-only VU0 inline asm (4-component dot product).
static inline float Dot_5398(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    float r;
    int t;
    __asm__(
        "lqc2      $vf3, %2\n"
        "lqc2      $vf5, %3\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf5\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "qmfc2.ni  %1, $vf4\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(a), "m"(b));
    return r;
#else
    float r;
    r = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4-component vector length).
static inline float Len_5398(const t4Vector& v)
{
#if EE_INLINE_ASM
    float r;
    int t;
    __asm__(
        "lqc2      $vf3, %2\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vsqrt     Q, $vf4x\n"
        "vwaitq\n"
        "cfc2.ni   %1, $vi22\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(v));
    return r;
#else
    float r;
    r = __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector subtract).
static inline t4Vector Sub_5398(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
#else
    t4Vector r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4Vector Scale_5398(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s));
    return r;
#else
    t4Vector r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector divided by scalar).
static inline t4Vector Div_5398(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "qmtc2.ni  %1, $vf3\n"
        "vdiv      Q, $vf0w, $vf3x\n"
        "lqc2      $vf4, %2\n"
        "vwaitq\n"
        "vmulq.xyzw $vf4, $vf4, Q\n"
        "sqc2      $vf4, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s));
    return r;
#else
    t4Vector r;
    float inv = 1.0f / s;
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (normalize via rsqrt).
static inline t4Vector Norm_5398(const t4Vector& v)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vrsqrt    Q, $vf0w, $vf4x\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf3, Q\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(v));
    return r;
#else
    t4Vector r;
    float inv = 1.0f / __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline unsigned short TriFlags_5398(tInstanceRecord* s, int i)
{
    return ((sTri_5398*)(i * sizeof(sTri_5398) + (int)((sMat_5398*)s->m_pCollideRecord)->tris))->flags; // PORT: pointer in int
}

/**
 * Tests the rider against world objects and resolves the deepest contact.
 *
 * Skipped in CS_Reset. Runs cRider_checkRailBodyCollisions (rail body collisions) first, then queries a cWorldRider
 * (cWorldRider_cWorldRider) built on mSphereTree (+0xAA0) for the deepest hit (cRider_objectIntersect, On Tour
 * objectIntersect). With a hit, the contact normal is flattened against mGroundNormal (when cRider_isGroundNormalValid)
 * or @p norm, or in MS_Railslide snapped to the handler's up vector (+0xB0); the impact speed is the closing speed
 * along it. A triangle with flag 2 on an object without flag 0x2000 caches the contact at +0x9E0 and +0xA60; flag 1
 * runs cRider_doObjectCollision (doObjectCollision); objects without 0x2000 play cSSXAudio_CollisionSound. Always ends
 * with the camera trigger check (cCameraTriggerMan_checkCollisions on gCamTriggerMan) and cWorldRider__cWorldRider.
 *
 * @param norm  a ground normal to project the contact normal onto, or 0 (cAirMotion_resolve passes one)
 */
extern "C" void cRider_checkObjectCollisions(cRider* self, t4Vector* norm)
{
    tIntersectInfo contact;
    tCollideInfo info;
    if (cRider_getControlState_5398((char*)self) == CS_Reset)
        return;
    float zero = 0.0f;
    cRider_checkRailBodyCollisions((char*)self);
    cScope_5398 sc(self->mSphereTree, 1);
    cScope_5398* ps = &sc;
    float overlap = cRider_objectIntersect_5398(((char*)self), ps, &contact);
    if (overlap >= zero) {
        if (cRider_isGroundNormalValid((char*)self))
            norm = (t4Vector*)(&self->mGroundNormal);
        if (norm) {
            t4Vector flatNormal = Sub_5398((*(t4Vector*)&contact.Inorm), Scale_5398(*norm, Dot_5398((*(t4Vector*)&contact.Inorm), *norm)));
            float len = Len_5398(flatNormal);
            if (len < 0.0010000000474974513f)
                (*(t4Vector*)&contact.Inorm) = *norm;
            else
                (*(t4Vector*)&contact.Inorm) = Div_5398(flatNormal, len);
        } else if (cRider_getMotionState((char*)self) == MS_Railslide) {
            t4Vector* up = &self->mRiderHandler->RailNorm;
            if (Dot_5398((*(t4Vector*)&contact.Inorm), *up) > zero)
                (*(t4Vector*)&contact.Inorm) = *up;
            else
                (*(t4Vector*)&contact.Inorm) = Scale_5398(*up, -1.0f);
        }
        float k = Dot_5398(Scale_5398((*(t4Vector*)&contact.Inorm), -1.0f), Sub_5398(*(t4Vector*)&self->mVelocity, (*(t4Vector*)&contact.Ivel))) >= 0.0f
                      ? Dot_5398(Scale_5398((*(t4Vector*)&contact.Inorm), -1.0f), Sub_5398(*(t4Vector*)&self->mVelocity, (*(t4Vector*)&contact.Ivel)))
                      : 0.0f;
        (*(t4Vector*)&info.Pos) = (*(t4Vector*)&contact.Ipos);
        (*(t4Vector*)&info.Direct) = Norm_5398(*(t4Vector*)&self->mVelocity);
        (*(t4Vector*)&info.Reflect) = (*(t4Vector*)&contact.Inorm);
        info.Vel = k;
        if ((TriFlags_5398(contact.Inst, contact.Mesh) & 2) && !(contact.Inst->m_iFlags & 0x2000)) {
            *(&self->CollideIntersectInfo) = contact;
            *(&self->CollideInfo) = info;
        }
        PC_HOOK(object_hit, self, &contact, &info); // PC: SSX 2000's collide script before the response (pc/tracks)
        if (TriFlags_5398(contact.Inst, contact.Mesh) & 1)
            cRider_doObjectCollision_5398(((char*)self), contact.Inst, &info, &contact, overlap);
        if (!(contact.Inst->m_iFlags & 0x2000))
            cSSXAudio_CollisionSound_5398(gSSXAudio_5398, ((char*)self), contact.Inst, contact.Mesh);
    }
    cCameraTriggerMan_checkCollisions(((char*)&gCamTriggerMan), ((char*)self));
    cWorldRider__cWorldRider(&sc, 2);
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", cRider_doObjectCollision);
#ifdef SKIP_ASM
// Rider hits a surface: hit->n is the contact normal, hit->vel the surface velocity.
int cRider_getControlState_57B8(void*) __asm__("cRider_getControlState__FPv");
int cRider_getMotionState(void*);
// PORT: the project names this cRider_setControlState__FPv (one param); callers pass a state too.
void cRider_setControlState_57B8(void* self, int v) __asm__("cRider_setControlState__FPv");
int cRiderAnimBase_getCurrentAnimID(void* anim, int ch) __asm__("cRiderAnimBase_getCurrentAnimID__FPvi");
extern "C" float cRiderAnimBase_getCurrentAnimFramePercent(void* anim, int ch);
extern "C" int cRiderAnimBase_getCurrentAnimCategory(void*, int);
extern "C" void cRiderAnimBase_play(void*, int, int, float);
extern "C" void cRider_updateOrientationImplicit(cRider* self);
// The unit declares this later with its own vector type; bind it by asm label.
extern "C" void cRider_doBump(cRider* self, tCollideInfo* info, int flag);
extern "C" void cRider_reactToCollision(void* rider, void* info, int id);
extern "C" void cRider_moveFromCollision(void* rider, const t4Vector& v);
extern "C" void cRider_turnFromCollision(void* rider, void* hit);
extern "C" void cRider_flagEventLand(void* rider, int a, int b, int c, void* hit, float speed);
extern "C" float cRiderMetrix_evTakeoff(void* metrix, int a, int b);


static inline float DotV_57B8(t4Vector a, const t4Vector& b)
{
    return Vec4Dot(a, b);
}

static inline float Clamp_57B8(float x, float lo, float hi)
{
    if (lo <= x)
        return MinOf(x, hi);
    return lo;
}

static inline float Max_57B8(float x, float lo)
{
    if (lo < x)
        return x;
    return lo;
}

/**
 * Responds to the rider hitting a world object: pushes it out, rebounds it and picks a reaction.
 *
 * Skipped in CS_Reset. The hit surface's Bounce and Grip come from the object's m_pCollideRecord (its Surfaces entry
 * for the hit mesh); with no bounce it only bumps (cRider_doBump). A solid object (no m_pActiveNode, or one whose
 * shouldRebound is true) moves the rider out by 1.1 x @p depth (cRider_moveFromCollision), rebounds by the closing
 * speed plus clamp(grip x speed, 55.6, 1388.9) and, on the ground, turns the rider along it (cRider_turnFromCollision,
 * cRider_updateOrientationImplicit); other objects get a softer rebound. Airborne below 833.3 the hit adds to
 * mImpactAccum2.
 *
 * In the air with channel 2 in animation category kANCAT_AirAdj (the motion state's value, reused), kANCAT_AirCycle,
 * kANCAT_IntoAir or kANCAT_OutOfAir and unk_180 facing the surface (> 0.3), the hit becomes a takeoff: mVelocity is
 * rebuilt along the surface, then cRider_flagEventLand, cRiderMetrix_evTakeoff (evTakeoff), control states CS_Void and
 * CS_Spin, animation kAID_IntoAir (unless already in its first 20%) and cAirPredictor_startLaunchIntoAir. Otherwise the
 * rebound is added to mVelocity and cRider_reactToCollision picks the reaction.
 *
 * @param obj  the hit object's instance record (tInstanceRecord)
 * @param info  the collide info (tCollideInfo) passed on to the bump or reaction
 * @param hit  the intersection (tIntersectInfo): normal, surface velocity, surface and material
 * @param depth  the penetration depth (On Tour overlap)
 */
void cRider::doObjectCollision(tInstanceRecord* obj, tCollideInfo* info, tIntersectInfo* hit, float depth)
{
    if (cRider_getControlState_57B8(this) == CS_Reset)
        return;
    tCollideSurface* surf = &obj->m_pCollideRecord->Surfaces[hit->Mesh];
    float grip = Clamp_57B8(surf->Grip, 0.0f, 1.0f);
    float bounce = surf->Bounce;
    if (bounce == 0.0f) {
        doBump(info, 1);
        return;
    }
    float vn = Vec4Dot(hit->Inorm, Vec4Sub(hit->Ivel, mVelocity)) >= 0.0f
                   ? Vec4Dot(hit->Inorm, Vec4Sub(hit->Ivel, mVelocity)) : 0.0f;
    cInstanceNode* handler = obj->m_pActiveNode;
    if (handler == 0 || handler->shouldRebound()) {
        cRider_moveFromCollision(this, Vec4Scale(hit->Inorm, depth * 1.100000023841858f));
        if (vn < 0.0f)
            vn = 0.0f;
        bounce = vn + Clamp_57B8(grip * vn, 55.55555725097656f, 1388.888916015625f);
        if (getMotionState() == MS_Ground)
            cRider_turnFromCollision(this, hit);
        cRider_updateOrientationImplicit(this);
    } else {
        float inv = 1.0f / (100.0f / bounce + 1.0f);
        float linearTerm = vn * inv;
        float constTerm = (1.0f - grip) * inv;
        bounce = SqrtF(MaxOf(linearTerm * linearTerm - constTerm, 0.0f)) - linearTerm;
    }
    float facing = DotV_57B8(RiderRoot.row[2], hit->Inorm);
    if (getMotionState() == MS_Air
        || (getMotionState() == MS_Wipeout
            && mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Air)) {
        if (Vec4Length(mVelocity) < 833.3333740234375f) {
            float* acc = &mImpactAccum2;
            *acc = *acc + (2.5f - facing) * (hit->Inorm.z >= 0.20000000298023224f ? hit->Inorm.z : 0.20000000298023224f);
        }
    }
    int anim = cRiderAnimBase_getCurrentAnimCategory(mRiderAnim, 2);
    int state = getMotionState();
    if (state == MS_Air
        && (anim == kANCAT_IntoAir || anim == kANCAT_AirCycle || anim == kANCAT_OutOfAir || anim == state)
        && facing > 0.30000001192092896f) {
        t4Vector w = Vec4Add(Vec4Sub(mVelocity, hit->Ivel), Vec4Scale(hit->Inorm, vn));
        float speed = Vec4Length(w);
        float out = Max_57B8(bounce - vn, 277.77777099609375f);
        float velScale = (speed + 555.5555419921875f) * 0.5f;
        if (speed <= 27.77777862548828f)
            velScale = velScale / 27.77777862548828f;
        else
            velScale = velScale / speed;
        Vec4ScaleInPlace(w, velScale);
        mVelocity = Vec4Add(w, Vec4Scale(hit->Inorm, out));
        vibrationBump(vn);
        if (cRiderAnimBase_getCurrentAnimID(mRiderAnim,
                2) != kAID_IntoAir || cRiderAnimBase_getCurrentAnimFramePercent(mRiderAnim, 2) > 0.20000000298023224f) {
            mSurfaceType = 0;
            cRider_flagEventLand(this, 0, 0, 0, hit, speed);
            cRiderMetrix_evTakeoff(mMetrix, IsRidingFakie != IsGoofyStance, 0);
            cRider_setControlState_57B8(this, CS_Void);
            cRider_setControlState_57B8(this, CS_Spin);
            cRiderAnimBase_play(mRiderAnim, kAID_IntoAir, 1, -1.0f);
        }
        t4Vector* pos = getPosition();
        t4Vector* vel = getVelocity();
        mAirPredictor->startLaunchIntoAir(*pos, *vel, TerminalVelocity);
        return;
    }
    Vec4AddInPlace(mVelocity, Vec4Scale(hit->Inorm, bounce));
    cRider_reactToCollision(this, info, hit->Stype);
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", cRider_reactToCollision);
#ifdef SKIP_ASM
int cRider_getControlState_5D98(void*) __asm__("cRider_getControlState__FPv");
int cRider_getMotionState(void*);
int AIrand();
extern "C" int cRiderAnimBase_getCurrentAnimCategory(void*, int);
extern "C" void cRider_checkForReset(void* rider, int a, int b);
extern "C" void cRider_flagEventWipeout(void* rider, int anim, int a2, int a3, void* info);
extern "C" void cRider_doBump(cRider* self, tCollideInfo* info, int flag);
// The unit declares this later with its own vector type; bind it by asm label.
// Per-material records (0xB0 bytes) reached from the game object; +0x44 makes the contact fatal.
struct sMat_5D98 {
    char pad0[0x44];
    int fatal;          // 0x44
    char pad48[0x68];
};
struct sMatList_5D98 {
    char pad0[0x44];
    sMat_5D98* mats;    // 0x44
    sMat_5D98* getMat(int i) { return &mats[i]; }
};
struct sGame_5D98 {
    char pad0[0x84];
    sMatList_5D98* matList; // 0x84
};
extern sGame_5D98* SSXApp_5D98 __asm__("SSXApp");
extern float kHighSpeedCollideThresh;


static inline float Clamp_5D98(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

static inline t4Vector Get_5D98(char* p) { return *(t4Vector*)p; }

// Rider bumps into something: pick a wipeout/stumble animation from the contact normal
// against the rider's axes (RiderRoot rows 0-2, origin in row 3).
// The unit declares this earlier as (void*, void*, int); bind the typed body by asm label.

/**
 * Chooses the rider's reaction to a collision: a reset on a fatal surface, a wipeout animation, or a bump.
 *
 * Skipped in CS_Reset. Adds 1 - max(0, contact . mImpulse) to mImpactAccum and stores the contact direction in
 * mImpulse. If the surface material's record (SSXApp's material list at +0x84, flag +0x44) is fatal it resets the rider
 * (cRider_checkForReset(self, 0, 1)). Otherwise it sends the vibrationBump virtual; in MS_Wipeout it may relaunch the
 * air predictor, flags the handler's WipeoutControl (IsNewImpact = 1, LatestImpact = mVelocity) and stops; in the air
 * it relaunches the air predictor.
 *
 * It then compares the contact direction with the rider's axes (RiderRoot rows 0-2) and, from the dominant axis, the
 * normal speed and channel 2's animation category, picks a wipeout hit animation (kAID_WH_GrndFromLeft2RollRight ..
 * kAID_WH_NB_LandOnFace2FwdFaceDown, kAID_Invalid for none; random variants by AIrand) for cRider_flagEventWipeout;
 * when none applies it bumps (cRider_doBump).
 *
 * @param info  the collide info: contact position (Pos), direction, normal (Reflect) and normal speed (Vel)
 * @param id  the surface type (On Tour eSurfaceType surf), or eST_Undefined
 */
void cRider::reactToCollision(tCollideInfo* info, int id)
{
    if (cRider_getControlState_5D98(this) == CS_Reset)
        return;
    mImpactAccum += 1.0f - MaxOf(Vec4Dot(info->Reflect, mImpulse), 0.0f);
    mImpulse = info->Reflect;
    if (id != eST_Undefined) {
        if (SSXApp_5D98->matList->getMat(id)->fatal != 0) {
            cRider_checkForReset(this, 0, 1);
            return;
        }
    }
    vibrationBump(info->Vel);
    cBeing* being = this;
    if (getMotionState() == MS_Wipeout) {
        if (mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Air) {
            t4Vector* pos = being->getPosition();
            t4Vector* vel = being->getVelocity();
            mAirPredictor->startLaunchIntoAir(*pos, *vel, TerminalVelocity);
        }
        cRiderHandler* handler = mRiderHandler;
        handler->IsNewImpact = 1;
        handler->LatestImpact = mVelocity;
        return;
    }
    if (getMotionState() == MS_Air) {
        t4Vector* pos = being->getPosition();
        t4Vector* vel = being->getVelocity();
        mAirPredictor->startLaunchIntoAir(*pos, *vel, TerminalVelocity);
    }
    float sideDot = Vec4Dot(Get_5D98((char*)&RiderRoot), info->Reflect);
    float frontDot = Vec4Dot(Get_5D98((char*)&RiderRoot.row[1]), info->Reflect);
    float upDot = Vec4Dot(Get_5D98((char*)&RiderRoot.row[2]), info->Reflect);
    t4Vector origin = Get_5D98((char*)&RiderRoot.row[3]);
    t4Vector rel = Vec4Sub(info->Pos, origin);
    float contactHeight = Vec4Dot(rel, Get_5D98((char*)&RiderRoot.row[2]));
    int cur = cRiderAnimBase_getCurrentAnimCategory(mRiderAnim, 2);
    int anim = kAID_Invalid;
    if (cRider_getControlState_5D98(this) != CS_Handplant) {
        if (getMotionState() == MS_Air && info->Reflect.z > 0.800000011920929f) {
            if (cur == kANCAT_Uber || cur == kANCAT_UberGrind) {
                anim = kAID_WH_NB_LandOnFace2FwdFaceDown;
            } else if (AbsF(frontDot) > AbsF(sideDot) && AbsF(frontDot) > AbsF(upDot)) {
                anim = frontDot < 0.0f ? kAID_WH_LandOnFace2FwdFaceDown : kAID_WH_LandOnBack2FwdFaceUp;
            } else if (AbsF(upDot) > AbsF(sideDot) && AbsF(upDot) > AbsF(frontDot)) {
                if (upDot < 0.0f)
                    anim = kAID_WH_LandOnHead2RollFwd;
                else if (cur == kANCAT_Grab || cur == kANCAT_Tweak)
                    anim = kAID_WH_LandOnFeet2CartFwd;
            } else {
                anim = sideDot < 0.0f ? kAID_WH_LandOnRight2RollRight : kAID_WH_LandOnLeft2RollLeft;
            }
        } else if (getMotionState() == MS_Air) {
            if (AbsF(frontDot) > AbsF(sideDot) && AbsF(frontDot) > AbsF(upDot)) {
                float minSpeed = 416.5320129394531f;
                if (minSpeed < info->Vel) {
                    if (frontDot < 0.0f) {
                        float len = Vec4Length(mVelocity);
                        if (contactHeight < 60.0f && len > kHighSpeedCollideThresh) {
                            anim = kAID_WH_AirFromFrontLow2CartFwd;
                        } else {
                            unsigned int k;
                            if (len > kHighSpeedCollideThresh)
                                k = (unsigned int)AIrand() % 6;
                            else
                                k = (unsigned int)AIrand() % 3;
                            if (k == 0)
                                anim = kAID_WH_AirFromFront2FwdFaceUp;
                            else if (k == 1)
                                anim = kAID_WH_AirFromFront2BwdFaceUp;
                            else if (k == 2)
                                anim = kAID_WH_AirFromFront2BwdFaceDown;
                            else if (k == 3)
                                anim = kAID_WH_AirFromFront2CartBwd;
                            else
                                anim = kAID_WH_AirFromFront2RollBwd;
                        }
                    } else {
                        anim = (AIrand() & 1) == 0 ? kAID_WH_AirFromBack2RollFwd : kAID_WH_AirFromBack2FwdFaceDown;
                    }
                }
            } else if (AbsF(upDot) > AbsF(sideDot) && AbsF(upDot) > AbsF(frontDot)) {
                if (upDot < 0.0f)
                    anim = kAID_WH_LandOnHead2RollFwd;
                else if (cur >= kANCAT_Grab && cur <= kANCAT_UberGrind)
                    anim = kAID_WH_LandOnFeet2CartFwd;
            } else {
                float minSpeed = 833.337646484375f;
                if (minSpeed < info->Vel)
                    anim = sideDot < 0.0f ? kAID_WH_AirFromRight2RollLeft : kAID_WH_AirFromLeft2RollRight;
            }
            if (anim != kAID_Invalid && (cur == kANCAT_Uber || cur == kANCAT_UberGrind))
                anim = kAID_WH_NB_LandOnFace2FwdFaceDown;
        } else {
            float k = Clamp_5D98(Get_5D98((char*)&mMatrix.row[2]).z + 1.0f - AbsF(info->Reflect.z),
                                 0.20000000298023224f, 1.399999976158142f);
            if (AbsF(frontDot) > AbsF(sideDot) && AbsF(frontDot) > AbsF(upDot)) {
                if (info->Vel > k * 1388.880859375f) {
                    if (frontDot < 0.0f) {
                        float len = Vec4Length(mVelocity);
                        if (contactHeight < 60.0f && len > kHighSpeedCollideThresh) {
                            anim = kAID_WH_GrndFromFrontLow2CartFwd;
                        } else {
                            unsigned int n;
                            if (len > kHighSpeedCollideThresh)
                                n = (unsigned int)AIrand() % 6;
                            else
                                n = (unsigned int)AIrand() % 3;
                            if (n == 0)
                                anim = kAID_WH_GrndFromFront2FwdFaceUp;
                            else if (n == 1)
                                anim = kAID_WH_GrndFromFront2BwdFaceUp;
                            else if (n == 2)
                                anim = kAID_WH_GrndFromFront2BwdFaceDown;
                            else if (n == 3)
                                anim = kAID_WH_GrndFromFront2CartBwd;
                            else
                                anim = kAID_WH_GrndFromFront2RollBwd;
                        }
                    } else {
                        anim = (AIrand() & 1) == 0 ? kAID_WH_GrndFromBack2RollFwd : kAID_WH_GrndFromBack2FwdFaceDown;
                    }
                }
            } else if (AbsF(upDot) > AbsF(sideDot) && AbsF(upDot) > AbsF(frontDot)) {
            } else if (info->Vel > k * 2083.227294921875f) {
                anim = sideDot < 0.0f ? kAID_WH_GrndFromRight2RollLeft : kAID_WH_GrndFromLeft2RollRight;
            }
        }
    }
    if (anim != kAID_Invalid)
        cRider_flagEventWipeout(this, anim, 0, id, info);
    else
        doBump(info, 1);
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", cRider_moveFromCollision);
#ifdef SKIP_ASM
extern "C" void cRiderSphereTree_ApplyOffset(void* p, const t4Vector* d);

/**
 * Moves the rider by an offset out of a collision.
 *
 * Adds @p offset to the vectors at +0x110, +0x9D0, +0x400 and +0x410 and to the sphere tree (+0xAA0,
 * cRiderSphereTree_ApplyOffset).
 *
 * @param offset  the offset
 */
void cRider::moveFromCollision(const t4Vector* offset)
{
    Vec4AddInPlaceSplitNoReorder(mPosition, *offset);
    Vec4AddInPlaceSplitNoReorder(mModelOffset, *offset);
    cRiderSphereTree_ApplyOffset(mSphereTree, offset);
    Vec4AddInPlaceSplitNoReorder(mBoundsMin, *offset);
    Vec4AddInPlaceSplitNoReorder(mBoundsMax, *offset);
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", cRider_turnFromCollision);
#ifdef SKIP_ASM
// A t4Vector with constructors (no fields of its own, so a t4Vector can be used as one); the 4-float constructor
// stores w first, as retail's axis-angle quaternion temporary does.
struct t4VectorInitW : t4Vector {
    t4VectorInitW() {}
    t4VectorInitW(float ax, float ay, float az, float aw) { w = aw; x = ax; y = ay; z = az; }
};

extern "C" void fSinCos(float* s, float* c, float angle);
extern "C" float func_0031C228(float);

// PORT: PS2-only VU0 inline asm (cross product, w = 0).
static inline t4VectorInitW Cross_65B0(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorInitW r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vsub.w    $vf6, $vf6, $vf6\n"
        "sqc2      $vf6, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorInitW r;
    r.x = a.y * b.z - b.y * a.z;
    r.y = a.z * b.x - b.z * a.x;
    r.z = a.x * b.y - b.x * a.y;
    r.w = 0.0f;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (normalize via rsqrt).
static inline t4VectorInitW Norm_65B0(const t4VectorInitW& v)
{
#if EE_INLINE_ASM
    t4VectorInitW r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vrsqrt    Q, $vf0w, $vf4x\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf3, Q\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(v)
        : "memory");
    return r;
#else
    t4VectorInitW r;
    float inv = 1.0f / __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline t4VectorInitW QuatMul_65B0(const t4VectorInitW& a, const t4VectorInitW& b)
{
#if EE_INLINE_ASM
    t4VectorInitW r;
    __asm__(
        "lqc2       $vf4, %1\n"
        "lqc2       $vf5, %2\n"
        "vmul.xyzw  $vf7, $vf4, $vf5\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vmulaw.xyz ACC, $vf4, $vf5w\n"
        "vmaddaw.xyz ACC, $vf5, $vf4w\n"
        "vsubax.w   ACC, $vf7, $vf7x\n"
        "vmsubay.w  ACC, $vf0, $vf7y\n"
        "vmsubz.w   $vf8, $vf0, $vf7z\n"
        "vmaddw.xyz $vf8, $vf6, $vf0w\n"
        "sqc2       $vf8, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
#else
    t4VectorInitW r;
    r.x = a.x * b.w + b.x * a.w + (a.y * b.z - b.y * a.z);
    r.y = a.y * b.w + b.y * a.w + (a.z * b.x - b.z * a.x);
    r.z = a.z * b.w + b.z * a.w + (a.x * b.y - b.x * a.y);
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline float Atan2_65B0(float y, float x)
{
    if (x == 0.0f) {
        if (y == 0.0f)
            return y;
        if (y >= 0.0f)
            return 1.5707963705062866f;
        return -1.5707963705062866f;
    }
    float r = func_0031C228(y / x);
    if (x < 0.0f) {
        if (y > 0.0f)
            r += 3.1415927410125732f;
        else
            r -= 3.1415927410125732f;
    }
    return r;
}

static inline float Clamp_65B0(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

static inline t4VectorInitW AxisAngle_65B0(const t4VectorInitW& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    return t4VectorInitW(s * axis.x, s * axis.y, s * axis.z, c);
}

static inline t4VectorInitW Up_65B0(cRider* self) { return *(t4VectorInitW*)&self->mMatrix.row[2]; }
static inline t4VectorInitW Fwd_65B0(cRider* self) { return *(t4VectorInitW*)&self->mMatrix.row[1]; }

static inline void Rotate_65B0(cRider* self, const t4VectorInitW& axis, float angle)
{
    *(t4VectorInitW*)&self->mRotation = QuatMul_65B0(*(t4VectorInitW*)&self->mRotation, AxisAngle_65B0(axis, angle));
}

/**
 * Turns the rider away from a surface it hit.
 *
 * n is the normalized cross product of the up axis (mMatrix row 2) and the hit normal (@p hitInfo Inorm), and the
 * in-plane direction is up x n. The angle is atan2 of the forward axis (mMatrix row 1) against n and the in-plane
 * direction. A positive angle below 110 degrees (1.9198622 rad) gives a turn of min(110 degrees - angle, 20 degrees),
 * mirrored for negative angles; the orientation quaternion (mRotation) is then rotated about the up axis by minus that
 * turn.
 *
 * @param hitInfo  the hit
 */
void cRider::turnFromCollision(tIntersectInfo* hitInfo)
{
    t4VectorInitW n = Norm_65B0(Cross_65B0(Up_65B0(this), hitInfo->Inorm));
    t4VectorInitW inPlaneDir = Cross_65B0(Up_65B0(this), n);
    float x = Vec4Dot(Fwd_65B0(this), inPlaneDir);
    float y = Vec4Dot(Fwd_65B0(this), n);
    float angle = Atan2_65B0(y, x);
    float lim = 1.9198623895645142f;
    float step = 0.349065899848938f;
    float turnAngle;
    if (angle > 0.0f)
        turnAngle = Clamp_65B0(lim - angle, 0.0f, step);
    else
        turnAngle = Clamp_65B0(-lim - angle, -step, 0.0f);
    if (turnAngle != 0.0f) {
        Rotate_65B0(this, Up_65B0(this), -turnAngle);
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", cRider_updateCollideInfo);
#ifdef SKIP_ASM
extern "C" void cRiderSphereTree_Update1(cRiderSphereTree*);

/**
 * Refreshes the rider's collision sphere tree.
 *
 * Calls cRiderSphereTree_Update1 on mSphereTree (+0xAA0), the sphere tree the object collision queries use (On Tour:
 * cRiderSphereTree::Update). Callers: cRider_updateSkeleton, cRiderHandler_readFromReplayFrame and
 * cRider_DoInSeqAnimUpdate.
 *
 */
void cRider::updateCollideInfo()
{
    cRiderSphereTree_Update1(mSphereTree);
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", cRider_checkRailBoardCollisions);
#ifdef SKIP_ASM
// Rider touches down: kill the velocity into the ground, classify the landing from the board's
// orientation against the ground normal (state at 0x328), and start the landing reaction.
int cRider_getControlState_57B8(void*) __asm__("cRider_getControlState__FPv");
int cRider_getMotionState(void*);
// PORT: the project names these __FPv (one param); callers pass a state too.
void cRider_setControlState_57B8(void* self, int v) __asm__("cRider_setControlState__FPv");
void cRider_setMotionState_6848(void* self, int v) __asm__("cRider_setMotionState__FPv");
extern "C" float func_0031C228(float);
extern "C" void fSinCos(float* s, float* c, float angle);
extern "C" void cRiderAnimBase_play(void*, int, int, float);
extern "C" void cRiderAnimBase_changeHeadingOffset(void* anim, float a);
extern "C" void cRider_rotateOrientation(cRider* self, const t4Vector& axis, float angle);
extern "C" void cRider_flagEventLand(void* rider, int a, int b, int c, void* hit, float speed);
extern "C" float cRiderMetrix_evLand(void* metrix, int a, int b, int c, int d);
extern "C" void cRider_flagEventBoostPowerUp(cRider* self, int a, float f);
extern "C" void cRider_doRailslideModeOrientation(cRider* self);
extern t4Vector t4vect_Origin_6848 __asm__("t4vect_Origin");

// The unit defines this later with its own vector type; bind it by asm label.
extern "C" int cRider_isRailLandSuccess_6848(cRider* self, tIntersectInfo* land) __asm__("cRider_isRailLandSuccess");

// A t4Vector with constructors (no fields of its own); the 4-float constructor stores x, y, z, w in order. Quaternion
// temporaries use t4VectorInitW (cRider_turnFromCollision's block), which stores w first.
struct t4VectorInit : t4Vector {
    t4VectorInit() {}
    t4VectorInit(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};

extern t4Vector t4vect_ZAxis_6848 __asm__("t4vect_ZAxis");


static inline float Atan2_6848(float y, float x)
{
    if (x == 0.0f) {
        if (y == 0.0f)
            return y;
        if (y >= 0.0f)
            return 1.5707963705062866f;
        return -1.5707963705062866f;
    }
    float a = func_0031C228(y / x);
    if (x < 0.0f) {
        if (y > 0.0f)
            a += 3.1415927410125732f;
        else
            a -= 3.1415927410125732f;
    }
    return a;
}

static inline t4Vector GetUp_6848(cRider* rider)
{
    return rider->mMatrix.row[2];
}

static inline float AtLeast_6848(float x, float lo)
{
    return x <= lo ? lo : x;
}

static inline float AtMost_6848(float x, float hi)
{
    return x <= hi ? x : hi;
}

static inline t4VectorInit Side_6848(const sAnimModelBone* animModelBone)
{
    return t4VectorInit(
        1.0f - 2.0f * (animModelBone->rot.y * animModelBone->rot.y + animModelBone->rot.z * animModelBone->rot.z),
                   2.0f * (animModelBone->rot.x * animModelBone->rot.y + animModelBone->rot.w * animModelBone->rot.z),
                   2.0f * (animModelBone->rot.x * animModelBone->rot.z - animModelBone->rot.w * animModelBone->rot.y),
                   0.0f);
}

static inline t4VectorInit Front_6848(const sAnimModelBone* animModelBone)
{
    return t4VectorInit(
        2.0f * (animModelBone->rot.y * animModelBone->rot.x - animModelBone->rot.w * animModelBone->rot.z),
                   1.0f - 2.0f * (animModelBone->rot.z * animModelBone->rot.z + animModelBone->rot.x * animModelBone->rot.x),
                   2.0f * (animModelBone->rot.y * animModelBone->rot.z + animModelBone->rot.w * animModelBone->rot.x),
                   0.0f);
}

static inline t4VectorInit Up_6848(const sAnimModelBone* animModelBone)
{
    return t4VectorInit(
        2.0f * (animModelBone->rot.z * animModelBone->rot.x + animModelBone->rot.w * animModelBone->rot.y),
                   2.0f * (animModelBone->rot.z * animModelBone->rot.y - animModelBone->rot.w * animModelBone->rot.x),
                   1.0f - 2.0f * (animModelBone->rot.x * animModelBone->rot.x + animModelBone->rot.y * animModelBone->rot.y),
                   0.0f);
}

static inline t4VectorInitW AxisAngle_6848(const t4Vector& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    return t4VectorInitW(s * axis.x, s * axis.y, s * axis.z, c);
}

#define RAIL_STYLE(r) ((r)->RailslideMode)
#define PRESS_TYPE(r) ((r)->PressMode)

/**
 * Checks for the board touching a rail and, on contact, puts the rider into the railslide motion.
 *
 * cRider_isRailLandSuccess finds the contact. The velocity is turned along its direction at the along-rail speed, at
 * least 20 km/h and at most the old speed, with z cut to a tenth; the hit object's handler gets the opposite change
 * (applyForce). RailslideMode (kRSM_Riding .. kRSM_BS) comes from the control state and the board root bone's angle to
 * the rail. The trick is then awarded (cRider_flagEventLand from the air, else the score commit fed to
 * cRider_flagEventBoostPowerUp()) and MS_Railslide set. From cruise, natural air, spin or handplant the rider starts
 * the board-press (press landing) or railslide control; otherwise a style change away from kRSM_FS or kRSM_BS turns the
 * rider back by 90 degrees.
 *
 * @return true when the rider touched a rail, otherwise false
 */
bool cRider::checkRailBoardCollisions()
{
    tIntersectInfo land;
    if (!cRider_isRailLandSuccess_6848(this, &land))
        return false;
    float vn = Vec4Dot(mVelocity, land.Inorm);
    if (vn < 0.0f) {
        vn = -vn;
        Vec4ScaleInPlace(land.Inorm, -1.0f);
    }
    vn = AtLeast_6848(vn, 555.5555419921875f);
    float imp = AtMost_6848(Vec4Length(mVelocity), vn);
    t4Vector dv = mVelocity;
    mVelocity = Vec4Scale(land.Inorm, imp);
    mVelocity.z = mVelocity.z * 0.10000000149011612f;
    dv = Vec4Sub(mVelocity, dv);
    if (land.Inst != 0) {
        cInstanceNode* landInst = land.Inst->m_pActiveNode;
        if (landInst != 0) {
            landInst->applyForce(land, Vec4Scale(dv, -1.0f));
        }
    }
    sAnimModelBone* bone = &mAnimModel->bones[mBoneBoardRoot];
    t4VectorInit side = Side_6848(bone);
    t4VectorInit up = Up_6848(bone);
    float sideDot = Vec4Dot(side, land.Inorm);
    float upDot = Vec4Dot(up, land.Inorm);
    float angle = Atan2_6848(upDot, sideDot);
    int prev = RAIL_STYLE(this);
    if (cRider_getControlState_57B8(this) == CS_BoardPress) {
        if (IsRidingFakie == 0)
            RAIL_STYLE(this) = kRSM_Riding;
        else
            RAIL_STYLE(this) = kRSM_Fakie;
    } else if (PRESS_TYPE(this) != 0) {
        if (AbsF(angle) > 1.5707964897155762f)
            RAIL_STYLE(this) = kRSM_Fakie;
        else
            RAIL_STYLE(this) = kRSM_Riding;
    } else if (cRider_getControlState_57B8(this) == CS_UberGrind) {
        RAIL_STYLE(this) = kRSM_FS;
    } else {
        t4VectorInit front = Front_6848(bone);
        if (front.z < 0.0f) {
            if (upDot < 0.0f)
                RAIL_STYLE(this) = kRSM_BS;
            else
                RAIL_STYLE(this) = kRSM_FS;
        } else if (AbsF(angle) > 2.6179940700531006f) {
            RAIL_STYLE(this) = kRSM_Fakie;
        } else if (AbsF(angle) < 0.523598849773407f) {
            RAIL_STYLE(this) = kRSM_Riding;
        } else if (angle < -0.523598849773407f) {
            RAIL_STYLE(this) = kRSM_BS;
        } else {
            RAIL_STYLE(this) = kRSM_FS;
        }
    }
    mSurfaceType = land.Stype;
    if (getMotionState() == MS_Air) {
        cRider_flagEventLand(this, 0, RAIL_STYLE(this), PRESS_TYPE(this), &land, imp);
    } else {
        cRider_flagEventBoostPowerUp(this, 1, cRiderMetrix_evLand(mMetrix, IsRidingFakie != IsGoofyStance, 0,
                RAIL_STYLE(this), PRESS_TYPE(this)));
    }
    gSSXAudio->mRailType = land.Stype;
    cRider_setMotionState_6848(this, MS_Railslide);
    int st = cRider_getControlState_57B8(this);
    if (st == CS_Cruise || cRider_getControlState_57B8(this) == CS_NaturalAir
        || cRider_getControlState_57B8(this) == CS_Spin
        || cRider_getControlState_57B8(this) == CS_Handplant) {
        int fall = 0;
        if (cRider_getControlState_57B8(this) == CS_Spin || cRider_getControlState_57B8(this) == CS_NaturalAir)
            fall = 1;
        cRider_setControlState_57B8(this, CS_Void);
        cRider_doRailslideModeOrientation(this);
        int kind = PRESS_TYPE(this);
        if (kind != 0) {
            if (kind == kPM_Nose)
                cRiderAnimBase_play(mRiderAnim, kAID_NoseLand, 0, -1.0f);
            else
                cRiderAnimBase_play(mRiderAnim, kAID_TailLand, 0, -1.0f);
            cRider_setControlState_57B8(this, CS_BoardPress);
        } else {
            mRiderHandler->playGainFocusAnim(fall);
            cRider_setControlState_57B8(this, CS_Railslide);
        }
    } else if (prev != RAIL_STYLE(this)) {
        if (prev == kRSM_FS) {
            cRider_rotateOrientation(this, GetUp_6848(this), 1.5707963705062866f);
            cRiderAnimBase_changeHeadingOffset(mRiderAnim, 1.5707963705062866f);
            float yaw = 0.0f;
            cRiderAnim* riderAnim = mRiderAnim;
            riderAnim->OrientationOffset.P = t4vect_Origin_6848;
            riderAnim->OrientationOffset.Q = AxisAngle_6848(t4vect_ZAxis_6848, -yaw);
        } else if (prev == kRSM_BS) {
            cRider_rotateOrientation(this, GetUp_6848(this), -1.5707963705062866f);
            cRiderAnimBase_changeHeadingOffset(mRiderAnim, -1.5707963705062866f);
            float yaw = 0.0f;
            cRiderAnim* riderAnim = mRiderAnim;
            riderAnim->OrientationOffset.P = t4vect_Origin_6848;
            riderAnim->OrientationOffset.Q = AxisAngle_6848(t4vect_ZAxis_6848, -yaw);
        }
        cRider_doRailslideModeOrientation(this);
    }
    mRiderHandler->setCrookedAngle(&land.Inorm);
    return true;
}

#undef RAIL_STYLE
#undef PRESS_TYPE
#endif

//100%
INCLUDE_ASM("ai/ridercollide", cRider_checkRailBodyCollisions);
#ifdef SKIP_ASM
extern "C" int cRider_isRailLandSuccess_6F78(cRider* self, void* land) __asm__("cRider_isRailLandSuccess");
extern "C" int cOverlapList_splineIntersect_6F78(void*, t4Vector*, t4Vector*, int, float) __asm__("cOverlapList_splineIntersect");





static inline float Clamp_6F78(float x, float lo, float hi)
{
    if (lo <= x)
        return MinOf(x, hi);
    return lo;
}


static inline t4VectorInit Front_6F78(const sAnimModelBone* animModelBone)
{
    return t4VectorInit(
        2.0f * (animModelBone->rot.y * animModelBone->rot.x - animModelBone->rot.w * animModelBone->rot.z),
                    1.0f - 2.0f * (animModelBone->rot.z * animModelBone->rot.z + animModelBone->rot.x * animModelBone->rot.x),
                    2.0f * (animModelBone->rot.y * animModelBone->rot.z + animModelBone->rot.w * animModelBone->rot.x),
                    0.0f);
}

// Snaps the rider onto the rail found ahead of its current bone; returns true when it lands on it.
// PORT: the unit declares cRider_checkRailBodyCollisions as void(void*); it returns a bool.
/**
 * Pushes the rider's body off a rail it runs into without landing on it.
 *
 * Not in MS_Railslide. Looks for a rail spline within 300 of the hip bone (cOverlapList_splineIntersect on
 * mOverlapList); rails behind the motion, more than 50 off the hips' forward line, or that the board can land on
 * (cRider_isRailLandSuccess, isRailLandSuccess) are ignored. For a body hit it notifies the rail's handler
 * (updateIntersectInfo), moves the rider out to 50 from the rail (cRider_moveFromCollision), pushes mVelocity away
 * along the contact normal by the closing speed + 55.6, reports the impulse (applyForce), on the ground turns the rider
 * (cRider_turnFromCollision, cRider_updateOrientationImplicit) and runs cRider_reactToCollision.
 *
 * The // note above the definition says it snaps the rider onto the rail, but a landable rail returns false here;
 * landing is cRider_checkRailBoardCollisions's job.
 *
 * @return true when the body was pushed off a rail, else false
 */
bool cRider::checkRailBodyCollisions()
{
    if (getMotionState() == MS_Railslide) {
        return false;
    }
    sAnimModelBone* animModelBone = &mAnimModel->bones[mBoneHips];
    const t4Vector& dir = Front_6F78(animModelBone);
    tIntersectInfo hit;
    if (!cOverlapList_splineIntersect_6F78(mOverlapList, &animModelBone->pos, &hit.Ipos, 1, 300.0f)) {
        return false;
    }
    float speed = Vec4Length(mVelocity);
    if (speed > 0.0010000000474974513f) {
        float back = Vec4Dot(Vec4Sub(hit.Ipos, animModelBone->pos), mVelocity);
        if (back < speed * -0.20000000298023224f) {
            return false;
        }
    }
    float along = Clamp_6F78(Vec4Dot(dir, Vec4Sub(hit.Ipos, animModelBone->pos)), -50.0f, 50.0f);
    t4Vector delta = Vec4Sub(Vec4Add(animModelBone->pos, Vec4Scale(dir, along)), hit.Ipos);
    if (Vec4Length(delta) > 50.0f) {
        return false;
    }
    tIntersectInfo land;
    if (cRider_isRailLandSuccess_6F78(this, &land)) {
        return false;
    }
    float vn = Vec4Dot(mVelocity, hit.Inorm);
    if (vn < 0.0f) {
        vn = -vn;
        Vec4ScaleInPlace(hit.Inorm, -1.0f);
    }
    if (hit.Inst != 0) {
        cInstanceNode* handler = hit.Inst->m_pActiveNode;
        if (handler != 0) {
            handler->updateIntersectInfo(hit);
        }
    }
    tCollideInfo info;
    info.Pos = hit.Ipos;
    info.Direct = Vec4Normalize(mVelocity);
    info.Vel = vn;
    t4Vector off = Vec4Sub(animModelBone->pos, hit.Ipos);
    Vec4SubInPlaceSetReorder(off, Vec4Scale(hit.Inorm, Vec4Dot(off, hit.Inorm)));
    if (cRider_isGroundNormalValid(this)) {
        Vec4SubInPlaceSetReorder(off, Vec4Scale(mGroundNormal, Vec4Dot(off, mGroundNormal)));
    }
    float offLen = Vec4Length(off);
    if (offLen < 0.0010000000474974513f) {
        off = hit.Inorm;
    } else {
        Vec4DivInPlace(off, offLen);
    }
    info.Reflect = off;
    float clearance = Vec4Dot(delta, off);
    if (clearance < 50.0f) {
        cRider_moveFromCollision(this, Vec4Scale(off, 50.0f - clearance));
    }
    t4Vector oldVel = mVelocity;
    float push = MaxOf(Vec4Dot(off, Vec4Sub(hit.Ivel, mVelocity)), 0.0f) + 55.55555725097656f;
    Vec4AddInPlace(mVelocity, Vec4Scale(off, push));
    t4Vector imp = Vec4Scale(Vec4Sub(oldVel, mVelocity), (float)SSXApp->TimerHz);
    if (hit.Inst != 0) {
        cInstanceNode* handler = hit.Inst->m_pActiveNode;
        if (handler != 0) {
            handler->applyForce(hit, imp);
        }
    }
    if (getMotionState() == MS_Ground) {
        hit.Inorm = off;
        cRider_turnFromCollision(this, &hit);
        cRider_updateOrientationImplicit(this);
    }
    cRider_reactToCollision(this, &info, hit.Stype);
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", cRider_checkHandplantCollisions);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// 16-byte vector with inline constructors (a non-POD sibling of t4Vector, as in ai/ai); stores x, y, z, w.
struct sVec4 : t4Vector
{
    sVec4() {}
    sVec4(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
} __attribute__((aligned(16)));

// PORT: PS2-only VU0 inline asm (vector subtract; sVec4 operands).
static inline sVec4 SubV(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    sVec4 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
#else
    sVec4 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline float Clamp(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

// PORT: PS2-only VU0 inline asm (vector divided by scalar; sVec4 operands).
static inline sVec4 DivV(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    sVec4 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "qmtc2.ni  %1, $vf3\n"
        "vdiv      Q, $vf0w, $vf3x\n"
        "lqc2      $vf4, %2\n"
        "vwaitq\n"
        "vmulq.xyzw $vf4, $vf4, Q\n"
        "sqc2      $vf4, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s));
    return r;
#else
    sVec4 r;
    float inv = 1.0f / s;
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

int cRider_getMotionState(void*);

// PORT: the project names this cRider_setControlState__FPv (one param); callers pass a state too.
void cRider_setControlState_2(void* self, int v) __asm__("cRider_setControlState__FPv");

extern "C" int cRiderAnimBase_getCurrentAnimCategory(void*, int);

// PORT: the project names these __FPv (one param); callers pass a state too.
void cRider_setMotionState_7578(void* self, int v) __asm__("cRider_setMotionState__FPv");


extern "C" void cCheatFX_setCheatInput(void*, int);
extern "C" int cOverlapList_splineIntersect_7578(void*, sVec4*, tIntersectInfo*, int, float) __asm__("cOverlapList_splineIntersect");

// PORT: PS2-only VU0 inline asm (vector times scalar, sVec4 operands).
static inline sVec4 ScaleV_7578(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    sVec4 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s));
    return r;
#else
    sVec4 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector add, sVec4 operands; "memory" clobber).
static inline sVec4 AddV_7578(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    sVec4 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sVec4 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline float Max_7578(float a, float b)
{
    return MaxOf(a, b);
}

static inline sVec4 Up_7578(cRider* self) { return *(sVec4*)&self->RiderRoot.row[2]; }
static inline sVec4 Front_7578(cRider* self) { return *(sVec4*)&self->mMatrix.row[1]; }

// Speeds are written in km/h and converted to game units (m/s).
static inline float Kph_7578(float kph) { return kph / 3.6f; }
/**
 * Starts a handplant when the rider reaches a near-vertical rail surface ahead.
 *
 * Sends cheat input 2 (cCheatFX_setCheatInput on the handler's +0xD20). In the air (MS_Air) it gives up when falling
 * faster than 2000 km/h, upside down, or in channel 2 animation categories kANCAT_Grab .. kANCAT_Uber. It probes 300
 * ahead along the velocity (the front axis below 100 km/h) for a spline (cOverlapList_splineIntersect, type 2); the hit
 * must be within 300, steep (|normal.z| <= 0.9) and ahead of the motion. Then CS_Void, cHandplantMotion_init and
 * cHandplantControl_init (cHandplantControl init) with clamp(5000 km/h / max(speed, 1000 km/h), 0.5, 1.5) / 2,
 * CS_Handplant and cRider_setMotionState(MS_Handplant).
 *
 * Callers pass a second bool (On Tour isTransThrough); this version takes and reads only the rider.
 *
 * @return true when a handplant started, else false
 */
bool cRider::checkHandplantCollisions()
{
    mRiderHandler->setCheatInput(2);
    if (getMotionState() == MS_Air) {
        if (mVelocity.z < Kph_7578(-2000.0f))
            return false;
        if (Up_7578(this).z < 0.0f)
            return false;
        if ((unsigned int)(cRiderAnimBase_getCurrentAnimCategory(mRiderAnim, 2) - 18) < 3)
            return false;
    }
    float spd = Vec4Length(mVelocity);
    sVec4 dir;
    tIntersectInfo hit;
    if (spd > Kph_7578(100.0f))
        dir = DivV(mVelocity, spd);
    else
        dir = Front_7578(this);
    sVec4 probePos = AddV_7578(mPosition, ScaleV_7578(dir, 300.0f));
    if (!cOverlapList_splineIntersect_7578(mOverlapList, &probePos, &hit, 2, 300.0f))
        return false;
    if (AbsF(hit.Inorm.z) > 0.8999999761581421f)
        return false;
    sVec4 toHit = SubV(hit.Ipos, probePos);
    if (Vec4Length(toHit) > 300.0f)
        return false;
    toHit = SubV(hit.Ipos, mPosition);
    if (Vec4Dot(mVelocity, toHit) < 0.0f)
        return false;
    spd = Max_7578(spd, Kph_7578(1000.0f));
    float speedRatio = Clamp(Kph_7578(5000.0f) / spd, 0.5f, 1.5f);
    float enterSec = speedRatio * 0.5f;
    if (Vec4Dot(hit.Inorm, mVelocity) < 0.0f)
        Vec4ScaleInPlace(hit.Inorm, -1.0f);
    cRider_setControlState_2(((char*)this), CS_Void);
    mRiderHandler->cHandplantMotion::init(enterSec, &hit);
    mRiderHandler->cHandplantControl::init(enterSec, &hit, mRiderHandler->IsToeside);
    cRider_setControlState_2(((char*)this), CS_Handplant);
    cRider_setMotionState_7578(((char*)this), MS_Handplant);
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", cRider_checkOpponentCollisions);
#ifdef SKIP_ASM
extern "C" int tEventFlags_isSet1(void*, int);
// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4Vector Scale_7888(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s));
    return r;
#else
    t4Vector r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}
extern "C" cAnimSequence* cRiderAnimBase_getCurrentAnimSequence(void*, int);
extern "C" int AITick();
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_C258(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cRider_moveFromCollision_m2537(void* rider, const t4Vector& v) __asm__("cRider_moveFromCollision");
// Rider-rider collisions: for every other active rider, push the two apart when their sphere trees touch
// (and exchange momentum along the contact), then shove the other rider when this one runs into it.

extern "C" float cRider_getMass(cRider* self);
extern "C" int cRiderSphereTree_IsRiderCollision(void* a, void* b, t4Vector* dir, t4Vector* pos);
extern "C" float cBEStatInterface_getStrikingAttrib(void* iface, int index, int column);
extern "C" void cRider_doOpponentCollision_7888(cRider* self, cRider* other, t4Vector* n, int flag, float speed) __asm__("cRider_doOpponentCollision");

// Vector times scalar.
static inline t4Vector operator*(const t4Vector& v, float s) { return Scale_7888(v, s); }

/**
 * Handles this rider's contacts with the other riders: pushes overlapping bodies apart and lands shoves.
 *
 * Once per tick per pair, overlapping sphere trees (cRiderSphereTree_IsRiderCollision) push both riders 0.55 of the
 * contact vector apart along their ground planes and, at most every 3 ticks, exchange momentum along the contact
 * (cRider_doOpponentCollision). While this rider's channel-1 animation (kANCAT_Punch) is in its hit window, a rider
 * within 150 in front of PunchVect that is not blocking (kANCAT_Block) is shoved with a strength from the collision
 * stat and PunchStrength, at most every 3 ticks per pair. Actors (mIsActor) are skipped.
 */
void cRider::checkOpponentCollisions()
{
    int busy = 0;
    float mass = cRider_getMass(this);
    if (cRiderAnimBase_getCurrentAnimCategory(mRiderAnim, 1) != kANCAT_Punch ||
        tEventFlags_isSet1(&cRiderAnimBase_getCurrentAnimSequence(mRiderAnim, 1)->Events, 1) ||
        !tEventFlags_isSet1(&cRiderAnimBase_getCurrentAnimSequence(mRiderAnim, 1)->Events, 0))
        busy = 1;
    for (int i = 0; i < 6; i++) {
        if (!mRelations[i].mValid)
            continue;
        cRider* other = SSXApp->Game->AI->Riders[i];
        if (other->mIsActor != 0)
            continue;
        if (PC_HOOK_HANDLED(net_contact_off, this, other)) // PC: online, a ghosted pair (pc/net/format.cpp)
            continue;
        sRiderPair* orec = &other->mRelations[mAIIndex];
        if (orec->OverlapTick < AITick()) {
            sRiderPair* srec = &mRelations[other->mAIIndex];
            srec->OverlapTick = AITick();
            orec->OverlapTick = AITick();
            t4Vector dir;
            t4Vector pos;
            if (cRiderSphereTree_IsRiderCollision(mSphereTree, other->mSphereTree, &dir, &pos)) {
                float omass = cRider_getMass(other);
                t4Vector selfPush = dir * -0.550000011920929f;
                t4Vector otherPush = dir * 0.550000011920929f;
                if (cRider_isGroundNormalValid(this))
                    Vec4SubInPlaceSplitNoClobberNoReorder(selfPush,
                                                          Scale_7888(mGroundNormal, Vec4Dot(selfPush, mGroundNormal)));
                if (cRider_isGroundNormalValid(other))
                    Vec4SubInPlaceSplitNoClobberNoReorder(otherPush,
                                                          Scale_7888(other->mGroundNormal,
                                                                     Vec4Dot(otherPush, other->mGroundNormal)));
                cRider_moveFromCollision_m2537(this, selfPush);
                cRider_moveFromCollision_m2537(other, otherPush);
                if (srec->CollideTick < AITick() - 3) {
                    t4Vector n = Vec4Normalize(dir);
                    float impulse = (Vec4Dot(other->mVelocity, n) - Vec4Dot(mVelocity, n)) / (mass + omass);
                    cRider_doOpponentCollision_7888(this, other, &n, 0, omass * impulse);
                    cRider_doOpponentCollision_7888(other, this, &n, 0, -mass * impulse);
                    srec->CollideTick = AITick();
                    orec->CollideTick = AITick();
                }
            }
        }
        if (busy)
            continue;
        if (orec->PunchTick >= AITick() - 3)
            continue;
        if (cRiderAnimBase_getCurrentAnimCategory(other->mRiderAnim, 1) == kANCAT_Block &&
            tEventFlags_isSet1(&cRiderAnimBase_getCurrentAnimSequence(other->mRiderAnim, 1)->Events, 0) &&
            !tEventFlags_isSet1(&cRiderAnimBase_getCurrentAnimSequence(other->mRiderAnim, 1)->Events, 1))
            continue;
        t4Vector toOther = Vec4SubNoClobber(other->mPosition, mPosition);
        float len = Vec4Length(toOther);
        if (len > 150.0f)
            continue;
        if (len < 0.001f)
            continue;
        t4Vector n = Vec4DivNoClobber(toOther, len);
        if (!(Vec4Dot(n, PunchVect) > 0.0f))
            continue;
        float attr = cBEStatInterface_getStrikingAttrib(cBE_getInterface_C258(cBE_getBE(), 3), mAIIndex, mStatsIndex);
        float spd = Vec4Length(mVelocity);
        float k = (attr * 3.0001144409179688f + 1.0f) * (PunchStrength + 0.5f) * 599.9739990234375f;
        if (0.001f < spd)
            n = Vec4AddNoClobber(Scale_7888(n, 0.5f), Scale_7888(mVelocity, 0.5f / spd));
        cRider_doOpponentCollision_7888(other, this, &n, 1, k);
        orec->PunchTick = AITick();
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", cRider_doOpponentCollision);
#ifdef SKIP_ASM

int cRider_getControlState_7E70(void*) __asm__("cRider_getControlState__FPv");
int cRider_getMotionState(void*);
int AIrand();
extern "C" int cRider_isGroundNormalValid(void*);
extern "C" void cRider_flagEventWipeout_7E70(char*, int, int, int, tCollideInfo*) __asm__("cRider_flagEventWipeout");
extern "C" void cRider_doBump_7E70(char*, tCollideInfo*, int) __asm__("cRider_doBump");
extern "C" void cRider_flagEventPunchKnockdown(void*, void*);
extern "C" void cRider_flagEventBumpKnockdown(void*, void*);
extern "C" void cRider_flagEventPunch(void*, void*);
extern "C" void cRider_flagEventBump(void*, void*);
extern float kHighSpeedCollideThresh_7E70 __asm__("kHighSpeedCollideThresh");

static inline float Clamp_7E70(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

static inline t4Vector Get_7E70(char* p) { return *(t4Vector*)p; }

/**
 * Applies a rider-vs-rider shove or punch to this rider and picks a bump or a knockdown.
 *
 * Ignored in CS_FinishLine. Adds @p n x clamp(@p speed, +-555.6) to mVelocity (flattened onto mGroundNormal when it is
 * valid); in the air it relaunches the air predictor and ignores a push along the up axis. No reaction follows in
 * MS_Wipeout, CS_Reset or below 40 speed.
 *
 * Above 599.97 it picks a knockdown animation (kAID_WH_Grnd*) from the push direction against the rider's axes for
 * cRider_flagEventWipeout (flagEventWipeout) and flags cRider_flagEventPunchKnockdown (punch knockdown) or
 * cRider_flagEventBumpKnockdown (bump knockdown); otherwise it bumps (cRider_doBump) and flags cRider_flagEventPunch
 * (punch) or cRider_flagEventBump (bump). Rules bit 5 (D_005308D0) sets the speed to exactly 599.97 and the test is
 * strict, so that rule turns every knockdown into a bump. Called by cRider_checkOpponentCollisions.
 *
 * @param other  the other rider
 * @param n  the unit push direction
 * @param flag  nonzero for a punch (On Tour isPunch), 0 for a collision
 * @param speed  the signed impulse along @p n (On Tour impulse)
 */
void cRider::doOpponentCollision(cRider* other, t4Vector* n, int flag, float speed)
{
    if (cRider_getControlState_7E70((char*)this) == CS_FinishLine)
        return;
    float absSpd = AbsF(speed);
    float lim = 555.5555419921875f;
    float clampedSpeed = Clamp_7E70(speed, -lim, lim);
    t4Vector imp = Vec4ScaleNoClobber(*n, clampedSpeed);
    if (cRider_isGroundNormalValid((char*)this)) {
        Vec4AddInPlaceSplitNoReorder(*(&mVelocity),
                                     Vec4SubNoClobber(imp, Vec4ScaleNoClobber(*(&mGroundNormal),
                                                                              Vec4Dot(imp, *(&mGroundNormal)))));
    } else {
        Vec4AddInPlaceSplitNoReorder(*(&mVelocity), imp);
        if (getMotionState() == MS_Air || (getMotionState() == MS_Wipeout
            && mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Air)) {
            t4Vector* pos = getPosition();
            mAirPredictor->startLaunchIntoAir(*pos, *getVelocity(), TerminalVelocity);
            if (Vec4Dot(*n, Get_7E70((char*)&mMatrix.row[2])) * clampedSpeed > 0.0f)
                absSpd = 0.0f;
        }
    }
    if (getMotionState() == MS_Wipeout)
        return;
    if (cRider_getControlState_7E70((char*)this) == CS_Reset)
        return;
    if (absSpd < 39.99532699584961f)
        return;
    float otherDist = mRelations[other->mAIIndex].mDistance;
    tCollideInfo info;
    info.Pos = Vec4AddNoClobber(*(&mPosition), Vec4ScaleNoClobber(*n, otherDist));
    info.Direct = Vec4Normalize(*(&mVelocity));
    info.Reflect = *n;
    info.Vel = clampedSpeed;
    if ((cBERules_mRules.MyRules.Flags >> 5) & 1)
        absSpd = 599.9739990234375f;
    if (absSpd > 599.9739990234375f) {
        float dz = Vec4Dot(Get_7E70((char*)&RiderRoot), *n);
        float dy = Vec4Dot(Get_7E70((char*)&RiderRoot.row[1]), *n);
        float dx = Vec4Dot(Get_7E70((char*)&RiderRoot.row[2]), *n);
        int anim;
        if (AbsF(dz) < AbsF(dy) && AbsF(dx) < AbsF(dy)) {
            if (dy < 0.0f) {
                unsigned int k;
                if (Vec4Length(*(&mVelocity)) > kHighSpeedCollideThresh_7E70)
                    k = (unsigned int)AIrand() % 6;
                else
                    k = (unsigned int)AIrand() % 3;
                if (k == 0)
                    anim = kAID_WH_GrndFromFront2FwdFaceUp;
                else if (k == 1)
                    anim = kAID_WH_GrndFromFront2BwdFaceUp;
                else if (k == 2)
                    anim = kAID_WH_GrndFromFront2BwdFaceDown;
                else if (k == 3)
                    anim = kAID_WH_GrndFromFront2CartBwd;
                else
                    anim = kAID_WH_GrndFromFront2RollBwd;
            } else {
                anim = (AIrand() & 1) == 0 ? kAID_WH_GrndFromBack2RollFwd : kAID_WH_GrndFromBack2FwdFaceDown;
            }
        } else if (AbsF(dz) < AbsF(dx) && AbsF(dy) < AbsF(dx)) {
            anim = kAID_WH_GrndFromBack2FwdFaceDown;
        } else if (dz < 0.0f) {
            anim = kAID_WH_GrndFromRight2RollLeft;
        } else {
            anim = kAID_WH_GrndFromLeft2RollRight;
        }
        cRider_flagEventWipeout_7E70(((char*)this), anim, flag, 0, &info);
        if (flag)
            cRider_flagEventPunchKnockdown(((char*)this), ((char*)other));
        else
            cRider_flagEventBumpKnockdown(((char*)this), ((char*)other));
    } else {
        cRider_doBump_7E70(((char*)this), &info, 0);
        if (flag)
            cRider_flagEventPunch(((char*)this), ((char*)other));
        else
            cRider_flagEventBump(((char*)this), ((char*)other));
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", cRider_doBump);
#ifdef SKIP_ASM

int cRider_getMotionState(void*);
int cRider_getControlState_8388(void*) __asm__("cRider_getControlState__FPv");
void cRider_setControlState_8388(void* self, int v) __asm__("cRider_setControlState__FPv");
int AIrand();
extern "C" void cBoardPressControl_forceExit(void*);
extern "C" void cRiderAnimBase_play(void*, int, int, float);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_SpeakBump(void*, void*, int);

static inline t4Vector Get_8388(char* p) { return *(t4Vector*)p; }

/**
 * Plays a stumble (bump) animation for a glancing collision.
 *
 * Only in MS_Ground or MS_Railslide, and only in CS_Cruise, CS_BoardPress (ended by cBoardPressControl_forceExit on the
 * handler's +0x1D0), CS_Prewind or CS_Railslide. A contact normal (info +0x20) along the front axis (+0x1B0) plays
 * kAID_BumpFromBehind or kAID_BumpFromFront. Sideways (side axis +0x1A0, mirrored when riding fakie, +0x320) a slow
 * contact (normal speed < 1111.1) at over 1388.9 speed off MS_Railslide adds a random number of half turns to mSpinRate
 * and plays kAID_BumpHardFromTS / kAID_BumpHardFromHS; otherwise kAID_BumpFromTS / kAID_BumpFromHS. With @p flag it
 * plays the bump sound (cSSXAudio_SpeakBump). Ends in CS_Bump.
 *
 * @param info  the collide info (contact normal at +0x20, normal speed at +0x30)
 * @param flag  nonzero to play the bump sound (On Tour isObject)
 */
void cRider::doBump(tCollideInfo* info, int flag)
{
    if (getMotionState() != MS_Ground && getMotionState() != MS_Railslide)
        return;
    if (cRider_getControlState_8388((char*)this) == CS_BoardPress) {
        mRiderHandler->forceExit();
    } else if (cRider_getControlState_8388((char*)this) != CS_Cruise
               && cRider_getControlState_8388((char*)this) != CS_Prewind
               && cRider_getControlState_8388((char*)this) != CS_Railslide) {
        return;
    }
    int played = 0;
    float frontDot = Vec4Dot(Get_8388((char*)&mMatrix.row[1]), ((const tCollideInfo*)info)->Reflect);
    if (frontDot > 0.7071067690849304f) {
        cRiderAnimBase_play(mRiderAnim, kAID_BumpFromBehind, 0, -1.0f);
    } else if (frontDot < -0.7071067690849304f) {
        cRiderAnimBase_play(mRiderAnim, kAID_BumpFromFront, 0, -1.0f);
    } else {
        float side = Vec4Dot(Get_8388((char*)&mMatrix), ((const tCollideInfo*)info)->Reflect);
        if (IsRidingFakie)
            side = -side;
        if (((const tCollideInfo*)info)->Vel < 1111.111083984375f && Vec4Length(*(&mVelocity)) > 1388.888916015625f &&
            getMotionState() != MS_Railslide) {
            float spinRate = mSpinRate;
            if (AbsF(spinRate) < 6.2831854820251465f) {
                if (spinRate < 0.0f)
                    mSpinRate += (int)((unsigned int)AIrand() % 3) * -3.1415927410125732f;
                else if (spinRate > 0.0f)
                    mSpinRate += (int)((unsigned int)AIrand() % 3) * 3.1415927410125732f;
                else
                    mSpinRate += ((int)((unsigned int)AIrand() % 5) - 2) * 3.1415927410125732f;
            }
            cRiderAnimBase_play(mRiderAnim, side < 0.0f ? kAID_BumpHardFromTS : kAID_BumpHardFromHS, 0, -1.0f);
            played = 1;
        } else {
            cRiderAnimBase_play(mRiderAnim, side < 0.0f ? kAID_BumpFromTS : kAID_BumpFromHS, 0, -1.0f);
        }
    }
    if (flag)
        cSSXAudio_SpeakBump(cAudioInterface_bxAudio(), ((char*)this), played);
    cRider_setControlState_8388(((char*)this), CS_Bump);
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", cRider_isRailBoardIntersect);
#ifdef SKIP_ASM

extern "C" int cOverlapList_splineIntersect_86B8(void*, t4Vector*, t4Vector*, int, float)
    __asm__("cOverlapList_splineIntersect");

// PORT: PS2-only VU0 inline asm (vector add).
static inline t4VectorInit Add_86B8(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorInit r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorInit r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector subtract).
static inline t4VectorInit Sub_86B8(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorInit r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
#else
    t4VectorInit r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4VectorInit Scale_86B8(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4VectorInit r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s));
    return r;
#else
    t4VectorInit r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector divided by scalar).
static inline t4VectorInit Div_86B8(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4VectorInit r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "qmtc2.ni  %1, $vf3\n"
        "vdiv      Q, $vf0w, $vf3x\n"
        "lqc2      $vf4, %2\n"
        "vwaitq\n"
        "vmulq.xyzw $vf4, $vf4, Q\n"
        "sqc2      $vf4, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s));
    return r;
#else
    t4VectorInit r;
    float inv = 1.0f / s;
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline float Clamp_86B8(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

static inline float Lerp_86B8(float a, float b, float t)
{
    return t * a + (1.0f - t) * b;
}

static inline t4VectorInit Fwd_86B8(const sAnimModelBone* n)
{
    return t4VectorInit(1.0f - (n->rot.y * n->rot.y + n->rot.z * n->rot.z) * 2.0f,
                    (n->rot.x * n->rot.y + n->rot.w * n->rot.z) * 2.0f,
                    (n->rot.x * n->rot.z - n->rot.w * n->rot.y) * 2.0f,
                    0.0f);
}

/**
 * Tells whether the rider's board reaches a rail.
 *
 * The board's axis and position come from the animation model's board-root bone (mAnimModel, mBoneBoardRoot; axis from
 * the bone's quaternion, position plus mModelOffset). With the blend mSlewed[9].cur, the reach is lerp(30, 50) and the
 * half length lerp(100, 170) (lerp(50, 170) when PressMode is set), less the reach. It returns true when the board
 * segment's point nearest @p tgt is within reach. Otherwise, unless @p dir is almost parallel to the board (1 - d * d <
 * 0.001), it takes the board point nearest the rail line, finds the spline nearest it (cOverlapList_splineIntersect,
 * mOverlapList, range 300) and returns true when that point is within reach.
 *
 * @param tgt  the rail point
 * @param dir  the rail direction
 * @return true when the board reaches the rail, else false
 */
bool cRider::isRailBoardIntersect(t4Vector* tgt, t4Vector* dir)
{
    sAnimModelBone* n = &(mAnimModel->bones)[mBoneBoardRoot];
    const t4Vector& fwd = Fwd_86B8(n);
    t4VectorInit pos = Add_86B8(n->pos, mModelOffset);
    float blend = mSlewed[9].cur;
    float nearR = Lerp_86B8(50.0f, 30.0f, blend);
    float farR;
    if (!PressMode)
        farR = Lerp_86B8(170.0f, 100.0f, blend);
    else
        farR = Lerp_86B8(170.0f, 50.0f, blend);
    float proj = Vec4Dot(fwd, Sub_86B8(*tgt, pos));
    float lo = nearR - farR;
    float hi = farR - nearR;
    t4VectorInit diff = Sub_86B8(Add_86B8(pos, Scale_86B8(fwd, Clamp_86B8(proj, lo, hi))), *tgt);
    if (Vec4Length(diff) <= nearR)
        return true;
    float dd = Vec4Dot(*dir, fwd);
    float den = 1.0f - dd * dd;
    if (den < 0.0010000000474974513f)
        return false;
    t4VectorInit relScaled = Div_86B8(Sub_86B8(pos, *tgt), den);
    float along = Vec4Dot(relScaled, Sub_86B8(Scale_86B8(*dir, dd), fwd));
    t4VectorInit probePos = Add_86B8(pos, Scale_86B8(fwd, Clamp_86B8(along, lo, hi)));
    tIntersectInfo hit;
    if (!cOverlapList_splineIntersect_86B8(mOverlapList, &probePos, &hit.Ipos, 1, 300.0f))
        return false;
    diff = Sub_86B8(probePos, hit.Ipos);
    return Vec4Length(diff) <= nearR;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridercollide", cRider_isRailLandSuccess);
#ifdef SKIP_ASM



int cRider_getMotionState(void*);
extern "C" int cOverlapList_splineIntersect(void*, t4Vector*, t4Vector*, int, float);
extern "C" int cRiderAnimBase_getCurrentAnimCategory(void*, int);
extern "C" cAnimSequence* cRiderAnimBase_getCurrentAnimSequence(void*, int);
extern "C" int tEventFlags_isSet1(void*, int);
extern "C" int cRider_isRailBoardIntersect(void*, t4Vector*, t4Vector*);

/**
 * Tests whether the rider's board can land on a nearby rail.
 *
 * Only on the ground or in the air (MS_Ground and MS_Air). It probes for a rail (cOverlapList_splineIntersect, type 1,
 * radius 300) from the board root bone (mAnimModel bone mBoneBoardRoot + mModelOffset) and rejects rails behind the
 * motion. In channel 2 animation categories kANCAT_Grab .. kANCAT_Uber the current sequence's flags (tEventFlags_isSet1
 * on cRiderAnimBase_getCurrentAnimSequence + 0xB0) must allow it. The answer is cRider_isRailBoardIntersect (On Tour
 * isRailBoardIntersect) on the hit. Callers: cRider_checkRailBoardCollisions and cRider_checkRailBodyCollisions.
 *
 * @param hit  receives the rail intersection (Ipos; Inorm is the rail direction)
 * @return nonzero when the board lands on the rail
 */
int cRider::isRailLandSuccess(tIntersectInfo* hit)
{
    if (getMotionState() != MS_Ground && getMotionState() != MS_Air)
        return 0;
    sAnimModelBone* boardRoot = &mAnimModel->bones[mBoneBoardRoot];
    t4Vector boardCenter = Vec4Add(boardRoot->pos, *(&mModelOffset));
    if (!cOverlapList_splineIntersect(mOverlapList, &boardCenter, &hit->Ipos, 1, 300.0f))
        return 0;
    float spd = Vec4Length(*(&mVelocity));
    if (0.001f < spd) {
        t4Vector toRail = Vec4SubNoClobber(hit->Ipos, boardCenter);
        if (Vec4Dot(toRail, *(&mVelocity)) < spd * -0.20000000298023224f)
            return 0;
    }
    if (cRiderAnimBase_getCurrentAnimCategory(mRiderAnim, 2) == kANCAT_Grab) {
        if (!tEventFlags_isSet1(&cRiderAnimBase_getCurrentAnimSequence(mRiderAnim, 2)->Events, 2) &&
            tEventFlags_isSet1(&cRiderAnimBase_getCurrentAnimSequence(mRiderAnim, 2)->Events, 0))
            return 0;
    } else if (cRiderAnimBase_getCurrentAnimCategory(mRiderAnim, 2) == kANCAT_Tweak ||
               cRiderAnimBase_getCurrentAnimCategory(mRiderAnim, 2) == kANCAT_Uber) {
        if (!tEventFlags_isSet1(&cRiderAnimBase_getCurrentAnimSequence(mRiderAnim, 2)->Events, 2))
            return 0;
    }
    return cRider_isRailBoardIntersect(((char*)this), &hit->Ipos, &hit->Inorm);
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", cRider_isIntersecting);
#ifdef SKIP_ASM
/**
 * Tells whether the rider's last static-object test hit an instance.
 *
 * Compares the instance's id (m_RID) with the ids in mVisitedIds that cRider_objectIntersect records (at most 64, ended
 * by kInvalidRID). Virtual slot 3 (word 7) of the rider vtables.
 *
 * @param instance  the instance
 * @return true when the id is listed, else false
 */
bool cRider::isIntersecting(tInstanceRecord* instance)
{
    int i = 0;
    if (~mVisitedIds[0]) {
        do {
            if (mVisitedIds[i] == instance->m_RID) {
                return true;
            }
            i++;
        } while (i < 64 && mVisitedIds[i] != cRiderState::kInvalidRID);
    }
    return false;
}
#endif
