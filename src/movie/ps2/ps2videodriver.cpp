#include "common.h"
#include "bx/math3d.h"
#include "ealib/shape.h"
#include "mem/memstd.h"
#include "movie/videodriver.h"
#include "movie/movieplayer.h"
#include "render/ps2graphicsman.h"
#include "render/2drender.h"
#include "online/commchannel.h"
#include "ealib/rcmpbase.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "movie/ps2/ps2videodriver.h"

//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", SSX_VD_floorLog2);
#ifdef SKIP_ASM
/**
 * Returns floor(log2(@p x)) for a positive @p x, read from the exponent of its float conversion.
 *
 * For values above 2^24 the float rounding can round up to the next power of two.
 *
 * @param x  a positive integer
 * @return the index of its highest set bit
 */
extern "C" int SSX_VD_floorLog2(int x)
{
    union {
        float f;
        int bits;
    } value;
    value.f = (float)x;
    return (value.bits >> 23) - 0x7f;
}
#endif

//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", SSX_VD_create);
#ifdef SKIP_ASM
/**
 * Creates the movie's video driver: a new tiled-texture driver (its class operator new takes the 84 bytes from the movie
 * allocator table RCMP_rcmp_sys).
 *
 * @param framesDecoder  the decoder (handed to RCMP::DECODER::ReleaseFrame later)
 * @param firstFrame  the first frame
 * @param graphicsMan  the graphics manager (cGraphicsMan_TheGraphicsMan)
 * @param drawLayer  the draw layer
 * @return the new driver
 */
extern "C" RCMP_VIDEO_DRIVER* SSX_VD_create(RCMP_DECODER* framesDecoder, RCMP_FRAME* firstFrame,
                                            cPS2GraphicsMan* graphicsMan, int drawLayer)
{
    return new SSX_VD_PS2_SINGLE_BUFFERD(framesDecoder, firstFrame, graphicsMan, drawLayer);
}
#endif

//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", SetPosition__25SSX_VD_PS2_SINGLE_BUFFERDfff);
#ifdef SKIP_ASM
/**
 * Sets the video driver's screen position: +0x40, +0x44, +0x48 = @p posX, @p posY, @p posZ.
 *
 * @param posX  left edge
 * @param posY  top edge
 * @param posZ  depth
 */
void SSX_VD_PS2_SINGLE_BUFFERD::SetPosition(float posX, float posY, float posZ)
{
    mPosX = posX;
    mPosY = posY;
    mPosZ = posZ;
}
#endif

//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", SetScale__25SSX_VD_PS2_SINGLE_BUFFERDff);
#ifdef SKIP_ASM
/**
 * Sets the video driver's scale: +0x4C (width) and +0x50 (height) = @p scaleX, @p scaleY.
 *
 * @param scaleX  horizontal scale
 * @param scaleY  vertical scale
 */
void SSX_VD_PS2_SINGLE_BUFFERD::SetScale(float scaleX, float scaleY)
{
    mScaleX = scaleX;
    mScaleY = scaleY;
}
#endif

//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", __25SSX_VD_PS2_SINGLE_BUFFERDPQ24RCMP7DECODERP10RCMP_FRAMEP15cPS2GraphicsMani);
#ifdef SKIP_ASM
// PORT: the unit's sMemAllocFuncs declares alloc as `void* (*)(int)`; it really
// takes (tag, size, align, d, flags); view bound by asm label.
struct sMemAlloc_4410 {
    void* (*alloc)(const char* tag, int size, int align, int d, int flags);
    void* (*free)(void* p);
    int flags;
};
extern sMemAlloc_4410 RCMP_rcmp_sys_4410 __asm__("RCMP_rcmp_sys");
extern float D_004A2EB0[];

// PORT: the unit declares cGraphicsMan_TheGraphicsMan with other types; view bound by asm label

struct sTile_4410 {
    int tex;        // 0x0
    int w;          // 0x4
    int h;          // 0x8
    static void* operator new(unsigned int size) { return RCMP_rcmp_sys_4410.alloc("", size, 0, 0,
                                                                                   RCMP_rcmp_sys_4410.flags); }
    sTile_4410(char* pixels, int height)
    {
        w = 16;
        h = height;
        cPS2GraphicsMan* g = cGraphicsMan_TheGraphicsMan;
        tex = g->AddTexture1(pixels, "VIDTEX", w, h, 0, 0, 0, 0, 0, 0, -1);
        g->setTextureFilter(tex, 0, 0, 0, 0);
    }
};


