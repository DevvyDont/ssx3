#ifndef EALIB_SHAPE_H
#define EALIB_SHAPE_H

// EA's realgraph shape file (.ssh): a header, a table of named entries and the shapes (images) they point to.
// The game loads them whole (front-end backgrounds, package textures, the load screens) and walks the table by hand or
// with SHAPE_locatez (retail src/seg/seg_1DCD10.cpp; On Tour: realgraph/1.00.06/source/shape/cmn/locatshp.cpp, which
// also has INLINESHAPE_count / INLINESHAPE_pointer over the same header).
//
// Names: SSX On Tour's DWARF (struct SHAPEFILE 0x18, struct SHAPETABLEENTRY 0x8; [O]). Layout placed by retail use
// ([U]): the count at 0x8 and entry i's offset at 0x14 + 8 * i (fe/festatecharequipdetail's package walk, fe/debugfe'
// background file, fe/festaterewards' file). tbl is a variable-length table (EA declares it [1]).
//
// FLAT layouts, like main/game.h. Evidence tags: [O] On Tour's DWARF; [U] how retail code uses the field.

#include "layout.h"

// C units name these types without the struct keyword (views group D).
#ifndef __cplusplus
typedef struct SHAPE SHAPE;
typedef struct SHAPEIMAGE SHAPEIMAGE;
typedef struct SHAPERGBA SHAPERGBA;
typedef struct SHAPETABLEENTRY SHAPETABLEENTRY;
typedef struct SHAPEFILE SHAPEFILE;
#endif

// SHAPE: the 0x10-byte header of one shape (image) in a shape file (views group D: SH_3E40, SHAPE_3A50, Img_4010,
// sTexHdr_27C8 in realshape/creates). [O] On Tour struct SHAPE (0x10, realgraph shape/cmn) and the paired functions
// SHAPE_getpixeloffset / SHAPE_getpixeladr(const SHAPE* shp, int x, int y, int mipmap) (shpgetoffset.cpp),
// SHAPE_depth(const SHAPE*) (shpdepth.cpp), SHAPE_createat(SHAPE* shp, ...) (creates.cpp), SHAPE_locatez (returns
// SHAPE*); [U] retail reads type (the low byte), width / height at 0x4 / 0x6, referenced (0x1000 = bit 12) and swizzled
// (0x2000 = bit 13) of the word at 0xC, mipmaps (bits 28..31). Bit fields are allocated from bit 0 (little-endian g++).
// A referenced shape keeps the pixel data's offset in the word after the header (*(int*)(shp + 1); the views' 0x10
// member), which is not part of SHAPE.
struct SHAPE {
    unsigned int type : 8;          // 0x0 bits 0..7 [O]; [U] the pixel format (SHAPE_depth switches on it)
    int next : 24;                  // 0x0 bits 8..31 [O] the offset of the next block (palette, comment, ...)
    short width;                    // 0x4 [O]; [U]
    short height;                   // 0x6 [O]; [U]
    short centerx;                  // 0x8 [O]
    short centery;                  // 0xA [O]
    int shapex : 12;                // 0xC bits 0..11 [O]
    unsigned int referenced : 1;    // 0xC bit 12 [O]; [U] 0x1000: the data is elsewhere (offset after the header)
    unsigned int swizzled : 1;      // 0xC bit 13 [O]; [U] 0x2000: SHAPE_getpixeloffset swizzles the address
    unsigned int transposed : 1;    // 0xC bit 14 [O]
    unsigned int reserved : 1;      // 0xC bit 15 [O]
    int shapey : 12;                // 0xC bits 16..27 [O]
    unsigned int mipmaps : 4;       // 0xC bits 28..31 [O]; [U] SHAPE_createat stores the level count
};

// A shape's pixel format (SHAPE::type, low 7 bits; bit 7 marks packed data; names ours). [R] SHAPE_depth's table
// shapetypetobpp gives 4, 8, 15, 24, 32 and 16 bits per pixel for types 1 .. 6; [U] cPS2GraphicsMan::AddTexture and
// SetNewTextureData give types 1 and 2 a palette (the next shape) and the PSMT4 / PSMT8 texel formats, type 3 the
// 16-bit and type 5 the 32-bit one.
// The other codes of the type byte, for images and for the blocks chained after them (names ours): [U] SHAPE_unpack
// decodes 0x60, 0x61 and 0x62 with undxtpack formats 1, 3 and 5 (DXT1 / DXT3 / DXT5) into 32 bpp; SHAPE_cluttype gives
// 0x20 for a 15- or 16-bit palette and 0x21 for a 32-bit one; SHAPE_longname returns the text of the 0x70 block;
// SHAPE_createat (ealib/realshape/creates) chains a 0x6F block for [O] its commentsize and a 0x69 block for its
// metalbinsize;
// SHAPE_size sizes a 0x7C block as a count at +4 and that many 8-byte entries (its meaning is unknown).
enum eSHAPEType {
    kSHAPE_PAL4 = 1, kSHAPE_PAL8 = 2, kSHAPE_RGB15 = 3, kSHAPE_RGB24 = 4, kSHAPE_RGB32 = 5, kSHAPE_RGB16 = 6,
    kSHAPE_CLUT16 = 0x20, kSHAPE_CLUT32 = 0x21,
    kSHAPE_DXT1 = 0x60, kSHAPE_DXT3 = 0x61, kSHAPE_DXT5 = 0x62,
    kSHAPE_BLOCK_METALBIN = 0x69, kSHAPE_BLOCK_COMMENT = 0x6F, kSHAPE_BLOCK_LONGNAME = 0x70,
    kSHAPE_BLOCK_ENTRY_TABLE = 0x7C
};

