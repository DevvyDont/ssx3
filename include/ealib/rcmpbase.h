#ifndef EALIB_RCMPBASE_H
#define EALIB_RCMPBASE_H
#pragma interface

// EA's RCMP video-decoder framework (namespace RCMP), the common classes: RCMP::RCMP_SYSTEM (the allocator the library
// calls), RCMP::CHUNK (one block of compressed input), RCMP::CODEC_IDATA (how a codec gets its input), RCMP::STREAMER
// (the opaque streamer handle), RCMP::CODEC (abstract codec base), RCMP::FRAME (a decoded picture) and RCMP::DECODER
// (owns the chosen codec and forwards to it). EA source: rcmp/dev/source/decoder/cmn/rcmpbase.cpp (SSX On Tour's DWARF
// names this file for RCMP_SYSTEM, CHUNK, CODEC_IDATA, DECODER and FRAME). Retail code: unit ealib/seg_2AEDC0
// (RCMP_RCMP_SYSTEM_RCMP_SYSTEM__FPv .. RCMP_CODEC_IDATA_CODEC_IDATA1, 0x3B0410..0x3B0758).
//
// Names: retail keeps the type_info names Q24RCMP11RCMP_SYSTEM, Q24RCMP7DECODER and Q24RCMP5CODEC and the linkonce
// sections GetCodecIData__Q24RCMP7DECODER, HasCodec__Q24RCMP7DECODER, _vt$Q24RCMP7DECODER etc.; On Tour's DWARF has
// every class below with the same member order (and its PSP strings name "RCMP::FRAME", "RCMP::RCMP_SYSTEM"). The
// namespace is flattened the way the project names these functions (RCMP_DECODER_GetFrame -> RCMP_DECODER), except
// for RCMP::CODEC, a real class in namespace RCMP (g++ names its vtable _vt$Q24RCMP5CODEC, as retail's type_info is
// named); the typedef RCMP_CODEC keeps the flat spelling.
//
// FLAT layouts, like main/game.h, except RCMP::RCMP_SYSTEM and RCMP::CODEC. g++ 2.95 puts a class's vptr after the
// data of the class that first declares virtuals: RCMP_SYSTEM +0xC, DECODER +0x18, CODEC +0x0 (no data). Evidence tags:
//   [R] retail constructors / destructors and allocation sizes;
//   [O] SSX On Tour's DWARF (member names and order);
//   [U] how retail code uses the field.

#include "layout.h"
#include "vtable.h"

struct PS2_SONY_CODEC_INTERNAL;
struct sClk;

namespace RCMP {
struct DECODER;
}
typedef RCMP::DECODER RCMP_DECODER;
struct RCMP_CHUNK;
struct RCMP_FRAME;
struct SHAPE;

namespace RCMP {

// RCMP::RCMP_SYSTEM (0x10 [O]; [R] RCMP_RCMP_SYSTEM_RCMP_SYSTEM clears +0x0 / +0x4 and stores the vtable RCMP_RCMP_SYSTEM_vtbl at
// +0xC). The one instance is the global RCMP_rcmp_sys (constructed by the static initialiser __sti__rcmpbase_cpp at priority
// 0xFFFF; cMoviePlayer_SetSSXREALDefaults installs cMoviePlayer_SSXAllocMemFunc / SSXFreeMemFunc). Every RCMP and AV
// allocation goes through it: AllocMemFunc(tag, size, 0, 0, m_DefaultMemDir), FreeMemFunc(p).
// A real class in namespace RCMP (g++ names its vtable _vt$Q24RCMP11RCMP_SYSTEM, as retail's type_info is named); the
// typedef RCMP_RCMP_SYSTEM keeps the flat spelling. Retail's ctor stays a C copy on the PS2 (the host gets the real
// one).
struct RCMP_SYSTEM {
    void* (*AllocMemFunc)(const char* tag, int size, int align, int d, int memDir);
                                        // 0x0 [O]; [R] ctor 0; [U] every RCMP allocation calls it (the movie player,
                                        //     DECODER, codec, frames, subtitle arrays); tested non-null before use
    void* (*FreeMemFunc)(void* p);      // 0x4 [O] (bool (*)(void*) there); [R] ctor 0; [U] RCMP deletes call it through
                                        //     D_00509434 (this field's address)
    int m_DefaultMemDir;                // 0x8 [O]; [U] passed as the last allocator argument (| 0x400 for the codec's
                                        //     uncached buffers)
    //   the vptr 0xC [R] ctor RCMP_RCMP_SYSTEM_vtbl (_vt$Q24RCMP11RCMP_SYSTEM: slot 1 the destructor);
    //       __sti__rcmpbase_cpp restores it at exit (D_0050943C)

#if !RETAIL_VTABLES
    // Host build: the constructor (retail's RCMP_RCMP_SYSTEM_RCMP_SYSTEM__FPv stays a C copy on the PS2).
    RCMP_SYSTEM() __asm__("RCMP_RCMP_SYSTEM_RCMP_SYSTEM__FPv");
#endif /* !RETAIL_VTABLES */
    // [O] the destructor, inline: [R] __sti__rcmpbase_cpp inlines it at exit (only the vptr store); retail's
    // out-of-line copy RCMP_RCMP_SYSTEM__RCMP_SYSTEM (0x42E498) stays a C function in seg/seg_32F020.c.
    virtual ~RCMP_SYSTEM() {}                                                      // slot 1
};

} // namespace RCMP

