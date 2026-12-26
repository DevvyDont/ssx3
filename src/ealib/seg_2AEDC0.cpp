#include "vtable.h"
#include "common.h"
#include "ealib/shape.h"
#include "ai/player.h"
#include "ealib/rcmpbase.h"
#include "ealib/avsubtitle.h"
#include "ealib/avplayer.h"
#include "ealib/snd.h"
#include "ealib/ps2sonycodec.h"
#include "bx/bxstring.h"
#include "ealib/ealib.h"
#include "ealib/filesys.h"
#include "ealib/mem.h"
#include "ealib/mpeg2.h"
#include "ealib/stream.h"
#include "ealib/threads.h"
#include "ealib/timer.h"
#include "libc.h"
#include "sce/libmpeg.h"
#include "seg/libgcc.h"
#if !RETAIL_VTABLES
#include "placementnew.h"
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", RCMP_AV_PLAYER_AV_PLAYER);
#ifdef SKIP_ASM
extern "C" void Init__14RCMP_AV_PLAYERPciiT1iiii(RCMP_AV_PLAYER* self, char* videoSource, int videoDataSize, int videoBufferSize,
                              char* audioSource, int audioDataSize, int audioBufferSize, int sourceType, int noAudio);

/**
 * Constructs a movie player that plays video only, with the source type given.
 *
 * Clears +0x60 and calls RCMP_AV_PLAYER::Init with the missing sizes as 0. Passes no audio source, so the player uses one
 * interleaved stream. Its caller cMoviePlayer::init uses it when the movie has no separate audio file.
 *
 * The player object is 0x78 bytes: +0x0 audio object, +0x4/+0x8 video/audio stream buffers, +0xC/+0x10 video/audio
 * sources, +0x14 separate-audio flag, +0x18 source type, +0x1C no-audio flag, +0x30/+0x34 video/audio STREAMs,
 * +0x38/+0x3C their queued handles, +0x5C millisecond timer, +0x64 the RCMP DECODER.
 *
 * @param videoSource  the video file name, or the data address for source type 2
 * @param videoBufferSize  size of the video stream buffer
 * @param sourceType  0 streams the file (STREAM_queuefile), 1 loads it whole (ASYNCFILE_load), 2 plays from memory
 * @param noAudio  nonzero to play without sound
 * @return self
 */
