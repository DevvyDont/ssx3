#ifndef FE_DEBUGFE_H
#define FE_DEBUGFE_H
#pragma interface

// cDebugFE: the front end of the developers' builds, which SSXApp runs in place of the real one: a screen with a cursor
// over characters, courses and settings, and one for the online lobby. docs/classes/debugfe.md has the evidence for the
// layout and the names.

#include "layout.h"
#include "bool32.h"
#include "vtable.h"
#include "bx/bxstring.h"
#include "main/fadescreen.h"
#include "fe/heartbeat.h"
#include "util/menusys.h" // cMenuSys (cDebugLobbyScreen::mMenuSys)
#include "fe/backgroundman.h" // cBackgroundMan (cDebugMenuScreen)
#include "fe/debuglobbymenus.h" // the debug lobby menus (cDebugLobbyScreen)
#include "be/begamemode.h"
#include "be/belocationid.h"

struct LobbyMan;
struct cFont;


// cDebugScreen: the debug front end's screen base (cDebugFE::Screens / ActiveScreen); cDebugMenuScreen and
// cDebugLobbyScreen below derive from it. Size 0x4: [O] On Tour class cDebugScreen (0x4: the vptr only; virtual ~,
// update() = 0, draw() = 0); [R] cDebugScreen_vtbl (D_0046D948, 3 slots: 1 dtor, 2 / 3 the pure-virtual stub
// func_00411530), stored back by the derived destructors; cDebugFE::update calls slot 2 (update) on ActiveScreen.
// The destructor is inline (the derived ones store cDebugScreen_vtbl themselves); its out-of-line copy
// cDebugScreen::~cDebugScreen (fe/all_in_one_festate) is a C function.
struct cDebugScreen {
    //   the vptr 0x000 [R] cDebugScreen_vtbl (the derived dtors), cDebugMenuScreen_vtbl / cDebugLobbyScreen_vtbl (the
    //       derived ctors)
    virtual ~cDebugScreen() {}                                      // 1 inline (copy: cDebugScreen::~cDebugScreen)
    virtual void update() = 0;                                      // 2
    virtual void draw() = 0;                                        // 3
};

CHECK_SIZE(cDebugScreen, 0x4);
RETAIL_VTABLE_ALIAS("_vt$12cDebugScreen", "cDebugScreen_vtbl")

struct cDebugFE : public cFadeScreen {
    //   the vptr 0x000 [R] cFadeScreen_vtbl, then cDebugFE_vtbl (ctor); cAppModule_vtbl (dtor); [P] same offset (slot
    //   1)
    //   FadeTimer 0x004 [O] cFadeScreen::FadeTimer; [R] cFadeScreen::cFadeScreen 0.2
    //   IsEnding 0x008 [O] cFadeScreen::IsEnding (bool, a word in retail)
    // --- cDebugFE
    cDebugScreen* Screens[2];       // 0x00C [O] (On Tour Screens[1]); [P] (preview 0x18, 0x1C); [U] load zeroes both,
                                    //       then stores the debug menu screen (cDebugMenuScreen, "DebugMenu") and the
                                    //       debug lobby screen (cDebugLobbyScreen, "LobbyMenu"); purge deletes both
                                    //       (slot 1, flags 3); startlobby reads Screens[1]
    cDebugScreen* ActiveScreen;     // 0x014 [O]; [P] (preview 0x20); [U] load picks Screens[1] when SSXApp's unk_74 is
                                    //       set, else Screens[0]; startlobby sets Screens[1]; update / render call its
                                    //       slots 2 / 3
    cFont* Font;                    // 0x018 [O]; [P] getFont (lw); [U] load builds it (cFont::cFont(cMemMan_alloc(0x84,
                                    //       "DebugFont"), "data/fonts/debugfnt.sfn") and sets its scale; purge deletes it
    int ParticleTID;                // 0x01C [O]; [P] (preview 0x28); [U] load: the "part" texture of
                                    //       data/textures/dot.ssh (GrMan slot 46), else -1; render draws the heartbeat
                                    //       with it; purge frees it (slot 50) when >= 0
    int BoxTID;                     // 0x020 [O]; [P] getBoxTID (lw); [U] load: the "menu" texture of
                                    //       data/fonts/menu.ssh; purge frees it when >= 0
    cHeartBeat HeartBeat;           // 0x024 [O] (fe/heartbeat.h, 0x214); [R] ctor zeroes Angle / Phase (+0x24..+0x30),
                                    //       History (MEM_fill 0x200 at +0x34) and HistoryIdx (+0x234); [U] update
                                    //       (cHeartBeat::update) and render (cHeartBeat::draw) pass &HeartBeat

