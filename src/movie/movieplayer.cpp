#include "common.h"
#include "mem/memstd.h"
#include "movie/videodriver.h"
#include "movie/movieplayer.h"
#include "render/ps2graphicsman.h"
#include "online/commchannel.h"
#include "ealib/rcmpbase.h"
#include "ealib/avplayer.h"
#include "util/cfm_sav.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "ealib/threads.h"
#include "fe/ovstate.h"
#include "input/inputmap.h"
#include "movie/ps2/ps2videodriver.h"

#ifdef SKIP_ASM
extern "C" void* MEM_free(void* self);
void* MEM_allocalign(void* name, int size, int alignment, int hdrSize, int memType);
#endif

//100%
INCLUDE_ASM("movie/movieplayer", SetDefaults__17tMoviePlayOptions);
#ifdef SKIP_ASM
/**
 * Fills a movie play-options block with its defaults: play speed (+0x20) 1.0, draw layer (+0x1C) 31, and every other
 * word (video file +0x0, audio file +0x4, flags +0x8..+0x14, memory type +0x18) 0.
 *
 * Callers (cVidEngine::ReadyVideo, cRealFE's movie start, the rewards video player) fill it in before
 * cMoviePlayer::init.
 */
void tMoviePlayOptions::SetDefaults()
{
    fPlaySpeed = 1.0f;
    iDrawLayer = 31;
    sVideoFileName = 0;
    sAudioFileName = 0;
    bFullScreen = 0;
    bSoundOn = 0;
    bPreLoad = 0;
    bSoftware = 0;
    iMemType = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("movie/movieplayer", __12cMoviePlayer);
#ifdef SKIP_ASM
extern "C" void SetSSXREALDefaults__12cMoviePlayer();

/**
 * Constructs a movie player (0x44 bytes): installs the movie memory callbacks (cMoviePlayer::SetSSXREALDefaults), sets the play options
 * (+0x14) to their defaults (tMoviePlayOptions::SetDefaults), copies the default play speed (+0x34) to the speed (+0x10) and clears the
 * finished (+0x0), paused (+0x8) and frame (+0xC) words, the decoder (+0x38), the video driver (+0x3C) and the
 * new-frame flag (+0x40).
 */
cMoviePlayer::cMoviePlayer()
{
    cMoviePlayer::SetSSXREALDefaults();
    m_PlayOp.SetDefaults();
    m_fSpeed = m_PlayOp.fPlaySpeed;
    m_pPlayer = 0;
    m_pVd = 0;
    mpCurrFrame = 0;
    mbNewFrame = 0;
    mbPaused = 0;
}
#endif

//100%
INCLUDE_ASM("movie/movieplayer", _$_12cMoviePlayer);
#ifdef SKIP_ASM
extern "C" void purge__12cMoviePlayer(cMoviePlayer* self);

/**
 * Destroys a movie player: releases everything (cMoviePlayer::purge) and frees the object when g++'s delete flag bit 0
 * is set.
 */
cMoviePlayer::~cMoviePlayer()
{
    purge();
}
#endif

//100%
INCLUDE_ASM("movie/movieplayer", init1__12cMoviePlayerPCc);
#ifdef SKIP_ASM
extern "C" void init__12cMoviePlayerR17tMoviePlayOptions(void* self, void* info);

/**
 * Opens the movie @p videoFile with default play options: purges the player (cMoviePlayer::purge), fills a play-options block with
 * defaults (tMoviePlayOptions::SetDefaults), sets its video file to @p videoFile and opens it (cMoviePlayer::init).
 *
 * @param videoFile  the video file name
 */
void cMoviePlayer::init1(const char* videoFile)
{
    tMoviePlayOptions info;
    purge();
    info.SetDefaults();
    info.sVideoFileName = videoFile;
    init(info);
}
#endif

//100%
INCLUDE_ASM("movie/movieplayer", init__12cMoviePlayerR17tMoviePlayOptions);
#ifdef SKIP_ASM
extern "C" void* RCMP_AV_PLAYER_AV_PLAYER(void* mem, const char* videoFile, int a2, int a3, int a4);


/**
 * Opens a movie: purges the player (cMoviePlayer::purge), copies the 0x24-byte play options @p cfg to +0x14 and creates the
 * REAL decoder (+0x38).
 *
 * Copies the options' play speed (+0x34) to the speed (+0x10). The decoder memory (0x78 bytes) comes from the movie
 * allocator table RCMP_rcmp_sys. With an audio file name (+0x18, non-empty) it builds the decoder with RCMP_AV_PLAYER::AV_PLAYER1
 * (video +0x14, 0x60000, audio file, 0x20000), else with RCMP_AV_PLAYER_AV_PLAYER (video, 0x80000); both also get whether the
 * options word +0x24 is set and whether the word +0x1C is clear. Callers then start it with cMoviePlayer::asyncPlay.
 *
 * @param cfg  the play options (filled from tMoviePlayOptions::SetDefaults's defaults)
 * @return 1 (always)
 */
int cMoviePlayer::init(tMoviePlayOptions& cfg)
{
    purge();
    int soundOff = 1;
    *(&m_PlayOp) = cfg;
    int optionSet = 0;
    if (m_PlayOp.bPreLoad != 0) {
        optionSet = 1;
    }
    if (m_PlayOp.bSoundOn != 0) {
        soundOff = 0;
    }
    m_fSpeed = m_PlayOp.fPlaySpeed;
    char* name = (char*)m_PlayOp.sAudioFileName;
    if (name != 0 && *name != 0) {
        RCMP_AV_PLAYER* mem = (RCMP_AV_PLAYER*)RCMP_rcmp_sys.AllocMemFunc("", 0x78, 0, 0,
                                                                          RCMP_rcmp_sys.m_DefaultMemDir);
        m_pPlayer = (RCMP_AV_PLAYER*)mem->AV_PLAYER1((char*)m_PlayOp.sVideoFileName, 0x60000,
                                                     (char*)m_PlayOp.sAudioFileName, 0x20000, optionSet, soundOff);
    } else {
        void* mem = RCMP_rcmp_sys.AllocMemFunc("", 0x78, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
        m_pPlayer = (RCMP_AV_PLAYER*)RCMP_AV_PLAYER_AV_PLAYER(mem, m_PlayOp.sVideoFileName, 0x80000, optionSet, soundOff);
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("movie/movieplayer", purge__12cMoviePlayer);
#ifdef SKIP_ASM
/**
 * Releases the player's movie resources and resets its state.
 *
 * With a decoder (+0x38) and a video driver (+0x3C) it first flushes the renderer (graphics manager slot 19,
 * cGraphicsMan::FlushRenderer); a pending frame (+0x40, +0xC) goes back to the decoder (RCMP::DECODER::ReleaseFrame).
 * The driver is deleted (vtable slot 1, flags 3) and the active-player count cMoviePlayer::m_isPlaying decremented, the
 * decoder is deleted (RCMP_AV_PLAYER__AV_PLAYER, flags 3), and the finished, redraw, paused, frame and new-frame words
 * are cleared.
 */
void cMoviePlayer::purge()
{
    cMoviePlayer* moviePlayer = this;
    if (moviePlayer->m_pPlayer != 0 && moviePlayer->m_pVd != 0) {
        cGraphicsMan_TheGraphicsMan->FlushRenderer();
    }
    if (moviePlayer->mbNewFrame != 0 && moviePlayer->mpCurrFrame != 0) {
        moviePlayer->m_pPlayer->mpDecoder->ReleaseFrame((RCMP_FRAME*)moviePlayer->mpCurrFrame);
    }
    RCMP_VIDEO_DRIVER* videoDriver = moviePlayer->m_pVd;
    if (videoDriver != 0) {
        delete videoDriver;
        moviePlayer->m_pVd = 0;
        cMoviePlayer::m_isPlaying--;
    }
    char* decoderObj = ((char*)moviePlayer->m_pPlayer);
    if (decoderObj != 0) {
        RCMP_AV_PLAYER__AV_PLAYER((RCMP_AV_PLAYER*)decoderObj, 3);
        moviePlayer->m_pPlayer = 0;
    }
    moviePlayer->mbMovieFinished = 0;
    moviePlayer->mbReDraw = 0;
    moviePlayer->mbPaused = 0;
    moviePlayer->mpCurrFrame = 0;
    moviePlayer->mbNewFrame = 0;
}
#endif

//100%
INCLUDE_ASM("movie/movieplayer", startPlay__12cMoviePlayer);
#ifdef SKIP_ASM
/**
 * Starts playback: fetches the first frame (RCMP_AV_PLAYER::GetFirstFrame(decoder, 1, 33)) into +0xC and sets the new-frame flag
 * (+0x40), pauses the decoder (RCMP_AV_PLAYER::Pause), creates the video driver for that frame (SSX_VD_create with the
 * decoder's +0x64, the frame, cGraphicsMan_TheGraphicsMan and the draw layer +0x30) into +0x3C, resumes the decoder
 * (RCMP_AV_PLAYER::UnPause) and increments the active-player count cMoviePlayer::m_isPlaying.
 *
 * Clears the finished (+0x0) and redraw (+0x4) words first.
 */
void cMoviePlayer::startPlay()
{
    mbMovieFinished = 0;
    mbReDraw = 0;
    mpCurrFrame = 0;
    mpCurrFrame = m_pPlayer->GetFirstFrame(1, 33);
    mbNewFrame = 1;
    m_pPlayer->Pause();
    m_pVd = SSX_VD_create(m_pPlayer->mpDecoder, (RCMP_FRAME*)mpCurrFrame, cGraphicsMan_TheGraphicsMan,
                          m_PlayOp.iDrawLayer);
    m_pPlayer->UnPause();
    cMoviePlayer::m_isPlaying++;
}
#endif

//100%
INCLUDE_ASM("movie/movieplayer", syncPlay__12cMoviePlayer);
#ifdef SKIP_ASM
/**
 * Plays the whole movie before returning, when a decoder (+0x38) exists.
 *
 * Starts playback (cMoviePlayer::startPlay), then until finished (+0x0): draws the frame (driver slot 5 when redraw +0x4 is set,
 * else slot 4 with the frame +0xC), shows it (graphics manager slot 20, cPS2GraphicsMan::DrawFrame), runs
 * SYNCTASK_run(0) and THREAD_yield(0), and when the decoder is due (RCMP_AV_PLAYER::IsTimeForDecode) completes the draw (driver slot 6)
 * and fetches the next frame for the decoder's time (+0x48, RCMP_AV_PLAYER::GetFrame). Without a frame it asks RCMP_AV_PLAYER::IsAudioFinished
 * whether the movie has finished. Clears the new-frame flag (+0x40) at the end.
 */
void cMoviePlayer::syncPlay()
{
    cMoviePlayer* moviePlayer = this;
    if (moviePlayer->m_pPlayer != 0) {
        moviePlayer->startPlay();
        do {
            if (moviePlayer->mbReDraw != 0) {
                moviePlayer->m_pVd->ReDraw();
            } else {
                moviePlayer->m_pVd->Draw((RCMP_FRAME*)moviePlayer->mpCurrFrame);
            }
            cGraphicsMan_TheGraphicsMan->DrawFrame();
            SYNCTASK_run(0);
            THREAD_yield(0);
            if (moviePlayer->m_pPlayer->IsTimeForDecode() != 0) {
                moviePlayer->m_pVd->CompleteDraw();
                moviePlayer->mpCurrFrame = moviePlayer->m_pPlayer->GetFrame(moviePlayer->m_pPlayer->mGoalFrame);
                moviePlayer->mbReDraw = 0;
            } else {
                moviePlayer->mbReDraw = 1;
            }
            if (moviePlayer->mpCurrFrame == 0) {
                moviePlayer->mbReDraw = 1;
                moviePlayer->mbMovieFinished = moviePlayer->m_pPlayer->IsAudioFinished();
            }
        } while (moviePlayer->mbMovieFinished == 0);
        moviePlayer->mbNewFrame = 0;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("movie/movieplayer", asyncPlay__12cMoviePlayer);
#ifdef SKIP_ASM
/**
 * Starts asynchronous playback: when a decoder (+0x38) exists, starts it (cMoviePlayer::startPlay).
 *
 * @return true when started, false without a decoder
 */
bool cMoviePlayer::asyncPlay()
{
    if (m_pPlayer == 0) {
        return false;
    }
    startPlay();
    return true;
}
#endif

//100%
INCLUDE_ASM("movie/movieplayer", asyncRender__12cMoviePlayeri);
#ifdef SKIP_ASM
/**
 * Draws the movie for this frame, when a decoder (+0x38) and a video driver (+0x3C) exist.
 *
 * Redraws the last image (driver slot 5) when @p force is set, when paused (+0x8), when no new frame is waiting (+0x40)
 * and redraw (+0x4) is set, or when the movie has finished (+0x0); otherwise draws the current frame (driver slot 4
 * with +0xC) and clears the new-frame flag.
 *
 * @param force  nonzero to redraw the previous image
 */
void cMoviePlayer::asyncRender(int force)
{
    if (m_pPlayer == 0) {
        return;
    }
    RCMP_VIDEO_DRIVER* videoDriver = m_pVd;
    if (videoDriver == 0) {
        return;
    }
    if (force != 0 || mbPaused != 0
        || (mbNewFrame == 0 && mbReDraw != 0)
        || mbMovieFinished != 0) {
        m_pVd->ReDraw();
    } else {
        videoDriver->Draw((RCMP_FRAME*)mpCurrFrame);
        mbNewFrame = 0;
    }
}
#endif

//100%
INCLUDE_ASM("movie/movieplayer", asyncUpdate__12cMoviePlayer);
#ifdef SKIP_ASM
/**
 * Movie player step: decodes the next frame when it is due and notices when the movie has finished.
 *
 * If no frame is waiting (+0x40) and RCMP_AV_PLAYER::IsTimeForDecode says the decoder (+0x38) is due, calls virtual slot 6 of +0x3C,
 * gets a frame for the decoder's time (+0x48) with RCMP_AV_PLAYER::GetFrame into +0xC and marks it waiting; otherwise sets
 * +0x4. When there is no frame and the movie is not finished (+0x0), clears the waiting flag and stores
 * RCMP_AV_PLAYER::IsAudioFinished's answer (audio finished) in +0x0.
 */
void cMoviePlayer::asyncUpdate()
{
    if (mbNewFrame == 0 && m_pPlayer->IsTimeForDecode() != 0) {
        m_pVd->CompleteDraw();
        RCMP_AV_PLAYER* player = m_pPlayer;
        mpCurrFrame = player->GetFrame(player->mGoalFrame);
        mbNewFrame = 1;
        mbReDraw = 0;
    } else {
        mbReDraw = 1;
    }
    if (mpCurrFrame == 0 && mbMovieFinished == 0) {
        mbNewFrame = 0;
        mbReDraw = 1;
        mbMovieFinished = m_pPlayer->IsAudioFinished();
    }
}
#endif

//100%
INCLUDE_ASM("movie/movieplayer", asyncPause__12cMoviePlayer);
#ifdef SKIP_ASM
/**
 * Pauses the movie: when a decoder (+0x38) and a driver (+0x3C) exist and it is neither finished (+0x0) nor already
 * paused (+0x8), pauses the decoder (RCMP_AV_PLAYER::Pause) and sets the paused word.
 */
void cMoviePlayer::asyncPause()
{
    RCMP_AV_PLAYER* handle = m_pPlayer;
    if (handle != 0 && m_pVd != 0 && mbMovieFinished == 0
        && mbPaused == 0) {
        handle->Pause();
        mbPaused = 1;
    }
}
#endif

//100%
INCLUDE_ASM("movie/movieplayer", asyncResume__12cMoviePlayer);
#ifdef SKIP_ASM
/**
 * Resumes a paused movie: when a decoder (+0x38) and a driver (+0x3C) exist, it has not finished (+0x0) and it is
 * paused (+0x8), resumes the decoder (RCMP_AV_PLAYER::UnPause) and clears the paused word.
 */
void cMoviePlayer::asyncResume()
{
    RCMP_AV_PLAYER* handle = m_pPlayer;
    if (handle != 0 && m_pVd != 0 && mbMovieFinished == 0
        && mbPaused != 0) {
        handle->UnPause();
        mbPaused = 0;
    }
}
#endif

//100%
INCLUDE_ASM("movie/movieplayer", SetSSXREALDefaults__12cMoviePlayer);
#ifdef SKIP_ASM
void* cMoviePlayer_SSXFreeMemFunc(void* self) __asm__("SSXFreeMemFunc__12cMoviePlayer");

/**
 * Installs the movie memory callbacks in RCMP_rcmp_sys: allocate cMoviePlayer_SSXAllocMemFunc, free cMoviePlayer::SSXFreeMemFunc, memory type 0x400.
 *
 * The decoder and video driver code allocate through this table.
 */
void cMoviePlayer::SetSSXREALDefaults()
{
    RCMP_rcmp_sys.AllocMemFunc = (void* (*)(const char*, int, int, int, int))cMoviePlayer_SSXAllocMemFunc;
    RCMP_rcmp_sys.FreeMemFunc = cMoviePlayer_SSXFreeMemFunc;
    RCMP_rcmp_sys.m_DefaultMemDir = 0x400;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("movie/movieplayer", cMoviePlayer_SSXAllocMemFunc);
#ifdef SKIP_ASM
// PORT: the unit declares this as (int size); the body uses 5 args (prototype mismatch).

/**
 * Movie allocation callback: allocates through MEM_allocalign (MEM_allocaligna with abort) with at least 64-byte
 * alignment.
 *
 * @param blockName  the block's name
 * @param byteCount  bytes wanted
 * @param align  alignment, raised to 64
 * @param hdrSize  header bytes
 * @param memType  memory class and flags
 * @return the new block
 */
void* cMoviePlayer_SSXAllocMemFunc(void* blockName, int byteCount, int align, int hdrSize, int memType)
{
    if (align < 64) {
        align = 64;
    }
    return MEM_allocalign(blockName, byteCount, align, hdrSize, memType);
}
#endif


//99.29%
INCLUDE_ASM("movie/movieplayer", SSXFreeMemFunc__12cMoviePlayer);
#ifdef SKIP_ASM
/**
 * Movie free callback: releases the block @p self through MEM_free.
 *
 * @return MEM_free's result
 */
void* cMoviePlayer::SSXFreeMemFunc()
{
    return MEM_free(this);
}
#endif

//100%
INCLUDE_ASM("movie/movieplayer", func_00253B18);
#ifdef SKIP_ASM
/**
 * Returns @p value unchanged, ignoring any further arguments (a variadic no-op).
 *
 * @param value  the value returned
 * @return @p value
 */
extern "C" int func_00253B18(int value, ...)
{
    return value;
}
#endif

//100%
INCLUDE_ASM("movie/movieplayer", func_00253B58);
#ifdef SKIP_ASM
CFM_SAV_DECLARE(movie)

/**
 * Static initialiser of the movie player's unit: when @p initialize is set and @p priority is 0xFFFF, constructs 56
 * four-float constants (cfm_sav_*, colour-like values between 0 and 1).
 *
 * func_00254330 calls it as the unit's global constructor; func_00254E60 builds an identical table for the next unit.
 *
 * @param initialize  nonzero to construct (0 would be destruction, which has nothing to do)
 * @param priority  init priority; only DEFAULT_INIT_PRIORITY does anything
 */
extern "C" void func_00253B58(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        CFM_SAV_CONSTRUCT(movie);
    }
}
#endif


//99.38%
INCLUDE_ASM("movie/movieplayer", func_00254330__FPv);
#ifdef SKIP_ASM
/**
 * Runs the movie player unit's static initialisation: func_00253B58(1, 0xFFFF).
 */
void func_00254330(void* self)
{
    func_00253B58(1, 0xffff);
}
#endif
