#ifndef OBJECT_SPLINEMODIFIER_H
#define OBJECT_SPLINEMODIFIER_H
#pragma interface

// cSplineModifier: the transform modifier that moves a placed instance along a world spline (transform type 1;
// lifts, gondolas, moving props). Size 0xF0: retail cMemMan_alloc(0xF0, "SplineModifier") in cMoveNode's addSpline
// (src/object/movenode.cpp) and the replay loader (src/object/modifierblock.cpp); On Tour 0xF0.
// EA's source: d:/ssx/code/source/object/splinemodifier.cpp (preview assert).
// Constructors cSplineModifier_cSplineModifier1 (tAddSplineData; 0x359460, src/object/splinemodifier.cpp) and
// cSplineModifier_cSplineModifier (replay frame; reads 0x50 bytes into +0x10, then the cSpline); destructor
// cSplineModifier__cSplineModifier; vtable cSplineModifier_vtbl (0x0048F250, 27 slots).
// A FLAT layout: cTransformModifier (0x0: vptr) + cSplineModifierState (0x10-0x60, the replay block) + own fields.
// On Tour's state members are in the same order; its three bools are 1 byte, retail's are 4 (lw/sw), so Complete/Start/
// RootTransformDirty sit at 0x50/0x54/0x58 instead of 0x50/0x51/0x52. Own fields: every On Tour offset equals retail.
// Evidence tags: [R] ctors/dtor/allocation; [U] retail use (asm of every method listed in methods.txt); [O] On Tour.

#include "layout.h"
#include "vtable.h"
#include "wscript/wscriptnull.h"
#include "object/transformmodifier.h"
#include "bx/math3d.h"
#include "world/worldview.h"
#include "object/spline3d.h"

// How a spline modifier turns its instance along the spline (OrientType; names ours). [U]
// cSplineModifier_updateRootTransform and cMultiSplineModifier_updateNodes add the heading (atan2 of the direction's
// y and x, about z) for kSplineOrient_Heading and kSplineOrient_HeadingPitch, and the pitch (atan2 of z over the
// horizontal length, about y) for kSplineOrient_Pitch and kSplineOrient_HeadingPitch.
enum eSplineOrientType {
    kSplineOrient_None = 0, kSplineOrient_Pitch = 1, kSplineOrient_Heading = 2, kSplineOrient_HeadingPitch = 3
};

// The SequenceType that bounces between the spline's ends (name ours): [U] cSplineModifier_update reverses the
// velocity at either end for it; 0 and 4 stop there, any other type wraps around.
enum { kSplineSeq_PingPong = 2 };

// The script signals a spline modifier handles (names ours): [U] cSplineModifier_signal sets the speed and starts for
// kSplineSignal_SetSpeed, starts for kSplineSignal_Start and reverses and starts for kSplineSignal_Reverse.
enum eSplineSignal { kSplineSignal_SetSpeed = 400, kSplineSignal_Start = 401, kSplineSignal_Reverse = 402 };

// World-script data that adds a spline modifier (On Tour tAddSplineData, 0x30; same layout). [O] On Tour's
// cSplineModifier(const tAddSplineData& sdata); [U] cSplineModifier_cSplineModifier1 (src/object/splinemodifier.cpp)
// reads every member from SplineId to ForceTime at these offsets and widths.
struct tAddSplineData {
    tResourceID InstId;             // 0x00 [O] tResourceID; [U] AddSplineFunc's instance lookup (-1: the script's
                                    //      current instance)
    tResourceID SplineId;           // 0x04 [O] tResourceID; [U] cSpline_init(&Spline, SplineId)
    int Sequence;                   // 0x08 [O]; [U] -> SequenceType
    int Orient;                     // 0x0C [O]; [U] -> OrientType
    float Speed;                    // 0x10 [O]; [U] cSplineModifier_setSpeed; its sign picks the direction
    float Heading;                  // 0x14 [O]; [U] degrees -> HeadTweak (radians)
    float StartDistance;            // 0x18 [O]; [U] -> OffsetDistance when non-zero
    float RandomDistance;           // 0x1C [O]; [U] OffsetDistance += AIrandf(-1, 1) * RandomDistance
    int Start;                      // 0x20 [O]; [U] Start = Start != 0
    float Force;                    // 0x24 [O]; [U] -> Force (x 100)
    float ForceTime;                // 0x28 [O]; [U] -> ForceTime
    WScriptNullType null;           // 0x2C [O]

    tAddSplineData() {}
    tAddSplineData(tResourceID _InstId, tResourceID _SplineId, int _Sequence, int _Orient, float _Speed,
                   float _Heading, float _StartDistance, float _RandomDistance, int _Start, float _Force,
                   float _ForceTime, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), SplineId(_SplineId), Sequence(_Sequence), Orient(_Orient), Speed(_Speed),
          Heading(_Heading), StartDistance(_StartDistance), RandomDistance(_RandomDistance), Start(_Start),
          Force(_Force), ForceTime(_ForceTime), null(_null)
    {
    }
};

