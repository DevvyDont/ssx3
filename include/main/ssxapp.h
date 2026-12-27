#ifndef MAIN_SSXAPP_H
#define MAIN_SSXAPP_H
#pragma interface

// cSSXApp: the application. It makes and loads every part of the game, and most of them are reached through the one
// SSXApp: SSXApp->Game, SSXApp->FELocale, ...
// Where the names come from: docs/classes/ssxapp.md.

#include "layout.h"
#include "vtable.h"
#include "bx/appman.h"
#include "bx/bxstring.h"

struct cAnimDataBase;
struct cBE;
struct cConfMan;
struct cConsoleConfig;
struct cDebugFE;
struct cFE;
struct cFEAsyncManager;
struct cFELocale;
struct cMCOverlayManager;
struct cGame;
struct cGameAnimMap;
struct cGameModeMan;
struct cInput;
struct cInputMap;
struct cInputPad;
struct cLoadIndicator;
struct cNetMan;
struct cUIFontInterface;
struct t4Matrix;
struct t4Vector;


struct cSSXApp : cAppMan {
    int UseRealFE;                           // 0x060 and not the debug menus (cDebugFE)
    int ShowHUD;                             // 0x064
    int EnableAudioTool;                     // 0x068
    int EnableScreenShot;                    // 0x06C
    int EnableSpeechEvents;                  // 0x070
    int AutoLobby;                           // 0x074
    cBE* BE;                                 // 0x078
    cFE* RealFE;                             // 0x07C
    cDebugFE* DebugFE;                       // 0x080
    cGame* Game;                             // 0x084
    cUIFontInterface* Fonts;                 // 0x088
    cFELocale* FELocale;                     // 0x08C the texts, in the language chosen
    cAnimDataBase* AnimDataBase;             // 0x090
    cGameAnimMap* GameAnimMap;               // 0x094
    cConfMan* ConfMan;                       // 0x098 the tuning values
    cConsoleConfig* ConsoleConfig;           // 0x09C
    int LoadIconTextureID;                   // 0x0A0
    cLoadIndicator* LoadIndicator;           // 0x0A4 the loading icon
    cInputPad* InputPads[2];                 // 0x0A8 one a player
    cInput* Inputs[2];                       // 0x0B0
    cInputMap* InputMaps[2];                 // 0x0B8
    cGameModeMan* GameModeMan;               // 0x0C0 the race and its rules
    cBXString UserName;                      // 0x0C4 online
    cBXString Password;                      // 0x0C8
    cBXString CommandLineTrack;              // 0x0CC
    cNetMan* NetMan;                         // 0x0D0
    int mAudioBigFile;                       // 0x0D4 the open big files, 0 when there is none
    int mMusicBigFile;                       // 0x0D8
    int mMusic2BigFile;                      // 0x0DC
    int mSpeechBigFile;                      // 0x0E0
    int mScriptDataBigFile;                  // 0x0E4
    int mModelBigFile;                       // 0x0E8
    enum { kNumTextureBigFiles = 11 };
    int mTextureBigFile[kNumTextureBigFiles];// 0x0EC ten riders', then the others'
    int mRewardsBigFile;                     // 0x118
    cFEAsyncManager* mFEAsyncManager;        // 0x11C

    cSSXApp();
    void init(int argc, char** argv);
    cInputMap* loadInputMap(const char* path);
    void initload();
    void activateBEOptions();
    void parseCommandLine(int argc, char** argv);
    bool preUpdate();
    void purge();
    void startGameLoad();
    void startFELoad();
    void initLocale();
    cBE* getBE();
    cFE* getRealFE();
    cDebugFE* getDebugFE();
    cGame* getGame();
    cUIFontInterface* getFonts();
    cFELocale* getFELocale();
    cInput* getInput(int index);
    cInputMap* getInputMap(int index);
    cGameModeMan* getGameManager();
    cBXString& getUserName() { return UserName; }
    cBXString& getPassword() { return Password; }
    cNetMan* getNetMan();
    cConsoleConfig* getConsoleConfig();
    cLoadIndicator* getLoadIndicator();
    int getLoadIconTextureID() const;
    void setLoadIconTextureID(int textureId);
    void endFE();
    void endGame();
    bool InGame();
    int InFE();
    cFEAsyncManager* GetFEAsyncManager();
    void loadexecpurge();
    virtual int flush();
    virtual void timerCallback();
    cMCOverlayManager* getMCManager();
    static void hasMCManager();
    static int getNumInputs();

