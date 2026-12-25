#ifndef OBJECT_EFFECTLINK_H
#define OBJECT_EFFECTLINK_H
#pragma interface

// cEffectLink: the intrusive list node that chains a cMoveNode's effect modifiers (base of cEffectModifier ->
// cParticleModifier, cDynamicParticleModifier, cHaloModifier; tModifierBlock embeds one by value at +0x10 as the head).
// Size 0xC: On Tour 0xC; tModifierBlock's next member (Rail) is at +0x1C; derived ctors store their vtable at +0x8.
// Methods: cEffectLink::add (0x345700) and cEffectLink::append (src/object/effectlink.cpp), destructor cEffectLink__cEffectLink
// (0x360C98), cEffectLink::getType (slot 1), fadeEffect, writeToReplayFrame (src/object/all_in_one_object.cpp); vtable
// cEffectLink_vtbl (0x00491340, 4 slots). Local definition: src/object/effectlink.cpp `struct cEffectLink {next, prev}`.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"

struct cBxReplayFrame;

struct cEffectLink;

struct cEffectLink {
    // What getType (slot 2) reports (names ours, from the classes): [R] cEffectLink::getType and
    // cParticleModifier::getType return 1, cDynamicParticleModifier::getType 2, cHaloModifier::getType 3; [U]
    // tModifierBlock::readFromReplayFrame rebuilds each effect by it and remHaloModifier deletes the kEffect_Halo
    // links.
    enum eEffectType { kEffect_Particle = 1, kEffect_DynamicParticle = 2, kEffect_Halo = 3 };
    cEffectLink* Next;              // 0x00 [O]; [U] cEffectLink::add, cEffectLink::append
    cEffectLink* Prev;              // 0x04 [O]; [U] cEffectLink::add
    // 0x08: the vptr. [R] cEffectLink_vtbl (0x00491340): the dtor and tModifierBlock_tModifierBlock (+0x18) store it
    //   Slots:
    cEffectLink() : Next(0), Prev(0) {}
    virtual ~cEffectLink() { unlink(); }                        // 1  ([R] cEffectLink_vtbl; types [O])
    virtual int getType();                                      // 2
    virtual void fadeEffect();                                  // 3
    virtual void writeToReplayFrame(cBxReplayFrame* data);      // 4

    void add(cEffectLink* other);
    void unlink();
    void append(cEffectLink* other);
};
RETAIL_VTABLE_ALIAS("_vt$11cEffectLink", "cEffectLink_vtbl")

CHECK_OFFSET(cEffectLink, Next, 0x00);
CHECK_OFFSET(cEffectLink, Prev, 0x04);
CHECK_SIZE(cEffectLink, 0xC);

extern void* cEffectLink_vtbl[16];

#endif /* OBJECT_EFFECTLINK_H */
