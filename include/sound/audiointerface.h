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
    static cSSXAudio* bxAudio();
    static int isInFE();
    static bool isInGame();
    static cSSXApp* getApp();
    static cGame* getGame();
    static cAI* getAI();
    static cBE* getBE();
    static unsigned int getNumGameView();
    static cCamera* getGameView(int i);
    static cWorld* getWorld();
    static int getTimerHz();
};

// The old names, for the callers outside sound/.
extern "C" cSSXAudio* bxAudio__15cAudioInterface();
extern "C" cGame* getGame__15cAudioInterface();

#endif // SOUND_AUDIOINTERFACE_H
