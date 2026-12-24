#include "common.h"
#include "main/gameviewman.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "main/game.h"
#include "main/ssxapp.h"

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_bxAudio);
#ifdef SKIP_ASM
cSSXAudio* cAudioInterface::bxAudio()
{
    return gSSXAudio;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_isInFE);
#ifdef SKIP_ASM
int cAudioInterface::isInFE()
{
    return SSXApp->RealFE != 0 || SSXApp->DebugFE != 0;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_isInGame);
#ifdef SKIP_ASM
bool cAudioInterface::isInGame()
{
    return SSXApp->Game != 0;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_getApp);
#ifdef SKIP_ASM
cSSXApp* cAudioInterface::getApp()
{
    return SSXApp;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_getGame);
#ifdef SKIP_ASM
cGame* cAudioInterface::getGame()
{
    return SSXApp->Game;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_getAI);
#ifdef SKIP_ASM
cAI* cAudioInterface::getAI()
{
    return SSXApp->Game->AI;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_getBE);
#ifdef SKIP_ASM
cBE* cAudioInterface::getBE()
{
    return SSXApp->BE;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_getNumGameView);
#ifdef SKIP_ASM
unsigned int cAudioInterface::getNumGameView()
{
    return SSXApp->Game->ViewMan->m_uiNumView;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_getGameView);
#ifdef SKIP_ASM
cCamera* cAudioInterface::getGameView(int i)
{
    return SSXApp->Game->ViewMan->PlayerCamera[i];
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_getWorld);
#ifdef SKIP_ASM
cWorld* cAudioInterface::getWorld()
{
    return SSXApp->Game->World;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", cAudioInterface_getTimerHz__FPv);
#ifdef SKIP_ASM
int cAudioInterface::getTimerHz()
{
    return 60;
}
#endif