    // Methods bound to their retail symbols by asm labels; the virtuals in cDebugFE_vtbl's slot order (slot 1 is the
    // destructor, _$_8cDebugFE).
    cDebugFE();
    ~cDebugFE();
    virtual void load();                   // 2
    virtual void purge();                 // 3
    virtual bool loseFocus();    // 4
    virtual void gainFocus();         // 5
    virtual void update();               // 6
    virtual bool render();               // 7
    cFont* getFont();
    int getBoxTID();
    void startlobby();
};

CHECK_OFFSET(cDebugFE, Screens, 0x00C);
CHECK_OFFSET(cDebugFE, ActiveScreen, 0x014);
CHECK_OFFSET(cDebugFE, Font, 0x018);
CHECK_OFFSET(cDebugFE, ParticleTID, 0x01C);
CHECK_OFFSET(cDebugFE, BoxTID, 0x020);
CHECK_OFFSET(cDebugFE, HeartBeat, 0x024);
CHECK_SIZE(cDebugFE, 0x238);
RETAIL_VTABLE_ALIAS("_vt$8cDebugFE", "cDebugFE_vtbl")

// cTrackFileMan: the debug front end's track list - up to 256 track locations ("data/worlds/<tag>.big" entries) with
// their location id and whether each is a BAM location and a world-circuit start. scanLocations fills it from the
// back end's 22 location files (cBENewRaceInterface::getLocationFile, tag "BAM"; checkLocation1 checks the bigfile),
// scanTrackIndex adds the names listed in an index file (location id 22); getNext/PrevLocation and
// getNext/PrevWCBAMStartLocation step through it for the debug menu's track selector. Embedded by value in the debug
// menu screen: cDebugMenuScreen::cDebugMenuScreen (fe/debugfe.cpp) calls cTrackFileMan::scanLocations(self + 0x4)
// and its next member (a cBackgroundMan) is at 0x8C10. EA's source: d:/ssx/code/source/fe/debugfe.cpp (the preview's
// cTrackFileMan methods, 0x00186EC8 .. 0x00187B40, assert "i >= 0 && i < NumLocations" and "NumLocations >= 0" with
// that path; the preview also has the assert "TrackFileMan.getNumLocations() > 0"). Retail code is in the decomp's unit
// fe/debugfe.cpp (0x00179FC8 .. 0x0017ABC4).
// Size 0x8C0C: [R] scanLocations clears 256 * 0x8C = 0x8C00 bytes from +0x4 (MEM_fill 35840) and the two counts at
// 0x8C04 / 0x8C08; [U] the containing cDebugMenuScreen places it at 0x4 with its next member at 0x8C10 (4 + 0x8C0C).
// No base classes, no vtable.
//
// A FLAT layout, like main/game.h. Tags: [R] scanLocations (the only initialiser; there is no constructor); [U] how
// retail code uses the field (cameratriggerfactory.cpp, loadscreens.cpp); [O] SSX On Tour's DWARF (class cTrackFileMan,
// size 0x880C; struct tLocationInfo, size 0x88): the same members; On Tour's two bools are 1 byte each, retail's are
// words (scanLocations sw 1 into both), so retail's tLocationInfo is 0x8C and every later offset moves.
// No preview evidence (no accessors survive; layout_xlate has no observations).

struct tLocationInfo {
    char File[64];                  // 0x000 [O]; [U] scanLocations strcpy's the location file name; checkLocation /
                                    //       checkLocation1 strcasecmp against it; scanTrackIndex copies the index entry
    char BigFile[64];               // 0x040 [O]; [U] scanLocations stores "BAM" (one word), scanTrackIndex the entry name;
                                    //       checkLocation / checkLocation1 compare the bigfile tag with it
    eBELocationID locationID;       // 0x080 [O]; [U] scanLocations: the back-end location index j;
                                    //       scanTrackIndex: 22; legalTrackMode classifies it by game mode;
                                    //       testWCBAMStartLocation gets it
    int bIsBAM;                     // 0x084 [O] (bool; a word: sw); [U] scanLocations: 1, scanTrackIndex: 0
    int bIsWCBAMStart;              // 0x088 [O] (bool; a word); [U] scanLocations: 1 when testWCBAMStartLocation says so;
                                    //       getNext/PrevWCBAMStartLocation skip entries where it is 0
};
CHECK_OFFSET(tLocationInfo, File, 0x0);
CHECK_OFFSET(tLocationInfo, BigFile, 0x40);
CHECK_OFFSET(tLocationInfo, locationID, 0x80);
CHECK_OFFSET(tLocationInfo, bIsBAM, 0x84);
CHECK_OFFSET(tLocationInfo, bIsWCBAMStart, 0x88);
CHECK_SIZE(tLocationInfo, 0x8C);

