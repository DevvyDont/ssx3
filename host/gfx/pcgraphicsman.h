// Host platform layer: plat/gfx, the PC renderer's front end (notes/port/PORT_LAYER.md P4; PLATFORM.md plat/gfx).
// Never compiled by the PS2 build.
//
// cPCGraphicsMan is what cGraphicsMan_construct makes on the host (SSX3_GFX=null keeps the null renderer). It keeps
// cNullGraphicsMan's game-visible state (screen 640 x 448, TV format, view / viewport stacks, texture ids, frame
// count) and turns each draw into back-end-neutral triangles (gfxdraw.h):
//   - textures are decoded to RGBA8 when the game adds them (texdecode.h) and handed to the back end;
//   - every draw slot transforms its vertices as the PS2 path does (the view times the viewport's screen matrix,
//     cPS2GraphicsMan::computeMatrices), packs colours like its GS packets, and records the render state that
//     cPS2DeferManager_writeStateChange would give the GS (gsPacket_addAlpha / addTest / addClamp / addZBuf);
//   - DrawFrame sorts the frame into the PS2's order (GfxDrawListSortLikePs2) and has the back end draw it.
// The back end: D3D11 in the game window on Windows (d3d11backend.h), the software rasterizer elsewhere or with
// SSX3_GFX=software (swbackend.h).
// Slots drawn so far (2D, P4a): RenderTriStrip, RenderIndexedTriList, DrawSprite, DrawRotatedSprite, DrawString3D(1).
// Models, particles, snow, trails, grid meshes and render targets stay null (P7).
#ifndef HOST_GFX_PCGRAPHICSMAN_H
#define HOST_GFX_PCGRAPHICSMAN_H

#include "nullgraphicsman.h"
#include "gfxdraw.h"

class cPCGraphicsMan : public cNullGraphicsMan {
public:
    enum {
        kMaxFrameViews = 64,        ///< view states interned per frame (cPS2DeferManager_findOrAddViewState)
        kMaxFrameScissors = 32      ///< scissor rectangles per frame (5 bits of draw-state word 2)
    };

    cPCGraphicsMan();
    virtual ~cPCGraphicsMan();

    virtual void Init();
    virtual void DrawFrame();

    // textures: decoded at load
    virtual int AddTexture(const SHAPE* shape, const char* name, int lockType, int copyMem, int bindId);
    virtual int AddTexture1(const char* data, const char* name, unsigned int width, unsigned int height,
                            unsigned int mipmaps, int texelType, int clutType, const char* clut, int lockType,
                            int copyMem, int bindId);
    virtual void SetNewTextureData(int texId, const SHAPE* shape, int copyMem);
    virtual void SetNewTextureData1(int texId, const char* data, unsigned int width, unsigned int height,
                                    unsigned int mipmaps, int texelType, int clutType, const char* clut, int copyMem);
    virtual void RemoveTexture(int texId);
    virtual void RemoveScreenGrabTexture(tScreenGrabHandle& handle);

    // drawing
    virtual void RenderTriStrip(int numVerts, tBxVertex* src, int isStatic);
    virtual void RenderIndexedTriList(int numTris, int numVerts, const unsigned char* indices, const t3Vector* p,
                                      const t2Vector* uv, const tARGB* colour, const t3Vector& offset);
    virtual void DrawSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0, const t2Vector& uv1,
                            const tARGB& colour);
    virtual void DrawRotatedSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0,
                                   const t2Vector& uv1, const tARGB& colour, float rotationRads, int numPass);
    virtual void DrawString3D(cFont& font, float x, float y, const char* str, float xscale, float yscale,
                              float iwidth, float iheight, const tARGB& colour, float depth);
    virtual void DrawString3D1(cFont& font, float x, float y, const unsigned short* str, float xscale, float yscale,
                               float iwidth, float iheight, const tARGB& colour, float depth);

    /** cPS2GraphicsMan::setTextureFunction: texture @p texId's TEX0.TFX (eGfxTexFunc; MODULATE when added). */
    void SetTextureFunction(int texId, int tfx);

protected:
    /** A sprite corner (GS SPRITE vertex): screen pixels, GS depth, UV. */
    struct sCorner {
        float mX, mY, mZ, mU, mV;
    };

    void uploadTexture(int id);
    t4Matrix screenWorld() const;
    int viewIndex(const t4Matrix& screenWorld);
    int scissorIndex();
    sGfxVertex* addDraw(int numVertices, int perspective);
    void addSprite(const sCorner& c0, const sCorner& c1, unsigned int rgba);
    template <class tChar> void drawString(cFont& font, float x, float y, const tChar* str, float xscale,
                                           float yscale, float iwidth, float iheight, const tARGB& colour,
                                           float depth);
    void traceFrame() const;

    sGfxDrawList mList;             ///< this frame's draws (host heap)
    cGfxBackend* mBackend;
    const char* mBackendName;       ///< "D3D11" or "software" (SSX3_GFX)
    unsigned char mTexFunc[kMaxTextures];
    t4Matrix mFrameViews[kMaxFrameViews];
    int mNumFrameViews;
    int mFrameScissors[kMaxFrameScissors][4];
    int mNumFrameScissors;
    int mTraceFrame;                ///< SSX3_GFX_TRACE: the frame whose draw list is logged, else -1
};

#endif /* HOST_GFX_PCGRAPHICSMAN_H */
