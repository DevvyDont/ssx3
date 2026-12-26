#ifndef FE_HUDRADAR_H
#define FE_HUDRADAR_H
#pragma interface

// cHUDRadar: the in-race course-progress tracker of the HUD (a vertical strip with the riders' and course markers'
// icons placed by distance; the 1-player view has a "trophy box" text line, split screen a thin line per panel). EA's
// source fe/hudradar.cpp (preview assert strings, e.g. "radarLoc.H > (messageHeight + (offScreenArrowHeight * 2.0f))";
// retail code sits in the decomp's unit fe/hudradar). Name: the preview's vtable section _vt$9cHUDRadar pairs with
// retail cHUDRadar_vtbl (builds/x/v2/vtables_v2.tsv) and its slot 1 (preview 0x001D1930) matches the retail destructor
// _$_9cHUDRadar; the preview also keeps the static inlines IsRadarShown__9cHUDRadar / ShowRadar__9cHUDRadarb (a gp
// global, not a member). On Tour has no cHUDRadar.
//
// Size 0x3C: one per rider info of cOVStateHUD1P (fe/ovstatehud.h: char unk_08[0x3C] at +0x8 of each tHUDRiderInfo,
// built by the constructor cHUDRadar::cHUDRadar, which stores the vptr at +0x38 - the last word - and counts live instances
// in cHUDRadar_instanceCount; the destructor _$_9cHUDRadar undoes both). No allocation of its own. No base class; the class
// declares a virtual destructor, so g++ 2.95 puts the vptr after its data (0x38).
// Methods: ctor cHUDRadar::cHUDRadar, dtor _$_9cHUDRadar (vtable slot 1, the only slot), init/layout cHUDRadar::init (loads
// the shared icons and font, then cHUDRadar::calcLayout lays it out), 1-player render cHUDRadar::renderTracker, split-screen render
// cHUDRadar::renderSplitTracker. updateRadarRiders and setRadarRiderResetFlag ... resetRadarRiders are statics (course progress of all riders).
//
// A real C++ class (`#pragma interface`; the equate binds g++'s _vt$9cHUDRadar to cHUDRadar_vtbl). Evidence tags: [R]
// retail ctor / dtor; [U] retail usage
// (asm of cHUDRadar::calcLayout / cHUDRadar::renderTracker / cHUDRadar::renderSplitTracker; their C views sTrophyBox_EDA0 / sTrophyBox_FB40 /
// sTrophyBox_20EC18 in src/fe/hudradar.cpp); [P] the preview build.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"         // __builtin_delete (the destructor's delete)
#include "render/2drender.h"   // tRect
#include "bx/math3d.h"          // t2Vector


struct cRider;
struct cFont;
struct cTextureElement;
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

    float getAxisX() const { return mAxisX; }
    float getAxisY() const { return mAxisY; }
    float getOffsetX(const t4Vector& position) const { return position.x - mOriginX; }
    float getOffsetY(const t4Vector& position) const { return position.y - mOriginY; }
};

CHECK_OFFSET(sRadarPathNode, mAxisX, 0x00);
CHECK_OFFSET(sRadarPathNode, mAxisY, 0x04);
CHECK_OFFSET(sRadarPathNode, mOriginX, 0x08);
CHECK_OFFSET(sRadarPathNode, mOriginY, 0x0C);
CHECK_OFFSET(sRadarPathNode, mDistance, 0x10);
CHECK_SIZE(sRadarPathNode, 0x14);

// A checkpoint or another mark on the course (0x8 bytes; name ours). [U] the renders: the icon after the five of the
// strip and the riders, and the place on it.
struct sRadarMarker {
    int mType;                      // 0x0
    float mDistance;                // 0x4 along the course

    enum { kCheckpoint = 1 };       // [U] left out of a timed event under the rule NoCheckpoints
};

CHECK_SIZE(sRadarMarker, 0x8);