// One section name to look for in a big file, with the answer (On Tour struct tWorldSectionScan, 0x8;
// [O] cTrackFileMan::checkLocation1(int iNumSectionScan, tWorldSectionScan*, const char* sBigFile)). [Staged by views
// group A.] [U] cTrackFileMan::checkLocation1 compares each sectionName with the location table (strcasecmp) and lets
// isValidMap set bFound from the big file's section table (view sCamName_17A978); cTrackFileMan::scanLocations passes
// the 22 built-in location files.
struct tWorldSectionScan {
    const char* sectionName;        // 0x0 [O]; [U] checkLocation1 strcasecmp's it against tLocationInfo::File
    bool32 bFound;                  // 0x4 [O] bool; [U] set by the section scan, cleared again for
                                    //      names already listed
};

CHECK_OFFSET(tWorldSectionScan, sectionName, 0x0);
CHECK_OFFSET(tWorldSectionScan, bFound, 0x4);
CHECK_SIZE(tWorldSectionScan, 0x8);

struct cTrackFileMan {
    int NumLocations;               // 0x0000 [O]; [R] scanLocations: 0, then counts the entries it adds; [U] scanTrackIndex
                                    //        appends at it; legalTrackMode / getNext/PrevLocation / the WCBAM steppers
                                    //        wrap at it
    tLocationInfo LocationInfo[256]; // 0x0004 [O]; [R] scanLocations: MEM_fill(LocationInfo, 0, 0x8C00)
    int NumBAMLocations;            // 0x8C04 [O]; [R] scanLocations: 0, then +1 per BAM location added
    int NumWCBAMStartLocations;     // 0x8C08 [O]; [R] scanLocations: 0, then +1 per world-circuit start; [U]
                                    //        getNext/PrevWCBAMStartLocation return -1 while it is 0; the debug menu reads it

    int getNumLocations() { return NumLocations; }
    const char* getLocationFile(int i) { return LocationInfo[i].File; }
    eBELocationID getLocationID(int i) { return LocationInfo[i].locationID; }
    bool isBAMLocation(int i) { return LocationInfo[i].bIsBAM; }
    int getNumWCBAMStartLocation() { return NumWCBAMStartLocations; }
    bool isWCBAMStartLocation(int i) { return LocationInfo[i].bIsWCBAMStart; }
    bool testWCBAMStartLocation(eBELocationID loc);
    int getNextWCBAMStartLocation(int i);
    int getPrevWCBAMStartLocation(int i);
    void scanTrackIndex(const char* indexname);
    void scanLocations();
    bool checkLocation(const char* sLocationFile, const char* sBigFile);
    bool checkLocation(int iNumSectionScan, tWorldSectionScan* pSectionScan, const char* sBigFile);
    int getNextLocation(int i, eBEGameMode mode);
    int getPrevLocation(int i, eBEGameMode mode);
    bool legalTrackMode(int i, eBEGameMode mode);
};
CHECK_OFFSET(cTrackFileMan, NumLocations, 0x0);
CHECK_OFFSET(cTrackFileMan, LocationInfo, 0x4);
CHECK_OFFSET(cTrackFileMan, NumBAMLocations, 0x8C04);
CHECK_OFFSET(cTrackFileMan, NumWCBAMStartLocations, 0x8C08);
CHECK_SIZE(cTrackFileMan, 0x8C0C);


