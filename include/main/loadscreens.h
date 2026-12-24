#ifndef MAIN_LOADSCREENS_H
#define MAIN_LOADSCREENS_H
#pragma interface

// The load screens cSSXApp shows while it boots and loads: cInitLoadScreen (the first, with the progressive-scan
// prompt), cPreStartScreen / cPreGameLoadScreen / cPreFELoadScreen (short hand-overs that wait for the previous screen
// to end), and the two cLoadScreen screens that draw through a UI engine: cStartScreen (the splash screens) and
// cGameLoadScreen (the in-game load). Methods in main/loadscreens and main/all_in_one_main.
//
// Real C++ classes (`#pragma interface`: no unit emits their vtables or inline functions; the equate after each class
// binds g++'s name to the retail table), derived from cAppModule (bx/appman.h) or cFadeScreen (main/fadescreen.h), with
// their overrides virtual in cAppModule's slot order. Member names are EA's, from SSX On Tour's PSP DWARF ([O]); every
// retail access through `this` in the classes' methods falls on a member start (tools/gen/self_offsets.py), and every
// constructor stores its vtable at +0x0 ([R]). Sizes are the retail allocations (cMemMan_alloc with the class name) and
// On Tour's, except cInitLoadScreen: retail keeps On Tour's two bools as words (0xC, On Tour 0x8). On Tour's
// eStartScreenType is an int here.
// Constructors and destructors: retail inlines cLoadScreen's, cInitLoadScreen's, cGameLoadScreen's and cFELoadScreen's
// constructors where it builds them (cPreStartScreen_update, cPreGameLoadScreen_update, ...), so those are inline here
// and their out-of-line copies (main/all_in_one_main) are C functions; the other constructors are out of line. Every
// destructor stores only cAppModule_vtbl (empty bodies: g++ 2.95 then sets no vptr of its own), so the bases'
// (cAppModule, cFadeScreen, cLoadScreen) are inline with C copies and the leaves' are g++'s own (the labels renamed).

#include "layout.h"
#include "vtable.h"
#include "main/fadescreen.h"
#include "ui/uistate.h"

struct cUIEngine;

struct cInitLoadScreen : public cAppModule {
    //   the vptr 0x00 (cAppModule's) [R] ctor = cInitLoadScreen_vtbl
    int progressive;                // 0x04 [O] (On Tour bool); [U] activateProgressiveMode sets it
    int ending;                     // 0x08 [O] (On Tour bool, +0x5 there); [U] loseFocus sets it, update reads it

    // Inline (cPreStartScreen_update inlines it; copy: cInitLoadScreen_cInitLoadScreen).
    cInitLoadScreen() { progressive = 0; ending = 0; }
    virtual ~cInitLoadScreen();   // 1 g++'s own symbol _$_15cInitLoadScreen (the retail label renamed)
    // Methods bound to their retail symbols by asm labels.
    virtual void load() __asm__("cInitLoadScreen_load");                // 2
    virtual bool loseFocus() __asm__("cInitLoadScreen_loseFocus");      // 4
    virtual void update() __asm__("cInitLoadScreen_update");            // 6
    virtual bool render() __asm__("cInitLoadScreen_render");            // 7
    void activateProgressiveMode() __asm__("cInitLoadScreen_activateProgressiveMode");
};

CHECK_OFFSET(cInitLoadScreen, ending, 0x08);
CHECK_SIZE(cInitLoadScreen, 0xC);
RETAIL_VTABLE_ALIAS("_vt$15cInitLoadScreen", "cInitLoadScreen_vtbl")

struct cLoadScreen : public cFadeScreen {
    //   the vptr 0x00, FadeTimer 0x04, IsEnding 0x08: cFadeScreen's; [R] ctor = its vtable (cLoadScreen_vtbl)
    cUIEngine* mpUI;                // 0x0C [O]; [R] ctor

    // Inline (cStartScreen_cStartScreen and the load screens inline it; copy: cLoadScreen_cLoadScreen). The host
    // defines it once, as that copy's member (main/all_in_one_main.cpp): the class is abstract.
#if RETAIL_VTABLES
    cLoadScreen() { mpUI = 0; }
#else
    cLoadScreen() __asm__("cLoadScreen_cLoadScreen");
#endif /* RETAIL_VTABLES */
    // Methods bound to their retail symbols by asm labels.
    virtual bool loseFocus() __asm__("cLoadScreen_loseFocus");          // 4
    virtual void update() __asm__("cLoadScreen_update__FPv");           // 6
    void drawSplash(int value) __asm__("cLoadScreen_drawSplash");
};

