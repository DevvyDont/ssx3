#include "common.h"
#include "eeasm.h"
#include "minmax.h"
#include "bx/math3d.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "main/gameviewman.h"
#include "vtable.h"
#include "visualfx/avalanche.h"
#include "ai/riderhandler.h"
#include "render/ps2graphicsman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "be/beintaggression.h"
#include "bx/memory.h"
#include "render/graphicsman.h"
#include "visualfx/angerfx_classes.h"
#include "eefpu.h"
#include "vu0.h"
#include "object/instancenode.h"
#include "world/instancerecord.h"
#include "ai/dangerman.h"
#include "render/particle.h"
#include "sound/ssxaudio.h"
#include "ai/ai.h"
#include "placementnew.h"
#include "be/be.h"
#include "be/beintnewrace.h"
#include "visualfx/renderstateman.h"
#include "replay/frameptr.h"
#include "bx/mathconst.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "intersect/bxnash.h"
#include "intersect/worldsphere.h"
#include "world/patchrecord.h"
#include "world/world.h"
#include "bx/ps2main.h"
#include "ealib/filesys.h"
#include "libc.h"
#include "sound/audiointerface.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("visualfx/avalanche", setPositionOffset__25tAvalanchePackedFrameDatafff);
#ifdef SKIP_ASM
/**
 * Writes three floats, each truncated to an integer, into bytes 0..2 of a 10-byte packed avalanche frame record.
 *
 * tAvalancheNode::calculate is its only caller.
 *
 * @param red  value for byte 0
 * @param green  value for byte 1
 * @param blue  value for byte 2
 */