// The course-progress data of a world: the stream data of kind kBxStreamData_Radar (21), which
// cPS2ChunkResolve::resolve hands to setRadarCourseData. Name ours; [P] the preview's asserts name its first member
// ("pRadarHeader->numRadarPathNodes", "mpRadarHeader->numRadarPathNodes > 1"). The rest: [U] retail use.
struct sRadarHeader {
    int numRadarPathNodes;          // 0x00 [P]; [U] updateRadarRider: the last node is numRadarPathNodes - 1
    int mPathNodeOffset;            // 0x04 [U] setRadarCourseData: the path node table's offset from the header
    int mNumMarkers;                // 0x08 [U] cHUDRadar::renderTracker / renderSplitTracker loop over the markers
    int mMarkerOffset;              // 0x0C [U] setRadarCourseData: the marker table's offset from the header
    float mCourseLength;            // 0x10 [U] updateRadarRider: a rider's distance is mCourseLength minus its
                                    //      distance left; the renders' percentage

    // The tables after the header (setRadarCourseData keeps them in cHUDRadar).
    sRadarPathNode* getPathNodes() { return (sRadarPathNode*)((char*)this + mPathNodeOffset); }
    sRadarMarker* getMarkers() { return (sRadarMarker*)((char*)this + mMarkerOffset); }
};

CHECK_OFFSET(sRadarHeader, numRadarPathNodes, 0x00);
CHECK_OFFSET(sRadarHeader, mPathNodeOffset, 0x04);
CHECK_OFFSET(sRadarHeader, mNumMarkers, 0x08);
CHECK_OFFSET(sRadarHeader, mMarkerOffset, 0x0C);
CHECK_OFFSET(sRadarHeader, mCourseLength, 0x10);

// One rider's course progress for the trackers (cHUDRadar_riderSlots[6], 0x18 bytes). Reset is [P] the preview's
// Reset__15tRadarRiderInfo. Member names ours, from [U] retail use.
struct tRadarRiderInfo {
    int mReset;                     // 0x00 [U] Reset / setRadarRiderResetFlag set it, updateRadarRiders clears
                                    //      it; while set updateRadarRider takes the real progress (no step limit)
                                    //      and getRadarRiderLateralPos clears mRelLateralValid
    int mPathNode;                  // 0x04 [U] updateRadarRider: the path node the rider is past (sRadarPathNode index)
    float mDistance;                // 0x08 [U] updateRadarRider: the distance along the course; the renders place it
    float mLateralPos;              // 0x0C [U] updateRadarRider stores getRadarRiderLateralPos
    float mRelLateralPos;           // 0x10 [U] the renders: the lateral position relative to the viewer's, smoothed
    int mRelLateralValid;           // 0x14 [U] the renders set it once mRelLateralPos holds a value (bool, a word)

    void Reset() __asm__("tRadarRiderInfo_Reset");
};

inline void tRadarRiderInfo::Reset()
{
    mReset = 1;
    mPathNode = 0;
    mDistance = 0;
    mLateralPos = 0;
    mRelLateralPos = 0;
    mRelLateralValid = 0;
}

CHECK_OFFSET(tRadarRiderInfo, mReset, 0x00);
CHECK_OFFSET(tRadarRiderInfo, mPathNode, 0x04);
CHECK_OFFSET(tRadarRiderInfo, mDistance, 0x08);
CHECK_OFFSET(tRadarRiderInfo, mLateralPos, 0x0C);
CHECK_OFFSET(tRadarRiderInfo, mRelLateralPos, 0x10);
CHECK_OFFSET(tRadarRiderInfo, mRelLateralValid, 0x14);
CHECK_SIZE(tRadarRiderInfo, 0x18);

// One of the tracker's icons (cHUDRadar::IconTable; name ours): the texture's name, its size on the screen, the
// texture.
struct tRadarIcon {
    int mHashName;                  // 0x0 [U] init: cUITextureBank::getElementByHashname
    float mWidth;                   // 0x4
    float mHeight;                  // 0x8
    cTextureElement* mpTexture;     // 0xC [U] init stores it
};

CHECK_SIZE(tRadarIcon, 0x10);