CHECK_OFFSET(cLoadScreen, mpUI, 0x0C);
CHECK_SIZE(cLoadScreen, 0x10);
RETAIL_VTABLE_ALIAS("_vt$11cLoadScreen", "cLoadScreen_vtbl")

struct cPreStartScreen : public cAppModule {
    //   the vptr 0x00 (cAppModule's) [R] ctor = cPreStartScreen_vtbl
    float progressivetimer;         // 0x04 [O]; [U] update counts it, loseFocus
    cInitLoadScreen* nextscreen;    // 0x08 [O]; [U] update

    cPreStartScreen() __asm__("cPreStartScreen_cPreStartScreen__FPv");
    virtual ~cPreStartScreen();   // 1 g++'s own symbol _$_15cPreStartScreen (the retail label renamed)
    // Methods bound to their retail symbols by asm labels.
    virtual void load() __asm__("cPreStartScreen_load__FPv");           // 2
    virtual bool loseFocus() __asm__("cPreStartScreen_loseFocus");      // 4
    virtual void update() __asm__("cPreStartScreen_update");            // 6
    virtual bool render() __asm__("cPreStartScreen_render");            // 7
};

CHECK_OFFSET(cPreStartScreen, nextscreen, 0x08);
CHECK_SIZE(cPreStartScreen, 0xC);
RETAIL_VTABLE_ALIAS("_vt$15cPreStartScreen", "cPreStartScreen_vtbl")

struct cPreGameLoadScreen : public cAppModule {
    //   the vptr 0x00 (cAppModule's) [R] ctor = cPreGameLoadScreen_vtbl
    int ending;                     // 0x04 [O] (On Tour bool); [U] loseFocus, update

    cPreGameLoadScreen() __asm__("cPreGameLoadScreen_cPreGameLoadScreen__FPv");
    virtual ~cPreGameLoadScreen();   // 1 g++'s own symbol _$_18cPreGameLoadScreen (the retail label renamed)
    // Methods bound to their retail symbols by asm labels.
    virtual void load() __asm__("cPreGameLoadScreen_load__FPv");        // 2
    virtual bool loseFocus() __asm__("cPreGameLoadScreen_loseFocus");   // 4
    virtual void update() __asm__("cPreGameLoadScreen_update");         // 6
    virtual bool render() __asm__("cPreGameLoadScreen_render");         // 7
};

CHECK_OFFSET(cPreGameLoadScreen, ending, 0x04);
CHECK_SIZE(cPreGameLoadScreen, 0x8);
RETAIL_VTABLE_ALIAS("_vt$18cPreGameLoadScreen", "cPreGameLoadScreen_vtbl")

struct cPreFELoadScreen : public cAppModule {
    //   the vptr 0x00 (cAppModule's) [R] ctor = its vtable (cPreFELoadScreen_vtbl)
    int ending;                     // 0x04 [O] (On Tour bool); [U] loseFocus, update

    cPreFELoadScreen() __asm__("cPreFELoadScreen_cPreFELoadScreen__FPv");
    virtual ~cPreFELoadScreen();   // 1 g++'s own symbol _$_16cPreFELoadScreen (the retail label renamed)
    // Methods bound to their retail symbols by asm labels.
    virtual void load() __asm__("cPreFELoadScreen_load__FPv");          // 2
    virtual bool loseFocus() __asm__("cPreFELoadScreen_loseFocus");     // 4
    virtual void update() __asm__("cPreFELoadScreen_update");           // 6
    virtual bool render() __asm__("cPreFELoadScreen_render");           // 7
};

CHECK_OFFSET(cPreFELoadScreen, ending, 0x04);
CHECK_SIZE(cPreFELoadScreen, 0x8);
RETAIL_VTABLE_ALIAS("_vt$16cPreFELoadScreen", "cPreFELoadScreen_vtbl")

struct cStartScreen : public cLoadScreen {
    //   the vptr 0x00 .. mpUI 0x0C: cLoadScreen's; [R] ctor = cStartScreen_vtbl; [U] load, purge, render use mpUI
    int SplashTexID;                // 0x10 [O]
    int DisplayTicks;               // 0x14 [O]; [U] gainFocus, update
    int meStartScreen_type;         // 0x18 [O] eStartScreenType; [R] ctor; [U] load
    // [O] On Tour's enum cStartScreen::eStartScreenType, names and values; [U] cStartScreen_load pushes the memory card
    // state for eStartScreen_Legal and the progressive-scan state for eStartScreen_Progressive.
    enum eStartScreenType {
        eStartScreen_Legal = 0, eStartScreen_LoadCtrl = 1, eStartScreen_Progressive = 2, eStartScreen_NUMS = 3
    };

