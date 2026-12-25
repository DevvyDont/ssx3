#ifndef MAIN_CROWDMAN2D_H
#define MAIN_CROWDMAN2D_H

// cCrowdMan2d: the 2D crowd manager. Crowds at the race courses are flat quads in the world models; scripts
// (Crowd2dFunc) attach up to 64 of them by world resource id, and the manager animates them with one shared 2D crowd
// animation (a cCrowdRender2D sprite sheet + cCrowdAnim2D, visualfx/crowdanim2d.h) whose current frame goes into the
// shared record cCrowdMan2d_sharedPose that the crowd models' bones point at (cCrowdMan2d::attachBoneToCrowdPose). It also spawns short-lived markers
// (camera flashes) over the quads at a rate that follows the crowd's cheer level from the audio (cCrowdMan2d::spawnMarkers),
// draws them as sprites (cCrowdMan2d::renderMarkers), drops the quads of an unloading world section (cCrowdMan2d::releaseSectionQuads) and saves /
// restores the quad ids in replays (cCrowdMan2d::writeToReplayFrame / cCrowdMan2d::readFromReplayFrame).
// EA's source: d:/ssx/code/source/main/crowdman2d.cpp (the July 2003 preview's assert strings, with "!TheCrowdMan2d":
// a static singleton, retail TheCrowdMan2d, set by the ctor and cleared by the dtor). The class name follows the
// allocation tag "CrowdMan2d", the preview's cGame accessor getCrowdMan2d__C5cGame and the file name; main/game.h
// already declares cGame::CrowdMan2d as cCrowdMan2d* (no mangled symbol spells the class itself). Retail code:
// main/crowdman2d 0x00229180..0x00229E58. No On Tour class (On Tour keeps only cCrowdAnim2D / cCrowdRender2D).
//
// Size 0x2720: [R] cGame::load (main/game): cMemMan_alloc(10016, "CrowdMan2d") + the constructor
// cCrowdMan2d::cCrowdMan2d,
// which builds the arrays up to 0x2220 + 40 * 0x20 = 0x2720. No vtable, no base class (the destructor cCrowdMan2d::~cCrowdMan2d is
// called directly by cGame::purge with flags 3).
// Quad slots and markers hold 16-byte vectors (lqc2 / sqc2), so they are 16-byte aligned; the 8-byte gaps at 0x208
// and 0x218 are that alignment (no access).
//
// A FLAT layout, like main/game.h. Evidence tags: [R] the constructor cCrowdMan2d::cCrowdMan2d / destructor cCrowdMan2d::~cCrowdMan2d / reset
// cCrowdMan2d::resetSlots; [U] how retail code uses the field (src/main/crowdman2d.cpp views sCrowd_229180,
// sCrowd_2292E0,
// sCrowd_229530 and the asm). Names are ours.

#include "layout.h"
#include "bx/math3d.h"                  // t4Vector
#include "bx/memory.h"

struct cCrowdRender2D;
struct cCrowdAnim2D;

// One crowd quad slot (0x40 bytes).
struct tCrowdQuad2d {
    t4vect mCentre;                 // 0x00 [U] placeQuad: corner 0 + (corner 3 - corner 0) / 2, raised 150 in z
    t4vect mHalfX;                  // 0x10 [U] placeQuad: 0.45 * (corner 2 - corner 0); spawnMarkers scales it
    t4vect mHalfY;                  // 0x20 [U] cCrowdMan2d_placeQuad: 0.45 * (corner 1 - corner 0)
    int mDelay;                     // 0x30 [R] reset: 300 + BXrand() % 300; [U] cCrowdMan2d::spawnMarkers counts it down by
                                    //      10 * level + 4 and spawns a marker at 0
    char unk_34[0xC];               // 0x34 no access (alignment)
};

CHECK_OFFSET(tCrowdQuad2d, mCentre, 0x00);
CHECK_OFFSET(tCrowdQuad2d, mHalfX, 0x10);
CHECK_OFFSET(tCrowdQuad2d, mHalfY, 0x20);
CHECK_OFFSET(tCrowdQuad2d, mDelay, 0x30);
CHECK_OFFSET(tCrowdQuad2d, unk_34, 0x34);
CHECK_SIZE(tCrowdQuad2d, 0x40);

// One marker of the ring (0x20 bytes).
struct tCrowdMarker2d {
    t4vect mPos;                    // 0x00 [U] addMarker stores the spawn position; renderMarkers draws there
    int mLife;                      // 0x10 [U] cCrowdMan2d::addMarker stores it (3); cCrowdMan2d::update counts it down; cCrowdMan2d::renderMarkers
                                    //      draws the live ones
    char unk_14[0xC];               // 0x14 no access (alignment)
};

