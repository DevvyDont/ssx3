#include "vtable.h"
#include "common.h"
#include "ealib/shape.h"
#include "ai/player.h"
#include "ealib/rcmpbase.h"
#include "ealib/avsubtitle.h"
#include "ealib/ps2sonycodec.h"
#include "ealib/filesys.h"
#include "ealib/mem.h"
#include "ealib/mpeg2.h"
#include "sce/libmpeg.h"
#if !RETAIL_VTABLES
#include "placementnew.h"
#endif

#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int value, int size);
extern "C" PS2_SONY_CODEC_INTERNAL* RCMP_createSonyCodec();
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
inline void RCMP_AV_SUBTITLE::operator delete[](void* p) { RCMP_rcmp_sys.FreeMemFunc(p); }
#endif

#if !RETAIL_VTABLES
// Host build: the out-of-line RCMP::CODEC and RCMP::RCMP_SYSTEM destructors that seg/seg_32F020.c (a C unit) keeps
// under their retail names (RCMP_CODEC__CODEC, RCMP_RCMP_SYSTEM__RCMP_SYSTEM) run the classes' own destructors here.
extern "C" void RCMP_CODEC_destroy(RCMP_CODEC* codec, int dtorFlags)
{
    codec->RCMP::CODEC::~CODEC();
    if (dtorFlags & 1) {
        RCMP::CODEC::operator delete(codec);
    }
}