    cStartScreen(int screenType) __asm__("cStartScreen_cStartScreen");
    virtual ~cStartScreen();   // 1 g++'s own symbol _$_12cStartScreen (the retail label renamed)
    // Methods bound to their retail symbols by asm labels.
    virtual void load() __asm__("cStartScreen_load");                   // 2
    virtual void purge() __asm__("cStartScreen_purge");                 // 3
    virtual bool loseFocus() __asm__("cStartScreen_loseFocus__FPv");    // 4
    virtual void gainFocus() __asm__("cStartScreen_gainFocus");         // 5
    virtual void update() __asm__("cStartScreen_update");               // 6
    virtual bool render() __asm__("cStartScreen_render");               // 7
};

CHECK_OFFSET(cStartScreen, SplashTexID, 0x10);
CHECK_OFFSET(cStartScreen, meStartScreen_type, 0x18);
CHECK_SIZE(cStartScreen, 0x1C);
RETAIL_VTABLE_ALIAS("_vt$12cStartScreen", "cStartScreen_vtbl")

struct cGameLoadScreen : public cLoadScreen {
    //   the vptr 0x00 .. mpUI 0x0C: cLoadScreen's; [R] ctor = cGameLoadScreen_vtbl; [U] load, purge, render use mpUI
    int mTexID[2];                  // 0x10 [O]; [R] ctor

    // Inline (cPreGameLoadScreen_update inlines it; copy: cGameLoadScreen_cGameLoadScreen).
    cGameLoadScreen() { mTexID[0] = 0; mTexID[1] = 0; }
    virtual ~cGameLoadScreen();   // 1 g++'s own symbol _$_15cGameLoadScreen (the retail label renamed)
    // Methods bound to their retail symbols by asm labels.
    virtual void load() __asm__("cGameLoadScreen_load");                // 2
    virtual void purge() __asm__("cGameLoadScreen_purge");              // 3
    virtual bool loseFocus() __asm__("cGameLoadScreen_loseFocus__FPv"); // 4
    virtual void gainFocus() __asm__("cGameLoadScreen_gainFocus");      // 5
    virtual void update() __asm__("cGameLoadScreen_update");            // 6
    virtual bool render() __asm__("cGameLoadScreen_render");            // 7
    void loadTexture() __asm__("cGameLoadScreen_loadTexture");
    int getTexttureID(int index) __asm__("cGameLoadScreen_getTexttureID");
};

CHECK_OFFSET(cGameLoadScreen, mTexID, 0x10);
CHECK_SIZE(cGameLoadScreen, 0x18);
RETAIL_VTABLE_ALIAS("_vt$15cGameLoadScreen", "cGameLoadScreen_vtbl")


// ---------------------------------------------------------------------------------------------------------------------
// cFELoadScreen: the app module shown while the front end loads a race: a cLoadScreen whose UI engine ("data/ui/fl")
// runs one load state - cFELoadStateInLodge (going to the lodge), cFELoadHintState (a hint, with the rider's picture)
// or cFELoadState (both riders' stats) - plus the riders' pictures it loads for them. EA's source: probably
// d:/ssx/code/source/main/loadscreens.cpp (builds/x/v2 file_hints: retail cFELoadState_InitwidgetMultiP's assert, line
// 1191, names that file; On Tour keeps all four classes in main/all_in_one_main). Retail code: load, gainFocus, purge,
// render, update and loadTexture (cFELoadScreen_loadTexture) in main/loadscreens (0x00233438 ... 0x00233A70); the
// dtor, the
// ctor and getTexttureID in main/all_in_one_main (0x00243C00 ... 0x00243C70).
//
// Size 0x1C:
//   [R] cPreFELoadScreen_update: cMemMan_alloc(0x1C, "FELoad") + the inlined ctor (cFadeScreen_cFadeScreen, vtable,
//       0xC / 0x10 / 0x14 = 0); the same stores in cFELoadScreen_cFELoadScreen;
//   [O] On Tour's class is 0x1C: cLoadScreen (0x10) + int mTexID[2] + int SplashTexID.
// Base: cLoadScreen (above, 0x10: mpUI at 0xC) : cFadeScreen (main/fadescreen.h, 0xC) : cAppModule (the vptr). Vtable
// cFELoadScreen_vtbl (0x0047D740, 7 slots: 1 dtor, 2 load, 3 purge, 4 cLoadScreen_loseFocus, 5 gainFocus, 6 update,
// 7 render); the dtor stores cAppModule's cAppModule_vtbl.
// Derives from cUIState (ui/uistate.h). Evidence tags: [R] retail's ctor / dtor / allocation; [U] how retail code uses
// the field (src/main/loadscreens.cpp, src/main/all_in_one_main.cpp, the asm); [O] SSX On Tour's DWARF (class
// cFELoadScreen, cLoadScreen, cFadeScreen): names, types and order.

