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
INCLUDE_ASM("object/spring", __7cSpring);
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
INCLUDE_ASM("object/spring", setupSpring__7cSpringP11tSpringDataf);
#ifdef SKIP_ASM
/**
 * Sets a spring up from its data and length: copies the parameters and lays the nodes out evenly.
 *
 * Copies the node count (data +0x1C, On Tour Width) to +0x0 and the parameters at data +0x0..+0x18 to +0x4..+0x1C;
 * the one at data +0x14 is stored scaled by 1e-6. The spacing (+0x20) is @p len / (count - 1); then
 * cSpring::setupNodes() builds the nodes. On Tour asserts Width <= kMaxSpringNodes; retail does not.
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
INCLUDE_ASM("object/spring", __7cSpringP14cBxReplayFrame);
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
INCLUDE_ASM("object/spring", setupNodes__7cSpring);
#ifdef SKIP_ASM
struct sSpNode_53EF0 {
    t4Vector p;         // 0x00
    t4Vector v;         // 0x10
    float a;                // 0x20
    float av;               // 0x24
    int pad28[2];           // 0x28
    t4Vector f;         // 0x30
    float t;                // 0x40
    int pad44[3];           // 0x44
};


// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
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
        nd->p = t4vect_Zero;
        nd->v = t4vect_Zero;
        nd->f = t4vect_Zero;
        nd->av = 0;
        nd->a = 0;
        nd->t = 0;
    }
}
#endif

//100%
INCLUDE_ASM("object/spring", update__7cSpring);
#ifdef SKIP_ASM

/**
 * Steps the spring chain by one app tick: stretch and twist springs between neighbours, damping, gravity and
 * applied forces.
 *
 * The end nodes stay fixed. Velocities are solved semi-implicitly with each node's neighbours for stability;
 * gravity is -980 on z. The applied forces and torques are cleared afterwards.
 */
void cSpring::update()
{
    t4Vector gravity(0.0f, 0.0f, -980.0f, 0.0f);
    float dt = 1.0f / (float)cAppMan_TheAppMan->TimerHz;
    t4Vector forces[16];
    float torques[16];
    forces[0] = forces[Width - 1] = t4vect_Zero;
    torques[0] = torques[Width - 1] = 0.0f;
    for (int i = 1; i < Width - 1; i++) {
        t4Vector toPrev = (Nodes[i - 1].P) - Nodes[i].P;
        t4Vector toNext = (Nodes[i + 1].P) - Nodes[i].P;
        toPrev *= 1.0f - Length * SegLen / Vec4Length(toPrev);
        toNext *= 1.0f - Length * SegLen / Vec4Length(toNext);
        forces[i] = LSpring * (toPrev + toNext);
        forces[i] += dt * LSpring * ((Nodes[i - 1].V) + (Nodes[i + 1].V) - Nodes[i].V * 2.0f);
        // PORT: pointer arithmetic in int (only form that gives the target's index-first addu and
        // signed -0x30 offsets; g++ 2.95 turns nd[-1] into an unsigned 0xFFFFFFB0 offset).
        tSpringNode* nd = (tSpringNode*)(i * 0x50 + (int)Nodes);
        torques[i] = ASpring * (((tSpringNode*)((int)nd - 0x50))->O - nd->O + nd[1].O - nd->O);
        torques[i] += dt * ASpring * (((tSpringNode*)((int)nd - 0x50))->W + nd[1].W - nd->W * 2.0f);
        forces[i] += nd->V * -LDamp + gravity;
        torques[i] += -ADamp * Nodes[i].W;
    }
    for (int i = 1; i < Width - 1; i++) {
        forces[i] += Nodes[i].F;
        torques[i] += Nodes[i].T;
    }
    for (int i = 1; i < Width - 1; i++) {
        t4Vector deltaVel = forces[i] * dt + dt * dt * dt * LSpring * (forces[i - 1] + forces[i + 1])
                / (dt * dt * 2.0f * LSpring + 1.0f);
        deltaVel = deltaVel / (dt * dt * 2.0f * LSpring + 1.0f);
        Nodes[i].V += deltaVel;
        Nodes[i].P += Nodes[i].V * dt;
        Nodes[i].W += (dt * torques[i] + dt * dt * dt * ASpring * (torques[i - 1] + torques[i + 1]) / (dt * dt * 2.0f * ASpring + 1.0f)) / (dt * dt * 2.0f * ASpring + 1.0f);
        Nodes[i].O += dt * Nodes[i].W;
    }
    for (int i = 0; i < Width; i++) {
        Nodes[i].F = t4vect_Zero;
        Nodes[i].T = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("object/spring", writeToReplayFrame__7cSpringP14cBxReplayFrame);
#ifdef SKIP_ASM

/**
 * Saves a spring into a replay frame: its parameters, then its nodes.
 *
 * Writes the first 0x24 bytes of the spring (count and parameters, On Tour cSpringState) and then the node array
 * (Nodes +0x24, count * 0x50 bytes) through the frame's virtual write (slot 1). cSpring::cSpring reads them back.
 *
 * @param stream  the replay frame to write to (On Tour data)
 */
void cSpring::writeToReplayFrame(cBxReplayFrame* stream)
{
    stream->write((const char*)this, 36);
    stream->write((const char*)Nodes, *(int*)this * 80);
}
#endif