// The first two bytes of RefPack-packed data (names ours). [U] unpackz decodes data whose second byte is 0xFB and whose
// first is 0x10 or 0x90 (REF_decode); cPS2GraphicsMan::SetNewTextureData unpacks shape data that starts 0x10 0xFB.
enum { kREFPACK_TYPE = 0x10, kREFPACK_MAGIC = 0xFB };

CHECK_OFFSET(SHAPE, width, 0x4);
CHECK_OFFSET(SHAPE, height, 0x6);
CHECK_OFFSET(SHAPE, centerx, 0x8);
CHECK_OFFSET(SHAPE, centery, 0xA);
CHECK_SIZE(SHAPE, 0x10);

// SHAPEIMAGE (0x14, name ours): a SHAPE header the way retail's realgraph code reads it, followed by the word a
// referenced shape keeps after the header. Same layout as SHAPE up to 0xF, but retail tests the word at 0xC whole
// (masks 0x1000 / 0x2000, >> 28; SHAPE's bitfields compile to shift + mask instead), so the readers that do take this
// type. [U] SHAPE_getpixeloffset (flags & 0x2000), SHAPE_getpixeladr (flags & 0x1000 / 0x2000, dataoffset),
// SHAPE_size (flags & 0x1000, >> 28, >> 13), SHAPE_unpack (flags >> 28) in ealib/realshape/shpsubs; SHAPE_createat in
// ealib/realshape/creates (flags & 0x1000, dataoffset); cFont_downloadTexture (render/font: 0x1000, offset 0x10).
struct SHAPEIMAGE {
    unsigned int type : 8;          // 0x0 bits 0..7: SHAPE::type
    int next : 24;                  // 0x0 bits 8..31: SHAPE::next
    short width;                    // 0x4 SHAPE::width
    short height;                   // 0x6 SHAPE::height
    short centerx;                  // 0x8 SHAPE::centerx
    short centery;                  // 0xA SHAPE::centery
    int flags;                      // 0xC SHAPE's shapex .. mipmaps word: 0x1000 referenced, 0x2000 swizzled,
                                    //     bits 28..31 the mipmap count
    int dataoffset;                 // 0x10 a referenced shape's pixel data offset from the header (flag 0x1000);
                                    //      otherwise its first pixels
};

CHECK_OFFSET(SHAPEIMAGE, width, 0x4);
CHECK_OFFSET(SHAPEIMAGE, height, 0x6);
CHECK_OFFSET(SHAPEIMAGE, centerx, 0x8);
CHECK_OFFSET(SHAPEIMAGE, centery, 0xA);
CHECK_OFFSET(SHAPEIMAGE, flags, 0xC);
CHECK_OFFSET(SHAPEIMAGE, dataoffset, 0x10);
CHECK_SIZE(SHAPEIMAGE, 0x14);

// SHAPERGBA (0x4, name ours): one entry of a 32-bit shape palette (palette block type 0x21). [U] SHAPE_createat
// (ealib/realshape/creates) starts a new 32-bit palette as a grey ramp: entry i gets r = g = b = i, a = 0xFF.
struct SHAPERGBA {
    unsigned char r;                // 0x0 [U]
    unsigned char g;                // 0x1 [U]
    unsigned char b;                // 0x2 [U]
    unsigned char a;                // 0x3 [U] 0xFF
};

CHECK_OFFSET(SHAPERGBA, r, 0x0);
CHECK_OFFSET(SHAPERGBA, g, 0x1);
CHECK_OFFSET(SHAPERGBA, b, 0x2);
CHECK_OFFSET(SHAPERGBA, a, 0x3);
CHECK_SIZE(SHAPERGBA, 0x4);

struct SHAPETABLEENTRY {
    char id[4];                     // 0x0 [O] the entry's 4-character name (SHAPE_locatez looks entries up by name)
    int offset;                     // 0x4 [O]; [U] the shape's offset from the start of the file (read at 0x14 + 8 * i)
};

struct SHAPEFILE {
    char type[4];                   // 0x00 [O] the file tag
    int len;                        // 0x04 [O] the file length
    int num;                        // 0x08 [O]; [U] the entry count every walk loops to
    char creator[4];                // 0x0C [O] the creating tool's tag
    SHAPETABLEENTRY tbl[1];         // 0x10 [O] num entries; [U] tbl[i].offset at 0x14 + 8 * i
};