struct cListNode;
struct cUIState;
struct cUIScreen;
struct cFELoadScreen;

struct cFELoadScreen : public cLoadScreen {
    //   the vptr 0x000 [R] cFadeScreen_vtbl, then cFELoadScreen_vtbl (ctor); cAppModule_vtbl (dtor)
    //   FadeTimer 0x004 [O] cFadeScreen::FadeTimer; [R] cFadeScreen_cFadeScreen 0.2; [U] render: drawFade()
    //   IsEnding 0x008 [O] cFadeScreen::IsEnding (bool, a word); [R] 0; [U] cLoadScreen_update / loseFocus
    //   mpUI 0x00C [O] cLoadScreen::mpUI; [R] ctor 0; [U] load builds it (cMemMan_alloc(0x70, "UIEngine"),
    //       "data/ui/fl", fonts / locale / a cFEInput) and pushes the load state on its stack (+0x18); purge deletes
    //       it; render / update draw and run it
    // --- cFELoadScreen
    int mTexID[2];                  // 0x010 [O]; [R] ctor 0, 0; [U] loadTexture (cFELoadScreen_loadTexture) fills [0]
                                    //       (type 1: the human's "CharaPics") or [0] and [1] (type 2: both players');
                                    //       purge frees the non-zero ones; getTexttureID returns [index]; the load
                                    //       states read them through mpParentModule
    int SplashTexID;                // 0x018 [O]; [U] load sets -1; purge frees it when >= 0

    // Inline (cPreFELoadScreen_update inlines it; copy: cFELoadScreen_cFELoadScreen).
    cFELoadScreen() { mTexID[0] = 0; mTexID[1] = 0; }
    virtual ~cFELoadScreen();   // 1 g++'s own symbol _$_13cFELoadScreen (the retail label renamed)
    // Methods bound to their retail symbols by asm labels. loseFocus (slot 4) is cLoadScreen's.
    virtual void load() __asm__("cFELoadScreen_load");                  // 2
    virtual void purge() __asm__("cFELoadScreen_purge");                // 3
    virtual void gainFocus() __asm__("cFELoadScreen_gainFocus");        // 5
    virtual void update() __asm__("cFELoadScreen_update");              // 6
    virtual bool render() __asm__("cFELoadScreen_render");              // 7
    void loadTexture(int type) __asm__("cFELoadScreen_loadTexture");
    int getTexttureID(int index) __asm__("cFELoadScreen_getTexttureID");

    static char* riderNameTable[] __asm__("cFELoadScreen_riderNameTable");
    static int flatSuffix __asm__("cFELoadScreen_flatSuffix");
    static int smallFlatSuffix __asm__("cFELoadScreen_smallFlatSuffix");
};

CHECK_OFFSET(cFELoadScreen, mTexID, 0x010);
CHECK_OFFSET(cFELoadScreen, SplashTexID, 0x018);
CHECK_SIZE(cFELoadScreen, 0x1C);
RETAIL_VTABLE_ALIAS("_vt$13cFELoadScreen", "cFELoadScreen_vtbl")

// ---------------------------------------------------------------------------------------------------------------------
// cFELoadState: cFELoadScreen's race-stats load state: "103MPStat" (two players on the online game path:
// InitwidgetMultiP fills each player's rank, time / score, knockdowns, wipeouts, tricks, handplants, ubertricks,
// ubergrinds and picture) or "100QPStat" (widgetCreateQP fills the quick-play stats); onGainTransition prints the load
// percentage into "%%".
// Retail code: all in main/all_in_one_main: the dtor (0x00245B58), onCreateScreen, onGainTransition, onWidgetCreate,
// InitwidgetMultiP (0x002472C0) and widgetCreateQP (0x00247AB0); there is no out-of-line ctor.
//
// Size 0x4C: [R] cFELoadScreen_load: cMemMan_alloc(0x4C, "cFELoadState") + cUIState_cUIState(mem, mpUI), word 0x48 = 0,
// vtable, then 0x48 = the load screen; [O] On Tour's class is 0x4C: cFELoadScreen* mpParentModule at 0x48.
// Base: cUIState (ui/uistate.h, 0x48) : cListNode (vptr at 0x8); not a cFEState (the dtor stores cFELoadState_vtbl and
// runs cUIState__cUIState). Vtable cFELoadState_vtbl (0x0047C608, 24 slots: 1 dtor, 4 onCreateScreen,
// 7 onGainTransition, 18 onWidgetCreate).
// Derives from cUIState (ui/uistate.h). Evidence tags: [R] retail's dtor and the inlined ctors / allocations in
// cFELoadScreen_load; [U] how retail code uses the field (src/main/all_in_one_main.cpp and the asm); [O] SSX On Tour's
// DWARF (class cFELoadState, cUIState): names, types and order.