// ---------------------------------------------------------------------------------------------------------------------
// cDebugMenuScreen: the debug front end's race-setup menu (cDebugFE::Screens[0], "DebugMenu"): game path / mode /
// event, first-time flag, track, character, control map, board, AI riders, screen calibration, HDTV, playlist and
// network rows, then "Lobby" and "Real Front End". EA's source file is not established (the preview's asserts name
// fe/debugfe.cpp and main/debugmenu.cpp; On Tour: fe/all_in_one_fe). Retail code: the ctor and update in
// fe/debugfe (0x0017B1B0, 0x0017B4E0), draw / setGamePath / getMaxAIRiders in fe/debugfe (0x0017C5F8, 0x0017D008,
// 0x0017D1B8) and the dtor in fe/all_in_one_festate (0x001DCD00).
//
// Size 0x8C48:
//   [R] cDebugFE::load: cMemMan_alloc(0x8C48, "DebugMenu") + cDebugMenuScreen::cDebugMenuScreen; the last word written
//       is 0x8C44;
//   [O] On Tour's class is 0x8850: the same order, but its cTrackFileMan is 0x400 smaller (1-byte bools) and it has
//       CurrentHomo / CurrentBoardTexture (after CurrentBoard), CurrentMissionIdx (after CurrentMap) and CurrentMovie
//       (after CurrentBack), which retail does not; retail has a playlist word where CurrentMovie is and a network word
//       after LastGamePathGameMode. Retail fields are placed by their use, not by On Tour's offsets.
// Base: cDebugScreen (On Tour 0x4: the vptr only; vtable cDebugScreen_vtbl D_0046D948, slots 2 / 3 the pure-virtual
// stub). Vtable cDebugMenuScreen_vtbl (0x0046D798, 3 slots: 1 dtor, 2 update, 3 draw); the dtor destroys BackgroundMan
// and stores cDebugScreen_vtbl. A real C++ class (update / draw virtual). Evidence tags: [R] retail's ctor / dtor /
// allocation; [U] how retail code uses the field (src/fe/debugfe.cpp views sLS_B1B0 / sLSSub_B1B0,
// src/fe/debugfe.cpp views sDebugMenuScreen /
// sDbgFE17D008, and the asm); [O] SSX On Tour's DWARF (class cDebugMenuScreen, cDebugScreen): names, types and order.

struct cDebugMenuScreen : public cDebugScreen {
    //   the vptr 0x0000 (cDebugScreen's, On Tour 0x4) [R] cDebugMenuScreen_vtbl (ctor); cDebugScreen_vtbl (dtor); [U]
    //       cDebugFE::update / render call slots 2 / 3
    // --- cDebugMenuScreen
    cTrackFileMan TrackFileMan;     // 0x0004 [O] (0x8C0C, above); [R] the ctor runs cTrackFileMan::scanLocations(this +
                                    //       0x4); [U] the ctor / update step the track row through it
                                    //       (getNext/PrevLocation, the WCBAM steppers, legalTrackMode, the entries'
                                    //       locationID / bIsBAM)
    cBackgroundMan BackgroundMan;   // 0x8C10 [O] (fe/backgroundman.h); [R] cBackgroundMan::cBackgroundMan + loadImages
                                    //       (ctor), cBackgroundMan::~cBackgroundMan(.., 2) (dtor); [U] update sets the
                                    //       active image; draw renders it instead of the menu while miActiveImage
                                    //       (0x8C18) >= 0
    // The menu rows (SelectedItem). [O] On Tour's enum cDebugMenuScreen::tItems names the rows both games share
    // (kGamePathItem ... kNumAIRidersItem, kRealFEItem); retail has 15 rows and no metagame / challenge / movie row, so
    // the values are retail's and the other names ours. [U] cDebugMenuScreen::update: row 3 toggles the player's
    // first-time-WC flag, 9 previews BackgroundMan's images, 10 toggles GrMan's SetDTV (slot 8) from GetDTV (slot 9),
    // 11 plays a playlist entry, 12 sets the network mode, 13 (lobby) needs a net connection, 14 starts the real front
    // end (cPreFELoadScreen) instead of a game.
    enum tItems {
        kGamePathItem = 0, kGameModeItem = 1, kGameEventItem = 2, kFirstTimeWCItem = 3, kTrackItem = 4, kCharItem = 5,
        kCtrlMapItem = 6, kBoardItem = 7, kNumAIRidersItem = 8, kBackgroundItem = 9, kDTVItem = 10, kPlaylistItem = 11,
        kNetworkItem = 12, kLobbyItem = 13, kRealFEItem = 14, kNumItems = 15
    };
    enum { kNumBoards = 1, kNumChars = 10 };        // (names ours)
    int SelectedItem;               // 0x8C1C [O] tItems (an enum, a word); [R] ctor 4; [U] the cursor row: update moves
                                    //       it over the 15 rows (12 network is skipped without a comm system, 13 Lobby,
                                    //       14 Real Front End), draw highlights it (lw 0x8C1C through this + 0x8000)
    int currentLocation;            // 0x8C20 [O]; [R] ctor 0, then the first WCBAM start location; [U] the track row:
                                    //       the TrackFileMan.LocationInfo index the race uses
    int CurrentBoard;               // 0x8C24 [O] tBoardTypes; [R] ctor 0, also stored into the back end's first word;
                                    //       [U] the board row: update cycles it (% 1) and stores it there; draw prints
                                    //       cDebugMenuScreen_boardNameTable[CurrentBoard]
    int CurrentChar;                // 0x8C28 [O]; [R] ctor 2 (player 0's character); [U] the character row: update
                                    //       cycles it over 10 and sets player 0's character; reloaded from the back end
                                    //       after a game
    int CurrentMap;                 // 0x8C2C [O]; [R] ctor: player 0's controller mapping; [U] the control-map row:
                                    //       update toggles it and sets the mapping
    int CurrentBack;                // 0x8C30 [O]; [R] ctor -1; [U] the screen-calibration row: update cycles it over
                                    //       BackgroundMan's images (-1 = none) and makes it the active image; draw
                                    //       prints it
    int CurrentPlaylist;            // 0x8C34 [U] the playlist row (name from its use; On Tour's CurrentMovie sits in
                                    //       this place): ctor 0 and starts that playlist entry (bxAudio + 0x60A4 + 0x14
                                    //       * it); update cycles it and plays it; draw prints the entry's name
    int LastGamePathGameMode[3];    // 0x8C38 [O]; [R] ctor 4, 4, 4; [U] setGamePath saves the current game mode under
                                    //       the current path and restores the new path's
    // What the network row can say (names ours, from kNetworkModeNames). Host and Join make a network game and need a
    // connection; choosing NetGui or DNAS runs Sony's own dialogs.
    enum tNetworkMode {
        kNetwork_Disabled = 0, kNetwork_Host = 1, kNetwork_Join = 2, kNetwork_NetGui = 3, kNetwork_DNAS = 4
    };
    int NetworkMode;                // 0x8C44 [U] the network row (name from its use; no On Tour member): ctor 0; update
                                    //       cycles 0 ... 4 (1 / 2 only with a net connection) and sets
                                    //       networkOpt.bIsNetworkGame / bIsHost (1 = host) from it; draw prints
                                    //       kNetworkModeNames' name for it