typedef RCMP::RCMP_SYSTEM RCMP_RCMP_SYSTEM;
RETAIL_VTABLE_ALIAS("_vt$Q24RCMP11RCMP_SYSTEM", "RCMP_RCMP_SYSTEM_vtbl")

#if !RETAIL_VTABLES && !defined(DECOMP_NO_LAYOUT_CHECKS)
// Host build: clang puts the vptr first, so the data sits 4 bytes later than on the PS2. seg/seg_32F020.c (a C unit)
// restates this layout with a leading host-only vptr word; these checks keep the two in step.
typedef char check_host_RCMP_SYSTEM_AllocMemFunc[(__builtin_offsetof(RCMP::RCMP_SYSTEM, AllocMemFunc) == 0x4) ? 1 : -1];
typedef char check_host_RCMP_SYSTEM_FreeMemFunc[(__builtin_offsetof(RCMP::RCMP_SYSTEM, FreeMemFunc) == 0x8) ? 1 : -1];
typedef char check_host_RCMP_SYSTEM_m_DefaultMemDir[
    (__builtin_offsetof(RCMP::RCMP_SYSTEM, m_DefaultMemDir) == 0xC) ? 1 : -1];
typedef char check_host_RCMP_SYSTEM_size[(sizeof(RCMP::RCMP_SYSTEM) == 0x10) ? 1 : -1];
#endif /* !RETAIL_VTABLES */

extern RCMP_RCMP_SYSTEM RCMP_rcmp_sys;
extern char str_empty_m[];              // "": the tag of RCMP's untagged allocations
extern char str_empty_p[];              // "": the same tag in the movie player's code (its own copy)

// RCMP::CHUNK (0xC [O]; [R] RCMP_CHUNK_CHUNK__FPv clears all three; RCMP_AV_PLAYER_getVideoChunk allocates 12 bytes and fills them).
struct RCMP_CHUNK {
    void* m_UserChunkData;              // 0x0 [O]; [R] ctor 0; [U] the movie player stores the STREAM block here and
                                        //     RCMP_AV_PLAYER_releaseVideoChunk hands it back with STREAM_release
    void* m_DataToDecode;               // 0x4 [O]; [R] ctor 0; [U] RCMP_AV_PLAYER_getVideoChunk: block + 8 (after the chunk header);
                                        //     the Sony codec copies from it (PS2_SONY_CODEC_INTERNAL_feedChunk, PS2_SONY_CODEC_INTERNAL_Init)
    unsigned int m_DataToDecodeSize;    // 0x8 [O]; [R] ctor 0; [U] RCMP_AV_PLAYER_getVideoChunk: the little-endian size word of the
                                        //     chunk header; PS2_SONY_CODEC_INTERNAL_feedChunk copies size - 8 bytes
};

// RCMP::STREAMER (0x4 [O]): an opaque handle the codec passes back to the get / release functions. The movie player
// (ealib/avplayer.h) embeds one at +0x60 pointing at itself.
struct RCMP_STREAMER {
    void* m_Streamer;                   // 0x0 [O]; [U] RCMP_AV_PLAYER_GetFirstFrame stores the player; RCMP_avGetDataCallback / RCMP_avReleaseDataCallback
                                        //     read it back
};

