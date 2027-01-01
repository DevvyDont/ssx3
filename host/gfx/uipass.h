// Host graphics: gfx/uipass, the pc/ui layer's draw pass (round UX2; docs/online/UX1.md section 4). Never compiled
// by the PS2 build.
//
// pc/ui (the PC port's own menus: the online hub) builds a list of quads each frame it is up and hands it here; the
// back ends draw the last list over the game's picture, above the FE's backdrop and below the performance overlay
// and the dev console:
//   - the D3D11 back end in its present, one draw call a run of shapes: the quads go to a dynamic buffer the vertex
//     shader reads (six vertices a quad, no input layout), the pixel shader evaluates each quad's shape;
//   - the software back end rasterizes the same quads with the same evaluation into its frame dumps.
// Quads are in canvas units: 1080 high, as wide as the picture's shape (GfxUiCanvasWidth); the back end maps the
// canvas onto the picture (the window's picture rectangle, or the 640 x 448 frame at the display's aspect). Each
// quad is a signed-distance shape (a box with rounded or chamfered corners, a circle, a hexagon) or an image of the
// atlas, with an optional outline, gradient, softness and slant, or a run of text.
// Round H8: pc/ui has no text of its own. Its text is the game's: the front end's font (cFont, FEFONT.SFN as the game
// loads it) drawn by the game's own cFont::text into the renderer's frame list (cPCGraphicsMan::DrawString3D, the
// same sprites, texture, sampler and blend as the front end's text), then moved out of the frame into pc/ui's list
// (GfxUiTextMark / GfxUiTextTake), so it keeps pc/ui's order: a kGfxUiText quad is a run of those draws, and each back
// end draws a run with its own 2D drawing (tGfxUiTextDraw) between the shapes.
// The atlas is one RGBA8 page of kGfxUiAtlasSize x kGfxUiAtlasHeight texels that pc/ui owns and fills (the game's
// button page and the pad families' icons; from round UX4 pictures: the riders' portraits and the course pictures;
// from round R5A our rank badges, frames and banners); the back ends upload it when its version changes.
#ifndef HOST_GFX_UIPASS_H
#define HOST_GFX_UIPASS_H

struct sGfxDrawList;
struct sGfxDraw;
struct sGfxVertex;

enum {
    kGfxUiCanvasHeight = 1080,      ///< the canvas's height in units (its width follows the picture)
    kGfxUiAtlasSize = 1024,         ///< the atlas page's width, texels
    kGfxUiAtlasHeight = 4096,       ///< its height (round UX4: rows 1024-2047 hold pictures; round R5A: rows
                                    ///< 2048-2559 SSX3+'s own art, pc/ui/uiart.inc; round TV2p: rows 2560-2815
                                    ///< three more large Track Packs pictures and the vote's Random "?"; round
                                    ///< ACART: rows 2816-4095 the achievements' art, pc/ui/uirewards.inc)
    kGfxUiMaxQuads = 4096           ///< quads a list holds (the rest are dropped)
};

/** sGfxUiQuad::shape: the kind (low byte) and flags. */
enum eGfxUiShape {
    kGfxUiBox = 0,                  ///< a box: radius > 0 rounds the corners; radius < 0 cuts the top-right and
                                    ///< bottom-left corners by -radius (the panels' chamfer); stroke: an inner outline
    kGfxUiCircle = 1,               ///< the largest circle in the box; stroke: a ring inside its edge
    kGfxUiHexagon = 2,              ///< a hexagon (points left and right) in the box; stroke: an inner outline
    kGfxUiText = 3,                 ///< round H8: a run of the game's text draws (sGfxUiText): fill the first draw,
                                    ///< fill2 the count; the box is the run's extent (not drawn by the pass)
    kGfxUiImage = 4,                ///< an atlas image (uv), tinted by fill
    kGfxUiKindMask = 0xFF,
    kGfxUiVertical = 0x100,         ///< the gradient runs top (fill) to bottom (fill2); else left to right
    kGfxUiGrey = 0x200              ///< an image's texels in grey (their luminance; round UX4: a rider still loading)
};

/** One quad of the list. Colours are 0xAABBGGRR (bytes R, G, B, A in memory), straight alpha. */
struct sGfxUiQuad {
    float x0, y0, x1, y1;           ///< the shape's box on the canvas
    float u0, v0, u1, v1;           ///< image: the atlas rect (0..1)
    unsigned int fill;              ///< the fill colour (a gradient's start)
    unsigned int fill2;             ///< the gradient's end (= fill: none)
    unsigned int line;              ///< the outline's colour
    int shape;                      ///< eGfxUiShape
    float radius;                   ///< see eGfxUiShape
    float stroke;                   ///< the outline's width (0: none)
    float soft;                     ///< extra edge softness, canvas units (shadows and glows)
    float skew;                     ///< slant: x moves right by skew per unit above the box's centre
};

/** The canvas's width (units) for the picture's current aspect: 1080 x GfxDisplayAspect, at least 4:3. */
float GfxUiCanvasWidth();

