#include "common.h"
#include "ai/player.h"
#include "ealib/file.h"
#include "ealib/hlafile.h"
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

// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.
#endif

//100%
INCLUDE_ASM("ealib/rcmp/avplayer", RCMP_AV_PLAYER_AV_PLAYER);
#ifdef SKIP_ASM
// Constructs a movie player that plays video only, with the source type given.
extern "C" RCMP_AV_PLAYER* RCMP_AV_PLAYER_AV_PLAYER(RCMP_AV_PLAYER* self, char* videoSource, int videoBufferSize,
                                                    int sourceType,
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
// Constructs a movie player with separate video and audio sources.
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
// Constructs a movie player with every source parameter given.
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
// Constructs a movie player that plays video (and audio) already in memory.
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
// The chunk types that go to a tap of the stream: 'M..' (video, by its first byte) and 'SC' (sound, by the first two).
enum { kCHUNKTYPE_VIDEO = 'M', kCHUNKTYPE_SOUND = 'S' | 'C' << 8 };

static inline bool canAlloc(RCMP_RCMP_SYSTEM* a)
{
    return a->AllocMemFunc != 0 && a->FreeMemFunc != 0;
}

// Initialises a movie player: clears it, allocates its stream buffers and opens its sources.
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
    if (!canAlloc(&RCMP_rcmp_sys)) {
        DEBUG_breakIfEnabled();
        return;
    }
    if (audioSource != 0) {
        mbSeparateAudio = 1;
        mpVideoStreamBuffer =
            RCMP_rcmp_sys.AllocMemFunc("AV::VideoStreamBuffer", videoBufferSize, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
        mpAudioStreamBuffer =
            RCMP_rcmp_sys.AllocMemFunc("AV::AudioStreamBuffer", audioBufferSize, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
        mVideoStream = STREAM_create(2, 2, 1, (char*)mpVideoStreamBuffer, videoBufferSize);
        mAudioStream = STREAM_create(2, 2, 1, (char*)mpAudioStreamBuffer, audioBufferSize);
        STREAM_setpriority(mAudioStream, 152, 52);
        STREAM_setpriority(mVideoStream, 152, 52);
        STREAM_setfilter(mVideoStream, 1, 0xFF, kCHUNKTYPE_VIDEO, 1);
        STREAM_setfilter(mVideoStream, 2, 0, 0, -2);
        if (mbNoAudio == 0) {
            STREAM_setfilter(mAudioStream, 1, 0xFFFF, kCHUNKTYPE_SOUND, 1);
        } else {
            STREAM_setfilter(mAudioStream, 1, 0xFFFF, kCHUNKTYPE_SOUND, -1);
        }
        STREAM_setfilter(mAudioStream, 2, 0, 0, -2);
        int type = mSourceType;
        if (type == kAVSOURCE_FILE) {
            mAudioLoad = ASYNCFILE_load(audioSource, RCMP_rcmp_sys.m_DefaultMemDir);
            mVideoLoad = ASYNCFILE_load(videoSource, RCMP_rcmp_sys.m_DefaultMemDir);
        } else if (type == kAVSOURCE_STREAM) {
            mAudioQueue = STREAM_queuefile(mAudioStream, audioSource, 0, 0);
            mVideoQueue = STREAM_queuefile(mVideoStream, videoSource, 0, 0);
        } else if (type == kAVSOURCE_MEMORY) {
            mVideoQueue = STREAM_queuemem(mVideoStream, mVideoSource, videoDataSize, 0);
            mAudioQueue = STREAM_queuemem(mAudioStream, mAudioSource, audioDataSize, 0);
        }
    } else {
        mbSeparateAudio = 0;
        mpVideoStreamBuffer =
            RCMP_rcmp_sys.AllocMemFunc("AV::VideoStreamBuffer", videoBufferSize, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
        mpAudioStreamBuffer = 0;
        mVideoStream = STREAM_create(2, 3, 2, (char*)mpVideoStreamBuffer, videoBufferSize);
        mAudioStream = STREAM_taphandle(mVideoStream, 2);
        STREAM_setpriority(mAudioStream, 152, 52);
        STREAM_setpriority(mVideoStream, 152, 52);
        STREAM_setfilter(mVideoStream, 1, 0xFF, kCHUNKTYPE_VIDEO, 1);
        STREAM_setfilter(mVideoStream, 3, 0, 0, -2);
        if (mbNoAudio == 0) {
            STREAM_setfilter(mVideoStream, 2, 0xFFFF, kCHUNKTYPE_SOUND, 2);
        } else {
            STREAM_setfilter(mVideoStream, 2, 0xFFFF, kCHUNKTYPE_SOUND, -1);
        }
        int type = mSourceType;
        if (type == kAVSOURCE_FILE) {
            mVideoLoad = ASYNCFILE_load(videoSource, RCMP_rcmp_sys.m_DefaultMemDir);
        } else if (type == kAVSOURCE_STREAM) {
            mVideoQueue = STREAM_queuefile(mVideoStream, videoSource, 0, 0);
        } else if (type == kAVSOURCE_MEMORY) {
            mVideoQueue = STREAM_queuemem(mVideoStream, mVideoSource, videoDataSize, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/avplayer", SetSubtitle__14RCMP_AV_PLAYERP22RCMP_AV_SUBTITLE_ARRAY);
#ifdef SKIP_ASM
// Sets the movie player's subtitle table.
void RCMP_AV_PLAYER::SetSubtitle(RCMP_AV_SUBTITLE_ARRAY* table)
{
    mSubtitles = table;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/avplayer", RCMP_AV_PLAYER__AV_PLAYER);
#ifdef SKIP_ASM
// FILESYSOPTS as the RCMP library knew it: without the last member. FILESYS_getopts copies as much as size says.
struct RCMP_FILESYSOPTS {
    int size;                           // 0x00
    void* (*malloc)(const char*, int, int); // 0x04
    int (*free)(void*);                 // 0x08
    int settings[5];                    // 0x0C cdMediaMode .. REAL_filedevice
};

// Destroys a movie player: its decoder, audio object, timer, streams and buffers.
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
            FILESYS_getopts((FILESYSOPTS*)&opts);
            opts.free(fileData);
            self->mpVideoFileData = 0;
        }
    }
    {
        char* fileData = self->mpAudioFileData;
        if (fileData != 0) {
            RCMP_FILESYSOPTS opts;
            opts.size = sizeof(RCMP_FILESYSOPTS);
            FILESYS_getopts((FILESYSOPTS*)&opts);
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
static inline void* allocMem(RCMP_RCMP_SYSTEM* a, int size)
{
    return a->AllocMemFunc(str_empty_p, size, 0, 0, a->m_DefaultMemDir);
}

// Starts a movie player: finishes loading, creates its decoder, audio and timer, and decodes the first frame.
RCMP_FRAME* RCMP_AV_PLAYER::GetFirstFrame(int framesToBuffer, int timeOffsetMs)
{
    STREAM_setpriority(mAudioStream, 151, 51);
    STREAM_setpriority(mVideoStream, 151, 51);
    if (mVideoLoad != 0) {
        int size;
        ASYNCFILE_release(mVideoLoad, (void**)&mpVideoFileData, &size);
        mVideoQueue = STREAM_queuemem(mVideoStream, mpVideoFileData, size, 0);
    }
    if (mAudioLoad != 0) {
        int size;
        ASYNCFILE_release(mAudioLoad, (void**)&mpAudioFileData, &size);
        mAudioQueue = STREAM_queuemem(mAudioStream, mpAudioFileData, size, 0);
    }
    if (mbSeparateAudio == 0) {
        mAudioQueue = mVideoQueue;
    }
    if (mbNoAudio == 0) {
        RCMP_AV_AUDIO* audio = RCMP_AV_AUDIO_AV_AUDIO((RCMP_AV_AUDIO*)allocMem(&RCMP_rcmp_sys, sizeof(RCMP_AV_AUDIO)),
                                             mAudioStream, mAudioQueue);
        mpAudio = audio;
        mbTrackingAudio = audio->mStream >= 0;
    } else {
        mbTrackingAudio = 0;
    }
    mpDecoder = 0;
    if (canAlloc(&RCMP_rcmp_sys)) {
        mStreamer.m_Streamer = this;
        RCMP_CODEC_IDATA idata(&mStreamer, RCMP_avGetDataCallback,
                               (RCMP_ReleaseDataFn)RCMP_avReleaseDataCallback, framesToBuffer);
        mpDecoder = new RCMP_DECODER(&idata);
    }
    mCurrFrame = mpDecoder->GetFrame(0);
    RCMP_AV_MS_TIMER* msTimer = (RCMP_AV_MS_TIMER*)allocMem(&RCMP_rcmp_sys, sizeof(RCMP_AV_MS_TIMER));
    msTimer->m_AccTime = 0;
    msTimer->m_OldTime = TIMER_gettick();
    msTimer->m_Speed = kAVSPEED_NORMAL;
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
    SetSpeed(kAVSPEED_NORMAL);
    return mCurrFrame;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/avplayer", GetFrame__14RCMP_AV_PLAYERf);
#ifdef SKIP_ASM
// Decodes up to a goal frame and returns the movie player's current frame.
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
// Returns the subtitle that applies to the movie player's current frame.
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
// Tells whether the movie player is due to decode its next frame.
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
// Tells whether the movie player's audio has finished.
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
// Sets the movie player's playback speed; at most 4 times the normal.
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
    if (timer->m_Speed == kAVSPEED_NORMAL) {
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
// Pauses the movie player (speed 0).
void* RCMP_AV_PLAYER::Pause()
{
    return this->SetSpeed(0);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/avplayer", UnPause__14RCMP_AV_PLAYER);
#ifdef SKIP_ASM
// Resumes the movie player at normal speed.
void* RCMP_AV_PLAYER::UnPause()
{
    return this->SetSpeed(kAVSPEED_NORMAL);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/avplayer", SetVol__14RCMP_AV_PLAYERi);
#ifdef SKIP_ASM
// Sets the movie player's audio volume.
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
// The playback time in ms. The timer's, moved an eighth of the way to the sound's when they are more than 264 / 8 ms
// apart on average.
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
        SNDSTRM_status(mpAudio->mStream, &streamStatus);
        SNDSTRM_requeststatus(streamStatus.currentrequest, &requestStatus);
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

static inline unsigned int le32(unsigned char* p)
{
    return (p[3] << 24) | (p[2] << 16) | (p[1] << 8) | p[0];
}

// Fetches the next video chunk from the movie player's stream for the decoder. Quirks: the kind-2 branch (data
// without header) is unreachable, and the tag copied into a local name buffer is never used.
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
                    unsigned int size = le32(blockData + 4);
                    newChunk->m_DataToDecode = blockData;
                    newChunk->m_DataToDecodeSize = size;
                } else {
                    unsigned int size = le32(blockData + 4);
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
// Forwards the decoder's get-data call to RCMP_AV_PLAYER::getVideoChunk.
void RCMP_avGetDataCallback(RCMP_DECODER* decoder, RCMP_STREAMER* streamer, RCMP_CHUNK** out)
{
    ((RCMP_AV_PLAYER*)streamer->m_Streamer)->getVideoChunk(decoder, out);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/avplayer", releaseVideoChunk__14RCMP_AV_PLAYERP10RCMP_CHUNK);
#ifdef SKIP_ASM
// Releases a video chunk: returns its block to the stream and frees the CHUNK. EA's slip: it reads the CHUNK before
// checking it for null.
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
// Forwards the decoder's release-data call to RCMP_AV_PLAYER::releaseVideoChunk.
void RCMP_avReleaseDataCallback(void* self, void* context, int chunk)
{
    ((RCMP_AV_PLAYER*)((RCMP_STREAMER*)context)->m_Streamer)->releaseVideoChunk((RCMP_CHUNK*)chunk);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/avplayer", RCMP_AV_AUDIO_AV_AUDIO);
#ifdef SKIP_ASM
// Constructs the movie player's audio object and opens its audio stream.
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
        int streamHandle = SNDSTRM_createFromFileStream(sourceStream, &desc, 1, 0x1E, (char*)mem, size);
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
// Destroys the movie player's audio object.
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
// Sets the audio object's playback speed.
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
// Starts the audio object's queued request.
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
// Sets the audio object's volume.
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
// Tells whether the audio object's stream has finished playing.
bool RCMP_AV_AUDIO::IsAudioFinished()
{
    SNDREQUESTSTATUS b;
    SNDSTREAMSTATUS a;
    SNDSYS_entercritical();
    if (SNDSTRM_status(mStream, &a) >= 0 && SNDSTRM_requeststatus(a.currentrequest, &b) >= 0) {
        SNDSYS_leavecritical();
        return b.timetoend == 0;
    }
    SNDSYS_leavecritical();
    return false;
}
#endif
