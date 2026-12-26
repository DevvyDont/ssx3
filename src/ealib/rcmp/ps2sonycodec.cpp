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

// Matched in part in candidtheartist's (github.com/candidtheartist/ssx3) fork.

#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int value, int size);
extern "C" PS2_SONY_CODEC_INTERNAL* RCMP_createSonyCodec();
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

// Constructs a 20-byte video frame with a cleared 32-bit SHAPE of the given size.
extern "C" PS2_SONY_FRAME* PS2_SONY_FRAME_PS2_SONY_FRAME(PS2_SONY_FRAME* self, unsigned int w, int height)
{
    self->m_FrameType = 2;
    self->Next = (RCON_DLNode*)3;
    self->Prev = (RCON_DLNode*)3;
    self->mReferenceCount = 0;
    SHAPE* img = SHAPE_create(w, height, 0x20, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir, 0, 0xF0);
    self->m_Shp = img;
    char* hdr = (char*)SHAPE_getMetalBinData(img);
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
// Destroys a video frame and its SHAPE.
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
static inline void initList(RCON_DLList* list)
{
    RCON_DLNode* h = &list->HeadNode;
    h->Next = (RCON_DLNode*)3;
    h->Prev = (RCON_DLNode*)3;
    h->Next = h;
    h->Prev = h;
    h->Next = h;
    h->Prev = h;
}

// Constructs the Sony MPEG codec object with empty frame lists.
PS2_SONY_CODEC_INTERNAL::PS2_SONY_CODEC_INTERNAL()
{
    initList(&mUsedFrames);
    initList(&mFreeFrames);
    mpWorkBuffer = 0;
    mpChunkBuffer = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", _$_23PS2_SONY_CODEC_INTERNAL);
#ifdef SKIP_ASM
// RCON::DLList inlines, as retail has them: empty (the head points at itself), front, and the destroyed head (both
// links 7).
static inline int isEmpty(RCON_DLList* list) { return list->HeadNode.Next == &list->HeadNode; }
static inline void markDead(RCON_DLList* list)
{
    list->HeadNode.Next = (RCON_DLNode*)7;
    list->HeadNode.Prev = (RCON_DLNode*)7;
}

// Unlinks a frame's node (RCON::DLNode::Remove marks the links 0xB) and destroys the frame, whose node sits at +0x8.
static inline void unlinkAndDestroy(RCON_DLNode* n)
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

// Destroys the Sony MPEG codec object: buffers, frames and lists.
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
    while (!isEmpty(&mUsedFrames)) unlinkAndDestroy(mUsedFrames.HeadNode.Next);
    while (!isEmpty(&mFreeFrames)) unlinkAndDestroy(mFreeFrames.HeadNode.Next);
    markDead(&mFreeFrames);
    markDead(&mUsedFrames);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", RCMP_mpegNoDataCallback);
#ifdef SKIP_ASM
extern "C" void feedChunk__23PS2_SONY_CODEC_INTERNALPvT1(PS2_SONY_CODEC_INTERNAL* source, void* consumer,
                                                         void* callbackArg);

// Feeds the MPEG decoder more input when it runs out (decoder callback).
extern "C" int RCMP_mpegNoDataCallback(void* self, void* callbackArg, PS2_SONY_CODEC_INTERNAL* source)
{
    source->feedChunk(self, callbackArg);
    return 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", feedChunk__23PS2_SONY_CODEC_INTERNALPvT1);
#ifdef SKIP_ASM
// Copies the next input CHUNK into the codec's chunk buffer and hands it to the MPEG decoder.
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
// Initialises the Sony MPEG codec from the first chunk: reads the headers, sizes and allocates frames.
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
    mpeg2_ld = &mpeg2_base;
    Initialize_Buffer(data);
    Get_Hdr();
    int mode = mpeg2_base.MPEG2_Flag;
    if (mode == 0) {
        mpeg2_progressive_sequence = 1;
        mpeg2_progressive_frame = 1;
        mpeg2_picture_structure = 3;
        mpeg2_frame_pred_frame_dct = 1;
        mpeg2_matrix_coefficients = 5;
    }
    mpeg2_mb_width = (mpeg2_horizontal_size + 15) / 16;
    mpeg2_mb_height = (mode != 0 && mpeg2_progressive_sequence == 0) ? (mpeg2_vertical_size + 31) / 32 * 2
            : (mpeg2_vertical_size + 15) / 16;
    int w = mpeg2_mb_width * 16;
    Coded_Picture_Width = w;
    mWidth = w;
    int codedHeight = mpeg2_mb_height * 16;
    Coded_Picture_Height = codedHeight;
    mHeight = codedHeight;
    Chroma_Width = w >> 1;
    Chroma_Height = codedHeight >> 1;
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
// Returns the Sony codec's current frame number.
unsigned int PS2_SONY_CODEC_INTERNAL::GetCurrentFrameNumber()
{
    return mCurrentFrameNumber;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", GetFrameRate__23PS2_SONY_CODEC_INTERNAL);
#ifdef SKIP_ASM
// Returns the frame rate the last MPEG sequence extension set (frame_rate).
float PS2_SONY_CODEC_INTERNAL::GetFrameRate()
{
    return frame_rate;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/ps2sonycodec", DecodeFrame__23PS2_SONY_CODEC_INTERNAL);
#ifdef SKIP_ASM
extern "C" PS2_SONY_FRAME* takeFreeFrame__23PS2_SONY_CODEC_INTERNAL(PS2_SONY_CODEC_INTERNAL* self);

// Decodes the next picture into a free frame and returns it. EA's slip: it does not check for an empty free list
// before reading the frame.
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
// Decodes pictures until the frame number reaches the goal and returns the last one.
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
// Moves the first frame of the codec's free list to its used list and returns it.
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
// Drops one reference to a frame; at zero moves it from the used list back to the free list.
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
// Allocates and constructs a Sony MPEG codec object (0x80 bytes). `new` allocates through RCMP::CODEC's operator new
// (RCMP_rcmp_sys, empty tag).
extern "C" PS2_SONY_CODEC_INTERNAL* RCMP_createSonyCodec(void)
{
    return new PS2_SONY_CODEC_INTERNAL;
}
#endif
