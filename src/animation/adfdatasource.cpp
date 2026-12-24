#include "common.h"
#include "vu0.h"
#include "vtable.h"
#include "animation/adfdatasource.h"
#include "render/ps2graphicsman.h"
#include "replay/bxreplayframe.h"
#include "bx/memory.h"

#ifdef SKIP_ASM
#ifdef HOST
extern "C" void cAdfDataSource_getFramePartData(void* bank, float* out, void* layer, int channel, int first,
                                                int64_t count);
#else
extern "C" void cAdfDataSource_getFramePartData(void* bank, float* out, void* layer, int channel, int first, int count);
#endif /* HOST */
#endif

//100%
INCLUDE_ASM("animation/adfdatasource", cAdfDataSource_cAdfDataSource1);
#ifdef SKIP_ASM
/**
 * Constructs an animation data source over @p data that is already in memory.
 *
 * Clears Data (the loaded file that ~cAdfDataSource frees, so the caller keeps ownership of @p data) and populates the
 * source from @p data (populateFromData). scripter/scanimmgr uses it for banks it has loaded.
 *
 * @param data  the animation file data
 */
cAdfDataSource::cAdfDataSource(tAdfArchive* data)
{
    Data = 0;
    populateFromData(data);
}
#endif

//100%
INCLUDE_ASM("animation/adfdatasource", cAdfDataSource_cAdfDataSource);
#ifdef SKIP_ASM
extern "C" char* FILE_loadpack(const char* src, int flags);

/**
 * Constructs an animation data source by loading file @p src.
 *
 * Loads the file with FILE_loadpack(@p src, 0), keeps the buffer in Data (freed by ~cAdfDataSource) and populates
 * the source from it (populateFromData). ai/ai and fe/fereal create their animation banks with it.
 *
 * @param src  the file name of the animation bank
 */
cAdfDataSource::cAdfDataSource(const char* src)
{
    char* data = FILE_loadpack(src, 0);
    Data = data;
    populateFromData((tAdfArchive*)data);
}
#endif

//100%
INCLUDE_ASM("animation/adfdatasource", cAdfDataSource_populateFromData);
#ifdef SKIP_ASM
/**
 * Points an animation data source at the sections of a loaded animation archive.
 *
 * Stores @p data (+0x4) and its section pointers: data + 0x10 (+0x8), and data plus the offsets in header words +0x4,
 * +0x8 and +0xC (+0xC, +0x10, +0x14). The release build drops On Tour's cookie and header checks.
 *
 * @param data  the loaded animation archive
 */
void cAdfDataSource::populateFromData(tAdfArchive* data)
{
    // ORIGINAL-PTR: a file blob: the loaded archive's header is followed by the animation headers and holds the byte
    // offsets of its other sections
    Archive = data;
    Anims = (tAdfAnimHeader*)(data + 1);
    Chunks = (tAdfAnimChunk*)((char*)data + data->mAnimChunkOffset);
    Tags = (tAdfTag*)((char*)data + data->mTagOffset);
    ChannelData = (unsigned char*)((char*)data + data->mChannelOffset);
}
#endif

//100%
INCLUDE_ASM("animation/adfdatasource", _$_14cAdfDataSource);
#ifdef SKIP_ASM
/**
 * Destroys an animation data source: frees its loaded file buffer (the first word) when there is one.
 *
 * Frees the object with operator_delete when bit 0 of g++'s delete flag is set; callers pass 3.
 */
