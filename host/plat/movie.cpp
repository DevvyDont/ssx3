// Host platform layer: plat/movie, a null movie (notes/port/PLATFORM.md plat/movie; round boot, decision 5).
//
// The game plays its movies (the EA and THX logos, the intro, the reward videos) through cMoviePlayer (game code,
// kept), which drives two platform pieces:
//   - RCMP_AV_PLAYER, EA's PS2 AV player (On Tour's twin is PspAvPlayer in rcmp/av/psp): it streams the .MPC file,
//     feeds the MPEG chunks to the Sony codec (PS2_SONY_CODEC_INTERNAL: libmpeg on the IPU) and the audio to SNDSTRM,
//     and paces the frames by the audio clock;
//   - the video driver SSX_VD_create makes (SSX_VD_PS2_SINGLE_BUFFERD: GS texture tiles; On Tour's twin is
//     SSX_VD_PSP_ONE_TEXTURE).
// The host replaces both at those seams (host/replaced_functions.txt) with a player that opens nothing and has no
// frames, so the movie reports "finished" on its first update: cMoviePlayer::asyncUpdate gets no frame and asks
// RCMP_AV_PLAYER_IsAudioFinished, whose game body says 1 for a player without an audio object. The game's other AV
// player functions (the constructors, Pause / UnPause, IsAudioFinished, SetVol, GetSubtitle) run as they are.
// TODO(plat/movie): the real module (PLATFORM.md): an MPEG-2 decoder (pl_mpeg or FFmpeg) behind this player or behind a
// host codec, frames drawn by a host video driver, the audio through plat/audio.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#include <string.h>

// The game's own declarations of the two classes, seen as the game's host units see them (host_compile.py: -DSKIP_ASM
// -DHOST, warnings off), so the layouts and the asm-labelled method names are the ones the callers use.
#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ealib/avplayer.h"
#include "movie/videodriver.h"
#pragma clang diagnostic pop

#include "hostlog.h"

// ---- the AV player ----------------------------------------------------------------------------------------------

/**
 * RCMP_AV_PLAYER_Init (every constructor's body): on the PS2 it allocates the stream buffers, creates the video and
 * audio STREAMs and starts loading the sources. The null player only records the sources and is audio-less.
 */
void RCMP_AV_PLAYER::Init(char* videoSource, int videoDataSize, int videoBufferSize, char* audioSource,
                          int audioDataSize, int audioBufferSize, int sourceType, int noAudio)
{
    (void)videoDataSize, (void)videoBufferSize, (void)audioDataSize, (void)audioBufferSize, (void)noAudio;
    memset(this, 0, sizeof *this);
    mVideoSource = videoSource;
    mAudioSource = audioSource;
    mbSeparateAudio = audioSource != 0;
    mSourceType = sourceType;
    mbNoAudio = 1;
    const char* video = sourceType == 2 ? "(in memory)" : videoSource;
    const char* audio = sourceType != 2 && audioSource ? audioSource : "";
    HostLog("movie", "%s%s%s: skipped (null movie: no decoder, no audio)", video, *audio ? " + " : "", audio);
}

/** RCMP_AV_PLAYER_GetFirstFrame: on the PS2 it creates the decoder, the audio object and the clock. No frame here. */
RCMP_FRAME* RCMP_AV_PLAYER::GetFirstFrame(int framesToBuffer, int timeOffsetMs)
{
    (void)framesToBuffer;
    mTimeOffsetMs = timeOffsetMs;
    mCurrFrame = 0;
    return 0;
}

/** RCMP_AV_PLAYER_GetFrame: the frame due at @p position. There is none. */
RCMP_FRAME* RCMP_AV_PLAYER::GetFrame(float position)
{
    mGoalFrame = position;
    mCurrFrame = 0;
    return 0;
}

/** RCMP_AV_PLAYER_IsTimeForDecode: whether the next frame is due by the audio clock. Never: there are no frames. */
bool RCMP_AV_PLAYER::IsTimeForDecode()
{
    return false;
}

/** RCMP_AV_PLAYER_SetSpeed (Pause / UnPause): sets the clock's and the audio's rate. The null player has neither. */
void* RCMP_AV_PLAYER::SetSpeed(int speed)
{
    (void)speed;
    return 0;
}

/**
 * RCMP_AV_PLAYER__AV_PLAYER(self, flags): the destructor (cMoviePlayer_purge passes flags 3). Nothing was opened or
 * allocated; flags bit 0 frees the player itself to the RCMP allocator, as the game's does.
 */
extern "C" void RCMP_AV_PLAYER__AV_PLAYER(RCMP_AV_PLAYER* self, int flags)
{
    if (flags & 1)
        RCMP_rcmp_sys.FreeMemFunc(self);
}

// ---- the video driver -------------------------------------------------------------------------------------------

// The null video driver: draws nothing (no frame ever arrives). Allocated from the RCMP allocator like the PS2 one.
struct HostNullVideoDriver : public RCMP::VIDEO_DRIVER {
    explicit HostNullVideoDriver(RCMP_DECODER* framesDecoder) : RCMP::VIDEO_DRIVER(framesDecoder) {}
    static void* operator new(unsigned int size)
    {
        return RCMP_rcmp_sys.AllocMemFunc(str_empty_h, size, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
    }
    static void operator delete(void* p) { RCMP_rcmp_sys.FreeMemFunc(p); }
    virtual void SetPosition(float x, float y, float z) { (void)x, (void)y, (void)z; }
    virtual void SetScale(float sx, float sy) { (void)sx, (void)sy; }
    virtual void Draw(RCMP_FRAME* currentFrame) { (void)currentFrame; }
    virtual void ReDraw() {}
};

/** SSX_VD_create: the movie's video driver (the PS2 one cuts each frame into GS texture tiles). */
extern "C" RCMP_VIDEO_DRIVER* SSX_VD_create(RCMP_DECODER* framesDecoder, RCMP_FRAME* firstFrame,
                                            cPS2GraphicsMan* graphicsMan, int drawLayer)
{
    (void)firstFrame, (void)graphicsMan, (void)drawLayer;
    return new HostNullVideoDriver(framesDecoder);
}