// A CODEC_IDATA's get-data and release-data functions ([O] GetDataFunc / ReleaseDataFunc).
typedef void (*RCMP_GetDataFn)(RCMP_DECODER* decoder, RCMP_STREAMER* streamer, RCMP_CHUNK** out);
typedef void (*RCMP_ReleaseDataFn)(RCMP_DECODER* decoder, RCMP_STREAMER* streamer, RCMP_CHUNK* chunk);

// RCMP::CODEC_IDATA (0x10 [O]; [R] RCMP_CODEC_IDATA_CODEC_IDATA__FPv: 0, 0, 0, frame count 2;
// RCMP_CODEC_IDATA_CODEC_IDATA1: (Streamer, GetDataFunc, ReleaseDataFunc, NumberOfFramesToBuffer)).
struct RCMP_CODEC_IDATA {
    RCMP_STREAMER* m_Streamer;          // 0x0 [O]; [R] both ctors; [U] passed to both callbacks
    RCMP_GetDataFn m_GetDataFunc;       // 0x4 [O]; [R] both ctors; [U] RCMP_DECODER_GetFrame / GetChunk call it
                                        //     (RCMP_avGetDataCallback for the movie player)
    RCMP_ReleaseDataFn m_ReleaseDataFunc; // 0x8 [O]; [R] both ctors; [U] RCMP_DECODER_ReleaseChunk calls it
                                        //     (RCMP_avReleaseDataCallback)
    unsigned int m_MaxFramesOutstanding; // 0xC [O]; [R] default ctor 2, ctor1 its argument; [U] PS2_SONY_CODEC_INTERNAL_Init
                                        //     allocates that many frames (reads DECODER + 0x10)

    // [O] both constructors, bound to their retail symbols by asm labels.
    RCMP_CODEC_IDATA() __asm__("RCMP_CODEC_IDATA_CODEC_IDATA__FPv");
    RCMP_CODEC_IDATA(RCMP_STREAMER* streamer, RCMP_GetDataFn getDataFunc, RCMP_ReleaseDataFn releaseDataFunc,
                     unsigned int numberOfFramesToBuffer) __asm__("RCMP_CODEC_IDATA_CODEC_IDATA1");
};

