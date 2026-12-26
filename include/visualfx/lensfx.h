#ifndef VISUALFX_LENSFX_H
#define VISUALFX_LENSFX_H
#pragma interface

// cLensFxMan: halos around lights, and the sun with its reflections in the lens. How much of a light can be seen is
// read back from the depth buffer, a frame late. docs/classes/lensfx.md says where the names and offsets come from.

#include "intersect/bxnash.h"
#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "render/argb.h"
#include "render/2drender.h"
#include "bx/memman.h"          // __builtin_delete (the destructors' delete)

// A world light halo. Retail's record is more compact than the PSP one (no intensity / direction pads) and keeps one
// occlusion value per view.
struct tHaloRecord {
    // Halo types, m_iFlags & 0x70 (names ours, by size).
    enum eHaloType { kHaloType_Medium = 0x10, kHaloType_Small = 0x20, kHaloType_Large = 0x40,
                     kHaloType_Mask = 0x70 };
    cTypedSpaceNode m_iIntersect;   // 0x00 its link in the octree (intersect/nash.h)
    unsigned int m_iFlags;          // 0x0C
    float m_fvColor[3];             // 0x10
    float m_fvWorldPos[3];          // 0x1C
    float m_fvMin[3];               // 0x28
    float m_fvMax[3];               // 0x34
    float m_fOcclude[2];            // 0x40 by view: how much of it can be seen
};

CHECK_OFFSET(tHaloRecord, m_iIntersect, 0x00);
CHECK_OFFSET(tHaloRecord, m_iFlags, 0x0C);
CHECK_OFFSET(tHaloRecord, m_fvColor, 0x10);
CHECK_OFFSET(tHaloRecord, m_fvWorldPos, 0x1C);
CHECK_OFFSET(tHaloRecord, m_fvMin, 0x28);
CHECK_OFFSET(tHaloRecord, m_fvMax, 0x34);
CHECK_OFFSET(tHaloRecord, m_fOcclude, 0x40);
CHECK_SIZE(tHaloRecord, 0x48);

// The view the halos are processed against. cLensFxMan::ProcessLens fills it from the
// graphics manager each view; cSunHalo::Process / cLightHalo::Process read it.
struct tViewInfo {
    tRect mViewRect;                // 0x000
    t4Matrix mViewMat;              // 0x010
    float mFOV;                     // 0x050
    float mZNear;                   // 0x054
    float mZFar;                    // 0x058
    char unk_05C[0x4];              // 0x05C padding (t4Matrix alignment)
};

CHECK_OFFSET(tViewInfo, mViewRect, 0x000);
CHECK_OFFSET(tViewInfo, mViewMat, 0x010);
CHECK_OFFSET(tViewInfo, mFOV, 0x050);
CHECK_OFFSET(tViewInfo, mZNear, 0x054);
CHECK_OFFSET(tViewInfo, mZFar, 0x058);
CHECK_OFFSET(tViewInfo, unk_05C, 0x05C);
CHECK_SIZE(tViewInfo, 0x60);

// A screen-space halo: the rectangle whose depth samples decide its visibility.
struct cHalo {
    tRect mZRect;                   // 0x000 what can hide it, on the screen
    tRect mZSRect;                  // 0x010 the part of that which is read back
    tHaloRecord* mpHalo;            // 0x020
    float mZDist;                   // 0x024 its depth
    float mAngle;                   // 0x028
    unsigned short mbOnScreen;      // 0x02C
    unsigned short mbRequestZSample; // 0x02E the depth is to be read back

    cHalo();
};

CHECK_OFFSET(cHalo, mZRect, 0x000);
CHECK_OFFSET(cHalo, mZSRect, 0x010);
CHECK_OFFSET(cHalo, mpHalo, 0x020);
CHECK_OFFSET(cHalo, mZDist, 0x024);
CHECK_OFFSET(cHalo, mAngle, 0x028);
CHECK_OFFSET(cHalo, mbOnScreen, 0x02C);
CHECK_OFFSET(cHalo, mbRequestZSample, 0x02E);
CHECK_SIZE(cHalo, 0x30);

// A world light's halo.
struct cLightHalo : cHalo {
    // inherited from cHalo (0x00-0x2F): mZRect, mZSRect, mpHalo, mZDist, mAngle, mbOnScreen, mbRequestZSample
    // --- cLightHalo (no data)

    void Render(int idx);
    void Process(tViewInfo& viewInfo);
};

CHECK_SIZE(cLightHalo, 0x30);