CHECK_OFFSET(tCrowdMarker2d, mPos, 0x00);
CHECK_OFFSET(tCrowdMarker2d, mLife, 0x10);
CHECK_OFFSET(tCrowdMarker2d, unk_14, 0x14);
CHECK_SIZE(tCrowdMarker2d, 0x20);

struct cBxReplayFrame;


struct cCrowdMan2d {
    cCrowdRender2D* mpRender;       // 0x0000 [R] ctor: cCrowdRender2D_cCrowdRender2D(cMemMan_alloc(0x10,
                                    //        "cCrowdRender2D")); dtor destroys it (flags 3)
    cCrowdAnim2D* mpAnim;           // 0x0004 [R] ctor: cCrowdRender2D_constructCrowdAnim2D(mpRender); dtor frees it;
                                    //        [U] cCrowdMan2d::update updates it, cCrowdMan2d::spawnMarkers sets its target state (+0x0)
    unsigned int mQuadId[128];      // 0x0008 [R] ctor / reset 0xFFFFFFFF (free); [U] the world resource id of each used
                                    //        slot (low byte: the world section); cCrowdMan2d::addQuad / cCrowdMan2d::removeQuad use the
                                    //        first 64; cCrowdMan2d::writeToReplayFrame / cCrowdMan2d::readFromReplayFrame save / load all 0x200 bytes
    // mQuadId of a free slot (name ours): [R] the ctor and reset fill it; [U] cCrowdMan2d::releaseAllQuads, cCrowdMan2d::releaseSectionQuads,
    // cCrowdMan2d::spawnMarkers and cCrowdMan2d::readFromReplayFrame skip such slots, cCrowdMan2d::addQuad takes the first one.
    enum { kFreeQuad = 0xFFFFFFFF };
    char unk_0208[0x8];             // 0x0208 no access (alignment of mQuad)
    tCrowdQuad2d mQuad[128];        // 0x0210 [R] ctor builds 128, reset MEM_fill's 0x2000 bytes; [U] cCrowdMan2d_placeQuad
                                    //        places one, cCrowdMan2d::spawnMarkers walks the used ones
    int mCheerLevel;                // 0x2210 [R] reset 0; [U] cCrowdMan2d::spawnMarkers: |cCrowdSys::GetCurrentCheer(gSSXAudio, 0)|
    int mMarkerIndex;               // 0x2214 [R] reset 0; [U] cCrowdMan2d::addMarker: the next ring entry, modulo 40
    char unk_2218[0x8];             // 0x2218 no access (alignment of mMarker)
    tCrowdMarker2d mMarker[40];     // 0x2220 [R] ctor builds 40, reset MEM_fill's 1280 bytes; [U] cCrowdMan2d::addMarker adds,
                                    //        cCrowdMan2d::update ages, cCrowdMan2d::renderMarkers draws

    // Methods bound to their retail symbols by asm labels.
    void resetSlots();
    void releaseAllQuads();
    void releaseSectionQuads(int id);
    void restart();
    void update();
    void spawnMarkers();
    void addMarker(const t4Vector* pos, int life);
    void addQuad(int resourceId);
    void removeQuad(int val);
    void attachBoneToCrowdPose(unsigned int handle, int partIndex, int boneIndex);
    void freeQuad(int slotIndex);
    void renderMarkers();
    void writeToReplayFrame(cBxReplayFrame* stream);
    void readFromReplayFrame(cBxReplayFrame* stream);

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    cCrowdMan2d() __asm__("__11cCrowdMan2d");
    ~cCrowdMan2d();
    static void operator delete(void* p) { operator_delete((int*)p); }
};

CHECK_OFFSET(cCrowdMan2d, mpRender, 0x0000);
CHECK_OFFSET(cCrowdMan2d, mpAnim, 0x0004);
CHECK_OFFSET(cCrowdMan2d, mQuadId, 0x0008);
CHECK_OFFSET(cCrowdMan2d, unk_0208, 0x0208);
CHECK_OFFSET(cCrowdMan2d, mQuad, 0x0210);
CHECK_OFFSET(cCrowdMan2d, mCheerLevel, 0x2210);
CHECK_OFFSET(cCrowdMan2d, mMarkerIndex, 0x2214);
CHECK_OFFSET(cCrowdMan2d, unk_2218, 0x2218);
CHECK_OFFSET(cCrowdMan2d, mMarker, 0x2220);
CHECK_SIZE(cCrowdMan2d, 0x2720);

extern int EnableOnline;
extern void* bxIop_instance;
extern cCrowdMan2d* TheCrowdMan2d;

extern "C" void initOnline();

#endif /* MAIN_CROWDMAN2D_H */