namespace RCMP {

// [O] DETECTED_USABILITY_ENUM: a codec's verdict on a stream (its Init, passed on by DECODER::ChooseCodec).
enum DETECTED_USABILITY_ENUM {
    NOT_USEABLE = 0,
    USABILITY_UNSURE = 1,
    USEABLE = 2
};

// RCMP::CODEC (0x4 [O]: no data, only a vptr; abstract). Vtable _vt$Q24RCMP5CODEC = RCMP_CODEC_vtbl: slot 1 the
// destructor, slots 2-6 pure virtual (func_00411530): Init, GetFrame, GetCurrentFrameNumber, GetFrameRate,
// ReleaseFrame ([O] method order and types; the DECODER forwarders call slots 2 / 3 / 4 / 5 / 6 for them).
// The destructor is inline: [R] ~PS2_SONY_CODEC_INTERNAL ends by storing RCMP_CODEC_vtbl itself; retail's out-of-line
// copy RCMP_CODEC__CODEC (0x42E278) stays a C function in seg/seg_32F020.c, with the class allocators' copies.
struct CODEC {
    // [O] class allocators; [R] RCMP_createSonyCodec allocates through RCMP_rcmp_sys with the empty tag, the
    // destructors free through RCMP_rcmp_sys.FreeMemFunc.
    static void* operator new(unsigned int size)
    {
        return RCMP_rcmp_sys.AllocMemFunc(str_empty_m, size, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
    }
    static void operator delete(void* p) { RCMP_rcmp_sys.FreeMemFunc(p); }

    CODEC() {}
    virtual ~CODEC() {}                                                            // slot 1
    virtual DETECTED_USABILITY_ENUM Init(RCMP_DECODER* decoder, RCMP_CHUNK* firstChunk) = 0; // slot 2
    virtual RCMP_FRAME* GetFrame(unsigned int goalFrame) = 0;                      // slot 3
    virtual unsigned int GetCurrentFrameNumber() = 0;                              // slot 4
    virtual float GetFrameRate() = 0;                                              // slot 5
    virtual void ReleaseFrame(RCMP_FRAME* frame) = 0;                              // slot 6
};

} // namespace RCMP

typedef RCMP::CODEC RCMP_CODEC;
RETAIL_VTABLE_ALIAS("_vt$Q24RCMP5CODEC", "RCMP_CODEC_vtbl")

// RCMP::FRAME, the base of a decoded picture (PS2: 0x8, no vptr; On Tour's 0xC adds one at +0x8). The PS2 Sony
// codec's frames (ealib/ps2sonycodec.h) add a list node at +0x8.
struct RCMP_FRAME {
    int m_FrameType;                    // 0x0 [O] FRAME_TYPE_ENUM (FRAME_MPC 0, FRAME_MAD 1, FRAME_PS2_SONY 2,
                                        //     FRAME_PSP_SONY 3); [R] PS2_SONY_FRAME_PS2_SONY_FRAME stores 2
    SHAPE* m_Shp;                       // 0x4 [O]; [R] PS2_SONY_FRAME_PS2_SONY_FRAME = SHAPE_create(w, h, 32 bpp, ...); [U] freed by
                                        //     PS2_SONY_FRAME__PS2_SONY_FRAME (SHAPE_destroy); the codec decodes into its pixels;
                                        //     SSX_VD_PS2_SINGLE_BUFFERD_SSX_VD_PS2_SINGLE_BUFFERD (video driver) reads its header
};

namespace RCMP {

// RCMP::DECODER (0x1C [R] RCMP_AV_PLAYER_GetFirstFrame allocates 0x1C for it; [O] 0x1C), a real class in namespace
// RCMP (retail type_info Q24RCMP7DECODER). Vtable _vt$Q24RCMP7DECODER = RCMP_DECODER_vtbl: slot 1 the destructor
// _$_Q24RCMP7DECODER. Its vptr follows its own data (0x18). The typedef RCMP_DECODER keeps the flat spelling.
struct DECODER {
    RCMP_CHUNK* m_FirstChunk;           // 0x00 [O]; [R] ctor 0; [U] ChooseCodec stores it, GetFrame fills it through
                                        //     the get-data function, GetChunk hands it out once and clears it
    RCMP_CODEC_IDATA m_IData;           // 0x04 [O]; [R] ctor constructs then copies its argument (0x10 bytes); [U]
                                        //     GetFrame / GetChunk read +0x4 / +0x8, ReleaseChunk +0x4 / +0xC,
                                        //     PS2_SONY_CODEC_INTERNAL_Init reads + 0x10 (m_MaxFramesOutstanding)
    RCMP_CODEC* m_codec;                // 0x14 [O]; [R] ctor 0; [U] ChooseCodec stores it, FreeChosenCodec deletes it;
                                        //     GetFrame / GetCurrentFrameNumber / GetFrameRate / ReleaseFrame forward
                                        //     to it; RCMP_AV_PLAYER_getVideoChunk tests it
    //   vptr 0x18 [R] ctor and dtor RCMP_DECODER_vtbl; RCMP_AV_PLAYER__AV_PLAYER deletes the decoder

