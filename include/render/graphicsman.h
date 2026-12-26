#ifndef RENDER_GRAPHICSMAN_H
#define RENDER_GRAPHICSMAN_H
#pragma interface

// cGraphicsMan: the renderer's platform-independent base class (EA source/render/graphicsman.cpp / .h, preview
// asserts): per-view settings (specular / sparkle / rim textures, NIS flag, snow sparkle density, draw distance, fog,
// screen tint), the view count and index, the texture reference table, the draw-state and texture-state stacks, the
// constant colours, the blended-matrix history and the effect / specular texture maps. The one instance is the
// cPS2GraphicsMan (render/ps2graphicsman.h), so cGraphicsMan::TheGraphicsMan (cGraphicsMan_TheGraphicsMan) points at
// it; this struct is that object's first 0x10DC bytes. Methods: the accessors in render/all_in_one_render
// (0x394020-0x3946D8),
// render/graphicsman and render/graphicsman.
//
// cPS2GraphicsMan (render/ps2graphicsman.h) derives from it. The member types (sDrawState, sTextureState, tTextureRef,
// tMdfBlendedMatrix) live here with it.
// On Tour's cGraphicsMan has the same member order (size 0x10D0 there; retail's vptr ends it at 0x10DC).

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"

// (Not all of libc.h: its strchr contradicts the host's own headers.)
extern "C" void* memset(void* dst, int value, unsigned int size);

// One weighted matrix of a blended (skinning) matrix (On Tour struct tMdfBlendedMatrixComponent, 0x4).
// [U] cPS2GraphicsMan::ResolveCharModel rebases m_iMatrixId by the part's bone offset (w[j*4+2] += tbl[w[j*4+3]]);
// cPS2GraphicsMan::GenerateBlendedMatrices reads the weight (lh +0) and the matrix id (lbu +2) (its view sBlendLink_6BD0);
// areBlendedMatricesEqual compares the weights (lh) and the two id bytes together (lhu +2, its helper componentKey).
struct tMdfBlendedMatrixComponent {
    short m_iWeight;                // 0x0 [O]; [U] GenerateBlendedMatrices, areBlendedMatricesEqual (tolerances)
    unsigned char m_iMatrixId;      // 0x2 [O]; [U] ResolveCharModel rebases it; GenerateBlendedMatrices indexes the
                                    //     matrix list with it
    unsigned char m_iPartId;        // 0x3 [O]; [U] ResolveCharModel: index into the part bone offsets
};

// A blended (skinning) matrix: up to three weighted matrices (On Tour struct tMdfBlendedMatrix, 0xC).
// [R] cGraphicsMan::AddBlendedMatrix allocates the 512-entry history (0x3000 bytes "BlendedMatrixHistory": 512 x 0xC
// records, then 512 x 3 components) and points each m_matrixList at its 3 components; [U] areBlendedMatricesEqual
// and AddBlendedMatrix (through this type), ResolveCharModel (sBlend_66F0), GenerateBlendedMatrices
// (sBlendEnt_6BD0).
struct tMdfBlendedMatrix {
    int m_iNumMatrices;             // 0x0 [O]; [U] the count compared / copied (1..3)
    tMdfBlendedMatrixComponent* m_matrixList; // 0x4 [O]; [R] AddBlendedMatrix; [U] every user walks it
    int m_iMatrixId;                // 0x8 [O]; [U] ResolveCharModel stores the record's index in the blended matrix
                                    //     list (sBlend_66F0::idx)
};

// [O] sTextureState: one texture id per GS context (On Tour's PSP build has 1); -1 = none.
struct sTextureState {
    // No texture (name ours): [R] the ctor fills m_texid with it; [U] InitVertex scales colours for an untextured draw.
    enum { kNoTexture = -1 };
    short m_texid[2];               // 0x0 [O]; one a GS context

    sTextureState()
    {
        for (unsigned int i = 0; i < 2; i++) {
            m_texid[i] = kNoTexture;
        }
    }
};

// The draw state's fields, set through cGraphicsMan's accessors below. [O] On Tour's enums eGMDrawLayer, eGMBlendMode,
// eGMDepthTestMode, eGMAlphaTestMode, eGMAlphaSort and eGMClampMode; the evidence is in docs/classes/drawstate.md.

// What is drawn over what, back to front: 32 layers (five bits of sDrawState).
enum eGMDrawLayer {
    GM_DRAWLAYER_BACKGROUND = 0, GM_DRAWLAYER_SHADOW = 1, GM_DRAWLAYER_TRACK = 2, GM_DRAWLAYER_TRAIL = 3,
    GM_DRAWLAYER_GAME = 4, GM_DRAWLAYER_VISIBILITY = 5, GM_DRAWLAYER_POSTGAME = 6, GM_DRAWLAYER_FX = 7,
    GM_DRAWLAYER_SCREENFX = 8,
    GM_DRAWLAYER_OVERLAY0 = 9,      // the first of 23 for the 2D pages: a widget's own layer is added to it
    GM_DRAWLAYER_OVERLAY15 = 24,
    GM_DRAWLAYER_MAX = 32
};

// The source's and the destination's factors.
enum eGMBlendMode {
    GM_SRCxZERO__DSTxZERO = 0, GM_SRCxONE__DSTxZERO = 1, GM_SRCxONE__DSTxONE = 2, GM_SRCxZERO__DSTxONE = 3,
    GM_SRCxZERO__DSTxSRC_ALPHA = 4, GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA = 5,
    GM_SRCxZERO__DSTxONE_MINUS_SRC_ALPHA = 6, GM_SRCxSRC_ALPHA__DSTxONE = 7,
    GM_SRCxMINUS_SRC_ALPHA__DSTxSRC_ALPHA = 8, GM_SRCxMINUS_SRC_ALPHA__DSTxONE = 9,
    GM_SRCxZERO__DSTxONE_PLUS_SRC_ALPHA = 10, GM_SRCxFIX__DSTxONE_MINUS_FIX = 11, GM_SRCxFIX__DSTxONE = 12,
    GM_SRCxFIX__DSTxZERO = 13, GM_SRCxONE__FIX = 14, GM_SRCxSRC_ALPHA__DST_ZERO = 15, GM_SRCxDST_ALPHA__DSTxZERO = 16,
    GM_SRCxDST_ALPHA__DSTxONE = 17, GM_SRCxDST_ALPHA__DSTxINVDST_ALPHA = 18, GM_SRCxZERO__DSTxDST_ALPHA = 19,
    GM_SRCxZERO__DSTxINVDST_ALPHA = 20, GM_DSTxSRC_ALPHA__DSTxONE = 21
};

enum eGMDepthTestMode { GM_DEPTH_GREATER = 0, GM_DEPTH_GREATER_EQUAL = 1, GM_DEPTH_ALWAYS = 2, GM_DEPTH_NONE = 3 };
enum eGMAlphaTestMode { GM_ATEST_NONE = 0, GM_ATEST_EQUAL = 1, GM_ATEST_LESS = 2, GM_ATEST_GREATER = 3 };
enum eGMAlphaSort { GM_SORT_OPAQUE = 0, GM_SORT_TRANSPARENT = 1, GM_SORT_TRANSLUCENT = 2 };
enum eGMClampMode {
    GM_CLAMP_WRAPU_WRAPV = 0, GM_CLAMP_WRAPU_CLAMPV = 1, GM_CLAMP_CLAMPU_WRAPV = 2, GM_CLAMP_CLAMPU_CLAMPV = 3
};

