// pc/hub/hubpage.h: the online hub's pages (round H1; docs/online/HUB.md sections 3 and 12). Host build only.
//
// Every page is a cPCStateTabbedMenu (pc/optionsmenu.h: the game's Custom Rules screen, its rows, tab strip, help
// line, button help, fonts and sounds) with Track Packs' info panel on the right (pc/fe/trackpacks.cpp): a heading,
// lines, and on the hub's pages the player's level / progress slot (HUB.md section 11: drawn empty until online
// progression exists). cPCHubPage adds what the hub's pages share:
//   - PcHubUpdate() every frame, and each event to onHubEvent;
//   - back (triangle) to the page's parent (backState), or a step back inside the page (onBack); the hub itself goes
//     back to the main menu as the PS2's online menus did (cFECustom::getPrevState for state 9);
//   - the game's yes / no popup ("111resetopts", as Options' reset) with the page's question (ask / onAnswer);
//   - the game's on-screen keyboard (cKeyboardPopup, as Options' cheat codes) for a lobby code (type / onTyped).
// No page stages changes: a choice is applied at once and saved (pc/hub.txt).
#ifndef PC_HUB_HUBPAGE_H
#define PC_HUB_HUBPAGE_H

#include "../optionsmenu.h"
#include "hub.h"

struct cKeyboardPopup;

/** A page of the online hub (see the file comment). */
struct cPCHubPage : public cPCStateTabbedMenu {
    enum {
        kMaxLines = 12,         ///< the panel's lines
        kLineMax = 40,          ///< a line's characters
        kMaxRows = 16           ///< rows per tab
    };

    /**
     * @param engine   the UI engine
     * @param title    the title banner's text
     * @param logName  the page's name in the host log
     * @param tabs     the tabs' names (@p numTabs of them)
     */
    cPCHubPage(cUIEngine* engine, const char* title, const char* logName, const char* const* tabs, int numTabs);

    virtual void onCreateScreen();
    virtual void onDestroyScreen();
    virtual void onUpdate();
    virtual void onPreRender2D();
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event);
    virtual void onPopupEvent(cUIState* popup, unsigned int event);
    virtual bool onInputBegin(cUIInput* input);

  protected:
    // ---- cPCStateTabbedMenu: a hub page stages nothing ----
    virtual float valueShift();
    virtual float valueBoxShift();
    virtual bool rowStaged(int, int) { return false; }
    virtual void changeRow(int, int, const sPlatChoice&) {}
    virtual bool pending() { return false; }
    virtual void commit() {}
    virtual void discard() {}
    virtual void submit() {}

    // ---- for the pages ----
    /**
     * The panel's contents, each frame: @p heading (kLineMax bytes) and up to kMaxLines @p lines; a line starting
     * with '#' is a sub-heading (the heading's colour). @return the number of lines
     */
    virtual int panel(char* heading, char (*lines)[kLineMax]) = 0;
    /** 1: the panel's heading carries the level / progress slot (the player's own name). */
    virtual bool badge() { return false; }
    /** An event from PcHub (after the model took it). */
    virtual void onHubEvent(const PcHubEvent& ev) { (void)ev; }
    /**
     * Back was pressed: 1 when the page handled it itself (a step back, a question); 0 to leave for backState.
     */
    virtual bool onBack() { return false; }
    /** The state back leaves for; 0: the main menu (cFECustom::getPrevState of state 9). */
    virtual cUIState* backState() { return 0; }
    /** The yes / no popup with @p question; onAnswer(@p id, yes) follows. */
    void ask(int id, const char* question);
    /** The popup @p id was answered. */
    virtual void onAnswer(int id, bool yes) { (void)id, (void)yes; }
    /** The game's keyboard for up to @p max characters, titled @p title; onTyped follows. */
    void type(const char* title, int max);
    /** Round H7: a lobby code on the game's keyboard (PcHubCodeKeyboard); onTyped gets it. */
    void typeCode();
    /** The keyboard closed: @p text when accepted, else 0. */
    virtual void onTyped(const char* text) { (void)text; }
    /** Leaves for @p next with the screen's transition (as the map's accept does). */
    void go(cUIState* next);
    /**
     * Leaves for backState (or the main menu): with the screen's transition (a leave decided by a row or a popup),
     * or, @p fromMenu, at once (the menu's back plays the screen's transition itself).
     */
    void leaveBack(bool fromMenu = false);
    /** A row label buffer for row @p row of the shown tab (kLineMax bytes; the base reads it at once). */
    char* label(int row);
    /** Fills @p out with one value @p text (a value left / right does not change). @return 1, or 0 for no text */
    static int value(sPlatChoice* out, int max, int* current, const char* text);
    /** The frames since the page opened. */
    int frames() const { return mFrames; }
    /**
     * Row @p row of the shown tab gets the focus once the screen's intro has run (it selects the menu's row 0, or
     * the row the last page had, after onEnter: round HUB1), 20 frames after the page opens; -1: none.
     */
    void focusAfterIntro(int row) { mIntroFocus = row; }

  private:
    void makePanel();
    void layoutPanel();

    cUIText* mHead;
    cUIText* mLine[kMaxLines];
    cUIText* mLevel;            ///< the badge's level text
    cUIVector* mSlot[2];        ///< the badge's progress slot: a frame and its inside
    float mBarLeft;
    bool mBarSaved;
    int mFrames;
    int mAskId;                 ///< the question up (0: none)
    bool mLeaving;              ///< go / leaveBack ran: the next page takes the events
    int mIntroFocus;            ///< focusAfterIntro's row (-1: none)
    cKeyboardPopup* mKeyboard;
    char mLabels[kMaxRows][kLineMax];
};