struct cUIThing;

struct cFELoadState : public cUIState {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFELoadState_vtbl (cFELoadScreen_load, dtor)
    // cFELoadState's notes on cUIState's fields:
    //   mpEngine: [U] onCreateScreen adds the screen through it
    //   mpScreen: [U] onCreateScreen stores the screen; onGainTransition and InitwidgetMultiP look the widgets up on
    //       it
    // --- cFELoadState
    cFELoadScreen* mpParentModule;  // 0x048 [O]; [R] 0, then cFELoadScreen_load stores the load screen; [U]
                                    //       InitwidgetMultiP shows mpParentModule->mTexID[player] as the player's
                                    //       picture

    // Methods bound to their retail symbols by asm labels.
    void widgetCreateQP(cUIThing* widget) __asm__("cFELoadState_widgetCreateQP");
#if !RETAIL_VTABLES
    // Host build: the constructor cFELoadScreen::load inlines (retail has no out-of-line copy).
    cFELoadState(cUIEngine* engine) : cUIState(engine), mpParentModule(0) {}
#endif
    virtual ~cFELoadState();   // g++'s own symbol _$_12cFELoadState (the retail label renamed)
    virtual void onCreateScreen() __asm__("cFELoadState_onCreateScreen");
    virtual void onWidgetCreate(cUIThing* widget) __asm__("cFELoadState_onWidgetCreate");
    void InitwidgetMultiP(char player) __asm__("cFELoadState_InitwidgetMultiP");
    virtual bool onGainTransition(bool) __asm__("cFELoadState_onGainTransition");
};

CHECK_OFFSET(cFELoadState, mpParentModule, 0x048);
CHECK_SIZE(cFELoadState, 0x4C);
RETAIL_VTABLE_ALIAS("_vt$12cFELoadState", "cFELoadState_vtbl")

// ---------------------------------------------------------------------------------------------------------------------
// cFELoadHintState: cFELoadScreen's hint load state ("101QPMPHints": a hint title and body, and the rider's picture
// mpParentModule->mTexID[0] on "Bitmap0000"); onGainTransition prints the load percentage. Retail code: onCreateScreen,
// onGainTransition, onWidgetCreate (empty) in main/all_in_one_main (0x00245950 ... 0x00245B50); the dtor sits in
// main/all_in_one_main (0x00245928); there is no out-of-line ctor.
//
// Size 0x4C: [R] cFELoadScreen_load: cMemMan_alloc(0x4C, "cFELoadHintState") + cUIState_cUIState(mem, mpUI), word 0x48
// = 0, vtable, then 0x48 = the load screen; [O] On Tour's class is 0x4C: cFELoadScreen* mpParentModule at 0x48.
// Base: cUIState (ui/uistate.h, 0x48) : cListNode (vptr at 0x8). Vtable cFELoadHintState_vtbl (0x0047C6D8, 24 slots:
// 1 dtor, 4 onCreateScreen, 7 onGainTransition, 18 onWidgetCreate).
// Derives from cUIState (ui/uistate.h). Evidence tags: [R] retail's dtor and the inlined ctors / allocations in
// cFELoadScreen_load; [U] how retail code uses the field (src/main/all_in_one_main.cpp and the asm); [O] SSX On Tour's
// DWARF (class cFELoadHintState, cUIState): names, types and order.

struct cFELoadHintState : public cUIState {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFELoadHintState_vtbl (cFELoadScreen_load, dtor)
    // cFELoadHintState's notes on cUIState's fields:
    //   mpEngine: [U] onCreateScreen adds the screen through it
    //   mpScreen: [U] onCreateScreen stores the screen and looks "hint_title", "hint_body" and "Bitmap0000" up on it
    // --- cFELoadHintState
    cFELoadScreen* mpParentModule;  // 0x048 [O]; [R] 0, then cFELoadScreen_load stores the load screen; [U]
                                    //       onCreateScreen shows mpParentModule->mTexID[0] on "Bitmap0000" when both
                                    //       are set

    // Methods bound to their retail symbols by asm labels.
#if !RETAIL_VTABLES
    // Host build: the constructor cFELoadScreen::load inlines (retail has no out-of-line copy).
    cFELoadHintState(cUIEngine* engine) : cUIState(engine), mpParentModule(0) {}
#endif
    virtual ~cFELoadHintState();   // g++'s own symbol _$_16cFELoadHintState (the retail label renamed)
    virtual void onCreateScreen() __asm__("cFELoadHintState_onCreateScreen");
    virtual bool onGainTransition(bool) __asm__("cFELoadHintState_onGainTransition");
    virtual void onWidgetCreate(cUIThing*) __asm__("cFELoadHintState_onWidgetCreate__FPv");