// The VU1 program that draws, so the layout of the packets it reads (the type is EA's, the values' names ours, after
// what draws with them). A draw without one sends its triangles to the GS itself.
enum VifCodeState {
    kVifCode_None = 0,
    kVifCode_Patches = 1,               // terrain
    kVifCode_MixedPatches = 2,          // terrain between two levels of detail
    kVifCode_Models = 3,                // and strips, splines, trails
    kVifCode_Particles = 4,
    kVifCode_Snow = 5,
    kVifCode_Characters = 6,
    kVifCode_CharacterShadows = 7
};

// [O][P] sDrawState, 0x14 bytes (the preview's SetDrawState copies 16 + 4 bytes). The first 16 bytes are On Tour's
// anonymous union of packed GS/VU1 state bits (decoded in [X] "RenderState"); the cGraphicsMan_Set* accessors
// mask them in place.
struct sDrawState {
    unsigned int m_bitGroups[4];    // 0x00 [O] anonymous union { int m_bitGroups[3]; m_NamedBitFields } (DWARF union
                                    //      @1ed6 in ssxd_dvd.prx: PSP has 3 words, retail 4: [P] SetDrawState copies
                                    //      16 + 4 bytes); [P] SetFixAlpha/SetVifCodeState/...; [U] the cGraphicsMan_Set*
                                    //      accessors and the particle / font / avalanche views mask words 0..2 in place.
                                    //      The PSP bit names (mCLAMP, mCULL, ...) are GE state and do not apply here.
                                    //      [Renamed from unk_00 by lstruct group L2.]
    sTextureState m_textureState;   // 0x10 [O]

    sDrawState() { memset(m_bitGroups, 0, sizeof(m_bitGroups)); }
    void reset() { *this = s_defaultDrawState; }

    short& texId(unsigned int contextid) { return m_textureState.m_texid[contextid]; }
    // Puts a value into a field of word @p id: @p mask is the field's, before the shift.
    void setField(int id, int shift, int mask, int value)
    {
        mask <<= shift;
        m_bitGroups[id] = ((int)m_bitGroups[id] & ~mask) | ((value << shift) & mask);
    }

    void clampMode(eGMClampMode arg, unsigned int contextid) { setField(0, contextid * 2 + 2, 3, arg); }
    void alphaSort(eGMAlphaSort arg) { setField(1, 0, 3, arg); }
    void blendMode(eGMBlendMode arg, unsigned int contextid) { setField(1, contextid * 5 + 2, 0x1F, arg); }
    void alphaTestRef(int arg) { setField(1, 12, 0xFF, arg); }
    void alphaTestMode(eGMAlphaTestMode arg) { setField(1, 20, 3, arg); }
    void depthTestMode(eGMDepthTestMode arg) { setField(1, 23, 3, arg); }
    void depthMask(int arg) { setField(1, 22, 1, arg); }
    void drawLayer(eGMDrawLayer arg) { setField(2, 5, 0x1F, arg); }
    void alphaSortKey(int arg) { setField(2, 10, 0x7FFFF, arg); }
    void viewPort(int arg) { setField(2, 0, 0x1F, arg); }
    void vifCodeState(VifCodeState arg) { setField(0, 6, 0xF, arg); }
    void fixAlpha(int arg, unsigned int contextid) { setField(0, contextid * 8 + 12, 0xFF, arg & 0xFF); }
    void dmaDataPtr(unsigned int arg) { setField(3, 0, 0x3FFFFFFF, arg); }

    // The fields' values.
    unsigned int getField(int id, int shift, unsigned int mask) const
    {
        return (m_bitGroups[id] & (mask << shift)) >> shift;
    }

    unsigned int clampMode(unsigned int contextid) const { return getField(0, contextid * 2 + 2, 3); }
    unsigned int blendMode(unsigned int contextid) const { return getField(1, contextid * 5 + 2, 0x1F); }
    unsigned int fixAlpha(unsigned int contextid) const { return (m_bitGroups[0] >> (contextid * 8 + 12)) & 0xFF; }
    unsigned int alphaTestRef() const { return getField(1, 12, 0xFF); }
    unsigned int alphaTestMode() const { return getField(1, 20, 3); }
    unsigned int depthTestMode() const { return getField(1, 23, 3); }
    unsigned int depthMask() const { return getField(1, 22, 1); }
    unsigned int alphaSort() const { return m_bitGroups[1] & 3; }
    unsigned int drawLayer() const { return getField(2, 5, 0x1F); }
    unsigned int alphaSortKey() const { return getField(2, 10, 0x7FFFF); }
    unsigned int viewPort() const { return m_bitGroups[2] & 0x1F; }
    unsigned int vifCodeState() const { return getField(0, 6, 0xF); }
    unsigned int dmaDataPtr() const { return getField(3, 0, 0x3FFFFFFF); }

    unsigned int makeSortKey(int texKey) const;

    static sDrawState s_defaultDrawState __asm__("sDrawState_s_defaultDrawState");
};

// [O] tTextureRef: a texture loaded by its 4-character name (cGraphicsMan::GetTextureID looks up / caches them).
struct tTextureRef {
    int TextureID;                  // 0x0 [O]; [U] cGraphicsMan::GetTextureID returns it
    char Name[8];                   // 0x4 [O]; [U] strcpy target in cGraphicsMan::GetTextureID
};

CHECK_OFFSET(tMdfBlendedMatrixComponent, m_iWeight, 0x0);
CHECK_OFFSET(tMdfBlendedMatrixComponent, m_iMatrixId, 0x2);
CHECK_OFFSET(tMdfBlendedMatrixComponent, m_iPartId, 0x3);
CHECK_SIZE(tMdfBlendedMatrixComponent, 0x4);
CHECK_OFFSET(tMdfBlendedMatrix, m_iNumMatrices, 0x0);
CHECK_OFFSET(tMdfBlendedMatrix, m_matrixList, 0x4);
CHECK_OFFSET(tMdfBlendedMatrix, m_iMatrixId, 0x8);
CHECK_SIZE(tMdfBlendedMatrix, 0xC);
CHECK_OFFSET(sTextureState, m_texid, 0x0);
CHECK_SIZE(sTextureState, 0x4);
CHECK_OFFSET(sDrawState, m_bitGroups, 0x00);
CHECK_OFFSET(sDrawState, m_textureState, 0x10);
CHECK_SIZE(sDrawState, 0x14);
CHECK_OFFSET(tTextureRef, TextureID, 0x0);
CHECK_OFFSET(tTextureRef, Name, 0x4);
CHECK_SIZE(tTextureRef, 0xC);

