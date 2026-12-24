#ifndef FE_HUDRADAR_H
#define FE_HUDRADAR_H
#pragma interface

// cHUDRadar: the in-race course-progress tracker of the HUD (a vertical strip with the riders' and course markers'
// icons placed by distance; the 1-player view has a "trophy box" text line, split screen a thin line per panel). EA's
// source fe/hudradar.cpp (preview assert strings, e.g. "radarLoc.H > (messageHeight + (offScreenArrowHeight * 2.0f))";
// retail code sits in the decomp's unit fe/ovstatetrophy). Name: the preview's vtable section _vt$9cHUDRadar pairs with
// retail cHUDRadar_vtbl (builds/x/v2/vtables_v2.tsv) and its slot 1 (preview 0x001D1930) matches the retail destructor
// _$_9cHUDRadar; the preview also keeps the static inlines IsRadarShown__9cHUDRadar / ShowRadar__9cHUDRadarb (a gp
// global, not a member). On Tour has no cHUDRadar.
//
// Size 0x3C: one per rider info of cOVStateHUD1P (fe/ovstatehud.h: char unk_08[0x3C] at +0x8 of each tHUDRiderInfo,
// built by the constructor cHUDRadar_cHUDRadar, which stores the vptr at +0x38 - the last word - and counts live instances
// in cHUDRadar_instanceCount; the destructor _$_9cHUDRadar undoes both). No allocation of its own. No base class; the class
// declares a virtual destructor, so g++ 2.95 puts the vptr after its data (0x38).
// Methods: ctor cHUDRadar_cHUDRadar, dtor _$_9cHUDRadar (vtable slot 1, the only slot), init/layout cHUDRadar_init (loads
// the shared icons and font, then cHUDRadar_calcLayout lays it out), 1-player render cHUDRadar_renderTracker, split-screen render
// cHUDRadar_renderSplitTracker. updateRadarRiders and setRadarRiderResetFlag ... resetRadarRiders are statics (course progress of all riders).
//
// A real C++ class (`#pragma interface`; the equate binds g++'s _vt$9cHUDRadar to cHUDRadar_vtbl). No member has a
// name source (the assert names radarLoc / messageHeight /
// offScreenArrowHeight may be locals), so all are unk_XXX. Evidence tags: [R] retail ctor / dtor; [U] retail usage
// (asm of cHUDRadar_calcLayout / cHUDRadar_renderTracker / cHUDRadar_renderSplitTracker; their C views sTrophyBox_EDA0 / sTrophyBox_FB40 /
// sTrophyBox_20EC18 in src/fe/ovstatetrophy.cpp); [P] the preview build.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"         // __builtin_delete (the destructor's delete)
#include "render/2drender.h"   // tRect
#include "bx/math3d.h"          // t2Vector


struct cRider;
struct tRect;

// One node of the course-progress path (0x14 bytes): a line across the course at a distance along it. Name ours;
// [P] the preview's hudradar.cpp asserts name the table ("pRadarPathNodes", "radarNodeDist >= 0.0f"). Members: [U]
// retail use (updateRadarRider walks the nodes by mDistance; getRadarRiderLateralPos projects the rider's position,
// relative to the node's origin, onto its axis).
struct sRadarPathNode {
    float mAxisX;                   // 0x00 [U] getRadarRiderLateralPos: the axis the lateral position is measured on
    float mAxisY;                   // 0x04 [U] ditto
    float mOriginX;                 // 0x08 [U] getRadarRiderLateralPos: the origin of that measure
    float mOriginY;                 // 0x0C [U] ditto
    float mDistance;                // 0x10 [U] updateRadarRider: the node's distance along the course
};

CHECK_OFFSET(sRadarPathNode, mAxisX, 0x00);
CHECK_OFFSET(sRadarPathNode, mAxisY, 0x04);
CHECK_OFFSET(sRadarPathNode, mOriginX, 0x08);
CHECK_OFFSET(sRadarPathNode, mOriginY, 0x0C);
CHECK_OFFSET(sRadarPathNode, mDistance, 0x10);
CHECK_SIZE(sRadarPathNode, 0x14);

