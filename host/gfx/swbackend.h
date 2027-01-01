// Host platform layer: plat/gfx, the software back end (headless frame dumps for the Linux host build and the gates).
// Never compiled by the PS2 build. No game headers; portable C / C++ (the file output is C stdio).
//
// Rasterizes a frame's sGfxDrawList the way the GS draws it: integer sample points, the texture function, alpha test
// with AFAIL, Z test / mask, the ALPHA blend equation with COLCLAMP, bilinear or nearest sampling with CLAMP / REPEAT,
// the scissor. 3D records: terrain patches filled from their grids with the one-pass terrain colour (GfxTerrainShade,
// as the D3D11 back end's TerrainPs), models not yet; SSX3_GFX_BOXES adds wireframes (opaque lines, no Z). With
// SSX3_FRAME_DIR=dir set,
// every SSX3_FRAME_EVERY-th frame (default 1) is rasterized and written to dir/frame_NNNNNN.png; other frames cost
// nothing. The images come from the user's disc: scratch only, never in git.
#ifndef HOST_GFX_SWBACKEND_H
#define HOST_GFX_SWBACKEND_H

#include "gfxdraw.h"

class cGfxSoftwareBackend : public cGfxBackend {
public:
    /** @p dirVariable: the environment variable naming the dump directory (SSX3_FRAME_DIR; the tee's own). */
    explicit cGfxSoftwareBackend(const char* dirVariable = "SSX3_FRAME_DIR");
    virtual ~cGfxSoftwareBackend();
    virtual void CreateTexture(int id, int width, int height, const unsigned char* rgba, int levels, float lodK);
    virtual void DestroyTexture(int id);
    virtual void BeginFrame(const sGfxDrawList& list);
    virtual void Draw(const sGfxDrawList& list);
    virtual void EndFrame(const sGfxDrawList& list);

    virtual int ZSampleResult(const void* key, int* visible, int* total);
    /** True when frames are being dumped at all (SSX3_FRAME_DIR set). */
    bool IsDumping() const { return mDir != 0; }

private:
    enum { kZResults = 512 };
    /** A depth read's answer (ZSampleResult), kept until a newer one for the same key. */
    struct sZResult {
        const void* mKey;
        int mVisible, mTotal;
        int mFrame;                 ///< the frame it was read in
    };
    // the full-screen passes (round S7, swpasses.cpp)
    void runPass(const sGfxDrawList& list, const sGfxPass& pass);
    void fogPass(const sGfxPass& pass);
    void tintPass(const sGfxPass& pass);
    void glowPass(const sGfxPass& pass);
    void zSamples(const sGfxDrawList& list);
    void glowAdd(const unsigned char* buf, int size, const sGfxPass& pass, int alpha);
    void drawTarget(const sGfxDrawList& list, const sGfxDraw& draw);
    struct sTexture {
        int mWidth, mHeight;        ///< powers of two (level 0)
        unsigned char* mTexels;     ///< RGBA8, raw PS2 alpha, the mip levels packed after level 0; 0 = no texture
        int mLevels;                ///< mip levels (1: level 0 only)
        float mLodK;                ///< the GS LOD bias (cGfxBackend::CreateTexture)
    };
    /** A screen-space vertex: position in pixels, depth (GS sense: 1 near .. 0 far), 1 / w, UV / w, colour. */
    struct sScreenVertex {
        float mX, mY, mZ, mQ, mS, mT;
        float mR, mG, mB, mA;
    };

    /** A terrain clip-space vertex: position, base UV, lightmap UV. */
    struct sTerrainClipVertex {
        float mX, mY, mZ, mW;
        float mU, mV, mLu, mLv;
    };
    /** What rasterize needs for a terrain triangle: the two textures (0: missing) and the light page's sampler. */
    struct sTerrainPass {
        const sTexture* mBase;
        const sTexture* mLight;
        sGfxRenderState mLightState;    ///< CLAMP both, bilinear (CLAMP_2)
    };
    void drawTriangle(const sGfxRenderState& st, const sGfxVertex* v0, const sGfxVertex* v1, const sGfxVertex* v2);
    /**
     * Round H8: a run of pc/ui's text (tGfxUiTextDraw, uipass.h): the game's own 2D draws of it, rasterized as the
     * frame's are, their x taken from the 4:3 layout (the canvas's left edge at 0) to the frame's display aspect.
     */
    static void UiText(void* self, const sGfxDraw* draws, int count, const sGfxVertex* vertices,
                       int numVertices, const int* rect);
    void drawPatch(const sGfxDrawList& list, const sGfxDraw& draw, const sGfxRecord& rec);
    void drawMesh(const sGfxDrawList& list, const sGfxDraw& draw, const sGfxRecord& rec);
    void drawTerrainTriangle(const sGfxRenderState& st, const sTerrainPass& pass, const sTerrainClipVertex* v0,
                             const sTerrainClipVertex* v1, const sTerrainClipVertex* v2);
    void drawLine(const sGfxRenderState& st, const sGfxVertex& a, const sGfxVertex& b);
    void rasterize(const sGfxRenderState& st, const sScreenVertex& a, const sScreenVertex& b, const sScreenVertex& c,
                   const sTerrainPass* terrain = 0);
    void sample(const sTexture& tex, const sGfxRenderState& st, float u, float v, float q, int out[4]) const;
    void sampleLevel(const sTexture& tex, int level, const sGfxRenderState& st, float u, float v, int out[4]) const;
    void shadePixel(const sGfxRenderState& st, int x, int y, float z, const int colour[4]);

    sTexture mTextures[kGfxMaxTextures];
    unsigned char* mFrame;          ///< kGfxScreenWidth x kGfxScreenHeight RGBA
    float* mDepth;                  ///< GS-sense Z (1 near, 0 far, cleared to 0)
    unsigned char* mStencil;        ///< the mask plane (sGfxRenderState::mStencil), cleared to 0
    int wantDump(int frame) const;
    const char* mDir;               ///< the dump directory (SSX3_FRAME_DIR), or 0
    int mEvery;                     ///< SSX3_FRAME_EVERY
    int mRanges[8][3];              ///< SSX3_FRAME_RANGES (first, last, step), as the D3D11 back end's; last 0: none
    int mActive;                    ///< rasterizing the current frame
    int mDumped;                    ///< frames written
    int mCapture;                   ///< round TH: this frame's picture goes to GfxCapturePut (framedump.h)
    sZResult mZResults[kZResults];  ///< the depth reads' answers (rasterized frames only)
    int mZNext;                     ///< the slot the next new key takes
};

#endif /* HOST_GFX_SWBACKEND_H */
