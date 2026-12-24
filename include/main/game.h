#ifndef MAIN_GAME_H
#define MAIN_GAME_H
#pragma interface

// cGame: the module that runs an event, from its load to the way out (SSXApp->Game). It owns everything an event needs
// (the world, the riders, the cameras, the UI ...) and moves through the states of main/gamestate.h.
// docs/classes/game.md has the evidence for the layout and the names.

#include "layout.h"
#include "vtable.h"
#include "main/fadescreen.h"
#include "main/gamestate.h"
#include "main/gameviewman.h"
#include "main/pausestate.h"

struct cAI;
struct cWorld;
struct cSkyBox;
struct cFogParticleMan;
struct cLensFxMan;
struct cBXNash;
struct cFont;
struct cReplay;
struct cFXLoader;
struct cWScriptMan;
struct cPlaybackMan;
struct cCrowdMan2d;
struct cCrowdMan3d;
struct cMultiParticleMan;
struct cSurfPropCache;
struct cUIEngine;
struct cWorldSound;
struct cAIVisualEffectsObjNode;
struct cVisualEffectsObjNode;
struct cSSXStatsObjNode;
struct cTransitionMan;
struct cCutSceneTransitionMan;
struct cSplashManager;
struct cFlagManager;
struct cSnowFall;
struct cSectionMan;
struct cInputSync;
struct cInstanceMan;
struct cOcclusionMan;
struct cWorldLightMan;
struct cBXLoadIndicator;
struct cStreamPause;
struct cMenuSys;
struct cBigFile;
struct cGameState;

struct FrustumIntersector;

struct cBxReplayFrame;
struct cReplayFramePtr;

struct cGame : public cFadeScreen {
    cAI* AI;                                   // 0x00C
    cWorld* World;                             // 0x010
    cSkyBox* SkyBox;                           // 0x014
    cFogParticleMan* FogMan;                   // 0x018
    cLensFxMan* LensFxMan;                     // 0x01C
    cBXNash* BXNash;                           // 0x020
    cFont* DebugFont;                          // 0x024
    cReplay* Replay;                           // 0x028
    cFXLoader* FXLoader;                       // 0x02C
    cWScriptMan* WScriptMan;                   // 0x030
    cPlaybackMan* PlaybackMan;                 // 0x034
    cCrowdMan2d* CrowdMan2d;                   // 0x038
    cCrowdMan3d* CrowdMan3d;                   // 0x03C
    cMultiParticleMan* MultiParticleMan;       // 0x040
    cSurfPropCache* SurfPropCache;             // 0x044
    cUIEngine* UI;                             // 0x048
    cWorldSound* WorldSound;                   // 0x04C
    cAIVisualEffectsObjNode* AIVisualEffectsMan; // 0x050
    cVisualEffectsObjNode* VisualEffectsMan;   // 0x054
    cSSXStatsObjNode* SSXStatsMan;             // 0x058
    cTransitionMan* TransitionMan[2];          // 0x05C
    cCutSceneTransitionMan* CutSceneTransitionMan; // 0x064
    cSplashManager* SplashManager[2];          // 0x068
    cFlagManager* FlagManager;                 // 0x070
    cSnowFall* SnowFall;                       // 0x074
    cSectionMan* SectionMan;                   // 0x078
    cInputSync* InputSync;                     // 0x07C
    cPauseState PauseState;                            // 0x080
    cGameViewMan* ViewMan;                     // 0x084
    cInstanceMan* InstanceMan;                 // 0x088
    cOcclusionMan* OcclusionMan;               // 0x08C
    cWorldLightMan* WorldLightMan;             // 0x090
    cBXLoadIndicator* LoadIndicator;           // 0x094
    cStreamPause* StreamPause;                 // 0x098
    int IsStreamPaused;                        // 0x09C
    int m_bFlushStreamer;                      // 0x0A0
    cMenuSys* MenuSys;                         // 0x0A4
    cBigFile* mpTrackBigFile;                  // 0x0A8
    int mUpdateTick;                           // 0x0AC
    cGFEventStartState mEventStartState;       // 0x0B0
    cGFPreEventState mPreEventState;           // 0x0D0
    cGFGateState mGateState;                   // 0x0E0
    cGFRidingState mRidingState;               // 0x0F0
    cGFFinishlineState mFinishlineState;       // 0x100
    cGFEndState mEndState;                     // 0x118
    cGFPostEventState mPostEventState;         // 0x128
    cGFEndWaitState mEndWaitState;             // 0x138
    cGFTransportWaitState mTransportWaitState; // 0x148
    cGFTrackStartState mTrackStartState;       // 0x158
    cGFSectionLoadState mSectionLoadState;     // 0x178
    cGFPodiumState mPodiumState;               // 0x18C
    cGFNextHeatState mNextHeatState;           // 0x19C
    cGFUserSelectState mUserSelectState;       // 0x1B8
    cGFSessionTeleportState mSessionTeleportState; // 0x1DC
    cGFReplayStartState mReplayStartState;     // 0x1EC
    cGameState* mPrevState;                    // 0x1FC
    cGameState* mCurrentState;                 // 0x200
    cGameState* mPreloadingState;              // 0x204
    int mPendingPreloadStateID;                // 0x208
    int mPreloadStateID;                       // 0x20C
    int mPendingStateID;                       // 0x210
    int mCurrentStateID;                       // 0x214
    int mPrevStateID;                          // 0x218
    int mPendingStateStartupFlag;              // 0x21C
    int mBoxTextureID;                         // 0x220
    int ControllerUnplugged;                   // 0x224
    int PauseOwner;                            // 0x228

