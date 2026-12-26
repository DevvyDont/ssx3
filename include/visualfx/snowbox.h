#ifndef VISUALFX_SNOWBOX_H
#define VISUALFX_SNOWBOX_H

// cSnowBox: a box of falling flakes that goes with the camera (visualfx/snowfall.h). docs/classes/snowfall.md says
// where the names and offsets come from.

#include "layout.h"
#include "bx/math3d.h"
#include "bx/matrixvu.h"
#include "ui/uithing.h"           /* tARGB */
#include "bx/memory.h"

// cSnowBox::mSnowBoxType.
enum eSnowBoxType { eSnowBoxFlake = 0, eSnowBoxFluff = 1 };

struct t4Matrix;
struct t4Vector;
struct tWorldPainterSnowfallParameters;

struct cSnowBox {
    int mViewNum;                   // 0x000
    int mSnowBoxType;               // 0x004
    int mNumFlakes;                 // 0x008
    float mBoxScale;                // 0x00C
    float mWindScale;               // 0x010
    float mFlakeSize;               // 0x014
    float mOpacity;                 // 0x018
    float mGravity;                 // 0x01C
    t4Vector mOffset;               // 0x020
    t4Vector mWindNext;             // 0x030
    t4Vector mWindLast;             // 0x040
    t4MatrixVU mBoxMatrix;            // 0x050
    float mCurrentTimeToWindChange; // 0x090
    float mTotalTimeToWindChange;   // 0x094
    int mRandSeed;                  // 0x098
    int mRandSeed2;                 // 0x09C
    int mRandSeed3;                 // 0x0A0
    float mColourR;                 // 0x0A4
    float mColourG;                 // 0x0A8
    float mColourB;                 // 0x0AC
    int mResetWind;                 // 0x0B0
    char unk_0B4[0xC];              // 0x0B4 padding

    void resetWind();
    void update(const tWorldPainterSnowfallParameters& params);
    void updateForCameraPosition(const t4Vector& delta);
    void render(t4Matrix& snowMatrix, float x, float y, float z);   // from x, y, z of its cells on, one each way

    cSnowBox(int viewNum, int snowBoxType, float boxScale, float flakeSize, float opacity, float gravity)
        __asm__("__8cSnowBoxiiffff");
    ~cSnowBox();
    static void operator delete(void* p) { operator_delete((int*)p); }
};

CHECK_OFFSET(cSnowBox, mViewNum, 0x000);
CHECK_OFFSET(cSnowBox, mSnowBoxType, 0x004);
CHECK_OFFSET(cSnowBox, mNumFlakes, 0x008);
CHECK_OFFSET(cSnowBox, mBoxScale, 0x00C);
CHECK_OFFSET(cSnowBox, mWindScale, 0x010);
CHECK_OFFSET(cSnowBox, mFlakeSize, 0x014);
CHECK_OFFSET(cSnowBox, mOpacity, 0x018);
CHECK_OFFSET(cSnowBox, mGravity, 0x01C);
CHECK_OFFSET(cSnowBox, mOffset, 0x020);
CHECK_OFFSET(cSnowBox, mWindNext, 0x030);
CHECK_OFFSET(cSnowBox, mWindLast, 0x040);
CHECK_OFFSET(cSnowBox, mBoxMatrix, 0x050);
CHECK_OFFSET(cSnowBox, mCurrentTimeToWindChange, 0x090);
CHECK_OFFSET(cSnowBox, mTotalTimeToWindChange, 0x094);
CHECK_OFFSET(cSnowBox, mRandSeed, 0x098);
CHECK_OFFSET(cSnowBox, mRandSeed2, 0x09C);
CHECK_OFFSET(cSnowBox, mRandSeed3, 0x0A0);
CHECK_OFFSET(cSnowBox, mColourR, 0x0A4);
CHECK_OFFSET(cSnowBox, mColourG, 0x0A8);
CHECK_OFFSET(cSnowBox, mColourB, 0x0AC);
CHECK_OFFSET(cSnowBox, mResetWind, 0x0B0);
CHECK_SIZE(cSnowBox, 0xC0);

// The per-box parameters the renderer draws a snow box's flakes and fluffs from.
struct tSnowBoxData {
    t4Vector mParticleOffset;       // 0x00
    t4Vector mColour;               // 0x10
    int mNumFlakes;                 // 0x20
    int mRandSeed;                  // 0x24
    int mRandSeed2;                 // 0x28
    int mRandSeed3;                 // 0x2C
    float mMinX;                    // 0x30
    float mMinY;                    // 0x34
    float mMinZ;                    // 0x38
    float mFlakeSize;               // 0x3C
    float mMaxX;                    // 0x40
    float mMaxY;                    // 0x44
    float mMaxZ;                    // 0x48
    float mBoxScale;                // 0x4C
    t4MatrixVU mSnowBoxToWorldMatrix; // 0x50
};

CHECK_OFFSET(tSnowBoxData, mParticleOffset, 0x00);
CHECK_OFFSET(tSnowBoxData, mColour, 0x10);
CHECK_OFFSET(tSnowBoxData, mNumFlakes, 0x20);
CHECK_OFFSET(tSnowBoxData, mRandSeed, 0x24);
CHECK_OFFSET(tSnowBoxData, mRandSeed2, 0x28);
CHECK_OFFSET(tSnowBoxData, mRandSeed3, 0x2C);
CHECK_OFFSET(tSnowBoxData, mMinX, 0x30);
CHECK_OFFSET(tSnowBoxData, mFlakeSize, 0x3C);
CHECK_OFFSET(tSnowBoxData, mMaxX, 0x40);
CHECK_OFFSET(tSnowBoxData, mBoxScale, 0x4C);
CHECK_OFFSET(tSnowBoxData, mSnowBoxToWorldMatrix, 0x50);
CHECK_SIZE(tSnowBoxData, 0x90);

struct tWorldPainterSnowfallParameters {
    float mFlakeRatio;              // 0x00
    float mFlakeWindRatio;          // 0x04
    float mFluffRatio;              // 0x08
    float mFluffWindRatio;          // 0x0C
    float mFlakeSize;               // 0x10
    float mWindRotation;            // 0x14
    float mSnowFlurries;            // 0x18
    float mGravityMultiplier;       // 0x1C
    float mFlakeColourA;            // 0x20
    float mFlakeColourR;            // 0x24
    float mFlakeColourG;            // 0x28
    float mFlakeColourB;            // 0x2C
    float mFluffColourA;            // 0x30
    float mFluffColourR;            // 0x34
    float mFluffColourG;            // 0x38
    float mFluffColourB;            // 0x3C
};

CHECK_OFFSET(tWorldPainterSnowfallParameters, mFlakeRatio, 0x00);
CHECK_OFFSET(tWorldPainterSnowfallParameters, mGravityMultiplier, 0x1C);
CHECK_OFFSET(tWorldPainterSnowfallParameters, mFlakeColourA, 0x20);
CHECK_OFFSET(tWorldPainterSnowfallParameters, mFluffColourA, 0x30);
CHECK_OFFSET(tWorldPainterSnowfallParameters, mFluffColourB, 0x3C);
CHECK_SIZE(tWorldPainterSnowfallParameters, 0x40);

#endif