    static signed char hintCounter __asm__("cFELoadHintState_hintCounter");
};

CHECK_OFFSET(cFELoadHintState, mpParentModule, 0x048);
CHECK_SIZE(cFELoadHintState, 0x4C);
RETAIL_VTABLE_ALIAS("_vt$16cFELoadHintState", "cFELoadHintState_vtbl")

// ---------------------------------------------------------------------------------------------------------------------
// cFELoadStateInLodge: cFELoadScreen's load state when the front end starts in the lodge (cRealFE_mStartState 39):
// "117loadinlodge" and the load percentage. Retail code: the dtor, onCreateScreen, onWidgetCreate (empty) and
// onGainTransition in main/all_in_one_main (0x00245D28 ... 0x00245DC0); there is no out-of-line ctor.
//
// Size 0x48: [R] cFELoadScreen_load: cMemMan_alloc(0x48, "cFELoadStateInLodge") + cUIState_cUIState(mem, mpUI) +
// vtable; [O] On Tour's class is 0x48 (no members).
// Base: cUIState (ui/uistate.h, 0x48) : cListNode (vptr at 0x8). Vtable cFELoadStateInLodge_vtbl (0x0047C538, 24 slots:
// 1 dtor, 4 onCreateScreen, 7 onGainTransition, 18 onWidgetCreate).
// Derives from cUIState (ui/uistate.h). Evidence tags: [R] retail's dtor and the inlined ctors / allocations in
// cFELoadScreen_load; [U] how retail code uses the field (src/main/all_in_one_main.cpp and the asm); [O] SSX On Tour's
// DWARF (class cFELoadStateInLodge, cUIState): names, types and order.

struct cFELoadStateInLodge : public cUIState {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFELoadStateInLodge_vtbl (cFELoadScreen_load, dtor)
    // cFELoadStateInLodge's notes on cUIState's fields:
    //   mpEngine: [U] onCreateScreen adds "117loadinlodge" through it
    //   mpScreen: [U] onCreateScreen stores the screen; onGainTransition looks "%" up on it

    // Methods bound to their retail symbols by asm labels.
#if !RETAIL_VTABLES
    // Host build: the constructor cFELoadScreen::load inlines (retail has no out-of-line copy).
    cFELoadStateInLodge(cUIEngine* engine) : cUIState(engine) {}
#endif
    virtual ~cFELoadStateInLodge();   // g++'s own symbol _$_19cFELoadStateInLodge (the retail label renamed)
    virtual void onCreateScreen() __asm__("cFELoadStateInLodge_onCreateScreen");
    virtual void onWidgetCreate(cUIThing*) __asm__("cFELoadStateInLodge_onWidgetCreate__FPv");
    virtual bool onGainTransition(bool) __asm__("cFELoadStateInLodge_onGainTransition");
};

CHECK_SIZE(cFELoadStateInLodge, 0x48);
RETAIL_VTABLE_ALIAS("_vt$19cFELoadStateInLodge", "cFELoadStateInLodge_vtbl")

// ---------------------------------------------------------------------------------------------------------------------
// cGameLoadState: cGameLoadScreen's load state for a race / event: "102MPMatch" on the online game path (cGamePath 2,
// both players' panels: level and seven attribute bars) or "99QPEvent" (the event's location, titles, course stats,
// rider and map); onGainTransition prints the load percentage into "%%". The class name: the allocation tag
// "cGameLoadState" in cGameLoadScreen_load and the preview's _vt$14cGameLoadState (builds/x/v2 pairs it with retail
// 0x0047C948; its onWidgetCreate__14cGameLoadStateP8cUIThing is an exact body match of cGameLoadState_onWidgetCreate).
// Retail code: the dtor, onCreateScreen, onGainTransition and onWidgetCreate in main/all_in_one_main (0x002453F0 ...
// 0x00245598); the preview's widgetCreateMultiP / widgetCreateQP (cGameLoadState_widgetCreateMultiP / cGameLoadState_widgetCreateQP) and the player-panel
// helper cGameLoadState_showPlayerStats in main/all_in_one_main; there is no out-of-line ctor. No On Tour class.
//
// Size 0x4C: [R] cGameLoadScreen_load: operator new(0x4C, "cGameLoadState") + cUIState_cUIState(mem, mpUI), vtable,
// word 0x48 = 0, then 0x48 = the load screen.
// Base: cUIState (ui/uistate.h, 0x48) : cListNode (vptr at 0x8). Vtable cGameLoadState_vtbl (24 slots: 1 dtor, 4 onCreateScreen,
// 7 onGainTransition, 18 onWidgetCreate).
// Derives from cUIState (ui/uistate.h). Evidence tags: [R] retail's dtor and the inlined ctor / allocation in
// cGameLoadScreen_load; [U] how retail code uses the field (src/main/all_in_one_main.cpp);
// [O] SSX On Tour's DWARF for the cUIState part.