    cGame() __asm__("cGame_cGame");
#if !RETAIL_VTABLES
    // Host only: the key function (main/streampause), where clang emits the vtable. Retail's destructor is implicit.
    virtual ~cGame();
#endif /* !RETAIL_VTABLES */
    // Virtuals in the order of cGame_vtbl; slot 1 is the destructor.
    virtual void load() __asm__("cGame_load");                                          // 2
    virtual void purge() __asm__("cGame_purge");                                        // 3
    virtual bool loseFocus() __asm__("cGame_loseFocus");                                // 4
    virtual void gainFocus() __asm__("cGame_gainFocus");                                // 5
    virtual void update() __asm__("cGame_update");                                      // 6
    virtual bool render() __asm__("cGame_render");                                      // 7
    virtual void writeToReplayFrame(cReplayFramePtr* stream) __asm__("cGame_writeToReplayFrame");    // 8
    virtual void readFromReplayFrame(cReplayFramePtr* stream) __asm__("cGame_readFromReplayFrame");  // 9
    void renderModels(const FrustumIntersector& fi) __asm__("cGame_renderModels");
    void renderPatches(const FrustumIntersector& fi) __asm__("cGame_renderPatches");
    void renderFogVolumes(const FrustumIntersector& fi) __asm__("cGame_renderFogVolumes");
    void renderLightHalos(const FrustumIntersector& fi, int ViewID) __asm__("cGame_renderLightHalos");
    void renderVideo() __asm__("cGame_renderVideo");
    void loadTrack() __asm__("cGame_loadTrack");
    void resetWorld() __asm__("cGame_resetWorld");
    void partialRestart() __asm__("cGame_partialRestart");
    void restart() __asm__("cGame_restart");
    void sectionLoaded(unsigned int sectionId) __asm__("cGame_sectionLoaded");
    void sectionUnloading(unsigned int sectionId) __asm__("cGame_sectionUnloading");
    void loadWScriptManSection(unsigned int sectionId) __asm__("cGame_loadWScriptManSection");
    void exit(bool reEntry) __asm__("cGame_exit");
    void startReplay() __asm__("cGame_startReplay");
    void stopReplay() __asm__("cGame_stopReplay");
    cTransitionMan* getTransitionMan(int viewIndex) __asm__("cGame_getTransitionMan__FPvi");
    cSplashManager* getSplashManager(int viewIndex) __asm__("cGame_getSplashManager__FPvi");
    void updateState() __asm__("cGame_updateState");
    void setState(int iNextState, int startupFlag, bool bForce) __asm__("cGame_setState");
    void setPreloadState(int iNextState) __asm__("cGame_setPreloadState__FPvi");
    void cancelPreloadingState() __asm__("cGame_cancelPreloadingState");
    bool isPreloadedStateReady() __asm__("cGame_isPreloadedStateReady");
    void doNextState() __asm__("cGame_doNextState");
    bool activatePauseMenu(bool inOverlay) __asm__("cGame_activatePauseMenu");
    bool canUserActivatePauseMenu() __asm__("cGame_canUserActivatePauseMenu");
    int getCurrentState() __asm__("cGame_getCurrentState");
    int getPreviousState() __asm__("cGame_getPreviousState");
    cGameState* getCurrentStateInstance() __asm__("cGame_getCurrentStateInstance");
    cBXNash* getNash() __asm__("cGame_getNash");
    cWorld* getWorld() __asm__("cGame_getWorld");
    cFont* getDebugFont() __asm__("cGame_getDebugFont");
    cMenuSys* getMenuSys() __asm__("cGame_getMenuSys");
    cAI* getAI() __asm__("cGame_getAI");
    cUIEngine* getUI() __asm__("cGame_getUI");
    cReplay* getReplay() __asm__("cGame_getReplay");
    cFXLoader* getFXLoader() __asm__("cGame_getFXLoader");
    cSurfPropCache* getSurfPropCache() __asm__("cGame_getSurfPropCache");
    cWorldSound* getWorldSound() __asm__("cGame_getWorldSound");
    cAIVisualEffectsObjNode* getAIVisualEffectsObjNode() __asm__("cGame_getAIVisualEffectsObjNode");
    cVisualEffectsObjNode* getVisualEffectsObjNode() __asm__("cGame_getVisualEffectsObjNode");
    cCutSceneTransitionMan* getCutSceneTransitionman() __asm__("cGame_getCutSceneTransitionman");
    cFlagManager* getFlagManager() __asm__("cGame_getFlagManager");
    cSnowFall* getSnowFall() __asm__("cGame_getSnowFall");
    cPlaybackMan* getPlaybackMan() __asm__("cGame_getPlaybackMan");
    cSectionMan* getSectionMan() __asm__("cGame_getSectionMan");
    cInputSync* getInputSync() __asm__("cGame_getInputSync");
    cSkyBox* getSkyBox() __asm__("cGame_getSkyBox");
    cCrowdMan2d* getCrowdMan2d() const __asm__("cGame_getCrowdMan2d");
    cCrowdMan3d* getCrowdMan3d() const __asm__("cGame_getCrowdMan3d");
    cMultiParticleMan* getMultiParticleMan() const __asm__("cGame_getMultiParticleMan");
    cInstanceMan* getInstanceMan() const __asm__("cGame_getInstanceMan");
    cOcclusionMan* getOcclusionMan() const __asm__("cGame_getOcclusionMan");
    cWorldLightMan* getWorldLightMan() const __asm__("cGame_getWorldLightMan");
    cBXLoadIndicator* getLoadIndicator() const __asm__("cGame_getLoadIndicator");
    int getControllerUnplugged() __asm__("cGame_getControllerUnplugged");
    cGameViewMan* getViewMan() __asm__("cGame_getViewMan");
    cCamera* getGameView(unsigned int id) __asm__("cGame_getGameView");
    unsigned int getNumGameView() __asm__("cGame_getNumGameView");
    cCamera* getCurrentRenderView() __asm__("cGame_getCurrentRenderView");
    int getCurrentRenderViewNum() __asm__("cGame_getCurrentRenderViewNum");
    bool updateStreamFocus() __asm__("cGame_updateStreamFocus");
    bool updateStreamLoading() __asm__("cGame_updateStreamLoading");
    bool updateUI() __asm__("cGame_updateUI");
    void updateAI() __asm__("cGame_updateAI");
    bool updateScreenFade() __asm__("cGame_updateScreenFade");
    void updateVibration() __asm__("cGame_updateVibration");
    void renderBuckets() __asm__("cGame_renderBuckets");
    static void preUpdateOnline() __asm__("cGame_preUpdateOnline");
    static void postUpdateOnline() __asm__("cGame_postUpdateOnline");
};

