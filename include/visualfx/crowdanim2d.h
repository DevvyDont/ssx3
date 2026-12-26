#ifndef VISUALFX_CROWDANIM2D_H
#define VISUALFX_CROWDANIM2D_H

// The flat crowd's animations: cCrowdRender2D has their pictures, a cCrowdAnim2D plays them. The names are EA's, from
// SSX On Tour's debug data. There is one animation, so much of what these can do is unused.

#include "layout.h"
#include "bx/memory.h"

struct SHAPE;
struct cCrowdRender2D;

enum eCrowdAnimation { kCA_Cheer = 0, kCAnim_Num = 1 };
enum eCrowdState {
    kCState_Default = 0, kCState_IdleSit = 0, kCState_LowCheer = 1, kCState_MedCheer = 2, kCState_BigCheer = 3,
    kCState_Num = 4
};
// Forwards or backwards to the end, to and fro, or round and round.
enum eAnimPlayType { kAT_Fwd = 0, kAT_Bck = 1, kAT_CycF = 2, kAT_CycB = 3, kAT_CycLoop = 4 };
// When an animation may give way to the next one: at its first frame, at its last or at once.
enum eAnimExitType { kAE_First = 0, kAE_Last = 1, kAE_Any = 2, kAE_None = 3 };

// The way from one animation to another.
struct tAnimState {
    eCrowdAnimation Anim;           // 0x0
    eAnimPlayType AType;            // 0x4
    eAnimExitType EType;            // 0x8
};

struct tCrowdAnim {
    eCrowdAnimation animID;         // 0x00
    int iNumFrame;                  // 0x04
    char sFrames[16][5];            // 0x08 the frames' names in the file
    SHAPE* pShpFrames[16];          // 0x58
    int iTexID[16];                 // 0x98
};

struct cCrowdAnim2D {
    eCrowdState m_TargetState;      // 0x000
    eCrowdAnimation m_CurrentAnimation; // 0x004
    eAnimPlayType m_CurrentPlayType; // 0x008
    int m_iCurrentFrame;            // 0x00C
    int m_iCurrentFrameTexID;       // 0x010
    int m_iUpdateTick;              // 0x014 how many ticks a frame stays
    int m_iLastTick;                // 0x018
    cCrowdRender2D* m_pCR2D;        // 0x01C

    cCrowdAnim2D(cCrowdRender2D* pCR2D);
    // The frame after this one; may turn the direction around.
    int advanceFrame(int iCurrFrame, int iNumFrame, eAnimPlayType& PlayType);
    void update();
    static void operator delete(void* p) { operator_delete((int*)p); }
};

struct cCrowdRender2D {
    char* m_pShpFile;               // 0x000
    int m_iWidth;                   // 0x004
    int m_iHeight;                  // 0x008
    unsigned int m_uiType;          // 0x00C

    static tCrowdAnim mAnimTable[kCAnim_Num] __asm__("cCrowdRender2D_mAnimTable");
    static tAnimState mAnimStateMap[kCAnim_Num][kCAnim_Num] __asm__("cCrowdRender2D_mAnimStateMap");    // from, to
    static eCrowdAnimation mTargetAnimCrowdState[kCState_Num] __asm__("cCrowdRender2D_mTargetAnimCrowdState");

    cCrowdRender2D();
    ~cCrowdRender2D();
    void init();
    void purge();
    cCrowdAnim2D* constructCrowdAnim2D();
    int getNumAnimFrame(eCrowdAnimation animID) const { return mAnimTable[animID].iNumFrame; }
    int getAnimFramTexID(eCrowdAnimation animID, int iFrame) const { return mAnimTable[animID].iTexID[iFrame]; }
    static void operator delete(void* p) { operator_delete((int*)p); }
};

CHECK_SIZE(tAnimState, 0xC);
CHECK_SIZE(tCrowdAnim, 0xD8);
CHECK_SIZE(cCrowdAnim2D, 0x20);
CHECK_SIZE(cCrowdRender2D, 0x10);

#endif
