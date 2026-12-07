// Host graphics: gfx/uipass, the pc/ui layer's draw pass (round UX2; notes/online/UX1.md section 4). Never compiled
// by the PS2 build.
//
// pc/ui (the PC port's own menus: the online hub) builds a list of quads each frame it is up and hands it here; the
// back ends draw the last list over the game's picture, above the FE's backdrop and below the performance overlay
// and the dev console:
//   - the D3D11 back end in its present, as one draw call: the quads go to a dynamic buffer the vertex shader reads
//     (six vertices a quad, no input layout), the pixel shader evaluates each quad's shape;
//   - the software back end rasterizes the same quads with the same evaluation into its frame dumps.
// Quads are in canvas units: 1080 high, as wide as the picture's shape (GfxUiCanvasWidth); the back end maps the
// canvas onto the picture (the window's picture rectangle, or the 640 x 448 frame at the display's aspect). Each
// quad is a signed-distance shape (a box with rounded or chamfered corners, a circle, a hexagon), a glyph of the
// atlas's distance-field font, or an image of the atlas, with an optional outline, gradient, softness and slant.
// The atlas is one RGBA8 page of kGfxUiAtlasSize x kGfxUiAtlasHeight texels that pc/ui owns and fills (the game's menu
// font as a distance field in alpha, the game's button page; from round UX4 its lower half holds pictures: the riders'
// portraits and the course pictures); the back ends upload it when its version changes.
#ifndef HOST_GFX_UIPASS_H
#define HOST_GFX_UIPASS_H

struct sGfxDrawList;

enum {
    kGfxUiCanvasHeight = 1080,      ///< the canvas's height in units (its width follows the picture)
    kGfxUiAtlasSize = 1024,         ///< the atlas page's width, texels
    kGfxUiAtlasHeight = 2048,       ///< its height (round UX4: the lower 1024 rows hold pictures)
    kGfxUiMaxQuads = 4096,          ///< quads a list holds (the rest are dropped)
    kGfxUiGlyphSpread = 6           ///< a glyph field's alpha 0 .. 1 spans this many source texels (pc/ui's font)
};

/** sGfxUiQuad::shape: the kind (low byte) and flags. */
enum eGfxUiShape {
    kGfxUiBox = 0,                  ///< a box: radius > 0 rounds the corners; radius < 0 cuts the top-right and
                                    ///< bottom-left corners by -radius (the panels' chamfer); stroke: an inner outline
    kGfxUiCircle = 1,               ///< the largest circle in the box; stroke: a ring inside its edge
    kGfxUiHexagon = 2,              ///< a hexagon (points left and right) in the box; stroke: an inner outline
    kGfxUiGlyph = 3,                ///< a distance-field glyph: uv its atlas cell, radius the canvas units one unit of
                                    ///< the field's alpha spans; stroke: an outline outside the glyph's edge. Round
                                    ///< H7: the edge's ramp is at least one source texel (radius / kGfxUiGlyphSpread),
                                    ///< so large text has the game's own soft edge (its fonts drawn bilinear)
    kGfxUiImage = 4,                ///< an atlas image (uv), tinted by fill
    kGfxUiKindMask = 0xFF,
    kGfxUiVertical = 0x100,         ///< the gradient runs top (fill) to bottom (fill2); else left to right
    kGfxUiGrey = 0x200              ///< an image's texels in grey (their luminance; round UX4: a rider still loading)
};

/** One quad of the list. Colours are 0xAABBGGRR (bytes R, G, B, A in memory), straight alpha. */
struct sGfxUiQuad {
    float x0, y0, x1, y1;           ///< the shape's box on the canvas
    float u0, v0, u1, v1;           ///< glyph / image: the atlas rect (0..1)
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
 * Hands over the frame's list (copied; at most kGfxUiMaxQuads). The back ends draw it from this game frame's picture
 * on (and its paced pictures) until a frame ends without one.
 */
void GfxUiSubmit(const sGfxUiQuad* quads, int count);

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
 *  aspect. */
void GfxUiDrawRgba(unsigned char* rgba, int width, int height, int pitch);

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
 * picture rectangle @p rect (left, top, width, height), in one draw call; the pipeline state it changes is put back.
 */
void GfxUiDrawD3D11(ID3D11Device* device, ID3D11DeviceContext* context, ID3D11RenderTargetView* target, int width,
                    int height, const int rect[4]);
#endif

#endif /* HOST_GFX_UIPASS_H */