/**
 * Round H8: pc/ui's text of a frame, the game's own draws of it (cFont::text through the renderer), in pc/ui's order;
 * a draw's mFirstVertex indexes mVertices.
 */
struct sGfxUiText {
    sGfxDraw* mDraws;
    int mNumDraws, mMaxDraws;
    sGfxVertex* mVertices;
    int mNumVertices, mMaxVertices;
};

/**
 * Hands over the frame's list (copied; at most kGfxUiMaxQuads) and its text (@p text, copied; may be 0). The back
 * ends draw it from this game frame's picture on (and its paced pictures) until a frame ends without one.
 */
void GfxUiSubmit(const sGfxUiQuad* quads, int count, const sGfxUiText* text);
/**
 * Round LS: main ended frame @p frame (cPCGraphicsMan::DrawFrame: its sGfxDrawList::mFrame); the lists submitted from
 * now on are the next frame's, drawn from that frame's pictures on (a picture of an earlier frame does not take them).
 */
void GfxUiFrameBuilt(int frame);

/**
 * Round H8 (host/gfx/pcgraphicsman.cpp): the renderer's frame list now, before pc/ui has the game draw a text: @p mark
 * its draw and vertex counts. @return 0 when there is no PC renderer (the null one draws nothing)
 */
int GfxUiTextMark(int mark[2]);
/**
 * Round H8: moves the draws the frame's list gained since @p mark (the game's cFont::text of a pc/ui text) out of it
 * and onto the end of @p into. @return the draws moved
 */
int GfxUiTextTake(const int mark[2], sGfxUiText* into);

/**
 * Round H8: a back end's drawing of a run of pc/ui's text: @p count of the game's draws from @p draws (their vertices
 * in @p vertices, @p numVertices of them) with the back end's own 2D drawing, in GS pixels of the front end's 4:3
 * layout with its left edge at the canvas's (pc/ui/uitext.cpp). D3D11: onto the target over picture rectangle @p rect
 * (left, top, width, height); software: @p rect 0, into its 640 x 448 frame at the display's aspect.
 */
typedef void (*tGfxUiTextDraw)(void* backend, const sGfxDraw* draws, int count, const sGfxVertex* vertices,
                               int numVertices, const int* rect);

/** The atlas: @p rgba (kGfxUiAtlasSize x kGfxUiAtlasHeight RGBA8, owned by the caller, kept alive), uploaded when
 *  @p version changes. */
void GfxUiSetAtlas(const unsigned char* rgba, int version);
/**
 * Compiles the D3D11 pass's shaders ahead of its first frame (round UX3: pc/ui's warm-up thread, while the main menu
 * is up, so the hub's first open does not wait for d3dcompiler). Any thread, before the pass first draws; a no-op off
 * Windows and when they are compiled.
 */
void GfxUiPrecompile();

/**
 * Where the last picture went in the window (D3D11; pixels): @p rect left, top, width, height, and the back buffer's
 * size. @return 0 before the first one (the software back end: the 640 x 448 frame)
 */
int GfxUiPictureRect(int rect[4], int* backWidth, int* backHeight);

/**
 * A back end starts presenting @p list's picture: the tick's first picture (whatever its mSubFrame: with the pacer
 * none is 0) takes the list submitted since the last one. On the thread that draws (main, or the render thread).
 */
void GfxUiFrame(const sGfxDrawList& list);

/** 1 while a list is shown (the back ends skip the pass otherwise). */
int GfxUiShown();

/**
 * The pass's CPU cost since the last call (D3D11: the upload, the state saved and put back, the draw call): @p totalNs
 * and @p maxNs of one present. @return the presents counted (then reset)
 */
unsigned int GfxUiPassCost(unsigned long long* totalNs, unsigned long long* maxNs);

/** The software back end: draws the list over @p rgba (@p width x @p height, @p pitch bytes a row) at the display's
 *  aspect; its text runs through @p text (with @p backend). */
void GfxUiDrawRgba(unsigned char* rgba, int width, int height, int pitch, tGfxUiTextDraw text, void* backend);

/**
 * Evaluates quad @p q at canvas point (@p x, @p y) with @p pixel canvas units a pixel: the premultiplied colour in
 * @p out (0..1). The software back end's per-pixel step; the D3D11 pixel shader is its copy (uipass.cpp).
 */
void GfxUiShade(const sGfxUiQuad& q, float x, float y, float pixel, float out[4]);

#ifdef _WIN32
struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11RenderTargetView;
/**
 * The D3D11 back end, in its present after the picture: draws the list on @p target (@p width x @p height) over the
 * picture rectangle @p rect (left, top, width, height): its shapes and pictures in one draw call between text runs,
 * each text run through @p text (with @p backend); the pipeline state it changes is put back.
 */
void GfxUiDrawD3D11(ID3D11Device* device, ID3D11DeviceContext* context, ID3D11RenderTargetView* target, int width,
                    int height, const int rect[4], tGfxUiTextDraw text, void* backend);
#endif

#endif /* HOST_GFX_UIPASS_H */