/**
 * Constructs the movie's tiled-texture video driver over the first frame and uploads the frame as textures.
 *
 * Stores the decoder (the RCMP::VIDEO_DRIVER base), the vtable SSX_VD_PS2_SINGLE_BUFFERD_vtbl and the graphics manager,
 * reads the first frame's image header (its SHAPE; data after the 0x10-byte header, or at the offset stored there when
 * the shape is referenced). The image is cut into 16-pixel
 * columns (+0x1C) and power-of-two row heights (+0x24, count +0x20, SSX_VD_floorLog2); each tile (12 bytes from the movie
 * allocator) gets a texture from graphics manager slot 47 (cPS2GraphicsMan::AddTexture1) and cPS2GraphicsMan::setTextureFilter. The tile table (+0x14,
 * name "VD: VD_TEXTURE_POINTER") holds +0x18 entries. Centres the image on the screen (SSX_VD_PS2_SINGLE_BUFFERD::SetPosition with the screen
 * width and height from slots 10/11, depth D_004A2EB0), sets the scale to 1 (SSX_VD_PS2_SINGLE_BUFFERD::SetScale) and stores the draw layer
 * (+0x3C).
 *
 * @param framesDecoder  the decoder
 * @param firstFrame  the first frame
 * @param graphicsMan  the graphics manager
 * @param drawLayer  the draw layer
 */
SSX_VD_PS2_SINGLE_BUFFERD::SSX_VD_PS2_SINGLE_BUFFERD(RCMP_DECODER* framesDecoder, RCMP_FRAME* firstFrame,
                                                     cPS2GraphicsMan* graphicsMan, int drawLayer)
    : RCMP::VIDEO_DRIVER(framesDecoder)
{
    m_pGrMan = graphicsMan;
    SHAPE* shape = firstFrame->m_Shp;
    mpImageHeader = shape;
    // ORIGINAL-PTR: a SHAPE file blob: a referenced shape (flag 0x1000) keeps its pixels' byte offset in the word after
    // the 0x10-byte header, otherwise the pixels follow the header.
    char* data;
    if (shape->referenced) {
        data = (char*)shape + *(int*)(shape + 1);
    } else {
        data = (char*)(shape + 1);
    }
    int w = mpImageHeader->width;
    int frameHeight = mpImageHeader->height;
    mNumRows = 0;
    mNumColumns = w / 16;
    int rem = frameHeight;
    for (;;) {
        int stripHeight = 1 << SSX_VD_floorLog2(rem);
        if (rem == stripHeight) {
            mRowHeights[mNumRows] = rem;
            mNumRows++;
            break;
        }
        mRowHeights[mNumRows] = stripHeight;
        rem -= mRowHeights[mNumRows++];
    }
    mNumTiles = mNumColumns * mNumRows;
    (*(sTile_4410***)&mppTiles) = (sTile_4410**)RCMP_rcmp_sys_4410.alloc("VD::VD_TEXTURE_POINTER", mNumTiles * 12, 0, 0,
                                                                         RCMP_rcmp_sys_4410.flags);
    float fh = (float)frameHeight;
    float fw = (float)w;
    int k = 0;
    for (int i = 0; i < mNumColumns; i++) {
        int y = 0;
        for (int j = 0; j < mNumRows; j++) {
            mppTiles[k++] = (int*)(new sTile_4410(data + ((y << 6) + frameHeight * (i << 6)), mRowHeights[j]));
            y += mRowHeights[j];
        }
    }
    (*(int*)&mpCurrentFrame) = 0;
    float sw = (float)m_pGrMan->GetScreenWidth();
    float sh = (float)m_pGrMan->GetScreenHeight() - fh;
    SSX_VD_PS2_SINGLE_BUFFERD::SetPosition((sw - fw) * 0.5f, sh * 0.5f, D_004A2EB0[0]);
    SSX_VD_PS2_SINGLE_BUFFERD::SetScale(1.0f, 1.0f);
    mDrawLayer = drawLayer;
}
#endif