    // Methods bound to their retail symbols by asm labels; the virtuals in cDebugMenuScreen_vtbl's slot order (slot 1
    // is the destructor, the C function cDebugMenuScreen::~cDebugMenuScreen in fe/all_in_one_festate: it does not store
    // its own vtable).
    cDebugMenuScreen();
    virtual void update();      // 2
    virtual void draw();          // 3
    void connectDirectLink();     // (name ours)
    void setGamePath(int path);
    int getMaxAIRiders(int path, int mode, int event);
};

CHECK_OFFSET(cDebugMenuScreen, TrackFileMan, 0x0004);
CHECK_OFFSET(cDebugMenuScreen, BackgroundMan, 0x8C10);
CHECK_OFFSET(cDebugMenuScreen, SelectedItem, 0x8C1C);
CHECK_OFFSET(cDebugMenuScreen, currentLocation, 0x8C20);
CHECK_OFFSET(cDebugMenuScreen, CurrentBoard, 0x8C24);
CHECK_OFFSET(cDebugMenuScreen, CurrentChar, 0x8C28);
CHECK_OFFSET(cDebugMenuScreen, CurrentMap, 0x8C2C);
CHECK_OFFSET(cDebugMenuScreen, CurrentBack, 0x8C30);
CHECK_OFFSET(cDebugMenuScreen, CurrentPlaylist, 0x8C34);
CHECK_OFFSET(cDebugMenuScreen, LastGamePathGameMode, 0x8C38);
CHECK_OFFSET(cDebugMenuScreen, NetworkMode, 0x8C44);
CHECK_SIZE(cDebugMenuScreen, 0x8C48);
RETAIL_VTABLE_ALIAS("_vt$16cDebugMenuScreen", "cDebugMenuScreen_vtbl")