struct cGameLoadState : public cUIState {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cGameLoadState_vtbl (cGameLoadScreen_load, dtor cGameLoadState__cGameLoadState)
    // cGameLoadState's notes on cUIState's fields:
    //   mpEngine: [U] onCreateScreen adds the screen through it
    //   mpScreen: [U] onCreateScreen stores the screen; onGainTransition looks "%" up on it
    // --- cGameLoadState
    cGameLoadScreen* mpParentModule; // 0x048 [R] 0, then cGameLoadScreen_load stores the load screen (and loads its
                                    //       texture 0); [U] cGameLoadState_showPlayerStats and cGameLoadState_widgetCreateQP show
                                    //       mpParentModule->mTexID[player] (views sLoadInfo_6CF8 / image[2] at 0x10).
                                    //       Name taken from cFELoadState's [O] member in the same role (no DWARF here)

    // Methods bound to their retail symbols by asm labels.
    void widgetCreateMultiP(cUIThing* pWidget) __asm__("cGameLoadState_widgetCreateMultiP");
    void widgetCreateQP(cUIThing* pWidget) __asm__("cGameLoadState_widgetCreateQP");
#if !RETAIL_VTABLES
    // Host build: the constructor cGameLoadScreen_load inlines on the PS2 (cUIState's, the vptr, mpParentModule 0).
    cGameLoadState(cUIEngine* engine) : cUIState(engine), mpParentModule(0) {}
#endif
    virtual ~cGameLoadState();   // g++'s own symbol _$_14cGameLoadState (the retail label renamed)
    virtual void onCreateScreen() __asm__("cGameLoadState_onCreateScreen");
    virtual bool onGainTransition(bool refresh) __asm__("cGameLoadState_onGainTransition");
    void showPlayerStats(char player) __asm__("cGameLoadState_showPlayerStats");
    virtual void onWidgetCreate(cUIThing* widget) __asm__("cGameLoadState_onWidgetCreate");
};

CHECK_OFFSET(cGameLoadState, mpParentModule, 0x048);
CHECK_SIZE(cGameLoadState, 0x4C);
RETAIL_VTABLE_ALIAS("_vt$14cGameLoadState", "cGameLoadState_vtbl")

// ---------------------------------------------------------------------------------------------------------------------
// cGameLoadStateOutLodge: cGameLoadScreen's load state when the game leaves the lodge (no race pending:
// gInLodge set, or game modes 5 / 6 off the online path): "118loadoutlodge" and the load percentage. The class name:
// the allocation tag "cGameLoadStateOutLodge" in cGameLoadScreen_load and the preview's _vt$22cGameLoadStateOutLodge
// with linkonce _$_22cGameLoadStateOutLodge, onCreateScreen__22cGameLoadStateOutLodge and onWidgetCreate__22...P8cUIThing.
// Retail code: the dtor, onCreateScreen, onWidgetCreate (empty) and onGainTransition in main/all_in_one_main
// (0x00245600 ...
// 0x00245698); there is no out-of-line ctor. No On Tour class.
//
// Size 0x48: [R] cGameLoadScreen_load: operator new(0x48, "cGameLoadStateOutLodge") + cUIState_cUIState(mem, mpUI) +
// vtable (no own members).
// Base: cUIState (ui/uistate.h, 0x48) : cListNode (vptr at 0x8). Vtable cGameLoadStateOutLodge_vtbl (24 slots: 1 dtor, 4 onCreateScreen,
// 7 onGainTransition, 18 onWidgetCreate).
// Derives from cUIState (ui/uistate.h). Evidence tags as for cGameLoadState.

struct cGameLoadStateOutLodge : public cUIState {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cGameLoadStateOutLodge_vtbl (cGameLoadScreen_load, dtor cGameLoadStateOutLodge__cGameLoadStateOutLodge)
    // cGameLoadStateOutLodge's notes on cUIState's fields:
    //   mpEngine: [U] onCreateScreen adds "118loadoutlodge" through it
    //   mpScreen: [U] onCreateScreen stores the screen; onGainTransition looks "%" up on it