//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", _$_25SSX_VD_PS2_SINGLE_BUFFERD);
#ifdef SKIP_ASM
/**
 * Destroys the tiled-texture video driver: removes each tile's texture (graphics manager slot 50,
 * cPS2GraphicsMan::RemoveTexture), marks it -1 and frees the tile through RCMP_rcmp_sys, frees the tile table
 * (cMemMan_free) and returns a held frame to the decoder (RCMP::DECODER::ReleaseFrame). The inline
 * RCMP::VIDEO_DRIVER destructor then stores RCMP_VIDEO_DRIVER_vtbl, and the class operator delete frees the object
 * through the movie free hook.
 */
SSX_VD_PS2_SINGLE_BUFFERD::~SSX_VD_PS2_SINGLE_BUFFERD()
{
    for (int i = 0; i < mNumTiles; i++) {
        int* tileEntry = mppTiles[i];
        if (tileEntry != 0) {
            cGraphicsMan_TheGraphicsMan->RemoveTexture(*tileEntry);
            *tileEntry = -1;
            RCMP_rcmp_sys.FreeMemFunc(tileEntry);
        }
    }
    if (mppTiles != 0) {
        cMemMan_free(mppTiles);
    }
    mppTiles = 0;
    if (mpCurrentFrame != 0) {
        m_pdecoder->ReleaseFrame(mpCurrentFrame);
        mpCurrentFrame = 0;
    }
}
#endif

//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", SSX_VD_PS2_SINGLE_BUFFERD_drawTiles);
#ifdef SKIP_ASM
struct sMesh_2548D0 {
    int f0;
    int f4;
    cPS2GraphicsMan* world; // 0x8
    void* res;              // 0xC
    char* hdr;              // 0x10
    int** items;            // 0x14
    int f18;
    int rows;               // 0x1C
    int cols;               // 0x20
    int widths[6];          // 0x24
    int mDrawLayer;         // 0x3C SSX_VD_PS2_SINGLE_BUFFERD::mDrawLayer (movie/videodriver.h)
    float x;                // 0x40
    float y;                // 0x44
    float z;                // 0x48
    float cw;               // 0x4C
    float ch;               // 0x50
};

/**
 * Draws the driver's tiles as screen quads: waits until the renderer is ready (graphics manager slot 17), sets a
 * full-screen viewport (slot 26) and the identity view (slot 34), puts the draw layer (+0x3C) into the render state,
 * then emits one 4-vertex strip (slot 71, cPS2GraphicsMan::RenderTriStrip) per tile.
 *
 * Tiles are laid out column by column from the position (+0x40, +0x44, +0x48, offset by half a pixel): each column 16 *
 * scale X (+0x4C) wide, each row its height (+0x24 table) times scale Y (+0x50), with grey (0x80) vertex colour and
 * full UVs, and the tile's texture set as the current one.
 *
 * @param videoDriver  the video driver
 */
