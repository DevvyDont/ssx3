#include "common.h"
#include "main/gameviewman.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "main/game.h"
#include "main/ssxapp.h"

//100%
INCLUDE_ASM("sound/audiointerface", bxAudio__15cAudioInterface);
#ifdef SKIP_ASM
cSSXAudio* cAudioInterface::bxAudio()
{
    return gSSXAudio;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", isInFE__15cAudioInterface);
#ifdef SKIP_ASM
int cAudioInterface::isInFE()
{
    return SSXApp->RealFE != 0 || SSXApp->DebugFE != 0;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", isInGame__15cAudioInterface);
#ifdef SKIP_ASM
bool cAudioInterface::isInGame()
{
    return SSXApp->Game != 0;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", getApp__15cAudioInterface);
#ifdef SKIP_ASM
cSSXApp* cAudioInterface::getApp()
{
    return SSXApp;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", getGame__15cAudioInterface);
#ifdef SKIP_ASM
cGame* cAudioInterface::getGame()
{
    return SSXApp->Game;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", getAI__15cAudioInterface);
#ifdef SKIP_ASM
cAI* cAudioInterface::getAI()
{
    return SSXApp->Game->AI;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", getBE__15cAudioInterface);
#ifdef SKIP_ASM
cBE* cAudioInterface::getBE()
{
    return SSXApp->BE;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", getNumGameView__15cAudioInterface);
#ifdef SKIP_ASM
unsigned int cAudioInterface::getNumGameView()
{
    return SSXApp->Game->ViewMan->m_uiNumView;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", getGameView__15cAudioInterfacei);
#ifdef SKIP_ASM
cCamera* cAudioInterface::getGameView(int i)
{
    return SSXApp->Game->ViewMan->PlayerCamera[i];
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", getWorld__15cAudioInterface);
#ifdef SKIP_ASM
cWorld* cAudioInterface::getWorld()
{
    return SSXApp->Game->World;
}
#endif

//100%
INCLUDE_ASM("sound/audiointerface", getTimerHz__15cAudioInterface);
#ifdef SKIP_ASM
int cAudioInterface::getTimerHz()
{
    return 60;
}
#endif