inline int cGame::getCurrentState() { return mCurrentStateID; }
inline int cGame::getPreviousState() { return mPrevStateID; }
inline cGameState* cGame::getCurrentStateInstance() { return mCurrentState; }
inline cBXNash* cGame::getNash() { return BXNash; }
inline cWorld* cGame::getWorld() { return World; }
inline cFont* cGame::getDebugFont() { return DebugFont; }
inline cMenuSys* cGame::getMenuSys() { return MenuSys; }
inline cAI* cGame::getAI() { return AI; }
inline cUIEngine* cGame::getUI() { return UI; }
inline cReplay* cGame::getReplay() { return Replay; }
inline cFXLoader* cGame::getFXLoader() { return FXLoader; }
inline cSurfPropCache* cGame::getSurfPropCache() { return SurfPropCache; }
inline cWorldSound* cGame::getWorldSound() { return WorldSound; }
inline cAIVisualEffectsObjNode* cGame::getAIVisualEffectsObjNode() { return AIVisualEffectsMan; }
inline cVisualEffectsObjNode* cGame::getVisualEffectsObjNode() { return VisualEffectsMan; }
inline cCutSceneTransitionMan* cGame::getCutSceneTransitionman() { return CutSceneTransitionMan; }
inline cFlagManager* cGame::getFlagManager() { return FlagManager; }
inline cSnowFall* cGame::getSnowFall() { return SnowFall; }
inline cPlaybackMan* cGame::getPlaybackMan() { return PlaybackMan; }
inline cSectionMan* cGame::getSectionMan() { return SectionMan; }
inline cInputSync* cGame::getInputSync() { return InputSync; }
inline cSkyBox* cGame::getSkyBox() { return SkyBox; }
inline cCrowdMan2d* cGame::getCrowdMan2d() const { return CrowdMan2d; }
inline cCrowdMan3d* cGame::getCrowdMan3d() const { return CrowdMan3d; }
inline cMultiParticleMan* cGame::getMultiParticleMan() const { return MultiParticleMan; }
inline cInstanceMan* cGame::getInstanceMan() const { return InstanceMan; }
inline cOcclusionMan* cGame::getOcclusionMan() const { return OcclusionMan; }
inline cWorldLightMan* cGame::getWorldLightMan() const { return WorldLightMan; }
inline cBXLoadIndicator* cGame::getLoadIndicator() const { return LoadIndicator; }
inline int cGame::getControllerUnplugged() { return ControllerUnplugged; }
inline cGameViewMan* cGame::getViewMan() { return ViewMan; }
inline cCamera* cGame::getGameView(unsigned int id) { return ViewMan->getView(id); }
inline unsigned int cGame::getNumGameView() { return ViewMan->getNumView(); }
inline cCamera* cGame::getCurrentRenderView() { return ViewMan->getCurrentView(); }
inline int cGame::getCurrentRenderViewNum() { return ViewMan->getCurrentViewNum(); }

