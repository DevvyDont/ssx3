// pc/optionsmenu.h: the PC's tabbed option pages, Graphics Options and Controls (rounds O1, O3, K2;
// docs/port/OPTIONS.md, INPUT.md "The Controls page"). Host build only.
//
// cPCStateTabbedMenu is a front-end state on the screen data of the game's Custom Rules screen ("11my_rules", which
// cFEStateRuleSelect builds): eleven rows of a name and a value list box with arrows, the help line, the orange focus
// bar, a scrollable menu whose rows the state can grey out. Every widget, font and sound is the game's; only the texts
// are the PC's, in this state's own instance of the screen. A page (Graphics Options, Controls) gives the tabs and
// their rows; the base does the rest:
//   - the tab strip above the rows (round O3): the L1 / R1 pictures, every tab's name, the active one on a copy of
//     the focus bar; L1 / R1 switch tabs from any row, and each tab keeps its focused row;
//   - more rows than the screen's eleven scroll, with the game's own scrolling (setScrollableMenu, kSCROLLUPDATE), as
//     Custom Rules scrolls its rules;
//   - a value list box holds a window of up to three choices (the previous, the current, the next), so a slider or a
//     long list fits its 32 entries: left / right selects a neighbour (a list wraps around, a slider stops);
//   - changes are staged: a changed row is drawn in the focus bar's orange; square ("Apply changes" in the button help
//     while changes are staged, round K2) applies them; back with staged changes asks "Apply changes?" (yes applies
//     and leaves, no drops them and leaves, back stays); after an apply the page may ask "Keep these settings?";
//   - cross selects a row that has an action (Controls: rebind, Restore defaults; "Select" in the button help);
//   - a slider row (round F2) is drawn with the game's slider, Sound Options' volume bar and knob (cUISlider), its
//     value beside it; left / right move it one choice, held they repeat, as on any row. A page can move the value
//     column left to make room for it (valueShift).
#ifndef PC_OPTIONSMENU_H
#define PC_OPTIONSMENU_H

#include "fe/festate.h"

#include "../host/plat/gfxsettings.h"   // sPlatChoice

struct cUIIcon;
struct cUIInput;
struct cUIListBox;
struct cUIMenu;
struct cUIScreen;
struct cUISlider;
struct cUIText;
struct cUIThing;
struct cUIVector;

/** Round F2: the x of an object the page moves, and the x the screen's keyframes gave it (layoutColumns). */
struct sPCTrack {
    float base;                     ///< the screen's x
    float set;                      ///< the page's
    bool valid;                     ///< base is known
};

/** A tabbed page of PC options (see the file comment). */
struct cPCStateTabbedMenu : public cFEState {
    enum {
        kScreenRows = 11,           ///< the screen's rows "0" .. "9", "a" (name text "<row>t", list box "<row>b")
        kMaxTabs = 4
    };

    /**
     * @param engine     the UI engine
     * @param stateId    the front end's id of the PS2 state the page replaces (cFECustom::getPrevState returns to its
     *                   parent: the Options list)
     * @param title      the page's title
     * @param logName    the page's name in the host log
     * @param tabs       the tabs' names (@p numTabs of them, at most kMaxTabs)
     */
    cPCStateTabbedMenu(cUIEngine* engine, int stateId, const char* title, const char* logName,
                       const char* const* tabs, int numTabs);

