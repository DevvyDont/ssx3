#ifndef SOUND_AUDIOINTERFACE_H
#define SOUND_AUDIOINTERFACE_H

// How the sound code reaches the rest of the game.

struct cAI;
struct cBE;
struct cCamera;
struct cGame;
struct cSSXApp;
struct cSSXAudio;
struct cWorld;

struct cAudioInterface {
    static cSSXAudio* bxAudio() __asm__("cAudioInterface_bxAudio");
    static int isInFE() __asm__("cAudioInterface_isInFE");
    static bool isInGame() __asm__("cAudioInterface_isInGame");
    static cSSXApp* getApp() __asm__("cAudioInterface_getApp");
    static cGame* getGame() __asm__("cAudioInterface_getGame");
    static cAI* getAI() __asm__("cAudioInterface_getAI");
    static cBE* getBE() __asm__("cAudioInterface_getBE");
    static unsigned int getNumGameView() __asm__("cAudioInterface_getNumGameView");
    static cCamera* getGameView(int i) __asm__("cAudioInterface_getGameView");
    static cWorld* getWorld() __asm__("cAudioInterface_getWorld");
    static int getTimerHz() __asm__("cAudioInterface_getTimerHz__FPv");
};

// The old names, for the callers outside sound/.
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" cGame* cAudioInterface_getGame();

#endif // SOUND_AUDIOINTERFACE_H
