#ifndef MOVIE_VIDEODRIVER_H
#define MOVIE_VIDEODRIVER_H
#pragma interface

// RCMP::VIDEO_DRIVER (abstract: draws decoded RCMP frames) and SSX_VD_PS2_SINGLE_BUFFERD, SSX 3's PS2 driver: it cuts
// the movie frame into 16-pixel-wide columns of power-of-two-high strips, keeps one graphics-manager texture per tile
// and draws them as screen quads. cMoviePlayer_startPlay creates it with SSX_VD_create (84 bytes from the RCMP
// allocator, constructor SSX_VD_PS2_SINGLE_BUFFERD_SSX_VD_PS2_SINGLE_BUFFERD) and calls its slots 4-6 (Draw / ReDraw / CompleteDraw); cMoviePlayer_purge
// deletes it (its virtual destructor). Retail code: unit movie/ps2/ps2videodriver, SSX_VD_create ..
// VIDEO_DRIVER__VIDEO_DRIVER
// (0x254368..0x2552A0), next to cMoviePlayer's methods. EA source: the July 2003 preview keeps this code with
// d:/ssx/code/source/movie/movieplayer.cpp's; On Tour's twin is in movie/all_in_one_movie.cpp (VIDEO_DRIVER,
// SSX_VD_PSP_ONE_TEXTURE, SSX_VD_create(DECODER*, FRAME*, cGraphicsMan*, eGMDrawLayer)).
//
// Names: RCMP::VIDEO_DRIVER from the preview's linkonce sections CompleteDraw__Q24RCMP12VIDEO_DRIVER,
// _$_Q24RCMP12VIDEO_DRIVER, _vt$Q24RCMP12VIDEO_DRIVER and On Tour's class VIDEO_DRIVER {DECODER* m_pdecoder} (0x8, vptr
// at +0x4): a real class in namespace RCMP (g++ names its vtable _vt$Q24RCMP12VIDEO_DRIVER, the preview's name);
// the typedef RCMP_VIDEO_DRIVER keeps the flat spelling. SSX_VD_PS2_SINGLE_BUFFERD from the preview's _vt$25SSX_VD_PS2_SINGLE_BUFFERD and its
// operator new / delete linkonces: that vtable has retail SSX_VD_PS2_SINGLE_BUFFERD_vtbl's six slots in the same order, and the preview's
// slot bodies match retail's (SetPosition 3 floats, SetScale 2, the dtor walks the tile table at +0x14 / +0x18 and
// releases +0xC to the decoder at +0x0, CompleteDraw polls graphics-manager slot 18 through +0x8); the preview's
// position / scale sit 4 bytes earlier (0x3C..0x4C: one word less somewhere in 0x24..0x3C).
//
// Vtables: RCMP_VIDEO_DRIVER_vtbl RCMP::VIDEO_DRIVER (slot 1 VIDEO_DRIVER__VIDEO_DRIVER, 2-5 pure virtual, 6
// VIDEO_DRIVER_CompleteDraw__FPv); SSX_VD_PS2_SINGLE_BUFFERD_vtbl SSX_VD_PS2_SINGLE_BUFFERD (1 _$_25SSX_VD_PS2_SINGLE_BUFFERD dtor, 2 SSX_VD_PS2_SINGLE_BUFFERD_SetPosition
// SetPosition, 3 SSX_VD_PS2_SINGLE_BUFFERD_SetScale__FPvff SetScale, 4 SSX_VD_PS2_SINGLE_BUFFERD_Draw Draw, 5 SSX_VD_PS2_SINGLE_BUFFERD_ReDraw__FPv ReDraw, 6 SSX_VD_PS2_SINGLE_BUFFERD_CompleteDraw
// CompleteDraw) - On Tour's VIDEO_DRIVER method order (SetPosition, SetScale, Draw, ReDraw, CompleteDraw).
//
// Real C++ classes (`#pragma interface`: no unit emits their vtables; the equates bind g++'s names to the retail
// tables). Evidence tags: [R] the constructor SSX_VD_PS2_SINGLE_BUFFERD_SSX_VD_PS2_SINGLE_BUFFERD, the destructors and SSX_VD_create's 84-byte
// allocation; [P] the preview's SSX_VD_PS2_SINGLE_BUFFERD methods; [O] On Tour's DWARF; [U] retail use.

#include "layout.h"
#include "vtable.h"

#include "ealib/rcmpbase.h"   // RCMP_rcmp_sys (the driver's class allocators), RCMP_DECODER, RCMP_FRAME, SHAPE

struct cPS2GraphicsMan;
extern char str_empty_h[];              // "": the video driver's copy of RCMP's empty allocation tag