// ---------------------------------------------------------------------------------------------------------------------
// cDebugLobbyScreen: the debug front end's online lobby screen (cDebugFE::Screens[1], "LobbyMenu"; the July 2003
// preview names the class): a menu system with eight debug menus (login, persona, room, occupants, chat, challenge) and
// a state machine over the lobby manager's events, ending in a two-player game over a DirtySock channel. No On Tour
// class (On Tour has no online front end), so its own fields are named from their retail use. Retail code: fe/debugfe:
// the ctor (0x0017D298), the dtor, update, the lobby-event handler cDebugLobbyScreen::handleLobbyEvent, the error / state / channel steps
// cDebugLobbyScreen::showLobbyError / cDebugLobbyScreen::runStateMachine / cDebugLobbyScreen::startOnlineRace, the menu callbacks cDebugLobbyScreen::createAccount ... cDebugLobbyScreen::abortChallenge and draw
// (0x0017E5C8).
//
// Size 0x1C18: [R] cDebugFE::load: cMemMan_alloc(7192, "LobbyMenu") + cDebugLobbyScreen::cDebugLobbyScreen; the ctor's
// regions follow from the sub-object ctors' addresses and the dtor's item loops; the last words (0x1C10, 0x1C14) are
// used by cDebugLobbyScreen::startOnlineRace / cDebugLobbyScreen::showLobbyError.
// Base: cDebugScreen (the vptr only). Vtable cDebugLobbyScreen_vtbl (0x0046D350, 3 slots: 1 dtor, 2 update, 3 draw);
// the dtor clears the screen pointer cDebugLobbyScreen_instance (the ctor sets it; dispatchLobbyEvent sends lobby events through it),
// destroys the strings, menus and menu system and stores cDebugScreen_vtbl. The menus are raw regions: their classes
// (cMenu / cMenuItem subclasses built by AccountMenu::AccountMenu ... AbortMenu::AbortMenu) are not laid out here.
// A real C++ class (update / draw virtual); its ctor and dtor are C functions (they build and destroy the menus by
// hand, and the dtor inlines cDebugScreen's). Evidence tags: [R] retail's ctor / dtor / allocation; [U] how retail code
// uses the
// field (src/fe/debugfe.cpp views sDebugFE17D6F0 / 17DB18 / 17D688 / 17E5C8 / sDebugFEState17E*, and the asm).

namespace online {
struct Event;                       // online/onlineevent.h
}
typedef online::Event online_Event;

struct cDebugLobbyScreen : public cDebugScreen {
    // mState's values. [P] the preview's debugfe.cpp asserts "state == ..." (and "state != initialize_network && ...
    // state != disconnected_error"), names and values; [U] retail's draw prints the matching line for each (e.g.
    // "Connecting to network" for 0 and 1, "Error Connecting!" for 18, "Disconnected from server!" for 19). 16, 17
    // and 20 .. 24 have no preview name: ours, from the lines draw prints.
    enum {
        initialize_network = 0, wait_network = 1, wait_lobby_connect = 2, login_method = 3, wait_create_account = 4,
        wait_login_account = 5, select_persona = 6, wait_select_persona = 7, wait_create_persona = 8,
        wait_delete_persona = 9, select_room = 10, wait_room_select = 11, present_room = 12,
        wait_challenge_response = 13, compose_chat = 14, challenge_response = 15, play_game = 16,
        challenge_declined = 17, connection_error = 18, disconnected_error = 19, create_account_error = 20,
        login_account_error = 21, persona_error = 22, room_error = 23, challenge_error = 24
    };

