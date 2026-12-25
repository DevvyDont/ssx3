#include "vtable.h"
#include "common.h"
#include "sound/ssxaudio.h"
#include "scripter/scsndmgr.h"
#include "scripter/videngine.h"
#include "render/ps2graphicsman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "movie/movieplayer.h"
#include "visualfx/cutscenetransitionman.h"
#include "bx/memory.h"
#include "fe/ovstates.h"
#include "main/ssxappdtor.h"
#include "sound/audiointerface.h"
#include "bx/memnew.h"

//100%
INCLUDE_ASM("scripter/videngine", __10cVidEngine);
#ifdef SKIP_ASM
/**
 * Constructs a video engine object: no player, not playing, no frame update, no pause, no saved display format and no
 * cut-scene mode to restore.
 */
cVidEngine::cVidEngine()
{
    mpPlayer = 0;
    mIsPlaying = 0;
    mFrameUpdated = 0;
    mNumPause = 0;
    mSavedDisplayFormat = 0;
    mRestoreCutSceneMode = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/videngine", _$_10cVidEngine);
#ifdef SKIP_ASM
/**
 * Destroys the video engine: resets it (ResetVideoEngine).
 */
cVidEngine::~cVidEngine()
{
    ResetVideoEngine();
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cVidEngine__cVidEngine(cVidEngine* self, int flags) __asm__("_$_10cVidEngine");
extern "C" void cVidEngine__cVidEngine(cVidEngine* self, int flags)
{
    self->cVidEngine::~cVidEngine();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("scripter/videngine", ResetVideoEngine__10cVidEngine);
#ifdef SKIP_ASM
/**
 * Stops and deletes the video player and undoes the game-state changes made when playback started.
 *
 * When a player exists it is destroyed (cMoviePlayer::~cMoviePlayer, flags 3). If it was playing (+0x4), the pause-mode
 * stack (cPauseState_Stack, top cPauseState_StackIdx) is popped and cPauseState_Flags reloaded from cPauseState_FlagsTable, sound effects resume,
 * the graphics manager's virtual slot 40 gets the value saved at +0x10, and when +0x14 is set it is cleared
 * and cCutSceneTransitionMan::ForceToCutSceneMode() is called on the cutscene transition manager. The first four words are then cleared.
 */
void cVidEngine::ResetVideoEngine()
{
    if (mpPlayer != 0) {
        delete mpPlayer;
        if (mIsPlaying != 0) {
            cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
            cAudioInterface::bxAudio()->ResumeSFX();
            GrMan->SetTVDisplayFormat(mSavedDisplayFormat);
            if (mRestoreCutSceneMode != 0) {
                mRestoreCutSceneMode = 0;
                SSXApp->Game->CutSceneTransitionMan->ForceToCutSceneMode();
            }
        }
    }
    mpPlayer = 0;
    mIsPlaying = 0;
    mFrameUpdated = 0;
    mNumPause = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/videngine", ReadyVideo__10cVidEnginePCc);
#ifdef SKIP_ASM
/**
 * Creates the video player and prepares a video for playback, unless a player already exists.
 *
 * Allocates and constructs the 0x44-byte "VidEnginePlayer" (mpPlayer), fills a parameter block from the defaults
 * (tMoviePlayOptions::SetDefaults), sets @p pVideoFileName, bSoundOn = 1, iMemType = 0x100 and iDrawLayer = 9 in it
 * and hands it to cMoviePlayer::init. Its failure branch (destroy the player, return false) is dead:
 * cMoviePlayer::init always returns 1.
 *
 * @param pVideoFileName  the video to play (On Tour pVideoFileName)
 * @return true when the player was created, false when one already existed
 */
bool cVidEngine::ReadyVideo(const char* pVideoFileName)
{
    if (mpPlayer != 0) return false;
    mpPlayer = new ("VidEnginePlayer", 0x100, 0) cMoviePlayer;
    tMoviePlayOptions params;
    params.SetDefaults();
    //S
    params.sVideoFileName = pVideoFileName;
    params.bSoundOn = 1;
    params.iMemType = 0x100;
    params.iDrawLayer = 9;
    params.bFullScreen = 0;
    params.bPreLoad = 0;
    //E
    if (mpPlayer->init(params) == 0) {
        delete mpPlayer;
        mpPlayer = 0;
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("scripter/videngine", PlayVideo__10cVidEngine);
#ifdef SKIP_ASM
extern "C" void ForceToRegularMode__22cCutSceneTransitionMan(void*);

struct sVidObj { char pad0[0x10]; int state; };
struct sVidOwner { char pad0[0x64]; sVidObj* obj; };

/**
 * Starts the readied video: pauses the game for it, saves part of the render state and pauses the sound effects.
 *
 * Returns false without a movie player (+0x0, On Tour mpPlayer) and true when already playing (+0x4, mIsPlaying).
 * Otherwise starts the player with cMoviePlayer::asyncPlay (On Tour cMoviePlayer::asyncPlay), marks it playing and
 * pushes pause state 10: cPauseState_Stack[++cPauseState_StackIdx] = 10 and cPauseState_Flags =
 * cPauseState_FlagsTable[10]. On Tour asserts the pause stack has room; retail does not. It then records in +0x14
 * whether the state (+0x10) of the game's +0x64 object (the cCutSceneTransitionMan) is neither kRegularMode nor
 * kTransitionToRegularMode, calls cCutSceneTransitionMan::ForceToRegularMode on that object, saves GrMan's virtual slot
 * 42 result in +0x10, calls GrMan's slot 40 with 0, and pauses the sound effects (cSSXAudio::PauseSFX on
 * cAudioInterface::bxAudio()).
 *
 * @return true if the video is (now) playing, false without a movie player
 */
bool cVidEngine::PlayVideo()
{
    cMoviePlayer* player = mpPlayer;
    if (player == 0) return false;
    if (mIsPlaying != 0) return true;
    player->asyncPlay();
    int n = cPauseState_StackIdx + 1;
    mIsPlaying = 1;
    cPauseState_Stack[n] = 10;
    cPauseState_Flags = cPauseState_FlagsTable[10];
    cPauseState_StackIdx = n;
    sVidObj* cutSceneMan = ((sVidOwner*)SSXApp->Game)->obj;
    mRestoreCutSceneMode = 0;
    int cutSceneState = cutSceneMan->state;
    if (cutSceneState != cCutSceneTransitionMan::kRegularMode
        && cutSceneState != cCutSceneTransitionMan::kTransitionToRegularMode) mRestoreCutSceneMode = 1;
    ForceToRegularMode__22cCutSceneTransitionMan(cutSceneMan);
    {
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        mSavedDisplayFormat = *(int*)ps2GraphicsMan->GetTVDisplayFormat();
    }
    {
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        ps2GraphicsMan->SetTVDisplayFormat(0);
    }
    cAudioInterface::bxAudio()->PauseSFX();
    return true;
}
#endif

//100%
INCLUDE_ASM("scripter/videngine", UpdateVideo__10cVidEngine);
#ifdef SKIP_ASM
/**
 * Advances the playing video by one step unless it is paused.
 *
 * With a movie player (+0x0) that is playing (+0x4) and no pause count (+0xC, On Tour mNumPause) it calls
 * cMoviePlayer::asyncUpdate (On Tour cMoviePlayer::asyncUpdate) and sets the frame-updated flag (+0x8, On Tour
 * mFrameUpdated). cSSXScriptEngine::Update calls it every frame on the engine's video engine (+0x500).
 */
void cVidEngine::UpdateVideo()
{
    cMoviePlayer* player = mpPlayer;
    if (player != 0 && mIsPlaying != 0 && mNumPause == 0) {
        player->asyncUpdate();
        mFrameUpdated = 1;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/videngine", RenderVideo__10cVidEngine);
#ifdef SKIP_ASM
/**
 * Renders the video for this frame, holding the movie paused on frames the engine did not update.
 *
 * Only with a movie player (mpPlayer) that is playing (mIsPlaying): when mFrameUpdated is set the player is resumed if
 * paused (cMoviePlayer::asyncResume), otherwise it is paused if running (cMoviePlayer::asyncPause); then
 * cMoviePlayer::asyncRender(mpPlayer, !mFrameUpdated) and mFrameUpdated is cleared.
 */
void cVidEngine::RenderVideo()
{
    cMoviePlayer* videoPlayer = mpPlayer;
    if (((void*)videoPlayer) != 0 && mIsPlaying != 0) {
        if (mFrameUpdated != 0) {
            if (videoPlayer->mbPaused != 0) {
                videoPlayer->asyncResume();
            }
        } else {
            if (videoPlayer->mbPaused == 0) {
                videoPlayer->asyncPause();
            }
        }
        mpPlayer->asyncRender(mFrameUpdated ^ 1);
        mFrameUpdated = 0;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/videngine", PauseVideo__10cVidEngineb);
#ifdef SKIP_ASM
/**
 * Pauses or resumes the video: while a movie player (mpPlayer) is playing (mIsPlaying), @p inc counts mNumPause up and
 * 0 counts it down (not below 0).
 *
 * @param inc  non-zero to pause, 0 to resume
 */
void cVidEngine::PauseVideo(bool inc)
{
    if ((int)mpPlayer != 0 && mIsPlaying != 0) {
        if (inc != 0) {
            mNumPause += 1;
        } else if (mNumPause != 0) {
            mNumPause -= 1;
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/videngine", IsVideoOnLastFrame__10cVidEngine);
#ifdef SKIP_ASM
/**
 * Returns the movie player's first word (its end status) while a video plays: 0 without a player (mpPlayer) or when not
 * playing (mIsPlaying).
 *
 * @return the player's word +0x0, or 0
 */
int cVidEngine::IsVideoOnLastFrame()
{
    int* videoPlayer = (int*)mpPlayer;
    if (videoPlayer == 0 || mIsPlaying == 0) {
        return 0;
    }
    return *videoPlayer;
}
#endif

//100%
INCLUDE_ASM("scripter/videngine", func_00283BE0);
#ifdef SKIP_ASM
/**
 * Returns its first argument and does nothing else; the variable arguments are only spilled to the stack.
 *
 * It has no callers in the build (a variadic stub, probably a compiled-out print).
 *
 * @return the first argument
 */
extern "C" void* func_00283BE0(void* self, ...)
{
    return self;
}
#endif