// One element of the sun's lens flare.
struct tSunLens {
    int mType;                      // 0x000 the quarter of the texture
    float mPosition;                // 0x004 along the line from the sun through the middle
    float mScale;                   // 0x008
    tARGB mColor;                   // 0x00C

    // Which quarter of the texture it is (names ours).
    enum { kTopLeft = 0, kTopRight = 1, kBottomLeft = 2, kBottomRight = 3 };

    tSunLens() {}
};

CHECK_OFFSET(tSunLens, mType, 0x000);
CHECK_OFFSET(tSunLens, mPosition, 0x004);
CHECK_OFFSET(tSunLens, mScale, 0x008);
CHECK_OFFSET(tSunLens, mColor, 0x00C);
CHECK_SIZE(tSunLens, 0x1C);

// The sun's halo and lens flare for one view.
struct cSunHalo : cHalo {
    tSunLens mSunLens[16];          // 0x030 its reflections
    t4Vector mScreenPosition;       // 0x1F0
    int mNumLens;                   // 0x200
    float mfOcclude;                // 0x204 how much of it can be seen
    char unk_208[0x8];              // 0x208 padding (16-aligned class)

    void InitLens();
    void Process(tViewInfo& viewInfo, int viewId);
    void Render(tViewInfo& viewInfo, int viewId);
    void RenderLens(tViewInfo& viewInfo);

    cSunHalo();
};

CHECK_OFFSET(cSunHalo, mSunLens, 0x030);
CHECK_OFFSET(cSunHalo, mScreenPosition, 0x1F0);
CHECK_OFFSET(cSunHalo, mNumLens, 0x200);
CHECK_OFFSET(cSunHalo, mfOcclude, 0x204);
CHECK_OFFSET(cSunHalo, unk_208, 0x208);
CHECK_SIZE(cSunHalo, 0x210);

// The lens-flare manager. The game's instance is
// cGame::LensFxMan (main/game.h), a cPS2LensFxMan.
struct cLensFxMan {
    tViewInfo mViewInfo;            // 0x000
    int mNumHalo[1][2];             // 0x060 by view
    cLightHalo mLightHalo[1][2][256]; // 0x068 by view
    char unk_6068[0x8];             // 0x6068 padding (cSunHalo is 16-aligned)
    cSunHalo mSunHalo[1][2];        // 0x6070 by view
    int mNumViews;                  // 0x6490
    int mbLocked;                   // 0x6494 no depth is read back
    int unk_6498;                   // 0x6498 placed by the vptr at 0x649C; no retail access (On Tour's next member

    cLensFxMan();

    // The virtuals, in retail slot order (cLensFxMan_vtbl).
    virtual ~cLensFxMan();
    virtual void beginDrawFrame();
    virtual void endDrawFrame();
    // Slot 4 (__pure_virtual here; cPS2LensFxMan::sampleZBuffer): samples @p halo's depth area; nonzero with the
    // visible fraction in *visibility, 0 when no sample is ready.
    virtual int sampleZBuffer(cHalo* halo, float* visibility) = 0;

    void Reset(int i);
    void AddHalo(tHaloRecord* haloRecord, int i);
    // The graphics manager's per-frame lens callback (registered by the ctor with the manager as its parameter).
    static void _drawFrameCallBack(void* data);
    void AddLightHalos(tHaloRecord* const* halos, int count, int clip, int i);
    void render(int i);
    void ProcessLens(int idx);
    void DrawLens(int i);
    void SampleLens();
    void SetNumViews(int numViews);
    void Lock(bool locked);
    static float getHaloRadius(int type);

    static int mbDrawSun __asm__("cLensFxMan_mbDrawSun");
};

CHECK_OFFSET(cLensFxMan, mViewInfo, 0x000);
CHECK_OFFSET(cLensFxMan, mNumHalo, 0x060);
CHECK_OFFSET(cLensFxMan, mLightHalo, 0x068);
CHECK_OFFSET(cLensFxMan, unk_6068, 0x6068);
CHECK_OFFSET(cLensFxMan, mSunHalo, 0x6070);
CHECK_OFFSET(cLensFxMan, mNumViews, 0x6490);
CHECK_OFFSET(cLensFxMan, mbLocked, 0x6494);
CHECK_OFFSET(cLensFxMan, unk_6498, 0x6498);
CHECK_SIZE(cLensFxMan, 0x64A0);
RETAIL_VTABLE_ALIAS("_vt$10cLensFxMan", "cLensFxMan_vtbl")

cLensFxMan* cLensFxMan_construct();

#endif /* VISUALFX_LENSFX_H */