struct cHUDRadar {
    // (Members' names ours, from calcLayout, which sets them all but the last, and the two renders.)
    t2Vector mTextPosition;         // 0x000 where the percentage done stands
    float mTop;                     // 0x008 the row of the arrows for riders ahead of the strip
    float mBottomArrowY;            // 0x00C the row of the arrows for riders behind it
    float mCentreX;                 // 0x010
    float mBarTop;                  // 0x014
    float mBarBottom;               // 0x018
    float mPixelsPerUnit;           // 0x01C the bar's height for the kWindowLength units of course it shows
    tRect mArea;                    // 0x020 the rectangle it was laid out in
    float mSplitPixelsPerUnit;      // 0x030 the same for the whole rectangle, as split screen draws it
    int mLastViewer;                // 0x034 the rider the last frame was drawn for
    //   the vptr 0x038 [R] cHUDRadar::cHUDRadar stores cHUDRadar_vtbl (1 slot), its dtor restores it;
    //       [P] _vt$9cHUDRadar

    // IconTable's entries (names ours): [U] the renders. The markers' icons follow their types.
    enum {
        kIcon_Bar = 0, kIcon_Viewer = 1, kIcon_Computer = 2, kIcon_Human = 3, kIcon_Arrow = 4, kIcon_Marker = 5,
        kIcon_SplitViewer = 8, kIcon_SplitComputer = 9, kIcon_SplitHuman = 10, kNumIcons = 11
    };
    enum { kMaxRiders = 6 };

    cHUDRadar();
    virtual ~cHUDRadar();            // 1 (_$_9cHUDRadar)
    void init(tRect* screenRect, tRect* area);
    void calcLayout(tRect* screenRect, tRect* area);
    void renderTracker(cRider* rider);
    void renderSplitTracker(cRider* rider, int right);
    static void ShowRadar(bool bShow) { showRadarFlag = bShow; }        // [P]
    static int IsRadarShown() { return showRadarFlag; }                 // [P]

    // The course's data and how far each rider is on it.
    static sRadarHeader* mpRadarHeader __asm__("cHUDRadar_mpRadarHeader");          // [P]
    static sRadarPathNode* PathNodes __asm__("cHUDRadar_segmentTable");
    static sRadarMarker* Markers __asm__("cHUDRadar_markerTable");
    static tRadarRiderInfo RiderInfo[kMaxRiders] __asm__("cHUDRadar_riderSlots");

    static tRadarIcon IconTable[kNumIcons] __asm__("cHUDRadar_textureTable");
    static cFont* Font __asm__("cHUDRadar_font");
    static int instanceCount __asm__("cHUDRadar_instanceCount");
    static int ridersResetFlag __asm__("cHUDRadar_ridersResetFlag");
    static int showRadarFlag __asm__("cHUDRadar_showRadarFlag");
    static int texturesLoadedFlag __asm__("cHUDRadar_texturesLoadedFlag");
};

CHECK_OFFSET(cHUDRadar, mTextPosition, 0x000);
CHECK_OFFSET(cHUDRadar, mTop, 0x008);
CHECK_OFFSET(cHUDRadar, mBottomArrowY, 0x00C);
CHECK_OFFSET(cHUDRadar, mCentreX, 0x010);
CHECK_OFFSET(cHUDRadar, mBarTop, 0x014);
CHECK_OFFSET(cHUDRadar, mBarBottom, 0x018);
CHECK_OFFSET(cHUDRadar, mPixelsPerUnit, 0x01C);
CHECK_OFFSET(cHUDRadar, mArea, 0x020);
CHECK_OFFSET(cHUDRadar, mSplitPixelsPerUnit, 0x030);
CHECK_OFFSET(cHUDRadar, mLastViewer, 0x034);
CHECK_SIZE(cHUDRadar, 0x3C);
RETAIL_VTABLE_ALIAS("_vt$9cHUDRadar", "cHUDRadar_vtbl")

// cHUDRadar's statics by their symbols, for pc/.
extern sRadarHeader* cHUDRadar_mpRadarHeader;
extern sRadarPathNode* cHUDRadar_segmentTable;
extern tRadarRiderInfo cHUDRadar_riderSlots[6];

extern "C" float getRadarRiderLateralPos(int idx);
extern "C" void clearRadarCourseData();
void clearRadarCourseData(void*) __asm__("clearRadarCourseData");    // (ps2chunkresolve hands it the header)
extern "C" void resetRadarRiders();
extern "C" void setRadarCourseData(sRadarHeader* data);
extern "C" void setRadarRiderResetFlag(int riderIndex);
extern "C" void updateRadarRider(int i);
extern "C" void updateRadarRiders();

#endif /* FE_HUDRADAR_H */
