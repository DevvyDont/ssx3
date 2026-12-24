#include "world/wctag.h"
#include "common.h"
#include "vu0.h"
#include "object/effectmodifier.h"
#include "object/movenode.h"
#include "replay/frameptr.h"
#include "object/skybox.h"
#include "object/flexbridgenode.h"
#include "object/physicsmodifier.h"
#include "replay/bxreplayframe.h"
#include "object/transformmodifier.h"
#include "placementnew.h"
#include "object/rollermodifier.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "visualfx/visualeffectsman.h"
#include "object/splinemodifier.h"
#include "object/multisplinemodifier.h"
#include "object/parentmodifier.h"
#include "object/magnetmodifier.h"
#include "object/avasplinemodifier.h"
#include "object/boostmodifier.h"
#include "eeasm.h"
#include "bx/appman.h"

//100%
INCLUDE_ASM("object/spring", cSpring_cSpring__FPv);
#ifdef SKIP_ASM
/**
 * Constructs a spring with no node array (Nodes, +0x24, = 0).
 */
cSpring::cSpring()
{
    Nodes = 0;
}
#endif

//100%
INCLUDE_ASM("object/spring", _$_7cSpring);
#ifdef SKIP_ASM
/**
 * Destroys a spring: frees its node array (+0x24, On Tour Nodes) when it has one, then frees the object when
 * asked to.
 */
cSpring::~cSpring()
{
    void* nodes = Nodes;
    if (nodes != 0) {
        cMemMan_free(nodes);
    }
}
#endif

//100%
INCLUDE_ASM("object/spring", cSpring_setupSpring);
#ifdef SKIP_ASM
/**
 * Sets a spring up from its data and length: copies the parameters and lays the nodes out evenly.
 *
 * Copies the node count (data +0x1C, On Tour Width) to +0x0 and the parameters at data +0x0..+0x18 to +0x4..+0x1C;
 * the one at data +0x14 is stored scaled by 1e-6. The spacing (+0x20) is @p len / (count - 1); then
 * cSpring_setupNodes() builds the nodes. On Tour asserts Width <= kMaxSpringNodes; retail does not.
 *
 * @param sdata    the spring data (On Tour tSpringData* sdata)
 * @param len  the spring's length (On Tour length)
 */
void cSpring::setupSpring(tSpringData* sdata, float len)
{
    cSpring* spring = (cSpring*)this;
    int n = sdata->Width;
    spring->Width = n;
    spring->LSpring = sdata->LSpring;
    spring->LDamp = sdata->LDamp;
    spring->ASpring = sdata->ASpring;
    spring->ADamp = sdata->ADamp;
    spring->ForceScale = sdata->ForceScale;
    spring->TorqueScale = sdata->TorqueScale * 0.000001f;
    spring->Length = sdata->LengthScale;
    spring->SegLen = len / (float)(n - 1);
    setupNodes();
}
#endif

//100%
INCLUDE_ASM("object/spring", cSpring_cSpring1);
#ifdef SKIP_ASM
/**
 * Constructs a spring from a replay frame.
 *
 * Reads the 36-byte spring header (Width first) through the stream's read slot (vtable entry 2), allocates the
 * nodes (setupNodes) and reads Width * 80 bytes into Nodes (+0x24).
 *
 * @param stream  replay stream to read from
 */
cSpring::cSpring(cBxReplayFrame* stream)
{
    stream->read((char*)this, 36);
    setupNodes();
    stream->read((char*)Nodes, Width * 80);
}
#endif