extern "C" void RCMP_RCMP_SYSTEM_destroy(RCMP_RCMP_SYSTEM* rcmpSystem, int dtorFlags)
{
    rcmpSystem->RCMP::RCMP_SYSTEM::~RCMP_SYSTEM();
    if (dtorFlags & 1) {
        ::operator delete(rcmpSystem);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", PS2_SONY_FRAME_PS2_SONY_FRAME);
#ifdef SKIP_ASM
static inline char* PS2_SONY_FRAME_PS2_SONY_FRAME_data(char* p)
{
    if (*(int*)(p + 0xC) & 0x1000) {
        return p + *(int*)(p + 0x10);
    }
    return p + 0x10;
}

/**
 * Constructs a 20-byte video frame with a cleared 32-bit SHAPE of the given size.
 *
 * Sets the frame type (+0x0) to 2, the list links (+0x8, +0xC) to 3 and the reference count (+0x10) to 0, creates the
 * image with SHAPE_create(w, h, 32 bpp, ..., memory type RCMP_rcmp_sys.m_DefaultMemDir, ..., 0xF0) at +0x4, writes "240" into bytes 4..6
 * of the header SHAPE_getMetalBinData returns, zeroes the pixels ((w/16) * (h/16) macroblocks of 1 KB) and sets the type byte
 * to 5. Called by the Sony codec's Init (PS2_SONY_CODEC_INTERNAL::Init) and PS2_SONY_CODEC_INTERNAL_CreateFrame.
 *
 * @param w  width in pixels
 * @param height  height in pixels
 * @return self
 */
extern "C" PS2_SONY_FRAME* PS2_SONY_FRAME_PS2_SONY_FRAME(PS2_SONY_FRAME* self, unsigned int w, int height)
{
    self->m_FrameType = 2;
    self->Next = (RCON_DLNode*)3;
    self->Prev = (RCON_DLNode*)3;
    self->mReferenceCount = 0;
    char* img = (char*)SHAPE_create(w, height, 0x20, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir, 0, 0xF0);
    self->m_Shp = (SHAPE*)img;
    char* hdr = (char*)SHAPE_getMetalBinData((int*)img);
    hdr[4] = 50;
    hdr[5] = 52;
    hdr[6] = 0x30;
    unsigned int size = ((w >> 4) * height >> 4) << 10;
    MEM_fill(PS2_SONY_FRAME_PS2_SONY_FRAME_data((char*)self->m_Shp), 0, size);
    *(char*)self->m_Shp = 5;
    return self;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", PS2_SONY_FRAME__PS2_SONY_FRAME);
#ifdef SKIP_ASM
/**
 * Destroys a video frame and its SHAPE.
 *
 * Frees the image (+0x4) with SHAPE_destroy, marks the list links (+0x8, +0xC) with 7 and frees the frame (RCMP_rcmp_sys.FreeMemFunc)
 * when flags bit 0 is set. Called by the Sony codec's destructor ~PS2_SONY_CODEC_INTERNAL.
 *
 * @param flags  bit 0 frees the frame itself
 */
extern "C" void PS2_SONY_FRAME__PS2_SONY_FRAME(PS2_SONY_FRAME* self, int flags)
{
    if (self->m_Shp != 0) {
        SHAPE_destroy(self->m_Shp);
        self->m_Shp = 0;
    }
    self->Next = (RCON_DLNode*)7;
    self->Prev = (RCON_DLNode*)7;
    if (flags & 1) {
        RCMP_rcmp_sys.FreeMemFunc(self);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", __23PS2_SONY_CODEC_INTERNAL);
#ifdef SKIP_ASM
// RCON::DLList's constructor as retail inlines it: the head node's links are first marked 3 (DLNode's constructor),
// then pointed at the head itself, twice.
static inline void wsListInit(RCON_DLList* list)
{
    RCON_DLNode* h = &list->HeadNode;
    h->Next = (RCON_DLNode*)3;
    h->Prev = (RCON_DLNode*)3;
    h->Next = h;
    h->Prev = h;
    h->Next = h;
    h->Prev = h;
}

/**
 * Constructs the Sony MPEG codec object with empty frame lists.
 *
 * Makes the used (mUsedFrames) and free (mFreeFrames) frame lists empty and clears the work area (mpWorkBuffer) and
 * the chunk buffer (mpChunkBuffer). RCMP_createSonyCodec creates it.
 *
 * The Sony codec object is 0x80 bytes: +0x0 vptr, +0x4 state, +0x8/+0xC coded width/height, +0x10 current frame number,
 * +0x14 chunks fed, +0x18 used frames, +0x20 free frames, +0x28 the DECODER, +0x2C MPEG work area, +0x30 the 0x48-byte
 * MPEG decoder state, +0x78 chunk buffer, +0x7C its uncached alias.
 *
 * @return self
 */
PS2_SONY_CODEC_INTERNAL::PS2_SONY_CODEC_INTERNAL()
{
    wsListInit(&mUsedFrames);
    wsListInit(&mFreeFrames);
    mpWorkBuffer = 0;
    mpChunkBuffer = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", _$_23PS2_SONY_CODEC_INTERNAL);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

// RCON::DLList inlines, as retail has them: empty (the head points at itself), front, and the destroyed head (both
// links 7).
static inline int wsEmpty_09A0(RCON_DLList* list) { return list->HeadNode.Next == &list->HeadNode; }
static inline void wsKill_09A0(RCON_DLList* list)
{
    list->HeadNode.Next = (RCON_DLNode*)7;
    list->HeadNode.Prev = (RCON_DLNode*)7;
}

// Unlinks a frame's node (RCON::DLNode::Remove marks the links 0xB) and destroys the frame, whose node sits at +0x8.
static inline void wsUnlink_09A0(RCON_DLNode* n)
{
    // the frame class has no struct (see ealib/ps2sonycodec.h); its DLNode is at +0x8
    void* obj = n ? (char*)n - 8 : 0;
    RCON_DLNode* next = n->Next;
    RCON_DLNode* prev = n->Prev;
    prev->Next = next;
    next->Prev = prev;
    n->Prev = (RCON_DLNode*)0xB;
    n->Next = (RCON_DLNode*)0xB;
    if (obj) PS2_SONY_FRAME__PS2_SONY_FRAME((PS2_SONY_FRAME*)obj, 3);
}

/**
 * Destroys the Sony MPEG codec object: buffers, frames and lists.
 *
 * Frees the work area (mpWorkBuffer) and chunk buffer (mpChunkBuffer), unlinks and destroys every frame on the used
 * (mUsedFrames) and free (mFreeFrames) lists with PS2_SONY_FRAME__PS2_SONY_FRAME and marks the list heads with 7; the
 * inline ~RCMP::CODEC follows. Slot 1 of PS2_SONY_CODEC_INTERNAL_vtbl.
 */
PS2_SONY_CODEC_INTERNAL::~PS2_SONY_CODEC_INTERNAL()
{
    if (mpWorkBuffer != 0) {
        RCMP_rcmp_sys.FreeMemFunc(mpWorkBuffer);
        mpWorkBuffer = 0;
    }
    if (mpChunkBuffer != 0) {
        RCMP_rcmp_sys.FreeMemFunc(mpChunkBuffer);
        mpChunkBuffer = 0;
    }
    while (!wsEmpty_09A0(&mUsedFrames)) wsUnlink_09A0(mUsedFrames.HeadNode.Next);
    while (!wsEmpty_09A0(&mFreeFrames)) wsUnlink_09A0(mFreeFrames.HeadNode.Next);
    wsKill_09A0(&mFreeFrames);
    wsKill_09A0(&mUsedFrames);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", RCMP_mpegNoDataCallback);
#ifdef SKIP_ASM
extern "C" void feedChunk__23PS2_SONY_CODEC_INTERNALPvT1(PS2_SONY_CODEC_INTERNAL* source, void* consumer, void* callbackArg);

/**
 * Feeds the MPEG decoder more input when it runs out (decoder callback).
 *
 * Registered by PS2_SONY_CODEC_INTERNAL::Init through sceMpegAddCallback with type 1; calls PS2_SONY_CODEC_INTERNAL::feedChunk(codec, decoder state,
 * callbackArg).
 *
 * @param callbackArg  the callback's second argument (passed on unused)
 * @param source  the Sony codec object (callback data)
 * @return 1
 */
extern "C" int RCMP_mpegNoDataCallback(void* self, void* callbackArg, PS2_SONY_CODEC_INTERNAL* source)
{
    source->feedChunk(self, callbackArg);
    return 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", feedChunk__23PS2_SONY_CODEC_INTERNALPvT1);
#ifdef SKIP_ASM
/**
 * Copies the next input CHUNK into the codec's chunk buffer and hands it to the MPEG decoder.
 *
 * Gets a CHUNK from the DECODER (+0x28) with RCMP::DECODER::GetChunk. With data it copies size - 8 bytes into the uncached buffer
 * (+0x7C) and zero-pads to the 16-byte-rounded size plus 16; without data it writes four 0xB7010000 words (MPEG
 * sequence end codes) so the decoder stops. It releases the CHUNK (RCMP::DECODER::ReleaseChunk), counts it (+0x14) and passes the
 * buffer (+0x78) and size to sceMpegAddBs.
 *
 * @param consumer  the MPEG decoder state passed to sceMpegAddBs
 * @param callbackArg  the callback argument (unused)
 */
void PS2_SONY_CODEC_INTERNAL::feedChunk(void* consumer, void* callbackArg)
{
    void* data = 0;
    RCMP_CHUNK* blk = mpDecoder->GetChunk();
    if (blk != 0) {
        data = blk->m_DataToDecode;
    }
    int total;
    int i;
    if (data != 0) {
        i = blk->m_DataToDecodeSize;
        total = (i + 7) & ~0xF;
        i -= 8;
        MEM_copy(mpChunkBufferUncached, data, i);
        for (; i < total + 0x10; i += 4) {
            *(int*)(mpChunkBufferUncached + i) = 0;
        }
    } else {
        total = 0x10;
        for (i = 0; i < 0x10; i += 4) {
            *(int*)(mpChunkBufferUncached + i) = 0xB7010000;
        }
    }
    if (blk != 0) {
        mpDecoder->ReleaseChunk(blk);
    }
    mChunksFed++;
    sceMpegAddBs(consumer, mpChunkBuffer, total);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", Init__23PS2_SONY_CODEC_INTERNALPQ24RCMP7DECODERP10RCMP_CHUNK);
#ifdef SKIP_ASM
// mpeg2decode: struct layer_data *ld (current layer), outside small data like the other MPEG globals
struct layer_data;
extern layer_data* ld __asm__("mpeg2_ld") __attribute__((section(".bss")));
// MPEG decoder globals: plain scalars outside small data (the original TU kept them out of $gp)
#define BSS_B0C58 __attribute__((section(".bss")))
extern int mpeg2_horizontal_size_s __asm__("mpeg2_horizontal_size") BSS_B0C58;
extern int mpeg2_vertical_size_s __asm__("mpeg2_vertical_size") BSS_B0C58;
extern int mpeg2_mb_width_s __asm__("mpeg2_mb_width") BSS_B0C58;
extern int mpeg2_mb_height_s __asm__("mpeg2_mb_height") BSS_B0C58;
extern int mpeg2_progressive_sequence_s __asm__("mpeg2_progressive_sequence") BSS_B0C58;
extern int mpeg2_matrix_coefficients_s __asm__("mpeg2_matrix_coefficients") BSS_B0C58;
extern int mpeg2_picture_structure_s __asm__("mpeg2_picture_structure") BSS_B0C58;
extern int mpeg2_frame_pred_frame_dct_s __asm__("mpeg2_frame_pred_frame_dct") BSS_B0C58;
extern int mpeg2_progressive_frame_s __asm__("mpeg2_progressive_frame") BSS_B0C58;
extern int Coded_Picture_Width_s __asm__("Coded_Picture_Width") BSS_B0C58;
extern int Coded_Picture_Height_s __asm__("Coded_Picture_Height") BSS_B0C58;
extern int Chroma_Width_s __asm__("Chroma_Width") BSS_B0C58;
extern int Chroma_Height_s __asm__("Chroma_Height") BSS_B0C58;


/**
 * Initialises the Sony MPEG codec from the first chunk: reads the headers, sizes and allocates frames.
 *
 * Stores the DECODER (+0x28), clears the counters, frees old buffers, sets the state to 1 and reads the stream headers
 * from the chunk's data (Initialize_Buffer, Get_Hdr) with ld pointing at the base layer mpeg2_base. For MPEG-1
 * streams (base +0x420 clear) it presets the MPEG-2 picture globals to progressive frame values. It computes the
 * macroblock counts and coded sizes (mpeg2_mb_width/mpeg2_mb_height, Coded_Picture_Width/Coded_Picture_Height, chroma halves) into +0x8 and +0xC.
 *
 * It allocates as many frames as the DECODER's frame count (+0x10) with PS2_SONY_FRAME_PS2_SONY_FRAME onto the free list (+0x20), an
 * "RCMP::mpegbuff" work area of w * h * 9 / 2 + 5996 bytes (+0x2C) and a 0x32000-byte "RCMP::chunkbuff" (+0x78,
 * uncached alias at +0x7C), both with flag 0x400, then sets the MPEG decoder up with sceMpegInit, sceMpegCreate and
 * registers RCMP_mpegNoDataCallback with sceMpegAddCallback. Slot 2 of PS2_SONY_CODEC_INTERNAL_vtbl.
 *
 * @param decoder  the DECODER
 * @param firstChunk  the first CHUNK
 * @return RCMP::USEABLE
 */
RCMP::DETECTED_USABILITY_ENUM PS2_SONY_CODEC_INTERNAL::Init(RCMP_DECODER* decoder, RCMP_CHUNK* firstChunk)
{
    mpDecoder = decoder;
    mCurrentFrameNumber = 0;
    mChunksFed = 0;
    if (mpWorkBuffer != 0) {
        RCMP_rcmp_sys.FreeMemFunc(mpWorkBuffer);
        mpWorkBuffer = 0;
    }
    if (mpChunkBuffer != 0) {
        RCMP_rcmp_sys.FreeMemFunc(mpChunkBuffer);
        mpChunkBuffer = 0;
    }
    unk_04 = 1;
    void* data = firstChunk->m_DataToDecode;
    ld = &mpeg2_base;
    Initialize_Buffer(data);
    Get_Hdr();
    int mode = mpeg2_base.MPEG2_Flag;
    if (mode == 0) {
        mpeg2_progressive_sequence_s = 1;
        mpeg2_progressive_frame_s = 1;
        mpeg2_picture_structure_s = 3;
        mpeg2_frame_pred_frame_dct_s = 1;
        mpeg2_matrix_coefficients_s = 5;
    }
    mpeg2_mb_width_s = (mpeg2_horizontal_size_s + 15) / 16;
    mpeg2_mb_height_s = (mode != 0 && mpeg2_progressive_sequence_s == 0) ? (mpeg2_vertical_size_s + 31) / 32 * 2 : (mpeg2_vertical_size_s + 15) / 16;
    int w = mpeg2_mb_width_s * 16;
    Coded_Picture_Width_s = w;
    mWidth = w;
    int codedHeight = mpeg2_mb_height_s * 16;
    Coded_Picture_Height_s = codedHeight;
    mHeight = codedHeight;
    Chroma_Width_s = w >> 1;
    Chroma_Height_s = codedHeight >> 1;
    int n = mpDecoder->m_IData.m_MaxFramesOutstanding;
    for (int i = 0; i < n; i++) {
        int cw = mWidth;
        int ch = mHeight;
        PS2_SONY_FRAME* newFrame = PS2_SONY_FRAME_PS2_SONY_FRAME(
            (PS2_SONY_FRAME*)RCMP_rcmp_sys.AllocMemFunc("", sizeof(PS2_SONY_FRAME), 0, 0,
                                                         RCMP_rcmp_sys.m_DefaultMemDir),
            cw, ch);
        mFreeFrames.AddHead(newFrame);
    }
    mpWorkBuffer = RCMP_rcmp_sys.AllocMemFunc("RCMP::mpegbuff", mWidth * mHeight * 9 / 2 + 5996,
                                                    0, 0, RCMP_rcmp_sys.m_DefaultMemDir | 0x400);
    mpChunkBuffer = RCMP_rcmp_sys.AllocMemFunc("RCMP::chunkbuff", 0x32000, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir | 0x400);
    // ORIGINAL-PTR: the chunk buffer is written through the EE's uncached-accelerated segment (address & 0x0FFFFFFF |
    // 0x30000000, a hardware address alias as the Sony SDK's UNCACHED() is for 0x20000000)
    mpChunkBufferUncached = (char*)(((unsigned int)mpChunkBuffer & 0x0FFFFFFF) | 0x30000000);
    sceMpegInit();
    sceMpegCreate(mMpeg, mpWorkBuffer, mWidth * mHeight * 9 / 2 + 5996);
    sceMpegAddCallback(mMpeg, 1, (void*)RCMP_mpegNoDataCallback, this);
    return RCMP::USEABLE;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", GetCurrentFrameNumber__23PS2_SONY_CODEC_INTERNAL);
#ifdef SKIP_ASM
/**
 * Returns the Sony codec's current frame number (+0x10).
 *
 * Slot 4 of PS2_SONY_CODEC_INTERNAL_vtbl; PS2_SONY_CODEC_INTERNAL::DecodeFrame increments the counter for every decoded picture.
 *
 * @return the number of pictures decoded since Init
 */
unsigned int PS2_SONY_CODEC_INTERNAL::GetCurrentFrameNumber()
{
    return mCurrentFrameNumber;
}
#endif

// padded past the 8-byte gp-relative threshold so the compiler emits
// absolute lui/lo addressing like the target, instead of assuming small data
struct sD_00509508 { float value; int pad[2]; };
extern sD_00509508 frame_rate;

//100%
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", GetFrameRate__23PS2_SONY_CODEC_INTERNAL);
#ifdef SKIP_ASM
/**
 * Returns the frame rate the last MPEG sequence extension set (frame_rate).
 *
 * Slot 5 of PS2_SONY_CODEC_INTERNAL_vtbl. The value is global, not per codec object, and only the sequence-extension parser sequence_extension
 * writes it, so an MPEG-1 stream keeps whatever was there before.
 *
 * @return frames per second
 */
float PS2_SONY_CODEC_INTERNAL::GetFrameRate()
{
    return frame_rate.value;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", DecodeFrame__23PS2_SONY_CODEC_INTERNAL);
#ifdef SKIP_ASM
extern "C" PS2_SONY_FRAME* takeFreeFrame__23PS2_SONY_CODEC_INTERNAL(PS2_SONY_CODEC_INTERNAL* self);

/**
 * Decodes the next picture into a free frame and returns it.
 *
 * Takes a frame from the free list (PS2_SONY_CODEC_INTERNAL::takeFreeFrame), finds its SHAPE pixel data (after the 16-byte header, or at the
 * header's dataoffset when flag 0x1000 is set), has the MPEG decoder (mMpeg) write the picture there with
 * sceMpegGetPicture for (width/16) * (height/16) macroblocks, and increments the frame number (mCurrentFrameNumber).
 * Likely bug: it does not check for an empty free list before reading the frame. Called by
 * PS2_SONY_CODEC_INTERNAL::GetFrame.
 *
 * @return the decoded frame
 */
PS2_SONY_FRAME* PS2_SONY_CODEC_INTERNAL::DecodeFrame()
{
    PS2_SONY_FRAME* frame = this->takeFreeFrame();
    // the frame's SHAPE, read as SHAPEIMAGE (same layout; retail tests the 0xC word whole)
    SHAPEIMAGE* shp = (SHAPEIMAGE*)frame->m_Shp;
    char* data;
    if (shp->flags & 0x1000) {
        // ORIGINAL-PTR: a referenced SHAPE's pixel data lies dataoffset bytes from its header
        data = (char*)shp + shp->dataoffset;
    } else {
        data = (char*)&shp->dataoffset;
    }
    sceMpegGetPicture(mMpeg, data, mWidth / 16 * mHeight / 16);
    mCurrentFrameNumber += 1;
    return frame;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", GetFrame__23PS2_SONY_CODEC_INTERNALUi);
#ifdef SKIP_ASM
/**
 * Decodes pictures until the frame number reaches the goal and returns the last one.
 *
 * Each pass first releases the previously decoded frame (the virtual ReleaseFrame), stops with 0 when sceMpegIsEnd
 * reports the MPEG decoder (+0x30) finished, and decodes with PS2_SONY_CODEC_INTERNAL::DecodeFrame. Slot 3 of PS2_SONY_CODEC_INTERNAL_vtbl.
 *
 * @param goalFrame  the goal frame number
 * @return the frame for the goal, or 0 at the end of the stream
 */
RCMP_FRAME* PS2_SONY_CODEC_INTERNAL::GetFrame(unsigned int goalFrame)
{
    RCMP_FRAME* item = 0;
    do {
        if (item != 0) {
            ReleaseFrame(item);
        }
        if (sceMpegIsEnd((int*)mMpeg) != 0) {
            return 0;
        }
        item = DecodeFrame();
    } while (mCurrentFrameNumber < goalFrame);
    return item;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", takeFreeFrame__23PS2_SONY_CODEC_INTERNAL);
#ifdef SKIP_ASM
/**
 * Moves the first frame of the codec's free list to its used list and returns it.
 *
 * Sets the frame's reference count (+0x10) to 1. Called by PS2_SONY_CODEC_INTERNAL::DecodeFrame.
 *
 * @return the frame, or 0 when the free list (+0x20) is empty
 */
PS2_SONY_FRAME* PS2_SONY_CODEC_INTERNAL::takeFreeFrame()
{
    RCON_DLNode* n = mFreeFrames.HeadNode.Next;
    if (n != &mFreeFrames.HeadNode) {
        PS2_SONY_FRAME* item;
        n->Remove();
        item = static_cast<PS2_SONY_FRAME*>(n);
        mUsedFrames.AddTail(item);
        item->mReferenceCount = 1;
        return item;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", ReleaseFrame__23PS2_SONY_CODEC_INTERNALP10RCMP_FRAME);
#ifdef SKIP_ASM
/**
 * Drops one reference to a frame; at zero moves it from the used list back to the free list.
 *
 * Slot 6 of PS2_SONY_CODEC_INTERNAL_vtbl, reached through DECODER forwarder RCMP::DECODER::ReleaseFrame and from PS2_SONY_CODEC_INTERNAL::GetFrame.
 *
 * @param frame  the frame (one of this codec's PS2_SONY_FRAMEs)
 */
void PS2_SONY_CODEC_INTERNAL::ReleaseFrame(RCMP_FRAME* frame)
{
    PS2_SONY_FRAME* item = static_cast<PS2_SONY_FRAME*>(frame);
    if (--item->mReferenceCount > 0) {
        return;
    }
    item->Remove();
    mFreeFrames.AddTail(item);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", RCMP_createSonyCodec);
#ifdef SKIP_ASM
/**
 * Allocates and constructs a Sony MPEG codec object (0x80 bytes).
 *
 * `new` allocates through RCMP::CODEC's operator new (RCMP_rcmp_sys, empty tag). RCMP_AV_PLAYER::getVideoChunk offers
 * the result to the DECODER with RCMP_DECODER::ChooseCodec.
 *
 * @return the new codec
 */
extern "C" PS2_SONY_CODEC_INTERNAL* RCMP_createSonyCodec(void)
{
    return new PS2_SONY_CODEC_INTERNAL;
}
#endif