#ifdef __cplusplus
// [O] The file's shape @p i.
inline SHAPE* INLINESHAPE_pointer(void* file, int i)
{
    return (SHAPE*)((char*)file + ((SHAPEFILE*)file)->tbl[i].offset);
}
#endif

CHECK_OFFSET(SHAPETABLEENTRY, id, 0x0);
CHECK_OFFSET(SHAPETABLEENTRY, offset, 0x4);
CHECK_SIZE(SHAPETABLEENTRY, 0x8);
CHECK_OFFSET(SHAPEFILE, type, 0x00);
CHECK_OFFSET(SHAPEFILE, len, 0x04);
CHECK_OFFSET(SHAPEFILE, num, 0x08);
CHECK_OFFSET(SHAPEFILE, creator, 0x0C);
CHECK_OFFSET(SHAPEFILE, tbl, 0x10);
CHECK_SIZE(SHAPEFILE, 0x18);

// The next block of a shape's chain (its palette, comment, ...); 0: none.
static __inline__ SHAPE* SHAPE_next(SHAPE* shp)
{
    int off = shp->next;
    return off ? (SHAPE*)((char*)shp + off) : 0;
}

#define kSHAPE_PACKED 0x80          // SHAPE::type: what follows the header is RefPack's
#define kSHAPE_REFERENCED 0x1000    // SHAPEIMAGE::flags
#define kSHAPE_SWIZZLED 0x2000
#define kSHAPEMETALBIN_USED 0x10    // a metal bin block's height: its data counts

#ifdef __cplusplus
extern "C" {
#endif
// The library's memory (SHAPE_setmemcallbacks).
extern void* (*SHAPE_memalloc)(const char* name, int size, int flags);
extern void* (*SHAPE_memallocalign)(const char* name, int size, int unused, int align, int flags);
extern void (*SHAPE_memfree)(void* block);
void SHAPE_setmemcallbacks(void* (*memAlloc)(const char*, int, int),
                           void* (*memAllocAlign)(const char*, int, int, int, int),
                           void (*memFree)(void*));

// A shape file.
int SHAPE_count(const SHAPEFILE* file);
SHAPE* SHAPE_pointer(SHAPEFILE* file, unsigned int index);
char* SHAPE_name(const SHAPEFILE* file, unsigned int index, char* out); // the 4 characters, no end
SHAPE* SHAPE_locate(SHAPEFILE* file, const char* name);                 // 0: not there
SHAPE* SHAPE_locatez(SHAPEFILE* file, const char* name);

// A shape. bpc: bits a pixel, or 555, 1555, 8888.
SHAPE* SHAPE_create(unsigned int w, int height, int bpp, int clutbpp, int mipmaplevels, int memtype, int commentsize,
                    int metalbinsize);
void SHAPE_createat(SHAPE* shp, int w, int height, int bpp, int clutbpp, int mipmaplevels, int commentsize,
                    int metalbinsize);
int SHAPE_createsize(int w, int height, int bpc, int clutbpp, int mipmaplevels, int commentsize, int metalbinsize);
int SHAPE_imagesize(int w, int height, int bpc, int mipmaplevels);
void SHAPE_destroy(SHAPE* shp);
SHAPE* SHAPE_clone(SHAPE* shp);
SHAPE* SHAPE_unpack(SHAPE* shp);            // a copy, whether it was packed or not
int SHAPE_clonesize(SHAPE* shp);
void SHAPE_cloneat(void* dst, SHAPE* src);
int SHAPE_size(SHAPE* shp);                 // of this block alone
int SHAPE_size1(int type, int width, int height, unsigned int mipmaps, int swizzled);
int SHAPE_depth(const SHAPE* shp);          // bits a pixel
int SHAPE_depth1(int type);
char* SHAPE_longname(SHAPE* shp);
void* SHAPE_getMetalBinData(SHAPE* shp);
int SHAPE_getpixeloffset(SHAPEIMAGE* shp, int x, int y, int mipmap); // in bits
char* SHAPE_getpixeladr(SHAPEIMAGE* shp, int x, int y, int mipmap);

extern unsigned char shapetypetobpp[128];
int SHAPE_type(int bpc);
int SHAPE_cluttype(int bpp);
int SHAPE_isclut(int type);
int SHAPE_bpctobpp(int bpc);
int GetNumberOfColours(int bpp);

// Where a texel is in a PS2 texture, in bits.
int GetSwizzledPixelOffset(int texelX, int texelY, int width, int height, int bpp);
int Pixel4Offset(int x, int y, int w);
int Pixel8Offset(int x, int y, int w);
int Pixel16Offset(int x, int y, int w);
int Pixel32Offset(int texelX, int texelY, int width);

// DXT.
void undxtpack(void* packed, char* out, int w, int height, int dxttype);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
// The shape of that name in a loaded shape file: SHAPE_locatez gives 0 if there is none.
extern "C" SHAPE* SHAPE_locatez(const void* file, const char* name);
extern "C" SHAPE* SHAPE_locate(const void* file, const char* name);
#endif

#endif /* EALIB_SHAPE_H */