extern "C" RCMP_AV_PLAYER* RCMP_AV_PLAYER_AV_PLAYER(RCMP_AV_PLAYER* self, char* videoSource, int videoBufferSize, int sourceType,
                                         int noAudio)
{
    self->mStreamer.m_Streamer = 0;
    self->Init(videoSource, 0, videoBufferSize, 0, 0, 0, sourceType, noAudio);
    return self;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", AV_PLAYER1__14RCMP_AV_PLAYERPciT1iii);
#ifdef SKIP_ASM
/**
 * Constructs a movie player with separate video and audio sources.
 *
 * Clears +0x60 and calls RCMP_AV_PLAYER::Init with the missing sizes as 0. The data sizes (used only for in-memory sources)
 * are passed as 0. Its caller cMoviePlayer::init uses it when the movie has a separate audio file.
 *
 * The player object is 0x78 bytes: +0x0 audio object, +0x4/+0x8 video/audio stream buffers, +0xC/+0x10 video/audio
 * sources, +0x14 separate-audio flag, +0x18 source type, +0x1C no-audio flag, +0x30/+0x34 video/audio STREAMs,
 * +0x38/+0x3C their queued handles, +0x5C millisecond timer, +0x64 the RCMP DECODER.
 *
 * @param videoSource  the video file name or data address
 * @param videoBufferSize  size of the video stream buffer
 * @param audioSource  the audio file name or data address
 * @param audioBufferSize  size of the audio stream buffer
 * @param sourceType  0 streams the files, 1 loads them whole, 2 plays from memory
 * @param noAudio  nonzero to play without sound
 * @return self
 */
RCMP_AV_PLAYER* RCMP_AV_PLAYER::AV_PLAYER1(char* videoSource, int videoBufferSize, char* audioSource,
                                           int audioBufferSize, int sourceType, int noAudio)
{
    mStreamer.m_Streamer = 0;
    Init(videoSource, 0, videoBufferSize, audioSource, 0, audioBufferSize, sourceType, noAudio);
    return this;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", AV_PLAYER2__14RCMP_AV_PLAYERPciiT1iiii);
#ifdef SKIP_ASM
/**
 * Constructs a movie player with every source parameter given.
 *
 * Clears +0x60 and forwards all arguments to RCMP_AV_PLAYER::Init. Nothing in the code or data refers to it.
 *
 * The player object is 0x78 bytes: +0x0 audio object, +0x4/+0x8 video/audio stream buffers, +0xC/+0x10 video/audio
 * sources, +0x14 separate-audio flag, +0x18 source type, +0x1C no-audio flag, +0x30/+0x34 video/audio STREAMs,
 * +0x38/+0x3C their queued handles, +0x5C millisecond timer, +0x64 the RCMP DECODER.
 *
 * @param videoSource  the video file name or data address
 * @param videoDataSize  size of the in-memory video data (type 2)
 * @param videoBufferSize  size of the video stream buffer
 * @param audioSource  the audio file name or data address (0 for none)
 * @param audioDataSize  size of the in-memory audio data (type 2)
 * @param audioBufferSize  size of the audio stream buffer
 * @param sourceType  0 streams the files, 1 loads them whole, 2 plays from memory
 * @param noAudio  nonzero to play without sound
 * @return self
 */
RCMP_AV_PLAYER* RCMP_AV_PLAYER::AV_PLAYER2(char* videoSource, int videoDataSize, int videoBufferSize,
                                           char* audioSource, int audioDataSize, int audioBufferSize, int sourceType,
                                           int noAudio)
{
    mStreamer.m_Streamer = 0;
    Init(videoSource, videoDataSize, videoBufferSize, audioSource, audioDataSize, audioBufferSize,
                  sourceType, noAudio);
    return this;
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", AV_PLAYER3__14RCMP_AV_PLAYERPciiT1iii);
#ifdef SKIP_ASM
/**
 * Constructs a movie player that plays video (and audio) already in memory.
 *
 * Clears +0x60 and calls RCMP_AV_PLAYER::Init with source type 2. Nothing in the code or data refers to it.
 *
 * @param videoSource  address of the video data
 * @param videoDataSize  size of the video data
 * @param videoBufferSize  size of the video stream buffer
 * @param audioSource  address of the audio data (0 for none)
 * @param audioDataSize  size of the audio data
 * @param audioBufferSize  size of the audio stream buffer
 * @param noAudio  nonzero to play without sound
 * @return self
 */
RCMP_AV_PLAYER* RCMP_AV_PLAYER::AV_PLAYER3(char* videoSource, int videoDataSize, int videoBufferSize,
                                           char* audioSource, int audioDataSize, int audioBufferSize, int noAudio)
{
    mStreamer.m_Streamer = 0;
    Init(videoSource, videoDataSize, videoBufferSize, audioSource, audioDataSize, audioBufferSize, 2,
                  noAudio);
    return this;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", Init__14RCMP_AV_PLAYERPciiT1iiii);
#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int value, int size);
extern "C" int ASYNCFILE_load(char* name, int memDir);
int STREAM_create_view(int a, int b, int c, void* buf, int size) __asm__("STREAM_create");
extern "C" int STREAM_taphandle(int h, int a);

static inline bool wsCanAlloc_ADEC8(RCMP_RCMP_SYSTEM* a)
{
    return a->AllocMemFunc != 0 && a->FreeMemFunc != 0;
}

/**
 * Initialises a movie player: clears it, allocates its stream buffers and opens its sources.
 *
 * Forces no-audio when SNDSYS_isInstalled returns 0, clears the 0x78-byte object, stores the source type (+0x18), no-audio
 * flag (+0x1C) and the two sources (+0xC, +0x10). Without RCMP allocator functions in RCMP_rcmp_sys it calls DEBUG_breakIfEnabled
 * (a debug break) and stops.
 *
 * With an audio source it sets the separate-audio flag (+0x14), allocates "AV_VideoStreamBuffer" and
 * "AV_AudioStreamBuffer", creates one STREAM on each (STREAM_create), sets their filters with STREAM_setfilter (video
 * chunks tagged 0x4D under mask 0xFF, audio 0x4353 under 0xFFFF; with no audio the audio filter gets -1), then opens
 * both sources by type: 1 ASYNCFILE_load (+0x24/+0x2C), 0 STREAM_queuefile (+0x38/+0x3C), 2 STREAM_queuemem on the
 * memory. Without one it makes a single interleaved stream and takes the audio STREAM from it with STREAM_taphandle.
 *
 * STREAM_setpriority(stream, 152, 52) is called on both streams first; RCMP_AV_PLAYER::GetFirstFrame later calls it with 151, 51.
 *
 * @param videoSource  the video file name or data address
 * @param videoDataSize  size of the in-memory video data (type 2)
 * @param videoBufferSize  size of the video stream buffer
 * @param audioSource  the audio file name or data address; 0 for one interleaved stream
 * @param audioDataSize  size of the in-memory audio data
 * @param audioBufferSize  size of the audio stream buffer
 * @param sourceType  source type: 0 stream, 1 async load, 2 memory
 * @param noAudio  nonzero to play without sound
 */
void RCMP_AV_PLAYER::Init(char* videoSource, int videoDataSize, int videoBufferSize, char* audioSource,
                          int audioDataSize, int audioBufferSize, int sourceType, int noAudio)
{
    if (SNDSYS_isInstalled() == 0) {
        noAudio = 1;
    }
    MEM_fill(this, 0, sizeof(RCMP_AV_PLAYER));
    mSourceType = sourceType;
    mbNoAudio = noAudio;
    mpVideoFileData = 0;
    mpAudioFileData = 0;
    mVideoLoad = 0;
    mAudioLoad = 0;
    mCurrentFrameNumber = 0;
    mpTimer = 0;
    mpDecoder = 0;
    mpAudio = 0;
    mSubtitles = 0;
    mCurrFrame = 0;
    mVideoSource = videoSource;
    mAudioSource = audioSource;
    if (!wsCanAlloc_ADEC8(&RCMP_rcmp_sys)) {
        DEBUG_breakIfEnabled();
        return;
    }
    if (audioSource != 0) {
        mbSeparateAudio = 1;
        mpVideoStreamBuffer =
            RCMP_rcmp_sys.AllocMemFunc("AV::VideoStreamBuffer", videoBufferSize, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
        mpAudioStreamBuffer =
            RCMP_rcmp_sys.AllocMemFunc("AV::AudioStreamBuffer", audioBufferSize, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
        mVideoStream = STREAM_create_view(2, 2, 1, mpVideoStreamBuffer, videoBufferSize);
        mAudioStream = STREAM_create_view(2, 2, 1, mpAudioStreamBuffer, audioBufferSize);
        STREAM_setpriority(mAudioStream, 152, 52);
        STREAM_setpriority(mVideoStream, 152, 52);
        STREAM_setfilter(mVideoStream, 1, 0xFF, 77, 1);
        STREAM_setfilter(mVideoStream, 2, 0, 0, -2);
        if (mbNoAudio == 0) {
            STREAM_setfilter(mAudioStream, 1, 0xFFFF, 17235, 1);
        } else {
            STREAM_setfilter(mAudioStream, 1, 0xFFFF, 17235, -1);
        }
        STREAM_setfilter(mAudioStream, 2, 0, 0, -2);
        int type = mSourceType;
        if (type == 1) {
            mAudioLoad = ASYNCFILE_load(audioSource, RCMP_rcmp_sys.m_DefaultMemDir);
            mVideoLoad = ASYNCFILE_load(videoSource, RCMP_rcmp_sys.m_DefaultMemDir);
        } else if (type == 0) {
            mAudioQueue = STREAM_queuefile(mAudioStream, audioSource, 0, 0);
            mVideoQueue = STREAM_queuefile(mVideoStream, videoSource, 0, 0);
        } else if (type == 2) {
            mVideoQueue = STREAM_queuemem(mVideoStream, mVideoSource, videoDataSize, 0);
            mAudioQueue = STREAM_queuemem(mAudioStream, mAudioSource, audioDataSize, 0);
        }
    } else {
        mbSeparateAudio = 0;
        mpVideoStreamBuffer =
            RCMP_rcmp_sys.AllocMemFunc("AV::VideoStreamBuffer", videoBufferSize, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
        mpAudioStreamBuffer = 0;
        mVideoStream = STREAM_create_view(2, 3, 2, mpVideoStreamBuffer, videoBufferSize);
        mAudioStream = STREAM_taphandle(mVideoStream, 2);
        STREAM_setpriority(mAudioStream, 152, 52);
        STREAM_setpriority(mVideoStream, 152, 52);
        STREAM_setfilter(mVideoStream, 1, 0xFF, 77, 1);
        STREAM_setfilter(mVideoStream, 3, 0, 0, -2);
        if (mbNoAudio == 0) {
            STREAM_setfilter(mVideoStream, 2, 0xFFFF, 17235, 2);
        } else {
            STREAM_setfilter(mVideoStream, 2, 0xFFFF, 17235, -1);
        }
        int type = mSourceType;
        if (type == 1) {
            mVideoLoad = ASYNCFILE_load(videoSource, RCMP_rcmp_sys.m_DefaultMemDir);
        } else if (type == 0) {
            mVideoQueue = STREAM_queuefile(mVideoStream, videoSource, 0, 0);
        } else if (type == 2) {
            mVideoQueue = STREAM_queuemem(mVideoStream, mVideoSource, videoDataSize, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SetSubtitle__14RCMP_AV_PLAYERP22RCMP_AV_SUBTITLE_ARRAY);
#ifdef SKIP_ASM
/**
 * Sets the movie player's subtitle table (+0x70).
 *
 * RCMP_AV_PLAYER::GetSubtitle looks subtitles up in it with RCMP_AV_SUBTITLE_ARRAY::FindSubtitle. Nothing in the code or data calls it.
 *
 * @param table  the subtitle array (two words: entries, count), or 0 for none
 */
void RCMP_AV_PLAYER::SetSubtitle(RCMP_AV_SUBTITLE_ARRAY* table)
{
    mSubtitles = table;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", RCMP_AV_PLAYER__AV_PLAYER);
#ifdef SKIP_ASM
// The file system's options record as the RCMP library was built against it: 0x20 bytes [R] (RCMP_AV_PLAYER__AV_PLAYER asks for
// that size, and FILESYS_getopts copies only as many bytes as the record's size word says). Retail's FILESYSOPTS
// (ealib/filesys.h) adds a table pointer at 0x20; the members before it are the same.
struct RCMP_FILESYSOPTS {
    int size;                           // 0x00 [O] FILESYSOPTS::size
    void* (*malloc)(char*, int, int);   // 0x04 [O] FILESYSOPTS::malloc
    int (*free)(void*);                 // 0x08 [O] FILESYSOPTS::free; [U] frees the loaded movie files
    int settings[5];                    // 0x0C FILESYSOPTS's cdMediaMode .. REAL_filedevice (not read here)
};

extern "C" int FILESYS_getopts(RCMP_FILESYSOPTS* opts);

/**
 * Destroys a movie player: its decoder, audio object, timer, streams and buffers.
 *
 * Deletes the decoder (+0x64, its virtual destructor), the audio object (+0x0) with RCMP_AV_AUDIO__AV_AUDIO,
 * frees the timer (+0x5C), destroys the video STREAM (+0x30) and, with separate audio, the audio STREAM (+0x34). Loaded
 * file data (+0x20, +0x28) is freed through the file system options' free function (FILESYS_getopts); the stream
 * buffers (+0x4, +0x8) and, when flags bit 0 is set, the player itself go to the RCMP free function
 * (RCMP_rcmp_sys.FreeMemFunc).
 *
 * @param flags  bit 0 frees the player itself
 */
extern "C" void RCMP_AV_PLAYER__AV_PLAYER(RCMP_AV_PLAYER* self, int flags)
{
    if (self->mpDecoder != 0) {
        delete self->mpDecoder;
        self->mpDecoder = 0;
    }
    if (self->mpAudio != 0) {
        RCMP_AV_AUDIO__AV_AUDIO(self->mpAudio, 3);
        self->mpAudio = 0;
    }
    if (self->mpTimer != 0) {
        RCMP_rcmp_sys.FreeMemFunc(self->mpTimer);
        self->mpTimer = 0;
    }
    STREAM_destroy(self->mVideoStream);
    self->mVideoStream = 0;
    if (self->mbSeparateAudio != 0) {
        STREAM_destroy(self->mAudioStream);
        self->mAudioStream = 0;
    }
    {
        char* fileData = self->mpVideoFileData;
        if (fileData != 0) {
            RCMP_FILESYSOPTS opts;
            opts.size = sizeof(RCMP_FILESYSOPTS);
            FILESYS_getopts(&opts);
            opts.free(fileData);
            self->mpVideoFileData = 0;
        }
    }
    {
        char* fileData = self->mpAudioFileData;
        if (fileData != 0) {
            RCMP_FILESYSOPTS opts;
            opts.size = sizeof(RCMP_FILESYSOPTS);
            FILESYS_getopts(&opts);
            opts.free(fileData);
            self->mpAudioFileData = 0;
        }
    }
    if (self->mpVideoStreamBuffer != 0) {
        RCMP_rcmp_sys.FreeMemFunc(self->mpVideoStreamBuffer);
        self->mpVideoStreamBuffer = 0;
    }
    if (self->mpAudioStreamBuffer != 0) {
        RCMP_rcmp_sys.FreeMemFunc(self->mpAudioStreamBuffer);
        self->mpAudioStreamBuffer = 0;
    }
    if (flags & 1) {
        RCMP_rcmp_sys.FreeMemFunc(self);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", GetFirstFrame__14RCMP_AV_PLAYERii);
#ifdef SKIP_ASM
// The decoder's get-data function (an RCMP_GetDataFn), under its retail (void*, void*) symbol.
extern "C" int StartSound__13RCMP_AV_AUDIO(RCMP_AV_AUDIO* self);
extern "C" void* SetSpeed__14RCMP_AV_PLAYERi(RCMP_AV_PLAYER*, int);

static inline void* wsAlloc_AE450(RCMP_RCMP_SYSTEM* a, int size)
{
    return a->AllocMemFunc(str_empty_p, size, 0, 0, a->m_DefaultMemDir);
}

static inline bool wsCanAlloc_AE450(RCMP_RCMP_SYSTEM* a)
{
    return a->AllocMemFunc != 0 && a->FreeMemFunc != 0;
}

/**
 * Starts a movie player: finishes loading, creates its decoder, audio and timer, and decodes the first frame.
 *
 * Calls STREAM_setpriority(stream, 151, 51) on both streams. Async loads (+0x24, +0x2C) are released with ASYNCFILE_release
 * and handed to their STREAMs with STREAM_queuemem. Without separate audio the audio handle (+0x3C) is the video one.
 * Unless no-audio is set it allocates the 20-byte audio object (RCMP_AV_AUDIO_AV_AUDIO) at +0x0, and +0x54 records whether its
 * stream opened.
 *
 * It builds the CODEC_IDATA (RCMP_CODEC_IDATA::RCMP_CODEC_IDATA: streamer = &+0x60, which holds the player, get-data RCMP_avGetDataCallback, release
 * RCMP_avReleaseDataCallback) and constructs the 0x1C-byte DECODER (RCMP::DECODER::DECODER) at +0x64, then gets
 * frame 0 with RCMP_DECODER::GetFrame into +0x74. It allocates the 0x18-byte millisecond timer (+0x5C, rate 0x1000),
 * stores the start time in ms (+0x4C)
 * and the offset (+0x40), clears +0x50 and +0x58, starts the audio (RCMP_AV_AUDIO::StartSound) and sets normal speed (RCMP_AV_PLAYER::SetSpeed
 * with 0x1000).
 *
 * The game calls it as RCMP_AV_PLAYER::GetFirstFrame(player, 1, 33) in cMoviePlayer::startPlay.
 *
 * @param framesToBuffer  number of frames the decoder keeps (the CODEC_IDATA frame count)
 * @param timeOffsetMs  milliseconds added to the playback time when choosing the frame (+0x40)
 * @return the first decoded frame (+0x74)
 */
RCMP_FRAME* RCMP_AV_PLAYER::GetFirstFrame(int framesToBuffer, int timeOffsetMs)
{
    STREAM_setpriority(mAudioStream, 151, 51);
    STREAM_setpriority(mVideoStream, 151, 51);
    if (mVideoLoad != 0) {
        int size;
        ASYNCFILE_release(mVideoLoad, (int*)(&mpVideoFileData), &size);
        mVideoQueue = STREAM_queuemem(mVideoStream, mpVideoFileData, size, 0);
    }
    if (mAudioLoad != 0) {
        int size;
        ASYNCFILE_release(mAudioLoad, (int*)(&mpAudioFileData), &size);
        mAudioQueue = STREAM_queuemem(mAudioStream, mpAudioFileData, size, 0);
    }
    if (mbSeparateAudio == 0) {
        mAudioQueue = mVideoQueue;
    }
    if (mbNoAudio == 0) {
        RCMP_AV_AUDIO* audio = RCMP_AV_AUDIO_AV_AUDIO((RCMP_AV_AUDIO*)wsAlloc_AE450(&RCMP_rcmp_sys, sizeof(RCMP_AV_AUDIO)),
                                             mAudioStream, mAudioQueue);
        mpAudio = audio;
        mbTrackingAudio = audio->mStream >= 0;
    } else {
        mbTrackingAudio = 0;
    }
    mpDecoder = 0;
    if (wsCanAlloc_AE450(&RCMP_rcmp_sys)) {
        mStreamer.m_Streamer = this;
        RCMP_CODEC_IDATA idata(&mStreamer, RCMP_avGetDataCallback,
                               (RCMP_ReleaseDataFn)RCMP_avReleaseDataCallback, framesToBuffer);
        mpDecoder = new RCMP_DECODER(&idata);
    }
    mCurrFrame = mpDecoder->GetFrame(0);
    RCMP_AV_MS_TIMER* msTimer = (RCMP_AV_MS_TIMER*)wsAlloc_AE450(&RCMP_rcmp_sys, sizeof(RCMP_AV_MS_TIMER));
    msTimer->m_AccTime = 0;
    msTimer->m_OldTime = TIMER_gettick();
    msTimer->m_Speed = 0x1000;
    mpTimer = msTimer;
    RCMP_AV_MS_TIMER_Update((sClk*)msTimer);
    unsigned int ms = (unsigned int)(msTimer->m_AccTime * 1000) / (unsigned int)TIMER_getfrequency();
    mTimeOffsetMs = timeOffsetMs;
    mOldAudioTime = 0;
    mFilteredError = 0;
    mStartTimeMs = ms;
    if (mpAudio != 0) {
        mpAudio->StartSound();
    }
    SetSpeed(0x1000);
    return mCurrFrame;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", GetFrame__14RCMP_AV_PLAYERf);
#ifdef SKIP_ASM
/**
 * Decodes up to a goal frame and returns the movie player's current frame.
 *
 * Stores the goal at +0x48, asks the decoder (+0x64) for that frame with RCMP_DECODER::GetFrame (goal converted by
 * fptoui) into +0x74, and stores the decoder's current frame number (RCMP_DECODER::GetCurrentFrameNumber) at +0x44.
 *
 * @param position  the goal frame number
 * @return the frame object (+0x74), or 0
 */
RCMP_FRAME* RCMP_AV_PLAYER::GetFrame(float position)
{
    mGoalFrame = position;
    mCurrFrame = mpDecoder->GetFrame(fptoui(position));
    mCurrentFrameNumber = mpDecoder->GetCurrentFrameNumber();
    return mCurrFrame;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", GetSubtitle__14RCMP_AV_PLAYER);
#ifdef SKIP_ASM
/**
 * Returns the subtitle that applies to the movie player's current frame.
 *
 * With a subtitle table (+0x70) it searches it with RCMP_AV_SUBTITLE_ARRAY::FindSubtitle, by the decoder's current frame number (+0x44) when a
 * frame is decoded (+0x74), else by the goal frame (+0x48). Nothing in the code or data calls it.
 *
 * @return the subtitle entry, or 0 without a table
 */
RCMP_AV_SUBTITLE* RCMP_AV_PLAYER::GetSubtitle()
{
    if (mSubtitles != 0) {
        if (mCurrFrame != 0) {
            return mSubtitles->FindSubtitle(mCurrentFrameNumber);
        }
        return mSubtitles->FindSubtitle(fptoui(mGoalFrame));
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", IsTimeForDecode__14RCMP_AV_PLAYER);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" unsigned int SyncedAudioTime__14RCMP_AV_PLAYER(RCMP_AV_PLAYER* self);

/**
 * Tells whether the movie player is due to decode its next frame.
 *
 * Computes the goal frame as (RCMP_AV_PLAYER::SyncedAudioTime's synced time + the offset at +0x40) * 0.001 * the decoder's frame rate
 * (RCMP_DECODER::GetFrameRate), stores it at +0x48, and compares it with the current frame number (+0x44) plus 1.
 *
 * @return true when the goal frame has reached the next frame
 */
bool RCMP_AV_PLAYER::IsTimeForDecode()
{
    unsigned int elapsed = SyncedAudioTime();
    float rate = mpDecoder->GetFrameRate();
    mGoalFrame = (float)(elapsed + mTimeOffsetMs) * 0.001f * rate;
    if (mGoalFrame < (float)mCurrentFrameNumber + 1.0f)
        return false;
    return true;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", IsAudioFinished__14RCMP_AV_PLAYER);
#ifdef SKIP_ASM
extern "C" bool IsAudioFinished__13RCMP_AV_AUDIO(RCMP_AV_AUDIO* audio);

/**
 * Tells whether the movie player's audio has finished.
 *
 * Asks the audio object (+0x0) with RCMP_AV_AUDIO::IsAudioFinished.
 *
 * @return RCMP_AV_AUDIO::IsAudioFinished's answer, or 1 when there is no audio object
 */
int RCMP_AV_PLAYER::IsAudioFinished()
{
    RCMP_AV_AUDIO* audio = mpAudio;
    int result = 1;
    if (audio != 0) {
        result = audio->IsAudioFinished();
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SetSpeed__14RCMP_AV_PLAYERi);
#ifdef SKIP_ASM
extern "C" int SetSpeed__13RCMP_AV_AUDIOi(RCMP_AV_AUDIO* self, int v);

/**
 * Sets the movie player's playback speed (0x1000 is normal, 0 pauses).
 *
 * Clamps the speed to 0x4000, passes it to the audio object (RCMP_AV_AUDIO::SetSpeed), then updates the timer (+0x5C): it adds
 * the ticks since the last update (TIMER_gettick) to the 64-bit accumulator, scaled by the old rate / 0x1000, and
 * stores the new rate and time.
 *
 * @param speed  the new speed in 1/0x1000 units
 * @return 0
 */
void* RCMP_AV_PLAYER::SetSpeed(int speed)
{
    if ((unsigned int)speed > 0x4000) {
        speed = 0x4000;
    }
    int newRate = speed;
    if (mpAudio != 0) {
        mpAudio->SetSpeed(newRate);
    }
    RCMP_AV_MS_TIMER* timer = mpTimer;
    unsigned int now = TIMER_gettick();
    if (timer->m_Speed == 0x1000) {
        timer->m_AccTime += (ulong)(now - timer->m_OldTime);
    } else {
        timer->m_AccTime += ((ulong)timer->m_Speed * (ulong)(now - timer->m_OldTime)) >> 12;
    }
    timer->m_Speed = newRate;
    timer->m_OldTime = now;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", Pause__14RCMP_AV_PLAYER);
#ifdef SKIP_ASM
/**
 * Pauses the movie player (speed 0).
 *
 * Calls RCMP_AV_PLAYER::SetSpeed(self, 0). The game's movie code calls it from cMoviePlayer::startPlay and cMoviePlayer::asyncPause.
 *
 * @return RCMP_AV_PLAYER::SetSpeed's result (0)
 */
void* RCMP_AV_PLAYER::Pause()
{
    return this->SetSpeed(0);
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", UnPause__14RCMP_AV_PLAYER);
#ifdef SKIP_ASM
/**
 * Resumes the movie player at normal speed (0x1000).
 *
 * Calls RCMP_AV_PLAYER::SetSpeed(self, 0x1000). The game's movie code calls it from cMoviePlayer::startPlay and cMoviePlayer::asyncResume.
 *
 * @return RCMP_AV_PLAYER::SetSpeed's result (0)
 */
void* RCMP_AV_PLAYER::UnPause()
{
    return this->SetSpeed(0x1000);
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SetVol__14RCMP_AV_PLAYERi);
#ifdef SKIP_ASM
extern "C" int SetVol__13RCMP_AV_AUDIOi(RCMP_AV_AUDIO* audio, int volume);

/**
 * Sets the movie player's audio volume.
 *
 * Forwards the volume to the audio object (+0x0) with RCMP_AV_AUDIO::SetVol. Nothing in the code or data calls it.
 *
 * @param volume  the new volume
 * @return RCMP_AV_AUDIO::SetVol's result, or 0 without audio
 */
int RCMP_AV_PLAYER::SetVol(int volume)
{
    RCMP_AV_AUDIO* audio;
    int result;

    audio = mpAudio;
    result = 0;
    if (audio != 0) {
        result = audio->SetVol(volume);
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SyncedAudioTime__14RCMP_AV_PLAYER);
#ifdef SKIP_ASM
/**
 * Returns the movie player's playback time in ms, kept in step with the audio.
 *
 * Updates the timer (+0x5C, RCMP_AV_MS_TIMER_Update) and converts its tick count to ms (ticks * 1000 / TIMER_getfrequency), minus the
 * start time at +0x4C. With audio (+0x54) it reads the audio stream's current request (SNDSTRM_status on the audio
 * object's handle), its play position in ms (SNDSTRM_requeststatus) minus SNDPROFILE_outputlatency, all between SNDSYS_entercritical and
 * SNDSYS_leavecritical. When that position is newer than the last one (+0x50) it feeds the difference into a filtered drift
 * (+0x58, drift - drift/8 + error); once |drift| exceeds 264 it moves the start time by drift/8 and clears the drift.
 *
 * Its only caller is RCMP_AV_PLAYER::IsTimeForDecode.
 *
 * @return the playback time in ms
 */
unsigned int RCMP_AV_PLAYER::SyncedAudioTime()
{
    SNDREQUESTSTATUS requestStatus;
    SNDSTREAMSTATUS streamStatus;
    RCMP_AV_MS_TIMER* msTimer = mpTimer;
    RCMP_AV_MS_TIMER_Update((sClk*)msTimer);
    unsigned int ms = (unsigned int)(msTimer->m_AccTime * 1000) / (unsigned int)TIMER_getfrequency();
    int res = ms - mStartTimeMs;
    if (mbTrackingAudio != 0) {
        SNDSYS_entercritical();
        SNDSTRM_status(mpAudio->mStream, (int*)(&streamStatus));
        SNDSTRM_requeststatus(streamStatus.currentrequest, (int*)(&requestStatus));
        SNDSYS_leavecritical();
        int audioMs = requestStatus.currenttime - SNDPROFILE_outputlatency();
        if (mOldAudioTime < audioMs) {
            mOldAudioTime = audioMs;
            mFilteredError = mFilteredError - mFilteredError / 8 + (audioMs - res);
            int av = -mFilteredError;
            if (av < mFilteredError) av = mFilteredError;
            if (av > 264) {
                mStartTimeMs -= mFilteredError / 8;
                mFilteredError = 0;
                res = ms - mStartTimeMs;
            }
        }
    }
    return res;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", getVideoChunk__14RCMP_AV_PLAYERPQ24RCMP7DECODERPP10RCMP_CHUNK);
#ifdef SKIP_ASM
extern "C" PS2_SONY_CODEC_INTERNAL* RCMP_createSonyCodec();

static inline unsigned int le32_AEAD0(unsigned char* p)
{
    return (p[3] << 24) | (p[2] << 16) | (p[1] << 8) | p[0];
}

// The body's C name; RCMP_avGetDataCallback calls it as the member RCMP_AV_PLAYER::getVideoChunk.
/**
 * Fetches the next video chunk from the movie player's stream for the decoder.
 *
 * The decoder's get-data function (reached through RCMP_avGetDataCallback). It pulls blocks from the video STREAM (+0x30) with
 * STREAM_get, running SYNCTASK_run(0) between tries, until one whose big-endian tag RCMP_isMpegChunkTag accepts; other
 * blocks go back with STREAM_release, and it gives up when STREAM_isendofstream says the stream is done. For a match it
 * allocates a 12-byte CHUNK (RCMP_CHUNK_CHUNK) holding the block, its data after the 8-byte header and the little-endian
 * size at +4.
 *
 * If the decoder has no codec yet it creates one (RCMP_createSonyCodec) and chooses it with
 * RCMP_DECODER::ChooseCodec, freeing it with RCMP_DECODER::FreeChosenCodec unless the codec reports the stream
 * usable (RCMP::USEABLE). Quirks: the kind-2 branch (data without header) is unreachable, and the tag
 * copied into a local name buffer is never used.
 *
 * @param decoder  the RCMP DECODER asking for data
 * @param out  receives the new CHUNK, or 0
 */
void RCMP_AV_PLAYER::getVideoChunk(RCMP_DECODER* decoder, RCMP_CHUNK** out)
{
    int kind = 0;
    int videoStream = mVideoStream;
    *out = 0;
    for (;;) {
        unsigned char* blockData = (unsigned char*)STREAM_get(videoStream);
        SYNCTASK_run(0);
        if (blockData != 0) {
            unsigned int tag = (blockData[0] << 24) | (blockData[1] << 16) | (blockData[2] << 8) | blockData[3];
            if (RCMP_isMpegChunkTag(tag))
                kind = 3;
            if (kind != 0) {
                RCMP_CHUNK* newChunk = (RCMP_CHUNK*)RCMP_CHUNK_CHUNK(
                    RCMP_rcmp_sys.AllocMemFunc("", sizeof(RCMP_CHUNK), 0, 0, RCMP_rcmp_sys.m_DefaultMemDir));
                *out = newChunk;
                newChunk->m_UserChunkData = blockData;
                if (kind == 2) {
                    unsigned int size = le32_AEAD0(blockData + 4);
                    newChunk->m_DataToDecode = blockData;
                    newChunk->m_DataToDecodeSize = size;
                } else {
                    unsigned int size = le32_AEAD0(blockData + 4);
                    newChunk->m_DataToDecode = blockData + 8;
                    newChunk->m_DataToDecodeSize = size;
                }
                if (decoder->m_codec != 0)
                    return;
                if (kind != 3)
                    return;
                if (decoder->ChooseCodec(RCMP_createSonyCodec(), newChunk) != RCMP::USEABLE)
                    decoder->FreeChosenCodec();
                return;
            }
            union {
                unsigned int tag;
                char text[8];
            } name;
            name.tag = tag;
            name.text[4] = 0;
            STREAM_release(videoStream, (struct STREAMCHUNKHDR*)blockData);
        }
        if (STREAM_isendofstream(videoStream))
            return;
    }
}
#endif

//99.44%
INCLUDE_ASM("ealib/seg_2AEDC0", RCMP_avGetDataCallback__FPvT0);
#ifdef SKIP_ASM
/**
 * Forwards the decoder's get-data call to RCMP_AV_PLAYER::getVideoChunk.
 *
 * Installed by RCMP_AV_PLAYER::GetFirstFrame as the CODEC_IDATA get-data function: @p streamer is the player's +0x60,
 * which holds the player.
 *
 * @param decoder  the decoder asking for data
 * @param streamer  the streamer: holds the player
 * @param out  where the chunk goes
 */
void RCMP_avGetDataCallback(RCMP_DECODER* decoder, RCMP_STREAMER* streamer, RCMP_CHUNK** out)
{
    ((RCMP_AV_PLAYER*)streamer->m_Streamer)->getVideoChunk(decoder, out);
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", releaseVideoChunk__14RCMP_AV_PLAYERP10RCMP_CHUNK);
#ifdef SKIP_ASM
/**
 * Releases a video chunk: returns its block to the stream and frees the CHUNK.
 *
 * Hands the CHUNK's block (m_UserChunkData) back to the video STREAM (+0x30) with STREAM_release, then frees the CHUNK
 * with the RCMP free function (RCMP_rcmp_sys.FreeMemFunc). Likely bug: it reads the CHUNK before checking it for null.
 *
 * @param chunk  the CHUNK
 */
void RCMP_AV_PLAYER::releaseVideoChunk(RCMP_CHUNK* chunk)
{
    STREAM_release(mVideoStream, (struct STREAMCHUNKHDR*)chunk->m_UserChunkData);
    if (chunk != 0) {
        RCMP_rcmp_sys.FreeMemFunc(chunk);
    }
}
#endif

//99.38%
INCLUDE_ASM("ealib/seg_2AEDC0", RCMP_avReleaseDataCallback__FPvT0i);
#ifdef SKIP_ASM
/**
 * Forwards the decoder's release-data call to RCMP_AV_PLAYER::releaseVideoChunk.
 *
 * Installed by RCMP_AV_PLAYER::GetFirstFrame as the CODEC_IDATA release function; context points at the player pointer.
 *
 * @param context  the streamer: address of the player pointer
 * @param chunk  the CHUNK to release
 */
void RCMP_avReleaseDataCallback(void* self, void* context, int chunk)
{
    // ORIGINAL-PTR: the retail symbol RCMP_avReleaseDataCallback__FPvT0i mangles the chunk parameter as int, so the original
    // converted it back to the CHUNK pointer too
    ((RCMP_AV_PLAYER*)((RCMP_STREAMER*)context)->m_Streamer)->releaseVideoChunk((RCMP_CHUNK*)chunk);
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", RCMP_AV_AUDIO_AV_AUDIO);
#ifdef SKIP_ASM
extern "C" int SNDSTRM_createFromFileStream(int a, SNDPLAYOPTS* desc, int b, int c, void* mem, int size);

/**
 * Constructs the movie player's audio object and opens its audio stream.
 *
 * When SNDSYS_isInstalled returns 0 it only calls DEBUG_breakIfEnabled (a debug break). Otherwise it fills a descriptor with
 * SNDplaysetdef, allocates the "AV_audiobuff" buffer sized by SNDSTRM_overheadtap(1, 0x1E) at +0x4, opens the stream with
 * SNDSTRM_createFromFileStream (handle at +0xC), queues the source with SNDSTRM_queueFileRequest (request at +0x10) and sets +0x0 to 1.0f. The
 * object is 20 bytes; RCMP_AV_PLAYER::GetFirstFrame allocates it.
 *
 * @param sourceStream  the audio STREAM
 * @param sourceHandle  the audio source handle to queue
 * @return self
 */
extern "C" RCMP_AV_AUDIO* RCMP_AV_AUDIO_AV_AUDIO(RCMP_AV_AUDIO* self, int sourceStream, int sourceHandle)
{
    SNDPLAYOPTS desc;
    if (SNDSYS_isInstalled() == 0) {
        DEBUG_breakIfEnabled();
    } else {
        self->mpBuffer = 0;
        self->mRequest = -1;
        self->mStream = -1;
        SNDplaysetdef((struct SNDPLAYOPTS*)(&desc));
        int size = SNDSTRM_overheadtap(1, 0x1E);
        void* mem = RCMP_rcmp_sys.AllocMemFunc("AV::audiobuff", size, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
        self->mpBuffer = mem;
        int streamHandle = SNDSTRM_createFromFileStream(sourceStream, &desc, 1, 0x1E, mem, size);
        self->mStream = streamHandle;
        self->mRequest = SNDSTRM_queueFileRequest(streamHandle, -1, sourceHandle);
        self->mVolume = 1.0f;
    }
    return self;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", RCMP_AV_AUDIO__AV_AUDIO);
#ifdef SKIP_ASM
/**
 * Destroys the movie player's audio object.
 *
 * When the buffer (+0x4) exists it closes the stream (+0xC) with SNDSTRM_destroy and frees the buffer; with flags bit 0
 * it frees the object too (RCMP_rcmp_sys.FreeMemFunc). Called by RCMP_AV_PLAYER__AV_PLAYER.
 *
 * @param flags  bit 0 frees the object itself
 */
extern "C" void RCMP_AV_AUDIO__AV_AUDIO(RCMP_AV_AUDIO* self, int flags)
{
    if (self->mpBuffer != 0) {
        SNDSTRM_destroy(self->mStream);
        RCMP_rcmp_sys.FreeMemFunc(self->mpBuffer);
        self->mpBuffer = 0;
    }
    if (flags & 1) {
        RCMP_rcmp_sys.FreeMemFunc(self);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SetSpeed__13RCMP_AV_AUDIOi);
#ifdef SKIP_ASM
/**
 * Sets the audio object's playback speed.
 *
 * Calls SNDSTRM_pitchmult on the stream handle (+0xC) between SNDSYS_entercritical and SNDSYS_leavecritical. Called by RCMP_AV_PLAYER::SetSpeed.
 *
 * @param speed  the speed in 1/0x1000 units
 * @return SNDSTRM_pitchmult's result, or 0 without a stream
 */
int RCMP_AV_AUDIO::SetSpeed(int speed)
{
    int result;
    if (mStream != -1) {
        SNDSYS_entercritical();
        result = SNDSTRM_pitchmult(mStream, speed);
        SNDSYS_leavecritical();
        return result;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", StartSound__13RCMP_AV_AUDIO);
#ifdef SKIP_ASM
/**
 * Starts the audio object's queued request.
 *
 * Calls SNDSTRM_modifyhold(request (+0x10), 0) between SNDSYS_entercritical and SNDSYS_leavecritical. Called by RCMP_AV_PLAYER::GetFirstFrame.
 *
 * @return SNDSTRM_modifyhold's result, or 0 without a request
 */
int RCMP_AV_AUDIO::StartSound()
{
    int result;
    if (mRequest != -1) {
        SNDSYS_entercritical();
        result = SNDSTRM_modifyhold(mRequest, 0);
        SNDSYS_leavecritical();
        return result;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SetVol__13RCMP_AV_AUDIOi);
#ifdef SKIP_ASM
/**
 * Sets the audio object's volume.
 *
 * Calls SNDSTRM_setVolume on the stream handle (+0xC) between SNDSYS_entercritical and SNDSYS_leavecritical. Called by RCMP_AV_PLAYER::SetVol.
 *
 * @param volume  the new volume
 * @return SNDSTRM_setVolume's result, or 0 without a stream
 */
int RCMP_AV_AUDIO::SetVol(int volume)
{
    int result;

    if (mStream != -1) {
        SNDSYS_entercritical();
        result = SNDSTRM_setVolume(mStream, volume);
        SNDSYS_leavecritical();
        return result;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", IsAudioFinished__13RCMP_AV_AUDIO);
#ifdef SKIP_ASM
/**
 * Tells whether the audio object's stream has finished playing.
 *
 * Reads the stream's status (SNDSTRM_status on +0xC) and its current request's status (SNDSTRM_requeststatus), between
 * SNDSYS_entercritical and SNDSYS_leavecritical. Called by RCMP_AV_PLAYER::IsAudioFinished.
 *
 * @return true when the request has no time left (third status word 0), false otherwise or when a query fails
 */
bool RCMP_AV_AUDIO::IsAudioFinished()
{
    SNDREQUESTSTATUS b;
    SNDSTREAMSTATUS a;
    SNDSYS_entercritical();
    if (SNDSTRM_status(mStream, (int*)(&a)) >= 0 && SNDSTRM_requeststatus(a.currentrequest, (int*)(&b)) >= 0) {
        SNDSYS_leavecritical();
        return b.timetoend == 0;
    }
    SNDSYS_leavecritical();
    return false;
}
#endif


//100%
INCLUDE_ASM("ealib/seg_2AEDC0", AV_SUBTITLE_ARRAY__22RCMP_AV_SUBTITLE_ARRAY);
#ifdef SKIP_ASM
/**
 * Constructs an empty subtitle array (no entries, count 0).
 *
 * Nothing in the code or data calls it.
 *
 * @return table
 */
void * RCMP_AV_SUBTITLE_ARRAY::AV_SUBTITLE_ARRAY()
{
    mSubTitle = 0;
    mNumberOfSubtitle = 0;
    return ((void*)this);
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", RCMP_AV_SUBTITLE_ARRAY__AV_SUBTITLE_ARRAY);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
inline void RCMP_AV_SUBTITLE::operator delete[](void* p) { RCMP_rcmp_sys.FreeMemFunc(p); }

/**
 * Destroys a subtitle array: deletes its entries and clears the count.
 *
 * Runs delete[] on the entries (0x34-byte elements, freed through RCMP_rcmp_sys's free function) and nulls the pointer;
 * with flags bit 0 frees the array itself. Nothing in the code or data calls it.
 *
 * @param flags  bit 0 frees the array itself
 */
extern "C" void RCMP_AV_SUBTITLE_ARRAY__AV_SUBTITLE_ARRAY(RCMP_AV_SUBTITLE_ARRAY* self, int flags)
{
    if (self->mSubTitle) {
        delete[] self->mSubTitle;
        self->mSubTitle = 0;
    }
    self->mNumberOfSubtitle = 0;
    if (flags & 1) RCMP_rcmp_sys.FreeMemFunc(self);
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", Init__22RCMP_AV_SUBTITLE_ARRAYUiiiii);
#ifdef SKIP_ASM
extern "C" void* AV_SUBTITLE__16RCMP_AV_SUBTITLE(RCMP_AV_SUBTITLE*);
extern "C" void f03A8_F0C8(void*, int) __asm__("RCMP_AV_SUBTITLE_SetPosX");
// g++ 2.95's array-new block for the subtitles: the element count in a 0x10-byte header, then the elements (the
// operator delete[] of RCMP_AV_SUBTITLE reads the count back).
struct RCMP_AV_SUBTITLE_NEWBLOCK {
    unsigned int count;                 // 0x00
    int pad04[3];
    RCMP_AV_SUBTITLE elements[1];       // 0x10
};

/**
 * Fills a subtitle array with a number of default subtitles at one position and size.
 *
 * Allocates count AV_SUBTITLEs (array new with a 0x10-byte count header, tag str_empty_q) and constructs each with
 * RCMP_AV_SUBTITLE::AV_SUBTITLE, sets the first one's frame number to 0 (RCMP_AV_SUBTITLE::SetFrameNumber), then gives each the position (RCMP_AV_SUBTITLE_SetPosX,
 * RCMP_AV_SUBTITLE::SetPosY), size (RCMP_AV_SUBTITLE::SetWidth, RCMP_AV_SUBTITLE::SetHeight) and its index as string id (RCMP_AV_SUBTITLE::SetStrID). It does not free
 * earlier entries. Nothing in the code or data calls it.
 *
 * @param count  number of subtitles
 * @param posX  x position
 * @param posY  y position
 * @param width  width
 * @param height  height
 */
void RCMP_AV_SUBTITLE_ARRAY::Init(unsigned int count, int posX, int posY, int width, int height)
{
    RCMP_AV_SUBTITLE_NEWBLOCK* raw;
    RCMP_AV_SUBTITLE* arr;
    RCMP_AV_SUBTITLE* subtitle;
    int i;
    unsigned int k;

    i = count - 1;
    raw = (RCMP_AV_SUBTITLE_NEWBLOCK*)RCMP_rcmp_sys.AllocMemFunc("", count * sizeof(RCMP_AV_SUBTITLE) + 0x10,
                                                                 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
    arr = raw->elements;
    raw->count = count;
    subtitle = arr;
    if (count != 0) {
        do {
            i--;
            subtitle->AV_SUBTITLE();
            subtitle++;
        } while (i != -1);
    }
    mSubTitle = arr;
    mNumberOfSubtitle = count;
    if (count != 0) {
        arr->SetFrameNumber(0);
    }
    for (k = 0; k < mNumberOfSubtitle; k++) {
        f03A8_F0C8(&mSubTitle[k], posX);
        mSubTitle[k].SetPosY(posY);
        mSubTitle[k].SetWidth(width);
        mSubTitle[k].SetHeight(height);
        mSubTitle[k].SetStrID(k);
    }
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", GetSubtitle__22RCMP_AV_SUBTITLE_ARRAYUi);
#ifdef SKIP_ASM
/**
 * Returns a subtitle array's entry by index.
 *
 * Likely bug: the bound test is count < index, so index == count returns the address one past the last entry. Nothing
 * in the code or data calls it.
 *
 * @param i  the entry index
 * @return the entry (0x34-byte stride), or 0 when index > count
 */
RCMP_AV_SUBTITLE* RCMP_AV_SUBTITLE_ARRAY::GetSubtitle(unsigned int i)
{
    if (mNumberOfSubtitle < i) {
        return 0;
    }
    return &mSubTitle[i];
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", FindSubtitle__22RCMP_AV_SUBTITLE_ARRAYUi);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/**
 * Finds the subtitle shown at a frame: the last entry whose frame number is below it.
 *
 * Binary-searches the entries by their frame number (mFrameNumber), which must be ascending, and clamps the result to
 * the array. Called by RCMP_AV_PLAYER::GetSubtitle with the movie player's current frame.
 *
 * @param key  the frame number
 * @return the entry, or 0 for an empty array
 */
RCMP_AV_SUBTITLE* RCMP_AV_SUBTITLE_ARRAY::FindSubtitle(unsigned int key)
{
    if (mNumberOfSubtitle == 0) {
        return 0;
    }
    int hi = mNumberOfSubtitle;
    RCMP_AV_SUBTITLE* arr = mSubTitle;
    int lo = -1;
    while (hi - lo >= 2) {
        int mid = (hi + lo) / 2;
        if (key <= arr[mid].mFrameNumber) {
            hi = mid;
        } else {
            lo = mid;
        }
    }
    int i = hi - 1;
    if (i < 0) i = 0;
    i = (i < (int)mNumberOfSubtitle - 1) ? i : (int)mNumberOfSubtitle - 1;
    return &arr[i];
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", GetNumberOfSubtitle__22RCMP_AV_SUBTITLE_ARRAY);
#ifdef SKIP_ASM
/**
 * Returns a subtitle array's entry count.
 *
 * Nothing in the code or data calls it.
 *
 * @return the count (+0x4)
 */
int RCMP_AV_SUBTITLE_ARRAY::GetNumberOfSubtitle()
{
    return ((int)mNumberOfSubtitle);
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SkipWhiteSpace);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/**
 * Skips leading whitespace in a text span.
 *
 * Advances the text pointer past characters whose _ctype_ + 1 class byte has bit 3 (space) set and shortens the length
 * to match. Used by FindFirstCommand in the subtitle-file parser.
 *
 * @param pp  in/out: the text pointer
 * @param plen  in/out: the remaining length
 */
extern "C" void SkipWhiteSpace(char** pp, unsigned int* plen)
{
    unsigned int i;
    char* String = *pp;
    for (i = 0; i < *plen && ((_ctype_ + 1)[String[i]] & 8) != 0; i++) {
    }
    *pp = String + i;
    *plen -= i;
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", MyStrCmpi);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

static inline int to_lower_3AF378(int c) { if ((_ctype_ + 1)[c] & 1) return c + 0x20; return c; }
/**
 * Compares two strings ignoring case.
 *
 * Lowers characters whose _ctype_ + 1 class byte has bit 0 (upper case) by adding 0x20. Quirk: the difference is summed,
 * and once a string ends it returns the raw difference of the last characters. Used by FindJust.
 *
 * @param lhs  first string
 * @param rhs  second string
 * @return 0 when equal, else the first nonzero difference
 */
extern "C" int MyStrCmpi(const char* lhs, const char* rhs)
{
    int i;
    int diff;
    diff = 0;
    i = 0;
    while (lhs[i] != 0 && rhs[i] != 0) {
        diff += to_lower_3AF378(lhs[i]) - to_lower_3AF378(rhs[i]);
        if (diff != 0) {
            return diff;
        }
        i++;
    }
    return lhs[i] - rhs[i];
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/seg_2AEDC0", FindJust);
#ifdef SKIP_ASM
// The keyword table and its values, copied into locals by value (as an initialised local array would be).
struct sJustifyNames { const char* e[5]; };
struct sJustifyValues { unsigned int e[5]; };
extern const sJustifyNames D_00495290;
extern const sJustifyValues D_004952A8;

/**
 * Parses a justification keyword (RIGHT, TOP, CENTER, LEFT, BOTTOM) into its value.
 *
 * Temporarily ends the word at the first tab or carriage return, compares it case-insensitively (MyStrCmpi) with
 * the names in D_00495290 and returns the matching value from D_004952A8 (0..4, the order of On Tour's AV_SUBTITLE
 * JUSTIFY_ENUM), then restores the character. Used by the subtitle-file parser func_003AF7F0 for JUSTIFY_X and
 * JUSTIFY_Y.
 *
 * @param text  the text, modified temporarily
 * @param len  its length
 * @return the justification value, or 0xFFFFFFFF for an unknown word
 */
extern "C" unsigned int FindJust(char* text, unsigned int len)
{
    unsigned int i;
    char ch = '\t';
    unsigned int justify;
    unsigned int j;

    for (i = 0; i < len; i++) {
        char curChar = text[i];
        if (curChar == '\t' || curChar == '\r') {
            text[i] = 0;
            ch = curChar;
            break;
        }
    }
    sJustifyNames names = D_00495290;
    sJustifyValues vals = D_004952A8;
    justify = 0xFFFFFFFF;
    for (j = 0; j < 5; j++) {
        if (MyStrCmpi(names.e[j], text) == 0) {
            justify = vals.e[j];
            break;
        }
    }
    if (i != len) {
        text[i] = ch;
    }
    return justify;
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", ReadNumber);
#ifdef SKIP_ASM
// PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t/uint64_t off-PS2.
extern "C" long strtol(unsigned char *s, unsigned char **end, int base);

/**
 * Parses a decimal integer from a text span and advances past it.
 *
 * Temporarily ends the text at the first tab or newline, converts with strtol (base 10), shortens the length by the
 * characters read, then restores the character. Quirk: the restore compares the found position with the already
 * shortened length. Used by the subtitle-file parser func_003AF7F0 for numeric keywords.
 *
 * @param pp  in: the text pointer (not advanced)
 * @param plen  in/out: the remaining length
 * @param out  receives the value
 * @return true when a number was read
 */
extern "C" bool ReadNumber(unsigned char **pp, unsigned int *plen, int *out) {
    unsigned int i;
    int ch = 9;
    unsigned char *end;
    long value;

    for (i = 0; i < *plen; i++) {
        unsigned char curChar = (*pp)[i];
        if ((unsigned int)(curChar - 9) < 2U) {
            ch = (signed char)curChar;
            (*pp)[i] = 0;
            break;
        }
    }
    value = strtol(*pp, &end, 10);
    *plen = *plen - (end - *pp);
    if (i != *plen) {
        (*pp)[i] = (unsigned char)ch;
    }
    if (end == *pp) {
        return false;
    }
    *out = (int)value;
    return true;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/seg_2AEDC0", FindFirstCommand);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/**
 * Finds the first of several keywords in a text span and moves past it.
 *
 * Skips leading whitespace (SkipWhiteSpace), then for each position tries every keyword in order; on the first match it
 * sets the text pointer just after it, shortens the length and reports the keyword index. Without a match (or without
 * text) it clears pointer and length and reports 0xFFFFFFFF. Used by the subtitle-file parser func_003AF7F0.
 *
 * @param ps  in/out: the text pointer
 * @param plen  in/out: the remaining length
 * @param words  the keywords
 * @param lens  their lengths
 * @param nwords  number of keywords
 * @param outIdx  receives the matched index or 0xFFFFFFFF
 */
extern "C" void FindFirstCommand(char** ps, unsigned int* plen, char** words, unsigned int* lens, unsigned int nwords, unsigned int* outIdx)
{
    char* text = *ps;
    if (text == 0) {
        *ps = 0;
        *plen = 0;
        *outIdx = 0xFFFFFFFF;
        return;
    }
    SkipWhiteSpace(&text, plen);
    for (unsigned int i = 0; i < *plen; i++) {
        for (unsigned int k = 0; k < nwords; k++) {
            unsigned int j;
            for (j = 0; j < lens[k] && i + j < *plen && words[k][j] == text[i + j]; j++) {
            }
            if (j == lens[k]) {
                unsigned int consumed = i + j;
                *ps = text + consumed;
                *plen -= consumed;
                *outIdx = k;
                return;
            }
        }
    }
    *ps = 0;
    *plen = 0;
    *outIdx = 0xFFFFFFFF;
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", func_003AF7F0);
#ifdef SKIP_ASM
extern "C" unsigned int strlen(const char* s);

// The 13 column names of a subtitle file (D_00495340), in the order of the switch below.
struct sSubtitleColumns {
    char* e[13];
};
extern const sSubtitleColumns D_00495340;

// The row before r, whose values stand in for a column without a value (the first row stands in for itself).
static inline int PrevRow(int r)
{
    return (r - 1 >= 0) ? r - 1 : 0;
}

// FAKEMATCH: the last loop stands in a `do { } while (0)`; plain form 99.04%. It behaves like the plain form.
/**
 * Fills a subtitle array from a tab-separated text (a spreadsheet's export). On Tour's name for it is
 * RCMP::AV_SUBTITLE_ARRAY::Init(Data, DataSize); the names of the locals are from there.
 *
 * Finds the first line that has one of the 13 column names, allocates one subtitle for each line after it, and notes
 * in which column each name stands. Then it reads the lines: a number per cell (ReadNumber), a word for the two
 * justifications (FindJust). A cell without a value takes the value of the row before, and each new row starts as a
 * copy of the row before. The text is changed for a moment (a cell is ended with a 0) and put back. Without a header
 * line the array is empty. Nothing in the code or data calls it.
 *
 * @param self      the array; entries it has are not freed
 * @param File      the text
 * @param DataSize  its length
 */
extern "C" void func_003AF7F0(RCMP_AV_SUBTITLE_ARRAY* self, char* File, unsigned int DataSize)
{
    unsigned int i;
    int FirstRow = -1;
    int MaxRows = 0;
    const char Tab = '\t';
    const char LineFeed = '\n';
    int FrameColumn = -1;
    int StringIDColumn = -1;
    int WidthColumn = -1;
    int HeightColumn = -1;
    int JustifyColumnX = -1;
    int JustifyColumnY = -1;
    int ShapeColumn = -1;
    int XColumn = -1;
    int YColumn = -1;
    int AColumn = -1;
    int RColumn = -1;
    int GColumn = -1;
    int BColumn = -1;
    unsigned int FoundCommandID;
    sSubtitleColumns Commands = D_00495340;
    unsigned int CommandsStrLen[13];
    bool FirstCol;
    char backup;
    char* s;
    for (i = 0; i < 13; i++) {
        CommandsStrLen[i] = strlen(Commands.e[i]);
    }
    backup = 0;
    FirstCol = true;
    for (i = 0; i < DataSize; i++) {
        if (File[i] == Tab || FirstCol == true) {
            FirstCol = false;
            s = &File[i];
            if (FirstRow == -1) {
                unsigned int DataLeft = DataSize - i;
                char* CurFilePos = s;
                FindFirstCommand(&CurFilePos, &DataLeft, Commands.e, CommandsStrLen, 13, &FoundCommandID);
                if (FoundCommandID != 0xFFFFFFFF) {
                    FirstRow = MaxRows;
                }
            }
        }
        s = &File[i];
        if (*s == LineFeed) {
            MaxRows++;
            FirstCol = true;
        }
    }
    if (FirstRow == -1) {
        self->mSubTitle = 0;
        self->mNumberOfSubtitle = 0;
        return;
    }
    MaxRows = MaxRows - FirstRow - 1;
    {
        RCMP_AV_SUBTITLE_NEWBLOCK* raw = (RCMP_AV_SUBTITLE_NEWBLOCK*)RCMP_rcmp_sys.AllocMemFunc(
            "", MaxRows * sizeof(RCMP_AV_SUBTITLE) + 0x10, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
        int n = MaxRows - 1;
        RCMP_AV_SUBTITLE* arr = raw->elements;
        RCMP_AV_SUBTITLE* p = arr;
        raw->count = MaxRows;
        while (n != -1) {
            p->AV_SUBTITLE();
            p++;
            n--;
        }
        self->mSubTitle = arr;
    }
    self->mNumberOfSubtitle = MaxRows;
    int CurColumn = 0;
    int CurRow = 0;
    for (i = 0; i < DataSize; i++) {
        if (File[i] == LineFeed) {
            CurRow++;
        }
        if (FirstRow == CurRow) {
            break;
        }
    }
    FirstCol = true;
    for (; i < DataSize; i++) {
        if (File[i] == Tab || FirstCol == true) {
            unsigned int DataLeft = DataSize - i;
            char* CurFilePos = &File[i];
            FirstCol = false;
            FindFirstCommand(&CurFilePos, &DataLeft, Commands.e, CommandsStrLen, 13, &FoundCommandID);
            switch (FoundCommandID) {
            case 0: FrameColumn = CurColumn; break;
            case 1: StringIDColumn = CurColumn; break;
            case 2: XColumn = CurColumn; break;
            case 3: YColumn = CurColumn; break;
            case 4: WidthColumn = CurColumn; break;
            case 5: HeightColumn = CurColumn; break;
            case 6: JustifyColumnX = CurColumn; break;
            case 7: JustifyColumnY = CurColumn; break;
            case 8: ShapeColumn = CurColumn; break;
            case 9: AColumn = CurColumn; break;
            case 10: RColumn = CurColumn; break;
            case 11: GColumn = CurColumn; break;
            case 12: BColumn = CurColumn; break;
            }
            CurColumn++;
        }
        if (File[i] == LineFeed) {
            i++;
            FirstCol = true;
            break;
        }
    }
    CurColumn = 0;
    CurRow = 0;
    do {
        while (i < DataSize) {
            if (File[i] == Tab || FirstCol == true) {
                if (FirstCol == false) {
                    i++;
                }
                int j = 0;
                while (i + j < DataSize && !(File[i + j] == '\t' || File[i + j] == '\n')) {
                    j++;
                }
                if (i + j != DataSize) {
                    backup = File[i + j];
                    File[i + j] = 0;
                }
                FirstCol = false;
                if (CurColumn == FrameColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int frame = self->mSubTitle[PrevRow(CurRow)].GetFrameNumber();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &frame);
                    self->mSubTitle[CurRow].SetFrameNumber(frame);
                } else if (CurColumn == StringIDColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int id = self->mSubTitle[PrevRow(CurRow)].GetStrID();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &id);
                    self->mSubTitle[CurRow].SetStrID(id);
                } else if (CurColumn == WidthColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int Width = self->mSubTitle[PrevRow(CurRow)].GetWidth();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &Width);
                    self->mSubTitle[CurRow].SetWidth(Width);
                } else if (CurColumn == HeightColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int Height = self->mSubTitle[PrevRow(CurRow)].GetHeight();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &Height);
                    self->mSubTitle[CurRow].SetHeight(Height);
                } else if (CurColumn == JustifyColumnX) {
                    int Ret = (int)FindJust(&File[i], DataSize - i);
                    if (Ret != -1) {
                        self->mSubTitle[CurRow].SetJustifyX(Ret);
                    } else {
                        self->mSubTitle[CurRow].SetJustifyX(self->mSubTitle[PrevRow(CurRow)].GetJustifyX());
                    }
                } else if (CurColumn == JustifyColumnY) {
                    int Ret = (int)FindJust(&File[i], DataSize - i);
                    if (Ret != -1) {
                        self->mSubTitle[CurRow].SetJustifyY(Ret);
                    } else {
                        self->mSubTitle[CurRow].SetJustifyY(self->mSubTitle[PrevRow(CurRow)].GetJustifyY());
                    }
                } else if (CurColumn == ShapeColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int Index = self->mSubTitle[PrevRow(CurRow)].GetShapeIndex();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &Index);
                    self->mSubTitle[CurRow].SetShapeIndex(Index);
                } else if (CurColumn == XColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int x = self->mSubTitle[PrevRow(CurRow)].GetPosX();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &x);
                    f03A8_F0C8(&self->mSubTitle[CurRow], x);
                } else if (CurColumn == YColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int y = self->mSubTitle[PrevRow(CurRow)].GetPosY();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &y);
                    self->mSubTitle[CurRow].SetPosY(y);
                } else if (CurColumn == AColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int a = self->mSubTitle[PrevRow(CurRow)].GetA();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &a);
                    self->mSubTitle[CurRow].SetA(a);
                } else if (CurColumn == RColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int r = self->mSubTitle[PrevRow(CurRow)].GetR();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &r);
                    self->mSubTitle[CurRow].SetR(r);
                } else if (CurColumn == GColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int g = self->mSubTitle[PrevRow(CurRow)].GetG();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &g);
                    self->mSubTitle[CurRow].SetG(g);
                } else if (CurColumn == BColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int b = self->mSubTitle[PrevRow(CurRow)].GetB();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &b);
                    self->mSubTitle[CurRow].SetB(b);
                }
                CurColumn++;
                if (i + j != DataSize) {
                    File[i + j] = backup;
                }
            } else {
                if (File[i] == LineFeed) {
                    CurColumn = 0;
                    CurRow++;
                    self->mSubTitle[(unsigned int)CurRow < self->mNumberOfSubtitle - 1 ? CurRow
                                                                                       : self->mNumberOfSubtitle - 1] =
                        self->mSubTitle[CurRow - 1];
                    FirstCol = true;
                }
                i++;
            }
        }
    } while (0);
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", AV_SUBTITLE__16RCMP_AV_SUBTITLE);
#ifdef SKIP_ASM
/**
 * Constructs a subtitle entry with its defaults.
 *
 * Position (0x20, 350), size 600 x 50, string id and frame number 0xFFFFFFFF, both justifications 2 (CENTER), shape
 * index 0, colour bytes A, R, G, B 0xFF, and the texture, string and wrapped-string pointers (+0x28..+0x30) null. Used
 * by RCMP_AV_SUBTITLE_ARRAY::Init and the subtitle-file parser func_003AF7F0.
 *
 * @return self
 */
void * RCMP_AV_SUBTITLE::AV_SUBTITLE()
{
    mPosX = 0x20;
    mPosY = 350;
    mWidth = 600;
    mHeight = 50;
    mStrID = 0xFFFFFFFFu;
    mA = 0xFF;
    mR = 0xFF;
    mG = 0xFF;
    mJustifyX = 2;
    mFrameNumber = 0xFFFFFFFFu;
    mB = 0xFF;
    mJustifyY = 2;
    mShapeIndex = 0;
    mTexturePtr = 0;
    mStringPtr = 0;
    mWrapStringPtr = 0;
    return ((void*)this);
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", RCMP_AV_SUBTITLE_SetPosX);
#ifdef SKIP_ASM
/**
 * Sets a subtitle entry's x position.
 *
 * Stores the value at +0x0 (mPosX). Called by the subtitle-file parser func_003AF7F0 for the keyword X, and by
 * RCMP_AV_SUBTITLE_ARRAY::Init.
 *
 * @param entry  the AV_SUBTITLE entry
 * @param value  the x position
 */
extern "C" void RCMP_AV_SUBTITLE_SetPosX(int *entry, int value) {
    *entry = value;
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SetPosY__16RCMP_AV_SUBTITLEi);
#ifdef SKIP_ASM
/**
 * Sets a subtitle entry's y position.
 *
 * Stores the value at +0x4 (mPosY). Called by the subtitle-file parser func_003AF7F0 for the keyword Y, and by
 * RCMP_AV_SUBTITLE_ARRAY::Init.
 *
 * @param value  the y position
 */
void RCMP_AV_SUBTITLE::SetPosY(int value)
{
    mPosY = value;
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SetWidth__16RCMP_AV_SUBTITLEi);
#ifdef SKIP_ASM
/**
 * Sets a subtitle entry's width.
 *
 * Stores the value at +0x8 (mWidth). Called by the subtitle-file parser func_003AF7F0 for the keyword WIDTH, and by
 * RCMP_AV_SUBTITLE_ARRAY::Init.
 *
 * @param value  the width
 */
void RCMP_AV_SUBTITLE::SetWidth(int value)
{
    mWidth = value;
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SetHeight__16RCMP_AV_SUBTITLEi);
#ifdef SKIP_ASM
/**
 * Sets a subtitle entry's height.
 *
 * Stores the value at +0xC (mHeight). Called by the subtitle-file parser func_003AF7F0 for the keyword HEIGHT, and by
 * RCMP_AV_SUBTITLE_ARRAY::Init.
 *
 * @param value  the height
 */
void RCMP_AV_SUBTITLE::SetHeight(int value)
{
    mHeight = value;
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SetStrID__16RCMP_AV_SUBTITLEi);
#ifdef SKIP_ASM
/**
 * Sets a subtitle entry's string id.
 *
 * Stores the value at +0x10 (mStrID). Called by the subtitle-file parser func_003AF7F0 for the keyword STRINGID, and by
 * RCMP_AV_SUBTITLE_ARRAY::Init.
 *
 * @param index  the string id (RCMP_AV_SUBTITLE_ARRAY::Init passes the entry index)
 */
void RCMP_AV_SUBTITLE::SetStrID(int index)
{
    mStrID = index;
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SetFrameNumber__16RCMP_AV_SUBTITLEi);
#ifdef SKIP_ASM
/**
 * Sets a subtitle entry's first frame.
 *
 * Stores the value at +0x14 (mFrameNumber). Called by the subtitle-file parser func_003AF7F0 for the keyword FRAME, and
 * by RCMP_AV_SUBTITLE_ARRAY::Init.
 *
 * @param value  the frame number from which it shows
 */
void RCMP_AV_SUBTITLE::SetFrameNumber(int value)
{
    mFrameNumber = value;
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SetJustifyX__16RCMP_AV_SUBTITLEi);
#ifdef SKIP_ASM
/**
 * Sets a subtitle entry's horizontal justification.
 *
 * Stores the value at +0x18 (mJustifyX). Called by the subtitle-file parser func_003AF7F0 for the keyword JUSTIFY_X
 * (value parsed by FindJust).
 *
 * @param value  the justification (0 RIGHT, 1 TOP, 2 CENTER, 3 LEFT, 4 BOTTOM)
 */
void RCMP_AV_SUBTITLE::SetJustifyX(int value)
{
    mJustifyX = value;
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SetJustifyY__16RCMP_AV_SUBTITLEi);
#ifdef SKIP_ASM
/**
 * Sets a subtitle entry's vertical justification.
 *
 * Stores the value at +0x1C (mJustifyY). Called by the subtitle-file parser func_003AF7F0 for the keyword JUSTIFY_Y
 * (value parsed by FindJust).
 *
 * @param value  the justification (0 RIGHT, 1 TOP, 2 CENTER, 3 LEFT, 4 BOTTOM)
 */
void RCMP_AV_SUBTITLE::SetJustifyY(int value)
{
    mJustifyY = value;
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SetShapeIndex__16RCMP_AV_SUBTITLEi);
#ifdef SKIP_ASM
/**
 * Sets a subtitle entry's shape index.
 *
 * Stores the value at +0x20 (mShapeIndex). Called by the subtitle-file parser func_003AF7F0 for the keyword SHAPE.
 *
 * @param value  the shape index
 */
void RCMP_AV_SUBTITLE::SetShapeIndex(int value)
{
    mShapeIndex = value;
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SetA__16RCMP_AV_SUBTITLEUi);
#ifdef SKIP_ASM
/**
 * Sets a subtitle entry's alpha byte.
 *
 * Stores the value at +0x24 (mA). Called by the subtitle-file parser func_003AF7F0 for the keyword A.
 *
 * @param value  the alpha value (low byte stored)
 */
void RCMP_AV_SUBTITLE::SetA(unsigned int value)
{
    mA = value;
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SetR__16RCMP_AV_SUBTITLEUi);
#ifdef SKIP_ASM
/**
 * Sets a subtitle entry's red byte.
 *
 * Stores the value at +0x25 (mR). Called by the subtitle-file parser func_003AF7F0 for the keyword R.
 *
 * @param value  the red value (low byte stored)
 */
void RCMP_AV_SUBTITLE::SetR(unsigned int value)
{
    mR = value;
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SetG__16RCMP_AV_SUBTITLEUi);
#ifdef SKIP_ASM
/**
 * Sets a subtitle entry's green byte.
 *
 * Stores the value at +0x26 (mG). Called by the subtitle-file parser func_003AF7F0 for the keyword G.
 *
 * @param value  the green value (low byte stored)
 */
void RCMP_AV_SUBTITLE::SetG(unsigned int value)
{
    mG = value;
}
#endif
//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SetB__16RCMP_AV_SUBTITLEUi);
#ifdef SKIP_ASM
/**
 * Sets a subtitle entry's blue byte.
 *
 * Stores the value at +0x27 (mB). Called by the subtitle-file parser func_003AF7F0 for the keyword B.
 *
 * @param value  the blue value (low byte stored)
 */
void RCMP_AV_SUBTITLE::SetB(unsigned int value)
{
    mB = value;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", RCMP_RCMP_SYSTEM_RCMP_SYSTEM__FPv);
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
INCLUDE_ASM("ealib/seg_2AEDC0", __Q24RCMP7DECODERPC16RCMP_CODEC_IDATA);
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
INCLUDE_ASM("ealib/seg_2AEDC0", _$_Q24RCMP7DECODER);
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
INCLUDE_ASM("ealib/seg_2AEDC0", ChooseCodec__Q24RCMP7DECODERPQ24RCMP5CODECP10RCMP_CHUNK);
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
INCLUDE_ASM("ealib/seg_2AEDC0", FreeChosenCodec__Q24RCMP7DECODER);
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
INCLUDE_ASM("ealib/seg_2AEDC0", GetCurrentFrameNumber__Q24RCMP7DECODER);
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
INCLUDE_ASM("ealib/seg_2AEDC0", GetFrameRate__Q24RCMP7DECODER);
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
INCLUDE_ASM("ealib/seg_2AEDC0", GetFrame__Q24RCMP7DECODERUi);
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
INCLUDE_ASM("ealib/seg_2AEDC0", ReleaseFrame__Q24RCMP7DECODERP10RCMP_FRAME);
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
INCLUDE_ASM("ealib/seg_2AEDC0", GetChunk__Q24RCMP7DECODER);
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
INCLUDE_ASM("ealib/seg_2AEDC0", ReleaseChunk__Q24RCMP7DECODERP10RCMP_CHUNK);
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
INCLUDE_ASM("ealib/seg_2AEDC0", RCMP_CHUNK_CHUNK__FPv);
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
INCLUDE_ASM("ealib/seg_2AEDC0", __16RCMP_CODEC_IDATA);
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
INCLUDE_ASM("ealib/seg_2AEDC0", __16RCMP_CODEC_IDATAP13RCMP_STREAMERPFPQ24RCMP7DECODERP13RCMP_STREAMERPP10RCMP_CHUNK_vPFPQ24RCMP7DECODERP13RCMP_STREAMERP10RCMP_CHUNK_vUi);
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
INCLUDE_ASM("ealib/seg_2AEDC0", __sti__rcmpbase_cpp);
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
INCLUDE_ASM("ealib/seg_2AEDC0", func_003B07B8__FPv);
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
INCLUDE_ASM("ealib/seg_2AEDC0", func_003B07D8__FPv);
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
INCLUDE_ASM("ealib/seg_2AEDC0", PS2_SONY_FRAME_PS2_SONY_FRAME);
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
INCLUDE_ASM("ealib/seg_2AEDC0", PS2_SONY_FRAME__PS2_SONY_FRAME);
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
INCLUDE_ASM("ealib/seg_2AEDC0", __23PS2_SONY_CODEC_INTERNAL);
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
INCLUDE_ASM("ealib/seg_2AEDC0", _$_23PS2_SONY_CODEC_INTERNAL);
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
INCLUDE_ASM("ealib/seg_2AEDC0", RCMP_mpegNoDataCallback);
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
INCLUDE_ASM("ealib/seg_2AEDC0", feedChunk__23PS2_SONY_CODEC_INTERNALPvT1);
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
INCLUDE_ASM("ealib/seg_2AEDC0", Init__23PS2_SONY_CODEC_INTERNALPQ24RCMP7DECODERP10RCMP_CHUNK);
#ifdef SKIP_ASM
// mpeg2decode: struct layer_data *ld (current layer), outside small data like the other MPEG globals
struct layer_data;
extern layer_data* ld __asm__("D_0050A088") __attribute__((section(".bss")));
// MPEG decoder globals: plain scalars outside small data (the original TU kept them out of $gp)
#define BSS_B0C58 __attribute__((section(".bss")))
extern int D_005094F4_s __asm__("D_005094F4") BSS_B0C58;
extern int D_005094F8_s __asm__("D_005094F8") BSS_B0C58;
extern int D_005094FC_s __asm__("D_005094FC") BSS_B0C58;
extern int D_00509500_s __asm__("D_00509500") BSS_B0C58;
extern int mpeg2_progressive_sequence_s __asm__("mpeg2_progressive_sequence") BSS_B0C58;
extern int D_00509548_s __asm__("D_00509548") BSS_B0C58;
extern int mpeg2_picture_structure_s __asm__("mpeg2_picture_structure") BSS_B0C58;
extern int D_0050958C_s __asm__("D_0050958C") BSS_B0C58;
extern int D_005095A0_s __asm__("D_005095A0") BSS_B0C58;
extern int D_005094D4_s __asm__("D_005094D4") BSS_B0C58;
extern int D_005094D8_s __asm__("D_005094D8") BSS_B0C58;
extern int D_005094DC_s __asm__("D_005094DC") BSS_B0C58;
extern int D_005094E0_s __asm__("D_005094E0") BSS_B0C58;


/**
 * Initialises the Sony MPEG codec from the first chunk: reads the headers, sizes and allocates frames.
 *
 * Stores the DECODER (+0x28), clears the counters, frees old buffers, sets the state to 1 and reads the stream headers
 * from the chunk's data (Initialize_Buffer, Get_Hdr) with ld pointing at the base layer mpeg2_base. For MPEG-1
 * streams (base +0x420 clear) it presets the MPEG-2 picture globals to progressive frame values. It computes the
 * macroblock counts and coded sizes (D_005094FC/D_00509500, D_005094D4/D_005094D8, chroma halves) into +0x8 and +0xC.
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
        D_005095A0_s = 1;
        mpeg2_picture_structure_s = 3;
        D_0050958C_s = 1;
        D_00509548_s = 5;
    }
    D_005094FC_s = (D_005094F4_s + 15) / 16;
    D_00509500_s = (mode != 0 && mpeg2_progressive_sequence_s == 0) ? (D_005094F8_s + 31) / 32 * 2 : (D_005094F8_s + 15) / 16;
    int w = D_005094FC_s * 16;
    D_005094D4_s = w;
    mWidth = w;
    int codedHeight = D_00509500_s * 16;
    D_005094D8_s = codedHeight;
    mHeight = codedHeight;
    D_005094DC_s = w >> 1;
    D_005094E0_s = codedHeight >> 1;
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
INCLUDE_ASM("ealib/seg_2AEDC0", GetCurrentFrameNumber__23PS2_SONY_CODEC_INTERNAL);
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
INCLUDE_ASM("ealib/seg_2AEDC0", GetFrameRate__23PS2_SONY_CODEC_INTERNAL);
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
INCLUDE_ASM("ealib/seg_2AEDC0", DecodeFrame__23PS2_SONY_CODEC_INTERNAL);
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
INCLUDE_ASM("ealib/seg_2AEDC0", GetFrame__23PS2_SONY_CODEC_INTERNALUi);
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
INCLUDE_ASM("ealib/seg_2AEDC0", takeFreeFrame__23PS2_SONY_CODEC_INTERNAL);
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
INCLUDE_ASM("ealib/seg_2AEDC0", ReleaseFrame__23PS2_SONY_CODEC_INTERNALP10RCMP_FRAME);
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
INCLUDE_ASM("ealib/seg_2AEDC0", RCMP_createSonyCodec);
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

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", Error__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the parser's error report, with its output removed.
 *
 * Called with an error text by sequence_scalable_extension ("temporal scalability not implemented") and picture_temporal_scalable_extension
 * ("temporal scalability not supported").
 */
void Error(void* self)
{
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", RCMP_isMpegChunkTag);
#ifdef SKIP_ASM
/**
 * Tells whether a chunk tag belongs to the MPEG codec ("MPCh" or "MPCd").
 *
 * Compares with the two tags in RCMP_mpegChunkTags. Called by RCMP_AV_PLAYER::getVideoChunk on each stream block's big-endian tag.
 *
 * @param chunkTag  the four-character tag as a big-endian word
 * @return true for an MPEG chunk
 */
extern "C" bool RCMP_isMpegChunkTag(int chunkTag)
{
    unsigned int i;
    for (i = 0; i < 2; i++) {
        if (RCMP_mpegChunkTags[i] == chunkTag) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", Initialize_Buffer);
#ifdef SKIP_ASM
struct layer_data;


/**
 * Points the MPEG bit reader at new data and fills its bit buffer.
 *
 * Sets the read pointer (Rdptr) of the bit reader at ld to the data, clears the bit buffer (Bfr, next bit in the top
 * bit) and its count of valid bits (Incnt) and fills them with Flush_Buffer(0). Called by the
 * Sony codec's Init PS2_SONY_CODEC_INTERNAL::Init.
 *
 * @param data  the MPEG data
 */
extern "C" void Initialize_Buffer(void* data)
{
    layer_data* reader = ld;
    reader->Rdptr = (unsigned char*)data;
    reader->Incnt = 0;
    reader->Bfr = 0;
    Flush_Buffer(0);
}
#endif

struct layer_data;

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", Show_Bits);
#ifdef SKIP_ASM
/**
 * Returns the next bits of the MPEG bit reader without consuming them.
 *
 * Shifts the bit buffer (ld->Bfr) right by 32 - n.
 *
 * @param numBits  how many bits (1..32)
 * @return the bits, right-aligned
 */
extern "C" unsigned int Show_Bits(int numBits)
{
    return ld->Bfr >> (unsigned int)(-numBits);
}
#endif

extern "C" unsigned int Get_Bits(int);

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", Get_Bits1__FPv);
#ifdef SKIP_ASM
/**
 * Reads one bit from the MPEG bit reader.
 *
 * Calls Get_Bits(1); the argument is unused. Called by extra_bit_information.
 *
 * @return the bit
 */
unsigned int Get_Bits1(void* self)
{
    return Get_Bits(1);
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", Flush_Buffer);
#ifdef SKIP_ASM
// Reads the next byte into the bit buffer; taking the reader by reference matches the target's register copy.
static inline void FillByte_1290(layer_data*& r, int c)
{
    r->Bfr |= *r->Rdptr++ << (24 - c);
}

/**
 * Consumes bits from the MPEG bit reader and refills it a byte at a time.
 *
 * Shifts the bit buffer left by n, then while fewer than 25 bits remain ORs in the next byte at bit 24 - count and adds
 * 8. Never checks for the end of the data.
 *
 * @param n  how many bits to drop
 */
// Drops n bits from the bit buffer and refills it a byte at a time.
extern "C" void Flush_Buffer(int n)
{
    layer_data* reader = ld;
    reader->Bfr <<= n;
    int bitCount = reader->Incnt - n;
    while (bitCount < 25) {
        FillByte_1290(reader, bitCount);
        bitCount += 8;
    }
    ld->Incnt = bitCount;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/seg_2AEDC0", Get_Bits);
#ifdef SKIP_ASM
/**
 * Reads and consumes n bits from the MPEG bit reader.
 *
 * Show_Bits then Flush_Buffer (mpeg2decode getbits.c: unsigned int Get_Bits(int N)).
 *
 * @param n  how many bits
 * @return the bits, right-aligned
 */
extern "C" unsigned int Get_Bits(int n)
{
    unsigned int bits = Show_Bits(n);
    Flush_Buffer(n);
    return bits;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", Flush_Buffer32);
#ifdef SKIP_ASM
// Reads the next byte into the bit buffer; taking the reader by reference matches the target's register copy.
static inline void FillByte_1340(layer_data*& r, int c)
{
    r->Bfr |= *r->Rdptr++ << (24 - c);
}

/**
 * Consumes all 32 bits of the MPEG bit reader's buffer and refills it.
 *
 * Clears the buffer, subtracts 32 from the count and refills a byte at a time. Called by Get_Bits32 and
 * extension_and_user_data.
 */
// Drops the whole 32-bit buffer and refills it a byte at a time.
extern "C" void Flush_Buffer32(void)
{
    layer_data* reader = ld;
    reader->Bfr = 0;
    int bitCount = reader->Incnt - 32;
    while (bitCount < 25) {
        FillByte_1340(reader, bitCount);
        bitCount += 8;
    }
    ld->Incnt = bitCount;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/seg_2AEDC0", Get_Bits32);
#ifdef SKIP_ASM
/**
 * Reads and consumes 32 bits from the MPEG bit reader.
 *
 * Show_Bits(32) then Flush_Buffer32. Called by Get_Hdr to read start codes.
 *
 * @return the 32 bits
 */
extern "C" unsigned int Get_Bits32(void)
{
    unsigned int bits = Show_Bits(0x20);
    Flush_Buffer32();
    return bits;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/seg_2AEDC0", Get_Hdr);
#ifdef SKIP_ASM
/**
 * Reads MPEG headers up to the next picture header or the end of the sequence.
 *
 * Loops: aligns to the next start code (next_start_code) and reads it (Get_Bits32); 0x1B3 parses a sequence header
 * (sequence_header), 0x1B8 a group of pictures (group_of_pictures_header), 0x100 a picture header (picture_header, then
 * returns 1), 0x1B7 (sequence end) returns 0; other codes are skipped. Called by the Sony codec's Init.
 *
 * @return true after a picture header, false at the sequence end
 */
extern "C" bool Get_Hdr(void)
{
    for (;;) {
        next_start_code();
        switch ((int)Get_Bits32()) {
        case SEQUENCE_HEADER_CODE:
            sequence_header();
            break;
        case GROUP_START_CODE:
            group_of_pictures_header();
            break;
        case SEQUENCE_END_CODE:
            return false;
        case PICTURE_START_CODE:
            picture_header();
            return true;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/seg_2AEDC0", next_start_code);
#ifdef SKIP_ASM
// The body's C name (it takes no arguments; the bit reader is the global ld).

/**
 * Advances the MPEG bit reader to the next start code (00 00 01).
 *
 * Drops bits up to a byte boundary (Incnt & 7) then whole bytes until the next 24 bits are 0x000001. Has no end check.
 */
void next_start_code(void)
{
    Flush_Buffer(ld->Incnt & 7);
    while (Show_Bits(0x18) != START_CODE_PREFIX) {
        Flush_Buffer(8);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", sequence_header);
#ifdef SKIP_ASM
extern int D_005094F4[];
extern int D_005094F8[];
extern int D_0050950C[];
extern int D_00509510[];
extern int D_00509514[];
extern int D_00509518[];
extern int D_0050951C[];
extern unsigned char D_0044C298[];
extern char str_sequence_header[];
unsigned int marker_bit(void* self);

// mpeg2decode's struct layer_data: ealib/ps2sonycodec.h; the unit declares `ld` (D_0050A088).

/**
 * Parses an MPEG sequence header and loads its quantiser matrices.
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). Reads
 * horizontal and vertical size (12 bits each, D_005094F4, D_005094F8), aspect ratio and frame-rate codes (4 each),
 * bit-rate value (18), a marker bit (marker_bit with "sequence_header"), VBV buffer size (10) and the constrained
 * flag. The intra matrix is read in zigzag order (mpeg2_scan) when its load flag is set, else copied from the default
 * D_0044C298; the non-intra matrix is read or set to 16; chroma matrices copy the luma ones. Ends with extension_and_user_data
 * for extensions and user data.
 */
// MPEG2_sequence_header (mpeg2decode getheader.c sequence_header()).
extern "C" void sequence_header(void)
{
    int i;
    int pos;

    pos = ld->Bitcnt;  // mpeg2decode reads it unconditionally; only its VERBOSE trace uses pos
    D_005094F4[0] = Get_Bits(0xC);
    D_005094F8[0] = Get_Bits(0xC);
    D_0050950C[0] = Get_Bits(4);
    D_00509510[0] = Get_Bits(4);
    D_00509514[0] = Get_Bits(18);
    marker_bit(str_sequence_header);
    D_00509518[0] = Get_Bits(10);
    D_0050951C[0] = Get_Bits(1);
    if ((ld->load_intra_quantizer_matrix = Get_Bits(1)) != 0) {
        for (i = 0; i < 64; i++)
            ld->intra_quantizer_matrix[mpeg2_scan[i]] = Get_Bits(8);
    } else {
        for (i = 0; i < 64; i++)
            ld->intra_quantizer_matrix[i] = D_0044C298[i];
    }
    if ((ld->load_non_intra_quantizer_matrix = Get_Bits(1)) != 0) {
        for (i = 0; i < 64; i++)
            ld->non_intra_quantizer_matrix[mpeg2_scan[i]] = Get_Bits(8);
    } else {
        for (i = 0; i < 64; i++)
            ld->non_intra_quantizer_matrix[i] = 16;
    }
    for (i = 0; i < 64; i++) {
        ld->chroma_intra_quantizer_matrix[i] = ld->intra_quantizer_matrix[i];
        ld->chroma_non_intra_quantizer_matrix[i] = ld->non_intra_quantizer_matrix[i];
    }
    extension_and_user_data();
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", group_of_pictures_header);
#ifdef SKIP_ASM
extern int D_0044C37C[];
extern int D_00509628[];
extern int D_0050962C[];
extern int D_00509630[];
extern int D_00509634[];
extern int D_00509638[];
extern int D_0050963C[];
extern int D_00509640[];
extern char str_group_of_pictures_header[];

/**
 * Parses an MPEG-2 group-of-pictures header from the bitstream (mpeg2decode's getheader.c).
 *
 * On the base layer it first resets the temporal reference base to the last frame number + 1 and flags a GOP
 * reset. Then reads drop_flag, hour, minute, a marker bit, second, frame, closed_gop and broken_link into the
 * decoder's globals (D_00509628-D_00509640), and finishes with the extension and user data (extension_and_user_data).
 */
extern "C" void group_of_pictures_header(void)
{
    if (ld == &mpeg2_base) {
        Temporal_Reference_Base[0] = D_0044C37C[0] + 1;
        Temporal_Reference_GOP_Reset[0] = 1;
    }
    D_00509628[0] = Get_Bits(1);
    D_0050962C[0] = Get_Bits(5);
    D_00509630[0] = Get_Bits(6);
    marker_bit(str_group_of_pictures_header);
    D_00509634[0] = Get_Bits(6);
    D_00509638[0] = Get_Bits(6);
    D_0050963C[0] = Get_Bits(1);
    D_00509640[0] = Get_Bits(1);
    extension_and_user_data();
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", picture_header);
#ifdef SKIP_ASM
extern int D_0050955C[];
extern int D_00509560[];
extern int D_00509564[];
extern int D_00509568[];
extern int D_0050956C[];

/**
 * Parses an MPEG picture header.
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). Clears
 * ld +0x430, reads the temporal reference (10 bits, mpeg2_temporal_reference), picture coding type (3, mpeg2_picture_coding_type) and VBV delay
 * (16); for P and B pictures the full-pel forward vector flag and forward code, for B pictures also the backward ones.
 * Then the extra-bit information (extra_bit_information), extensions (extension_and_user_data) and the temporal reference tracking
 * (Update_Temporal_Reference_Tacking_Data).
 */
extern "C" void picture_header(void)
{
    ld->pict_scal = 0;
    mpeg2_temporal_reference[0] = Get_Bits(10);
    mpeg2_picture_coding_type[0] = Get_Bits(3);
    D_0050955C[0] = Get_Bits(0x10);
    if (mpeg2_picture_coding_type[0] == P_TYPE || mpeg2_picture_coding_type[0] == B_TYPE) {
        D_00509560[0] = Get_Bits(1);
        D_00509564[0] = Get_Bits(3);
    }
    if (mpeg2_picture_coding_type[0] == B_TYPE) {
        D_00509568[0] = Get_Bits(1);
        D_0050956C[0] = Get_Bits(3);
    }
    extra_bit_information();
    extension_and_user_data();
    Update_Temporal_Reference_Tacking_Data();
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", slice_header);
#ifdef SKIP_ASM
extern unsigned char D_0044C2D8[];
extern int D_005094F8_B1878[] __asm__("D_005094F8");

/**
 * Parses an MPEG slice header.
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). Reads
 * the slice vertical position extension (3 bits, MPEG-2 pictures taller than 2800 lines only), the priority breakpoint
 * for data-partitioned scalable mode (ld +0x424 == 1), the 5-bit quantiser scale code, mapped through D_0044C2D8 or
 * doubled per the q-scale type (ld +0x428) into ld +0x438, and the optional intra-slice flag (ld +0x43C) with its
 * picture id and extra bits. Nothing in the code or data calls it: the IPU decodes slices.
 *
 * @return the slice vertical position extension
 */
extern "C" int slice_header(void)
{
    int verticalExtension;
    int v;
    int quantizerScaleCode;

    if (ld->MPEG2_Flag != 0) {
        verticalExtension = 0;
        if (D_005094F8_B1878[0] >= 2801) {
            verticalExtension = Get_Bits(3);
        }
    } else {
        verticalExtension = 0;
    }
    if (ld->scalable_mode == SC_DP) {
        ld->priority_breakpoint = Get_Bits(7);
    }
    quantizerScaleCode = Get_Bits(5);
    {
        layer_data* layer = ld;
        layer->quantizer_scale = layer->MPEG2_Flag != 0
            ? (layer->q_scale_type != 0 ? (int)D_0044C2D8[quantizerScaleCode] : quantizerScaleCode * 2)
            : quantizerScaleCode;
    }
    if (Get_Bits(1) != 0) {
        ld->intra_slice = Get_Bits(1);
        Get_Bits(1);
        Get_Bits(6);
        extra_bit_information();
    } else {
        ld->intra_slice = 0;
    }
    return verticalExtension;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", extension_and_user_data);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" unsigned int Get_Bits_u(int n) __asm__("Get_Bits");
extern "C" void sequence_scalable_extension(void);

/**
 * Parses the MPEG extension and user-data blocks that follow a header.
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). Aligns
 * to the next start code; while it is 0x1B5 (extension) it consumes it and dispatches on the 4-bit id: 1 sequence, 2
 * sequence display, 3 quant matrix, 4 copyright, 5 sequence scalable, 7 picture display, 8 picture coding, 9 picture
 * spatial scalable, 10 picture temporal scalable; for 0x1B2 (user data) it skips to the next start code. The comment
 * above its body ("script block ... command per 0x1B5 token") is wrong.
 */
extern "C" void extension_and_user_data(void)
{
    unsigned int tok;
    next_start_code();
    while ((tok = Show_Bits(0x20)) == EXTENSION_START_CODE || tok == USER_DATA_START_CODE) {
        if (tok == EXTENSION_START_CODE) {
            Flush_Buffer32();
            switch (Get_Bits_u(4)) {
            case SEQUENCE_EXTENSION_ID: sequence_extension(); break;
            case SEQUENCE_DISPLAY_EXTENSION_ID: sequence_display_extension(); break;
            case QUANT_MATRIX_EXTENSION_ID: quant_matrix_extension(); break;
            case SEQUENCE_SCALABLE_EXTENSION_ID: sequence_scalable_extension(); break;
            case PICTURE_DISPLAY_EXTENSION_ID: picture_display_extension(); break;
            case PICTURE_CODING_EXTENSION_ID: picture_coding_extension(); break;
            case PICTURE_SPATIAL_SCALABLE_EXTENSION_ID: picture_spatial_scalable_extension(); break;
            case PICTURE_TEMPORAL_SCALABLE_EXTENSION_ID: picture_temporal_scalable_extension(); break;
            case COPYRIGHT_EXTENSION_ID: copyright_extension(); break;
            case 6: break;
            }
            next_start_code();
        } else {
            Flush_Buffer32();
            user_data();
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", sequence_extension);
#ifdef SKIP_ASM
extern int D_005095DC[];
extern int D_00509520[];
extern int mpeg2_progressive_sequence[];
extern int D_00509528[];
extern int D_0050952C[];
extern int D_00509530[];
extern int D_00509534[];
extern int D_005094EC[];
extern int D_005094F0[];
extern float D_00509504[];
extern float D_0044C388[];
extern char str_sequence_extension[];


/**
 * Parses an MPEG-2 sequence extension and computes the frame rate.
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). Sets
 * MPEG2_Flag (ld +0x420) and clears scalable mode, reads profile and level (8 bits), progressive sequence, chroma
 * format, size and bit-rate extensions, a marker bit ("sequence_extension"), VBV extension, low delay and the
 * frame-rate extension n/d. Stores the frame rate frame_rate = D_0044C388[frame rate code] * (n + 1) / (d + 1) as
 * floats, splits profile and level (an escape value with low nibble 5 gives profile 133, level 8), and merges the
 * extensions into the size, bit-rate (also kept * 400.0f) and VBV globals.
 */
// Parse an MPEG-2 sequence extension.
extern "C" void sequence_extension(void)
{
    layer_data* layer = ld;
    layer->MPEG2_Flag = 1;
    layer->scalable_mode = 0;
    D_005095DC[0] = 0;
    D_00509520[0] = Get_Bits(8);
    mpeg2_progressive_sequence[0] = Get_Bits(1);
    D_00509528[0] = Get_Bits(2);
    int hext = Get_Bits(2);
    int vext = Get_Bits(2);
    int brext = Get_Bits(0xC);
    marker_bit(str_sequence_extension);
    int vbvext = Get_Bits(8);
    D_0050952C[0] = Get_Bits(1);
    D_00509530[0] = Get_Bits(2);
    D_00509534[0] = Get_Bits(5);
    frame_rate.value = D_0044C388[D_00509510[0]] * ((float)(D_00509530[0] + 1) / (float)(D_00509534[0] + 1));
    if ((D_00509520[0] >> 7) & 1) {
        if ((D_00509520[0] & 0xF) == 5) {
            D_005094EC[0] = 133;
            D_005094F0[0] = 8;
        }
    } else {
        D_005094EC[0] = D_00509520[0] >> 4;
        D_005094F0[0] = D_00509520[0] & 0xF;
    }
    D_005094F4[0] = (hext << 12) | (D_005094F4[0] & 0xFFF);
    D_005094F8[0] = (vext << 12) | (D_005094F8[0] & 0xFFF);
    D_00509514[0] = D_00509514[0] + (brext << 18);
    D_00509504[0] = D_00509514[0] * 400.0f;
    D_00509518[0] = D_00509518[0] + (vbvext << 10);
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", sequence_display_extension);
#ifdef SKIP_ASM
extern int D_00509538[];
extern int D_0050953C[];
extern int D_00509540[];
extern int D_00509544[];
extern int D_00509548[];
extern int D_0050954C[];
extern int D_00509550[];
extern char str_sequence_display_extension[];

/**
 * Parses an MPEG-2 sequence display extension.
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). Reads
 * the video format (3 bits) and, when the colour description flag is set, colour primaries, transfer characteristics
 * and matrix coefficients (8 each), then the display horizontal size (14), a marker bit ("sequence_display_extension")
 * and the display vertical size (14).
 */
extern "C" void sequence_display_extension(void)
{
    D_00509538[0] = Get_Bits(3);
    D_0050953C[0] = Get_Bits(1);
    if (D_0050953C[0] != 0) {
        D_00509540[0] = Get_Bits(8);
        D_00509544[0] = Get_Bits(8);
        D_00509548[0] = Get_Bits(8);
    }
    D_0050954C[0] = Get_Bits(0xE);
    marker_bit(str_sequence_display_extension);
    D_00509550[0] = Get_Bits(0xE);
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", quant_matrix_extension);
#ifdef SKIP_ASM
/**
 * Parses an MPEG-2 quant matrix extension.
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). For
 * each of the four load flags (intra, non-intra, chroma intra, chroma non-intra; ld +0x410..+0x41C) that is set it
 * reads 64 8-bit values in zigzag order (mpeg2_scan); a luma matrix also replaces its chroma matrix.
 */
extern "C" void quant_matrix_extension(void)
{
    layer_data** gd = &ld;
    {
        unsigned int loadFlag = Get_Bits(1);
        (*gd)->load_intra_quantizer_matrix = loadFlag;
        if (loadFlag != 0) {
            int i;
            for (i = 0; i < 64; i++) {
                unsigned int quantValue = Get_Bits(8);
                int k = mpeg2_scan[i];
                layer_data* layer = ld;
                layer->intra_quantizer_matrix[k] = quantValue;
                layer->chroma_intra_quantizer_matrix[k] = quantValue;
            }
        }
    }
    {
        unsigned int loadFlag = Get_Bits(1);
        ld->load_non_intra_quantizer_matrix = loadFlag;
        if (loadFlag != 0) {
            int i;
            for (i = 0; i < 64; i++) {
                unsigned int quantValue = Get_Bits(8);
                int k = mpeg2_scan[i];
                layer_data* layer = ld;
                layer->non_intra_quantizer_matrix[k] = quantValue;
                layer->chroma_non_intra_quantizer_matrix[k] = quantValue;
            }
        }
    }
    {
        unsigned int loadFlag = Get_Bits(1);
        ld->load_chroma_intra_quantizer_matrix = loadFlag;
        if (loadFlag != 0) {
            int i;
            for (i = 0; i < 64; i++) {
                unsigned int quantValue = Get_Bits(8);
                int k = mpeg2_scan[i];
                layer_data* layer = ld;
                layer->chroma_intra_quantizer_matrix[k] = quantValue;
            }
        }
    }
    {
        unsigned int loadFlag = Get_Bits(1);
        ld->load_chroma_non_intra_quantizer_matrix = loadFlag;
        if (loadFlag != 0) {
            int i;
            for (i = 0; i < 64; i++) {
                unsigned int quantValue = Get_Bits(8);
                int k = mpeg2_scan[i];
                layer_data* layer = ld;
                layer->chroma_non_intra_quantizer_matrix[k] = quantValue;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", sequence_scalable_extension);
#ifdef SKIP_ASM
// mpeg2decode global.h: the sequence scalable extension's plain int globals
extern int layer_id __asm__("D_005095DC");
extern int lower_layer_prediction_horizontal_size __asm__("D_005095E0");
extern int lower_layer_prediction_vertical_size __asm__("D_005095E4");
extern int horizontal_subsampling_factor_m __asm__("D_005095E8");
extern int horizontal_subsampling_factor_n __asm__("D_005095EC");
extern int vertical_subsampling_factor_m __asm__("D_005095F0");
extern int vertical_subsampling_factor_n __asm__("D_005095F4");
extern char str_sequence_scalable_extension[];
extern char str_temporal_scalability_not_implemented[];
// Get_Bits returning int: with the unit's void* (or mpeg2decode's unsigned int) declaration GCC keeps the
// globals' %hi parts in s-registers across the calls.
extern "C" int Get_Bits_i(int n) __asm__("Get_Bits");
void Error(void* self);

/**
 * Parses an MPEG-2 sequence scalable extension from the bitstream (mpeg2decode's getheader.c).
 *
 * Reads the scalable mode (stored + 1) and layer ID; spatial scalability also reads the lower layer's
 * prediction size and the subsampling factors. Temporal scalability is reported as unsupported through the
 * error routine (Error).
 */
// mpeg2decode getheader.c sequence_scalable_extension(); Get_Bits = Get_Bits, marker_bit = marker_bit,
// Error = Error.
extern "C" void sequence_scalable_extension(void)
{
    int pos;

    pos = ld->Bitcnt;  // mpeg2decode reads it unconditionally; only its VERBOSE trace uses pos

    /* values (without the +1 offset) of scalable_mode are defined in Table 6-10 of ISO/IEC 13818-2 */
    ld->scalable_mode = Get_Bits_i(2) + 1; /* add 1 to make SC_DP != SC_NONE */

    layer_id = Get_Bits_i(4);

    if (ld->scalable_mode == SC_SPAT) {
        lower_layer_prediction_horizontal_size = Get_Bits_i(14);
        marker_bit(str_sequence_scalable_extension);
        lower_layer_prediction_vertical_size = Get_Bits_i(14);
        horizontal_subsampling_factor_m = Get_Bits_i(5);
        horizontal_subsampling_factor_n = Get_Bits_i(5);
        vertical_subsampling_factor_m = Get_Bits_i(5);
        vertical_subsampling_factor_n = Get_Bits_i(5);
    }

    if (ld->scalable_mode == SC_TEMP)
        Error(str_temporal_scalability_not_implemented);
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", picture_display_extension);
#ifdef SKIP_ASM
extern int D_00509598[];
extern int D_005095C0[];
extern int D_005095D0[];
extern char str_picture_display_extension_first_marker_b[];
extern char str_picture_display_extension_second_marker[];

/**
 * Parses an MPEG-2 picture display extension (frame centre offsets).
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). The
 * number of offsets is 1 for progressive sequences unless repeat-first-field (3 with top-field-first, else 2); for
 * interlaced, 1 for field pictures or frames without repeat-first-field, else 3 or 2 the same way. Each offset reads 16
 * bits into D_005095C0[i] and D_005095D0[i], each followed by a marker bit.
 */
extern "C" void picture_display_extension(void)
{
    int n;
    int i;
    if (mpeg2_progressive_sequence[0] != 0) {
        if (D_00509598[0] == 0) {
            n = 1;
        } else {
            n = mpeg2_top_field_first[0] != 0 ? 3 : 2;
        }
    } else if (mpeg2_picture_structure[0] != FRAME_PICTURE) {
        n = 1;
    } else {
        n = D_00509598[0] != 0 ? 3 : 2;
    }
    for (i = 0; i < n; i++) {
        D_005095C0[i] = Get_Bits(0x10);
        marker_bit(str_picture_display_extension_first_marker_b);
        D_005095D0[i] = Get_Bits(0x10);
        marker_bit(str_picture_display_extension_second_marker);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", picture_coding_extension);
#ifdef SKIP_ASM
extern int D_00509570[];
extern int D_00509580[];
extern int D_0050958C[];
extern int D_00509590[];
extern int D_00509594[];
extern int D_0050959C[];
extern int D_005095A0[];
extern int D_005095A4[];
extern int D_005095A8[];
extern int D_005095AC[];
extern int D_005095B0[];
extern int D_005095B4[];
extern int D_005095B8[];

/**
 * Parses an MPEG-2 picture coding extension.
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). Reads
 * the four f_codes (4 bits each, D_00509570), intra DC precision, picture structure, top field first, frame pred frame
 * DCT, concealment vectors, q-scale type (ld +0x428), intra VLC format, alternate scan (ld +0x42C), repeat first field,
 * chroma 420 type, progressive frame and the composite display flag with its fields.
 */
extern "C" void picture_coding_extension(void)
{
    D_00509570[0] = Get_Bits(4);
    D_00509570[1] = Get_Bits(4);
    D_00509570[2] = Get_Bits(4);
    D_00509570[3] = Get_Bits(4);
    D_00509580[0] = Get_Bits(2);
    mpeg2_picture_structure[0] = Get_Bits(2);
    mpeg2_top_field_first[0] = Get_Bits(1);
    D_0050958C[0] = Get_Bits(1);
    D_00509590[0] = Get_Bits(1);
    ld->q_scale_type = Get_Bits(1);
    D_00509594[0] = Get_Bits(1);
    ld->alternate_scan = Get_Bits(1);
    D_00509598[0] = Get_Bits(1);
    D_0050959C[0] = Get_Bits(1);
    D_005095A0[0] = Get_Bits(1);
    D_005095A4[0] = Get_Bits(1);
    if (D_005095A4[0] != 0) {
        D_005095A8[0] = Get_Bits(1);
        D_005095AC[0] = Get_Bits(3);
        D_005095B0[0] = Get_Bits(1);
        D_005095B4[0] = Get_Bits(7);
        D_005095B8[0] = Get_Bits(8);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", picture_spatial_scalable_extension);
#ifdef SKIP_ASM
extern int D_005095F8[];
extern int D_005095FC[];
extern int D_00509600[];
extern int D_00509604[];
extern int D_00509608[];
extern int D_0050960C[];
extern char str_picture_spatial_scalable_extension_first[];
extern char str_picture_spatial_scalable_extension_secon[];

/**
 * Reads an MPEG-2 picture spatial scalable extension header (as in the reference mpeg2decode's gethdr.c).
 *
 * Reads the lower layer's temporal reference, its signed 15-bit horizontal and vertical offsets (each after a
 * checked marker bit), the spatial-temporal weight table index and two lower-layer field flags, and marks the
 * stream as spatially scalable (ld+0x430).
 */
extern "C" void picture_spatial_scalable_extension(void)
{
    ld->pict_scal = 1;
    D_005095F8[0] = Get_Bits(10);
    marker_bit(str_picture_spatial_scalable_extension_first);
    D_005095FC[0] = Get_Bits(0xF);
    if (D_005095FC[0] >= 0x4000) {
        D_005095FC[0] -= 0x8000;
    }
    marker_bit(str_picture_spatial_scalable_extension_secon);
    D_00509600[0] = Get_Bits(0xF);
    if (D_00509600[0] >= 0x4000) {
        D_00509600[0] -= 0x8000;
    }
    D_00509604[0] = Get_Bits(2);
    D_00509608[0] = Get_Bits(1);
    D_0050960C[0] = Get_Bits(1);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/seg_2AEDC0", picture_temporal_scalable_extension);
#ifdef SKIP_ASM
extern int str_temporal_scalability_not_supported[];

/**
 * Reports that temporal scalability is unsupported (does nothing else).
 *
 * Calls Error__FPv with "temporal scalability not supported\n" (str_temporal_scalability_not_supported). Called for extension id 10 by
 * extension_and_user_data.
 */
extern "C" void picture_temporal_scalable_extension(void)
{
    Error(str_temporal_scalability_not_supported);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/seg_2AEDC0", extra_bit_information);
#ifdef SKIP_ASM
// PORT: Get_Bits1 takes a void* it never reads; this caller passes nothing, so it binds
// a no-argument declaration to the mangled symbol.
unsigned int Get_Bits1_noarg() __asm__("Get_Bits1__FPv");

/**
 * Skips the extra information bytes after a header and counts them.
 *
 * While the next bit (Get_Bits1) is 1 it drops 8 bits. Called by picture_header and slice_header.
 *
 * @return the number of extra bytes skipped
 */
extern "C" int extra_bit_information(void)
{
    int n = 0;
    while (Get_Bits1_noarg() != 0) {
        Flush_Buffer(8);
        n++;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", marker_bit__FPv);
#ifdef SKIP_ASM
/**
 * Reads one marker bit; the text naming it (the argument) is not used.
 *
 * Callers pass texts such as "sequence_header" and "copyright_extension first marker bit".
 *
 * @return the bit (Get_Bits(1))
 */
unsigned int marker_bit(void* self)
{
    return Get_Bits(1);
}
#endif


//100%
INCLUDE_ASM("ealib/seg_2AEDC0", user_data__FPv);
#ifdef SKIP_ASM
// Retail's symbol is mangled with a pointer argument, but neither this body nor next_start_code reads it.
/**
 * Skips MPEG user data by moving to the next start code.
 *
 * Forwards to next_start_code. Called by extension_and_user_data for start code 0x1B2.
 */
void user_data(void)
{
    next_start_code();
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", copyright_extension);
#ifdef SKIP_ASM
extern int D_00509610[];
extern int D_00509614[];
extern int D_00509618[];
extern int D_0050961C[];
extern int D_00509620[];
extern int D_00509624[];
extern char str_copyright_extension_first_marker_bit[];
extern char str_copyright_extension_second_marker_bit[];
extern char str_copyright_extension_third_marker_bit[];

/**
 * Reads an MPEG-2 copyright extension header into globals (as in the reference mpeg2decode's gethdr.c).
 *
 * Copyright flag, identifier, original-or-copy flag, 7 reserved bits, then the 20-, 22- and 22-bit copyright
 * number parts, each after a checked marker bit.
 */
extern "C" void copyright_extension(void)
{
    D_00509610[0] = Get_Bits(1);
    D_00509614[0] = Get_Bits(8);
    D_00509618[0] = Get_Bits(1);
    Get_Bits(7);
    marker_bit(str_copyright_extension_first_marker_bit);
    D_0050961C[0] = Get_Bits(20);
    marker_bit(str_copyright_extension_second_marker_bit);
    D_00509620[0] = Get_Bits(22);
    marker_bit(str_copyright_extension_third_marker_bit);
    D_00509624[0] = Get_Bits(22);
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", Update_Temporal_Reference_Tacking_Data);
#ifdef SKIP_ASM
extern int D_0044C3C8[];
extern int D_0044C3CC[];
extern int D_0050A098[];

/**
 * Updates the true frame number from the picture's temporal reference, handling wraps.
 *
 * Only for the base layer (ld == mpeg2_base). For a new non-B picture: a pending wrap (D_0044C3C8) adds 1024 to the
 * base (Temporal_Reference_Base); a temporal reference below the last one (D_0044C3CC) without a GOP reset (Temporal_Reference_GOP_Reset) marks a
 * wrap. Then the true frame number D_0050A098 = base + temporal reference (+1024 while a wrap is pending and the
 * reference has not passed the old one), and D_0044C37C keeps the maximum. Called by picture_header.
 */
extern "C" void Update_Temporal_Reference_Tacking_Data(void)
{
    if (ld != &mpeg2_base) {
        return;
    }
    int last;
    if (mpeg2_picture_coding_type[0] != B_TYPE && mpeg2_temporal_reference[0] != (last = D_0044C3CC[0])) {
        if (D_0044C3C8[0] != 0) {
            D_0044C3C8[0] = 0;
            Temporal_Reference_Base[0] += 0x400;
        }
        if (mpeg2_temporal_reference[0] < last && Temporal_Reference_GOP_Reset[0] == 0) {
            D_0044C3C8[0] = 1;
        }
        Temporal_Reference_GOP_Reset[0] = 0;
        D_0044C3CC[0] = mpeg2_temporal_reference[0];
    }
    D_0050A098[0] = Temporal_Reference_Base[0] + mpeg2_temporal_reference[0];
    if (D_0044C3C8[0] != 0 && D_0044C3CC[0] >= mpeg2_temporal_reference[0]) {
        D_0050A098[0] += 0x400;
    }
    D_0044C37C[0] = (D_0044C37C[0] < D_0050A098[0]) ? D_0050A098[0] : D_0044C37C[0];
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SHAPE_bpctobpp);
#ifdef SKIP_ASM
struct SHAPE_bpctobpp_sKey {
    char c;
};

extern "C" char SHAPE_type(int key);

/**
 * Converts a bits-per-component format code to its bits per pixel.
 *
 * Maps @p key to a shape type with SHAPE_type() (codes such as 4, 8, 15, 16, 555, 1555, 32 and 8888, decimal)
 * and looks the type up with SHAPE_depth(). A @p key of 0 is treated as 32.
 *
 * @param key  format code, or 0 for 32
 * @return the bits per pixel (SHAPE_depth)
 */
extern "C" int SHAPE_bpctobpp(int key)
{
    SHAPE_bpctobpp_sKey k;
    if (key == 0) {
        key = 0x20;
    }
    k.c = SHAPE_type(key);
    return SHAPE_depth((unsigned char*)(&k));
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SHAPE_imagesize);
#ifdef SKIP_ASM
/**
 * Computes the bytes needed for a texture's pixels, including its mipmap levels.
 *
 * The bits per pixel come from SHAPE_bpctobpp(fmt) (16 when it returns 15). Each level halves the size
 * (down to 1x1, where it stops), rows round up to whole bytes, and each level after the first starts 16-byte
 * aligned.
 *
 * @param w         width in pixels, 1 to 65536
 * @param height         height in pixels, 1 to 65536
 * @param fmt       pixel format code (On Tour: bpc)
 * @param maxLevel  last mipmap level to include (0 for none)
 * @return the size in bytes, or 0 for an invalid size or a format SHAPE_type() rejects
 */
extern "C" int SHAPE_imagesize(int w, int height, int fmt, int maxLevel)
{
    int total = 0;
    int bppBits = SHAPE_bpctobpp(fmt);
    int bpp = 0x10;
    if (bppBits != 0xF) bpp = bppBits;
    if (w < 1 || w > 0x10000 || height < 1) return 0;
    if (height > 0x10000) return 0;
    if (w * height > 1000000000) return 0;
    if (SHAPE_type(bppBits) == 0) return 0;
    int i;
    for (i = 0; i <= maxLevel; i++) {
        int lw = w >> i;
        int lh = height >> i;
        if (lw <= 0) lw = 1;
        if (lh <= 0) lh = 1;
        if (total != 0) total = (total + 0xF) & ~0xF;
        total += ((lw * bpp + 7) / 8) * lh;
        if (lw == 1 && lh == 1) break;
    }
    return total;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", GetNumberOfColours);
#ifdef SKIP_ASM
/**
 * Returns the palette size for a palettised bit depth.
 *
 * @param bpp  bits per pixel
 * @return 256 for 8, 16 for 4, otherwise 0
 */
extern "C" int GetNumberOfColours(int bpp)
{
    switch (bpp) {
    case 8:
        return 0x100;
    case 4:
        return 0x10;
    default:
        return 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SHAPE_createsize);
#ifdef SKIP_ASM
/**
 * Computes the full size of a SHAPE texture: header, pixels, palette and optional comment and metal-bin blocks.
 *
 * Adds a 16-byte header to SHAPE_imagesize(); a palettised format (8 bits or fewer) with a palette depth gets a
 * 16-byte aligned palette with its own 16-byte header (depth 15 counts as 16). A comment adds 8 bytes plus its
 * size, a metal bin 16 bytes plus its size.
 *
 * @param w         width in pixels
 * @param height         height in pixels
 * @param fmt       pixel format code (On Tour: bpc)
 * @param clut      palette entry depth in bits (On Tour: clutbpp), 0 for none
 * @param maxLevel  last mipmap level to include
 * @param extra1    comment size in bytes (On Tour: commentsize), 0 for none
 * @param extra2    metal bin size in bytes (On Tour: metalbinsize), 0 for none
 * @return the total size in bytes
 */
extern "C" int SHAPE_createsize(int w, int height, int fmt, int clut, int maxLevel, int extra1, int extra2)
{
    int bppBits = SHAPE_bpctobpp(fmt);
    int size = SHAPE_imagesize(w, height, fmt, maxLevel);
    size += 0x10;
    if (bppBits < 9 && clut != 0) {
        if (clut == 0xF) clut = 0x10;
        if (size != 0) size = (size + 0xF) & ~0xF;
        int n = GetNumberOfColours(bppBits) * clut / 8 + 0x10;
        size = ((size + 0xF) & ~0xF) + n;
    }
    if (extra1 != 0) {
        int withHeader = size + 8;
        size = withHeader + extra1;
    }
    if (extra2 != 0) {
        int withHeader = size + 0x10;
        size = withHeader + extra2;
    }
    return size;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SHAPE_createat);
#ifdef SKIP_ASM
// PORT: memset-like fill called with an unsigned all-ones value here
extern "C" void MEM_fill_u(void* dst, unsigned int value, int size) __asm__("MEM_fill");
extern "C" unsigned char SHAPE_cluttype(int clut);

static inline unsigned char* texData_27C8(SHAPEIMAGE* t)
{
    if (t->flags & 0x1000) {
        return (unsigned char*)t + t->dataoffset;
    }
    return (unsigned char*)t + 0x10;
}

/**
 * Lays out a new SHAPE in caller-provided memory: header, then the palette, comment and metal-bin blocks it
 * asks for, linked in a chain.
 *
 * A 32-bit or wider palette starts as a grey ramp; narrower ones are filled with 0xFF.
 *
 * @param tex  memory for the shape, sized by SHAPE_createsize (On Tour SHAPE* shp)
 * @param w  width in pixels
 * @param height  height in pixels
 * @param fmt  pixel format; 0 means 32 bpp (On Tour bpp)
 * @param clut  palette colour depth, 0 for none (On Tour clutbpp)
 * @param levels  number of mipmap levels (On Tour mipmaplevels)
 * @param extra1  comment size, 0 for none (On Tour commentsize)
 * @param extra2  metal-bin size, 0 for none (On Tour metalbinsize)
 */
extern "C" void SHAPE_createat(void* tex, int w, int height, int fmt, int clut, int levels, int extra1, int extra2)
{
    SHAPE* texHeader = (SHAPE*)tex;
    int bpp = 0x20;
    if (fmt != 0) bpp = fmt;
    char shapeType = SHAPE_type(bpp);
    MEM_fill(texHeader, 0, 0x10);
    texHeader->type = shapeType;
    texHeader->width = w;
    texHeader->height = height;
    texHeader->mipmaps = levels;
    SHAPE* hdr = texHeader;
    // ORIGINAL-PTR: the shape's block chain is laid out in raw memory: the palette, comment (0x6F, length at +4) and
    // metal-bin (0x69, flags at +6, data at +0x10) blocks follow the image at byte offsets, linked by next
    unsigned char* cursor = (unsigned char*)hdr + (SHAPE_imagesize(w, height, bpp, levels) + 0x10);
    if (bpp < 9 && clut != 0) {
        int n = GetNumberOfColours(bpp);
        unsigned char cfmt = SHAPE_cluttype(clut);
        int off = ((cursor - (unsigned char*)hdr) + 0xF) & ~0xF;
        cursor = (unsigned char*)hdr + off;
        int cbits = 0x10;
        if (clut != 0xF) cbits = clut;
        hdr->next = off;
        MEM_fill(cursor, 0, 0x10);
        ((SHAPE*)cursor)->type = cfmt;
        ((SHAPE*)cursor)->height = 1;
        ((SHAPE*)cursor)->width = n;
        if (clut >= 0x20) {
            SHAPERGBA* pal = (SHAPERGBA*)texData_27C8((SHAPEIMAGE*)cursor);
            for (int i = 0; i < n; i++) {
                pal[i].b = i;
                pal[i].g = i;
                pal[i].r = i;
                pal[i].a = 0xFF;
            }
        } else {
            MEM_fill_u(texData_27C8((SHAPEIMAGE*)cursor), 0xFFFFFFFF, n * cbits / 8);
        }
        hdr = (SHAPE*)cursor;
        cursor += n * cbits / 8 + 0x10;
    }
    if (extra1 != 0) {
        hdr->next = cursor - (unsigned char*)hdr;
        hdr = (SHAPE*)cursor;
        MEM_fill(cursor, 0, extra1 + 8);
        *(int*)(cursor + 4) = extra1;
        cursor[0] = 111;
        cursor += extra1 + 8;
    }
    if (extra2 != 0) {
        hdr->next = cursor - (unsigned char*)hdr;
        MEM_fill(cursor, 0, extra2 + 0x10);
        cursor[0] = 105;
        *(short*)(cursor + 6) = 0x10;
        *(int*)(cursor + 0x10) = 0x455355;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/seg_2AEDC0", SHAPE_create);
#ifdef SKIP_ASM
extern void* (*SHAPE_memallocalign_view[])(char* name, int size, int a2, int align,
                                           int heap) __asm__("SHAPE_memallocalign");

/**
 * Allocates and initialises a SHAPE texture.
 *
 * Sizes it with SHAPE_createsize(), allocates it 16-byte aligned through the SHAPE_memallocalign hook under the
 * name "SHP<w>x<h>x<fmt>", then lays it out with SHAPE_createat().
 *
 * @param w         width in pixels
 * @param height         height in pixels
 * @param fmt       pixel format code (On Tour: bpp)
 * @param clut      palette entry depth in bits, 0 for none
 * @param maxLevel  last mipmap level to include
 * @param heap      memory type passed to the allocator (On Tour: memtype)
 * @param extra1    comment size in bytes, 0 for none
 * @param extra2    metal bin size in bytes, 0 for none
 * @return the new texture, or 0 when the size is invalid or the allocation fails
 */
extern "C" void* SHAPE_create(unsigned int w, int height, int fmt, int clut, int maxLevel, int heap, int extra1, int extra2)
{
    char name[16];
    void* tex = 0;
    int size = SHAPE_createsize(w, height, fmt, clut, maxLevel, extra1, extra2);
    if (size != 0) {
        sprintf(name, "SHP%dx%dx%d", w, height, fmt);
        tex = SHAPE_memallocalign_view[0](name, size, 0, 0x10, heap);
        if (tex != 0) {
            SHAPE_createat(tex, w, height, fmt, clut, maxLevel, extra1, extra2);
        }
    }
    return tex;
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SHAPE_destroy);
#ifdef SKIP_ASM
/**
 * Destroys a SHAPE: clears its type byte and frees it.
 *
 * Frees through the SHAPE library's free callback SHAPE_memfree. Called by the video frame destructor PS2_SONY_FRAME__PS2_SONY_FRAME on the
 * image its constructor made with SHAPE_create.
 *
 * @param shp  the SHAPE (On Tour shp)
 */
extern "C" void SHAPE_destroy(SHAPE* shp)
{
    shp->type = 0;
    SHAPE_memfree[0]((char*)shp);
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", decodeAlpha);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Decodes one 4x4 alpha block into the alpha bytes of dst: mode 3 is DXT3 (explicit 4-bit alpha),
// anything else is DXT5 (two endpoints + 3-bit indices).
// NOTE: the DXT3 path steps through dst as `unsigned long` (64-bit on the EE), not as 32-bit pixels.
// PORT: callers declare decodeAlpha with char* parameters; defined under an asm label.
extern "C" void decodeAlpha_impl(ulong* dst, int stride, unsigned char* src, int mode) __asm__("decodeAlpha");
/**
 * Decodes the alpha of one DXT block into the alpha bytes of its 4x4 texels.
 *
 * Mode 3 (DXT3) has explicit 4-bit alpha; otherwise (DXT5) two endpoints with 6 interpolated levels, or 4
 * plus 0
 * and 255.
 *
 * @param dst  the block's first output texel (On Tour d)
 * @param stride  bytes per output row (On Tour rowbytes)
 * @param src  the compressed alpha block (On Tour blockbuf)
 * @param mode  the DXT type (On Tour dxttype)
 */
extern "C" void decodeAlpha_impl(ulong* dst, int stride, unsigned char* src, int mode)
{
    if (mode == 3) {
        for (unsigned int y = 0; y < 4; y++) {
            for (unsigned int x = 0; x < 2; x++) {
                unsigned char alphas = *src++;
                unsigned int lo = alphas & 0xF;
                *dst = (*dst & 0xFFFFFF) | (int)((lo | (lo << 4)) << 24);
                dst++;
                unsigned int hi = alphas & 0xF0;
                *dst = (*dst & 0xFFFFFF) | (int)((hi | (hi >> 4)) << 24);
                dst++;
            }
            // ORIGINAL-PTR: the output is a bitmap whose rows lie stride bytes apart
            dst = (ulong*)((char*)dst + stride - 0x20);
        }
        return;
    }
    unsigned char* curPtr = src;
    // DXT5 writes the alpha byte of each 32-bit RGBA texel
    unsigned char* dstAlpha = &((SHAPERGBA*)dst)->a;
    unsigned char alpha0 = *curPtr++;
    unsigned char alpha1 = *curPtr++;
    unsigned char alpha2, alpha3, alpha4, alpha5, alpha6, alpha7;
    if (alpha0 > alpha1) {
        alpha2 = (6 * alpha0 + alpha1 + 3) / 7;
        alpha3 = (5 * alpha0 + 2 * alpha1 + 3) / 7;
        alpha4 = (4 * alpha0 + 3 * alpha1 + 3) / 7;
        alpha5 = (3 * alpha0 + 4 * alpha1 + 3) / 7;
        alpha6 = (2 * alpha0 + 5 * alpha1 + 3) / 7;
        alpha7 = (alpha0 + 6 * alpha1 + 3) / 7;
    } else {
        alpha2 = (4 * alpha0 + alpha1 + 2) / 5;
        alpha3 = (3 * alpha0 + 2 * alpha1 + 2) / 5;
        alpha4 = (2 * alpha0 + 3 * alpha1 + 2) / 5;
        alpha5 = (alpha0 + 4 * alpha1 + 2) / 5;
        alpha6 = 0;
        alpha7 = 0xFF;
    }
    for (int i = 0; i < 2; i++) {
        ulong bits = *(ulong*)curPtr;
        curPtr += 3;
        for (int y = 0; y < 2; y++) {
            for (int x = 0; x < 4; x++) {
                unsigned char idx = bits & 7;
                bits >>= 3;
                switch (idx) {
                case 0: *dstAlpha = alpha0; break;
                case 1: *dstAlpha = alpha1; break;
                case 2: *dstAlpha = alpha2; break;
                case 3: *dstAlpha = alpha3; break;
                case 4: *dstAlpha = alpha4; break;
                case 5: *dstAlpha = alpha5; break;
                case 6: *dstAlpha = alpha6; break;
                case 7: *dstAlpha = alpha7; break;
                }
                dstAlpha += 4;
            }
            dstAlpha += stride - 0x10;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", decodeRGB);
#ifdef SKIP_ASM
// PORT: 64-bit `ulong` palette entries (`long` is 8 bytes on this compiler).
static inline unsigned short dxtTo1555_2E78(unsigned short c)
{
    if (c != 0) {
        // the alpha bit is a sign-extended short constant (forces the final 16-bit mask)
        int g = ((c >> 1) & 0x3E0) | (short)0x8000;
        c = ((c & 0x1F) << 10) | g | (c >> 11);
    }
    return c;
}

/**
 * Decodes the colour part of one DXT block into 4 rows of 4 texels.
 *
 * Builds the four-colour palette from the two 565 endpoints (5:3 and 3:5 blends, or their average and
 * transparent
 * black when the first is not larger) and converts it with dxtTo1555. Despite the names, @p src is the output
 * and
 * @p dst the compressed block.
 *
 * @param src  the block's first output texel (On Tour d)
 * @param pitch  bytes per output row (On Tour rowbytes)
 * @param dst  the compressed colour block (On Tour blockbuf)
 */
// Decode one DXT1 block into 4 rows of 4 64-bit texels.
extern "C" void decodeRGB(char* src, int pitch, char* dst)
{
    ulong pal[4];
    ulong endpoints = *(ulong*)dst;
    ulong color0 = ((endpoints & 0x1F) << 3) | ((endpoints & 0x7E0) << 5) | ((endpoints & 0xF800) << 8);
    ulong color1 = ((endpoints >> 13) & 0xF8) | ((endpoints >> 11) & 0xFC00) | ((endpoints & 0xF8000000) >> 8);
    pal[0] = color0 | 0x40204;
    pal[1] = color1 | 0x40204;
    if (color0 >= color1) {
        int blue0 = color0 & 0xFF0000;
        int blue1 = color1 & 0xFF0000;
        int green0 = color0 & 0xFF00;
        int green1 = color1 & 0xFF00;
        int red0 = color0 & 0xFF;
        int red1 = color1 & 0xFF;
        pal[2] = ((((blue0 * 5 + blue1 * 3) >> 3) & 0xFF0000) | (((green0 * 5 + green1 * 3) >> 3) & 0xFF00)) | (((red0 * 5 + red1 * 3) >> 3) & 0xFF);
        pal[3] = (((((blue0 * 3 + blue1 * 5) >> 3) & 0xFF0000) | (((green0 * 3 + green1 * 5) >> 3) & 0xFF00)) | (((red0 * 3 + red1 * 5) >> 3) & 0xFF)) | 0xFF000000UL;
    } else {
        int blue0 = color0 & 0xFF0000;
        int blue1 = color1 & 0xFF0000;
        int green0 = color0 & 0xFF00;
        int green1 = color1 & 0xFF00;
        int red0 = color0 & 0xFF;
        int red1 = color1 & 0xFF;
        pal[2] = ((ulong)((red0 + red1) | ((green0 + green1) | (blue0 + blue1))) >> 1) | 0xFF000000UL;
        pal[3] = 0;
    }
    pal[0] |= 0xFF000000;
    pal[1] |= 0xFF000000;
    pal[2] |= 0xFF000000;
    pal[0] = dxtTo1555_2E78(pal[0]);
    pal[1] = dxtTo1555_2E78(pal[1]);
    pal[2] = dxtTo1555_2E78(pal[2]);
    pal[3] = dxtTo1555_2E78(pal[3]);
    unsigned char* block = (unsigned char*)dst;  // the compressed block: endpoints, then one index byte per row
    unsigned int rowIndices;
    ulong* texel = (ulong*)src;                  // the current output row's texels
    rowIndices = block[4];
    texel[0] = pal[rowIndices & 3];
    texel[1] = pal[(rowIndices >> 2) & 3];
    texel[2] = pal[(rowIndices >> 4) & 3];
    texel[3] = pal[rowIndices >> 6];
    src += pitch;
    texel = (ulong*)src;
    rowIndices = block[5];
    texel[0] = pal[rowIndices & 3];
    texel[1] = pal[(rowIndices >> 2) & 3];
    texel[2] = pal[(rowIndices >> 4) & 3];
    texel[3] = pal[rowIndices >> 6];
    src += pitch;
    texel = (ulong*)src;
    rowIndices = block[6];
    texel[0] = pal[rowIndices & 3];
    texel[1] = pal[(rowIndices >> 2) & 3];
    texel[2] = pal[(rowIndices >> 4) & 3];
    texel[3] = pal[rowIndices >> 6];
    src += pitch;
    texel = (ulong*)src;
    rowIndices = block[7];
    texel[0] = pal[rowIndices & 3];
    texel[1] = pal[(rowIndices >> 2) & 3];
    texel[2] = pal[(rowIndices >> 4) & 3];
    texel[3] = pal[rowIndices >> 6];
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", hasAlpha);
#ifdef SKIP_ASM
/**
 * Tells whether DXT-compressed data has any alpha that is not fully opaque.
 *
 * Checks @p size / 16 blocks. Type 3 steps 16 bytes and needs both 64-bit words of each block to equal
 * 0xFFFFFFFF; any other type steps 32 bytes and needs the first 16-bit word to be 0xFFFF.
 *
 * @param buf   the compressed data
 * @param size  number of pixels (blocks are counted as size / 16)
 * @param type  DXT type (On Tour: dxttype)
 * @return true at the first block that fails the test, false when all pass
 */
extern "C" bool hasAlpha(void* buf, int size, int type)
{
    if (type == 3) {
        ulong* pixel32 = (ulong*)buf;
        int n = size / 16;
        int i;
        for (i = 0; i < n; i++) {
            ulong first = *pixel32++;
            if (first != 0xFFFFFFFF) {
                return true;
            }
            if (*pixel32 != first) {
                return true;
            }
            pixel32 += 3;
        }
    } else {
        unsigned short* pixel16 = (unsigned short*)buf;
        int n = size / 16;
        int i;
        for (i = 0; i < n; i++) {
            if (*pixel16 != 0xFFFF) {
                return true;
            }
            pixel16 += 16;
        }
    }
    return false;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/seg_2AEDC0", undxtpack);
#ifdef SKIP_ASM
extern "C" void decodeAlpha(char* src, int pitch, char* dst, int fmt);

/**
 * Decompresses a DXT-compressed image into pixels, one 4x4 block at a time.
 *
 * Types 3 and 5 use 16-byte blocks: decodeRGB() decodes the colour half (+8), and decodeAlpha() the alpha half
 * only when hasAlpha() finds non-opaque alpha. Other types use 8-byte colour-only blocks.
 *
 * @param out  the compressed data (On Tour: compressed); despite the name it is the input
 * @param src  the destination pixels (On Tour: uncompressed); despite the name it is the output
 * @param w    width in pixels
 * @param height    height in pixels
 * @param fmt  DXT type (On Tour: dxttype)
 */
// Compress a w x h image into 4x4 blocks.
extern "C" void undxtpack(void* out, char* src, int w, int height, int fmt)
{
    char* dst = (char*)out;
    int x, y;
    int n = w * height;
    if (fmt == 3 || fmt == 5) {
        if (hasAlpha(dst, n, fmt)) {
            for (y = 0; y < height; y += 4) {
                for (x = 0; x < w; x += 4) {
                    decodeRGB(src, w * 8, dst + 8);
                    decodeAlpha(src, w * 8, dst, fmt);
                    src += 0x20;
                    dst += 0x10;
                }
                src += w * 0x18;
            }
        } else {
            for (y = 0; y < height; y += 4) {
                for (x = 0; x < w; x += 4) {
                    decodeRGB(src, w * 8, dst + 8);
                    src += 0x20;
                    dst += 0x10;
                }
                src += w * 0x18;
            }
        }
    } else {
        for (y = 0; y < height; y += 4) {
            for (x = 0; x < w; x += 4) {
                decodeRGB(src, w * 4, dst);
                src += 0x20;
                dst += 8;
            }
            src += w * 0x18;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/seg_2AEDC0", SHAPE_unpack);
#ifdef SKIP_ASM
typedef struct SHAPE_3578 {
    int w0;
    short w;
    short h;
    int x8;
    unsigned int wC;
} SHAPE_3578;
#define TYPE_3578(s) (*(unsigned char *)(s))
#define NEXT_3578(s) (((s)->w0 >> 8) ? (SHAPE_3578 *)((char *)(s) + ((s)->w0 >> 8)) : 0)
extern "C" void *(*SHAPE_memalloc_3578)(char *, int, int) __asm__("SHAPE_memalloc");
extern "C" int f_3BB0_3578(SHAPE_3578 *) __asm__("SHAPE_size");
// unpack returns unpackz's decoded length (int).
extern "C" int f_47F8_3578(void *, void *) __asm__("unpack");
extern "C" SHAPE_3578 *f_4690_3578(SHAPE_3578 *) __asm__("SHAPE_clone");
extern "C" char *f_4010_3578(SHAPE_3578 *, int, int, int) __asm__("SHAPE_getpixeladr");

extern "C" int SHAPE_clonesize_3578(SHAPE_3578 *) __asm__("SHAPE_clonesize");
extern "C" void SHAPE_cloneat_3578(char *, SHAPE_3578 *) __asm__("SHAPE_cloneat");

/**
 * Returns a usable copy of a SHAPE image: decompressed when packed, decoded to 32 bpp when DXT, otherwise a
 * plain clone.
 *
 * Packed shapes (type bit 0x80) unpack into an "unShp" allocation; DXT1/3/5 (types 0x60-0x62) decode every
 * mipmap into an "undxt" allocation with the size rounded up to a multiple of 4. Attached blocks (palette,
 * name...)
 * are copied after the image. The original is left alone.
 *
 * @param shape  the shape, or 0
 * @return the new shape, or 0 for a null input
 */
extern "C" SHAPE_3578 *SHAPE_unpack(SHAPE_3578 *shape) {
    SHAPE_3578 hdr;
    SHAPE_3578 *old;
    int clonelen;
    int size;
    int fmt;
    int w;
    int alignedHeight;
    int w2;
    int mipHeight;
    short rw;
    short rh;
    int i;
    char *srcPixels;

    old = shape;
    clonelen = 0;
    size = 0;
    if (shape == 0) {
        return 0;
    }
    if (NEXT_3578(shape)) {
        clonelen = SHAPE_clonesize_3578(NEXT_3578(shape));
    }
    if (TYPE_3578(shape) & 0x80) {
        hdr = *old;
        TYPE_3578(&hdr) &= 0x7F;
        size = f_3BB0_3578(&hdr);
        shape = (SHAPE_3578 *)SHAPE_memalloc_3578("unShp", size + clonelen, 0);
        MEM_copy(shape, old, 16);
        f_47F8_3578(old + 1, shape + 1);
        TYPE_3578(shape) &= 0x7F;
    } else {
        fmt = 0;
        if (TYPE_3578(shape) == kSHAPE_DXT1) {
            fmt = 1;
        } else if (TYPE_3578(shape) == kSHAPE_DXT3) {
            fmt = 3;
        } else if (TYPE_3578(shape) == kSHAPE_DXT5) {
            fmt = 5;
        }
        if (fmt) {
            hdr = *old;
            rw = hdr.w % 4;
            rh = hdr.h % 4;
            w = hdr.w;
            alignedHeight = hdr.h;
            if (rw) {
                w += 4 - rw;
            }
            if (rh) {
                alignedHeight += 4 - rh;
            }
            hdr.w = w;
            hdr.h = alignedHeight;
            TYPE_3578(&hdr) = kSHAPE_RGB32;
            size = f_3BB0_3578(&hdr);
            shape = (SHAPE_3578 *)SHAPE_memalloc_3578("undxt", size + clonelen, 0);
            MEM_copy(shape, old, 16);
            TYPE_3578(shape) = kSHAPE_RGB32;
            shape->w = w;
            shape->h = alignedHeight;
            for (i = 0, w2 = w, mipHeight = alignedHeight; i < (int)(shape->wC >> 28) + 1; i++) {
                srcPixels = f_4010_3578(old, 0, 0, i);
                undxtpack(srcPixels, f_4010_3578(shape, 0, 0, i), w2, mipHeight, fmt);
                if (w2 >= 2) {
                    w2 >>= 1;
                }
                if (mipHeight >= 2) {
                    mipHeight >>= 1;
                }
            }
        } else {
            clonelen = 0;
            shape = f_4690_3578(shape);
        }
    }
    if (clonelen) {
        shape->w0 = TYPE_3578(shape) | (size << 8);
        SHAPE_cloneat_3578((char *)shape + size, NEXT_3578(old));
    }
    return shape;
}
#endif
