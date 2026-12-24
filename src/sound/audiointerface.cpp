#include "common.h"
#include "main/gameviewman.h"
#include "sound/ps2soundman.h"
#include "sound/ssxaudio.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "bx/memory.h"
#include "fe/ovstate.h"

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_bxAudio);
#ifdef SKIP_ASM
/**
 * Returns the game's audio object.
 *
 * @return gSSXAudio (On Tour cSSXAudio*)
 */
extern "C" cSSXAudio* cAudioInterface_bxAudio()
{
    return (cSSXAudio*)gSSXAudio;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_isInFE);
#ifdef SKIP_ASM
/**
 * Tells whether the front end is running: 1 when SSXApp's RealFE or DebugFE is set, else 0.
 *
 * @return 1 in the front end, else 0
 */
extern "C" int cAudioInterface_isInFE(void) {
    int var_4;

    var_4 = 0;
    if (SSXApp->RealFE != 0 || SSXApp->DebugFE != 0) {
        var_4 = 1;
    }
    return var_4;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_isInGame);
#ifdef SKIP_ASM
/**
 * Says whether a game is running: SSXApp has a cGame.
 *
 * One of the audio code's static accessors (On Tour cAudioInterface): tests SSXApp->Game (+0x84). The sound code
 * (cSSXAudio_GetClosestCamera1, cSSXAudio_GetSpeechVolumeIdentifier, cSSXAudio_SetRadioMode, bmRestartC2D0, ...) uses it to skip in-game work in the front end.
 *
 * @return true if SSXApp->Game is set
 */
extern "C" bool cAudioInterface_isInGame()
{
    return (void*)SSXApp->Game != 0;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_getApp);
#ifdef SKIP_ASM
/**
 * Returns the application object SSXApp.
 *
 * @return SSXApp
 */
extern "C" cSSXApp* cAudioInterface_getApp()
{
    return (cSSXApp*)(char*)SSXApp;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_getGame);
#ifdef SKIP_ASM
/**
 * Returns the running cGame (SSXApp->Game).
 *
 * Static accessor of the audio code (On Tour cAudioInterface). Callers such as cSSXAudio_HandleGlide read game fields
 * (+0x28, +0x214) through it.
 *
 * @return SSXApp->Game (0 outside a game)
 */
extern "C" cGame* cAudioInterface_getGame()
{
    return (cGame*)SSXApp->Game;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_getAI);
#ifdef SKIP_ASM
/**
 * Returns the game's AI manager (SSXApp->Game->AI).
 *
 * Static accessor of the audio code (On Tour cAudioInterface); dereferences SSXApp->Game without a null check, so it is
 * only valid in a game. cSSXAudio_OnFinishEvent passes it to cAI_isRaceFinished.
 *
 * @return SSXApp->Game->AI
 */
extern "C" void* cAudioInterface_getAI()
{
    return SSXApp->Game->AI;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_getBE);
#ifdef SKIP_ASM
/**
 * Returns the back end, SSXApp->BE.
 *
 * @return SSXApp->BE
 */
extern "C" void* cAudioInterface_getBE()
{
    return SSXApp->BE;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_getNumGameView);
#ifdef SKIP_ASM
/**
 * Returns the number of game views: the word at +0x10 of SSXApp->Game->ViewMan.
 *
 * cSSXAudio_GetNumViews uses it when the app runs several views.
 *
 * @return the view count
 */
extern "C" unsigned int cAudioInterface_getNumGameView()
{
    return SSXApp->Game->ViewMan->m_uiNumView;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_getGameView);
#ifdef SKIP_ASM
/**
 * Returns game view @p i's camera: SSXApp->Game->ViewMan->PlayerCamera[@p i].
 *
 * cSSXAudio_GetCameraPos and cSSXAudio_GetClosestCamera1 use it.
 *
 * @param i  the view index
 * @return the view's camera
 */
extern "C" cCamera* cAudioInterface_getGameView(int i)
{
    return SSXApp->Game->ViewMan->PlayerCamera[i];
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_getWorld);
#ifdef SKIP_ASM
/**
 * Returns the world, SSXApp->Game->World.
 *
 * Nothing in the program calls it.
 *
 * @return SSXApp->Game->World
 */
extern "C" cWorld* cAudioInterface_getWorld(void) {
    return SSXApp->Game->World;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_getTimerHz__FPv);
#ifdef SKIP_ASM
/**
 * Returns the audio timer rate, 60.
 *
 * @return 60 (0x3C)
 */
int cAudioInterface_getTimerHz(void* self)
{
    return 0x3C;
}
#endif