extern "C" void SSX_VD_PS2_SINGLE_BUFFERD_drawTiles(void* videoDriver)
{
    sMesh_2548D0* self = (sMesh_2548D0*)videoDriver;
    while (!self->world->IsRenderReady()) {
    }
    float w = (float)self->world->GetScreenWidth();
    float screenHeight = (float)self->world->GetScreenHeight();
    self->world->SetViewportOrthographic(0.0f, 0.0f, w, screenHeight, 0.0f, 1.0f, 0, 0);
    self->world->SetView1(t4mat_Identity);
    sDrawState* rs = self->world->m_pCurrentDrawState;
    rs->m_bitGroups[2] = ((int)rs->m_bitGroups[2] & ~0x3E0) | ((self->mDrawLayer << 5) & 0x3E0);
    tBxVertex quadVerts[4];
    int i;
    for (i = 0; i < 4; i++) {
        quadVerts[i].a = 0x80;
        quadVerts[i].r = 0x80;
        quadVerts[i].g = 0x80;
        quadVerts[i].b = 0x80;
        quadVerts[i].one = 1.0f;
    }
    float cw = self->cw * 16.0f;
    float x0 = self->x + 0.5f;
    quadVerts[0].u = 0.0f;
    quadVerts[0].v = 0.0f;
    float x1 = x0 + cw;
    quadVerts[1].u = 1.0f;
    quadVerts[1].v = 0.0f;
    quadVerts[2].u = 0.0f;
    quadVerts[2].v = 1.0f;
    quadVerts[3].u = 1.0f;
    quadVerts[3].v = 1.0f;
    int cell = 0;
    int row;
    for (row = 0; row < self->rows; row++) {
        float yoff = 0.0f;
        int col = 0;
        if (col < self->cols) {
            int* wp = self->widths;
            do {
                float y = self->y + 0.5f + yoff;
                float ch = (float)*wp * self->ch;
                int id = *self->items[cell];
                cGraphicsMan_TheGraphicsMan->m_pCurrentDrawState->m_textureState.m_texid[0] = id;
                {
                    t4Vector cornerPos;
                    cornerPos.x = x0;
                    cornerPos.y = y;
                    cornerPos.z = self->z;
                    cornerPos.w = 1.0f;
                    quadVerts[0].p = cornerPos;
                }
                {
                    t4Vector cornerPos;
                    cornerPos.x = x1;
                    cornerPos.y = y;
                    cornerPos.z = self->z;
                    cornerPos.w = 1.0f;
                    quadVerts[1].p = cornerPos;
                }
                {
                    t4Vector cornerPos;
                    cornerPos.x = x0;
                    cornerPos.y = y + ch;
                    cornerPos.z = self->z;
                    cornerPos.w = 1.0f;
                    quadVerts[2].p = cornerPos;
                }
                {
                    t4Vector cornerPos;
                    cornerPos.x = x1;
                    cornerPos.y = y + ch;
                    cornerPos.z = self->z;
                    cornerPos.w = 1.0f;
                    quadVerts[3].p = cornerPos;
                }
                yoff += ch;
                cell++;
                wp++;
                col++;
                self->world->RenderTriStrip(4, quadVerts, 0);
            } while (col < self->cols);
        }
        x0 += cw;
        x1 += cw;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("movie/ps2/ps2videodriver", Draw__25SSX_VD_PS2_SINGLE_BUFFERDP10RCMP_FRAME);
#ifdef SKIP_ASM
/**
 * Draws a new movie frame: uploads the frame's pixels (its SHAPE, data as in
 * SSX_VD_PS2_SINGLE_BUFFERD::SSX_VD_PS2_SINGLE_BUFFERD) into each tile's texture (graphics manager slot 49,
 * cPS2GraphicsMan::SetNewTextureData1) and draws the tiles (SSX_VD_PS2_SINGLE_BUFFERD_drawTiles).
 *
 * Remembers @p frame in mpCurrentFrame when it is non-null, though it then reads it unconditionally. Vtable slot 4 of
 * SSX_VD_PS2_SINGLE_BUFFERD_vtbl.
 *
 * @param frame  the frame
 */
void SSX_VD_PS2_SINGLE_BUFFERD::Draw(RCMP_FRAME* frame)
{
    if (frame != 0) {
        mpCurrentFrame = frame;
    }
    SHAPE* shape = frame->m_Shp;
    mpImageHeader = shape;
    // ORIGINAL-PTR: a SHAPE file blob: a referenced shape (flag 0x1000) keeps its pixels' byte offset in the word after
    // the 0x10-byte header, otherwise the pixels follow the header.
    char* data;
    if (shape->referenced) {
        data = (char*)shape + *(int*)(shape + 1);
    } else {
        data = (char*)(shape + 1);
    }
    int k = 0;
    short stride = mpImageHeader->height;
    for (int i = 0; i < mNumColumns; i++) {
        int off = 0;
        for (int j = 0; j < mNumRows; j++) {
            int* tileEntry = ((int*)mppTiles[k]);
            cGraphicsMan_TheGraphicsMan->SetNewTextureData1(tileEntry[0], data + ((off << 6) + stride * (i << 6)), tileEntry[1], tileEntry[2], 0, 0, 0, 0, 0);
            k++;
            off += mRowHeights[j];
        }
    }
    SSX_VD_PS2_SINGLE_BUFFERD_drawTiles(this);
}
#endif


//99.29%
INCLUDE_ASM("movie/ps2/ps2videodriver", ReDraw__25SSX_VD_PS2_SINGLE_BUFFERD);
#ifdef SKIP_ASM
/**
 * Redraws the last frame's tiles (SSX_VD_PS2_SINGLE_BUFFERD_drawTiles). Vtable slot 5 of SSX_VD_PS2_SINGLE_BUFFERD_vtbl.
 *
 * @return whatever SSX_VD_PS2_SINGLE_BUFFERD_drawTiles left in the return register
 */
void SSX_VD_PS2_SINGLE_BUFFERD::ReDraw()
{
    SSX_VD_PS2_SINGLE_BUFFERD_drawTiles(this);
}
#endif

//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", CompleteDraw__25SSX_VD_PS2_SINGLE_BUFFERD);
#ifdef SKIP_ASM
/**
 * Finishes the frame: waits until the renderer is idle (graphics manager slot 18, cPS2GraphicsMan::IsRenderIdle), then
 * hands the held frame (+0xC) back to the decoder (+0x0, RCMP::DECODER::ReleaseFrame) and clears it.
 *
 * Vtable slot 6 of SSX_VD_PS2_SINGLE_BUFFERD_vtbl.
 */
void SSX_VD_PS2_SINGLE_BUFFERD::CompleteDraw()
{
    cPS2GraphicsMan* rend;
    do {
        rend = m_pGrMan;
    } while (rend->IsRenderIdle() == 0);
    void* resource = mpCurrentFrame;
    if (resource != 0) {
        m_pdecoder->ReleaseFrame((RCMP_FRAME*)resource);
        mpCurrentFrame = 0;
    }
}
#endif

//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", func_00254E20);
#ifdef SKIP_ASM
/**
 * Returns @p value unchanged, ignoring any further arguments (a variadic no-op; the next unit's copy of func_00253B18).
 *
 * @param value  the value returned
 * @return @p value
 */
extern "C" int func_00254E20(int value, ...)
{
    return value;
}
#endif

//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", func_00254E60);
#ifdef SKIP_ASM
CFM_SAV_DECLARE(videodriver)

/**
 * Static initialiser of the video driver's unit: when @p initialize is set and @p priority is 0xFFFF, constructs the
 * same 56 four-float constants as func_00253B58, into cfm_sav_*.
 *
 * func_002557C0 calls it as the unit's global constructor.
 *
 * @param initialize  nonzero to construct
 * @param priority  init priority; only DEFAULT_INIT_PRIORITY does anything
 */
extern "C" void func_00254E60(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        CFM_SAV_CONSTRUCT(videodriver);
    }
}
#endif

//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", VIDEO_DRIVER__VIDEO_DRIVER);
#ifdef SKIP_ASM
/**
 * Destroys a base video driver: installs the base vtable RCMP_VIDEO_DRIVER_vtbl and frees the object (operator_delete) when
 * @p flags bit 0 is set. Retail's out-of-line copy of the inline RCMP::VIDEO_DRIVER destructor (slot 1 of
 * RCMP_VIDEO_DRIVER_vtbl), kept as a C function.
 *
 * @param flags  bit 0 frees the memory
 */
extern "C" void VIDEO_DRIVER__VIDEO_DRIVER(RCMP_VIDEO_DRIVER* self, int flags)
{
    self->RCMP::VIDEO_DRIVER::~VIDEO_DRIVER();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", VIDEO_DRIVER_CompleteDraw__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base video driver's default for vtable slot 6 of RCMP_VIDEO_DRIVER_vtbl (retail's out-of-line copy
 * of the inline RCMP::VIDEO_DRIVER::CompleteDraw, kept as a C function).
 */
void VIDEO_DRIVER_CompleteDraw(void* self)
{
}
#endif


//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", SSX_VD_PS2_SINGLE_BUFFERD_operator_new2);
#ifdef SKIP_ASM
/**
 * Allocates @p allocSize bytes through the movie allocator table (RCMP_rcmp_sys's allocate with name str_empty_h and
 * memory type +0x8); the video driver's class operator new.
 *
 * The result is left in the return register.
 *
 * @param allocSize  bytes wanted
 */
extern "C" void SSX_VD_PS2_SINGLE_BUFFERD_operator_new2(int allocSize) {
    RCMP_rcmp_sys.AllocMemFunc("", allocSize, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
}
#endif
//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", SSX_VD_PS2_SINGLE_BUFFERD_operator_new_array2);
#ifdef SKIP_ASM
/**
 * Allocates @p allocSize bytes through the movie allocator table, like SSX_VD_PS2_SINGLE_BUFFERD_operator_new2; the video driver's array operator new.
 *
 * @param allocSize  bytes wanted
 */
extern "C" void SSX_VD_PS2_SINGLE_BUFFERD_operator_new_array2(int allocSize) {
    RCMP_rcmp_sys.AllocMemFunc("", allocSize, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
}
#endif
//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", SSX_VD_PS2_SINGLE_BUFFERD_operator_new1);
#ifdef SKIP_ASM
/**
 * Allocates @p size bytes through the movie allocator table with the caller's name, alignment, header size and memory
 * type; the video driver's operator new with allocation arguments.
 *
 * @param size  bytes wanted
 * @param tag  the block's name
 * @param align  alignment
 * @param hdrSize  header bytes
 * @param flags  memory class and flags
 */
extern "C" void SSX_VD_PS2_SINGLE_BUFFERD_operator_new1(int size, void* tag, int align, int hdrSize, int flags)
{
    RCMP_rcmp_sys.AllocMemFunc((const char*)tag, size, align, hdrSize, flags);
}
#endif
//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", SSX_VD_PS2_SINGLE_BUFFERD_operator_new_array1);
#ifdef SKIP_ASM
/**
 * Allocates @p size bytes through the movie allocator table with the caller's name, alignment, header size and memory
 * type; the array form of SSX_VD_PS2_SINGLE_BUFFERD_operator_new1.
 *
 * @param size  bytes wanted
 * @param tag  the block's name
 * @param align  alignment
 * @param hdrSize  header bytes
 * @param flags  memory class and flags
 */
extern "C" void SSX_VD_PS2_SINGLE_BUFFERD_operator_new_array1(int size, void* tag, int align, int hdrSize, int flags)
{
    RCMP_rcmp_sys.AllocMemFunc((const char*)tag, size, align, hdrSize, flags);
}
#endif
//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", operator_delete1__25SSX_VD_PS2_SINGLE_BUFFERD);
#ifdef SKIP_ASM
/**
 * Frees @p self through the movie free hook (RCMP_rcmp_sys.FreeMemFunc); the video driver's operator delete.
 */
void SSX_VD_PS2_SINGLE_BUFFERD::operator_delete1()
{
    RCMP_rcmp_sys.FreeMemFunc(this);
}
#endif
//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", operator_delete_array1__25SSX_VD_PS2_SINGLE_BUFFERD);
#ifdef SKIP_ASM
/**
 * Frees @p self through the movie free hook (RCMP_rcmp_sys.FreeMemFunc); the video driver's array operator delete.
 */
void SSX_VD_PS2_SINGLE_BUFFERD::operator_delete_array1()
{
    RCMP_rcmp_sys.FreeMemFunc(this);
}
#endif
//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", operator_new__25SSX_VD_PS2_SINGLE_BUFFERDi);
#ifdef SKIP_ASM
/**
 * Returns @p value: the placement form of operator new (the size in @p self is ignored).
 *
 * @param value  the place to construct at
 * @return @p value
 */
int SSX_VD_PS2_SINGLE_BUFFERD::operator_new(int value)
{
    return value;
}
#endif
//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", SSX_VD_PS2_SINGLE_BUFFERD_operator_delete);
#ifdef SKIP_ASM
/**
 * Does nothing: the placement form of operator delete.
 */
extern "C" void SSX_VD_PS2_SINGLE_BUFFERD_operator_delete(void) {

}
#endif
//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", operator_new_array__25SSX_VD_PS2_SINGLE_BUFFERDi);
#ifdef SKIP_ASM
/**
 * Returns @p value: the array placement form of operator new.
 *
 * @param value  the place to construct at
 * @return @p value
 */
int SSX_VD_PS2_SINGLE_BUFFERD::operator_new_array(int value)
{
    return value;
}
#endif
//100%
INCLUDE_ASM("movie/ps2/ps2videodriver", SSX_VD_PS2_SINGLE_BUFFERD_operator_delete_array);
#ifdef SKIP_ASM
/**
 * Does nothing: the array placement form of operator delete.
 */
extern "C" void SSX_VD_PS2_SINGLE_BUFFERD_operator_delete_array(void) {

}
#endif

//99.38%
INCLUDE_ASM("movie/ps2/ps2videodriver", func_002557C0__FPv);
#ifdef SKIP_ASM
/**
 * Runs the video driver unit's static initialisation: func_00254E60(1, 0xFFFF).
 */
void func_002557C0(void* self)
{
    func_00254E60(1, 0xffff);
}
#endif
