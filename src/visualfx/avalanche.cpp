#include "common.h"
#include "minmax.h"
#include "ai/ai.h"
#include "ai/dangerman.h"
#include "ai/rider.h"
#include "be/be.h"
#include "be/beintnewrace.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "camera/camera.h"
#include "ealib/filesys.h"
#include "intersect/bxnash.h"
#include "intersect/intersectinfo.h"
#include "intersect/worldsphere.h"
#include "libc.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "object/animobject.h"
#include "object/instancenode.h"
#include "render/2drender.h"
#include "render/graphicsman.h"
#include "render/particle.h"
#include "render/ps2graphicsman.h"
#include "replay/frameptr.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "visualfx/angerfx_classes.h"
#include "visualfx/avalanche.h"
#include "visualfx/renderstateman.h"
#include "world/instancerecord.h"
#include "world/patchrecord.h"
#include "world/world.h"
#include "world/worldrecords.h"

extern "C" int FILESYS_readsync(int handle, int offset, void* data, int size, int priority);
extern "C" void FILESYS_writesync(int handle, int offset, void* data, int size, int priority);

const float kKeyFrameHertz = 30.0f;             // the frames of a node's history in a second
const float kAvalancheResolutionUnits = 2.0f;   // what one in a frame's position stands for
const float kMaxTurnInFrame = 2.0943951f;       // what 255 in a frame's turn stands for: 120 degrees

// For the menu's lines: a node's path, and from the objects an avalanche hits to the player.
extern tBxVertex vertlist[2048];
extern tBxVertex collisionvertlist[64];

#define MIN(a, b) ((a) < (b) ? (a) : (b))

static inline float min(float a, float b) { return a < b ? a : b; }