struct SHAPE;
struct cDynamicColourEmitter;
struct cDynamicEmitter;
struct cFont;
struct tIrradianceInfo;
struct cGridMesh;
struct t2Vector;
struct t3Vector;
struct t4Matrix;
struct t4Vector;
struct t4vect;
struct tARGB;
struct tBoardWakeVertex;
struct tInstanceRecord;
struct tMaterialBlockRecord;
struct tMdfModelHeader;
struct tParticleEmitter;
struct tRGB;
struct tRect;
struct tResourceID;
struct tScreenGrabHandle;
struct tSnowBoxData;
struct tTVDisplayFormat;
struct BoardTrailInfoT;
struct tBxVertex;

// ClipBoundBox's result. [O] On Tour's enum GMClipCodes, names and values; [U] cPS2GraphicsMan::ClipBoundBox returns 1
// when the VU0 clip program's second flag is set, 2 for its first, else 0; cPS2GraphicsMan::CheckProjectiveTexturesHits
// marks every projective texture whose clip volume a box is not outside of.
enum GMClipCodes { GM_CLIPCODE_INSIDE = 0, GM_CLIPCODE_OUTSIDE = 1, GM_CLIPCODE_CROSSING = 2 };

// A texture's texel format (tTexInfo::mFormat). [O] On Tour's enum eGMTexelFormat, names and values; [U] retail fits:
// cTextureMan::AddTexture gives GM_TEXEL_RGB888 the GS PSMCT24 format, GM_TEXEL_ARGB1555 PSMCT16, the INDEX8 formats
// PSMT8, the INDEX4 formats PSMT4 and the rest PSMCT32, and keeps GM_TEXEL_INDEX8 textures in the second VRAM heap.
enum eGMTexelFormat {
    GM_TEXEL_ARGB8888 = 0, GM_TEXEL_ARGB0565 = 1, GM_TEXEL_ARGB1555 = 2, GM_TEXEL_ARGB4444 = 3, GM_TEXEL_ARGB8888S = 4,
    GM_TEXEL_ARGB0565S = 5, GM_TEXEL_ARGB1555S = 6, GM_TEXEL_ARGB4444S = 7, GM_TEXEL_RGB888 = 8, GM_TEXEL_INDEX8 = 9,
    GM_TEXEL_INDEX8S = 10, GM_TEXEL_INDEX4 = 11, GM_TEXEL_INDEX4S = 12, GM_TEXEL_RGB5A3 = 13, GM_TEXEL_R8 = 14,
    GM_TEXEL_INTENSITY8 = 15, GM_TEXEL_DXT1 = 16, GM_TEXEL_DXT3 = 17, GM_TEXEL_DXT5 = 18, GM_TEXEL_YUY2 = 19,
    GM_TEXEL_Z24 = 20, GM_NUM_TEXEL_FORMATS = 21
};

// How a texture holds its VRAM (the lockType of cTextureMan::AddTexture / cPS2GraphicsMan::AddTexture). [O] On Tour's
// enum eGMTexLockType (AddTexture(..., eGMTexLockType lockType, ...)), names and values; [U] retail fits:
// cTextureMan::AddTexture leaves a GM_TEXTYPE_DYNAMIC texture's VRAM to the bind (cTextureMan::ensureContextTextures), allocates it at once
// for GM_TEXTYPE_LOCKED and for GM_TEXTYPE_WINDOW (0x2000 bytes more, locked, 32-block aligned), which
// cTextureMan::AddLockedFrameTexture passes for its render-target texture.
enum eGMTexLockType {
    GM_TEXTYPE_DYNAMIC = 0, GM_TEXTYPE_LOCKED = 1, GM_TEXTYPE_LOCKED8H = 2, GM_TEXTYPE_WINDOW = 3, GM_TEXTYPE_VRAM = 4
};