CHECK_OFFSET(cGame, AI, 0x0C);
CHECK_OFFSET(cGame, Replay, 0x28);
CHECK_OFFSET(cGame, UI, 0x48);
CHECK_OFFSET(cGame, TransitionMan, 0x5C);
CHECK_OFFSET(cGame, SplashManager, 0x68);
CHECK_OFFSET(cGame, ViewMan, 0x84);
CHECK_OFFSET(cGame, MenuSys, 0xA4);
CHECK_OFFSET(cGame, mEventStartState, 0xB0);
CHECK_OFFSET(cGame, mPreEventState, 0xD0);
CHECK_OFFSET(cGame, mGateState, 0xE0);
CHECK_OFFSET(cGame, mRidingState, 0xF0);
CHECK_OFFSET(cGame, mFinishlineState, 0x100);
CHECK_OFFSET(cGame, mEndState, 0x118);
CHECK_OFFSET(cGame, mPostEventState, 0x128);
CHECK_OFFSET(cGame, mEndWaitState, 0x138);
CHECK_OFFSET(cGame, mTransportWaitState, 0x148);
CHECK_OFFSET(cGame, mTrackStartState, 0x158);
CHECK_OFFSET(cGame, mSectionLoadState, 0x178);
CHECK_OFFSET(cGame, mPodiumState, 0x18C);
CHECK_OFFSET(cGame, mNextHeatState, 0x19C);
CHECK_OFFSET(cGame, mUserSelectState, 0x1B8);
CHECK_OFFSET(cGame, mSessionTeleportState, 0x1DC);
CHECK_OFFSET(cGame, mReplayStartState, 0x1EC);
CHECK_OFFSET(cGame, mPrevState, 0x1FC);
CHECK_OFFSET(cGame, mCurrentStateID, 0x214);
CHECK_OFFSET(cGame, PauseOwner, 0x228);
CHECK_SIZE(cGame, 0x22C);
RETAIL_VTABLE_ALIAS("_vt$5cGame", "cGame_vtbl")

extern int gRenderBuckets[];
extern int gReplayPadNum;

#endif /* MAIN_GAME_H */