// The course-progress data of a world: the stream data of kind kBxStreamData_Radar (21), which cPS2ChunkResolve_resolve
// hands to setRadarCourseData. Name ours; [P] the preview's asserts name its first member
// ("pRadarHeader->numRadarPathNodes", "mpRadarHeader->numRadarPathNodes > 1"). The rest: [U] retail use.
struct sRadarHeader {
    int numRadarPathNodes;          // 0x00 [P]; [U] updateRadarRider: the last node is numRadarPathNodes - 1
    int mPathNodeOffset;            // 0x04 [U] setRadarCourseData: the path node table's offset from the header
    int mNumMarkers;                // 0x08 [U] cHUDRadar_renderTracker / renderSplitTracker loop over the markers
    int mMarkerOffset;              // 0x0C [U] setRadarCourseData: the marker table's offset from the header
    float mCourseLength;            // 0x10 [U] updateRadarRider: a rider's distance is mCourseLength minus its
                                    //      distance left; the renders' percentage

    // The tables after the header (setRadarCourseData keeps them in cHUDRadar_segmentTable / cHUDRadar_markerTable).
    sRadarPathNode* getPathNodes() { return (sRadarPathNode*)((char*)this + mPathNodeOffset); }
    char* getMarkers() { return (char*)this + mMarkerOffset; }
};

CHECK_OFFSET(sRadarHeader, numRadarPathNodes, 0x00);
CHECK_OFFSET(sRadarHeader, mPathNodeOffset, 0x04);
CHECK_OFFSET(sRadarHeader, mNumMarkers, 0x08);
CHECK_OFFSET(sRadarHeader, mMarkerOffset, 0x0C);
CHECK_OFFSET(sRadarHeader, mCourseLength, 0x10);

// One rider's course progress for the trackers (cHUDRadar_riderSlots[6], 0x18 bytes). [P] the preview's linkonce
// Reset__15tRadarRiderInfo; retail's out-of-line copy tRadarRiderInfo_Reset (fe/all_in_one_fe) stores 1 in the first
// word and 0 in the other five, and resetRadarRiders inlines it. Member names ours, from [U] retail use.
struct tRadarRiderInfo {
    int mReset;                     // 0x00 [U] Reset / setRadarRiderResetFlag set it, updateRadarRiders clears
                                    //      it; while set updateRadarRider takes the real progress (no step limit)
                                    //      and getRadarRiderLateralPos clears mRelLateralValid
    int mPathNode;                  // 0x04 [U] updateRadarRider: the path node the rider is past (sRadarPathNode index)
    float mDistance;                // 0x08 [U] updateRadarRider: the distance along the course; the renders place it
    float mLateralPos;              // 0x0C [U] updateRadarRider stores getRadarRiderLateralPos
    float mRelLateralPos;           // 0x10 [U] the renders: the lateral position relative to the viewer's, smoothed
    int mRelLateralValid;           // 0x14 [U] the renders set it once mRelLateralPos holds a value (bool, a word)

    // [P] Reset(); [R] tRadarRiderInfo_Reset's body.
    void Reset()
    {
        mReset = 1;
        mPathNode = 0;
        mDistance = 0;
        mLateralPos = 0;
        mRelLateralPos = 0;
        mRelLateralValid = 0;
    }
};

CHECK_OFFSET(tRadarRiderInfo, mReset, 0x00);
CHECK_OFFSET(tRadarRiderInfo, mPathNode, 0x04);
CHECK_OFFSET(tRadarRiderInfo, mDistance, 0x08);
CHECK_OFFSET(tRadarRiderInfo, mLateralPos, 0x0C);
CHECK_OFFSET(tRadarRiderInfo, mRelLateralPos, 0x10);
CHECK_OFFSET(tRadarRiderInfo, mRelLateralValid, 0x14);
CHECK_SIZE(tRadarRiderInfo, 0x18);

// The course data (setRadarCourseData / clearRadarCourseData; [P] the preview's asserts name it mpRadarHeader:
// "!mpRadarHeader", "pRadarData == (const char *) mpRadarHeader") and the riders' progress (resetRadarRiders,
// updateRadarRiders).
extern sRadarHeader* cHUDRadar_mpRadarHeader;
extern sRadarPathNode* cHUDRadar_segmentTable;
extern tRadarRiderInfo cHUDRadar_riderSlots[6];