    // Methods bound to their retail symbols by asm labels.
#if !RETAIL_VTABLES
    // Host build: the constructor cGameLoadScreen_load inlines on the PS2 (cUIState's, then the vptr).
    cGameLoadStateOutLodge(cUIEngine* engine) : cUIState(engine) {}
#endif
    virtual ~cGameLoadStateOutLodge();   // g++'s own symbol _$_22cGameLoadStateOutLodge (the retail label renamed)
    virtual void onCreateScreen() __asm__("cGameLoadStateOutLodge_onCreateScreen");
    virtual void onWidgetCreate(cUIThing*) __asm__("cGameLoadStateOutLodge_onWidgetCreate__FPv");
    virtual bool onGainTransition(bool) __asm__("cGameLoadStateOutLodge_onGainTransition");
};

CHECK_SIZE(cGameLoadStateOutLodge, 0x48);
RETAIL_VTABLE_ALIAS("_vt$22cGameLoadStateOutLodge", "cGameLoadStateOutLodge_vtbl")

// ---------------------------------------------------------------------------------------------------------------------
// cGameLoadStateConquer: cGameLoadScreen's load state on the career (Conquer the Mountain) path: cGameLoadScreen_load
// picks it when the race DB's online flag (+0x49) is clear and the game mode (+0x48) is neither 5 nor 6. The class name:
// the retail allocation tag "cGameLoadStateConquer" (str_cGameLoadStateConquer in cGameLoadScreen_load). Retail code: the
// dtor cGameLoadStateConquer__cGameLoadStateConquer, onCreateScreen cGameLoadStateConquer_onCreateScreen, onGainTransition cGameLoadStateConquer_onGainTransition and onWidgetCreate cGameLoadStateConquer_onWidgetCreate in
// main/all_in_one_main; there is no out-of-line ctor (cGameLoadScreen_load also clears cFECustom_careerStartFlag). No
// On Tour class, no
// preview symbol.
//
// Size 0x48: [R] cGameLoadScreen_load: operator new(0x48, "cGameLoadStateConquer") + cUIState_cUIState(mem, mpUI) +
// vtable (no own members, like cGameLoadStateOutLodge).
// Base: cUIState (ui/uistate.h, 0x48) : cListNode (vptr at 0x8). Vtable cGameLoadStateConquer_vtbl (24 slots: 1 dtor cGameLoadStateConquer__cGameLoadStateConquer,
// 4 onCreateScreen cGameLoadStateConquer_onCreateScreen, 7 onGainTransition cGameLoadStateConquer_onGainTransition, 18 onWidgetCreate cGameLoadStateConquer_onWidgetCreate; builds/x/vtables).
// Derives from cUIState (ui/uistate.h). Evidence tags as for cGameLoadState.

struct cGameLoadStateConquer : public cUIState {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cGameLoadStateConquer_vtbl (cGameLoadScreen_load, dtor cGameLoadStateConquer__cGameLoadStateConquer)
    // cGameLoadStateConquer's notes on cUIState's fields:
    //   mpScreen: [U] onGainTransition (cGameLoadStateConquer_onGainTransition) looks "%" up on it

    // Methods bound to their retail symbols by asm labels.
#if !RETAIL_VTABLES
    // Host build: the constructor cGameLoadScreen_load inlines on the PS2 (cUIState's, then the vptr).
    cGameLoadStateConquer(cUIEngine* engine) : cUIState(engine) {}
#endif
    virtual ~cGameLoadStateConquer();   // g++'s own symbol _$_21cGameLoadStateConquer (the retail label renamed)
    virtual void onWidgetCreate(cUIThing*) __asm__("cGameLoadStateConquer_onWidgetCreate__FPv");
    virtual bool onGainTransition(bool) __asm__("cGameLoadStateConquer_onGainTransition");
    virtual void onCreateScreen() __asm__("cGameLoadStateConquer_onCreateScreen");
};

CHECK_SIZE(cGameLoadStateConquer, 0x48);
RETAIL_VTABLE_ALIAS("_vt$21cGameLoadStateConquer", "cGameLoadStateConquer_vtbl")

extern char cFELoadScreen_vtbl[];
extern char cGameLoadScreen_vtbl[];
extern char cGameLoadState_vtbl[];
extern char cGameLoadStateConquer_vtbl[];
extern char cGameLoadStateOutLodge_vtbl[];
extern char cInitLoadScreen_vtbl[];
extern char cLoadScreen_vtbl[];
extern void* cFELoadHintState_vtbl[];
extern void* cFELoadState_vtbl[];
extern void* cFELoadStateInLodge_vtbl[];

#endif /* MAIN_LOADSCREENS_H */