struct cPS2GraphicsMan;
class cGraphicsMan {
public:
    float m_screenOffset[2];        // 0x000 [O] t2Vector; [P] Get/SetScreenOffset (cGraphicsMan::SetScreenOffset/FD8/FF0)
    int m_AIUpdatesPerRender;       // 0x008 [O]; [R] ctor zeroes it
    int m_SpecularTextureId[8];     // 0x00C [O]; [P] get/setSpecularTextureId (preview: one int); [U] cVisualEffectsMan ctor
    int m_PatchSpecularTextureId[8]; // 0x02C [O]; [U] cVisualEffectsMan ctor stores [6]
    int m_SnowSparkleTextureId[8];  // 0x04C [O]; [U] ditto
    int m_RimTextureId[8];          // 0x06C [O]; [U] ditto
    int m_isInNIS[8];               // 0x08C [O]; [U] cVisualEffectsMan::commonUpdate stores [i]
    float m_SnowSparkleDensity[8];  // 0x0AC [O]; [U] cVisualEffectsMan::commonUpdate stores [i];
                                    //       cPS2BezierMan::addSnowSparklePass reads [6]
                                    //       (+0xC4) as the patch subdivision scale
    float m_DrawDistance[8];        // 0x0CC [O]; [U] ditto
    float m_FogDensity[8];          // 0x0EC [O]; [U] ditto
    float m_FogColourR[8];          // 0x10C [O]; [U] ditto
    float m_FogColourG[8];          // 0x12C [O]; [U] ditto
    float m_FogColourB[8];          // 0x14C [O]; [U] ditto
    float m_FogNear[8];             // 0x16C [O]; [U] ditto
    float m_FogFar[8];              // 0x18C [O]; [U] ditto
    float m_ScreenTintScaleR[8];    // 0x1AC [O]; [U] ditto
    float m_ScreenTintScaleG[8];    // 0x1CC [O]; [U] ditto
    float m_ScreenTintScaleB[8];    // 0x1EC [O]; [U] ditto
    float m_ScreenTintOffsetR[8];   // 0x20C [O]; [U] ditto
    float m_ScreenTintOffsetG[8];   // 0x22C [O]; [U] ditto
    float m_ScreenTintOffsetB[8];   // 0x24C [O]; [U] ditto
    float mFarPlane;                // 0x26C [O]; [R] ctor stores 0
    int mNumViews;                  // 0x270 [O]; [R] ctor stores 1; accessors cGraphicsMan::SetNumViews/cGraphicsMan::GetNumViews
    int mViewIndex;                 // 0x274 [O]; [R] ctor stores 0; accessors cGraphicsMan::SetViewIndex/cGraphicsMan::GetViewIndex
    int mNumTextureFiles;           // 0x278 [O]; [U] cGraphicsMan::InitTextureFiles / cGraphicsMan::GetTextureID
    void** mTextureFiles;           // 0x27C [O] const char**; [U] cGraphicsMan::GetTextureID passes each to SHAPE_locatez
    tTextureRef mTexRefs[256];      // 0x280 [O]; [U] cGraphicsMan::GetTextureID
    int mNumTexRefs;                // 0xE80 [O]; [P] GetNumTexRefs (cGraphicsMan::GetNumTexRefs)
    sDrawState* m_pCurrentDrawState; // 0xE84 [O]; [P] CurrentDrawState; [R] ctor points it at the stack
    sDrawState m_drawStateStack[4]; // 0xE88 [O]; [R] ctor fills the default state (sDrawState_s_defaultDrawState)
    sDrawState m_activeDrawState;   // 0xED8 [O]; [P] ActiveDrawState returns its address; [U] cGraphicsMan::ForceActiveDrawState
    sTextureState* m_pCurrentTextureState; // 0xEEC [O]
    sTextureState m_textureStateStack[4]; // 0xEF0 [O]; [R] ctor fills -1
    sTextureState m_activeTextureState; // 0xF00 [O]
    float m_constantColours[2][4];  // 0xF04 [O] tARGB[2] (4-aligned in retail)
    float m_lastConstantColours[2][4]; // 0xF24 [O] tARGB[2]
    int mSkipNextPageFlip;          // 0xF44 [O] bool; [P] SkipNextPageFlip stores 1 (cGraphicsMan::SkipNextPageFlip); [X] forceDisplayFlip
    tMdfBlendedMatrix* m_blendedMatrixHistory; // 0xF48 [O]; [R] ctor zeroes; [U] cGraphicsMan::AddBlendedMatrix
    int m_blendedMatrixHistorySize; // 0xF4C [O]; [U] cGraphicsMan::AddBlendedMatrix
    int _EffectTexMap[86];          // 0xF50 [O]; [R] ctor fills -1 (MEM_fill 0x158); [P] getEffectTexMap(i)
    int mSpecTexID;                 // 0x10A8 [O]; [P] Get/SetSpecID (cGraphicsMan::GetSpecID/cGraphicsMan::SetSpecID)
    int mPatchSpecTexID;            // 0x10AC [O]; [P] Get/SetPatchSpecID (cGraphicsMan::GetPatchSpecID/cGraphicsMan::SetPatchSpecID)
    int mCharSpecTexID[10];         // 0x10B0 [O]; [U] indexed accessors cGraphicsMan::SetCharSpecID/cGraphicsMan::GetCharSpecID
    int getEffectTexMap(int id);
    // 0x10D8: the vptr (ee-gcc 2.95.3 puts it after the own data of the class that declares the first virtual).
    // [R] cGraphicsMan_vtbl (pure slots: __pure_virtual) / cPS2GraphicsMan_vtbl (the PS2 overrides) give the slots and
    // the names; parameters: the matched implementations [R], or On Tour's cGraphicsMan / cPSPGraphicsMan [O] where its
    // ints / pointers and its floats line up with retail's (they travel in separate registers, so On Tour's order is
    // kept); `bool` parameters are spelled int (an int argument would be converted at the call). R? marks a parameter
    // whose retail type is a unit-local view (void* / int here).
    // slot 1: [R] cPS2GraphicsMan__cPS2GraphicsMan calls it; g++'s own symbol _$_12cGraphicsMan (the retail label
    // renamed)
    virtual ~cGraphicsMan();
#if !RETAIL_VTABLES
    // Host build: the constructor retail has only as the C function cGraphicsMan_cGraphicsMan (render/graphicsman).
    cGraphicsMan();
#endif
    virtual void Init() = 0;                                                                             // slot 2: [R] cPS2GraphicsMan_Init
    virtual void Purge() = 0;                                                                            // slot 3: [R] cPS2GraphicsMan::Purge
    virtual bool SetDisplayMode1(int idx) = 0;                                                           // slot 4: [R] cPS2GraphicsMan::SetDisplayMode1
    virtual int GetDisplayMode1() = 0;                                                                   // slot 5: [R] cPS2GraphicsMan::GetDisplayMode1; parameters [O]
    virtual const char* GetDisplayModeName(int mode) = 0;                                                // slot 6: [R] cPS2GraphicsMan::GetDisplayModeName
    virtual int GetNumDisplayModes() = 0;                                                                // slot 7: [R] cPS2GraphicsMan::GetNumDisplayModes; parameters [O]
    // slot 8: [R] cPS2GraphicsMan::SetDTV; [O] void, bool parameter
    virtual void SetDTV(bool Enable);
    // slot 9: [R] cPS2GraphicsMan_GetDTV__FPv; parameters [O]
    virtual bool GetDTV() const;
    // slots 10 / 11: [R] cPS2GraphicsMan::GetScreenWidth / cPS2GraphicsMan::GetScreenHeight; [O] unsigned int
    virtual unsigned int GetScreenWidth() = 0;
    virtual unsigned int GetScreenHeight() = 0;
    // slot 12: [R] cGraphicsMan::SetScreenOffset
    virtual void SetScreenOffset(int xoffset, int yoffset);
    // slot 13: [R] cGraphicsMan::GetScreenXOffset
    virtual int GetScreenXOffset();
    // slot 14: [R] cGraphicsMan::GetScreenYOffset
    virtual int GetScreenYOffset();
    virtual void SetScreenClearColour(const tRGB& col) = 0;                                              // slot 15: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::SetScreenClearColour
    // slot 16: [R] cGraphicsMan::SetAIUpdatesPerRender; parameters [O]
    virtual void SetAIUpdatesPerRender(int aiupdatesperrender);
    // slot 17: [R] cPS2GraphicsMan::IsRenderReady; parameters [O]
    virtual bool IsRenderReady();
    // slot 18: [R] cPS2GraphicsMan::IsRenderIdle; parameters [O]
    virtual bool IsRenderIdle();
    virtual void FlushRenderer(); // slot 19: [R] cGraphicsMan::FlushRenderer
    virtual void DrawFrame() = 0;                                                                        // slot 20: [R] cPS2GraphicsMan::DrawFrame
    virtual void PushViewport() = 0;                                                                     // slot 21: [R] cPS2GraphicsMan::PushViewport
    virtual void PopViewport() = 0;                                                                      // slot 22: [R] cPS2GraphicsMan::PopViewport
    virtual void SetViewportWindow(float x, float y, float w, float h, int applyScreenOffset) = 0;       // slot 23: [R] cPS2GraphicsMan::SetViewportWindow; its caller cPS2GraphicsMan_SetViewportWindow1 passes (applyScreenOffset, rect's four floats); [O] SetViewportWindow(float x, float y, float w, float h, bool applyScreenOffset)
    virtual void SetViewportWindow1(const tRect& rect, int applyScreenOffset) = 0;                       // slot 24: [O] reference parameters as On Tour; [R] cPS2GraphicsMan_SetViewportWindow1
    virtual void SetViewportPerspective(float fov, float minz, float maxz) = 0;                          // slot 25: [R] cPS2GraphicsMan::SetViewportPerspective
    virtual void SetViewportOrthographic(float x, float y, float w, float h, float minz, float maxz, int adjustforsafezone, int scaleForFE) = 0; // slot 26: [R] cPS2GraphicsMan::SetViewportOrthographic (reads the six floats only); every retail caller passes six floats and two ints ((0, 0, 640, 480, 0, 1) for the full screen); [O] On Tour's signature (the two bools)
    virtual void SetViewportZBias(float worldBias, const t4Vector& wpos) = 0;                            // slot 27: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::SetViewportZBias
    virtual tRect GetViewportWindow() = 0;                                                               // slot 28: [R] cPS2GraphicsMan::GetViewportWindow; returns tRect by value (retail passes a result pointer first)
    virtual float GetViewportFOV() = 0;                                                                  // slot 29: [R] cPS2GraphicsMan::GetViewportFOV
    virtual void GetViewportPerspective(float& fov, float& minz, float& maxz) = 0;                       // slot 30: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::GetViewportPerspective
    virtual void PushView() = 0;                                                                         // slot 31: [R] cPS2GraphicsMan::PushView
    virtual void PopView() = 0;                                                                          // slot 32: [R] cPS2GraphicsMan::PopView; parameters [O]
    virtual void SetView(float pitch, float heading, float roll, const t4Vector& pos) = 0;               // slot 33: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::SetView
    virtual void SetView1(const t4Matrix& m) = 0;                                                        // slot 34: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::SetView1
    virtual const t4Matrix* GetView() = 0;                                                               // slot 35: [R] cPS2GraphicsMan::GetView; parameters [O]
    virtual void AppendView(const t4Matrix& m) = 0;                                                      // slot 36: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::AppendView
    virtual void IdentityView() = 0;                                                                     // slot 37: [R] cPS2GraphicsMan::IdentityView
    virtual void TranslateView(const t4Vector& pos) = 0;                                                 // slot 38: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::TranslateView
    virtual void RotateView(float deg, const t4Vector& axis) = 0;                                        // slot 39: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::RotateView
    virtual void SetTVDisplayFormat(int df) = 0;                                                         // slot 40: [R] cPS2GraphicsMan::SetTVDisplayFormat
    virtual void SetTVDisplayFormat1(const tTVDisplayFormat& tvdf) = 0;                                  // slot 41: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::SetTVDisplayFormat1
    virtual const tTVDisplayFormat* GetTVDisplayFormat() = 0;                                            // slot 42: [R] cPS2GraphicsMan::GetTVDisplayFormat; parameters [O]
    virtual t4Matrix GetNetMatrix() = 0;                                                                 // slot 43: [R] cPS2GraphicsMan_GetNetMatrix; returns t4Matrix by value (retail passes a result pointer first)
    virtual void InitTextures(int memtype) = 0;                                                          // slot 44: [R] cPS2GraphicsMan::InitTextures
    virtual void SetTextureMemType(int memType) = 0;  // slot 45: [R] cPS2GraphicsMan::SetTextureMemType
    virtual int AddTexture(const SHAPE* pShp, const char* sName, int lockType, int bCopyMem, int iBindId) = 0; // slot 46: [R] cPS2GraphicsMan::AddTexture
    virtual int AddTexture1(const char* pData, const char* sName, unsigned int uiWidth, unsigned int uiHeight, unsigned int uiMipmap, int texelType, int clutType, const char* pClut, int lockType, int bCopyMem, int iBindId) = 0; // slot 47: [R] cPS2GraphicsMan::AddTexture1
    virtual void SetNewTextureData(int iTexId, const SHAPE* pShp, int bCopyMem) = 0;                     // slot 48: [R] cPS2GraphicsMan::SetNewTextureData
    virtual void SetNewTextureData1(int iTexId, const char* pData, unsigned int uiWidth, unsigned int uiHeight, unsigned int uiMipmap, int texelType, int clutType, const char* pClut, int bCopyMem) = 0; // slot 49: [R] cPS2GraphicsMan::SetNewTextureData1
    virtual void RemoveTexture(int texid) = 0;                                                           // slot 50: [R] cPS2GraphicsMan::RemoveTexture
    virtual bool IsValidTexture(int texid) = 0;                                                          // slot 51: [R] cPS2GraphicsMan::IsValidTexture
    virtual int AddLockedFrameTexture(int width, int height, int texeltype) = 0;                         // slot 52: [R] cPS2GraphicsMan::AddLockedFrameTexture; parameters [O]
    virtual bool LockFrameToTexture(int texid, int bSafeZone) = 0;                                       // slot 53: [R] cPS2GraphicsMan::LockFrameToTexture (reads texid only); the retail caller passes (texture, 1); [O] On Tour's signature
    virtual bool RestoreFrameLock() = 0;                                                                 // slot 54: [R] cPS2GraphicsMan::RestoreFrameLock
    virtual void ShadowClearLockTexture(int texid, const tARGB& clearCol) = 0;                           // slot 55: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::ShadowClearLockTexture
    virtual int GetTextureWidth(int texid) = 0;                                                          // slot 56: [R] cPS2GraphicsMan::GetTextureWidth
    virtual int GetTextureHeight(int texid) = 0;                                                         // slot 57: [R] cPS2GraphicsMan::GetTextureHeight
    // slot 58: [R] cPS2GraphicsMan::GetTexel; [O] tARGB GetTexel(unsigned int, float, float, eGMFilterMode)
    virtual tARGB GetTexel(unsigned int textureId, float u, float v, int filter) __asm__("cGraphicsMan_GetTexel");
    // slot 59: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::CreateScreenGrabTexture
    virtual void CreateScreenGrabTexture(tScreenGrabHandle& screenGrabHandle, unsigned int width, unsigned int height);
    // slot 60: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::RemoveScreenGrabTexture
    virtual void RemoveScreenGrabTexture(tScreenGrabHandle& screenGrabHandle);
    // slot 61: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::TakeScreenGrab
    virtual void TakeScreenGrab(const tScreenGrabHandle& screenGrabHandle);
    // slot 62: [O] reference parameters as On Tour; [R] cGraphicsMan::SetActiveDrawState; parameters [O]
    virtual void SetActiveDrawState(const sDrawState& drawstate);
    // slot 63: [O] reference parameters as On Tour; [R] cGraphicsMan::ForceActiveDrawState
    virtual void ForceActiveDrawState(const sDrawState& drawstate);
    // slot 64: [R] cGraphicsMan::ActiveDrawState; parameters [O]
    virtual const sDrawState* ActiveDrawState() const;
    // slot 65: [R] cGraphicsMan::SetActiveTexture; parameters [O]
    virtual void SetActiveTexture(int texid, unsigned int contextID);
    // slot 66: [R] cPS2GraphicsMan::ClearProjTextures; parameters [O]
    virtual void ClearProjTextures();
    virtual void AddProjectiveTexture(const t4Vector& pos, const t4Matrix& clipMat, const t4Matrix& projMat,
            // slot 67: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::AddProjectiveTexture
            float intensity, int texid);
    virtual void SetLightMats(void* lmats) = 0;                                                          // slot 68: [R] cPS2GraphicsMan_SetLightMats__FPv; parameters [O]
    // slot 69: [R] cPS2GraphicsMan::SetIrradiance (copies the 0xA0 block); [P]
    // SetIrradiance__15cPS2GraphicsManRC15tIrradianceInfob; [O] the same, parameters named irradiance, ignored; retail
    // callers pass (block, 1)
    virtual void SetIrradiance(const tIrradianceInfo& irradiance, bool ignored) = 0;
    virtual void* GetIrradiance() = 0;                                                                   // slot 70: [R] cPS2GraphicsMan::GetIrradiance; parameters [O]
    virtual void RenderTriStrip(int numVerts, tBxVertex* src, int isstatic) = 0;                         // slot 71: [R] cPS2GraphicsMan::RenderTriStrip; isstatic: [R] every caller passes it ($a3), [O] the PSP twin's bool isstatic
    virtual void RenderIndexedTriList(int NumTris, int NumVerts, const unsigned char* Indices, const t3Vector* P,
            // slot 72: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::RenderIndexedTriList
            const t2Vector* UV, const tARGB* Color, const t3Vector& Offset);
    virtual void RenderLineStrip(int numverts, const tBxVertex* verts, int isstatic) = 0;                // slot 73: [R] cPS2GraphicsMan::RenderLineStrip; every caller passes (n, tBxVertex*, 0); [O] the PSP twin's RenderLineStrip(int, const tBxVertex*, bool isstatic), and On Tour lists this pure one first
    // slot 74: [R] the base's empty body (cPS2GraphicsMan keeps it); [O] On Tour's cGraphicsMan defines
    // RenderLineStrip(int numverts, char* packedoffsets, float scale) itself
    virtual void RenderLineStrip(int numverts, char* packedoffsets, float scale);
    // slot 75: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::RenderSpline
    virtual void RenderSpline(const t4Matrix& BezMat, const tARGB& col, int NumPoints);
    virtual cGridMesh* CreateGridMesh(int width, int height, int memtype) = 0;                           // slot 76: [R] cPS2GraphicsMan::CreateGridMesh
    virtual void DeleteGridMesh(cGridMesh* pData);  // slot 77: [R] cGraphicsMan::DeleteGridMesh; parameters [O]
    virtual void DrawSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0, const t2Vector& uv1, const tARGB& colour) = 0; // slot 78: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::DrawSprite
    virtual void DrawRotatedSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0, const t2Vector& uv1, const tARGB& colour, float rotationRads, int numPass) = 0; // slot 79: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::DrawRotatedSprite
    virtual void DrawString3D(cFont& font, float x, float y, const char* str, float xscale, float yscale, float iwidth, float iheight, const tARGB& colour, float depth) = 0; // slot 80: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::DrawString3D
    virtual void DrawString3D1(cFont& font, float x, float y, const unsigned short* str, float xscale, float yscale, float iwidth, float iheight, const tARGB& colour, float depth) = 0; // slot 81: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::DrawString3D1
    virtual void RenderParticleEmitter(const tParticleEmitter& emitter) = 0;                             // slot 82: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::RenderParticleEmitter
    virtual void RenderDynamicParticleEmitter(const cDynamicEmitter* emitter) = 0;                       // slot 83: [R] cPS2GraphicsMan::RenderDynamicParticleEmitter
    virtual void RenderDynamicParticleEmitter1(const cDynamicColourEmitter* emitter) = 0;                // slot 84: [R] cPS2GraphicsMan::RenderDynamicParticleEmitter1
    virtual void RenderSnowBoxFlakes(const tSnowBoxData& snowBoxData) = 0;                               // slot 85: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::RenderSnowBoxFlakes
    virtual void RenderSnowBoxFluffs(const tSnowBoxData& snowBoxData) = 0;                               // slot 86: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::RenderSnowBoxFluffs
    virtual void DrawSphere(t4Vector* pos, float* col, float radius, int segs) = 0;                      // slot 87: [R] cPS2GraphicsMan::DrawSphere
    virtual void RenderBoardTrail(const t3Vector& L2WOffset, void* verts, unsigned short* topindices,
            int numtopindices, unsigned short* troughindices, int numtroughindices, unsigned short* sliceindices,
            // slot 88: [O] reference parameters as On Tour; [R] cGraphicsMan::RenderBoardTrail; parameters [O]
            int numsliceindices);
    // slot 89: [R] cGraphicsMan::RenderMultipleBoardTrails (empty); cPS2GraphicsMan::RenderMultipleBoardTrails
    // overrides it
    virtual void RenderMultipleBoardTrails(BoardTrailInfoT* pTrails, int nTrails);
    virtual void RenderBoardWake(tBoardWakeVertex** verts, int numSegmentsWide, int startIndex, int numIndices,
            int stripLength, float alphaMultiplier, float alphaDelta); // slot 90: [R] cPS2GraphicsMan::RenderBoardWake
    virtual int GetOutCode(const t4Vector& point) = 0;                                                   // slot 91: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::GetOutCode
    virtual t4Vector GetScreenCoord(const t4Vector& point) = 0;                                          // slot 92: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::GetScreenCoord; returns t4Vector by value
    // slot 93: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::ClipBoundBox
    virtual int ClipBoundBox(const t4vect& iMinp, const t4vect& iMaxp, const t4Matrix& iMat) = 0;
    // slot 94: [O] reference parameters as On Tour; [R] cGraphicsMan::DeformMeshMatrix
    virtual void DeformMeshMatrix(t4Matrix& mat);
    virtual void RenderModel(const tInstanceRecord* pInstance, const tMaterialBlockRecord* material, const t4Matrix& BMat, float opacity, const t4Matrix* animmats, const t4Matrix* TexMat, int flags) = 0; // slot 95: [O] reference parameters as On Tour; [R] cPS2GraphicsMan_RenderModel
    // slot 96: [R] cGraphicsMan_RenderModel; [O] On Tour's parameter types (the matrices are pointers)
    virtual void RenderModel(const tInstanceRecord* obj, const t4Matrix* animMats, const t4Matrix* texMat,
                             int renderFlags) __asm__("cGraphicsMan_RenderModel");
    virtual void GetMeshQuad(const tInstanceRecord* pInstance, int mesh, t3Vector* vert, t2Vector* uv, tARGB* rgb) = 0; // slot 97: [R] cPS2GraphicsMan::GetMeshQuad
    // slot 98: [R] cPS2GraphicsMan::SetShinyBoarder; parameters [O]
    virtual void SetShinyBoarder(bool State);
    virtual void DrawCharModel(const tMdfModelHeader* mdfheader, const char* data, float scale, int additive, int cheatcharid) = 0; // slot 99: [R] cPS2GraphicsMan::DrawCharModel (header, data, the additive flag); cAnimModel::render passes (part, data, additiveBoard / additivePlayer, 0, scale) after GenerateBlendedMatrices (slot 111); [O] On Tour's signature, which also takes the matrices
    // slot 100: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::DrawCharShadowModel
    virtual void DrawCharShadowModel(const tMdfModelHeader* model, const char* data, const tARGB& shdwcol);
    virtual void SetShadowCharMatrices(const t4Matrix& sproj, const t4Vector& sscale, const t4Vector& strans) = 0; // slot 101: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::SetShadowCharMatrices
    // slot 102: [R] cGraphicsMan::SectionLoaded; parameters [O]
    virtual void SectionLoaded(int sectionId);
    // slot 103: [R] cGraphicsMan_InitGlobalBuffer__FPv; parameters [O]
    virtual void InitGlobalBuffer(void* pGlobalBuffer, const tResourceID* rid)
        __asm__("cGraphicsMan_InitGlobalBuffer__FPv");
    // slot 104: [R] cGraphicsMan::PurgeGlobalBuffer; parameters [O]
    virtual void PurgeGlobalBuffer(const tResourceID* rid);
    // slot 105: [R] cGraphicsMan_InitGlobalRGBBuffer__FPv; parameters [O]
    virtual void InitGlobalRGBBuffer(void* pGlobalBuffer, const tResourceID* rid)
        __asm__("cGraphicsMan_InitGlobalRGBBuffer__FPv");
    // slot 106: [R] cGraphicsMan::PurgeGlobalRGBBuffer; parameters [O]
    virtual void PurgeGlobalRGBBuffer(const tResourceID* rid);
    // slot 107: [R] cGraphicsMan::PurgeMeshData; parameters [O]
    virtual void PurgeMeshData();
    // slot 108: [R] cGraphicsMan::RemapModelMaterialId; parameters [O]
    virtual void RemapModelMaterialId(tMdfModelHeader* model, char* modeldata, char* name, int id);
    virtual void ResolveCharModel(tMdfModelHeader* inModel, char* modeldata, int* partBoneOffset, int& numBlendedMats,
            // slot 109: [O] reference parameters as On Tour; [R] cPS2GraphicsMan::ResolveCharModel
            tMdfBlendedMatrix* blendedMats, float* morphWeights);
    virtual void InitCharModelPart(tMdfModelHeader* mdfheader, int nummats, tMdfBlendedMatrix* blendmats,
            // slot 110: [R] cPS2GraphicsMan::InitCharModelPart; parameters [O]
            const t4Matrix* mats);
    virtual void GenerateBlendedMatrices(const t4Matrix* matlist, int* partBoneOffsets,
            // slot 111: [R] cPS2GraphicsMan::GenerateBlendedMatrices
            const tMdfBlendedMatrix* blendedMatrixTranslationTable, int numMatrices, t4Matrix* blendedmatlist);
    // slot 112: [R] cGraphicsMan::PurgeCharModel; parameters [O]
    virtual void PurgeCharModel(tMdfModelHeader* model);
    // slot 113: [R] cGraphicsMan::PurgeCharModels; parameters [O]
    virtual void PurgeCharModels();
    // slot 114: [R] cPS2GraphicsMan::getCurrentFrameCount; parameters [O]
    virtual int getCurrentFrameCount();
    // slot 115: [R] cPS2GraphicsMan::UpdateFullScreenEffects
    virtual void UpdateFullScreenEffects(int View);
    // slot 116: [R] cPS2GraphicsMan::RenderFullScreenEffects
    virtual void RenderFullScreenEffects(int View);
    virtual void SetLensFXCallBack(void* callback, void* param) = 0;                                     // slot 117: [R] cPS2GraphicsMan::SetLensFXCallBack; parameters [O]
    // slot 118: [R] cPS2GraphicsMan::update; pure, but defined (empty): cPS2GraphicsMan::update calls it
    virtual void update() = 0;
    // slot 119: [R] cPS2GraphicsMan::loadexecpurge
    virtual void loadexecpurge();
    virtual void PlatformPurgeTextures() = 0;                                                            // slot 120: [R] cPS2GraphicsMan::PlatformPurgeTextures
    virtual void PlatformUploadTextures() = 0;                                                           // slot 121: [R] cPS2GraphicsMan::PlatformUploadTextures; parameters [O]

    // Methods bound to their retail symbols by asm labels.
    void SetConstantColour(tARGB colour, int idx) __asm__("cGraphicsMan_SetConstantColour");
    void SetNumViews(int numViews);
    int GetNumViews() const;
    void SetViewIndex(int viewIndex);
    int GetViewIndex() const;
    void setSpecularTextureId(int value, int idx);
    int getSpecularTextureId(int idx);
    void setPatchSpecularTextureId(int value, int idx);
    int getPatchSpecularTextureId(int idx);
    void setSnowSparkleTextureId(int value, int idx);
    int getSnowSparkleTextureId(int idx);
    void setRimTextureId(int value, int idx);
    int getRimTextureId(int idx);
    void setisInNIS(int value, int idx) __asm__("cGraphicsMan_setisInNIS");
    int getisInNIS(int idx) const __asm__("cGraphicsMan_getisInNIS");
    void setSnowSparkleDensity(int idx, float value);
    float getSnowSparkleDensity(int idx);
    void setDrawDistance(float value, int idx) __asm__("cGraphicsMan_setDrawDistance");
    float getDrawDistance(int idx);
    void setFogDensity(float value, int idx) __asm__("cGraphicsMan_setFogDensity");
    float getFogDensity(int idx) const __asm__("cGraphicsMan_getFogDensity");
    void setFogColourR(float value, int idx) __asm__("cGraphicsMan_setFogColourR");
    float getFogColourR(int idx) const __asm__("cGraphicsMan_getFogColourR");
    void setFogColourG(float value, int idx) __asm__("cGraphicsMan_setFogColourG");
    float getFogColourG(int idx) const __asm__("cGraphicsMan_getFogColourG");
    void setFogColourB(float value, int idx) __asm__("cGraphicsMan_setFogColourB");
    float getFogColourB(int idx) const __asm__("cGraphicsMan_getFogColourB");
    void setFogNear(float value, int idx) __asm__("cGraphicsMan_setFogNear");
    float getFogNear(int idx);
    void setFogFar(float value, int idx) __asm__("cGraphicsMan_setFogFar");
    float getFogFar(int idx);
    void setScreenTintScaleR(float value, int idx) __asm__("cGraphicsMan_setScreenTintScaleR");
    void setScreenTintScaleG(float value, int idx) __asm__("cGraphicsMan_setScreenTintScaleG");
    void setScreenTintScaleB(float value, int idx) __asm__("cGraphicsMan_setScreenTintScaleB");
    void setScreenTintOffsetR(float value, int idx) __asm__("cGraphicsMan_setScreenTintOffsetR");
    void setScreenTintOffsetG(float value, int idx) __asm__("cGraphicsMan_setScreenTintOffsetG");
    void setScreenTintOffsetB(float value, int idx) __asm__("cGraphicsMan_setScreenTintOffsetB");
    void SetDefaultDrawState();
    void SetDrawState(const sDrawState& src);
    sDrawState* CurrentDrawState();
    sDrawState* CurrentDrawState1();
    void SetDepthMask(int enable) __asm__("cGraphicsMan_SetDepthMask");
    void SetDrawLayer(eGMDrawLayer layer) __asm__("cGraphicsMan_SetDrawLayer");
    void SetBlendMode(eGMBlendMode mode, unsigned int context) __asm__("cGraphicsMan_SetBlendMode");
    void SetAlphaSort(eGMAlphaSort alphaSort, unsigned int sortKey) __asm__("cGraphicsMan_SetAlphaSort");
    void SetTextureClamp(eGMClampMode mode, unsigned int context) __asm__("cGraphicsMan_SetTextureClamp");
    void SetDmaDataPtr(int value);
    unsigned int GetDrawLayer() const;
    unsigned int GetBlendMode() const;
    int GetAlphaSort() const;
    unsigned int GetAlphaSortKey() const;
    int GetNumTexRefs() const;
    char* GetTexRef(int idx) const;
    void SetSpecID(int texId);
    int GetSpecID() const;
    void SetPatchSpecID(int texId);
    int GetPatchSpecID() const;
    void SkipNextPageFlip();
    void SetPixelTest(eGMDepthTestMode depthtestmode, eGMAlphaTestMode atestmode, unsigned int aref)
        __asm__("cGraphicsMan_SetPixelTest");
    void SetTexture(int texid, unsigned int contextID);
    void PushDrawState();
    void PopDrawState();
    bool DrawStateChanged() const;
    void setEffectTexMap(int idx, int value);
    void AddBlendedMatrix(tMdfBlendedMatrix* blendedMatrix);
    void UploadTextures();
    void PurgeTextures();
    void SetTextureRefs(int count, tTextureRef* src);
    int GetTextureID(char* name);
    void InitTextureFiles(int numFiles, const char** fileNames);
    void ResetBlendedMatrixHistory();
    static float getScreenTintScaleR(cPS2GraphicsMan* base, int idx);
    static float getScreenTintScaleG(cPS2GraphicsMan* base, int idx);
    static float getScreenTintScaleB(cPS2GraphicsMan* base, int idx);
    static float getScreenTintOffsetR(cPS2GraphicsMan* base, int idx);
    static float getScreenTintOffsetG(cPS2GraphicsMan* base, int idx);
    static float getScreenTintOffsetB(cPS2GraphicsMan* base, int idx);
    static cPS2GraphicsMan* getGraphicsMan();
    static void SetCharSpecID(cPS2GraphicsMan* base, int idx, int value);
    static int GetCharSpecID(cPS2GraphicsMan* base, int idx);
};