CHECK_OFFSET(tAddSplineData, InstId, 0x00);
CHECK_OFFSET(tAddSplineData, SplineId, 0x04);
CHECK_OFFSET(tAddSplineData, Sequence, 0x08);
CHECK_OFFSET(tAddSplineData, Orient, 0x0C);
CHECK_OFFSET(tAddSplineData, Speed, 0x10);
CHECK_OFFSET(tAddSplineData, Heading, 0x14);
CHECK_OFFSET(tAddSplineData, StartDistance, 0x18);
CHECK_OFFSET(tAddSplineData, RandomDistance, 0x1C);
CHECK_OFFSET(tAddSplineData, Start, 0x20);
CHECK_OFFSET(tAddSplineData, Force, 0x24);
CHECK_OFFSET(tAddSplineData, ForceTime, 0x28);
CHECK_OFFSET(tAddSplineData, null, 0x2C);
CHECK_SIZE(tAddSplineData, 0x30);

// The replayed state of a spline modifier (On Tour cSplineModifierState, 0x50). cSplineModifier holds these members
// inline at 0x10 (the FLAT layout below). [O] member order; retail's three bools are words (see above);
// [R] the replay ctor reads 0x50 bytes into +0x10 and writeToReplayFrame writes them; [U]
// cSplineModifier_updateRootTransform reads HeadTweak through this part (+0x10, then +0x28).
struct cSplineModifierState {
    tBoundBox BoundBox;             // 0x00 [O]
    int SequenceType;               // 0x20 [O]
    int OrientType;                 // 0x24 [O]
    float HeadTweak;                // 0x28 [O]
    float OffsetDistance;           // 0x2C [O]
    float Force;                    // 0x30 [O]
    float ForceTime;                // 0x34 [O]
    float Velocity;                 // 0x38 [O]
    float Radius;                   // 0x3C [O]
    int Complete;                   // 0x40 [O] bool
    int Start;                      // 0x44 [O] bool
    int RootTransformDirty;         // 0x48 [O] bool
    char unk_4C[0x4];               // 0x4C padding to the 16-byte alignment
};

CHECK_OFFSET(cSplineModifierState, BoundBox, 0x00);
CHECK_OFFSET(cSplineModifierState, SequenceType, 0x20);
CHECK_OFFSET(cSplineModifierState, OrientType, 0x24);
CHECK_OFFSET(cSplineModifierState, HeadTweak, 0x28);
CHECK_OFFSET(cSplineModifierState, OffsetDistance, 0x2C);
CHECK_OFFSET(cSplineModifierState, Force, 0x30);
CHECK_OFFSET(cSplineModifierState, ForceTime, 0x34);
CHECK_OFFSET(cSplineModifierState, Velocity, 0x38);
CHECK_OFFSET(cSplineModifierState, Radius, 0x3C);
CHECK_OFFSET(cSplineModifierState, Complete, 0x40);
CHECK_OFFSET(cSplineModifierState, Start, 0x44);
CHECK_OFFSET(cSplineModifierState, RootTransformDirty, 0x48);
CHECK_OFFSET(cSplineModifierState, unk_4C, 0x4C);
CHECK_SIZE(cSplineModifierState, 0x50);

struct cSplineModifier : public cTransformModifier {
    // cTransformModifier (object/transformmodifier.h, 0x4): the vptr at 0x00:
    //   [R] ctors store cSplineModifier_vtbl; the dtor stores it, then the base cTransformModifier_vtbl
    char unk_04[0xc];               // 0x04 padding (the state is 16-byte aligned)
    // --- cSplineModifierState (0x50 bytes; [R] the replay ctor reads 0x50 bytes here)
    tBoundBox BoundBox;             // 0x10 [O]; [U] getBoundBox returns +0x10, setBoundBox (sq 0x10/0x20)
    int SequenceType;               // 0x30 [O]; [R] ctor1 from the add data; [U] update switches on it
    int OrientType;                 // 0x34 [O]; [R] ctor1; [U] updateRootTransform switches on it
    float HeadTweak;                // 0x38 [O]; [R] ctor1; [U] updateRootTransform
    float OffsetDistance;           // 0x3C [O]; [R] ctor1; [U] update advances it, updateRootTransform reads it
    float Force;                    // 0x40 [O]; [R] ctor1; [U] update
    float ForceTime;                // 0x44 [O]; [R] ctor1; [U] update counts it down
    float Velocity;                 // 0x48 [O]; [U] cSplineModifier_setSpeed (speed * 27.78), signal, update,
                                    //      updateIntersectInfo
    float Radius;                   // 0x4C [O]; [P]/[U] getRadius/setRadius (lwc1/swc1 0x4C); [R] ctor1 zeroes it
    bool Complete;                  // 0x50 [O] bool (4 bytes in retail); [U] isComplete/clearComplete, update, signal
    int Start;                      // 0x54 [O] bool; [U] signal sets it, update tests it
    bool RootTransformDirty;        // 0x58 [O] bool; [R] ctors store 1; [U] isRootTransformDirty, getRootTransform,
                                    //      updateRootTransform clears it
    char unk_5C[0x4];               // 0x5C padding (Transform is 16-byte aligned)
    // --- cSplineModifier
    t4Matrix Transform;             // 0x60 [O]; [U] updateRootTransform writes it; getRootTransform returns +0x60
    t4Vector Pos;                   // 0xA0 [O]; [U] updateRootTransform, updateIntersectInfo (lqc2 0xA0)
    t4Vector Dir;                   // 0xB0 [O]; [R] ctors zero it (sq); [U] updateRootTransform, updateIntersectInfo
    t4Vector DDir;                  // 0xC0 [O]; [R] ctors zero it; [U] updateIntersectInfo
    float X2;                       // 0xD0 [O]; [R] ctors zero it; [U] updateRootTransform, updateIntersectInfo
    float Y2;                       // 0xD4 [O]; [R] ctors zero it; [U] updateRootTransform, updateIntersectInfo
    cSpline Spline;                 // 0xD8 [O]; [R] ctors: SplineId -1, SegIndex 0, Seg 0, Length 0; the replay ctor
                                    //      calls cSpline_readFromReplayFrame(+0xD8)
    char unk_E8[0x8];               // 0xE8 padding to the 0xF0 allocation

