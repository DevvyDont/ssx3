#include "common.h"
#include "ai/player.h"
#include "ealib/rcmpbase.h"
#include "ealib/avsubtitle.h"
#include "ealib/avplayer.h"
#include "ealib/snd.h"
#include "ealib/ps2sonycodec.h"
#include "ealib/ealib.h"
#include "ealib/filesys.h"
#include "ealib/stream.h"
#include "ealib/threads.h"
#include "ealib/timer.h"
#include "libc.h"
#include "seg/libgcc.h"
#if !RETAIL_VTABLES
#include "placementnew.h"
#endif

//100%
INCLUDE_ASM("ealib/rcmp/avplayer", RCMP_AV_PLAYER_AV_PLAYER);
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
INCLUDE_ASM("ealib/rcmp/avplayer", AV_PLAYER1__14RCMP_AV_PLAYERPciT1iii);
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
INCLUDE_ASM("ealib/rcmp/avplayer", AV_PLAYER2__14RCMP_AV_PLAYERPciiT1iiii);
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
INCLUDE_ASM("ealib/rcmp/avplayer", AV_PLAYER3__14RCMP_AV_PLAYERPciiT1iii);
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
INCLUDE_ASM("ealib/rcmp/avplayer", Init__14RCMP_AV_PLAYERPciiT1iiii);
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
INCLUDE_ASM("ealib/rcmp/avplayer", SetSubtitle__14RCMP_AV_PLAYERP22RCMP_AV_SUBTITLE_ARRAY);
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
INCLUDE_ASM("ealib/rcmp/avplayer", RCMP_AV_PLAYER__AV_PLAYER);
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
INCLUDE_ASM("ealib/rcmp/avplayer", GetFirstFrame__14RCMP_AV_PLAYERii);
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
INCLUDE_ASM("ealib/rcmp/avplayer", GetFrame__14RCMP_AV_PLAYERf);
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
INCLUDE_ASM("ealib/rcmp/avplayer", GetSubtitle__14RCMP_AV_PLAYER);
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
INCLUDE_ASM("ealib/rcmp/avplayer", IsTimeForDecode__14RCMP_AV_PLAYER);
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
INCLUDE_ASM("ealib/rcmp/avplayer", IsAudioFinished__14RCMP_AV_PLAYER);
#ifdef SKIP_ASM
extern "C" bool IsAudioFinished__13RCMP_AV_AUDIO(RCMP_AV_AUDIO* audio);

/**
 * Tells whether the movie player's audio has finished.
 *
 * Asks the audio object (+0x0) with RCMP_AV_AUDIO::IsAudioFinished.
 *
 * @return RCMP_AV_AUDIO::IsAudioFinished's answer, or true when there is no audio object
 */
bool RCMP_AV_PLAYER::IsAudioFinished()
{
    RCMP_AV_AUDIO* audio = mpAudio;
    bool result = true;
    if (audio != 0) {
        result = audio->IsAudioFinished();
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/avplayer", SetSpeed__14RCMP_AV_PLAYERi);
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
INCLUDE_ASM("ealib/rcmp/avplayer", Pause__14RCMP_AV_PLAYER);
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
INCLUDE_ASM("ealib/rcmp/avplayer", UnPause__14RCMP_AV_PLAYER);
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
INCLUDE_ASM("ealib/rcmp/avplayer", SetVol__14RCMP_AV_PLAYERi);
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
INCLUDE_ASM("ealib/rcmp/avplayer", SyncedAudioTime__14RCMP_AV_PLAYER);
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
INCLUDE_ASM("ealib/rcmp/avplayer", getVideoChunk__14RCMP_AV_PLAYERPQ24RCMP7DECODERPP10RCMP_CHUNK);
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
INCLUDE_ASM("ealib/rcmp/avplayer", RCMP_avGetDataCallback__FPvT0);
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
INCLUDE_ASM("ealib/rcmp/avplayer", releaseVideoChunk__14RCMP_AV_PLAYERP10RCMP_CHUNK);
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
INCLUDE_ASM("ealib/rcmp/avplayer", RCMP_avReleaseDataCallback__FPvT0i);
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
INCLUDE_ASM("ealib/rcmp/avplayer", RCMP_AV_AUDIO_AV_AUDIO);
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
INCLUDE_ASM("ealib/rcmp/avplayer", RCMP_AV_AUDIO__AV_AUDIO);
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
INCLUDE_ASM("ealib/rcmp/avplayer", SetSpeed__13RCMP_AV_AUDIOi);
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
INCLUDE_ASM("ealib/rcmp/avplayer", StartSound__13RCMP_AV_AUDIO);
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
INCLUDE_ASM("ealib/rcmp/avplayer", SetVol__13RCMP_AV_AUDIOi);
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
INCLUDE_ASM("ealib/rcmp/avplayer", IsAudioFinished__13RCMP_AV_AUDIO);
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
