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

#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
inline void RCMP_AV_SUBTITLE::operator delete[](void* p) { RCMP_rcmp_sys.FreeMemFunc(p); }
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", RCMP_RCMP_SYSTEM_RCMP_SYSTEM__FPv);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
/**
 * Constructs the RCMP system object with no allocator functions.
 *
 * Clears the alloc and free function pointers (+0x0, +0x4) and installs the vtable RCMP_RCMP_SYSTEM_vtbl at +0xC. The static
 * initialiser __sti__rcmpbase_cpp builds the global RCMP_rcmp_sys with it; that global's alloc (+0x0), free (+0x4, FreeMemFunc)
 * and memory flags (+0x8) are what the movie player and decoder allocate with.
 *
 * @return self
 */
void* RCMP_RCMP_SYSTEM_RCMP_SYSTEM(void* vself)
{
    RCMP_RCMP_SYSTEM* self = (RCMP_RCMP_SYSTEM*)vself;
    self->AllocMemFunc = 0;
    VPTR_OF(RCMP_RCMP_SYSTEM, self) = RCMP_RCMP_SYSTEM_vtbl;
    self->FreeMemFunc = 0;
    return ((void*)self);
}
#else
/**
 * Constructs the RCMP system object with no allocator functions (the memory flags are left as they are). The static
 * initialiser __sti__rcmpbase_cpp builds the global RCMP_rcmp_sys with it; cMoviePlayer::SetSSXREALDefaults then
 * installs the movie player's allocator.
 */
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
/**
 * Constructs an RCMP DECODER from its input description.
 *
 * Copies the CODEC_IDATA (m_IData, default-constructed first) and clears the codec (m_codec) and first chunk
 * (m_FirstChunk). RCMP_AV_PLAYER::GetFirstFrame creates it for the movie player.
 *
 * The DECODER is 0x1C bytes: +0x0 first CHUNK, +0x4 CODEC_IDATA (streamer, get-data function, release function, frame
 * count), +0x14 the chosen codec, +0x18 vptr (RCMP_DECODER_vtbl).
 *
 * @param idata  the CODEC_IDATA to copy
 */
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
/**
 * Destroys an RCMP DECODER, freeing its chosen codec (FreeChosenCodec).
 *
 * Slot 1 of the DECODER vtable; RCMP_AV_PLAYER__AV_PLAYER deletes the player's decoder through it.
 */