namespace RCMP {

// RCMP::VIDEO_DRIVER (0x8 [O]; [R] VIDEO_DRIVER__VIDEO_DRIVER stores RCMP_VIDEO_DRIVER_vtbl at +0x4). Its vptr follows
// its own data. Slots [O] (On Tour's method order and types): 1 the destructor, 2-5 pure virtual, 6 CompleteDraw.
// The destructor and CompleteDraw are inline (the preview has them as linkonce sections; [R] ~SSX_VD_PS2_SINGLE_BUFFERD
// ends by storing RCMP_VIDEO_DRIVER_vtbl itself); retail's out-of-line copies VIDEO_DRIVER__VIDEO_DRIVER and
// VIDEO_DRIVER_CompleteDraw__FPv stay C functions.
struct VIDEO_DRIVER {
    RCMP_DECODER* m_pdecoder;           // 0x0 [O]; [R] SSX_VD_PS2_SINGLE_BUFFERD's ctor stores the decoder; [U] the
                                        //     dtor and CompleteDraw return the held frame to it
                                        //     (RCMP::DECODER::ReleaseFrame); [P] same
    //   vptr 0x4 [R] RCMP_VIDEO_DRIVER_vtbl (base) / SSX_VD_PS2_SINGLE_BUFFERD_vtbl

    VIDEO_DRIVER(RCMP_DECODER* framesDecoder) : m_pdecoder(framesDecoder) {}  // [O] VIDEO_DRIVER(DECODER*)
    virtual ~VIDEO_DRIVER() {}                                                // 1
    virtual void SetPosition(float x, float y, float z) = 0;                  // 2
    virtual void SetScale(float sx, float sy) = 0;                            // 3
    virtual void Draw(RCMP_FRAME* currentFrame) = 0;                          // 4
    virtual void ReDraw() = 0;                                                // 5
    virtual void CompleteDraw() {}                                            // 6
};

} // namespace RCMP

typedef RCMP::VIDEO_DRIVER RCMP_VIDEO_DRIVER;
RETAIL_VTABLE_ALIAS("_vt$Q24RCMP12VIDEO_DRIVER", "RCMP_VIDEO_DRIVER_vtbl")

// SSX_VD_PS2_SINGLE_BUFFERD (0x54 [R] SSX_VD_create allocates 84 bytes). Vtable _vt$25SSX_VD_PS2_SINGLE_BUFFERD =
// SSX_VD_PS2_SINGLE_BUFFERD_vtbl: slot 1 the destructor _$_25SSX_VD_PS2_SINGLE_BUFFERD, 2-6 the overrides.
struct SSX_VD_PS2_SINGLE_BUFFERD : public RCMP::VIDEO_DRIVER {
    // --- RCMP::VIDEO_DRIVER: 0x00 m_pdecoder, 0x04 the vptr
    cPS2GraphicsMan* m_pGrMan;          // 0x08 [O] (SSX_VD_PSP_ONE_TEXTURE); [R] ctor: its graphics-manager argument; [U]
                                        //      CompleteDraw polls its slot 18 (IsRenderIdle), the quad drawer (SSX_VD_PS2_SINGLE_BUFFERD_drawTiles)
                                        //      uses it; [P] same
    RCMP_FRAME* mpCurrentFrame;         // 0x0C [R] ctor 0; [U] Draw stores the frame it is given; CompleteDraw and the dtor
                                        //      release it and clear it; [P] same
    SHAPE* mpImageHeader;               // 0x10 [R] ctor: the first frame's SHAPE (RCMP_FRAME::m_Shp); [U] Draw: each
                                        //      new frame's SHAPE (width / height, pixel data after it)
    int** mppTiles;                     // 0x14 [R] ctor: "VD::VD_TEXTURE_POINTER" table of mNumTiles pointers to 12-byte
                                        //      tiles {texture handle, width 16, height} (graphics-manager slot 47); [U] Draw
                                        //      updates each tile's texture (SetNewTextureData1), the dtor frees them; [P]
    int mNumTiles;                      // 0x18 [R] ctor mNumColumns * mNumRows; [U] dtor loop bound; [P]
    int mNumColumns;                    // 0x1C [R] ctor width / 16; [U] Draw / SSX_VD_PS2_SINGLE_BUFFERD_drawTiles outer loop
    int mNumRows;                       // 0x20 [R] ctor: number of strips; [U] Draw / SSX_VD_PS2_SINGLE_BUFFERD_drawTiles inner loop
    int mRowHeights[6];                 // 0x24 [R] ctor: the power-of-two strip heights (SSX_VD_floorLog2); [U] Draw /
                                        //      SSX_VD_PS2_SINGLE_BUFFERD_drawTiles step by them
    int mDrawLayer;                     // 0x3C [R] ctor: its DrawLayer argument; [U] SSX_VD_PS2_SINGLE_BUFFERD_drawTiles
    float mPosX;                        // 0x40 [R] ctor centres the frame (SSX_VD_PS2_SINGLE_BUFFERD_SetPosition); [U] SetPosition; SSX_VD_PS2_SINGLE_BUFFERD_drawTiles
    float mPosY;                        // 0x44 [R]; [U] SetPosition; SSX_VD_PS2_SINGLE_BUFFERD_drawTiles
    float mPosZ;                        // 0x48 [R] ctor D_004A2EB0; [U] SetPosition; SSX_VD_PS2_SINGLE_BUFFERD_drawTiles
    float mScaleX;                      // 0x4C [R] ctor 1.0f (SSX_VD_PS2_SINGLE_BUFFERD_SetScale); [U] SetScale; SSX_VD_PS2_SINGLE_BUFFERD_drawTiles
    float mScaleY;                      // 0x50 [R] ctor 1.0f; [U] SetScale; SSX_VD_PS2_SINGLE_BUFFERD_drawTiles