CHECK_OFFSET(cGraphicsMan, m_SpecularTextureId, 0x00C);
CHECK_OFFSET(cGraphicsMan, m_SnowSparkleDensity, 0x0AC);
CHECK_OFFSET(cGraphicsMan, mNumViews, 0x270);
CHECK_OFFSET(cGraphicsMan, mTexRefs, 0x280);
CHECK_OFFSET(cGraphicsMan, m_drawStateStack, 0xE88);
CHECK_OFFSET(cGraphicsMan, _EffectTexMap, 0xF50);
CHECK_OFFSET(cGraphicsMan, mCharSpecTexID, 0x10B0);
CHECK_SIZE(cGraphicsMan, 0x10DC);
// The inline accessors (their out-of-line copies: render/all_in_one_render.cpp). A context is one of the two textures
// a primitive is drawn with, each in a pass of its own.
inline void cGraphicsMan::SetNumViews(int numViews) { mNumViews = numViews; }
inline int cGraphicsMan::GetNumViews() const { return mNumViews; }
inline void cGraphicsMan::SetViewIndex(int viewIndex) { mViewIndex = viewIndex; }
inline int cGraphicsMan::GetViewIndex() const { return mViewIndex; }
inline int cGraphicsMan::getSpecularTextureId(int idx) { return m_SpecularTextureId[idx]; }
inline int cGraphicsMan::getPatchSpecularTextureId(int idx) { return m_PatchSpecularTextureId[idx]; }
inline int cGraphicsMan::getEffectTexMap(int id) { return _EffectTexMap[id]; }
inline void cGraphicsMan::SetSpecID(int texId) { mSpecTexID = texId; }
inline void cGraphicsMan::SetPatchSpecID(int texId) { mPatchSpecTexID = texId; }
inline void cGraphicsMan::PushDrawState()
{
    m_pCurrentDrawState[1] = m_pCurrentDrawState[0];
    m_pCurrentDrawState++;
}
inline void cGraphicsMan::PopDrawState() { m_pCurrentDrawState--; }
inline void cGraphicsMan::SetDefaultDrawState() { *m_pCurrentDrawState = sDrawState::s_defaultDrawState; }
inline void cGraphicsMan::SetDrawState(const sDrawState& src) { *m_pCurrentDrawState = src; }
inline void cGraphicsMan::SetDrawLayer(eGMDrawLayer layer) { m_pCurrentDrawState->drawLayer(layer); }
inline void cGraphicsMan::SetAlphaSort(eGMAlphaSort alphaSort, unsigned int sortKey)
{
    m_pCurrentDrawState->alphaSort(alphaSort);
    m_pCurrentDrawState->alphaSortKey(sortKey);
}
inline void cGraphicsMan::SetDmaDataPtr(int value) { m_pCurrentDrawState->dmaDataPtr(value); }
inline void cGraphicsMan::SetDepthMask(int enable) { m_pCurrentDrawState->depthMask(enable); }
inline void cGraphicsMan::SetBlendMode(eGMBlendMode mode, unsigned int context)
{
    m_pCurrentDrawState->blendMode(mode, context);
}
inline void cGraphicsMan::SetTextureClamp(eGMClampMode mode, unsigned int context)
{
    m_pCurrentDrawState->clampMode(mode, context);
}
inline void cGraphicsMan::SetPixelTest(eGMDepthTestMode depthtestmode, eGMAlphaTestMode atestmode, unsigned int aref)
{
    m_pCurrentDrawState->depthTestMode(depthtestmode);
    m_pCurrentDrawState->alphaTestMode(atestmode);
    m_pCurrentDrawState->alphaTestRef(aref);
}
inline void cGraphicsMan::SetTexture(int texid, unsigned int contextID)
{
    short* texids = m_pCurrentDrawState->m_textureState.m_texid;
    texids[contextID] = texid;
}

