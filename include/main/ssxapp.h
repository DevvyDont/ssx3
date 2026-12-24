#ifndef MAIN_SSXAPP_H
#define MAIN_SSXAPP_H
#pragma interface

// cSSXApp: the application object. There is one instance (constructed by cSSXApp_cSSXApp); the global SSXApp points
// at it, and most subsystems are reached through it (SSXApp->Game, SSXApp->FELocale, ...).
//
// cSSXApp derives from cAppMan ([O] base cAppMan at offset 0; [R] the constructor calls cAppMan_cAppMan first), and
// its own members follow at their retail offsets; the vptr is cAppMan's (0x5C), its virtuals cAppMan's slots.
//
// Member names are EA's, from SSX On Tour's PSP dev-build DWARF (class cSSXApp), placed at their retail offsets by:
//   [P] the July 2003 preview's inline accessors (getBE = lw 0x54 ... getFELocale = lw 0x68; Inputs 0x80,
//       InputMaps 0x88, getGameManager 0x90, getUserName 0x94, getNetMan 0xA0, GetFEAsyncManager 0xC4), which
//       retail moved by a constant per block (+0x24 up to FELocale, +0x30 from InputPads to NetMan);
//   [R] retail's own code: cSSXApp_cSSXApp and cSSXApp_init store each subsystem with its allocation tag
//       ("InputPad", "loadicon", "LoadIndicator", "FEAsyncManager"; cConsoleConfig_construct, cGameModeMan_getGM);
//   [U] how retail code uses the field (which class's functions receive it).
// On Tour's layout differs before Game (it adds three Apt UI members) and keeps one input per player
// (getNumInputs is 2 in SSX 3). Unnamed fields are unk_XXX; rename only with evidence, and say which kind.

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
    // cAppMan (bx/appman.h, 0x00 .. 0x5F): modules, frame timer, load state, vptr
    int UseRealFE;                          // 0x060 [R] set to 1 by the constructor
    int ShowHUD;                          // 0x064 [R] set to 1 by the constructor
    int EnableAudioTool;                 // 0x068 [O] cSSXApp::EnableAudioTool (bool), the first of the three members
                                         //       On Tour has between ShowHUD and AutoLobby; [R] zeroed by the
                                         //       constructor with the next two, right after AutoLobby (as On Tour's)
    int EnableScreenShot;                // 0x06C [O] cSSXApp::EnableScreenShot (see EnableAudioTool); [R] zeroed
    int EnableSpeechEvents;              // 0x070 [O] cSSXApp::EnableSpeechEvents (see EnableAudioTool); [R] zeroed
    int AutoLobby;                          // 0x074 [R] zeroed by the constructor
    cBE* BE;                             // 0x078 [P] getBE; [U] passed to cBE_getInterface
    cFE* RealFE;                         // 0x07C [P] getRealFE; [U] +0xB0 is cFE::mRiderManager (as in On Tour)
    cDebugFE* DebugFE;                   // 0x080 [P] getDebugFE
    cGame* Game;                         // 0x084 [P] getGame; [U] passed to cGame_exit, cGame_partialRestart
    cUIFontInterface* Fonts;             // 0x088 [U] stored into cUIEngine::mpFontInterface (+0x8)
    cFELocale* FELocale;                 // 0x08C [P] getFELocale; [U] passed to util/locale's functions
    cAnimDataBase* AnimDataBase;         // 0x090 On Tour member order (between FELocale and ConsoleConfig)
    cGameAnimMap* GameAnimMap;           // 0x094 On Tour member order
    cConfMan* ConfMan;                   // 0x098 On Tour member order
    cConsoleConfig* ConsoleConfig;       // 0x09C [R] init stores cConsoleConfig_construct()
    int LoadIconTextureID;               // 0x0A0 [R] init loads the "loadicon" texture into it
    cLoadIndicator* LoadIndicator;       // 0x0A4 [R] init: new ("LoadIndicator")
    cInputPad* InputPads[2];             // 0x0A8 [R] init: one 0x2A4-byte "InputPad" per player
    cInput* Inputs[2];                   // 0x0B0 [P] getInput(i)
    cInputMap* InputMaps[2];             // 0x0B8 [P] getInputMap(i)
    cGameModeMan* GameModeMan;           // 0x0C0 [P] getGameManager; [R] init stores cGameModeMan_getGM()
    cBXString UserName;                  // 0x0C4 [P] getUserName: a cBXString (4 bytes: its text pointer)
    cBXString Password;                  // 0x0C8 [P] getPassword: a cBXString
    cBXString CommandLineTrack;          // 0x0CC On Tour member order: a cBXString (the ctor sets all three)
    cNetMan* NetMan;                     // 0x0D0 [P] getNetMan
    // Big-file handles (FILESYS_addbigsync's out handle; purge closes each with FILESYS_delbigsync). [R] zeroed by the
    // constructor; [U] cSSXApp_initload opens the named file into each; [O] On Tour's members of the same names, in the
    // same order (int handles, 4 bytes lower there like NetMan).
    int mAudioBigFile;                   // 0x0D4 [O]; [U] "data/audio/audio.big" (when present)
    int mMusicBigFile;                   // 0x0D8 [O]; [U] "data/audio/music.big" (when present)
    int mMusic2BigFile;                  // 0x0DC [O]; [U] "data/audio/music2.big" (when present)
    int mSpeechBigFile;                  // 0x0E0 [O]; [U] "data/audio/speech.big" (when present)
    int mScriptDataBigFile;              // 0x0E4 [O]; [U] "data/scripts/scdat.big"
    int mModelBigFile;                   // 0x0E8 [O]; [U] "data/char/mdlps2.big"
    int mTextureBigFile[11];             // 0x0EC [U] the cSSXApp_textureBigFileTable list: "data/char/mobytxp.big" .. "viggotxp.big" (ten
                                         //       riders), then "othertxp.big" = [O] On Tour's mTextureBigFileOthers
    int mRewardsBigFile;                 // 0x118 [O]; [U] "data/char/rwrdps2.big"
    cFEAsyncManager* mFEAsyncManager;    // 0x11C [P] GetFEAsyncManager; [R] init: new ("FEAsyncManager")

    // Methods bound to their retail symbols by asm labels.
    void init(int argc, char** argv) __asm__("cSSXApp_init");