    virtual void onCreateScreen();
    virtual bool onInputBegin(cUIInput* input);
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event);
    virtual int onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int index);
    virtual void onPopupEvent(cUIState* popup, unsigned int event);
    virtual void onPreRender2D();
    virtual void onUpdate();

  protected:
    // ---- the page's rows ----
    /** The number of rows of tab @p tab. */
    virtual int rowCount(int tab) = 0;
    /** Row @p row's name: ASCII, or "@xxxxxxxx" for the game's text with that string id (it follows the language). */
    virtual const char* rowLabel(int tab, int row) = 0;
    /**
     * Row @p row's choices in menu order (up to @p max into @p out; a label in the AddLabel forms) and the current
     * one's index (@p current). @return the count (1: a value that left / right does not change)
     */
    virtual int rowChoices(int tab, int row, sPlatChoice* out, int max, int* current) = 0;
    /** 0 for a slider (stops at its ends); lists wrap around. */
    virtual bool rowWraps(int tab, int row);
    /**
     * 1 to draw the row as a slider (round F2): the game's slider bar, its knob at the current choice's place among
     * the choices (in their order), and the current choice's label beside it. A slider row does not wrap.
     */
    virtual bool rowSlider(int tab, int row);
    /**
     * How far left (the screen's units) the page's value column starts from 11my_rules' (round F2): the names, the
     * dashed line between them and the left value arrow move with it. 0: the screen's own.
     */
    virtual float valueShift();
    /** How far left the value list boxes move (a page can move them apart from the names); 0.5 x valueShift. */
    virtual float valueBoxShift();
    /** 0 greys the row out (it cannot be focused). */
    virtual bool rowActive(int tab, int row);
    /** 1 when the row has a staged change (drawn in the focus bar's orange). */
    virtual bool rowStaged(int tab, int row) = 0;
    /** Stages row @p row = @p to (one of its choices). */
    virtual void changeRow(int tab, int row, const sPlatChoice& to) = 0;
    /** 1 when cross does something on the row (selectRow). */
    virtual bool rowSelectable(int tab, int row);
    /** Cross on a selectable row. */
    virtual void selectRow(int tab, int row);
    /** Row @p row's help line into @p buf (@p size bytes). */
    virtual void rowHelp(int tab, int row, char* buf, int size) = 0;

    // ---- staging ----
    /** 1 when changes are staged. */
    virtual bool pending() = 0;
    /** Applies the staged changes (and writes them). */
    virtual void commit() = 0;
    /** Drops the staged changes. */
    virtual void discard() = 0;
    /** The page is left: submits the game's settings it changed (the back-end interfaces, as the PS2 screens did). */
    virtual void submit() = 0;
    /** After commit: 1 to ask "Keep these settings?" (onKeep follows). */
    virtual bool keepPrompt();
    /** "Keep these settings?" was answered: yes, or no / the time-out. */
    virtual void onKeep(bool keep);
    /** 1 while the page takes every input itself (Controls: a rebinding's capture). */
    virtual bool busy();
    /** Round C5: the page's own question (ask) was answered: yes, or no / back. */
    virtual void onAnswer(bool yes);
    /**
     * Round C6: the state back leaves for (@p misc: the back widget's misc data): by default the front end's previous
     * state of the page's id (cFECustom::getPrevState: the Options list).
     */
    virtual cUIState* backState(int misc);
    /** Round C6: the state forward() leaves for (0: stay). */
    virtual cUIState* forwardState();
    /**
     * Round C6 (the controller page: its live views beside the rows): a narrower row block. @return 1 with the focus
     * bar's left and right x (@p bar, the screen's units) and how far left the right value arrow moves (@p rightArrow,
     * from the screen's place: kArrowSpread right of 11my_rules'); the names, the
     * dashed line, the left arrow and the value boxes then move by valueShift / valueBoxShift as before. 0 (the
     * default): the screen's own (nothing more is touched).
     */
    virtual bool compactRows(float* bar, float* rightArrow);

    // ---- for the pages ----
    /** Refills the visible rows, the help line and the button help (after a change of what the rows show). */
    void refresh();
    /** The tab shown. */
    int tab() const { return mTab; }
    /** The row the menu has focused (the tab's row index). */
    int focusedRow();
    /** The menu's scroll offset: screen row i ("0".."9", "a") shows the tab's row offset() + i (round K3). */
    int offset() const { return mOffset; }
    /** Logs @p fmt in the page's name. */
    void log(const char* fmt, ...);
    /** Round C5: asks the page's own yes / no @p question (the game's popup); onAnswer gets the answer. */
    void ask(const char* question);
    /** Round C5: 1 while a popup of the page is up (ask's, "Apply changes?", "Keep these settings?"). */
    bool asking() const { return mAsking != 0; }
    /**
     * Round FE2 (pc/fe/trackpacks.cpp, whose rows change with its step): counts the current tab's rows again, refills
     * them from the top and focuses row @p row (or the first selectable one after it), as a tab switch does.
     */
    void reopen(int row);
    /**
     * Shows tab @p tab (wrapping) and selects the row it had focused (its first selectable one the first time). Round
     * FE2: protected, so a page can open on another tab than the first.
     */
    void setTab(int tab);
    /**
     * Round FE2: a new object on the page's screen, a copy of the screen's object whose name hashes to @p from (its
     * record: a text, an icon, a vector), named @p name, drawn after the screen's own objects; 0 when there is none.
     */
    cUIThing* makeObject(unsigned int from, const char* name);
    /**
     * Round C6: leaves for forwardState() (a page of its own, e.g. a controller's), as back leaves: with staged changes
     * "Apply changes?" first (yes applies, no drops them; back stays).
     */
    void forward();
    /**
     * Round C6 (pages that draw over their rows with pc/ui): screen row @p i's box in the screen's units (@p box: left,
     * top, right, bottom; across, the focus bar's extent), the x of the dashed line between names and values
     * (@p column) and the row's alpha (its fade, @p alpha). @return 0 when the row is hidden
     */
    bool rowGeometry(int i, float* box, float* column, float* alpha);
    /** Round C6: the button help's line @p k (0 cross, 1 triangle, 2 square): its icon's box (@p box). @return 1 when
     *  it shows */
    bool buttonLine(int k, float* box);
    /** Round C6: sets the help line to @p text (a page's own line where no row is focused). */
    void setHelp(const char* text);

  private:
    cUIMenu* menu();
    /** Makes a slider (the game's bar and knob) for each screen row, hidden until a slider row shows there. */
    void makeSliders();
    /** Moves the value column left by valueShift and places the slider rows' parts; each frame. */
    void layoutColumns();
    /** Fills screen row @p i with the tab's row @p row, or hides it (@p row past the tab's rows). */
    void fillRow(int i, int row);
    /** Fills the visible rows (the tab's rows from the scroll offset). */
    void fill();
    /** Makes the tab strip's objects (the pictures, the names, the highlight). */
    void makeStrip();
    /** Lays the strip out over the menu and slides the highlight; each frame, transitions included. */
    void layoutStrip();
    /** The first row of the current tab the menu can select from row @p from on (wrapping), or 0. */
    int selectableRow(int from);
    /** Applies the staged changes (then "Keep these settings?" when the page asks it). */
    void apply();
    /** Leaves for the Options list, as the PS2 pages' back did (@p misc: the back widget's misc data). */
    void leave(int misc);
    /** Backs out as the menu's back press does (for a back decided in a popup). */
    void back();
    /** The button help: square "Apply changes" while changes are staged, cross "Select" on a selectable row. */
    void showButtons();
    /** Draws the rows with a staged change in the staged colours, and the others back in the rows' colours. */
    void markRows();
    /** Moves row @p row of the current tab @p delta choices (staged), then refills. */
    void change(int row, int delta);
    /** The help line of the focused row. */
    void showHelp();

    const char* mTitle;
    const char* mLogName;
    const char* const* mTabNames;
    int mNumTabs;
    int mTab;
    int mOffset;                    ///< the menu's scroll offset: screen row i shows the tab's row mOffset + i
    int mFocus[kMaxTabs];           ///< each tab's focused row (-1: not shown yet)
    cUIText* mTabText[kMaxTabs];    ///< the strip's tab names
    cUIIcon* mShoulder[2];          ///< the L1 and R1 pictures
    cUIVector* mTabBar;             ///< the active tab's highlight (a copy of the focus bar)
    float mBox[kMaxTabs][2];        ///< each tab's box: left x and width (the screen's units), from the last layout
    float mBarAt[2];                ///< the highlight's box now (x, width)
    float mSlideFrom;               ///< the highlight's x when the slide began (-1: no slide; placed at once)
    float mSlideFromW;              ///< ... and its width
    unsigned long long mSlideStart; ///< the slide's start (HostMonotonicNs)
    int mAsking;                    ///< the popup up: 0 none, 1 "Apply changes?", 2 "Keep these settings?", 3 ask's
    int mLeaveAfter;                ///< leave once the keep popup is answered (back, then "yes" to apply)
    int mForwarding;                ///< round C6: the way out is forwardState(), not backState()
    int mDeferred;                  ///< what a closing popup asked for, done at the next update
    unsigned int mMarked;           ///< the screen rows drawn in the staged colours (bit per screen row)
    unsigned int mLists;            ///< the screen rows whose value left / right changes (bit per screen row)
    bool mArrowsHidden;             ///< the value arrows hidden (the focused row's value does not change)
    cUISlider* mSlider[kScreenRows]; ///< each screen row's slider (round F2; shown on slider rows)
    unsigned int mSliders;          ///< the screen rows showing a slider (bit per screen row)
    sPCTrack mArrowTrack;           ///< the left value arrow's x (layoutColumns)
    sPCTrack mColumnTrack;          ///< the dashed line's between names and values
    sPCTrack mRightTrack;           ///< round C6: the right value arrow's (compactRows)
    sPCTrack mTextTrack[kScreenRows]; ///< each screen row's name's
    sPCTrack mBoxTrack[kScreenRows]; ///< each screen row's value list box's
};

#endif /* PC_OPTIONSMENU_H */