// ---- round H7: a lobby code on the game's on-screen keyboard (pc/hub/hubpage.cpp; HUB.md section 22.5) ----
/** The characters a lobby code is made of: no 0, 1, I, L or O (codes read aloud cleanly). */
extern const char kPcHubCodeChars[];
/**
 * Opens the game's on-screen keyboard (cKeyboardPopup, as Options' cheat codes) over @p parent for a lobby code: titled
 * "Lobby code", holding @p text, its keys only the code's characters and the dash (6, or 7 with the dash; Accept from
 * six), capitals only, a look-alike typed or pasted refused with the error sound and the reason (pc/textentry). Its end
 * reaches @p parent's onWidgetEvent (kONKEYBOARDEND with mbAcceptText, or kONKEYBOARDCANCEL). @return the keyboard
 */
cKeyboardPopup* PcHubCodeKeyboard(cUIState* parent, const char* text);
/**
 * Round UX2: opens the game's on-screen keyboard over @p parent for the rider name (HUB.md section 28): titled "Rider
 * name", holding @p text, its keys the name's characters (letters in both cases, digits, - and _; L1 / R1, Shift and
 * Caps, give the small letters), 3 to 12 characters, any other character typed or pasted refused with the error
 * sound and the rules in the title (pc/textentry). Its end reaches @p parent's onWidgetEvent as the code's.
 * @return the keyboard
 */
cKeyboardPopup* PcHubNameKeyboard(cUIState* parent, const char* text);
/**
 * @p text as a lobby code into @p code (kPcHubCodeLen + 1): the dash and spaces dropped, capitals.
 * @return 1: a code
 */
int PcHubCodeFrom(const char* text, char* code);
/** Round RP3: a replay code (ABCD-EFGH) on the game's keyboard: the codes' characters and the dash, Paste. */
cKeyboardPopup* PcHubReplayKeyboard(cUIState* parent, const char* text);