#if !RETAIL_VTABLES
    // Host build: the constructor retail has only as the C function cSSXApp_cSSXApp (main/ssxapp).
    cSSXApp();
#endif
    cInputMap* loadInputMap(const char* path) __asm__("cSSXApp_loadInputMap");   // [O] cInputMap* loadInputMap(fn)
    void initload() __asm__("cSSXApp_initload");                                  // [O]
    void activateBEOptions() __asm__("cSSXApp_activateBEOptions");                // [O]
    void parseCommandLine(int argc, char** argv) __asm__("cSSXApp_parseCommandLine");
    bool preUpdate() __asm__("cSSXApp_preUpdate");
    void purge() __asm__("cSSXApp_purge");
    void startGameLoad() __asm__("cSSXApp_startGameLoad");
    void startFELoad() __asm__("cSSXApp_startFELoad");
    void initLocale() __asm__("cSSXApp_initLocale");
    cBE* getBE() __asm__("cSSXApp_getBE");
    cFE* getRealFE() __asm__("cSSXApp_getRealFE");
    cDebugFE* getDebugFE() __asm__("cSSXApp_getDebugFE");
    cGame* getGame() __asm__("cSSXApp_getGame");
    cUIFontInterface* getFonts() __asm__("cSSXApp_getFonts");
    cFELocale* getFELocale() __asm__("cSSXApp_getFELocale");
    cInput* getInput(int index) __asm__("cSSXApp_getInput");
    cInputMap* getInputMap(int index) __asm__("cSSXApp_getInputMap");
    cGameModeMan* getGameManager() __asm__("cSSXApp_getGameManager");
    cNetMan* getNetMan() __asm__("cSSXApp_getNetMan");
    cConsoleConfig* getConsoleConfig() __asm__("cSSXApp_getConsoleConfig");
    cLoadIndicator* getLoadIndicator() __asm__("cSSXApp_getLoadIndicator");
    int getLoadIconTextureID() const __asm__("cSSXApp_getLoadIconTextureID");
    void setLoadIconTextureID(int textureId) __asm__("cSSXApp_setLoadIconTextureID");
    void endFE() __asm__("cSSXApp_endFE");
    void endGame() __asm__("cSSXApp_endGame");
    bool InGame() __asm__("cSSXApp_InGame");
    int InFE() __asm__("cSSXApp_InFE");
    cFEAsyncManager* GetFEAsyncManager() __asm__("cSSXApp_GetFEAsyncManager");
    void loadexecpurge() __asm__("cSSXApp_loadexecpurge__FPv");
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual int flush() __asm__("cSSXApp_flush__Fv");
    virtual void timerCallback() __asm__("cSSXApp_timerCallback__Fv");
    void* getMCManager() __asm__("cSSXApp_getMCManager");
    static void hasMCManager() __asm__("cSSXApp_hasMCManager");
    static int getNumInputs() __asm__("cSSXApp_getNumInputs");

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

// The application object (On Tour: SSXApp, a cSSXApp * in its linker map; retail D_004A28A8).
extern cSSXApp* SSXApp;

extern char loadicon[];
extern void* cSSXApp_vtbl[];

extern "C" cSSXApp* cSSXApp_cSSXApp(cSSXApp* self);
extern "C" void func_0040B130(int a);
extern "C" void vu0_storeTwoMatrices(const t4Matrix* firstMatrix, const t4Matrix* secondMatrix);
extern "C" void vu0_storeVectorAndMatrix(int index, const t4Vector* vector, const t4Matrix* matrix);
void func_00229F80(void* self);

#endif /* MAIN_SSXAPP_H */