    //   the vptr 0x0000 (cDebugScreen's) [R] cDebugLobbyScreen_vtbl (ctor, dtor), then cDebugScreen_vtbl (dtor)
    // --- cDebugLobbyScreen
    int mState;                     // 0x0004 [R] ctor 0; [U] the lobby state (0 / 1 connecting, 2 lobby, 3 login menu,
                                    //       4 creating account, 5 authenticating, 6 / 7 persona, 8 / 9 create / delete
                                    //       persona, 10 / 11 room, 12 occupants, 13 waiting, 14 chat, 15 challenged, 16
                                    //       play game, 17 declined, 18 ... 24 errors): cDebugLobbyScreen::handleLobbyEvent / cDebugLobbyScreen::runStateMachine /
                                    //       the callbacks set it, draw prints its line
    cMenuSys mMenuSys;              // 0x0008 cMenuSys (util/menusys.h, 0x68); [R] cMenuSys::cMenuSys(&mMenuSys) /
                                    //       cMenuSys::~cMenuSys(.., 2); the ctor sets mMenuSys.Font / Input /
                                    //       BoxTexture (0x60 / 0x64 / 0x68) from the debug FE's Font, SSXApp's
                                    //       Inputs[0] and BoxTID; [U] the open-menu stack (MenuDepth, MenuStack):
                                    //       cMenuSys::pushMenu / popMenu (cDebugLobbyScreen::selectOccupant /
                                    //       cDebugLobbyScreen::openChatMenu pop while MenuDepth != 0) / isActive /
                                    //       input / render
    AccountMenu mLoginMenu;         // 0x0070 [R] the "Login Method" menu (Create Account, Login): AccountMenu::AccountMenu(this +
                                    //       0x70, ...), AccountMenu::~AccountMenu; [U] pushed on the login step
                                    //       (state 3)
    ContinueMenu mContinueMenu;     // 0x0604 [R] ContinueMenu::ContinueMenu(this + 0x604) (fe/debugfe: a cMenu + one
                                    //       cPopMenuItem at +0x130); [U] pushed under every error and "declined"
                                    //       message
    PersonaMenu mPersonaMenu;       // 0x074C [R] "Select Persona" (Create / Delete Persona): PersonaMenu::PersonaMenu /
                                    //       PersonaMenu::~PersonaMenu; [U] PersonaMenu::setpersonas fills it from the lobby manager
    LobbyMenu mRoomMenu;            // 0x0D2C [R] "Select Room" (12 items): LobbyMenu::LobbyMenu; dtor loop over 12 * 0x24 from
                                    //       +0x168
    RoomMenu mOccupantsMenu;        // 0x1044 [R] "Room Occupants" (24 items, Chat): RoomMenu::RoomMenu; [U] RoomMenu::updateusers
                                    //       fills it
    ChatMenu mChatMenu;             // 0x1534 [R] the chat menu (14 lines): ChatMenu::ChatMenu; dtor loop over 14 * 0x24 from
                                    //       +0x194
    ChallengeResponseMenu mChallengedMenu;// 0x18C0 [R] "You've been Challenged!" (Accept, Decline):
                                    //       ChallengeResponseMenu_ChallengeResponseMenu(this + 0x18C0, ...); [U] cDebugLobbyScreen::handleLobbyEvent stores
                                    //       the challenger's name into its third line (lw/sw 0x1A44 = +0x184)
    AbortMenu mAbortMenu;           // 0x1AAC [R] "Abort": AbortMenu::AbortMenu; [U] cDebugLobbyScreen::runStateMachine pushes it while a challenge
                                    //       is pending
    cBXString mUserName;            // 0x1C04 cBXString (bx/bxstring.h); [R] ctor cBXString_EmptyString, dtor
                                    //       ~cBXString; [U] cDebugLobbyScreen::createAccount / cDebugLobbyScreen::login keep the typed
                                    //       name; it is copied to LobbyMan's mUserName
    cBXString mPassword;            // 0x1C08 cBXString; [R] as mUserName; [U] cDebugLobbyScreen::createAccount / cDebugLobbyScreen::login keep the
                                    //       typed password; copied to LobbyMan's mPassword
    cBXString mChallenger;          // 0x1C0C cBXString; [R] as mUserName; [U] cDebugLobbyScreen::handleLobbyEvent copies the challenge
                                    //       event's name (+0x8) into it; cDebugLobbyScreen::acceptChallenge / cDebugLobbyScreen::declineChallenge / cDebugLobbyScreen::abortChallenge
                                    //       answer that rider
    int mGameChannel;               // 0x1C10 [U] cDebugLobbyScreen::startOnlineRace stores cCommSystem_openDSockChannel's channel;
                                    //       cDebugLobbyScreen::runStateMachine (state 16) waits for it to connect and builds the game comm
                                    //       on it
    int mErrorCode;                 // 0x1C14 [U] cDebugLobbyScreen::showLobbyError stores the lobby error code; draw prints its text
                                    //       (LobbyMan::getErrorText) in the error states

    // The menu callbacks (C++ only; no data in the screen). [P] the preview's template instances name them:
    // AccountMenu<cDebugLobbyScreen::OnCreate, cDebugLobbyScreen::OnLogin>, PersonaMenu<::OnSelectPersona,
    // ::OnCreatePersona, ::OnDeletePersona>, LobbyMenu<::OnSelectRoom>, RoomMenu<::OnSelectUser, ::OnChat>,
    // ChatMenu<::OnMessage>, ChallengeResponseMenu<::OnAcceptChallenge, ::OnDeclineChallenge>,
    // AbortMenu<::OnAbortChallenge> (linkonce _$_t9AbortMenu1ZQ217cDebugLobbyScreen16OnAbortChallenge ..., and the
    // ctors take them by const reference: __t9AbortMenu1Z..RCQ217cDebugLobbyScreen16OnAbortChallenge).
    // Each is one word: [R] cDebugLobbyScreen::cDebugLobbyScreen builds each on the stack holding this screen and
    // passes its address; the menu ctors copy the first word (fe/debuglobbymenus.h: the menus' unk_130 / unk_4E0 ...).
    // The member's name is not in evidence. Our menu ctors take the screen as a `cDebugLobbyScreen* const&` in its
    // place: one word, and the same stack copy at the call (cDebugLobbyScreen's mem-initializers).
#ifdef __cplusplus
    struct OnCreate { cDebugLobbyScreen* unk_0; };          // 0x0 [R] the owning screen
    struct OnLogin { cDebugLobbyScreen* unk_0; };
    struct OnSelectPersona { cDebugLobbyScreen* unk_0; };
    struct OnCreatePersona { cDebugLobbyScreen* unk_0; };
    struct OnDeletePersona { cDebugLobbyScreen* unk_0; };
    struct OnSelectRoom { cDebugLobbyScreen* unk_0; };
    struct OnSelectUser { cDebugLobbyScreen* unk_0; };
    struct OnChat { cDebugLobbyScreen* unk_0; };
    struct OnMessage { cDebugLobbyScreen* unk_0; };
    struct OnAcceptChallenge { cDebugLobbyScreen* unk_0; };
    struct OnDeclineChallenge { cDebugLobbyScreen* unk_0; };
    struct OnAbortChallenge { cDebugLobbyScreen* unk_0; };
#endif