// ---- the pages (pc/hub/hubpages.cpp, hubriders.cpp) ----
/** The online hub (S4): Play (Quick Match, Create Lobby, Join Lobby, Riders, Rejoin Race), Friends, Records. */
cUIState* PcHubNewHub(cUIEngine* engine, int focus);
/** Leaves @p from for @p next as the FE's own accept does (the wipe, "TransitionOut", the push); round UX3. */
void PcHubGo(cUIState* from, cUIState* next);
/** Quick Match (S5). */
cUIState* PcHubNewQuickMatch(cUIEngine* engine);
/** Searching (S6): the queue's riders; back cancels. */
cUIState* PcHubNewSearching(cUIEngine* engine);
/** Match Found (S7): the line-up with each rider's assigned character, the countdown, race ready. */
cUIState* PcHubNewMatchFound(cUIEngine* engine);
/** The lobby (S8, S9): Riders and Race Settings tabs. */
cUIState* PcHubNewLobby(cUIEngine* engine, int tab);
/** The lobby's track picker (S10): SSX 3 and the Track Packs, a track, then its mode. */
cUIState* PcHubNewTrackPicker(cUIEngine* engine);
/** The Riders menu (HUB.md section 11): the ranked list, its riders and their customisation; back returns to the
 *  hub (@p from 0) or Quick Match (1). */
cUIState* PcHubNewRiders(cUIEngine* engine, int from);

// ---- round UX2: the hub on pc/ui (pc/hub/hubplay.cpp) ----
/** 1 when the setting online_ui picks the pc/ui screens (new, the default); 0: H1's pages (h1). */
int PcHubNewUi(void);
/** The hub on pc/ui: the frame and the Play tab (@p focus 3: the Riders tab, as PcHubNewHub's; round RP3:
 *  kPcHubFocusReplays, the Replays tab). */
cUIState* PcHubNewPlay(cUIEngine* engine, int focus);
/**
 * Round K5 (HUB.md 74): online Conquer the Mountain's page (pc/hub/hubctm.cpp): the rider card, Start / Continue /
 * End, and the loading card between a session's segments (hub_return opens it while a session is on).
 */
cUIState* PcHubNewCareer(cUIEngine* engine);
/** Round K6 (pc/hub/hublodge.cpp): the game's lodge on a scratch copy of the session's career (parked at a lodge's
 *  door). @return the lodge's state to push, or 0 with @p why (the career page's popup) */
cUIState* PcHubLodgeOpen(cUIEngine* engine, char* why, int whySize);
/** Round RP3: PcHubNewHub's focus for the Replays tab (the pc/ui hub's; H1's pages open on Play). */
enum { kPcHubFocusReplays = 7 };

// ---- round H5: sign-in (pc/hub/hubsignin.cpp) ----
/** The sign-in screen (account, the code to confirm, the rider name); signed in, it opens the hub. */
cUIState* PcHubNewSignIn(cUIEngine* engine);
/** 1 when the player has to sign in (or pick a rider name) before the hub: the screens go to PcHubNewSignIn. */
int PcHubNeedsSignIn(void);

// ---- round UX3: the Riders tab's hand-offs to the game's own screens (pc/hub/hubriders.cpp) ----
/** Where a Customize returns: H1's Riders menu (as PcHubNewRiders' @p from 0 / 1) or the hub's Riders tab. */
enum { kPcHubFromRidersMenu = 0, kPcHubFromQuickMatch = 1, kPcHubFromRidersTab = 2 };
/**
 * Change rider: the game's character select ("08sel_char") for Riders rank @p rank, on its current rider; its pick
 * and its back return to the hub's Riders tab (hooks char_select_*). @return the state to push
 */
cUIState* PcHubChangeRider(cUIEngine* engine, int rank);
/**
 * Customize: the game's Setup Character ("09set_char") for rank @p rank's rider as player 1 (on the pads of
 * @p ctrlBits); its back and Continue return to @p from (kPcHubFrom*; hook char_setup_event). @return the state
 */
cUIState* PcHubCustomize(cUIEngine* engine, int rank, int from, unsigned char ctrlBits);
/** The Riders tab's return from a hand-off: the rank to focus, the rank a swap moved (-1). @return 1 when one waits */
int PcHubRidersReturn(int* rank, int* swapped);
/** Puts character @p c at rank @p rank (one already in the list swaps with it; saved). @return the rank it swapped
 *  with, -1 (a new rider), -2 (no change) */
int PcHubRidersPut(int rank, int c);

#endif /* PC_HUB_HUBPAGE_H */