RCMP::DECODER::~DECODER()
{
    FreeChosenCodec();
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", ChooseCodec__Q24RCMP7DECODERPQ24RCMP5CODECP10RCMP_CHUNK);
#ifdef SKIP_ASM
/**
 * Makes a codec the DECODER's codec and initialises it with the first chunk.
 *
 * Stores the codec (m_codec) and chunk (m_FirstChunk) and returns the codec's Init(this, chunk).
 * RCMP_AV_PLAYER::getVideoChunk calls it and frees the codec unless the verdict is RCMP::USEABLE.
 *
 * @param codec  the codec
 * @param firstChunk  the first CHUNK
 * @return the codec's verdict on the stream
 */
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
/**
 * Deletes the DECODER's codec, if any.
 *
 * Deletes the codec (its virtual destructor) and clears m_codec. Called by ~DECODER and
 * RCMP_AV_PLAYER::getVideoChunk.
 */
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
/**
 * Returns the DECODER's current frame number.
 *
 * Asks the codec (PS2_SONY_CODEC_INTERNAL::GetCurrentFrameNumber for the Sony codec). Called by
 * RCMP_AV_PLAYER::GetFrame.
 *
 * @return the frame number, or 0 without a codec
 */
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
/**
 * Returns the DECODER's frame rate.
 *
 * Asks the codec (PS2_SONY_CODEC_INTERNAL::GetFrameRate for the Sony codec). Called by RCMP_AV_PLAYER::IsTimeForDecode.
 *
 * @return frames per second, or 0.0f without a codec
 */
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
/**
 * Returns the decoder's frame for a goal frame number, fetching the first chunk if needed.
 *
 * Without a codec and a first chunk it calls the get-data function (m_IData.m_GetDataFunc) as (decoder, streamer,
 * &m_FirstChunk), which for the movie player also chooses the codec (RCMP_AV_PLAYER::getVideoChunk). Then it asks the
 * codec for the frame. Called by RCMP_AV_PLAYER::GetFirstFrame and RCMP_AV_PLAYER::GetFrame.
 *
 * @param goalFrame  the goal frame number
 * @return the frame, or 0 without a codec
 */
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
/**
 * Gives a frame back to the decoder's codec.
 *
 * Calls the codec's ReleaseFrame without checking that a codec exists. The game's movie code (cMoviePlayer::purge,
 * _$_25SSX_VD_PS2_SINGLE_BUFFERD,
 * SSX_VD_PS2_SINGLE_BUFFERD::CompleteDraw) calls it on frames it got from RCMP_AV_PLAYER::GetFrame.
 *
 * @param frame  the frame
 */
void RCMP_DECODER::ReleaseFrame(RCMP_FRAME* frame)
{
    m_codec->ReleaseFrame(frame);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", GetChunk__Q24RCMP7DECODER);
#ifdef SKIP_ASM
/**
 * Returns the decoder's next CHUNK of input.
 *
 * Hands out the stored first chunk (+0x0) once, clearing it; afterwards it calls the get-data function (+0x8) as
 * (decoder, streamer, &chunk). Called by the Sony codec's feeder PS2_SONY_CODEC_INTERNAL::feedChunk.
 *
 * @return the CHUNK, or 0 when there is no more data
 */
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
/**
 * Gives a CHUNK back through the decoder's release function.
 *
 * Calls the release function (+0xC) as (decoder, streamer (+0x4), chunk). Called by PS2_SONY_CODEC_INTERNAL::feedChunk.
 *
 * @param chunk  the CHUNK
 */
void RCMP_DECODER::ReleaseChunk(RCMP_CHUNK* chunk)
{
    m_IData.m_ReleaseDataFunc(this, m_IData.m_Streamer, chunk);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/rcmpbase", RCMP_CHUNK_CHUNK__FPv);
#ifdef SKIP_ASM
/**
 * Constructs an empty CHUNK (user data, data and size all 0).
 *
 * RCMP_AV_PLAYER::getVideoChunk allocates 12 bytes, constructs them with it and fills the fields.
 *
 * @return self
 */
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
/**
 * Constructs an empty CODEC_IDATA with a frame count of 2.
 *
 * Clears the streamer and the get-data and release functions and sets the frame count to 2. The DECODER constructor
 * builds its m_IData with it.
 */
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
/**
 * Constructs a CODEC_IDATA from a streamer, its two callbacks and a frame count.
 *
 * RCMP_AV_PLAYER::GetFirstFrame builds the movie player's input description with it.
 *
 * @param streamer  the streamer pointer passed back to the callbacks
 * @param getDataFunc  the get-data function
 * @param releaseDataFunc  the release-data function
 * @param numberOfFramesToBuffer  number of frames the codec keeps
 */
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
/**
 * Constructs or tears down the global RCMP system object RCMP_rcmp_sys (static initialiser).
 *
 * For priority 0xFFFF: on init it runs RCMP_RCMP_SYSTEM_RCMP_SYSTEM__FPv on RCMP_rcmp_sys; on exit it runs the inline
 * destructor, which only resets the vptr to RCMP_RCMP_SYSTEM_vtbl. Called by func_003B07B8__FPv and func_003B07D8__FPv.
 *
 * @param init  nonzero to construct, 0 to destroy
 * @param prio  the initialisation priority; only 0xFFFF acts
 * @return nothing meaningful (no return statement)
 */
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
/**
 * Runs the unit's static constructors (__sti__rcmpbase_cpp(1, 0xFFFF)).
 *
 * Referenced from the constructor table in data.
 *
 * @return __sti__rcmpbase_cpp's result
 */
void* func_003B07B8(void* self)
{
    return __sti__rcmpbase_cpp(1, 0xffff);
}
#endif

//99.38%
INCLUDE_ASM("ealib/rcmp/rcmpbase", func_003B07D8__FPv);
#ifdef SKIP_ASM
/**
 * Runs the unit's static destructors (__sti__rcmpbase_cpp(0, 0xFFFF)).
 *
 * Referenced from the destructor table in data.
 *
 * @return __sti__rcmpbase_cpp's result
 */
void* func_003B07D8(void* self)
{
    return __sti__rcmpbase_cpp(0, 0xffff);
}
#endif
