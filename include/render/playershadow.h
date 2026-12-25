#ifndef RENDER_PLAYERSHADOW_H
#define RENDER_PLAYERSHADOW_H

// cPlayerShadow: a rider's projected shadow (render/playershadow): the projection plane and axes, the projection and
// texture-projection matrices, the shadow texture size and the six bones the shadow is fitted to. Methods:
// the constructor, the destructor and InitBones.
// Size 0x1A0 [R] (the retail allocation; On Tour's is the same). A FLAT layout, like main/game.h: member names,
// order and offsets are EA's, from SSX On Tour's PSP DWARF ([O]), and every retail access in the methods
// falls on a member start.

#include "layout.h"
#include "bx/math3d.h"
#include "bx/memory.h"



// EA's t4Matrix with t4mat's operators (On Tour; the name is ours, math3d.h's t4Matrix has none of them): m(i, j) is
// what component i of a row vector adds to component j of the result.
struct tProjMatrix : t4Matrix {
    tProjMatrix() {}
    tProjMatrix(const tProjMatrix& o);
    tProjMatrix& operator=(const tProjMatrix& o);
    float& operator()(int i, int j) { return (&row[j].x)[i]; }
    const float& operator()(int i, int j) const { return (&row[j].x)[i]; }
    tProjMatrix operator*(const tProjMatrix& b) const;      // this one first, then b
    void transpose();
};

struct cPlayerShadow {
    t3Vector mObjUp;                // 0x000 [O]
    t3Vector mProjPos;              // 0x00C [O]
    t3Vector mProjNorm;             // 0x018 [O]
    float mProjD;                   // 0x024 [O]
    t3Vector mProjUp;               // 0x028 [O]
    t3Vector mProjRight;            // 0x034 [O]
    float mDXL;                     // 0x040 [O]
    float mDXR;                     // 0x044 [O]
    float mDYU;                     // 0x048 [O]
    float mDYD;                     // 0x04C [O]
    tProjMatrix mProjMat;           // 0x050 [O]
    tProjMatrix mCProjMat;          // 0x090 [O]
    tProjMatrix mUVProjMat;         // 0x0D0 [O]
    tProjMatrix mTUVProjMat;        // 0x110 [O]
    t4Vector mTUVScale;             // 0x150 [O]
    t4Vector mTUVTrans;             // 0x160 [O]
    int mLockTexture;               // 0x170 [O]
    int mShadowTexWidth;            // 0x174 [O]
    int mShadowTexHeight;           // 0x178 [O]
    int ShadowBone[6];              // 0x17C [O]
    char unk_194[0xC];              // 0x194 padding

    int GetShadowLockTID() const { return mLockTexture; }
    const t4Matrix& GetTUVProjMat() const { return mTUVProjMat; }
    const t4Vector& GetTUVScale() const { return mTUVScale; }
    const t4Vector& GetTUVTrans() const { return mTUVTrans; }

    // Methods bound to their retail symbols by asm labels.
    cPlayerShadow() __asm__("cPlayerShadow_cPlayerShadow__FPv");
    void InitBones(int head, int lHand, int rHand, int lFoot, int rFoot, int hips) __asm__("cPlayerShadow_InitBones");
    // The projection along @p lightNorm that has the bones around @p objPos in it. The last argument isn't read.
    void CalculateShadowProjection(const t3Vector& objPos, const t3Vector& objUp, const t3Vector& lightNorm,
                                   const t4Matrix* pBones, const t4Vector* pHotSpot) __asm__("func_00374D00");
    void AddShadow() __asm__("cPlayerShadow_AddShadow");
    void LockShadowTexture() __asm__("cPlayerShadow_LockShadowTexture");

    // Destructor: g++ 2.95 names its symbol itself (_$_<n>cX).
    ~cPlayerShadow();
    static void operator delete(void* p) { operator_delete((int*)p); }
};

CHECK_OFFSET(cPlayerShadow, mObjUp, 0x000);
CHECK_OFFSET(cPlayerShadow, mProjPos, 0x00C);
CHECK_OFFSET(cPlayerShadow, mProjNorm, 0x018);
CHECK_OFFSET(cPlayerShadow, mProjD, 0x024);
CHECK_OFFSET(cPlayerShadow, mProjUp, 0x028);
CHECK_OFFSET(cPlayerShadow, mProjRight, 0x034);
CHECK_OFFSET(cPlayerShadow, mDXL, 0x040);
CHECK_OFFSET(cPlayerShadow, mDXR, 0x044);
CHECK_OFFSET(cPlayerShadow, mDYU, 0x048);
CHECK_OFFSET(cPlayerShadow, mDYD, 0x04C);
CHECK_OFFSET(cPlayerShadow, mProjMat, 0x050);
CHECK_OFFSET(cPlayerShadow, mCProjMat, 0x090);
CHECK_OFFSET(cPlayerShadow, mUVProjMat, 0x0D0);
CHECK_OFFSET(cPlayerShadow, mTUVProjMat, 0x110);
CHECK_OFFSET(cPlayerShadow, mTUVScale, 0x150);
CHECK_OFFSET(cPlayerShadow, mTUVTrans, 0x160);
CHECK_OFFSET(cPlayerShadow, mLockTexture, 0x170);
CHECK_OFFSET(cPlayerShadow, mShadowTexWidth, 0x174);
CHECK_OFFSET(cPlayerShadow, mShadowTexHeight, 0x178);
CHECK_OFFSET(cPlayerShadow, ShadowBone, 0x17C);
CHECK_SIZE(cPlayerShadow, 0x1A0);

#endif