//100%
INCLUDE_ASM("visualfx/avalanche", setPositionOffset__25tAvalanchePackedFrameDatafff);
#ifdef SKIP_ASM
void tAvalanchePackedFrameData::setPositionOffset(float x, float y, float z)
{
    m_x = (int)x;
    m_y = (int)y;
    m_z = (int)z;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", setColour__25tAvalanchePackedFrameDatafff);
#ifdef SKIP_ASM
void tAvalanchePackedFrameData::setColour(float r, float g, float b)
{
    r *= cAvalanche::m_Brightness;
    g *= cAvalanche::m_Brightness;
    b *= cAvalanche::m_Brightness;
    r = bracket(0.0f, r, 1.0f);
    g = bracket(0.0f, g, 1.0f);
    b = bracket(0.0f, b, 1.0f);
    m_r = (int)(r * 255.0f);
    m_g = (int)(g * 255.0f);
    m_b = (int)(b * 255.0f);
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", setRotation__25tAvalanchePackedFrameDataffff);
#ifdef SKIP_ASM
// An axis, and how far in the frame: 1 is kMaxTurnInFrame.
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
// For qsort: by time.
extern "C" int compareAvalancheCollisions(const void* lhs, const void* rhs)
{
    float a = ((const tAvalancheCollision*)lhs)->m_time;
    float b = ((const tAvalancheCollision*)rhs)->m_time;
    if (a < b) return -1;
    if (b < a) return 1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", compareAvalancheGroundCollisions);
#ifdef SKIP_ASM
extern "C" int compareAvalancheGroundCollisions(const void* lhs, const void* rhs)
{
    unsigned short a = ((const tAvalancheGroundCollision*)lhs)->m_time;
    unsigned short b = ((const tAvalancheGroundCollision*)rhs)->m_time;
    if (a < b) return -1;
    return b < a;
}
#endif

#if !RETAIL_VTABLES
__attribute__((aligned(16))) char cAvalanche_m_activeNodesStorage[64 * sizeof(tActiveAvalancheNode)]
    __asm__("cAvalanche_m_activeNodes");
#endif /* RETAIL_VTABLES */

//100%
INCLUDE_ASM("visualfx/avalanche", getFrameData__20tActiveAvalancheNodef);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// FAKEMATCH: the empty RELEASE_ASSERT in the emitter's loop, perhaps EA's own but unconfirmed; without it 92 % match.
#define RELEASE_ASSERT(condition) do { } while (0)

tAvalancheFrameData tActiveAvalancheNode::getFrameData(float time)
{
    calculateScale(time);
    float ticktime = time * kKeyFrameHertz;
    int frame = (int)ticktime;
    float blend = ticktime - (float)frame;
    if (frame >= (int)m_node->m_life - 1) {
        blend = 1.0f;
        frame = (int)m_node->m_life - 2;
    }
    float iblend = 1.0f - blend;
    if (frame != m_lastKeyFrame) {
        if (frame == 0) {
            rewind(m_node);
        } else {
            if (frame < m_lastKeyFrame) rewind(m_node);
            float utime = 0.0f;
            while (m_lastKeyFrame != frame) {
                if (m_updateEmitters) {
                    // The powder thrown up on the way to where a replay goes on.
                    while ((int)(utime * kKeyFrameHertz) == m_lastKeyFrame) {
                        float uticktime = utime * kKeyFrameHertz;
                        int uframe = (int)uticktime;
                        float ublend = uticktime - (float)uframe;
                        if (uframe >= (int)m_node->m_life - 1) {
                            ublend = 1.0f;
                            uframe = (int)m_node->m_life - 2;
                        }
                        float uiblend = 1.0f - ublend;
                        utime = min(utime + cAvalanche::m_UpdateTimeStep * m_node->m_speed,
                                    m_node->m_life * (1.0f / kKeyFrameHertz));
                        if (!(uticktime < m_node->m_life)) break;
                        RELEASE_ASSERT(uframe + 1 < (int)m_node->m_life);
                        t4Vector position = t4Vector(m_node->m_history[uframe].m_x * ublend * kAvalancheResolutionUnits,
                                                     m_node->m_history[uframe].m_y * ublend * kAvalancheResolutionUnits,
                                                     m_node->m_history[uframe].m_z * ublend * kAvalancheResolutionUnits,
                                                     0.0f) + m_lastKeyFramePosition;
                        t4Vector colour = t4Vector((m_node->m_history[uframe].m_r * uiblend
                                                    + m_node->m_history[uframe + 1].m_r * ublend) * (1.0f / 128.0f),
                                                   (m_node->m_history[uframe].m_g * uiblend
                                                    + m_node->m_history[uframe + 1].m_g * ublend) * (1.0f / 128.0f),
                                                   (m_node->m_history[uframe].m_b * uiblend
                                                    + m_node->m_history[uframe + 1].m_b * ublend) * (1.0f / 128.0f),
                                                   m_emitterAlphaScale) * cAvalanche::m_PatchColourScale2;
                        m_emitter.m_emitter.Cr0.w = m_emitterAlphaScale;
                        m_emitter.update(&position, &t4vect_Zero, &colour, uticktime < m_node->m_life, 1.0f / 60.0f);
                    }
                }
                m_lastKeyFramePosition += t4Vector(m_node->m_history[m_lastKeyFrame].m_x * kAvalancheResolutionUnits,
                                                   m_node->m_history[m_lastKeyFrame].m_y * kAvalancheResolutionUnits,
                                                   m_node->m_history[m_lastKeyFrame].m_z * kAvalancheResolutionUnits,
                                                   0.0f);
                t4Vector axis(!t3Vector(m_node->m_history[m_lastKeyFrame].m_rx * (1.0f / 127.0f),
                                        m_node->m_history[m_lastKeyFrame].m_ry * (1.0f / 127.0f),
                                        m_node->m_history[m_lastKeyFrame].m_rz * (1.0f / 127.0f)), 0.0f);
                m_lastKeyFrameRotation.preRotate(axis, m_node->m_history[m_lastKeyFrame].m_rs
                                                       * (kMaxTurnInFrame * (1.0f / 255.0f)));
                m_lastKeyFrame++;
            }
            m_updateEmitters = 0;
        }
    }
    tAvalancheFrameData data;
    data.m_position = t4Vector(m_node->m_history[frame].m_x * blend * kAvalancheResolutionUnits,
                               m_node->m_history[frame].m_y * blend * kAvalancheResolutionUnits,
                               m_node->m_history[frame].m_z * blend * kAvalancheResolutionUnits, 0.0f)
                      + m_lastKeyFramePosition;
    data.m_colour = t4Vector((m_node->m_history[frame].m_r * iblend + m_node->m_history[frame + 1].m_r * blend)
                                 * (1.0f / 128.0f),
                             (m_node->m_history[frame].m_g * iblend + m_node->m_history[frame + 1].m_g * blend)
                                 * (1.0f / 128.0f),
                             (m_node->m_history[frame].m_b * iblend + m_node->m_history[frame + 1].m_b * blend)
                                 * (1.0f / 128.0f),
                             m_emitterAlphaScale) * cAvalanche::m_PatchColourScale2;
    data.m_rotation = m_lastKeyFrameRotation;
    t4Vector axis(!t3Vector(m_node->m_history[frame].m_rx * (1.0f / 127.0f),
                            m_node->m_history[frame].m_ry * (1.0f / 127.0f),
                            m_node->m_history[frame].m_rz * (1.0f / 127.0f)));
    data.m_rotation.preRotate(axis, blend * (m_node->m_history[frame].m_rs * kMaxTurnInFrame) * (1.0f / 255.0f));
    return data;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", getColour__10cAvalancheP15tInstanceRecord);
#ifdef SKIP_ASM
// The colour of a node, alpha first. Nothing calls it.
t4Vector cAvalanche::getColour(tInstanceRecord* inst)
{
    tAvalancheNode* node = m_nodeList[inst->m_sRenderFlags >> 8];
    tActiveAvalancheNode* activeNode = node->m_activeNode;
    if (activeNode) {
        return t4Vector(activeNode->m_colour.w, activeNode->m_colour.x, activeNode->m_colour.y,
                        activeNode->m_colour.z);
    }
    if (node->m_history) {
        return t4Vector(1.0f, node->m_history->m_r * (1.0f / 128.0f), node->m_history->m_g * (1.0f / 128.0f),
                        node->m_history->m_b * (1.0f / 128.0f)) * m_PatchColourScale2;
    }
    return t4vect_Origin;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", _$_10cAvalanche);
#ifdef SKIP_ASM
cAvalanche::~cAvalanche()
{
    reset();
    for (int i = 0; i < kMaxActiveNodes; i++) m_activeNodes[i].m_emitter.purge(true);
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", init__10cAvalanche);
#ifdef SKIP_ASM
// The lines are black and white by turns, and yellow (of which render changes the red and the green).
void cAvalanche::init()
{
    for (int i = 0; i < 2048; i++) {
        int shade = (i & 1) ? 255 : 0;
        vertlist[i].a = 255;
        vertlist[i].r = shade;
        vertlist[i].g = shade;
        vertlist[i].b = shade;
        vertlist[i].one = 1.0f;
        vertlist[i].pad = 0.0f;
        vertlist[i].u = 0.0f;
        vertlist[i].v = 0.0f;
    }
    for (int i = 0; i < 32; i++) {
        collisionvertlist[i].a = 255;
        collisionvertlist[i].r = 255;
        collisionvertlist[i].g = 255;
        collisionvertlist[i].b = 0;
        collisionvertlist[i].one = 1.0f;
        collisionvertlist[i].pad = 0.0f;
        collisionvertlist[i].u = 0.0f;
        collisionvertlist[i].v = 0.0f;
    }
    m_numNodes = 0;
    memset(m_nodeList, 0, sizeof(m_nodeList));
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

static inline bool isBadVector(t4Vector& v)
{
    return isBadFloat(&v.x) || isBadFloat(&v.y) || isBadFloat(&v.z) || isBadFloat(&v.w);
}

// Slows a node down to m_MaxVelocity; one whose velocity has gone wrong goes on with any.
void tAvalancheNode::fixVelocity(t4Vector& velocity)
{
    if (cAvalanche::m_MaxVelocity < Vec4Length(velocity))
        velocity = Vec4Normalize(velocity) * cAvalanche::m_MaxVelocity;
    if (isBadVector(velocity)) velocity = t4Vector(10.0f, 10.0f, 10.0f, 0.0f);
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
    m_start = t4Vector(as4Matrix(m_instance->m_fmTransform).getOffset());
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
            if ((int)nash->staticObjectIntersect(sphere, hit, true) > 0 && hit.Inst != 0) {
                if (avalanche->m_numCollisions < 32 && hasAnimationChannels(hit.Inst)) {
                    int k;
                    for (k = 0; k < avalanche->m_numCollisions; k++) {
                        if (avalanche->m_collisions[k].m_inst == hit.Inst)
                            break;
                    }
                    if (k == avalanche->m_numCollisions) {
                        avalanche->m_collisions[k].m_time = step * (1.0f / kKeyFrameHertz);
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
                    spin = MinOf(spin, kMaxTurnInFrame);
                }
            }
            cWorldSphere groundSphere(position, radius, 0);
            dist = nash->terrainIntersect(groundSphere, hit, 0);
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
                spin = MinOf(spin, kMaxTurnInFrame);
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
        m_history[step].setRotation(rotation.x, rotation.y, rotation.z, rotation.w * (1.0f / kMaxTurnInFrame));
        t4Vector offset;
        offset.x = (position.x - start.x) * 0.5f;
        offset.y = (position.y - start.y) * 0.5f;
        offset.z = (position.z - start.z) * 0.5f;
        offset.w = 0.0f;
        if (Vec4Length(offset) > 120.0f)
            offset = Vec4Normalize(offset) * 120.0f;
        m_history[step].setPositionOffset(offset.x, offset.y, offset.z);
        position = start + t4Vector(m_history[step].m_x * kAvalancheResolutionUnits,
                                    m_history[step].m_y * kAvalancheResolutionUnits,
                                    m_history[step].m_z * kAvalancheResolutionUnits, 0.0f);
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
    qsort(avalanche->m_collisions, avalanche->m_numCollisions, sizeof(tAvalancheCollision),
          compareAvalancheCollisions);
    qsort(avalanche->m_groundCollisions, avalanche->m_numGroundCollisions, sizeof(tAvalancheGroundCollision),
          compareAvalancheGroundCollisions);
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", calculateScale__20tActiveAvalancheNodef);
#ifdef SKIP_ASM
// The powder comes in over the fade-in; over the fade-out it goes and the object shrinks, unless it stays for good.
void tActiveAvalancheNode::calculateScale(float currTime)
{
    tAvalancheNode* node = m_node;
    float ticktime = currTime * kKeyFrameHertz;
    if (ticktime < node->m_fadein) {
        m_objectScale = 1.0f;
        m_emitterAlphaScale = ticktime / node->m_fadein;
    } else if (ticktime < node->m_life - node->m_fadeout) {
        m_emitterAlphaScale = 1.0f;
        m_objectScale = 1.0f;
    } else if (node->m_baseType != tAvalancheNode::kBase_Permanent) {
        m_objectScale = m_emitterAlphaScale = (node->m_life - ticktime) / node->m_fadeout;
        if (m_objectScale > 0.0f) m_objectScale = SqrtF(m_objectScale);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", update__20tActiveAvalancheNodef);
#ifdef SKIP_ASM
// Whether it is still going.
bool tActiveAvalancheNode::update(float currTime)
{
    if (!m_node) return false;
    currTime *= m_node->m_speed;
    tAvalancheFrameData data = getFrameData(currTime);
    if (currTime * kKeyFrameHertz < m_node->m_life) {
        m_position = data.m_position;
        m_rotation = data.m_rotation;
        m_colour = data.m_colour;
        if (m_node->m_baseType != tAvalancheNode::kBase_Permanent && m_node->m_hasEmitter) {
            m_emitter.m_emitter.Cr0.w = m_emitterAlphaScale;
            m_emitter.update(&m_position, &t4vect_Zero, &m_colour, currTime < m_node->m_life, 1.0f / 60.0f);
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
// The object goes back to where it was; one that stays for good only does when it has to.
void tActiveAvalancheNode::end(bool forceEnd)
{
    if (m_node && (forceEnd || m_node->m_baseType != tAvalancheNode::kBase_Permanent)) {
        if (m_node->m_instance) delete m_node->m_instance->m_pActiveNode;
        m_node->m_activeNode = 0;
        m_node = 0;
        m_emitter.reset();
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", buildArray__16tActiveAvalanche);
#ifdef SKIP_ASM
// The list of its nodes as an array, for the ground collisions, which have a node's number.
void tActiveAvalanche::buildArray()
{
    tActiveAvalancheNode* node;
    int numnodes = 0;
    for (node = m_activeNodeList; node; node = node->m_next) numnodes++;
    m_activeNodeArray = new ("ActiveNodeArray", 0, 0) tActiveAvalancheNode*[numnodes];
    numnodes = 0;
    for (node = m_activeNodeList; node; node = node->m_next) m_activeNodeArray[numnodes++] = node;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", update__16tActiveAvalanche);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Moves the nodes on, starts the animation of the objects they have hit by now, and plays the sounds of the hits.
void tActiveAvalanche::update()
{
    if (!m_avalanche) return;
    bool active = false;
    m_currTime += cAvalanche::m_UpdateTimeStep;
    int id = 0;
    for (tActiveAvalancheNode* node = m_activeNodeList; node; node = node->m_next, id++) {
        bool nodeactive = node->update(m_currTime);
        active = nodeactive | active;
        if (!nodeactive) m_activeNodeArray[id] = 0;
    }
    while (m_nextCollision < m_avalanche->m_numCollisions
           && m_avalanche->m_collisions[m_nextCollision].m_time <= m_currTime) {
        if (!m_avalanche->m_collisions[m_nextCollision].m_inst->m_pActiveNode) {
            static tMakeAnimObjectData data(0xFFFFFFFF, 1, 0, -1.0f, -1.0f, 30.0f, 0.0f, -1.0f, 0, 1);
            new ("AnimObject", 0x20000000, 0) cAnimObjectNode(
                1, ATYPE_ANIMOBJECT, m_avalanche->m_collisions[m_nextCollision].m_inst, &data);
        }
        cAudioInterface::bxAudio()->AvalancheGroundHit(
            t4Vector(as4Matrix(m_avalanche->m_collisions[m_nextCollision].m_inst->m_fmTransform).getOffset()));
        m_nextCollision++;
    }
    while (m_nextGroundCollision < m_avalanche->m_numGroundCollisions
           && m_avalanche->m_groundCollisions[m_nextGroundCollision].m_time <= m_currTime * kKeyFrameHertz) {
        tActiveAvalancheNode* node =
            m_activeNodeArray[m_avalanche->m_groundCollisions[m_nextGroundCollision].m_nodeId];
        if (node) cAudioInterface::bxAudio()->AvalancheGroundHit(node->m_position);
        m_nextGroundCollision++;
    }
    if (!active) end();
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", end__16tActiveAvalanche);
#ifdef SKIP_ASM
void tActiveAvalanche::end()
{
    if (m_activeNodeArray) {
        cMemMan_free(m_activeNodeArray);
        m_activeNodeArray = 0;
    }
    if (m_avalanche) {
        for (tActiveAvalancheNode* node = m_activeNodeList; node; node = node->m_next) node->end(true);
        m_avalanche = 0;
        cAudioInterface::bxAudio()->Avalanche(false);
        SSXApp->Game->AI->getDangerMan()->RemoveAvalancheElem();
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", SaveData__10cAvalanche);
#ifdef SKIP_ASM
// One file for each of the consoles: the GameCube has the other byte order.
void cAvalanche::SaveData()
{
    SaveData(true, "xav");
    SaveData(true, "sav");
    SaveData(false, "gav");
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", writeData__10cAvalanchebiiPcii);
#ifdef SKIP_ASM
// Writes count values of size bytes each; how many bytes that was.
int cAvalanche::writeData(bool littleEndian, int handle, int offset, char* data, int size, int count)
{
    if (littleEndian) {
        FILESYS_writesync(handle, offset, data, size * count, 100);
    } else {
        char* buffer = (char*)operator_new(size * count, "buffer", 0, 0);
        char* out = buffer;
        for (int i = 0; i < count; i++) {
            char* next = data + size;
            char* in = next;
            while (data != in) *out++ = *--in;
            data = next;
        }
        FILESYS_writesync(handle, offset, buffer, size * count, 100);
        if (buffer) cMemMan_free(buffer);
    }
    return size * count;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", SaveData__10cAvalanchebPCc);
#ifdef SKIP_ASM
// The histories and the hits of a course's avalanches, as resolveDataPointers reads them.
void cAvalanche::SaveData(bool littleEndian, const char* extension)
{
    if (!m_avalancheList) return;
    int offset = 0;                     // first the size of what comes after it and the cookie
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    char filename[256];
    sprintf(filename, "%s.%s", (char*)race->getLocationFile(race->getLocationID()), extension);
    int file;
    if (FILESYS_opensync((int)filename, 38, 100, &file)) {
        tAvalanche* avalanche;
        for (avalanche = m_avalancheList; avalanche; avalanche = avalanche->m_next) {
            for (tAvalancheNode* node = avalanche->m_nodeList; node; node = node->m_next)
                offset += 0x10 + (int)node->m_life * 10;
            offset += 4;
            int i;
            for (i = 0; i < avalanche->m_numCollisions; i++) offset += 8;
            for (i = 0; i < avalanche->m_numGroundCollisions; i++) offset += 4;
        }
        int cookie = kAvalancheCookie;
        writeData(littleEndian, file, 0, (char*)&cookie, 4, 1);
        writeData(littleEndian, file, 4, (char*)&offset, 4, 1);
        offset = 8;
        for (avalanche = m_avalancheList; avalanche; avalanche = avalanche->m_next) {
            unsigned short value;
            for (tAvalancheNode* node = avalanche->m_nodeList; node; node = node->m_next) {
                value = kNodeCookie;
                offset += writeData(littleEndian, file, offset, (char*)&value, 2, 1);
                value = (int)node->m_life * 10 + 12;
                offset += writeData(littleEndian, file, offset, (char*)&value, 2, 1);
                offset += writeData(littleEndian, file, offset, (char*)&node->m_start, 4, 3);
                offset += writeData(true, file, offset, (char*)node->m_history, 10, (int)node->m_life);
            }
            value = avalanche->m_numCollisions;
            offset += writeData(littleEndian, file, offset, (char*)&value, 2, 1);
            value = avalanche->m_numGroundCollisions;
            offset += writeData(littleEndian, file, offset, (char*)&value, 2, 1);
            int i;
            for (i = 0; i < avalanche->m_numCollisions; i++) {
                offset += writeData(littleEndian, file, offset, (char*)&avalanche->m_collisions[i].m_time, 4, 1);
                offset += writeData(littleEndian, file, offset, (char*)&avalanche->m_collisions[i].m_inst->m_RID, 4, 1);
            }
            for (i = 0; i < avalanche->m_numGroundCollisions; i++) {
                offset += writeData(littleEndian, file, offset,
                                    (char*)&avalanche->m_groundCollisions[i].m_nodeId, 2, 1);
                offset += writeData(littleEndian, file, offset,
                                    (char*)&avalanche->m_groundCollisions[i].m_time, 2, 1);
            }
        }
        FILESYS_closesync(file, 100);
    }
    m_Save = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", LoadData__10cAvalanche);
#ifdef SKIP_ASM
// Reads eight bytes more than the block it has them in holds: the size in the file is without its first two words.
void cAvalanche::LoadData()
{
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    char filename[256];
    sprintf(filename, "%s.%s", (char*)race->getLocationFile(race->getLocationID()), "sav");
    m_resolved = 0;
    m_badCookie = 1;
    int file;
    if (FILESYS_opensync((int)filename, 1, 100, &file)) {
        end();
        if (m_filedata && m_fileDataDeleteable) cMemMan_free(m_filedata);
        int* header = (int*)operator_new(8, filename, 0, 0);
        FILESYS_readsync(file, 0, header, 8, 100);
        if (header[0] != kAvalancheCookie) {
            if (header) cMemMan_free(header);
            m_filedata = 0;
            m_fileDataDeleteable = 0;
        } else {
            int size = header[1];
            if (header) cMemMan_free(header);
            m_filedata = operator_new(size, filename, 0, 0);
            m_fileDataDeleteable = 1;
            FILESYS_readsync(file, 0, m_filedata, size + 8, 100);
            FILESYS_closesync(file, 100);
            m_badCookie = 0;
        }
    }
    m_Load = 0;
    resolveDataPointers();
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", update__10cAvalanche);
#ifdef SKIP_ASM
// Also what the debug menu asks for: to work the avalanches out again, to start one, or (-1) one step.
void cAvalanche::update()
{
    if (!m_Enable) return;
    if (m_Recalc) {
        calculate();
        m_Recalc = 0;
        m_badCookie = 0;
    }
    resolveDataPointers();
    if (m_Trigger) {
        triggerAvalanche(m_AvalancheId);
        if (m_Trigger < 0) m_Trigger = 0;
    }
    if (m_Enable && m_resolved && m_Update) {
        for (int i = 0; i < kMaxActiveAvalanches; i++) m_activeAvalanches[i].update();
        if (m_Update < 0) m_Update = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", renderLines__20tActiveAvalancheNode);
#ifdef SKIP_ASM
// t4MatrixVU::preRotate with a second matrix, which nothing uses but which is in the game's stack frame.
static inline void preRotatePath(t4MatrixVU& matrix, const t4vect& axis, float angle)
{
    t4MatrixVU old = matrix;
    t4Vector offset = old.row[3];
    old.row[3] = t4vect_Origin;
    matrix.setRotation(axis, angle, offset);
    t4Matrix rotation;
    matrix *= old;
}

// From peak3project's fork (github.com/peak3project/ssx3).
// Draws the path of the node, for the debug menu. How the node is turned on the way it works out for nothing.
void tActiveAvalancheNode::renderLines()
{
    if (!m_node) return;
    t4MatrixVU matrix = t4mat_Identity;
    GrMan->PushDrawState();
    GrMan->SetBlendMode(GM_SRCxONE__DSTxZERO, 0);
    if (cAvalanche::RenderLines()) {
        int i = 0;
        t4Vector position = m_node->m_start;
        for (; i < (int)m_node->m_life; i++) {
            position += t4Vector(m_node->m_history[i].m_x * kAvalancheResolutionUnits,
                                 m_node->m_history[i].m_y * kAvalancheResolutionUnits,
                                 m_node->m_history[i].m_z * kAvalancheResolutionUnits, 0.0f);
            t4Vector axis(!t3Vector(m_node->m_history[i].m_rx * (1.0f / 127.0f),
                                    m_node->m_history[i].m_ry * (1.0f / 127.0f),
                                    m_node->m_history[i].m_rz * (1.0f / 127.0f)), 0.0f);
            preRotatePath(matrix, axis, m_node->m_history[i].m_rs * (kMaxTurnInFrame * (1.0f / 255.0f)));
            matrix.row[3] = position;
            vertlist[i].r = m_node->m_history[i].m_r;
            vertlist[i].g = m_node->m_history[i].m_g;
            vertlist[i].b = m_node->m_history[i].m_b;
            vertlist[i].p = position;
        }
        GrMan->RenderLineStrip((int)m_node->m_life, vertlist, 0);
    }
    GrMan->PopDrawState();
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", render__16tActiveAvalanche);
#ifdef SKIP_ASM
// The powder of its nodes. With m_RenderLines the paths of that many too, and lines from the objects it hits to the
// player: green, and red after the hit.
void tActiveAvalanche::render()
{
    cPS2GraphicsMan* grMan = cGraphicsMan_TheGraphicsMan;
    if (!m_avalanche) return;
    int i = 0;
    for (tActiveAvalancheNode* node = m_activeNodeList; node; node = node->m_next, i++) {
        if (node->m_node) {
            if (i < cAvalanche::m_RenderLines) node->renderLines();
            if (cAvalanche::m_RenderEmitters && node->m_node->m_hasEmitter)
                node->m_emitter.render(GM_DRAWLAYER_FX);
        }
    }
    if (!cAvalanche::m_RenderLines) return;
    for (int i = 0; i < m_avalanche->m_numCollisions; i++) {
        collisionvertlist[2 * i].p =
            t4Vector(as4Matrix(m_avalanche->m_collisions[i].m_inst->m_fmTransform).getOffset());
        collisionvertlist[2 * i].r = m_avalanche->m_collisions[i].m_time < m_currTime ? 255 : 0;
        collisionvertlist[2 * i].g = m_avalanche->m_collisions[i].m_time >= m_currTime ? 255 : 0;
        collisionvertlist[2 * i + 1].p = *SSXApp->Game->AI->getRider(0)->getPosition();
        collisionvertlist[2 * i + 1].r = m_avalanche->m_collisions[i].m_time < m_currTime ? 255 : 0;
        collisionvertlist[2 * i + 1].g = m_avalanche->m_collisions[i].m_time >= m_currTime ? 255 : 0;
    }
    eGMDepthTestMode testmode = (eGMDepthTestMode)grMan->m_pCurrentDrawState->depthTestMode();
    grMan->m_pCurrentDrawState->depthTestMode(GM_DEPTH_ALWAYS);
    grMan->RenderLineStrip(m_avalanche->m_numCollisions, collisionvertlist, 0);
    grMan->m_pCurrentDrawState->depthTestMode(testmode);
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", render__10cAvalanche);
#ifdef SKIP_ASM
void cAvalanche::render()
{
    if ((m_Enable && m_resolved) || cPathArrow::m_Enable) {
        cPS2GraphicsMan* grMan = cGraphicsMan_TheGraphicsMan;
        cCamera* camera = SSXApp->Game->getViewMan()->getCurrentView();
        grMan->PushDrawState();
        grMan->SetDefaultDrawState();
        grMan->SetDrawLayer(GM_DRAWLAYER_FX);
        grMan->SetTexture(-1, 0);
        grMan->SetViewportWindow1(SSXApp->Game->getViewMan()->getViewRect(SSXApp->Game->getCurrentRenderViewNum()), 1);
        grMan->SetViewportPerspective(camera->View, camera->Near, camera->Far);
        grMan->SetView1(camera->CamMat);
        if (m_Enable) {
            for (int i = 0; i < kMaxActiveAvalanches; i++) m_activeAvalanches[i].render();
        }
        grMan->PopDrawState();
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", addAvalancheNode__10cAvalancheiP15tInstanceRecordffffi);
#ifdef SKIP_ASM
// Adds an object to an avalanche, which starts to exist with its first. The world scripts call it. The life and the
// fades are in seconds. The radius the object rolls with is a fifth of its box's shortest side.
void cAvalanche::addAvalancheNode(int avalancheId, tInstanceRecord* inst, float life, float fadein, float fadeout,
                                  float speed, int type)
{
    tAvalanche* avalanche = m_avalancheList;
    while (avalanche && avalanche->m_id != avalancheId) avalanche = avalanche->m_next;
    if (!avalanche) {
        avalanche = new ("Avalanche", 0, 0) tAvalanche;
        avalanche->init(avalancheId);
        avalanche->m_next = m_avalancheList;
        m_avalancheList = avalanche;
    }
    tAvalancheNode* node = new ("AvalancheNode", 0, 0) tAvalancheNode;
    node->m_next = avalanche->m_nodeList;
    avalanche->m_nodeList = node;
    node->m_speed = speed;
    node->m_life = life * kKeyFrameHertz;
    node->m_fadein = fadein * kKeyFrameHertz;
    node->m_fadeout = fadeout * kKeyFrameHertz;
    node->m_instance = inst;
    node->m_radius = MIN(MIN(AbsF(inst->m_fvMax.m[0] - inst->m_fvMin.m[0]),
                             AbsF(inst->m_fvMax.m[1] - inst->m_fvMin.m[1])),
                         AbsF(inst->m_fvMax.m[2] - inst->m_fvMin.m[2])) * 0.2f;
    node->m_history = 0;
    node->m_historyDeleteable = 0;
    switch (type) {
    case tAvalancheNode::kScriptType_Permanent:
        node->m_baseType = tAvalancheNode::kBase_Permanent;
        break;
    case tAvalancheNode::kScriptType_Bounce:
        node->m_baseType = tAvalancheNode::kBase_Bounce;
        break;
    default:
        node->m_baseType = tAvalancheNode::kBase_NoBounce;
        break;
    }
    node->m_hasEmitter = 0;
    node->m_activeNode = 0;
    int id = m_numNodes;
    m_nodeList[id] = node;
    node->m_instance->m_sRenderFlags = (unsigned char)node->m_instance->m_sRenderFlags;
    node->m_instance->m_sRenderFlags |= (id << 8) | kInstance_AvalancheNode;
    m_numNodes = id + 1;
    m_resolved = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", setAvalancheNodeEmitterData__10cAvalancheP15tInstanceRecordP13tParticleData);
#ifdef SKIP_ASM
void cAvalanche::setAvalancheNodeEmitterData(tInstanceRecord* inst, tParticleData* data)
{
    for (tAvalanche* avalanche = m_avalancheList; avalanche; avalanche = avalanche->m_next) {
        for (tAvalancheNode* node = avalanche->m_nodeList; node; node = node->m_next) {
            if (node->m_instance == inst) {
                if (node->m_baseType == tAvalancheNode::kBase_Permanent) return;
                node->m_hasEmitter = 1;
                node->m_data = *data;
                return;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", calculate__10tAvalanche);
#ifdef SKIP_ASM
void tAvalanche::calculate()
{
    for (tAvalancheNode* node = m_nodeList; node; node = node->m_next) node->calculate(this);
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", getNode__10tAvalancheP15tInstanceRecord);
#ifdef SKIP_ASM
tAvalancheNode* tAvalanche::getNode(tInstanceRecord* inst)
{
    for (tAvalancheNode* node = m_nodeList; node; node = node->m_next) {
        if (node->m_instance == inst) return node;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", calculate__10cAvalanche);
#ifdef SKIP_ASM
void cAvalanche::calculate()
{
    end();
    for (tAvalanche* avalanche = m_avalancheList; avalanche; avalanche = avalanche->m_next) avalanche->calculate();
    SaveData();
    LoadData();
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", addGroundCollision__10tAvalancheiP14tAvalancheNode);
#ifdef SKIP_ASM
void tAvalanche::addGroundCollision(int time, tAvalancheNode* collidenode)
{
    if (m_numGroundCollisions < 64) {
        int id = 0;
        for (tAvalancheNode* node = m_nodeList; node && node != collidenode; node = node->m_next) id++;
        m_groundCollisions[m_numGroundCollisions].m_time = time;
        m_groundCollisions[m_numGroundCollisions].m_nodeId = id;
        m_numGroundCollisions++;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", triggerAvalanche__10cAvalanchei);
#ifdef SKIP_ASM
// Starts an avalanche; its place in m_activeAvalanches, or kNotTriggered when there is none with the id, it is already
// going, or there is no room.
int cAvalanche::triggerAvalanche(int id)
{
    resolveDataPointers();
    for (tAvalanche* avalanche = m_avalancheList; avalanche; avalanche = avalanche->m_next) {
        if (avalanche->m_id != id) continue;
        for (int i = 0; i < kMaxActiveAvalanches; i++) {
            if (m_activeAvalanches[i].m_avalanche == avalanche) return kNotTriggered;
        }
        tActiveAvalanche* activeAvalanche = m_activeAvalanches;
        for (int i = 0; i < kMaxActiveAvalanches; i++, activeAvalanche++) {
            if (activeAvalanche->m_avalanche) continue;
            activeAvalanche->m_avalanche = avalanche;
            activeAvalanche->m_activeNodeList = 0;
            activeAvalanche->m_currTime = 0.0f;
            activeAvalanche->m_nextCollision = 0;
            activeAvalanche->m_nextGroundCollision = 0;
            tActiveAvalancheNode* activeNode = m_activeNodes;
            int j = 0;
            for (tAvalancheNode* node = avalanche->m_nodeList; node; node = node->m_next) {
                for (; j < kMaxActiveNodes; j++, activeNode++) {
                    if (!activeNode->m_node) {
                        activeNode->m_node = node;
                        node->m_activeNode = activeNode;
                        activeNode->m_next = activeAvalanche->m_activeNodeList;
                        activeAvalanche->m_activeNodeList = activeNode;
                        activeNode->rewind(node);
                        activeNode->m_updateEmitters = 0;
                        activeNode->m_position = t4Vector(as4Matrix(node->m_instance->m_fmTransform).getOffset());
                        activeNode->m_rotation = t4mat_Identity;
                        activeNode->m_colour = t4Vector(1.0f, 1.0f, 1.0f, 1.0f);
                        activeNode->calculateScale(0.0f);
                        if (node->m_hasEmitter) {
                            activeNode->m_emitter.reset();
                            activeNode->m_emitter.setupEmitter(&node->m_data, 2.0f);
                            activeNode->m_emitter.m_IsAvalanche = 1;
                            float r = cRenderStateMan::SnowFlakeColourR(0);
                            float g = cRenderStateMan::SnowFlakeColourG(0);
                            float b = cRenderStateMan::SnowFlakeColourB(0);
                            activeNode->m_emitter.m_emitter.C0 = t4Vector(r, g, b, 0.0f);
                        }
                        break;
                    }
                }
                if (j == kMaxActiveNodes) {
                    activeAvalanche->m_avalanche = 0;
                    for (activeNode = activeAvalanche->m_activeNodeList; activeNode; activeNode = activeNode->m_next) {
                        if (activeNode->m_node) activeNode->m_node->m_activeNode = 0;
                        activeNode->m_node = 0;
                    }
                    return kNotTriggered;
                }
            }
            activeAvalanche->buildArray();
            cAudioInterface::bxAudio()->Avalanche(true);
            SSXApp->Game->AI->getDangerMan()->AddAvalancheElem();
            return activeAvalanche - m_activeAvalanches;
        }
    }
    return kNotTriggered;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", end__10cAvalanche);
#ifdef SKIP_ASM
void cAvalanche::end()
{
    for (int i = 0; i < kMaxActiveAvalanches; i++) {
        if (m_activeAvalanches[i].isActive()) m_activeAvalanches[i].end();
    }
    if (m_fileDataDeleteable) {
        for (tAvalanche* avalanche = m_avalancheList; avalanche; avalanche = avalanche->m_next) {
            for (tAvalancheNode* node = avalanche->m_nodeList; node; node = node->m_next) {
                if (node->m_historyDeleteable && node->m_history) cMemMan_free(node->m_history);
                node->m_historyDeleteable = 0;
                node->m_history = 0;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", reset__10cAvalanche);
#ifdef SKIP_ASM
// Takes all avalanches and their nodes away.
void cAvalanche::reset()
{
    end();
    tAvalanche* avalanche = m_avalancheList;
    while (avalanche) {
        tAvalanche* old = avalanche;
        tAvalancheNode* node = avalanche->m_nodeList;
        while (node) {
            tAvalancheNode* next = node->m_next;
            operator_delete((int*)node);
            node = next;
        }
        avalanche = avalanche->m_next;
        operator_delete((int*)old);
    }
    m_avalancheList = 0;
    m_numNodes = 0;
    memset(m_nodeList, 0, sizeof(m_nodeList));
    if (m_filedata && m_fileDataDeleteable) {
        cMemMan_free(m_filedata);
        m_filedata = 0;
        m_fileDataDeleteable = 0;
    }
    m_resolved = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", getTransform__10cAvalancheP15tInstanceRecordR8t4Matrix);
#ifdef SKIP_ASM
// Where the avalanche has taken an object; nothing for one that is not on its way.
void cAvalanche::getTransform(tInstanceRecord* inst, t4Matrix& mat)
{
    for (int i = 0; i < kMaxActiveNodes; i++) {
        if (m_activeNodes[i].m_node && m_activeNodes[i].m_node->m_instance == inst) {
            Mat4CopyVolatile(&mat, &m_activeNodes[i].m_rotation);
            Mat4ScaleVolatile(&mat, &mat, m_activeNodes[i].m_objectScale);
            mat.row[3] = m_activeNodes[i].m_position;
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", writeToReplayFrame__10cAvalancheP15cReplayFramePtr);
#ifdef SKIP_ASM
// What a replay's frame has of the avalanches: which are going, and for how long.
struct tAvalancheReplayData {
    int ids[cAvalanche::kMaxActiveAvalanches];      // -1: none
    float times[cAvalanche::kMaxActiveAvalanches];
};

void cAvalanche::writeToReplayFrame(cReplayFramePtr* frame)
{
    tAvalancheReplayData data;
    for (int i = 0; i < kMaxActiveAvalanches; i++) {
        data.ids[i] = m_activeAvalanches[i].isActive() ? m_activeAvalanches[i].m_avalanche->m_id : -1;
        data.times[i] = m_activeAvalanches[i].isActive() ? m_activeAvalanches[i].m_currTime : 0.0f;
    }
    frame->write((const char*)&data, sizeof(data));
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", readFromReplayFrame__10cAvalancheP15cReplayFramePtr);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void cAvalanche::readFromReplayFrame(cReplayFramePtr* frame)
{
    tAvalancheReplayData data;
    for (int i = 0; i < kMaxActiveAvalanches; i++) {
        if (m_activeAvalanches[i].isActive()) m_activeAvalanches[i].end();
    }
    frame->read((char*)&data, sizeof(data));
    for (int i = 0; i < kMaxActiveAvalanches; i++) {
        if (data.ids[i] < 0) continue;
        int index = triggerAvalanche(data.ids[i]);
        if (index < 0) continue;
        tActiveAvalanche* activeAvalanche = &m_activeAvalanches[index];
        activeAvalanche->m_currTime = data.times[i];
        if (data.times[i] == 0.0f) continue;
        for (tActiveAvalancheNode* node = activeAvalanche->m_activeNodeList; node; node = node->m_next) {
            if (node->m_node->m_hasEmitter) node->m_updateEmitters = 1;
            node->calculateScale(data.times[i]);
            node->getFrameData(activeAvalanche->m_currTime);
        }
        // What has been hit by then is not hit again.
        while (activeAvalanche->m_nextCollision < activeAvalanche->m_avalanche->m_numCollisions
               && activeAvalanche->m_avalanche->m_collisions[activeAvalanche->m_nextCollision].m_time
                      <= activeAvalanche->m_currTime) {
            activeAvalanche->m_nextCollision++;
        }
        while (activeAvalanche->m_nextGroundCollision < activeAvalanche->m_avalanche->m_numGroundCollisions
               && activeAvalanche->m_avalanche->m_groundCollisions[activeAvalanche->m_nextGroundCollision].m_time
                      <= activeAvalanche->m_currTime) {
            activeAvalanche->m_nextGroundCollision++;
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", resolve__10cAvalanchePv);
#ifdef SKIP_ASM
// Takes over the data file of a course that has been loaded with it.
void cAvalanche::resolve(void* file)
{
    reset();
    if (m_filedata && m_fileDataDeleteable) cMemMan_free(m_filedata);
    m_filedata = file;
    m_fileDataDeleteable = 0;
    if (*(int*)file != kAvalancheCookie) {
        m_filedata = 0;
        m_badCookie = 1;
    } else {
        m_badCookie = 0;
        resolveDataPointers();
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", resolveDataPointers__10cAvalanche);
#ifdef SKIP_ASM
// Gives the nodes their histories in the data file, once both are there. The file has for each node a mark and a size
// (unused), its start and its frames, then the avalanche's hits. The hits on objects are not used: their count is
// set back to 0, since the file does not say which object.
void cAvalanche::resolveDataPointers()
{
    if (!m_avalancheList) return;
    if (!m_filedata) return;
    if (m_resolved) return;
    char* data = (char*)m_filedata + 8;
    for (tAvalanche* avalanche = m_avalancheList; avalanche; avalanche = avalanche->m_next) {
        for (tAvalancheNode* node = avalanche->m_nodeList; node; node = node->m_next) {
            data += 4;
            float* start = (float*)data;
            node->m_start = t4Vector(start[0], start[1], start[2], 1.0f);
            data += 12;
            if (node->m_historyDeleteable && node->m_history) cMemMan_free(node->m_history);
            node->m_history = (tAvalanchePackedFrameData*)data;
            node->m_historyDeleteable = 0;
            data += (int)node->m_life * 10;
        }
        avalanche->m_numCollisions = *(unsigned short*)data;
        data += 2;
        avalanche->m_numGroundCollisions = *(unsigned short*)data;
        data += 2;
        for (int i = 0; i < avalanche->m_numCollisions; i++) {
            avalanche->m_collisions[i].m_time = *(float*)data;
            avalanche->m_collisions[i].m_inst = 0;
            data += 8;
        }
        for (int i = 0; i < avalanche->m_numGroundCollisions; i++) {
            avalanche->m_groundCollisions[i].m_nodeId = *(unsigned short*)data;
            data += 2;
            avalanche->m_groundCollisions[i].m_time = *(unsigned short*)data;
            data += 2;
        }
        avalanche->m_numCollisions = 0;
    }
    m_resolved = 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/avalanche", getAvalancheDataByPosition__10cAvalancheG8t3Vector);
#ifdef SKIP_ASM
// How near the avalanches are to a position: for the noise, and for the danger to a rider. The distance is meant to be
// under 15000, but it is compared with its square, so all nodes on their way count. Without any the averages are
// nothing divided by nothing.
tAvalanchePositionalData cAvalanche::getAvalancheDataByPosition(t3Vector position)
{
    tAvalanchePositionalData data;
    data.m_averagePosition = t4vect_Zero;
    data.m_distance = 999999.0f;
    data.m_numNodes = 0;
    data.m_averageScale = 0.0f;
    data.m_isRockAvalanche = false;
    for (int i = 0; i < kMaxActiveAvalanches; i++) {
        tActiveAvalanche* avalanche = &m_activeAvalanches[i];
        if (!avalanche->isActive()) continue;
        for (tActiveAvalancheNode* node = avalanche->m_activeNodeList; node; node = node->m_next) {
            if (!node->m_node) continue;
            float distance = Vec4Length(t4Vector(position, 1.0f) - node->m_position);
            if (distance < 15000.0f * 15000.0f) {
                data.m_averagePosition += node->m_position;
                data.m_averageScale += node->m_objectScale;
                data.m_distance = MinOf(data.m_distance, distance);
                data.m_isRockAvalanche |= node->m_node->m_baseType == tAvalancheNode::kBase_Permanent;
                data.m_numNodes++;
            }
        }
    }
    data.m_averagePosition /= data.m_numNodes;
    data.m_averageScale /= data.m_numNodes;
    return data;
}
#endif