//100%
INCLUDE_ASM("object/spring", cSpring_setupNodes);
#ifdef SKIP_ASM
struct sSpVec_53EF0 {
    float x, y, z, w;
    sSpVec_53EF0() {}
    sSpVec_53EF0(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
} __attribute__((aligned(16)));

struct sSpNode_53EF0 {
    sSpVec_53EF0 p;         // 0x00
    sSpVec_53EF0 v;         // 0x10
    float a;                // 0x20
    float av;               // 0x24
    int pad28[2];           // 0x28
    sSpVec_53EF0 f;         // 0x30
    float t;                // 0x40
    int pad44[3];           // 0x44
};


// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern sSpVec_53EF0 t4vect_Zero_53EF0 __asm__("t4vect_Zero");
/**
 * Allocates the spring's chain of nodes ("SpringNodes") with zero position, velocity, force, angle and
 * torque.
 */
void cSpring::setupNodes()
{
    int i;
    sSpNode_53EF0** dst = &(*(sSpNode_53EF0**)&Nodes);
    *dst = new ("SpringNodes", 0x20000000, 0) sSpNode_53EF0[Width];
    sSpNode_53EF0* nd = ((sSpNode_53EF0*)Nodes);
    for (i = 0; i < Width; i++, nd++) {
        nd->p = t4vect_Zero_53EF0;
        nd->v = t4vect_Zero_53EF0;
        nd->f = t4vect_Zero_53EF0;
        nd->av = 0;
        nd->a = 0;
        nd->t = 0;
    }
}
#endif

//100%
INCLUDE_ASM("object/spring", cSpring_update);
#ifdef SKIP_ASM
struct sSpVec_53FC0 {
    float x, y, z, w;
    sSpVec_53FC0() {}
    sSpVec_53FC0(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
} __attribute__((aligned(16)));



extern sSpVec_53FC0 t4vect_Zero_sp __asm__("t4vect_Zero");

// PORT: PS2-only VU0 inline asm (vector subtract).
static inline sSpVec_53FC0 spSub_53FC0(const sSpVec_53FC0& a, const sSpVec_53FC0& b)
{
#if EE_INLINE_ASM
    sSpVec_53FC0 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sSpVec_53FC0 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector add).
static inline sSpVec_53FC0 spAdd_53FC0(const sSpVec_53FC0& a, const sSpVec_53FC0& b)
{
#if EE_INLINE_ASM
    sSpVec_53FC0 r;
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
    sSpVec_53FC0 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (in-place vector add).
static inline void spAddEq_53FC0(sSpVec_53FC0& a, const sSpVec_53FC0& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "+m"(a)
        : "m"(b)
        : "memory");
#else
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    a.w += b.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sSpVec_53FC0 spScale_53FC0(const sSpVec_53FC0& v, float s)
{
#if EE_INLINE_ASM
    sSpVec_53FC0 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    sSpVec_53FC0 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (scalar times vector).
static inline sSpVec_53FC0 spScaleF_53FC0(float s, const sSpVec_53FC0& v)
{
#if EE_INLINE_ASM
    sSpVec_53FC0 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    sSpVec_53FC0 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (in-place vector times scalar).
static inline void spScaleEq_53FC0(sSpVec_53FC0& v, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__(
        "mfc1      %1, %2\n"
        "lqc2      $vf4, %0\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "+m"(v), "=&r"(t)
        : "f"(s)
        : "memory");
#else
    v.x *= s;
    v.y *= s;
    v.z *= s;
    v.w *= s;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector divided by scalar).
static inline sSpVec_53FC0 spDiv_53FC0(const sSpVec_53FC0& v, float s)
{
#if EE_INLINE_ASM
    sSpVec_53FC0 r;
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
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    sSpVec_53FC0 r;
    float inv = 1.0f / s;
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4-component vector length).
static inline float spLength_53FC0(const sSpVec_53FC0& v)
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
    return __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
#endif /* EE_INLINE_ASM */
}

/**
 * Steps the spring chain by one app tick: stretch and twist springs between neighbours, damping, gravity and
 * applied forces.
 *
 * The end nodes stay fixed. Velocities are solved semi-implicitly with each node's neighbours for stability;
 * gravity is -980 on z. The applied forces and torques are cleared afterwards.
 */
void cSpring::update()
{
    sSpVec_53FC0 gravity(0.0f, 0.0f, -980.0f, 0.0f);
    float dt = 1.0f / (float)cAppMan_TheAppMan->TimerHz;
    sSpVec_53FC0 forces[16];
    float torques[16];
    forces[0] = forces[Width - 1] = t4vect_Zero_sp;
    torques[0] = torques[Width - 1] = 0.0f;
    for (int i = 1; i < Width - 1; i++) {
        sSpVec_53FC0 toPrev = spSub_53FC0((*(sSpVec_53FC0*)&Nodes[i - 1].P), (*(sSpVec_53FC0*)&Nodes[i].P));
        sSpVec_53FC0 toNext = spSub_53FC0((*(sSpVec_53FC0*)&Nodes[i + 1].P), (*(sSpVec_53FC0*)&Nodes[i].P));
        spScaleEq_53FC0(toPrev, 1.0f - Length * SegLen / spLength_53FC0(toPrev));
        spScaleEq_53FC0(toNext, 1.0f - Length * SegLen / spLength_53FC0(toNext));
        forces[i] = spScaleF_53FC0(LSpring, spAdd_53FC0(toPrev, toNext));
        spAddEq_53FC0(forces[i], spScaleF_53FC0(dt * LSpring,
                spSub_53FC0(spAdd_53FC0((*(sSpVec_53FC0*)&Nodes[i - 1].V), (*(sSpVec_53FC0*)&Nodes[i + 1].V)),
                spScale_53FC0((*(sSpVec_53FC0*)&Nodes[i].V), 2.0f))));
        // PORT: pointer arithmetic in int (only form that gives the target's index-first addu and
        // signed -0x30 offsets; g++ 2.95 turns nd[-1] into an unsigned 0xFFFFFFB0 offset).
        tSpringNode* nd = (tSpringNode*)(i * 0x50 + (int)Nodes);
        torques[i] = ASpring * (((tSpringNode*)((int)nd - 0x50))->O - nd->O + nd[1].O - nd->O);
        torques[i] += dt * ASpring * (((tSpringNode*)((int)nd - 0x50))->W + nd[1].W - nd->W * 2.0f);
        spAddEq_53FC0(forces[i], spAdd_53FC0(spScale_53FC0((*(sSpVec_53FC0*)&nd->V), -LDamp), gravity));
        torques[i] += -ADamp * Nodes[i].W;
    }
    for (int i = 1; i < Width - 1; i++) {
        spAddEq_53FC0(forces[i], (*(sSpVec_53FC0*)&Nodes[i].F));
        torques[i] += Nodes[i].T;
    }
    for (int i = 1; i < Width - 1; i++) {
        sSpVec_53FC0 deltaVel = spAdd_53FC0(spScale_53FC0(forces[i], dt),
                spDiv_53FC0(spScaleF_53FC0(dt * dt * dt * LSpring, spAdd_53FC0(forces[i - 1], forces[i + 1])),
                dt * dt * 2.0f * LSpring + 1.0f));
        deltaVel = spDiv_53FC0(deltaVel, dt * dt * 2.0f * LSpring + 1.0f);
        spAddEq_53FC0((*(sSpVec_53FC0*)&Nodes[i].V), deltaVel);
        spAddEq_53FC0((*(sSpVec_53FC0*)&Nodes[i].P), spScale_53FC0((*(sSpVec_53FC0*)&Nodes[i].V), dt));
        Nodes[i].W += (dt * torques[i] + dt * dt * dt * ASpring * (torques[i - 1] + torques[i + 1]) / (dt * dt * 2.0f * ASpring + 1.0f)) / (dt * dt * 2.0f * ASpring + 1.0f);
        Nodes[i].O += dt * Nodes[i].W;
    }
    for (int i = 0; i < Width; i++) {
        (*(sSpVec_53FC0*)&Nodes[i].F) = t4vect_Zero_sp;
        Nodes[i].T = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("object/spring", cSpring_writeToReplayFrame);
#ifdef SKIP_ASM

/**
 * Saves a spring into a replay frame: its parameters, then its nodes.
 *
 * Writes the first 0x24 bytes of the spring (count and parameters, On Tour cSpringState) and then the node array
 * (Nodes +0x24, count * 0x50 bytes) through the frame's virtual write (slot 1). cSpring_cSpring1 reads them back.
 *
 * @param stream  the replay frame to write to (On Tour data)
 */
void cSpring::writeToReplayFrame(cBxReplayFrame* stream)
{
    stream->write((const char*)this, 36);
    stream->write((const char*)Nodes, *(int*)this * 80);
}
#endif
