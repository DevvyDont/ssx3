#ifndef SOUND_AUDIOINTERFACE_H
#define SOUND_AUDIOINTERFACE_H

// cAudioInterface: how the sound code reaches the game (its app, its AI, the audio object).

struct cCamera;
struct cGame;
struct cSSXApp;
struct cSSXAudio;

extern "C" bool cAudioInterface_isInGame();
extern "C" cCamera* cAudioInterface_getGameView(int i);
extern "C" cGame* cAudioInterface_getGame();
extern "C" cSSXApp* cAudioInterface_getApp();
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" unsigned int cAudioInterface_getNumGameView();
extern "C" void* cAudioInterface_getAI();
extern "C" void* cAudioInterface_getBE();
int cAudioInterface_getTimerHz(void* self);

#endif // SOUND_AUDIOINTERFACE_H