RETAIL_VTABLE_ALIAS("_vt$12cGraphicsMan", "cGraphicsMan_vtbl")

// One board trail handed to cGraphicsMan::RenderMultipleBoardTrails (On Tour struct BoardTrailInfoT, 0x14;
// [O] RenderMultipleBoardTrails(BoardTrailInfoT* pTrails, int nTrails), retail vtable slot 89,
// cPS2GraphicsMan::RenderMultipleBoardTrails). [R] cPS2GraphicsMan::RenderMultipleBoardTrails reads the array at a 0x14
// stride (its view sPartStrip_6D10) and cBoardTrailFX's renderer (renderBoardTrails, view sTrailStripA538) fills one per
// trail at these offsets.
struct BoardTrailInfoT {
    tBxVertex** verts;              // 0x00 [O]; [R] the trail's vertex strips (cBoardTrailFX::BufVerts)
    int startIndex;                 // 0x04 [O]; [R] the first slice
    int stripLength;                // 0x08 [O]; [R] the slice count
    float alphaMultiplier;          // 0x0C [O]
    float alphaDelta;               // 0x10 [O]
};

CHECK_OFFSET(BoardTrailInfoT, verts, 0x00);
CHECK_OFFSET(BoardTrailInfoT, startIndex, 0x04);
CHECK_OFFSET(BoardTrailInfoT, stripLength, 0x08);
CHECK_OFFSET(BoardTrailInfoT, alphaMultiplier, 0x0C);
CHECK_OFFSET(BoardTrailInfoT, alphaDelta, 0x10);
CHECK_SIZE(BoardTrailInfoT, 0x14);

extern void* cGraphicsMan_vtbl[];

extern "C" bool areBlendedMatricesEqual(void* ap, void* bp, int tol0, int tol1, int tol2);
extern "C" void* cGraphicsMan_cGraphicsMan(cGraphicsMan* self);
extern "C" void* cGraphicsMan_construct();

#endif