    // Methods bound to their retail symbols by asm labels.
    cSplineModifier(cBxReplayFrame* stream) __asm__("cSplineModifier_cSplineModifier");
    cSplineModifier(tAddSplineData* desc) __asm__("cSplineModifier_cSplineModifier1");
    virtual ~cSplineModifier();   // g++'s own symbol _$_15cSplineModifier (the retail label renamed)
    virtual void update() __asm__("cSplineModifier_update");
    virtual void updateRootTransform() __asm__("cSplineModifier_updateRootTransform");
    virtual void writeToReplayFrame(cBxReplayFrame* stream) __asm__("cSplineModifier_writeToReplayFrame");
    void setSpeed(float speed) __asm__("cSplineModifier_setSpeed");
    virtual void clearComplete() __asm__("cSplineModifier_clearComplete__FPv");
    virtual const tBoundBox* getBoundBox() const __asm__("cSplineModifier_getBoundBox__FPv");
    virtual float getRadius() const __asm__("cSplineModifier_getRadius__FPv");
    virtual void setRadius(float val) __asm__("cSplineModifier_setRadius__FPvf");
    virtual int getTransformType() const __asm__("cSplineModifier_getTransformType__FPv");
    virtual void signal(int msg, float value) __asm__("cSplineModifier_signal");
    virtual void setBoundBox(const tBoundBox& boundbox) __asm__("cSplineModifier_setBoundBox");
    virtual const t4Matrix* getRootTransform() __asm__("cSplineModifier_getRootTransform");
    virtual void updateIntersectInfo(tIntersectInfo& body) __asm__("cSplineModifier_updateIntersectInfo");
    virtual bool isComplete() __asm__("cSplineModifier_isComplete__FPv");
    virtual bool isRootTransformDirty() const __asm__("cSplineModifier_isRootTransformDirty__FPv");
};

CHECK_OFFSET(cSplineModifier, unk_04, 0x04);
CHECK_OFFSET(cSplineModifier, BoundBox, 0x10);
CHECK_OFFSET(cSplineModifier, SequenceType, 0x30);
CHECK_OFFSET(cSplineModifier, OrientType, 0x34);
CHECK_OFFSET(cSplineModifier, HeadTweak, 0x38);
CHECK_OFFSET(cSplineModifier, OffsetDistance, 0x3C);
CHECK_OFFSET(cSplineModifier, Force, 0x40);
CHECK_OFFSET(cSplineModifier, ForceTime, 0x44);
CHECK_OFFSET(cSplineModifier, Velocity, 0x48);
CHECK_OFFSET(cSplineModifier, Radius, 0x4C);
CHECK_OFFSET(cSplineModifier, Complete, 0x50);
CHECK_OFFSET(cSplineModifier, Start, 0x54);
CHECK_OFFSET(cSplineModifier, RootTransformDirty, 0x58);
CHECK_OFFSET(cSplineModifier, unk_5C, 0x5C);
CHECK_OFFSET(cSplineModifier, Transform, 0x60);
CHECK_OFFSET(cSplineModifier, Pos, 0xA0);
CHECK_OFFSET(cSplineModifier, Dir, 0xB0);
CHECK_OFFSET(cSplineModifier, DDir, 0xC0);
CHECK_OFFSET(cSplineModifier, X2, 0xD0);
CHECK_OFFSET(cSplineModifier, Y2, 0xD4);
CHECK_OFFSET(cSplineModifier, Spline, 0xD8);
CHECK_OFFSET(cSplineModifier, unk_E8, 0xE8);
CHECK_SIZE(cSplineModifier, 0xF0);
RETAIL_VTABLE_ALIAS("_vt$15cSplineModifier", "cSplineModifier_vtbl")

#endif /* OBJECT_SPLINEMODIFIER_H */