    // [O] class allocators (SSX_VD_PSP_ONE_TEXTURE's operator new / delete set); [R] SSX_VD_create allocates
    // through RCMP_rcmp_sys with the empty tag str_empty_h, the destructor frees through FreeMemFunc. Retail's
    // out-of-line copies are the SSX_VD_PS2_SINGLE_BUFFERD_operator_* functions (mem/memstd).
    static void* operator new(unsigned int size)
    {
        return RCMP_rcmp_sys.AllocMemFunc(str_empty_h, size, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
    }
    static void operator delete(void* p) { RCMP_rcmp_sys.FreeMemFunc(p); }

    // Methods bound to their retail symbols by asm labels.
    SSX_VD_PS2_SINGLE_BUFFERD(RCMP_DECODER* framesDecoder, RCMP_FRAME* firstFrame, cPS2GraphicsMan* graphicsMan,
                              int drawLayer) __asm__("SSX_VD_PS2_SINGLE_BUFFERD_SSX_VD_PS2_SINGLE_BUFFERD");
    virtual ~SSX_VD_PS2_SINGLE_BUFFERD();                                                         // 1
    virtual void SetPosition(float posX, float posY, float posZ) __asm__("SSX_VD_PS2_SINGLE_BUFFERD_SetPosition");
    virtual void SetScale(float scaleX, float scaleY) __asm__("SSX_VD_PS2_SINGLE_BUFFERD_SetScale__FPvff");   // 3
    virtual void Draw(RCMP_FRAME* frame) __asm__("SSX_VD_PS2_SINGLE_BUFFERD_Draw");                // 4
    virtual void ReDraw() __asm__("SSX_VD_PS2_SINGLE_BUFFERD_ReDraw__FPv");                       // 5
    virtual void CompleteDraw() __asm__("SSX_VD_PS2_SINGLE_BUFFERD_CompleteDraw");                // 6
    void operator_delete1() __asm__("SSX_VD_PS2_SINGLE_BUFFERD_operator_delete1");
    void operator_delete_array1() __asm__("SSX_VD_PS2_SINGLE_BUFFERD_operator_delete_array1");
    int operator_new(int value) __asm__("SSX_VD_PS2_SINGLE_BUFFERD_operator_new");
    int operator_new_array(int value) __asm__("SSX_VD_PS2_SINGLE_BUFFERD_operator_new_array");
};

CHECK_OFFSET(RCMP_VIDEO_DRIVER, m_pdecoder, 0x0);
CHECK_SIZE(RCMP_VIDEO_DRIVER, 0x8);

CHECK_OFFSET(SSX_VD_PS2_SINGLE_BUFFERD, m_pGrMan, 0x08);
CHECK_OFFSET(SSX_VD_PS2_SINGLE_BUFFERD, mpCurrentFrame, 0x0C);
CHECK_OFFSET(SSX_VD_PS2_SINGLE_BUFFERD, mpImageHeader, 0x10);
CHECK_OFFSET(SSX_VD_PS2_SINGLE_BUFFERD, mppTiles, 0x14);
CHECK_OFFSET(SSX_VD_PS2_SINGLE_BUFFERD, mNumTiles, 0x18);
CHECK_OFFSET(SSX_VD_PS2_SINGLE_BUFFERD, mNumColumns, 0x1C);
CHECK_OFFSET(SSX_VD_PS2_SINGLE_BUFFERD, mNumRows, 0x20);
CHECK_OFFSET(SSX_VD_PS2_SINGLE_BUFFERD, mRowHeights, 0x24);
CHECK_OFFSET(SSX_VD_PS2_SINGLE_BUFFERD, mDrawLayer, 0x3C);
CHECK_OFFSET(SSX_VD_PS2_SINGLE_BUFFERD, mPosX, 0x40);
CHECK_OFFSET(SSX_VD_PS2_SINGLE_BUFFERD, mPosY, 0x44);
CHECK_OFFSET(SSX_VD_PS2_SINGLE_BUFFERD, mPosZ, 0x48);
CHECK_OFFSET(SSX_VD_PS2_SINGLE_BUFFERD, mScaleX, 0x4C);
CHECK_OFFSET(SSX_VD_PS2_SINGLE_BUFFERD, mScaleY, 0x50);
CHECK_SIZE(SSX_VD_PS2_SINGLE_BUFFERD, 0x54);

RETAIL_VTABLE_ALIAS("_vt$25SSX_VD_PS2_SINGLE_BUFFERD", "SSX_VD_PS2_SINGLE_BUFFERD_vtbl")

extern "C" void SSX_VD_PS2_SINGLE_BUFFERD_drawTiles(void* videoDriver);

#endif /* MOVIE_VIDEODRIVER_H */