    static char* modelBigFileName __asm__("cSSXApp_modelBigFileName");
    static char* rewardsBigFileName __asm__("cSSXApp_rewardsBigFileName");
    static char* textureBigFileTable[] __asm__("cSSXApp_textureBigFileTable");
};

inline cBE* cSSXApp::getBE() { return BE; }
inline cFE* cSSXApp::getRealFE() { return RealFE; }
inline cDebugFE* cSSXApp::getDebugFE() { return DebugFE; }
inline cGame* cSSXApp::getGame() { return Game; }
inline cUIFontInterface* cSSXApp::getFonts() { return Fonts; }
inline cFELocale* cSSXApp::getFELocale() { return FELocale; }
inline cInput* cSSXApp::getInput(int index) { return Inputs[index]; }
inline cInputMap* cSSXApp::getInputMap(int index) { return InputMaps[index]; }
inline cGameModeMan* cSSXApp::getGameManager() { return GameModeMan; }
inline cNetMan* cSSXApp::getNetMan() { return NetMan; }
inline cConsoleConfig* cSSXApp::getConsoleConfig() { return ConsoleConfig; }
inline cLoadIndicator* cSSXApp::getLoadIndicator() { return LoadIndicator; }
inline int cSSXApp::getNumInputs() { return 2; }
inline int cSSXApp::getLoadIconTextureID() const { return LoadIconTextureID; }
inline void cSSXApp::setLoadIconTextureID(int textureId) { LoadIconTextureID = textureId; }
inline void cSSXApp::endFE() { RealFE = 0; DebugFE = 0; }
inline void cSSXApp::endGame() { Game = 0; }
inline bool cSSXApp::InGame() { return Game != 0; }
inline int cSSXApp::InFE() { return RealFE != 0 || DebugFE != 0; }
inline cFEAsyncManager* cSSXApp::GetFEAsyncManager() { return mFEAsyncManager; }

CHECK_OFFSET(cSSXApp, LoadingModule, 0x04);
CHECK_OFFSET(cSSXApp, TimerHz, 0x10);
CHECK_OFFSET(cSSXApp, TimerPeriod, 0x14);
CHECK_OFFSET(cSSXApp, TimerTick, 0x18);
CHECK_OFFSET(cSSXApp, Tick, 0x1C);
CHECK_OFFSET(cSSXApp, LoadState, 0x58);
CHECK_OFFSET(cSSXApp, EnableAudioTool, 0x68);
CHECK_OFFSET(cSSXApp, EnableScreenShot, 0x6C);
CHECK_OFFSET(cSSXApp, EnableSpeechEvents, 0x70);
CHECK_OFFSET(cSSXApp, BE, 0x78);
CHECK_OFFSET(cSSXApp, RealFE, 0x7C);
CHECK_OFFSET(cSSXApp, Game, 0x84);
CHECK_OFFSET(cSSXApp, FELocale, 0x8C);
CHECK_OFFSET(cSSXApp, ConsoleConfig, 0x9C);
CHECK_OFFSET(cSSXApp, InputPads, 0xA8);
CHECK_OFFSET(cSSXApp, Inputs, 0xB0);
CHECK_OFFSET(cSSXApp, GameModeMan, 0xC0);
CHECK_OFFSET(cSSXApp, NetMan, 0xD0);
CHECK_OFFSET(cSSXApp, mAudioBigFile, 0xD4);
CHECK_OFFSET(cSSXApp, mModelBigFile, 0xE8);
CHECK_OFFSET(cSSXApp, mTextureBigFile, 0xEC);
CHECK_OFFSET(cSSXApp, mRewardsBigFile, 0x118);
CHECK_OFFSET(cSSXApp, mFEAsyncManager, 0x11C);
RETAIL_VTABLE_ALIAS("_vt$7cSSXApp", "cSSXApp_vtbl")

extern cSSXApp* SSXApp;

extern char loadicon[];
extern void* cSSXApp_vtbl[];

extern "C" void func_0040B130(int a);
extern "C" void vu0_storeTwoMatrices(const t4Matrix* firstMatrix, const t4Matrix* secondMatrix);
extern "C" void vu0_storeVectorAndMatrix(int index, const t4Vector* vector, const t4Matrix* matrix);
void func_00229F80(void* self);

#endif /* MAIN_SSXAPP_H */