    // Methods bound to their retail symbols by asm labels.
    cDebugLobbyScreen();
    virtual ~cDebugLobbyScreen();
    virtual void update();     // 2
    virtual void draw();         // 3
    void handleLobbyEvent(online::Event* ev);
    void showLobbyError(int errorCode);
    void showError(int state)       // (ours)
    {
        mState = state;
        mMenuSys.pushMenu(&mContinueMenu);
    }
    void runStateMachine();
    void startOnlineRace();
    void createAccount(const char* userName, const char* password);
    void login(const char* userName, const char* password);
    void createPersona(const char* persona);
    void deletePersona(int persona);
    void selectPersona(int persona);
    void joinRoom(int room);
    void selectOccupant();
    void openChatMenu();
    void sendChatLine(const char* message);
    void acceptChallenge();
    void declineChallenge();
    void abortChallenge();

    static cDebugLobbyScreen* instance __asm__("cDebugLobbyScreen_instance");
};

CHECK_OFFSET(cDebugLobbyScreen, mState, 0x0004);
CHECK_OFFSET(cDebugLobbyScreen, mMenuSys, 0x0008);
CHECK_OFFSET(cDebugLobbyScreen, mLoginMenu, 0x0070);
CHECK_OFFSET(cDebugLobbyScreen, mContinueMenu, 0x0604);
CHECK_OFFSET(cDebugLobbyScreen, mPersonaMenu, 0x074C);
CHECK_OFFSET(cDebugLobbyScreen, mRoomMenu, 0x0D2C);
CHECK_OFFSET(cDebugLobbyScreen, mOccupantsMenu, 0x1044);
CHECK_OFFSET(cDebugLobbyScreen, mChatMenu, 0x1534);
CHECK_OFFSET(cDebugLobbyScreen, mChallengedMenu, 0x18C0);
CHECK_OFFSET(cDebugLobbyScreen, mAbortMenu, 0x1AAC);
CHECK_OFFSET(cDebugLobbyScreen, mUserName, 0x1C04);
CHECK_OFFSET(cDebugLobbyScreen, mPassword, 0x1C08);
CHECK_OFFSET(cDebugLobbyScreen, mChallenger, 0x1C0C);
CHECK_OFFSET(cDebugLobbyScreen, mGameChannel, 0x1C10);
CHECK_OFFSET(cDebugLobbyScreen, mErrorCode, 0x1C14);
CHECK_SIZE(cDebugLobbyScreen, 0x1C18);
RETAIL_VTABLE_ALIAS("_vt$17cDebugLobbyScreen", "cDebugLobbyScreen_vtbl")
// CHECK_SIZE cannot paste a qualified name, so the functor checks are spelled out.
#if defined(__cplusplus) && !defined(DECOMP_NO_LAYOUT_CHECKS)
typedef char check_cDebugLobbyScreen_OnCreate_size[(sizeof(cDebugLobbyScreen::OnCreate) == 0x4) ? 1 : -1];
typedef char check_cDebugLobbyScreen_OnAbortChallenge_size[(sizeof(cDebugLobbyScreen::OnAbortChallenge) == 0x4) ? 1 : -1];
#endif

extern void* cDebugLobbyScreen_vtbl[];
extern void* cDebugScreen_vtbl[];

extern "C" void dispatchLobbyEvent(LobbyMan* self, online::Event* ev);

extern char* cDebugMenuScreen_boardNameTable[2];     // "Board", none

inline cFont* cDebugFE::getFont()
{
    return Font;
}
inline int cDebugFE::getBoxTID()
{
    return (BoxTID);
}
inline void cDebugFE::startlobby()
{
    ActiveScreen = Screens[1];
}

#endif /* FE_DEBUGFE_H */