void tAvalanchePackedFrameData::setPositionOffset(float red, float green, float blue)
{
    m_x = (int)red;
    m_y = (int)green;
    m_z = (int)blue;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", setColour__25tAvalanchePackedFrameDatafff);
#ifdef SKIP_ASM
/**
 * Writes a brightened, clamped colour into bytes 3..5 of a 10-byte packed avalanche frame record.
 *
 * Scales each channel by 1.3 (cAvalanche::m_Brightness), clamps it to 0..1 and stores it times 255.
 * tAvalancheNode::calculate is its only caller.
 *
 * @param record  the record
 * @param red  red, 0..1 before scaling
 * @param green  green
 * @param blue  blue
 */
void tAvalanchePackedFrameData::setColour(float red, float green, float blue)
{
    float zero = 0.0f;
    float one = 1.0f;
    red *= cAvalanche::m_Brightness;
    green *= cAvalanche::m_Brightness;
    blue *= cAvalanche::m_Brightness;
    float cr, cg, cb;
    if (red >= zero) cr = MinOf(red, one); else cr = zero;
    if (green >= zero) cg = MinOf(green, one); else cg = zero;
    if (blue >= zero) cb = MinOf(blue, one); else cb = zero;
    m_r = (int)(cr * 255.0f);
    m_g = (int)(cg * 255.0f);
    m_b = (int)(cb * 255.0f);
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", setRotation__25tAvalanchePackedFrameDataffff);
#ifdef SKIP_ASM
/**
 * Stores a rotation: the axis it turns about and how fast (0..1 of the most a node may turn in a frame).
 *
 * @param x  the axis, -1..1
 * @param y
 * @param z
 * @param speed  0..1
 */
void tAvalanchePackedFrameData::setRotation(float x, float y, float z, float speed)
{
    m_rx = (int)(x * 127.0f);
    m_ry = (int)(y * 127.0f);
    m_rz = (int)(z * 127.0f);
    m_rs = (int)(speed * 255.0f);
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", _$_20tActiveAvalancheNode);
#ifdef SKIP_ASM
/**
 * Destroys an active avalanche node: purges its colour emitter (+0xD0), which g++ then destroys in place (flags 2),
 * and frees the node when asked to.
 */
tActiveAvalancheNode::~tActiveAvalancheNode()
{
    m_emitter.purge(true);
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void tActiveAvalancheNode__tActiveAvalancheNode(tActiveAvalancheNode* self, int flags)
    __asm__("_$_20tActiveAvalancheNode");
extern "C" void tActiveAvalancheNode__tActiveAvalancheNode(tActiveAvalancheNode* self, int flags)
{
    self->tActiveAvalancheNode::~tActiveAvalancheNode();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("visualfx/avalanche", compareAvalancheCollisions);
#ifdef SKIP_ASM
/**
 * Compares two entries by their leading float, for qsort (ascending).
 *
 * tAvalancheNode::calculate passes it to qsort (qsort) for the avalanche's 8-byte collision entries at +0x10.
 *
 * @param lhs  first entry
 * @param rhs  second entry
 * @return -1, 1 or 0 as the first float is smaller, larger or equal
 */
extern "C" int compareAvalancheCollisions(const void* lhs, const void* rhs)
{
    float x = *(const float*)lhs;
    float y = *(const float*)rhs;
    if (x < y) {
        return -1;
    }
    if (y < x) {
        return 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", compareAvalancheGroundCollisions);
#ifdef SKIP_ASM
/**
 * Compares two entries by their leading unsigned short, for qsort (ascending).
 *
 * tAvalancheNode::calculate passes it to qsort (qsort) for the avalanche's 4-byte ground-collision entries at
 * +0x110 (filled by tAvalanche::addGroundCollision).
 *
 * @param lhs  first entry
 * @param rhs  second entry
 * @return -1, 1 or 0 as the first value is smaller, larger or equal
 */
extern "C" int compareAvalancheGroundCollisions(const void* lhs, const void* rhs)
{
    unsigned short x = *(const unsigned short*)lhs;
    unsigned short y = *(const unsigned short*)rhs;
    if (x < y) {
        return -1;
    }
    return y < x;
}
#endif

#if !RETAIL_VTABLES
__attribute__((aligned(16))) char cAvalanche_m_activeNodesStorage[64 * sizeof(tActiveAvalancheNode)]
    __asm__("cAvalanche_m_activeNodes");
#endif /* RETAIL_VTABLES */

//100%
INCLUDE_ASM("visualfx/avalanche", tActiveAvalancheNode_getFrameData);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// FAKEMATCH: an empty ASSERT macro (`ASSERT_5778(i + 1 < (int)self->data->length)`, `do { } while (0)`) in the emit loop, perhaps EA's compiled-out assert but unconfirmed; plain form 98.57%. Byte-identical and behaves like the plain form; landed marked under
// the 2026-11-14 ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
struct sV4_5778 {
    float x, y, z, w;
    sV4_5778() {}
    sV4_5778(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
    sV4_5778(const struct t3Vector& v);
} __attribute__((aligned(16)));

inline sV4_5778::sV4_5778(const t3Vector& v) : x(v.x), y(v.y), z(v.z), w(0.0f) {}

// PORT: PS2-only VU0 inline asm (4x4 matrix copy).
static inline void CopyMatrix_5778(void* dst, const void* src)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf1, 0x0(%1)\n"
        "lqc2      $vf2, 0x10(%1)\n"
        "lqc2      $vf3, 0x20(%1)\n"
        "lqc2      $vf4, 0x30(%1)\n"
        "sqc2      $vf1, 0x0(%0)\n"
        "sqc2      $vf2, 0x10(%0)\n"
        "sqc2      $vf3, 0x20(%0)\n"
        "sqc2      $vf4, 0x30(%0)\n"
        :
        : "r"(dst), "r"(src)
        : "memory");
#else
    *(t4Matrix*)dst = *(t4Matrix*)src;
#endif /* EE_INLINE_ASM */
}

struct sMat_5778 {
    sV4_5778 r0, r1, r2, r3;
    sMat_5778() {}
    sMat_5778(const sMat_5778& m) { CopyMatrix_5778(this, &m); }
    sMat_5778& operator=(const sMat_5778& m) { CopyMatrix_5778(this, &m); return *this; }
};

// PORT: PS2-only VU0 inline asm (vector add).
static inline sV4_5778 vAdd_5778(const sV4_5778& a, const sV4_5778& b)
{
#if EE_INLINE_ASM
    sV4_5778 r;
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
    sV4_5778 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector add in place).
static inline void vAddEq_5778(sV4_5778& a, const sV4_5778& b)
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
static inline sV4_5778 vScale_5778(const sV4_5778& v, float s)
{
#if EE_INLINE_ASM
    sV4_5778 r;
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
    sV4_5778 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: sqrt.s (sqrtf without errno check)
static inline float Sqrt_5778(float x)
{
#if EE_INLINE_ASM
    float r;
    __asm__("sqrt.s %0, %1" : "=f"(r) : "f"(x));
    return r;
#else
    return __builtin_sqrtf(x);
#endif /* EE_INLINE_ASM */
}

static inline t3Vector Normalize_5778(const t3Vector& v)
{
    float len = Sqrt_5778(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len != 0.0f) {
        float inv = 1.0f / len;
        return t3Vector(v.x * inv, v.y * inv, v.z * inv);
    }
    return t3Vector(v.x, v.y, v.z);
}

// Avalanche path data: 10 bytes per frame (30 frames per second):
// signed velocity[3], unsigned colour[3], signed rotation axis[3], unsigned rotation angle.
enum {
    kAvFrameSize_5778 = 10,
    kAvVel_5778 = 0,
    kAvCol_5778 = 3,
    kAvAxis_5778 = 6,
    kAvRot_5778 = 9
};

struct sAvData_5778 {
    char pad0[0xE0];
    sV4_5778 pos;               // 0xE0
    unsigned short type;        // 0xF0
    unsigned char emits;        // 0xF2
    char padF3[0xFC - 0xF3];
    char* frames;               // 0xFC
    float length;               // 0x100, in frames
    float f104;                 // 0x104
    float f108;                 // 0x108
    float rate;                 // 0x10C
};

struct sAvAct_5778 {
    int frame;                  // 0x0
    int pad4[3];
    sV4_5778 pos;               // 0x10
    sMat_5778 mat;              // 0x20
    sV4_5778 curPos;            // 0x60
    sMat_5778 curMat;           // 0x70
    float m_objectScale;        // 0xB0 (tActiveAvalancheNode's [O] names)
    float m_emitterAlphaScale;  // 0xB4
    char padB8[0xC0 - 0xB8];
    sV4_5778 curColour;         // 0xC0
    // tActiveAvalancheNode::m_emitter itself: the host's cDynamicColourEmitter is polymorphic (vptrs at 0, 0x10 bytes
    // more), so the fields after it sit where the host's node has them, not at the retail offsets in these comments.
    cDynamicColourEmitter emitter; // 0xD0
    sAvData_5778* data;         // 0x2E0
    sAvAct_5778* next;          // 0x2E4
    int f2E8;                   // 0x2E8
    int emitting;               // 0x2EC
};
// The view is tActiveAvalancheNode with its own vector types: the same size in every build.
typedef char check_sAvAct_5778_size[sizeof(sAvAct_5778) == sizeof(tActiveAvalancheNode) ? 1 : -1];

struct tFrameData_5778 {
    sV4_5778 pos;               // 0x0
    sV4_5778 colour;            // 0x10
    sMat_5778 mat;              // 0x20
};

extern float cAvalanche_m_UpdateTimeStep;
extern float cAvalanche_m_PatchColourScale2;
extern sV4_5778 t4vect_Zero_5778 __asm__("t4vect_Zero");
extern sV4_5778 t4vect_Origin_5778 __asm__("t4vect_Origin");
extern sMat_5778 t4mat_Identity_5778 __asm__("t4mat_Identity");
extern "C" void tActiveAvalancheNode_calculateScale_Data(void* self, float t) __asm__("calculateScale__20tActiveAvalancheNodef");
// PORT: sine/cosine; the angle is set up first at both calls here (other units declare it (s, c, angle),
// which uses the same registers), so it is declared angle-first under its own name.
#ifdef HOST
#else
extern "C" void fSinCos_5778(float angle, float* s, float* c) __asm__("fSinCos");
#endif /* HOST */
// cDynamicColourEmitter::update takes the frame time last; this call sets it up first. The host passes it last.
#ifdef HOST
extern "C" void cDynamicColourEmitter_update(void* em, void* pos, void* vel, void* col, int alive, float dt);
static inline void cDynamicColourEmitter_update_Data(float dt, void* emitter, sV4_5778* pos, sV4_5778* vel,
                                                     sV4_5778* col, int on)
{
    cDynamicColourEmitter_update(emitter, pos, vel, col, on, dt);
}
#else
extern "C" void cDynamicColourEmitter_update_Data(float dt, void* emitter, sV4_5778* pos, sV4_5778* vel, sV4_5778* col, int on) __asm__("cDynamicColourEmitter_update");
#endif /* HOST */

// Rotates obj->mat by ANGLE about AXIS, keeping its translation (used on the active node and on the
// returned frame data, which both keep their matrix in `mat`).
template <class T>
static inline void RotateFrame_5778(T* obj, const sV4_5778& axis, float angle)
{
    sMat_5778& m = obj->mat;
    sMat_5778 saved = m;
    sV4_5778 trans = saved.r3;
    saved.r3 = t4vect_Origin_5778;
    float s;
    float c;
    fSinCos(angle, s, c);
    float t = 1.0f - c;
    float tx = t * axis.x;
    float ty = t * axis.y;
    float tz = t * axis.z;
    float sx = s * axis.x;
    float sy = s * axis.y;
    float sz = s * axis.z;
    obj->mat.r3.x = 0.0f;
    obj->mat.r3.y = 0.0f;
    obj->mat.r3.z = 0.0f;
    obj->mat.r3.w = 1.0f;
    obj->mat.r3 = trans;
    obj->mat.r0.w = 0.0f;
    obj->mat.r1.w = 0.0f;
    obj->mat.r2.w = 0.0f;
    obj->mat.r0.x = tx * axis.x + c;
    obj->mat.r1.x = tx * axis.y + sz;
    obj->mat.r2.x = tx * axis.z - sy;
    obj->mat.r0.y = ty * axis.x - sz;
    obj->mat.r1.y = ty * axis.y + c;
    obj->mat.r2.y = ty * axis.z + sx;
    obj->mat.r0.z = tz * axis.x + sy;
    obj->mat.r1.z = tz * axis.y - sx;
    obj->mat.r2.z = tz * axis.z + c;
    *(t4Matrix*)&m *= *(t4Matrix*)&saved;
}

// Compiled-out (release) assert.
#define ASSERT_5778(cond) do { } while (0)

static inline float Min_5778(float a, float b)
{
    return a < b ? a : b;
}

static inline void Reset_5778(sAvAct_5778* self)
{
    self->frame = 0;
    self->pos = self->data->pos;
    self->mat = t4mat_Identity_5778;
}

/**
 * Steps an active avalanche node to the frame at time t and returns its interpolated state.
 *
 * Frames run at 30 per second. Moving to a new frame steps the node's position (packed deltas x 2) and
 * rotation (axis plus an angle byte for 0-120 degrees) one frame at a time, restarting from the start for
 * frame 0 or going back; while m_updateEmitters is set, each step also emits debris at m_UpdateTimeStep x
 * speed intervals, and the flag is cleared afterwards. Updates the scales first (calculateScale).
 *
 * @param currTime  time since the avalanche started, in seconds
 * @return the frame data: position, colour (packed bytes / 128, alpha = m_emitterAlphaScale) and rotation at
 *         t
 */
extern "C" tFrameData_5778 tActiveAvalancheNode_getFrameData(sAvAct_5778* self, float currTime)
{
    tActiveAvalancheNode_calculateScale_Data(self, currTime);
    float x = currTime * 30.0f;
    int frame = (int)x;
    float frac = x - (float)frame;
    if (frame >= (int)self->data->length - 1) {
        frac = 1.0f;
        frame = (int)self->data->length - 2;
    }
    float ifrac = 1.0f - frac;
    if (frame != self->frame) {
        if (frame == 0) {
            Reset_5778(self);
        } else {
            if (frame < self->frame) {
                Reset_5778(self);
            }
            float time = 0.0f;
            while (self->frame != frame) {
                if (self->emitting) {
                    while ((int)(time * 30.0f) == self->frame) {
                        float ft = time * 30.0f;
                        int i = (int)ft;
                        float blend = ft - (float)i;
                        if (i >= (int)self->data->length - 1) {
                            blend = 1.0f;
                            i = (int)self->data->length - 2;
                        }
                        float invBlend = 1.0f - blend;
                        time = Min_5778(time + cAvalanche_m_UpdateTimeStep * self->data->rate, self->data->length * (1.0f / 30.0f));
                        if (!(ft < self->data->length)) {
                            break;
                        }
                        ASSERT_5778(i + 1 < (int)self->data->length);
                        sV4_5778 pos = vAdd_5778(sV4_5778(self->data->frames[i * kAvFrameSize_5778 + kAvVel_5778] * blend * 2.0f,
                                                          self->data->frames[i * kAvFrameSize_5778 + kAvVel_5778 + 1] * blend * 2.0f,
                                                          self->data->frames[i * kAvFrameSize_5778 + kAvVel_5778 + 2] * blend * 2.0f, 0.0f),
                                                 self->pos);
                        sV4_5778 col = vScale_5778(sV4_5778(((unsigned char)self->data->frames[i * kAvFrameSize_5778 + kAvCol_5778] * invBlend +
                                                             (unsigned char)self->data->frames[(i + 1) * kAvFrameSize_5778 + kAvCol_5778] * blend) * (1.0f / 128.0f),
                                                            ((unsigned char)self->data->frames[i * kAvFrameSize_5778 + kAvCol_5778 + 1] * invBlend +
                                                             (unsigned char)self->data->frames[(i + 1) * kAvFrameSize_5778 + kAvCol_5778 + 1] * blend) * (1.0f / 128.0f),
                                                            ((unsigned char)self->data->frames[i * kAvFrameSize_5778 + kAvCol_5778 + 2] * invBlend +
                                                             (unsigned char)self->data->frames[(i + 1) * kAvFrameSize_5778 + kAvCol_5778 + 2] * blend) * (1.0f / 128.0f),
                                                            self->m_emitterAlphaScale),
                                                   cAvalanche_m_PatchColourScale2);
                        self->emitter.m_emitter.Cr0.w = self->m_emitterAlphaScale;
                        cDynamicColourEmitter_update_Data(1.0f / 60.0f, &self->emitter, &pos, &t4vect_Zero_5778, &col,
                                                          ft < self->data->length);
                    }
                }
                vAddEq_5778(self->pos, sV4_5778(self->data->frames[self->frame * kAvFrameSize_5778 + kAvVel_5778] * 2.0f,
                                                self->data->frames[self->frame * kAvFrameSize_5778 + kAvVel_5778 + 1] * 2.0f,
                                                self->data->frames[self->frame * kAvFrameSize_5778 + kAvVel_5778 + 2] * 2.0f, 0.0f));
                sV4_5778 axis(Normalize_5778(t3Vector(self->data->frames[self->frame * kAvFrameSize_5778
                        + kAvAxis_5778] * (1.0f / 127.0f),
                                                      self->data->frames[self->frame * kAvFrameSize_5778 + kAvAxis_5778 + 1] * (1.0f / 127.0f),
                                                      self->data->frames[self->frame * kAvFrameSize_5778 + kAvAxis_5778 + 2] * (1.0f / 127.0f))));
                // The angle byte spans 0..120 degrees (2.0943951 rad) per frame.
                RotateFrame_5778(self, axis, (unsigned char)self->data->frames[self->frame * kAvFrameSize_5778 + kAvRot_5778] * (2.0943951f * (1.0f / 255.0f)));
                self->frame++;
            }
            self->emitting = 0;
        }
    }
    tFrameData_5778 fd;
    fd.pos = vAdd_5778(sV4_5778(self->data->frames[frame * kAvFrameSize_5778 + kAvVel_5778] * frac * 2.0f,
                                self->data->frames[frame * kAvFrameSize_5778 + kAvVel_5778 + 1] * frac * 2.0f,
                                self->data->frames[frame * kAvFrameSize_5778 + kAvVel_5778 + 2] * frac * 2.0f, 0.0f),
                       self->pos);
    fd.colour = vScale_5778(sV4_5778(((unsigned char)self->data->frames[frame * kAvFrameSize_5778 + kAvCol_5778] * ifrac +
                                      (unsigned char)self->data->frames[(frame + 1) * kAvFrameSize_5778 + kAvCol_5778] * frac) * (1.0f / 128.0f),
                                     ((unsigned char)self->data->frames[frame * kAvFrameSize_5778 + kAvCol_5778 + 1] * ifrac +
                                      (unsigned char)self->data->frames[(frame + 1) * kAvFrameSize_5778 + kAvCol_5778 + 1] * frac) * (1.0f / 128.0f),
                                     ((unsigned char)self->data->frames[frame * kAvFrameSize_5778 + kAvCol_5778 + 2] * ifrac +
                                      (unsigned char)self->data->frames[(frame + 1) * kAvFrameSize_5778 + kAvCol_5778 + 2] * frac) * (1.0f / 128.0f),
                                     self->m_emitterAlphaScale),
                            cAvalanche_m_PatchColourScale2);
    fd.mat = self->mat;
    sV4_5778 axis(Normalize_5778(t3Vector(self->data->frames[frame * kAvFrameSize_5778 + kAvAxis_5778]
            * (1.0f / 127.0f),
                                          self->data->frames[frame * kAvFrameSize_5778 + kAvAxis_5778 + 1] * (1.0f / 127.0f),
                                          self->data->frames[frame * kAvFrameSize_5778 + kAvAxis_5778 + 2] * (1.0f / 127.0f))));
    RotateFrame_5778(&fd, axis, frac * ((unsigned char)self->data->frames[frame * kAvFrameSize_5778 + kAvRot_5778] * 2.0943951f) * (1.0f / 255.0f));
    return fd;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", cAvalanche_getColour);
#ifdef SKIP_ASM

/**
 * Returns the colour of the avalanche node bound to an instance, alpha first.
 *
 * The node is cAvalanche_m_nodeList[high byte of the instance's m_sRenderFlags]. When the node has an active node
 * (m_activeNode) it returns that active node's m_colour reordered as (w, x, y, z). Otherwise, when it has a packed
 * history (m_history), it returns (1, r, g, b) from the first frame's colour bytes divided by 128 (then scaled by
 * cAvalanche_m_PatchColourScale2, 1.0). With neither it returns t4vect_Origin. Nothing in the retail code references
 * it.
 *
 * @param inst  the instance record bound to the node
 * @return the colour as (alpha, red, green, blue)
 */
extern "C" t4Vector cAvalanche_getColour(tInstanceRecord* inst)
{
    tAvalancheNode* node = cAvalanche_m_nodeList[inst->m_sRenderFlags >> 8];
    tActiveAvalancheNode* activeNode = node->m_activeNode;
    if (activeNode != 0) {
        return t4Vector(activeNode->m_colour.w, activeNode->m_colour.x, activeNode->m_colour.y,
                             activeNode->m_colour.z);
    }
    tAvalanchePackedFrameData* history = node->m_history;
    if (history != 0) {
        return t4Vector(1.0f, (float)history->m_r * 0.0078125f, (float)history->m_g * 0.0078125f,
                (float)history->m_b * 0.0078125f) * cAvalanche_m_PatchColourScale2;
    }
    return t4vect_Origin;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", _$_10cAvalanche);
#ifdef SKIP_ASM
extern tActiveAvalancheNode cAvalanche_m_activeNodes[64];

/**
 * Destroys the avalanche effect: resets it and purges the 64 active nodes' colour emitters (m_emitter); the inline
 * cVisualEffect destructor then restores cVisualEffect_vtbl and frees the object when asked.
 */
cAvalanche::~cAvalanche()
{
    reset();
    int i;
    for (i = 0; i < 64; i++) {
        cAvalanche_m_activeNodes[i].m_emitter.purge(true);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", init__10cAvalanche);
#ifdef SKIP_ASM
struct cAvalanche_init_sElem {
    float x;
    float y;
    float z;
    float w;
    int r;
    int g;
    int b;
    int a;
    char pad[0x10];
};
extern cAvalanche_init_sElem vertlist[];
extern cAvalanche_init_sElem collisionvertlist[];

/**
 * Initialises the avalanche's static vertex tables and clears its state.
 *
 * Sets the 0x800 entries of vertlist to alternating black and white (alpha 0xFF, z 1.0, x / y / w 0) and the 0x20
 * entries of collisionvertlist to yellow, clears cAvalanche::m_numNodes and zeroes 0x400 bytes at
 * cAvalanche_m_nodeList. Only statics change; the object holds nothing but its vptr.
 */
void cAvalanche::init()
{
    int i;
    for (i = 0; i < 0x800; i++) {
        int shade = (i & 1) ? 0xFF : 0;
        cAvalanche_init_sElem* elem = &vertlist[i];
        elem->a = 0xFF;
        elem->r = shade;
        elem->g = shade;
        elem->b = shade;
        elem->z = 1.0f;
        elem->w = 0.0f;
        elem->x = 0.0f;
        elem->y = 0.0f;
    }
    for (i = 0; i < 0x20; i++) {
        cAvalanche_init_sElem* elem = &collisionvertlist[i];
        elem->a = 0xFF;
        elem->r = 0xFF;
        elem->g = 0xFF;
        elem->b = 0;
        elem->z = 1.0f;
        elem->w = 0.0f;
        elem->x = 0.0f;
        elem->y = 0.0f;
    }
    cAvalanche::m_numNodes = 0;
    memset(cAvalanche_m_nodeList, 0, 0x400);
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", fixVelocity__14tAvalancheNodeR8t4Vector);
#ifdef SKIP_ASM
// Whether a float is infinite or not a number.
static inline int isBadFloat(const float* f)
{
    unsigned int b = *(const unsigned int*)f;
    int r = 0;
    if (b == 0x7F800000 || b == 0x7FC00000 || b == 0xFF800000 || b == 0xFFC00000)
        r = 1;
    return r;
}

/**
 * Limits an avalanche node's velocity to 70 units and replaces a non-finite velocity with (10, 10, 10, 0).
 *
 * When the 4-component length of @p velocity exceeds cAvalanche::m_MaxVelocity (70), the vector is normalised and
 * scaled to 70. Then, if any component is +-infinity or a quiet NaN (bit patterns 0x7F800000, 0x7FC00000, 0xFF800000,
 * 0xFFC00000), the whole vector is reset. tAvalancheNode::calculate calls it.
 *
 * @param velocity  the velocity, changed in place
 */
void tAvalancheNode::fixVelocity(t4Vector& velocity)
{
    if (cAvalanche::m_MaxVelocity < Vec4Length(velocity))
        velocity = Vec4Normalize(velocity) * cAvalanche::m_MaxVelocity;
    int bad = isBadFloat(&velocity.x) || isBadFloat(&velocity.y) || isBadFloat(&velocity.z) || isBadFloat(&velocity.w);
    if (bad)
        velocity = t4Vector(10.0f, 10.0f, 10.0f, 0.0f);
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", calculate__14tAvalancheNodeP10tAvalanche);
#ifdef SKIP_ASM
// A random float in [0, hi).
static inline float frandTo(float hi) { return hi * frand(); }
extern "C" bool hasAnimationChannels(tInstanceRecord* self);
// How often a node moves in one frame of its path (1), and whether it bounces off objects.
extern int sStepsPerFrame __asm__("D_004A3AC8");
extern int sBounceOffObjects __asm__("D_004A3ACC");

static inline tARGB operator-(const tARGB& a, const tARGB& b)
{
    return tARGB(a.A - b.A, a.R - b.R, a.G - b.G, a.B - b.B);
}

static inline tARGB operator+(const tARGB& a, const tARGB& b)
{
    return tARGB(a.A + b.A, a.R + b.R, a.G + b.G, a.B + b.B);
}

static inline tARGB operator*(const tARGB& a, float s) { return tARGB(a.A * s, a.R * s, a.G * s, a.B * s); }

static inline bool isBadVector(t4Vector& v)
{
    return isBadFloat(&v.x) || isBadFloat(&v.y) || isBadFloat(&v.z) || isBadFloat(&v.w);
}

// Whether the patch is loaded.
static inline int isValid(const cWorldCache* wc, const tPatchRecord* patch)
{
    if (patch->m_SMap.m_iHullID < 0)
        return 0;
    int ok = wc->m_WorldView.mp_SectionState[patch->m_SMap.m_uiSectionID].state == 6;
    return ok ? wc->m_HullPages[patch->m_SMap.m_iHullID].m_State == 3 : 0;
}

/**
 * Works out the path of one avalanche node ahead of time, into m_history: ten bytes for each frame of its life.
 *
 * The node rolls as a ball under gravity. Off the ground it slides along the surface, spinning at the speed it rolls;
 * a kBase_Bounce node jumps now and then instead. The hard hits on the ground and the animated objects it runs into go
 * on the avalanche's two lists, which are sorted by time at the end. On a patch it takes the patch's colour, blended
 * over the frames since the last one.
 *
 * @param avalanche  the avalanche it belongs to
 */
void tAvalancheNode::calculate(tAvalanche* avalanche)
{
    cBXNash* nash = SSXApp->getGame()->getNash();
    m_start = t4Vector(((const t4Matrix&)m_instance->m_fmTransform).getOffset());
    m_start.w = 1.0f;
    int numFrames = (int)m_life;
    m_history = new ("AvaNodeHistory", 0, 0) tAvalanchePackedFrameData[numFrames];
    m_historyDeleteable = 1;
    memset(m_history, 0, 4);
    t4Vector rotation(0.0f, 0.0f, 0.0f, 1.0f);
    t4Vector axis = t4vect_XAxis;
    float spin = 0.0f;
    t4Vector velocity = t4vect_Zero;
    t4Vector position = m_start;
    tARGB lastColour;
    int lastStep = -1;
    float g = cAvalanche::m_Gravity;
    t4Vector gravity(frand(-g * 0.05f, g * 0.05f), frand(-g * 0.05f, g * 0.05f), g, 0.0f);
    for (int step = 0; step < m_life; step++) {
        t4Vector tangent(0.0f, 0.0f, 0.0f, 0.4f);
        float radius;
        if (step <= m_life - m_fadeout) {
            radius = m_radius;
        } else {
            radius = m_radius * (m_life - step) / m_fadeout;
            if (radius > 0.0f)
                radius = SqrtF(radius);
        }
        radius = MinOf(radius, 280.0f);
        radius = MaxOf(radius, 60.0f);
        t4Vector start = position;
        tARGB colour;
        tARGB lightmap;
        tIntersectInfo hit;
        float dist = -1.0f;
        for (int i = 0; i < sStepsPerFrame; i++) {
            velocity -= gravity;
            position = position + velocity;
            fixVelocity(velocity);
            rotation = axis;
            rotation.w = spin;
            const t4Vector& centre = position;
            cWorldSphere sphere(centre, radius, 0);
            if ((int)nash->staticObjectIntersect1(sphere, hit, 1) > 0 && hit.Inst != 0) {
                if (avalanche->m_numCollisions < 32 && hasAnimationChannels(hit.Inst)) {
                    int k;
                    for (k = 0; k < avalanche->m_numCollisions; k++) {
                        if (avalanche->m_collisions[k].m_inst == hit.Inst)
                            break;
                    }
                    if (k == avalanche->m_numCollisions) {
                        avalanche->m_collisions[k].m_time = step * (1.0f / 30.0f);
                        avalanche->m_collisions[avalanche->m_numCollisions].m_inst = hit.Inst;
                        avalanche->m_numCollisions++;
                    }
                }
                if (sBounceOffObjects != 0) {
                    t4Vector normal = hit.Inorm * Vec4Dot(hit.Inorm, velocity) * -1.0f;
                    t4Vector slide = velocity + normal;
                    t4Vector extra = Vec4Normalize(slide) * (Vec4Length(normal) * cAvalanche::m_NormalToForwardScale);
                    if (isBadVector(extra))
                        extra = t4vect_Zero;
                    slide += extra;
                    velocity = slide * cAvalanche::m_ForwardVelocityScale;
                    position = hit.Ipos + hit.Inorm * radius;
                    fixVelocity(velocity);
                    axis = Vec4Normalize(Vec3Cross(velocity, hit.Inorm));
                    axis.w = 0.0f;
                    if (isBadVector(axis)) {
                        spin = 0.0f;
                        axis = t4vect_XAxis;
                    } else {
                        spin = cAvalanche::m_RotationalVelocityScale * Vec4Length(velocity) / (radius * 6.2831855f);
                    }
                    spin = MinOf(spin, 2.0943952f);
                }
            }
            cWorldSphere groundSphere(position, radius, 0);
            dist = nash->terrainIntersect1(groundSphere, hit, 0);
            if (dist >= 0.0f && hit.Stype != -1) {
                if (AbsF(Vec4Dot(hit.Inorm, velocity)) > cAvalanche::m_MinImpactVelocity)
                    avalanche->addGroundCollision(step, this);
                if (m_baseType == kBase_Bounce && frand() < cAvalanche::m_RandomBounceChance) {
                    t4Vector normal = hit.Inorm * Vec4Dot(hit.Inorm, velocity) * -1.0f;
                    tangent = velocity + normal;
                    tangent += Vec4Normalize(tangent) * (Vec4Length(normal) * cAvalanche::m_NormalToForwardScale);
                    velocity = normal * cAvalanche::m_NormalVelocityScale
                               + tangent * cAvalanche::m_ForwardVelocityScale;
                    t4Vector side = Vec4Normalize(Vec3Cross(hit.Inorm, tangent));
                    if (isBadVector(side))
                        side = t4vect_Zero;
                    velocity += side * frand(-cAvalanche::m_RandomBounceVelocityScaleXY,
                                             cAvalanche::m_RandomBounceVelocityScaleXY);
                    velocity += Vec4Normalize(hit.Inorm) * frandTo(cAvalanche::m_RandomBounceVelocityScaleZ);
                    Vec4ScaleInPlaceNoReorder(velocity, cAvalanche::m_RandomBounceVelocityScale);
                } else {
                    t4Vector normal = hit.Inorm * Vec4Dot(hit.Inorm, velocity) * -1.0f;
                    tangent = velocity + normal;
                    t4Vector extra = Vec4Normalize(tangent) * (Vec4Length(normal) * cAvalanche::m_NormalToForwardScale);
                    if (isBadVector(extra))
                        extra = t4vect_Zero;
                    tangent += extra;
                    velocity = tangent * cAvalanche::m_ForwardVelocityScale;
                }
                position = hit.Ipos + hit.Inorm * radius;
                Vec4ScaleInPlaceNoReorder(velocity, 1.0f - cAvalanche::m_VelocityDamping);
                fixVelocity(velocity);
                axis = Vec4Normalize(Vec3Cross(velocity, hit.Inorm));
                axis.w = 0.0f;
                if (isBadVector(axis)) {
                    spin = 0.0f;
                    axis = t4vect_XAxis;
                } else {
                    spin = cAvalanche::m_RotationalVelocityScale * Vec4Length(velocity) / (radius * 6.2831855f);
                }
                spin = MinOf(spin, 2.0943952f);
            }
            Vec4ScaleInPlaceNoReorder(velocity, 1.0f - cAvalanche::m_VelocityDamping);
            fixVelocity(velocity);
        }
        if (dist >= 0.0f && hit.Patch != 0) {
            if (isValid(cWorld::getTheWorld()->m_pWorldCache, hit.Patch)) {
                cRenderStateMan::calculatePatchColour(hit.Patch, hit.u, hit.v, colour, lightmap);
                const tARGB white(1.0f, 1.0f, 1.0f, 1.0f);
                colour = white - (white - colour) * cAvalanche::m_PatchColourScale;
                if (lastStep == -1) {
                    lastColour = colour;
                    lastStep = 0;
                }
                tARGB blend = lastColour;
                for (int j = 0; j < step - lastStep; j++) {
                    float t = (float)j / ((float)step - (float)lastStep);
                    blend = (colour - lastColour) * t + lastColour;
                    m_history[lastStep + j].setColour(blend.R, blend.G, blend.B);
                }
                lastStep = step;
                m_history[step].setColour(colour.R, colour.G, colour.B);
                lastColour = colour;
            }
        }
        m_history[step].setRotation(rotation.x, rotation.y, rotation.z, rotation.w * 0.47746482f);
        t4Vector offset;
        offset.x = (position.x - start.x) * 0.5f;
        offset.y = (position.y - start.y) * 0.5f;
        offset.z = (position.z - start.z) * 0.5f;
        offset.w = 0.0f;
        if (Vec4Length(offset) > 120.0f)
            offset = Vec4Normalize(offset) * 120.0f;
        m_history[step].setPositionOffset(offset.x, offset.y, offset.z);
        position = start + t4Vector(m_history[step].m_x * 2.0f, m_history[step].m_y * 2.0f,
                                    m_history[step].m_z * 2.0f, 0.0f);
    }
    int i;
    for (i = avalanche->m_numCollisions; i < 32; i++) {
        avalanche->m_collisions[i].m_time = 999999.0f;
        avalanche->m_collisions[i].m_inst = 0;
    }
    for (i = avalanche->m_numGroundCollisions; i < 64; i++) {
        avalanche->m_groundCollisions[i].m_time = 0xFFFF;
        avalanche->m_groundCollisions[i].m_nodeId = 0;
    }
    qsort(avalanche->m_collisions, avalanche->m_numCollisions, 8, compareAvalancheCollisions);
    qsort(avalanche->m_groundCollisions, avalanche->m_numGroundCollisions, 4, compareAvalancheGroundCollisions);
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", calculateScale__20tActiveAvalancheNodef);
#ifdef SKIP_ASM
/**
 * Computes an active node's object scale (+0xB0) and emitter alpha (+0xB4) for a time.
 *
 * In frames (time x 30): during the fade-in the alpha ramps up with scale 1; in the middle both are 1; during
 * the fade-out both fall linearly to 0 and the scale becomes the square root of that, except for base type 2
 * nodes, which keep their last values.
 *
 * @param currTime  time since the avalanche started, in seconds
 */
void tActiveAvalancheNode::calculateScale(float currTime)
{
    tAvalancheNode* avData = m_node;
    float x = currTime * 30.0f;
    if (x < avData->m_fadein) {
        m_objectScale = 1.0f;
        m_emitterAlphaScale = x / avData->m_fadein;
        return;
    }
    if (x < avData->m_life - avData->m_fadeout) {
        m_emitterAlphaScale = 1.0f;
        m_objectScale = 1.0f;
        return;
    }
    if (avData->m_baseType != tAvalancheNode::kBase_Permanent) {
        float fadeOut = (avData->m_life - x) / avData->m_fadeout;
        m_emitterAlphaScale = fadeOut;
        m_objectScale = fadeOut;
        if (fadeOut > 0.0f) {
            fadeOut = SqrtF(fadeOut);
            m_objectScale = fadeOut;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/avalanche", update__20tActiveAvalancheNodef);
#ifdef SKIP_ASM
// The frame tActiveAvalancheNode_getFrameData returns by value (its own view: tFrameData_5778).
struct sAvFrameCA8 {
    t4Vector pos;             // 0x0
    t4Vector colour;          // 0x10
    t4Matrix rot;             // 0x20
};
extern "C" sAvFrameCA8 getFrameData_CA8(tActiveAvalancheNode* self, float t)
    __asm__("tActiveAvalancheNode_getFrameData");

extern "C" void end__20tActiveAvalancheNodeb(tActiveAvalancheNode* self, bool force);

/**
 * Advances one avalanche chunk to a given time.
 *
 * Returns 0 when the node has no data (m_node). The time @p currTime is multiplied by the data's m_speed and
 * tActiveAvalancheNode_getFrameData gives that frame's position, colour and rotation. While t * 30 is below the
 * data's frame count (m_life) they are copied into the node and, unless the base type is 2 or the data has no emitter,
 * the emitter's start colour alpha (m_emitter.m_emitter.Cr0.w) takes m_emitterAlphaScale and the emitter is updated
 * (cDynamicColourEmitter_update) for a 1/60 s step. Past the end, type-2 nodes stay alive; others are ended with
 * tActiveAvalancheNode::end(node, 0).
 *
 * @param currTime  time since the avalanche started, in seconds (On Tour currTime)
 * @return true while the node is still active, else false
 */
bool tActiveAvalancheNode::update(float currTime)
{
    if (m_node == 0) return false;
    currTime *= m_node->m_speed;
    sAvFrameCA8 fd = getFrameData_CA8(this, currTime);
    if (currTime * 30.0f < m_node->m_life) {
        t4Vector* pos = &m_position;
        m_position = fd.pos;
        Mat4CopyVolatile(&m_rotation, &fd.rot);
        m_colour = fd.colour;
        tAvalancheNode* nodeData = m_node;
        t4Vector* colour = &m_colour;
        if (nodeData->m_baseType != tAvalancheNode::kBase_Permanent && nodeData->m_hasEmitter != 0) {
            const t4Vector* org = &t4vect_Zero;
            cDynamicColourEmitter* em = &m_emitter;
            m_emitter.m_emitter.Cr0.w = m_emitterAlphaScale;
            int alive = currTime < nodeData->m_life;
            em->update(pos, (t4Vector*)org, colour, alive, 1.0f / 60.0f);
        }
        return true;
    }
    if (m_node->m_baseType == tAvalancheNode::kBase_Permanent) return true;
    end(false);
    return false;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", end__20tActiveAvalancheNodeb);
#ifdef SKIP_ASM
/**
 * Releases an active node from its avalanche node.
 *
 * Only when it has a node and either force is set or the node's base type is not 2: calls virtual slot 1 with
 * 3 on the object at +0xC of the node's instance (unknown), clears the node's m_activeNode and this node's
 * m_node, and resets the emitter.
 *
 * @param force  end even base type 2 nodes
 */
void tActiveAvalancheNode::end(bool force)
{
    tAvalancheNode* avData = m_node;
    if (((char*)avData) != 0 && (force != 0 || avData->m_baseType != tAvalancheNode::kBase_Permanent)) {
        tInstanceRecord* inst = avData->m_instance;
        if (((char*)inst) != 0) {
            cInstanceNode* obj = inst->m_pActiveNode;
            delete obj;
        }
        m_node->m_activeNode = 0;
        m_node = 0;
        m_emitter.reset();
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", buildArray__16tActiveAvalanche);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label

/**
 * Builds an array of pointers to the active avalanche's nodes, in list order.
 *
 * Counts the nodes linked from the list head, allocates that many pointers tagged "ActiveNodeArray", stores the
 * array in the avalanche and fills it.
 */
void tActiveAvalanche::buildArray()
{
    tActiveAvalancheNode* node;
    int n = 0;
    for (node = m_activeNodeList; node != 0; node = node->m_next) {
        n++;
    }
    m_activeNodeArray = (tActiveAvalancheNode**)operator_new(n * 4, "ActiveNodeArray", 0, 0);
    int i = 0;
    for (node = m_activeNodeList; node != 0; node = node->m_next) {
        m_activeNodeArray[i++] = node;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", update__16tActiveAvalanche);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

struct sAvObj_7EF8 {
    char pad_0x00[0xC];
    void* spawned;          // 0xC
    char pad_0x10[0x30];
    t4Vector pos;         // 0x40
    char pad_0x50[0x10];
    t4Vector sndPos;      // 0x60
};

struct sAvEvent_7EF8 {
    float time;             // 0x0
    sAvObj_7EF8* obj;       // 0x4
};

struct sAvSound_7EF8 {
    unsigned short frame;   // 0x0
    unsigned short obj;     // 0x2
};

struct sAvData_7EF8 {
    char pad_0x00[0xC];
    unsigned short nEvents;     // 0xC
    unsigned short nSounds;     // 0xE
    sAvEvent_7EF8 events[32];   // 0x10
    sAvSound_7EF8 sounds[1];    // 0x110
};


struct sAvEnd_7EF8 {};  // empty trailing member of the defaults record; its value-init copies a byte through a stack temp

extern int tActiveAvalanche_update_initFlag;
// Defaults record of an animated-float spawn (read by cAnimObjectNode::cAnimObjectNode as a tMakeAnimObjectData,
// object/animobject.h).
// The original keeps it as a function-local static; the ctor's float parameters are what lets loop.c hoist -1.0f/30.0f.
struct sAvFloatDef_7EF8 {
    unsigned id;        // 0x00
    int f04;            // 0x04
    int dir;            // 0x08
    float min;          // 0x0C
    float max;          // 0x10
    float speed;        // 0x14
    float speedVar;     // 0x18
    float value;        // 0x1C
    int random;         // 0x20
    int f24;            // 0x24
    sAvEnd_7EF8 end;    // 0x28
    sAvFloatDef_7EF8(float aMin = -1.0f, float aMax = -1.0f, float aSpeed = 30.0f) : id(0xFFFFFFFF), f04(1), dir(0), min(aMin), max(aMax), speed(aSpeed), speedVar(0), value(-1.0f), random(0), f24(1), end() {}
};

extern sAvFloatDef_7EF8 tActiveAvalanche_update_data;
extern "C" void* __15cAnimObjectNodei12tObjNodeTypeP15tInstanceRecordPC19tMakeAnimObjectBase(void* self, int a, int type, void* b, void* c);
void cSSXAudio_AvalancheGroundHit_7EF8(void* snd, const t4Vector& pos) __asm__("AvalancheGroundHit__9cSSXAudio");

static inline unsigned short soundFrame_7EF8(const tActiveAvalanche* a)
{
    return ((sAvData_7EF8*)a->m_avalanche)->sounds[a->m_nextGroundCollision].frame;
}

static inline float toFrames_7EF8(float t)
{
    return t * 30.0f;
}

static inline t4Vector pos_7EF8(const sAvObj_7EF8* o)
{
    return o->pos;
}

/**
 * Runs one update step of an active avalanche.
 *
 * Adds cAvalanche_m_UpdateTimeStep to the clock and updates each node in the list (tActiveAvalancheNode::update), forgetting the
 * object of each node that finished. Events whose time has come spawn their object as a new 0x6C-byte "AnimObject" node
 * if it has none, and play a ground-hit sound at its position. Sound cues whose frame has been reached play at their
 * object's sound position. When no node is active any more the avalanche ends (tActiveAvalanche::end).
 */
void tActiveAvalanche::update()
{
    if (((sAvData_7EF8*)m_avalanche) == 0) {
        return;
    }
    bool alive = false;
    m_currTime += cAvalanche_m_UpdateTimeStep;
    int i = 0;
    for (tActiveAvalancheNode* n = m_activeNodeList; n != 0; n = n->m_next, i++) {
        bool ok = n->update(m_currTime);
        alive = ok | alive;
        if (!ok) {
            m_activeNodeArray[i] = 0;
        }
    }
    while (m_nextCollision < ((sAvData_7EF8*)m_avalanche)->nEvents && ((sAvData_7EF8*)m_avalanche)->events[m_nextCollision].time <= m_currTime) {
        if (((sAvData_7EF8*)m_avalanche)->events[m_nextCollision].obj->spawned == 0) {
            // NOTE: function-local static of the original (guard tActiveAvalanche_update_initFlag), written out as its guarded in-place construction.
            if (tActiveAvalanche_update_initFlag == 0) {
                new (&tActiveAvalanche_update_data) sAvFloatDef_7EF8();
                tActiveAvalanche_update_initFlag = 1;
            }
            __15cAnimObjectNodei12tObjNodeTypeP15tInstanceRecordPC19tMakeAnimObjectBase(cMemMan_alloc(108, "AnimObject", 0x20000000, 0), 1, 1,
                    ((sAvData_7EF8*)m_avalanche)->events[m_nextCollision].obj, &tActiveAvalanche_update_data);
        }
        cSSXAudio_AvalancheGroundHit_7EF8(cAudioInterface::bxAudio(),
                pos_7EF8(((sAvData_7EF8*)m_avalanche)->events[m_nextCollision].obj));
        m_nextCollision++;
    }
    while (m_nextGroundCollision < ((sAvData_7EF8*)m_avalanche)->nSounds && (float)soundFrame_7EF8(this) <= toFrames_7EF8(m_currTime)) {
        sAvObj_7EF8* cueObj = ((sAvObj_7EF8*)m_activeNodeArray[((sAvData_7EF8*)m_avalanche)->sounds[m_nextGroundCollision].obj]);
        if (cueObj != 0) {
            cSSXAudio_AvalancheGroundHit_7EF8(cAudioInterface::bxAudio(), cueObj->sndPos);
        }
        m_nextGroundCollision++;
    }
    if (!alive) {
        end();
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", end__16tActiveAvalanche);
#ifdef SKIP_ASM
/**
 * Stops an active avalanche and releases what it holds.
 *
 * Frees the array at +0x8. If the avalanche is running (+0x0), every node in the list from +0x4 is ended with
 * tActiveAvalancheNode::end(node, 1), the running flag is cleared, the audio interface's avalanche sound is switched
 * off (cSSXAudio::Avalanche with 0) and the counter at +0x708 of the AI's +0xA8 object is decremented if non-zero.
 */
void tActiveAvalanche::end()
{
    if (m_activeNodeArray != 0) {
        cMemMan_free(m_activeNodeArray);
        m_activeNodeArray = 0;
    }
    if (*(int*)this != 0) {
        tActiveAvalancheNode* n = m_activeNodeList;
        while (((char*)n) != 0) {
            n->end(true);
            n = (tActiveAvalancheNode*)n->m_next;
        }
        *(int*)this = 0;
        cAudioInterface::bxAudio()->Avalanche(false);
        cDangerMan* dangerMan = SSXApp->Game->AI->DangerMan;
        if (dangerMan->mNumActiveAvalanche != 0) {
            dangerMan->mNumActiveAvalanche = dangerMan->mNumActiveAvalanche - 1;
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", SaveData__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Saves the avalanche data through cAvalanche_SaveData1() three times, for the extensions "xav", "sav" and
 * "gav".
 *
 * The first argument is 1 for "xav" and "sav" and 0 for "gav".
 */
void cAvalanche::SaveData()
{
    cAvalanche_SaveData1(1, "xav");
    cAvalanche_SaveData1(1, "sav");
    cAvalanche_SaveData1(0, "gav");
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", writeData__10cAvalancheiiiPcii);
#ifdef SKIP_ASM
extern "C" void FILESYS_writesync(int handle, int offset, void* data, int size, int prio);

/**
 * Writes @p rows units of @p stride bytes to an open file, reversing the bytes of each unit unless @p direct is set.
 *
 * With @p direct it writes the data as it is; otherwise it copies it into a temporary buffer (operator new tagged
 * "buffer") with each unit's bytes reversed, writes that and frees it. Both paths use FILESYS_writesync with priority
 * 100. cAvalanche_SaveData1 calls it for every field of the avalanche data file, passing direct 1 for the byte-sized
 * packed history records.
 *
 * @param direct  nonzero to write the bytes unchanged; zero to byte-swap each unit
 * @param handle  the file handle
 * @param offset  the file offset to write at
 * @param src  the data
 * @param stride  bytes per unit
 * @param rows  number of units
 * @return the number of bytes written (@p stride * @p rows)
 */
int cAvalanche::writeData(int direct, int handle, int offset, char* src, int stride, int rows)
{
    if (direct) {
        FILESYS_writesync(handle, offset, src, stride * rows, 100);
    } else {
        char* buf = (char*)operator_new(stride * rows, "buffer", 0, 0);
        char* dstCursor = buf;
        for (int i = 0; i < rows; i++) {
            char* end = src + stride;
            char* srcCursor = end;
            while (src != srcCursor) {
                *dstCursor++ = *--srcCursor;
            }
            src = end;
        }
        FILESYS_writesync(handle, offset, buf, stride * rows, 100);
        if (buf != 0) {
            cMemMan_free(buf);
        }
    }
    return stride * rows;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", cAvalanche_SaveData1);
#ifdef SKIP_ASM
int FILESYS_opensync_view(char* name, int mode, int prio, int* fd) __asm__("FILESYS_opensync");


/**
 * Writes the avalanche data of the current location to "<location file>.<name>".
 *
 * File layout: magic 0x2BEEF00 and the data size, then per avalanche, for each node 0xBEEF, the record size,
 * the start position and life x 10-byte packed frames, followed by the collision and ground-collision counts
 * and records (a collision stores its time and its instance's m_RID). Clears the save request
 * cAvalanche::m_Save (On Tour m_Save).
 *
 * @param direct  byte-order flag for the writer cAvalanche::writeData (On Tour: littleEndian); the packed frames
 *                always pass 1
 * @param name  file extension
 */
extern "C" void cAvalanche_SaveData1(int direct, char* name)
{
    if (cAvalanche::m_avalancheList == 0) {
        return;
    }
    int off = 0;
    cBENewRaceInterface* iface = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    char buf[0x100];
    sprintf(buf, "%s.%s", (char*)iface->getLocationFile(iface->getLocationID()), name);
    int fd;
    if (FILESYS_opensync_view(buf, 38, 100, &fd)) {
        tAvalanche* avalanche;
        for (avalanche = cAvalanche::m_avalancheList; avalanche != 0; avalanche = avalanche->m_next) {
            for (tAvalancheNode* node = (avalanche->m_nodeList); node != 0; node = node->m_next) {
                off += 0x10 + (int)node->m_life * 10;
            }
            off += 4;
            int k;
            for (k = 0; k < avalanche->m_numCollisions; k++) {
                off += 8;
            }
            for (k = 0; k < avalanche->m_numGroundCollisions; k++) {
                off += 4;
            }
        }
        int magic = cAvalanche::kFileMagic;
        cAvalanche::writeData(direct, fd, 0, (char*)&magic, 4, 1);
        cAvalanche::writeData(direct, fd, 4, (char*)&off, 4, 1);
        off = 8;
        for (avalanche = cAvalanche::m_avalancheList; avalanche != 0; avalanche = avalanche->m_next) {
            unsigned short header;
            for (tAvalancheNode* node = (avalanche->m_nodeList); node != 0; node = node->m_next) {
                header = 48879;
                off += cAvalanche::writeData(direct, fd, off, (char*)&header, 2, 1);
                header = (int)node->m_life * 10 + 0xC;
                off += cAvalanche::writeData(direct, fd, off, (char*)&header, 2, 1);
                off += cAvalanche::writeData(direct, fd, off, (char*)((float*)&node->m_start), 4, 3);
                off += cAvalanche::writeData(1, fd, off, ((char*)node->m_history), 10, (int)node->m_life);
            }
            header = avalanche->m_numCollisions;
            off += cAvalanche::writeData(direct, fd, off, (char*)&header, 2, 1);
            header = avalanche->m_numGroundCollisions;
            off += cAvalanche::writeData(direct, fd, off, (char*)&header, 2, 1);
            int k;
            for (k = 0; k < avalanche->m_numCollisions; k++) {
                off += cAvalanche::writeData(direct, fd, off, (char*)&avalanche->m_collisions[k].m_time, 4, 1);
                off += cAvalanche::writeData(direct, fd, off, (char*)&avalanche->m_collisions[k].m_inst->m_RID, 4, 1);
            }
            for (k = 0; k < avalanche->m_numGroundCollisions; k++) {
                off += cAvalanche::writeData(direct, fd, off, (char*)&avalanche->m_groundCollisions[k].m_nodeId, 2, 1);
                off += cAvalanche::writeData(direct, fd, off, (char*)&avalanche->m_groundCollisions[k].m_time, 2, 1);
            }
        }
        FILESYS_closesync(fd, 100);
    }
    cAvalanche::m_Save = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", LoadData__10cAvalanche);
#ifdef SKIP_ASM
extern "C" int FILESYS_readsync(int fd, int off, void* data, int size, int prio);
extern "C" void end__10cAvalanche(void);
extern "C" void resolveDataPointers__10cAvalanche(void);

/**
 * Loads the current location's avalanche data file ("<location file>.sav") and resolves it.
 *
 * On a good magic (0x2BEEF00) the whole file is read into a buffer of the stored data size, but size + 8
 * bytes are read into it (header included), so the read runs 8 bytes past the allocation. With a bad magic
 * the file is not closed. Clears cAvalanche::m_Load (On Tour m_Load) and resolves the data pointers.
 */
void cAvalanche::LoadData()
{
    cBENewRaceInterface* iface = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    char buf[0x100];
    sprintf(buf, "%s.%s", (char*)iface->getLocationFile(iface->getLocationID()), "sav");
    cAvalanche::m_resolved = 0;
    cAvalanche::m_badCookie = 1;
    int fd;
    if (FILESYS_opensync_view(buf, 1, 100, &fd)) {
        cAvalanche::end();
        if (cAvalanche::m_filedata != 0 && cAvalanche::m_fileDataDeleteable != 0) {
            cMemMan_free(cAvalanche::m_filedata);
        }
        int* hdr = (int*)operator_new(8, buf, 0, 0);
        FILESYS_readsync(fd, 0, hdr, 8, 100);
        if (hdr[0] != cAvalanche::kFileMagic) {
            if (hdr != 0) {
                cMemMan_free(hdr);
            }
            cAvalanche::m_filedata = 0;
            cAvalanche::m_fileDataDeleteable = 0;
        } else {
            int size = hdr[1];
            if (hdr != 0) {
                cMemMan_free(hdr);
            }
            void* data = operator_new(size, buf, 0, 0);
            cAvalanche::m_fileDataDeleteable = 1;
            cAvalanche::m_filedata = data;
            FILESYS_readsync(fd, 0, data, size + 8, 100);
            FILESYS_closesync(fd, 100);
            cAvalanche::m_badCookie = 0;
        }
    }
    cAvalanche::m_Load = 0;
    cAvalanche::resolveDataPointers();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/avalanche", update__10cAvalanche);
#ifdef SKIP_ASM
struct sAvalancheSlot {
    int active;
    char pad[0x18];
};
extern sAvalancheSlot cAvalanche_m_activeAvalanches[];
extern "C" void calculate__10cAvalanche(void);
extern "C" int triggerAvalanche__10cAvalanchei(int a);
extern "C" void update__16tActiveAvalanche(void* self);

/**
 * Runs the avalanche system for one frame while it is enabled.
 *
 * When enabled (cAvalanche::m_Enable, On Tour m_Enable): recalculates everything when the recalc flag
 * (cAvalanche::m_Recalc) is set and clears it and cAvalanche::m_badCookie; resolves the data pointers; while the
 * trigger flag (cAvalanche::m_Trigger) is set, triggers avalanche cAvalanche::m_AvalancheId (On Tour m_AvalancheId; a
 * negative flag fires once); once pointers are resolved and the update flag (cAvalanche::m_Update) is set, updates all
 * 16 active avalanches (tActiveAvalanche::update, On Tour tActiveAvalanche::update), a negative update flag again
 * counting as one-shot.
 */
void cAvalanche::update()
{
    if (cAvalanche::m_Enable != 0) {
        if (cAvalanche::m_Recalc != 0) {
            cAvalanche::calculate();
            cAvalanche::m_Recalc = 0;
            cAvalanche::m_badCookie = 0;
        }
        cAvalanche::resolveDataPointers();
        if (cAvalanche::m_Trigger != 0) {
            cAvalanche::triggerAvalanche(cAvalanche::m_AvalancheId);
            if (cAvalanche::m_Trigger < 0) {
                cAvalanche::m_Trigger = 0;
            }
        }
        if (cAvalanche::m_Enable != 0 && cAvalanche::m_resolved != 0 && cAvalanche::m_Update != 0) {
            int i;
            for (i = 0; i < 16; i++) {
                update__16tActiveAvalanche(&cAvalanche_m_activeAvalanches[i]);
            }
            if (cAvalanche::m_Update < 0) {
                cAvalanche::m_Update = 0;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", renderLines__20tActiveAvalancheNode);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// t3Vector with EA's inline constructors (On Tour t3Vector(), t3Vector(float, float, float) and its copy
// constructor; the copy constructor makes the by-value returns below go through memory, as in retail).
struct t3VectorCtor : public t3Vector {
    t3VectorCtor() {}
    t3VectorCtor(float ax, float ay, float az)
    {
        x = ax;
        y = ay;
        z = az;
    }
    t3VectorCtor(const t3VectorCtor& o)
    {
        x = o.x;
        y = o.y;
        z = o.z;
    }
};

static inline t3VectorCtor Normalize_8A00(const t3VectorCtor& a)
{
    float len = SqrtF(a.x * a.x + a.y * a.y + a.z * a.z);
    if (len != 0.0f) {
        float inv = 1.0f / len;
        return t3VectorCtor(a.x * inv, a.y * inv, a.z * inv);
    }
    return a;
}

extern tBxVertex vertlist_8A00[] __asm__("vertlist");

// matrix *= matrix through VU0. Declared to return the matrix by value but there is no return statement (g++ 2.95
// accepts it); the ignored by-value result is the unwritten 64-byte call temp in the retail frame.
static inline t4Matrix MulEq_8A00(t4Matrix& a, const t4Matrix& b)
{
    a *= b;
#ifdef HOST
    // clang compiles flowing off the end of a value-returning function to a trap (ud2); g++ 2.95 just returns
    return a;
#endif /* HOST */
}

// Rotate m about axis by angle, keeping its translation.
static inline void Rotate_8A00(t4Matrix& m, const t4Vector& axis, float angle)
{
    t4Matrix old;
    float s;
    float c;
    Mat4CopyVolatile(&old, &m);
    t4Vector trans = old.row[3];
    old.row[3] = t4vect_Origin;
    fSinCos(angle, s, c);
    float t = 1.0f - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    m.row[3].x = 0.0f;
    m.row[3].y = 0.0f;
    m.row[3].z = 0.0f;
    m.row[3].w = 1.0f;
    m.row[3] = trans;
    m.row[0].w = 0.0f;
    m.row[1].w = 0.0f;
    m.row[2].w = 0.0f;
    m.row[0].x = tx * x + c;
    m.row[1].x = tx * y + sz;
    m.row[2].x = tx * z - sy;
    m.row[0].y = ty * x - sz;
    m.row[1].y = ty * y + c;
    m.row[2].y = ty * z + sx;
    m.row[0].z = tz * x + sy;
    m.row[1].z = tz * y - sx;
    m.row[2].z = tz * z + c;
    MulEq_8A00(m, old);
}

static inline void PushRS_8A00(cPS2GraphicsMan* ctx)
{
    ctx->m_pCurrentDrawState[1] = ctx->m_pCurrentDrawState[0];
    ctx->m_pCurrentDrawState++;
}

static inline void SetBits_8A00(unsigned int& w, int mask, int shift, int v)
{
    w = ((int)w & ~mask) | ((v << shift) & mask);
}

/**
 * Debug-draws an active node's recorded path when cAvalanche::m_RenderLines (On Tour m_RenderLines) is set.
 *
 * Walks the avalanche node's packed frames from its start (position deltas x 2, frame colours) into the
 * vertex array vertlist and draws them with the graphics manager's virtual at vtable offset 0x248. The
 * rotation it builds per frame is not used for the vertices.
 *
 */
void tActiveAvalancheNode::renderLines()
{
    tActiveAvalancheNode* node = this;
    if ((node->m_node) == 0) {
        return;
    }
    t4Matrix matrix;
    Mat4CopyVolatile(&matrix, &t4mat_Identity);
    PushRS_8A00(GrMan);
    SetBits_8A00(GrMan->m_pCurrentDrawState->m_bitGroups[1], 0x7C, 2, 1);
    if (cAvalanche::m_RenderLines != 0) {
        int i = 0;
        t4Vector pos = node->m_node->m_start;
        for (; i < (int)(node->m_node)->m_life; i++) {
            t4Vector scratchVec(((node->m_node)->m_history)[i].m_x * 2.0f,
                                    ((node->m_node)->m_history)[i].m_y * 2.0f,
                                    ((node->m_node)->m_history)[i].m_z * 2.0f, 0.0f);
            pos += scratchVec;
            t3VectorCtor n = Normalize_8A00(t3VectorCtor(((node->m_node)->m_history)[i].m_rx * (1.0f / 127.0f),
                                                         ((node->m_node)->m_history)[i].m_ry * (1.0f / 127.0f),
                                                         ((node->m_node)->m_history)[i].m_rz * (1.0f / 127.0f)));
            scratchVec.x = n.x;
            scratchVec.y = n.y;
            scratchVec.z = n.z;
            scratchVec.w = 0.0f;
            Rotate_8A00(matrix, scratchVec, ((node->m_node)->m_history)[i].m_rs * 0.008213315f);
            matrix.row[3] = pos;
            vertlist_8A00[i].r = ((node->m_node)->m_history)[i].m_r;
            vertlist_8A00[i].g = ((node->m_node)->m_history)[i].m_g;
            vertlist_8A00[i].b = ((node->m_node)->m_history)[i].m_b;
            vertlist_8A00[i].p = pos;
        }
        GrMan->RenderLineStrip((int)(node->m_node)->m_life, vertlist_8A00, 0);
    }
    GrMan->m_pCurrentDrawState--;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/avalanche", render__16tActiveAvalanche);
#ifdef SKIP_ASM
struct sAvVert_D8EA8 {
    t4Vector uv;           // 0x0
    int r, g, b, a;             // 0x10
    t4Vector pos;          // 0x20
};
extern sAvVert_D8EA8 D_vtx_D8EA8[] __asm__("collisionvertlist");


/**
 * Renders one active avalanche: its emitters and, in debug mode, its paths and collision lines.
 *
 * For each active node: path lines for the first cAvalanche::m_RenderLines nodes, and
 * cDynamicColourEmitter_render(emitter, 7) when cAvalanche::m_RenderEmitters (On Tour m_RenderEmitters, default 1) is
 * set and the node has an emitter. With cAvalanche::m_RenderLines set it
 * also draws a line from each collision instance to the player's rider, red once the collision time has
 * passed and green before.
 *
 */
void tActiveAvalanche::render()
{
    tActiveAvalanche* slot = this;
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    if (slot->m_avalanche == 0)
        return;
    int i = 0;
    for (tActiveAvalancheNode* n = slot->m_activeNodeList; n != 0; n = n->m_next, i++) {
        if (n->m_node) {
            if (i < cAvalanche::m_RenderLines)
                n->renderLines();
            if (cAvalanche::m_RenderEmitters && n->m_node->m_hasEmitter)
                n->m_emitter.render(7);
        }
    }
    if (cAvalanche::m_RenderLines == 0)
        return;
    for (int j = 0; j < slot->m_avalanche->m_numCollisions; j++) {
        // the instance's position: the translation row of its transform (a float[4] read as a t4Vector)
        t4Vector nodePos = *(t4Vector*)slot->m_avalanche->m_collisions[j].m_inst->m_fmTransform.m[3];
        D_vtx_D8EA8[2 * j].pos = nodePos;
        D_vtx_D8EA8[2 * j].r = slot->m_avalanche->m_collisions[j].m_time < slot->m_currTime ? 0xFF : 0;
        D_vtx_D8EA8[2 * j].g = slot->m_avalanche->m_collisions[j].m_time >= slot->m_currTime ? 0xFF : 0;
        cRider* rider = SSXApp->Game->AI->Riders[0];
        D_vtx_D8EA8[2 * j + 1].pos = *rider->getPosition();
        D_vtx_D8EA8[2 * j + 1].r = slot->m_avalanche->m_collisions[j].m_time < slot->m_currTime ? 0xFF : 0;
        D_vtx_D8EA8[2 * j + 1].g = slot->m_avalanche->m_collisions[j].m_time >= slot->m_currTime ? 0xFF : 0;
    }
    sDrawState* top = ctx->m_pCurrentDrawState;
    unsigned int bits = top->m_bitGroups[1];
    top->m_bitGroups[1] = (bits & 0xFE7FFFFF) | 0x1000000;
    int saved = (bits & 0x1800000) >> 23;
    ctx->RenderLineStrip(slot->m_avalanche->m_numCollisions, (const tBxVertex*)D_vtx_D8EA8, 0);
    ctx->m_pCurrentDrawState->m_bitGroups[1] =
        (ctx->m_pCurrentDrawState->m_bitGroups[1] & 0xFE7FFFFF) | ((saved << 23) & 0x1800000);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/avalanche", render__10cAvalanche);
#ifdef SKIP_ASM
extern "C" void render__16tActiveAvalanche(tActiveAvalanche* slot);

static inline cGameViewMan* getViewMan_9130() { return SSXApp->Game->ViewMan; }

// Sets the 5-bit field at bits 5..9 of the draw state's third bit group.
static inline void setB5_9130(sDrawState* drawState, int v)
{
    drawState->m_bitGroups[2] = (((int)drawState->m_bitGroups[2]) & ~(0x1F << 5)) | ((v << 5) & (0x1F << 5));
}

/**
 * Renders all active avalanches with the current camera's view.
 *
 * Runs when the system is enabled (cAvalanche::m_Enable) and resolved, or when cPathArrow::m_Enable is set: pushes a
 * draw state set up for the camera's matrix, position and rotation and, if enabled, renders the 16 active slots.
 */
void cAvalanche::render()
{
    if ((cAvalanche::m_Enable != 0 && cAvalanche::m_resolved != 0) || cPathArrow::m_Enable != 0)
    {
        cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
        cCamera* camera = getViewMan_9130()->PlayerCamera[getViewMan_9130()->m_uiCurrentView];
        ctx->m_pCurrentDrawState[1] = ctx->m_pCurrentDrawState[0];
        ctx->m_pCurrentDrawState++;
        *ctx->m_pCurrentDrawState = sDrawState::s_defaultDrawState;
        setB5_9130(ctx->m_pCurrentDrawState, 7);
        // Stored through a plain short pointer: retail keeps the view-manager loads below this store.
        short* texid = &ctx->m_pCurrentDrawState->m_textureState.m_texid[0];
        *texid = -1;
        ctx->SetViewportWindow1(getViewMan_9130()->m_ViewRect[getViewMan_9130()->m_uiCurrentView], 1);
        ctx->SetViewportPerspective(camera->View, camera->Near, camera->Far);
        ctx->SetView1(camera->CamMat);
        if (cAvalanche::m_Enable != 0)
        {
            for (int i = 0; i < 16; i++)
                render__16tActiveAvalanche((tActiveAvalanche*)(&cAvalanche_m_activeAvalanches[i]));
        }
        ctx->m_pCurrentDrawState--;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", cAvalanche_addAvalancheNode);
#ifdef SKIP_ASM
#define AV_MIN_D92D0(a, b) ((a) < (b) ? (a) : (b))

/**
 * Adds a node (a falling object) to the avalanche with the given id, creating the avalanche if needed.
 *
 * The new node takes the instance, life/fade-in/fade-out in frames (seconds x 30), the speed, a radius of 0.2
 * x the instance's smallest bound extent and a base type (kScriptType_Permanent gives kBase_Permanent,
 * kScriptType_Bounce kBase_Bounce, else kBase_NoBounce). It is registered in
 * the node table cAvalanche_m_nodeList and its index is written into the instance's m_sRenderFlags ((index << 8) | 2).
 *
 * @param id  avalanche id
 * @param obj  the world instance that falls
 * @param life  life in seconds
 * @param fadeIn  fade-in time in seconds
 * @param fadeOut  fade-out time in seconds
 * @param nodeSpeed  speed (scales the emitter time step)
 * @param type  the instance's kind, mapped to the node's base type
 */
extern "C" void cAvalanche_addAvalancheNode(int id, tInstanceRecord* obj, float life, float fadeIn, float fadeOut,
                                           float nodeSpeed, int type)
{
    tAvalanche* avalanche = cAvalanche::m_avalancheList;
    while (avalanche != 0 && avalanche->m_id != id)
        avalanche = avalanche->m_next;
    if (avalanche == 0) {
        avalanche = new ("Avalanche", 0, 0) tAvalanche;
        // tAvalanche::init(id) (On Tour declares it; inlined). m_next is overwritten right after by the list link.
        avalanche->m_id = id;
        avalanche->m_next = 0;
        avalanche->m_numCollisions = 0;
        avalanche->m_numGroundCollisions = 0;
        avalanche->m_nodeList = 0;
        avalanche->m_next = cAvalanche::m_avalancheList;
        cAvalanche::m_avalancheList = avalanche;
    }
    tAvalancheNode* n = new ("AvalancheNode", 0, 0) tAvalancheNode;
    n->m_next = avalanche->m_nodeList;
    avalanche->m_nodeList = n;
    n->m_speed = nodeSpeed;
    n->m_life = life * 30.0f;
    n->m_fadein = fadeIn * 30.0f;
    n->m_fadeout = fadeOut * 30.0f;
    n->m_instance = obj;
    // The target materialises &n->radius (addiu v1,a0,0x110; swc1 0(v1)): the source bound the field by reference.
    float& radius = n->m_radius;
    radius = AV_MIN_D92D0(AV_MIN_D92D0(AbsF(obj->m_fvMax.m[0] - obj->m_fvMin.m[0]),
                                       AbsF(obj->m_fvMax.m[1] - obj->m_fvMin.m[1])),
                          AbsF(obj->m_fvMax.m[2] - obj->m_fvMin.m[2])) *
             0.2f;
    n->m_history = 0;
    n->m_historyDeleteable = 0;
    switch (type) {
    case tAvalancheNode::kScriptType_Permanent:
        n->m_baseType = tAvalancheNode::kBase_Permanent;
        break;
    case tAvalancheNode::kScriptType_Bounce:
        n->m_baseType = tAvalancheNode::kBase_Bounce;
        break;
    default:
        n->m_baseType = tAvalancheNode::kBase_NoBounce;
        break;
    }
    n->m_hasEmitter = 0;
    n->m_activeNode = 0;
    int idx = cAvalanche::m_numNodes;
    cAvalanche_m_nodeList[idx] = n;
    n->m_instance->m_sRenderFlags = (unsigned char)n->m_instance->m_sRenderFlags;
    n->m_instance->m_sRenderFlags |= (idx << 8) | 2;
    cAvalanche::m_numNodes = idx + 1;
    cAvalanche::m_resolved = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", setAvalancheNodeEmitterData__10cAvalancheP15tInstanceRecordP13tParticleData);
#ifdef SKIP_ASM
/**
 * Sets the emitter parameters of the avalanche node bound to an instance and marks it as having an emitter.
 *
 * Searches every avalanche in cAvalanche::m_avalancheList (linked through +0x8) and each one's node list (+0x4, linked
 * through +0xF4) for the node whose instance (+0xF8) is @p inst. Nodes of type 2 (+0xF0) are left alone; otherwise it
 * sets the emitter flag (+0xF2) to 1 and copies the 0xD8 bytes of @p params over the node's start. Stops at the first
 * match. The world script function SetAvalancheEmitterDataFunc calls it.
 *
 * @param inst  the instance record the node belongs to
 * @param params  the 0xD8-byte emitter parameters to copy
 */
void cAvalanche::setAvalancheNodeEmitterData(tInstanceRecord* inst, tParticleData* params)
{
    for (tAvalanche* group = (tAvalanche*)cAvalanche::m_avalancheList; group != 0; group = group->m_next) {
        for (tAvalancheNode* n = (group->m_nodeList); n != 0; n = n->m_next) {
            if (n->m_instance == inst) {
                if (n->m_baseType == tAvalancheNode::kBase_Permanent) return;
                n->m_hasEmitter = 1;
                n->m_data = *params;
                return;
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/avalanche", calculate__10tAvalanche);
#ifdef SKIP_ASM
/**
 * Runs tAvalancheNode::calculate() on every node of the avalanche, following each node's next link (+0xF4).
 */
void tAvalanche::calculate()
{
    tAvalancheNode* n = m_nodeList;
    while (((void*)n) != 0) {
        n->calculate(this);
        n = (tAvalancheNode*)((void*)n->m_next);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", getNode__10tAvalancheP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Returns the node of this avalanche bound to an instance, or 0.
 *
 * Walks the node list (m_nodeList, linked through m_next) for the node whose m_instance is @p id. Nothing in the
 * retail code references it.
 *
 * @param id  the instance record to look for
 * @return the matching node, or 0
 */
tAvalancheNode* tAvalanche::getNode(tInstanceRecord* id)
{
    for (tAvalancheNode* n = m_nodeList; n != 0; n = n->m_next) {
        if (n->m_instance == id) {
            return n;
        }
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/avalanche", calculate__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Recalculates every avalanche, then saves and reloads the data file.
 *
 * Ends the active avalanches, runs tAvalanche::calculate on each, then cAvalanche::SaveData and
 * cAvalanche::LoadData.
 */
void cAvalanche::calculate()
{
    cAvalanche::end();
    for (tAvalanche* avalanche = cAvalanche::m_avalancheList; avalanche != 0; avalanche = avalanche->m_next) {
        avalanche->calculate();
    }
    cAvalanche::SaveData();
    cAvalanche::LoadData();
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", addGroundCollision__10tAvalancheiP14tAvalancheNode);
#ifdef SKIP_ASM
/**
 * Records a ground collision in this avalanche's table: a time and the position of @p stop in the node list.
 *
 * Does nothing once m_numGroundCollisions reaches 64. Otherwise counts the nodes from m_nodeList up to @p stop
 * (through m_next) and stores (@p time, that index) as the next m_groundCollisions entry. tAvalancheNode::calculate
 * calls it; the entries are later sorted with compareAvalancheGroundCollisions.
 *
 * @param time  the time to record (stored as a short)
 * @param stop  the node that hit the ground
 */
void tAvalanche::addGroundCollision(int time, tAvalancheNode* stop)
{
    if (m_numGroundCollisions < 64) {
        int depth = 0;
        tAvalancheNode* node = m_nodeList;
        while (node != 0 && node != stop) {
            depth++;
            node = node->m_next;
        }
        m_groundCollisions[m_numGroundCollisions].m_time = time;
        m_groundCollisions[m_numGroundCollisions].m_nodeId = depth;
        m_numGroundCollisions++;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", triggerAvalanche__10cAvalanchei);
#ifdef SKIP_ASM
extern tActiveAvalancheNode D_act_D97A8[] __asm__("cAvalanche_m_activeNodes");

extern tActiveAvalanche D_slots_D97A8[] __asm__("cAvalanche_m_activeAvalanches");

/**
 * Starts the avalanche with the given id in a free active slot.
 *
 * Gives each of its nodes a free active node from the 64-entry pool (position, rotation, scale, and for nodes
 * with an emitter a reset emitter in the snow-flake colour), builds the node array, calls cSSXAudio::Avalanche(sound
 * manager, 1) and counts the avalanche in the danger manager (mNumActiveAvalanche).
 *
 * @param id  avalanche id
 * @return the slot index (0-15), or 0x80000000 when the id is unknown, already active, or no slot or node is
 *         free
 */
int cAvalanche::triggerAvalanche(int id)
{
    cAvalanche::resolveDataPointers();
    for (tAvalanche* avalanche = cAvalanche::m_avalancheList; avalanche != 0; avalanche = avalanche->m_next) {
        if (avalanche->m_id != id)
            continue;
        for (int j = 0; j < 16; j++) {
            if ((D_slots_D97A8[j].m_avalanche) == avalanche)
                return (int)0x80000000;
        }
        tActiveAvalanche* slot = D_slots_D97A8;
        for (int i = 0; i < 16; i++, slot++) {
            if ((slot->m_avalanche) != 0)
                continue;
            slot->m_avalanche = avalanche;
            slot->m_activeNodeList = 0;
            slot->m_currTime = 0.0f;
            slot->m_nextCollision = 0;
            slot->m_nextGroundCollision = 0;
            tActiveAvalancheNode* act = D_act_D97A8;
            int k = 0;
            for (tAvalancheNode* n = (avalanche->m_nodeList); n != 0; n = n->m_next) {
                for (; k < cAvalanche::kMaxActiveNodes; k++, act++) {
                    if ((act->m_node) == 0) {
                        act->m_node = n;
                        n->m_activeNode = act;
                        act->m_next = (slot->m_activeNodeList);
                        slot->m_activeNodeList = act;
                        act->m_lastKeyFrame = 0;
                        act->m_lastKeyFramePosition = n->m_start;
                        Mat4CopyVolatile(&act->m_lastKeyFrameRotation, &t4mat_Identity);
                        act->m_updateEmitters = 0;
                        {
                            // the instance transform's translation row
                            t4Vector objPosition = *(t4Vector*)&n->m_instance->m_fmTransform.m[3][0];
                            act->m_position = objPosition;
                        }
                        Mat4CopyVolatile(&act->m_rotation, &t4mat_Identity);
                        act->m_colour = t4Vector(1.0f, 1.0f, 1.0f, 1.0f);
                        act->calculateScale(0.0f);
                        if (n->m_hasEmitter) {
                            act->m_emitter.reset();
                            act->m_emitter.setupEmitter((tParticleData*)n, 2.0f);
                            act->m_emitter.m_IsAvalanche = 1;
                            float flakeRed = cRenderStateMan::SnowFlakeColourR(0);
                            float gg = cRenderStateMan::SnowFlakeColourG(0);
                            float flakeBlue = cRenderStateMan::SnowFlakeColourB(0);
                            act->m_emitter.m_emitter.C0 = t4Vector(flakeRed, gg, flakeBlue, 0.0f);
                        }
                        break;
                    }
                }
                if (k == cAvalanche::kMaxActiveNodes) {
                    slot->m_avalanche = 0;
                    for (act = (slot->m_activeNodeList); act != 0; act = act->m_next) {
                        if ((act->m_node))
                            (act->m_node)->m_activeNode = 0;
                        act->m_node = 0;
                    }
                    return (int)0x80000000;
                }
            }
            slot->buildArray();
            cAudioInterface::bxAudio()->Avalanche(true);
            (SSXApp->Game->AI->DangerMan->mNumActiveAvalanche)++;
            return slot - D_slots_D97A8;
        }
    }
    return (int)0x80000000;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", end__10cAvalanche);
#ifdef SKIP_ASM
// cAvalanche_m_activeAvalanches as its real type (cAvalanche::update declares it earlier in the unit with its own
// element type).
extern tActiveAvalanche activeAvalanchesForEnd[] __asm__("cAvalanche_m_activeAvalanches");

static inline void freeSlot_9A80(tActiveAvalanche* slot)
{
    if (slot->m_avalanche != 0) {
        slot->end();
    }
}

/**
 * Stops all active avalanches and, for loaded data, drops each node's owned frame history.
 */
void cAvalanche::end()
{
    int i;
    for (i = 0; i < 16; i++) {
        freeSlot_9A80(&activeAvalanchesForEnd[i]);
    }
    if (cAvalanche::m_fileDataDeleteable != 0) {
        for (tAvalanche* avalanche = cAvalanche::m_avalancheList; avalanche != 0; avalanche = avalanche->m_next) {
            for (tAvalancheNode* n = avalanche->m_nodeList; n != 0; n = n->m_next) {
                if (n->m_historyDeleteable != 0 && n->m_history != 0) {
                    cMemMan_free(n->m_history);
                }
                n->m_historyDeleteable = 0;
                n->m_history = 0;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", reset__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Deletes all avalanches and nodes and frees the loaded avalanche data.
 *
 * Also clears the node table and its count and the resolved flag. A static method (as in On Tour).
 */
void cAvalanche::reset()
{
    cAvalanche::end();
    tAvalanche* avalanche = cAvalanche::m_avalancheList;
    while (avalanche != 0) {
        tAvalanche* cur = avalanche;
        tAvalancheNode* n = avalanche->m_nodeList;
        while (n != 0) {
            tAvalancheNode* next = n->m_next;
            operator_delete((int*)n);
            n = next;
        }
        avalanche = avalanche->m_next;
        operator_delete((int*)cur);
    }
    cAvalanche::m_avalancheList = 0;
    cAvalanche::m_numNodes = 0;
    memset(cAvalanche_m_nodeList, 0, 0x400);
    if (cAvalanche::m_filedata != 0 && cAvalanche::m_fileDataDeleteable != 0) {
        cMemMan_free(cAvalanche::m_filedata);
        cAvalanche::m_filedata = 0;
        cAvalanche::m_fileDataDeleteable = 0;
    }
    cAvalanche::m_resolved = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", getTransform__10cAvalancheP15tInstanceRecordR8t4Matrix);
#ifdef SKIP_ASM
/**
 * Builds the world transform of the active avalanche node bound to an instance.
 *
 * Searches the 64 cAvalanche_m_activeNodes for one whose node (m_node) has instance (m_instance) @p id, then writes
 * its m_rotation scaled by its m_objectScale to @p out with m_position as row 3. Leaves @p out unchanged when there is
 * no match. cObjectInterface_getAvaSplineTransform (util/objectinterface) forwards to it.
 *
 * @param id  the instance record to look for
 * @param out  receives the transform
 */
void cAvalanche::getTransform(tInstanceRecord* id, t4Matrix& out)
{
    int i;
    for (i = 0; i < 64; i++) {
        tActiveAvalancheNode* node = &cAvalanche_m_activeNodes[i];
        if (node->m_node != 0 && node->m_node->m_instance == id) {
            Mat4CopyVolatile(&out, &node->m_rotation);
            Mat4ScaleVolatile(&out, &out, node->m_objectScale);
            out.row[3] = node->m_position;
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", writeToReplayFrame__10cAvalancheP15cReplayFramePtr);
#ifdef SKIP_ASM
struct cAvalanche_writeToReplayFrame_sSlot {
    int* av;
    int pad4[5];
    float t;
    int isActive() { return av != 0; }
};
extern cAvalanche_writeToReplayFrame_sSlot cAvalanche_m_activeAvalanches_9CB0[16] __asm__("cAvalanche_m_activeAvalanches");

struct cAvalanche_writeToReplayFrame_sSave {
    int ids[16];
    float times[16];
};

/**
 * Writes the avalanche replay state to a replay stream: the id and current time of each of the 16 active-avalanche
 * slots.
 *
 * For each slot of cAvalanche_m_activeAvalanches it stores the avalanche's id (first word of the slot's avalanche) or
 * -1 when the slot is empty, and the slot's time (+0x18) or 0. The 0x80-byte block goes out through the stream's first
 * virtual function (data, size). cReplay::saveFrame calls it.
 *
 * @param stream  the replay stream
 */
void cAvalanche::writeToReplayFrame(cReplayFramePtr* stream)
{
    cAvalanche_writeToReplayFrame_sSave state;
    for (int i = 0; i < 16; i++) {
        state.ids[i] = cAvalanche_m_activeAvalanches_9CB0[i].isActive() ? *cAvalanche_m_activeAvalanches_9CB0[i].av : -1;
        state.times[i] = cAvalanche_m_activeAvalanches_9CB0[i].isActive() ? cAvalanche_m_activeAvalanches_9CB0[i].t : 0.0f;
    }
    stream->write((const char*)&state, 0x80);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/avalanche", readFromReplayFrame__10cAvalancheP15cReplayFramePtr);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sFrame_RR {
    char b[96];
};
// cAvalanche_m_activeAvalanches as its real type (cAvalanche::update declares it earlier in the unit with its own
// view).
extern tActiveAvalanche D_slots_RR[] __asm__("cAvalanche_m_activeAvalanches");
sFrame_RR getFrameData_RR(void* self, float t) __asm__("tActiveAvalancheNode_getFrameData");

static inline tActiveAvalanche* slots_RR()
{
    return D_slots_RR;
}

static inline void clearSlot_RR(tActiveAvalanche* s)
{
    if (s->m_avalanche != 0) {
        s->end();
    }
}

/**
 * Restores the active avalanches from a replay frame.
 *
 * Static: reads 16 avalanche ids and 16 times (0x80 bytes) from @p stream (its read, virtual slot 2). Each id of 0
 * or more is re-triggered and wound to its time: node scales and frames are recomputed (emitter nodes re-emit) and
 * the slot's collision cursors (m_nextCollision, m_nextGroundCollision) skip events already past.
 *
 * @param stream  the replay frame
 */
void cAvalanche::readFromReplayFrame(cReplayFramePtr* stream)
{
    struct {
        int ids[16];
        float times[16];
    } buf;
    int i;
    for (i = 0; i < 16; i++) {
        clearSlot_RR(&slots_RR()[i]);
    }
    {
        stream->read((char*)buf.ids, 0x80);
    }
    for (i = 0; i < 16; i++) {
        if (buf.ids[i] >= 0) {
            int n = cAvalanche::triggerAvalanche(buf.ids[i]);
            if (n >= 0) {
                tActiveAvalanche* slot = &slots_RR()[n];
                slot->m_currTime = buf.times[i];
                if (buf.times[i] != 0.0f) {
                    tActiveAvalancheNode* activeNode = slot->m_activeNodeList;
                    while (activeNode != 0) {
                        if (activeNode->m_node->m_hasEmitter != 0) {
                            activeNode->m_updateEmitters = 1;
                        }
                        activeNode->calculateScale(buf.times[i]);
                        getFrameData_RR(activeNode, slot->m_currTime);
                        activeNode = activeNode->m_next;
                    }
                    while (slot->m_nextCollision < slot->m_avalanche->m_numCollisions
                           && slot->m_avalanche->m_collisions[slot->m_nextCollision].m_time <= slot->m_currTime) {
                        slot->m_nextCollision++;
                    }
                    while (slot->m_nextGroundCollision < slot->m_avalanche->m_numGroundCollisions
                           && (float)slot->m_avalanche->m_groundCollisions[slot->m_nextGroundCollision].m_time
                                  <= slot->m_currTime) {
                        slot->m_nextGroundCollision++;
                    }
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", cAvalanche_resolve);
#ifdef SKIP_ASM
/**
 * Installs a loaded avalanche data chunk as the current avalanche file.
 *
 * Calls cAvalanche::reset, frees cAvalanche::m_filedata if it is deletable, then stores @p data as the (non-deletable)
 * file. A file whose first word is not 0x2BEEF00 is dropped and cAvalanche::m_badCookie is set; otherwise the flag is
 * cleared and cAvalanche::resolveDataPointers fixes up the file.
 *
 * @param data  the loaded avalanche chunk
 */
extern "C" void cAvalanche_resolve(void* data)
{
    cAvalanche::reset();
    if (cAvalanche::m_filedata != 0 && cAvalanche::m_fileDataDeleteable != 0) {
        cMemMan_free(cAvalanche::m_filedata);
    }
    cAvalanche::m_filedata = data;
    cAvalanche::m_fileDataDeleteable = 0;
    if (*(int*)data != cAvalanche::kFileMagic) {
        cAvalanche::m_filedata = 0;
        cAvalanche::m_badCookie = 1;
    } else {
        cAvalanche::m_badCookie = 0;
        cAvalanche::resolveDataPointers();
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", resolveDataPointers__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Points the avalanche nodes at their records in the loaded data file.
 *
 * Once per load: each node gets its start position and a borrowed pointer to its packed frames (an owned one
 * is freed first); each avalanche reads its collision times (instances cleared) and ground collisions. The
 * collision count is then set back to 0, so the loaded collisions are not used.
 */
void cAvalanche::resolveDataPointers()
{
    if (cAvalanche::m_avalancheList == 0)
        return;
    if (cAvalanche::m_filedata == 0)
        return;
    if (cAvalanche::m_resolved != 0)
        return;
    // ORIGINAL-PTR: the loaded avalanche file is a packed byte stream read through a byte cursor: the cookie and a
    // word, then per node a word, its start (3 floats) and m_life x 10 bytes of packed frames, per avalanche the two
    // halfword counts, 8-byte collision records and 4-byte ground collision records.
    char* cursor = (char*)cAvalanche::m_filedata + 8;
    for (tAvalanche* avalanche = cAvalanche::m_avalancheList; avalanche != 0; avalanche = avalanche->m_next) {
        for (tAvalancheNode* n = avalanche->m_nodeList; n != 0; n = n->m_next) {
            cursor += 4;
            float* start = (float*)cursor;
            n->m_start = t4Vector(start[0], start[1], start[2], 1.0f);
            cursor += 12;
            if (n->m_historyDeleteable && n->m_history)
                cMemMan_free(n->m_history);
            n->m_history = (tAvalanchePackedFrameData*)cursor;
            n->m_historyDeleteable = 0;
            cursor += (int)n->m_life * 10;
        }
        avalanche->m_numCollisions = *(unsigned short*)cursor;
        cursor += 2;
        avalanche->m_numGroundCollisions = *(unsigned short*)cursor;
        cursor += 2;
        for (int i = 0; i < avalanche->m_numCollisions; i++) {
            avalanche->m_collisions[i].m_time = *(float*)cursor;
            avalanche->m_collisions[i].m_inst = 0;
            cursor += 8;
        }
        for (int j = 0; j < avalanche->m_numGroundCollisions; j++) {
            avalanche->m_groundCollisions[j].m_nodeId = *(unsigned short*)cursor;
            cursor += 2;
            avalanche->m_groundCollisions[j].m_time = *(unsigned short*)cursor;
            cursor += 2;
        }
        avalanche->m_numCollisions = 0;
    }
    cAvalanche::m_resolved = 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", cAvalanche_getAvalancheDataByPosition);
#ifdef SKIP_ASM
// t4Vector with EA's inline constructors (On Tour t4Vector(), t4Vector(const float&, ...)).
struct sVec4_A1C0 : public t4Vector {
    sVec4_A1C0() {}
    sVec4_A1C0(const float& ax, const float& ay, const float& az, const float& aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};
struct sAvInfo_A1C0 {
    sVec4_A1C0 center;          // 0x0
    float total;                // 0x10
    float minDist;              // 0x14
    int count;                  // 0x18
    bool any;                   // 0x1C
};
extern sVec4_A1C0 t4vect_Zero_view __asm__("t4vect_Zero");
// cAvalanche_m_activeAvalanches as its real type (cAvalanche::update declares it earlier in the unit with its own
// view).
extern tActiveAvalanche activeAvalanches_A1C0[] __asm__("cAvalanche_m_activeAvalanches");

// PORT: PS2-only VU0 inline asm (vector subtract).
static inline sVec4_A1C0 vSub_A1C0(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    sVec4_A1C0 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
#else
    sVec4_A1C0 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Gathers the active avalanche nodes near a position: their average position and scale, the nearest distance, their
 * count and whether any is a type-2 node.
 *
 * Walks each in-use slot of cAvalanche_m_activeAvalanches and its active-node list (m_activeNodeList, linked through
 * m_next), skipping nodes without a source node (m_node). Every node whose 4-component distance from (@p position, 1)
 * is below 225000000 is summed: m_position into +0x0, m_objectScale into +0x10, count +0x18, and the type-2 flag
 * (+0x1C, source node m_baseType == 2). +0x14 gets the smallest distance (999999 when none). The sums are then divided
 * by the count.
 *
 * Likely bug: the threshold 225000000 is 15000 squared but is compared with a plain distance. With no node in range it
 * divides by a zero count. Callers: cDangerMan::CalcAppliedDangerLevel and two
 * functions of src/sound/soundsys.cpp.
 *
 * @param position  the position to measure from
 * @return the 0x20-byte summary: average position, average scale, nearest distance, node count, type-2 flag
 */
extern "C" sAvInfo_A1C0 cAvalanche_getAvalancheDataByPosition(t3Vector position)
{
    sAvInfo_A1C0 posData;
    posData.center = t4vect_Zero_view;
    posData.minDist = 999999.0f;
    posData.count = 0;
    posData.total = 0.0f;
    posData.any = false;
    for (int i = 0; i < 16; i++) {
        tActiveAvalanche* activeSlot = &activeAvalanches_A1C0[i];
        if (activeSlot->m_avalanche == 0)
            continue;
        for (tActiveAvalancheNode* n = activeSlot->m_activeNodeList; n != 0; n = n->m_next) {
            if (n->m_node == 0)
                continue;
            sVec4_A1C0 offset = vSub_A1C0(sVec4_A1C0(position.x, position.y, position.z, 1.0f), n->m_position);
            float dist = Vec4Length(offset);
            if (dist < 225000000.0f) {
                posData.center += n->m_position;
                posData.total += n->m_objectScale;
                posData.minDist = MinOf(posData.minDist, dist);
                posData.any |= n->m_node->m_baseType == tAvalancheNode::kBase_Permanent;
                posData.count++;
            }
        }
    }
    posData.center /= (float)posData.count;
    posData.total = posData.total / (float)posData.count;
    return posData;
}
#endif