cAdfDataSource::~cAdfDataSource()
{
    void* data = *(void**)this;
    if (data != 0)
    {
        cMemMan_free(data);
    }
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cAdfDataSource__cAdfDataSource(cAdfDataSource* self, int flags) __asm__("_$_14cAdfDataSource");
extern "C" void cAdfDataSource__cAdfDataSource(cAdfDataSource* self, int flags)
{
    self->cAdfDataSource::~cAdfDataSource();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("animation/adfdatasource", cAdfDataSource_getFramePartData);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sSeqAM {
    char pad_0x0[0x4];
    int base;                       // 0x4
    char pad_0x8[0x2];
    unsigned short a;               // 0xA
    unsigned short n;               // 0xC
    unsigned short b;               // 0xE
    char pad_0x10[4];
};
struct sEntAM {
    // slot when the chunk has no channel-cache node (name ours). [U] getFramePartData reuses the node while slot is
    // another value and otherwise takes one, storing this in the evicted owner's slot.
    enum { kNoSlot = 0xFF };

    int off;                        // 0x0
    unsigned char kind;             // 0x4
    unsigned char slot;             // 0x5
    unsigned short len;             // 0x6
};
struct sNodeAM {
    sEntAM* owner;                  // 0x00
    void* data;                     // 0x04
    char pad_0x8[0x14];
    sNodeAM* prev;                  // 0x1C
    sNodeAM* next;                  // 0x20
};
extern sNodeAM* D_pool_AM[] __asm__("gChanCache");
extern sNodeAM* D_head_AM[] __asm__("gChanCacheLRU");
// gGenCacheBucket reads an int count; the retail caller passes its 64-bit chunkChans local (a byte, so the value is
// the same). The host declares the definition's int.
#ifdef HOST
sNodeAM* gGenCacheBucket_AM(int kind, int n) __asm__("gGenCacheBucket");
#else
sNodeAM* gGenCacheBucket_AM(int kind, int64_t n) __asm__("gGenCacheBucket");
#endif /* HOST */
extern "C" void dcmpInitFrameAccessor(void* dst, void* src, int len);
// dcmpGetFrame takes (first, count, frameIndex); the retail calls here set the frame index up first and pass the
// 64-bit channel count, which this declaration keeps. The host passes the definition's order and an int count.
#ifdef HOST
extern "C" void dcmpGetFrame(void* node, int first, int count, float frameIndex, float* out);
static inline void dcmpGetFrame(void* node, float frameIndex, int first, int count, float* out)
{
    dcmpGetFrame(node, first, count, frameIndex, out);
}
#else
extern "C" void dcmpGetFrame(void* node, float frameIndex, int first, int64_t count, float* out);
#endif /* HOST */

/**
 * Decodes one animation frame's channels for a part, through a cache of unpacked channel blocks.
 *
 * The frame index is the time x 30; the animation's 0x14-byte sequence record gives the block (frames per
 * block at +0xE) and the block entry for the part. A cached block's node moves to the most-recently-used end
 * of its kind's ring; otherwise the ring's head node is taken from its previous owner (the bucket is created
 * on first use), set up with dcmpInitFrameAccessor() and claimed. dcmpGetFrame (dcmpGetFrame) then writes
 * the channels.
 *
 * @param dest  destination float buffer (On Tour: dest)
 * @param frame  the source frame: word 0 >> 8 = animation number, word 1 = time in seconds (On Tour:
 *            tAnimSourceFrame*)
 * @param part  part number (On Tour: part)
 * @param startChan  first channel to decode (On Tour: start)
 * @param numChans  number of channels, clamped to the block's channel count (On Tour: len)
 */
void cAdfDataSource::getFramePartData(float* dest, unsigned int* frame, int part, int startChan, int64_t numChans)
{
    float findex = *(float*)(frame + 1) * 30.0f;
    sSeqAM* seq = (sSeqAM*)&Anims[frame[0] >> 8];
    float lim = (float)(seq->n - 1);
    int idx;
    int numChunks;
    int chunkFrames;
    if (lim <= findex) {
        idx = seq->a - 1;
        findex = lim;
        chunkFrames = seq->b;
        numChunks = seq->a;
    } else {
        idx = (int)findex / (seq->b - 1);
        chunkFrames = seq->b;
        numChunks = seq->a;
    }
    sNodeAM* node;
    sEntAM* ent = (sEntAM*)((char*)&Chunks[seq->base] + part * numChunks * 8 + idx * 8);
    findex = findex - (float)(idx * (chunkFrames - 1));
    int64_t chunkChans = *(unsigned char*)(((char*)ChannelData) + ent->off);
    int kind = ent->kind;
    if (chunkChans < numChans) {
        numChans = chunkChans;
    }
    if (ent->slot != sEntAM::kNoSlot) {
        node = D_pool_AM[kind] + ent->slot;
        sNodeAM** head = &D_head_AM[kind];
        if (node == *head) {
            *head = node->next;
        } else if ((*head)->prev != node) {
            node->prev->next = node->next;
            node->next->prev = node->prev;
            node->prev = (*head)->prev;
            node->next = *head;
            (*head)->prev->next = node;
            (*head)->prev = node;
        }
        dcmpGetFrame((char*)node + 4, findex, startChan, numChans, dest);
    } else {
        int slot;
        node = D_head_AM[kind];
        if (node == 0) {
            node = gGenCacheBucket_AM(kind, chunkChans);
        } else if (node->owner != 0) {
            slot = node->owner->slot;
            node->owner->slot = sEntAM::kNoSlot;
            goto have_slot;
        }
        slot = (node - D_pool_AM[kind]);
have_slot:
        ent->slot = slot;
        node->owner = ent;
        D_head_AM[kind] = node->next;
        char* np = (char*)node + 4;
        dcmpInitFrameAccessor(np, ((char*)ChannelData) + ent->off, ent->len);
        dcmpGetFrame(np, findex, startChan, numChans, dest);
    }
}
#endif