struct cHUDRadar {
    t2Vector unk_000;                // 0x000 [U] text position x, y (a t2Vector: cHUDRadar_calcLayout stores it as one
                                     //       unaligned doubleword (sdl/sdr), a t2Vector copy); cHUDRadar_renderTracker
                                     //       prints the trophy line there
    float unk_008;                   // 0x008 [U] strip top (cHUDRadar_calcLayout swc1; cHUDRadar_renderTracker lwc1)
    float unk_00C;                   // 0x00C [U] strip bottom (ditto)
    float unk_010;                   // 0x010 [U] strip centre x (ditto)
    float unk_014;                   // 0x014 [U] top of the bar below the top arrow (ditto)
    float unk_018;                   // 0x018 [U] bottom arrow row (ditto)
    float unk_01C;                   // 0x01C [U] pixels per course unit (strip height / 10000; ditto)
    tRect unk_020;                   // 0x020 [U] the tracker rectangle: cHUDRadar_calcLayout copies its area argument (struct
                                     //       copy, sdl/sdr), cHUDRadar_renderSplitTracker reads X / Y / W / H. Possibly the assert's
                                     //       radarLoc (".H")
    float unk_030;                   // 0x030 [U] rectangle h / 10000: split-screen pixels per unit (cHUDRadar_calcLayout swc1;
                                     //       cHUDRadar_renderSplitTracker lwc1)
    int unk_034;                     // 0x034 [U] the viewer's AI index from the last frame: both renders compare and
                                     //       store it (lw/sw)
    //   the vptr 0x038 [R] cHUDRadar_cHUDRadar stores cHUDRadar_vtbl (1 slot), its dtor restores it;
    //       [P] _vt$9cHUDRadar

    // Methods bound to their retail symbols by asm labels.
    cHUDRadar() __asm__("cHUDRadar_cHUDRadar");
    virtual ~cHUDRadar();            // 1 (_$_9cHUDRadar)
    void init(tRect* screenRect, tRect* area) __asm__("cHUDRadar_init");
    void calcLayout(tRect* screenRect, tRect* area) __asm__("cHUDRadar_calcLayout");
    void renderTracker(cRider* rider) __asm__("cHUDRadar_renderTracker");
    void renderSplitTracker(cRider* rider, int right) __asm__("cHUDRadar_renderSplitTracker");
    static void ShowRadar(bool newValue) __asm__("cHUDRadar_ShowRadar");
    static int IsRadarShown() __asm__("cHUDRadar_IsRadarShown");

    static char* markerTable __asm__("cHUDRadar_markerTable");
    static int instanceCount __asm__("cHUDRadar_instanceCount");
    static int ridersResetFlag __asm__("cHUDRadar_ridersResetFlag");
    static int showRadarFlag __asm__("cHUDRadar_showRadarFlag");
    static int texturesLoadedFlag __asm__("cHUDRadar_texturesLoadedFlag");
};

CHECK_OFFSET(cHUDRadar, unk_000, 0x000);
CHECK_OFFSET(cHUDRadar, unk_008, 0x008);
CHECK_OFFSET(cHUDRadar, unk_00C, 0x00C);
CHECK_OFFSET(cHUDRadar, unk_010, 0x010);
CHECK_OFFSET(cHUDRadar, unk_014, 0x014);
CHECK_OFFSET(cHUDRadar, unk_018, 0x018);
CHECK_OFFSET(cHUDRadar, unk_01C, 0x01C);
CHECK_OFFSET(cHUDRadar, unk_020, 0x020);
CHECK_OFFSET(cHUDRadar, unk_030, 0x030);
CHECK_OFFSET(cHUDRadar, unk_034, 0x034);
CHECK_SIZE(cHUDRadar, 0x3C);
RETAIL_VTABLE_ALIAS("_vt$9cHUDRadar", "cHUDRadar_vtbl")

extern int cOVStateManager_mIsPauseDialog;

extern "C" float getRadarRiderLateralPos(int idx);
extern "C" void cOVStateManager_triggerPauseMenu();
extern "C" void resetRadarRiders();
extern "C" void setRadarCourseData(sRadarHeader* data);
extern "C" void setRadarRiderResetFlag(int riderIndex);
extern "C" void updateRadarRider(int i);

#endif /* FE_HUDRADAR_H */