    // [O] class allocators, as RCMP::CODEC's ([R] RCMP_AV_PLAYER_GetFirstFrame allocates the decoder through
    // RCMP_rcmp_sys with the empty tag str_empty_p; the destructor frees it through FreeMemFunc).
    static void* operator new(unsigned int size)
    {
        return RCMP_rcmp_sys.AllocMemFunc(str_empty_p, size, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
    }
    static void operator delete(void* p) { RCMP_rcmp_sys.FreeMemFunc(p); }

    // Methods bound to their retail symbols by asm labels.
    DECODER(const RCMP_CODEC_IDATA* idata) __asm__("RCMP_DECODER_DECODER");  // [O] DECODER(const CODEC_IDATA* IData)
    virtual ~DECODER();                                                       // slot 1
    DETECTED_USABILITY_ENUM ChooseCodec(RCMP_CODEC* codec, RCMP_CHUNK* firstChunk)
        __asm__("RCMP_DECODER_ChooseCodec");
    void FreeChosenCodec() __asm__("RCMP_DECODER_FreeChosenCodec");
    int GetCurrentFrameNumber() __asm__("RCMP_DECODER_GetCurrentFrameNumber");
    float GetFrameRate() __asm__("RCMP_DECODER_GetFrameRate");
    RCMP_FRAME* GetFrame(unsigned int goalFrame) __asm__("RCMP_DECODER_GetFrame");  // [O] FRAME* GetFrame(GoalFrame)
    void ReleaseFrame(RCMP_FRAME* frame) __asm__("RCMP_DECODER_ReleaseFrame");      // [O] ReleaseFrame(FRAME* Frame)
    RCMP_CHUNK* GetChunk() __asm__("RCMP_DECODER_GetChunk");                // [O] CHUNK* GetChunk()
    void ReleaseChunk(RCMP_CHUNK* chunk) __asm__("RCMP_DECODER_ReleaseChunk"); // [O] ReleaseChunk(CHUNK* Data)
};

} // namespace RCMP

RETAIL_VTABLE_ALIAS("_vt$Q24RCMP7DECODER", "RCMP_DECODER_vtbl")

CHECK_OFFSET(RCMP_RCMP_SYSTEM, AllocMemFunc, 0x0);
CHECK_OFFSET(RCMP_RCMP_SYSTEM, FreeMemFunc, 0x4);
CHECK_OFFSET(RCMP_RCMP_SYSTEM, m_DefaultMemDir, 0x8);
CHECK_SIZE(RCMP_RCMP_SYSTEM, 0x10);

CHECK_OFFSET(RCMP_CHUNK, m_UserChunkData, 0x0);
CHECK_OFFSET(RCMP_CHUNK, m_DataToDecode, 0x4);
CHECK_OFFSET(RCMP_CHUNK, m_DataToDecodeSize, 0x8);
CHECK_SIZE(RCMP_CHUNK, 0xC);

CHECK_OFFSET(RCMP_STREAMER, m_Streamer, 0x0);
CHECK_SIZE(RCMP_STREAMER, 0x4);

CHECK_OFFSET(RCMP_CODEC_IDATA, m_Streamer, 0x0);
CHECK_OFFSET(RCMP_CODEC_IDATA, m_GetDataFunc, 0x4);
CHECK_OFFSET(RCMP_CODEC_IDATA, m_ReleaseDataFunc, 0x8);
CHECK_OFFSET(RCMP_CODEC_IDATA, m_MaxFramesOutstanding, 0xC);
CHECK_SIZE(RCMP_CODEC_IDATA, 0x10);

CHECK_SIZE(RCMP_CODEC, 0x4);

CHECK_OFFSET(RCMP_FRAME, m_FrameType, 0x0);
CHECK_OFFSET(RCMP_FRAME, m_Shp, 0x4);
CHECK_SIZE(RCMP_FRAME, 0x8);

CHECK_OFFSET(RCMP_DECODER, m_FirstChunk, 0x00);
CHECK_OFFSET(RCMP_DECODER, m_IData, 0x04);
CHECK_OFFSET(RCMP_DECODER, m_codec, 0x14);
CHECK_SIZE(RCMP_DECODER, 0x1C);

#ifdef __cplusplus
extern "C" {
#endif
extern int RCMP_mpegChunkTags[];
extern void* RCMP_RCMP_SYSTEM_vtbl[];
extern void* RCMP_VIDEO_DRIVER_vtbl[];

int RCMP_mpegNoDataCallback(void* self, void* callbackArg, struct PS2_SONY_CODEC_INTERNAL* source);
void RCMP_AV_MS_TIMER_Update(struct sClk* clock);
void RCMP_avGetDataCallback(RCMP_DECODER* decoder, struct RCMP_STREAMER* streamer,
                            struct RCMP_CHUNK** out) __asm__("RCMP_avGetDataCallback__FPvT0");
#ifdef __cplusplus
}
#endif
#ifdef __cplusplus
extern "C" bool RCMP_isMpegChunkTag(int chunkTag);
void RCMP_avReleaseDataCallback(void* self, void* context, int chunk);
void* RCMP_CHUNK_CHUNK(void* vself);
#endif

#endif /* EALIB_RCMPBASE_H */
