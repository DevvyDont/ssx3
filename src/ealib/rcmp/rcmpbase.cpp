#include "vtable.h"
#include "common.h"
#include "ai/player.h"
#include "ealib/rcmpbase.h"
#include "ealib/avsubtitle.h"
#include "ealib/ps2sonycodec.h"
#include "ealib/filesys.h"
#if !RETAIL_VTABLES
#include "placementnew.h"
#endif

// Matched in part in candidtheartist's (github.com/candidtheartist/ssx3) fork.

#ifdef SKIP_ASM
inline void RCMP_AV_SUBTITLE::operator delete[](void* p) { RCMP_rcmp_sys.FreeMemFunc(p); }
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", RCMP_RCMP_SYSTEM_RCMP_SYSTEM__FPv);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// Constructs the RCMP system object with no allocator functions.
void* RCMP_RCMP_SYSTEM_RCMP_SYSTEM(void* vself)
{
    RCMP_RCMP_SYSTEM* self = (RCMP_RCMP_SYSTEM*)vself;
    self->AllocMemFunc = 0;
    VPTR_OF(RCMP_RCMP_SYSTEM, self) = RCMP_RCMP_SYSTEM_vtbl;
    self->FreeMemFunc = 0;
    return ((void*)self);
}
#else
// Constructs the RCMP system object with no allocator functions (the memory flags are left as they are).
RCMP::RCMP_SYSTEM::RCMP_SYSTEM()
{
    AllocMemFunc = 0;
    FreeMemFunc = 0;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", __Q24RCMP7DECODERPC16RCMP_CODEC_IDATA);
#ifdef SKIP_ASM
// Constructs an RCMP DECODER from its input description.
RCMP::DECODER::DECODER(const RCMP_CODEC_IDATA* idata)
{
    m_IData = *idata;
    m_codec = 0;
    m_FirstChunk = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", _$_Q24RCMP7DECODER);
#ifdef SKIP_ASM
// Destroys an RCMP DECODER, freeing its chosen codec (FreeChosenCodec).
RCMP::DECODER::~DECODER()
{
    FreeChosenCodec();
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", ChooseCodec__Q24RCMP7DECODERPQ24RCMP5CODECP10RCMP_CHUNK);
#ifdef SKIP_ASM
// Makes a codec the DECODER's codec and initialises it with the first chunk.
RCMP::DETECTED_USABILITY_ENUM RCMP_DECODER::ChooseCodec(RCMP_CODEC* codec, RCMP_CHUNK* firstChunk)
{
    m_codec = codec;
    m_FirstChunk = firstChunk;
    return codec->Init(this, firstChunk);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", FreeChosenCodec__Q24RCMP7DECODER);
#ifdef SKIP_ASM
// Deletes the DECODER's codec, if any.
void RCMP_DECODER::FreeChosenCodec()
{
    if (m_codec != 0) {
        delete m_codec;
        m_codec = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", GetCurrentFrameNumber__Q24RCMP7DECODER);
#ifdef SKIP_ASM
// Returns the DECODER's current frame number.
int RCMP_DECODER::GetCurrentFrameNumber()
{
    RCMP_CODEC* codec = m_codec;
    if (codec == 0) {
        return 0;
    }
    return codec->GetCurrentFrameNumber();
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", GetFrameRate__Q24RCMP7DECODER);
#ifdef SKIP_ASM
// Returns the DECODER's frame rate.
float RCMP_DECODER::GetFrameRate()
{
    RCMP_CODEC* codec = m_codec;
    if (codec == 0) {
        return 0.0f;
    }
    return codec->GetFrameRate();
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", GetFrame__Q24RCMP7DECODERUi);
#ifdef SKIP_ASM
// Returns the decoder's frame for a goal frame number, fetching the first chunk if needed.
RCMP_FRAME* RCMP_DECODER::GetFrame(unsigned int goalFrame)
{
    if (m_codec == 0) {
        if (m_FirstChunk == 0) {
            m_IData.m_GetDataFunc(this, m_IData.m_Streamer, &m_FirstChunk);
        }
    }
    RCMP_FRAME* frame;
    if (m_codec != 0) {
        frame = m_codec->GetFrame(goalFrame);
    } else {
        frame = 0;
    }
    return frame;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", ReleaseFrame__Q24RCMP7DECODERP10RCMP_FRAME);
#ifdef SKIP_ASM
// Gives a frame back to the decoder's codec.
void RCMP_DECODER::ReleaseFrame(RCMP_FRAME* frame)
{
    m_codec->ReleaseFrame(frame);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", GetChunk__Q24RCMP7DECODER);
#ifdef SKIP_ASM
// Returns the decoder's next CHUNK of input.
RCMP_CHUNK* RCMP_DECODER::GetChunk()
{
    RCMP_CHUNK* chunk;
    RCMP_CHUNK* pendingChunk = m_FirstChunk;
    if (pendingChunk != 0) {
        m_FirstChunk = 0;
        chunk = pendingChunk;
        return pendingChunk;
    }
    m_IData.m_GetDataFunc(this, m_IData.m_Streamer, &chunk);
    return chunk;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", ReleaseChunk__Q24RCMP7DECODERP10RCMP_CHUNK);
#ifdef SKIP_ASM
// The unit later declares RCMP::DECODER::ReleaseChunk(void*, void*) for its caller; bind this definition by asm label.
// Gives a CHUNK back through the decoder's release function.
void RCMP_DECODER::ReleaseChunk(RCMP_CHUNK* chunk)
{
    m_IData.m_ReleaseDataFunc(this, m_IData.m_Streamer, chunk);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", RCMP_CHUNK_CHUNK__FPv);
#ifdef SKIP_ASM
// Constructs an empty CHUNK (user data, data and size all 0).
void* RCMP_CHUNK_CHUNK(void* vself)
{
    RCMP_CHUNK* self = (RCMP_CHUNK*)vself;
    self->m_DataToDecode = 0;
    self->m_DataToDecodeSize = 0;
    self->m_UserChunkData = 0;
    return ((void*)self);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", __16RCMP_CODEC_IDATA);
#ifdef SKIP_ASM
// Constructs an empty CODEC_IDATA with a frame count of 2.
RCMP_CODEC_IDATA::RCMP_CODEC_IDATA()
{
    m_Streamer = 0;
    m_MaxFramesOutstanding = 2;
    m_GetDataFunc = 0;
    m_ReleaseDataFunc = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", __16RCMP_CODEC_IDATAP13RCMP_STREAMERPFPQ24RCMP7DECODERP13RCMP_STREAMERPP10RCMP_CHUNK_vPFPQ24RCMP7DECODERP13RCMP_STREAMERP10RCMP_CHUNK_vUi);
#ifdef SKIP_ASM
// Constructs a CODEC_IDATA from a streamer, its two callbacks and a frame count.
RCMP_CODEC_IDATA::RCMP_CODEC_IDATA(RCMP_STREAMER* streamer, RCMP_GetDataFn getDataFunc,
                                   RCMP_ReleaseDataFn releaseDataFunc, unsigned int numberOfFramesToBuffer)
{
    m_MaxFramesOutstanding = numberOfFramesToBuffer;
    m_Streamer = streamer;
    m_GetDataFunc = getDataFunc;
    m_ReleaseDataFunc = releaseDataFunc;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/rcmp/rcmpbase", __sti__rcmpbase_cpp);
#ifdef SKIP_ASM
// Constructs or tears down the global RCMP system object RCMP_rcmp_sys (static initialiser).
extern "C" void* __sti__rcmpbase_cpp(int init, int prio)
{
    if (prio == 0xFFFF) {
#if RETAIL_VTABLES
        if (init != 0) {
            RCMP_RCMP_SYSTEM_RCMP_SYSTEM(&RCMP_rcmp_sys);
        } else {
            VPTR_OF(RCMP_RCMP_SYSTEM, &RCMP_rcmp_sys) = (void**)RCMP_RCMP_SYSTEM_vtbl;
        }
#else
        if (init != 0) {
            new (&RCMP_rcmp_sys) RCMP_RCMP_SYSTEM;
        } else {
            RCMP_rcmp_sys.~RCMP_SYSTEM();
        }
#endif /* RETAIL_VTABLES */
    }
#ifdef HOST
    return 0; // retail returns no value here ($v0 holds a constant or the ctor's leftover)
#endif /* HOST */
}
#endif

extern "C" void* __sti__rcmpbase_cpp(int, int);

//99.38%
INCLUDE_ASM("ealib/rcmp/rcmpbase", func_003B07B8__FPv);
#ifdef SKIP_ASM
// Runs the unit's static constructors (__sti__rcmpbase_cpp(1, 0xFFFF)).
void* func_003B07B8(void* self)
{
    return __sti__rcmpbase_cpp(1, 0xffff);
}
#endif

//99.38%
INCLUDE_ASM("ealib/rcmp/rcmpbase", func_003B07D8__FPv);
#ifdef SKIP_ASM
// Runs the unit's static destructors (__sti__rcmpbase_cpp(0, 0xFFFF)).
void* func_003B07D8(void* self)
{
    return __sti__rcmpbase_cpp(0, 0xffff);
}
#endif
