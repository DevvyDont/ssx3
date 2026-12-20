// pc/controls.cpp: the PC's Controls page (round K2; docs/port/INPUT.md "The Controls page", OPTIONS.md,
// CONTROLS.md 6.6 and 8). Host build only.
//
// The Options list's "Controls" (the PS2's Controller Settings, state 31, whose place it takes) opens this page, the
// PC's tabbed page (pc/optionsmenu.h) with four tabs (round C6):
//   - Controllers (CONTROLS.md 6.6): a line for the keyboard, then one per controller plat/input knows (connected
//     first; pc/controls/devices.h), each with its badge, its name and a status chip (P1 / P2 lime while it drives a
//     player; amber "Same as ..." for the one of a duplicate pair that is not used; Waiting, Not used, Closed, Not
//     connected), and its Player value (controllers: Auto, Player 1, Player 2, Not used, Ignored; the keyboard: Player
//     1, Player 2, Not used), staged as every row. The help line gives its facts. Confirm opens the controller page
//     (pc/controls/devicepage.cpp; with staged changes "Apply changes?" first), the keyboard's line the Keyboard tab;
//     the misc button (Circle) Identifies it. A new duplicate pair shows the notice here (a panel: Square swaps to the
//     other one, Cross keeps it). The badges, names and chips are drawn with pc/ui (pc/controls/ctlui.h) at the rows'
//     places, so they scroll, fade and colour with the rows;
//   - Gamepad: a row per PS2 value with what it does in a race (the game's names, Controller Settings'; round C2: all
//     24, CONTROLS.md 2 and 8; the names follow player 1's controller's layout: Pro), Restore defaults (the PS2
//     buttons). One set of bindings for every gamepad;
//   - Keyboard (round C3, docs/port/CONTROLS.md 4 and 8): Keyboard scheme (Spin layer / Classic: settings.ini
//     keyboard_scheme; a switch stages that scheme's keys), Test keys (a panel of the keys the keyboard reports while
//     they are held: its rollover; the keys reach no one meanwhile; Esc held 1 s, a gamepad's back or a click leaves),
//     a row per PS2 value in the Spin layer's terms, Restore defaults (the scheme's keys);
//   - General: Button prompts (setting button_prompts), Menu back button (round C2: menu_back, Triangle or Circle,
//     shown as the face buttons' icons; the menus read the PS2 layout by position whatever the bindings, CONTROLS.md
//     3), Punch guard (round C4: punch_guard; its windows stay in settings.ini; pc/controls/punchguard.h), Restore
//     defaults (this tab's).
// A binding row's value is the bound key's or gamepad input's icon (round K3: the keyboard atlas's key; on the Gamepad
// tab the family of the Button prompts row as staged, Auto and Keyboard the gamepad used last, else Xbox; PS2 the
// game's own pictures), drawn by the page over the empty value; an input with no icon shows its name. Cross on it asks
// "Press a key" / "Press a button": the next press binds it (host/plat/input.h: the capture holds every input back, so
// the press reaches no one; round C2: a gamepad's d-pad and stick directions bind too); Esc, the row's own input or
// 5 s cancel; the console's key is refused; an input bound to another row swaps with it. Every change is staged;
// square applies them (settings.ini [keys] key_* / [pad] pad_*; controllers.ini's player and the keyboard's). The
// bindings map physical inputs to the game's PS2 buttons, so the game is unchanged; they drive gameplay only (round
// C2: the menus' layout is fixed). Round C6 removed the PS2 screen's Vibration 1P / 2P and Controller 1P / 2P rows:
// each controller's vibration and layout are on its page, and pc/controls/players.cpp sets the game's rows from them
// at each event's start (CONTROLS.md 6.3 rule 8, 6.7).
#define HOST 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "pc_hook.h"
#include "optionsmenu.h"

#include "be/be.h"
#include "be/beinterface.h"
#include "be/beintplayer.h"
#include "render/font.h"
#include "ui/uiengine.h"
#include "ui/uiinput.h"
#include "ui/uilistbox.h"
#include "ui/uiscreen.h"

#include "../host/gfx/prompts.h"
#include "../host/plat/eekernel.h"
#include "../host/plat/hostlog.h"
#include "../host/plat/input.h"
#include "../host/plat/settings.h"
#include "classic.h"
#include "controls/ctlui.h"
#include "controls/devices.h"
#include "ui/ui.h"

void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern int cFEStateOptions_controllerChangedFlag;  // the Options list asks to save when set (Controller Settings')

cUIState* PcNewControls(cUIEngine* engine);

namespace {

/** The front end's id of the PS2's Controller Settings state (cFECustom::getNextState), which this one replaces. */
enum { kStateController = 31 };

/** The seconds a capture waits for a press. */
enum { kCaptureSeconds = 5 };

/**
 * A binding row's icon box (round K3), in the value's text heights (its font's height: 17.4 units on this screen),
 * centred on the value's text box: as tall as the help bar's icons (18 units; the rows' 20-unit pitch and 19-unit focus
 * bar leave no room for more), and up to twice as wide (the wide keys: Tab, Space, Shift; the shoulder icons).
 */
const float kIconHeight = 1.04f;
const float kIconWidth = 2.08f;

/** What a row is. */
enum eKind { kPromptsRow, kGuardRow, kBind, kRestore, kMenuBack, kScheme, kKeyTest, kVibration, kPreset };

/** Round C3: the key test's keys shown at most, and the hold of Esc that leaves it. */
enum { kTestKeys = 24, kScancodeEscape = 41 };      // (an SDL scancode: the USB HID usage)
const unsigned long long kTestLeaveNs = 1000000000ull;

/** Round C6: the tabs. */
enum { kTabControllers, kTabGamepad, kTabKeyboard, kTabGeneral };

/** Round C6: the controllers listed at most (the keyboard's line besides). */
enum { kMaxDevices = 16 };

/**
 * A row: its kind, its argument (the PS2 value for kBind: input.h), its name (ASCII, or "@id" the game's text; on
 * kBind the Default layout's), the Pro layout's name (0: the same) and the help.
 */
struct sRow {
    int kind;
    int arg;
    const char* label;
    const char* pro;
    const char* help;
};

/**
 * The Gamepad tab (round C2: CONTROLS.md 8's Gamepad rows, the mockup's order: the buttons, the d-pad's spins and
 * flips, the left stick's steering, the right stick's presses, then Pause, Reset and the stick buttons). With player
 * 1's controller on Pro the d-pad and left-stick rows read alike (the Pro layout treats them alike).
 */
const sRow kGamepadRows[] = {
    {kBind, 10, "Jump", 0, "PS2 Cross."},
    {kBind, 11, "Boost/Tweak", 0, "PS2 Square."},
    {kBind, 9, "Hand plant", "No function", "PS2 Circle."},
    {kBind, 8, "No function", "Hand plant", "PS2 Triangle."},
    {kBind, 12, "Grab/Punch (left)", 0, "PS2 L1."},
    {kBind, 13, "Grab/Punch (right)", 0, "PS2 R1."},
    {kBind, 14, "Grab board (left)", 0, "PS2 L2."},
    {kBind, 15, "Grab board (right)", 0, "PS2 R2."},
    {kBind, 5, "Spin left", "Turn/spin left", "PS2 d-pad left."},
    {kBind, 4, "Spin right", "Turn/spin right", "PS2 d-pad right."},
    {kBind, 6, "Flip forward", "Crouch/flip forward", "PS2 d-pad up."},
    {kBind, 7, "Flip back", "Brake/flip back", "PS2 d-pad down."},
    {kBind, 20, "Steer left", "Turn/spin left", "PS2 left stick left."},
    {kBind, 21, "Steer right", "Turn/spin right", "PS2 left stick right."},
    {kBind, 22, "Crouch", "Crouch/flip forward", "PS2 left stick up."},
    {kBind, 23, "Brake", "Brake/flip back", "PS2 left stick down."},
    {kBind, 18, "Nose press", 0, "PS2 right stick up."},
    {kBind, 19, "Tail press", 0, "PS2 right stick down."},
    {kBind, 16, "Pivot left", 0, "PS2 right stick left."},
    {kBind, 17, "Pivot right", 0, "PS2 right stick right."},
    {kBind, 1, "Pause", 0, "PS2 Start."},
    {kBind, 0, "Reset", 0, "PS2 Select: back onto the course."},
    {kBind, 2, "Left stick button", 0, "PS2 L3."},
    {kBind, 3, "Right stick button", 0, "PS2 R3."},
    {kRestore, 0, "Restore defaults", 0, "The PS2 buttons."},
};

/** Round C3: the Keyboard tab (CONTROLS.md 8; the mockup's names: the Spin layer's terms). */
const sRow kKeyboardRows[] = {
    {kScheme, 0, "Keyboard scheme", 0, ""},
    {kKeyTest, 0, "Test keys", 0, "Hold keys to see which ones the game gets."},
    {kBind, 10, "Jump", 0, "PS2 Cross."},
    {kBind, 11, "Boost/Tweak", 0, "PS2 Square."},
    {kBind, 9, "Hand plant", "No function", "PS2 Circle."},
    {kBind, 8, "No function", "Hand plant", "PS2 Triangle."},
    {kBind, 12, "Grab/Punch (left)", 0, "PS2 L1."},
    {kBind, 13, "Grab/Punch (right)", 0, "PS2 R1."},
    {kBind, 14, "Grab board (left)", 0, "PS2 L2."},
    {kBind, 15, "Grab board (right)", 0, "PS2 R2."},
    {kBind, 20, "Steer left", "Turn/spin left", "PS2 left stick left."},
    {kBind, 21, "Steer right", "Turn/spin right", "PS2 left stick right."},
    {kBind, 22, "Crouch", "Crouch/flip forward", "PS2 left stick up."},
    {kBind, 23, "Brake", "Brake/flip back", "PS2 left stick down."},
    {kBind, 5, "Spin left", "Turn/spin left", "PS2 d-pad left."},
    {kBind, 4, "Spin right", "Turn/spin right", "PS2 d-pad right."},
    {kBind, 6, "Flip forward", "Crouch/flip forward", "PS2 d-pad up."},
    {kBind, 7, "Flip back", "Brake/flip back", "PS2 d-pad down."},
    {kBind, 18, "Nose press", 0, "PS2 right stick up."},
    {kBind, 19, "Tail press", 0, "PS2 right stick down."},
    {kBind, 16, "Pivot left", 0, "PS2 right stick left."},
    {kBind, 17, "Pivot right", 0, "PS2 right stick right."},
    {kBind, 1, "Pause", 0, "PS2 Start."},
    {kBind, 0, "Reset", 0, "PS2 Select."},
    {kBind, 2, "Left stick button", 0, "PS2 L3."},
    {kBind, 3, "Right stick button", 0, "PS2 R3."},
    {kRestore, 0, "Restore defaults", 0, "The scheme's keys."},
};

/** Round C3: the Spin layer's meaning of the left stick's keys (values 20..23), added to their help lines. */
const char* const kSpinHelp[4] = {"spin left", "spin right", "flip forward", "flip back"};

/** Round C3: keyboard_scheme's choices (ePlatKeyScheme order) and their help lines. */
const struct {
    const char* value;
    const char* label;
    const char* help;
} kSchemes[] = {{"spin", "Spin layer", "Space to landing: W A S D spin and flip."},
                {"classic", "Classic", "The first PC keys. No layer."}};

/** Round C6: the General tab (CONTROLS.md 8; the approved mockup's words). */
const sRow kGeneralRows[] = {
    {kPromptsRow, 0, "Button prompts", 0, "The button pictures. Auto: by the controller used last."},
    {kMenuBack, 0, "Menu back button", 0, "Back in the menus."},
    {kGuardRow, 0, "Punch guard", 0, 0},
    {kRestore, 0, "Restore defaults", 0, "The defaults of this tab."},
};

/** Round C6: the General tab with classic = 1: also the PS2 screen's rows, with its own texts (the game's options:
 *  cBENewPlayerInterface's vibration flag and controller mapping per player, as Controller Settings sets them). */
const sRow kGeneralClassicRows[] = {
    {kPromptsRow, 0, "Button prompts", 0, "The button pictures. Auto: by the controller used last."},
    {kMenuBack, 0, "Menu back button", 0, "Back in the menus."},
    {kGuardRow, 0, "Punch guard", 0, 0},
    {kVibration, 0, "@024dbae0", 0, "Player 1's controller vibration."},
    {kVibration, 1, "@024dbaf0", 0, "Player 2's controller vibration."},
    {kPreset, 0, "@0b3cfb00", 0, "Player 1's button layout."},
    {kPreset, 1, "@0b3cfb10", 0, "Player 2's button layout."},
    {kRestore, 0, "Restore defaults", 0, "The defaults of this tab."},
};

/** A tab: its rows (the Controllers tab: none, its lines are the controllers), and its binding family. */
struct sTab {
    const sRow* rows;
    int count;
    int family;
};

const sTab kTabDefs[] = {
    {0, 0, kPlatBindPad},
    {kGamepadRows, (int)(sizeof kGamepadRows / sizeof kGamepadRows[0]), kPlatBindPad},
    {kKeyboardRows, (int)(sizeof kKeyboardRows / sizeof kKeyboardRows[0]), kPlatBindKeys},
    {kGeneralRows, (int)(sizeof kGeneralRows / sizeof kGeneralRows[0]), kPlatBindPad},
};
const char* const kTabNames[] = {"Controllers", "Gamepad", "Keyboard", "General"};
enum { kTabCount = sizeof kTabDefs / sizeof kTabDefs[0] };
const sTab kGeneralClassic = {kGeneralClassicRows, (int)(sizeof kGeneralClassicRows / sizeof kGeneralClassicRows[0]),
                              kPlatBindPad};

/** Tab @p tab's rows (round C6: the General tab's with the PS2 screen's rows while classic = 1). */
static const sTab& TabDef(int tab)
{
    return tab == kTabGeneral && PcClassic() ? kGeneralClassic : kTabDefs[tab];
}

/** button_prompts' choices (SETTINGS.md), with the device whose names the Gamepad tab shows for each. */
const struct {
    const char* value;
    const char* label;
    int device;
} kPrompts[] = {{"auto", "Auto", kPlatDeviceNone}, {"xbox", "Xbox", kPlatDeviceXbox},
                {"ps4", "PS4", kPlatDevicePS4},    {"ps5", "PS5", kPlatDevicePS5},
                {"switch", "Switch", kPlatDeviceSwitch}, {"keyboard", "Keyboard", kPlatDeviceNone},
                {"ps2", "PS2", kPlatDevicePS3}};
enum { kNumPrompts = sizeof kPrompts / sizeof kPrompts[0] };

/** Round C6: a controller's Player choices (controllers.ini's names) and the keyboard's (-1: not used). */
const char* const kPlayerValue[] = {"auto", "1", "2", "unused", "ignored"};
const char* const kPlayerLabel[] = {"Auto", "Player 1", "Player 2", "Not used", "Ignored"};
const int kKeyboardValue[] = {0, 1, -1};
const char* const kKeyboardLabel[] = {"Player 1", "Player 2", "Not used"};

/** The duplicate notice's colours (the mockup's toast: #2d5679, #1c3a55, #f3efe9). */
const unsigned int kNoticeFill = 0xFF79562Du, kNoticeEdge = 0xFF553A1Cu, kNoticeInk = 0xFFE9EFF3u;

/** The player interface (back-end interface 1). */
cBENewPlayerInterface* Players()
{
    return (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
}

/** The PS2 values a family binds (the pad: not the d-pad or the sticks). */
bool Binds(int family, int value)
{
    return PlatInputBindKey(family, value) != 0;
}

/** Screen row @p i's object with @p suffix ("": the row, "b": its value), as pc/optionsmenu.cpp names them, or 0. */
cUIThing* RowObject(cUIScreen* screen, int i, const char* suffix)
{
    char name[8];
    snprintf(name, sizeof name, "%c%s", i < 10 ? '0' + i : 'a' + i - 10, suffix);
    return screen ? screen->getObjectByHashName(GetHashValue32(name)) : 0;
}

/** @p text cut to @p width at @p size (an ellipsis at its end) into @p out. */
void Fit(const char* text, float size, float width, char* out, int n)
{
    snprintf(out, n, "%s", text);
    int len = (int)strlen(out);
    if (PcUiTextWidth(size, out) <= width)
        return;
    while (len > 1) {
        out[--len] = 0;
        char buf[96];
        snprintf(buf, sizeof buf, "%s...", out);
        if (PcUiTextWidth(size, buf) <= width) {
            snprintf(out, n, "%s", buf);
            return;
        }
    }
}

} // namespace

/** The Controls page. Its id is Controller Settings' (31), so its way back is the Options list. */
struct cPCStateControls : public cPCStateTabbedMenu {
    cPCStateControls(cUIEngine* engine, int startTab, const char* startId)
        : cPCStateTabbedMenu(engine, kStateController, "Controls", "controls", kTabNames, kTabCount), mNumStaged(0),
          mCapturing(0), mCaptureRow(0), mCaptureStart(0), mIconFamily(-1), mIconDevice(-1), mTesting(0),
          mTestCount(0), mEscSince(0), mNumDevs(0), mNumDevStaged(0), mKeyboardStaged(-2), mKeyboardPlayer(0),
          mNotice(0), mStartTab(startTab), mDevSignature(0), mFocusPending(-1), mFocusTries(0)
    {
        mSwapId[0] = mOpenId[0] = 0;
        mVibration[0] = mVibration[1] = mPreset[0] = mPreset[1] = -1;
        snprintf(mStartId, sizeof mStartId, "%s", startId ? startId : "");
        loadDevices();
    }

    virtual void onCreateScreen();
    virtual bool onInputBegin(cUIInput* input);
    virtual void onUpdate();
    virtual void onPreRender2D();
    virtual void onRender2D();

  protected:
    virtual int rowCount(int tab) { return tab == kTabControllers ? 1 + mNumDevs : TabDef(tab).count; }
    virtual const char* rowLabel(int tab, int row);
    virtual int rowChoices(int tab, int row, sPlatChoice* out, int max, int* current);
    virtual bool rowStaged(int tab, int row);
    virtual void changeRow(int tab, int row, const sPlatChoice& to);
    virtual bool rowSelectable(int tab, int row);
    virtual void selectRow(int tab, int row);
    virtual void rowHelp(int tab, int row, char* buf, int size);
    virtual bool pending()
    {
        return mNumStaged > 0 || mNumDevStaged > 0 || mKeyboardStaged != -2 || mVibration[0] >= 0
               || mVibration[1] >= 0 || mPreset[0] >= 0 || mPreset[1] >= 0;
    }
    virtual void commit();
    virtual void discard();
    virtual void submit() { Players()->submit(); }
    virtual bool busy() { return mCapturing != 0 || mTesting != 0 || mNotice != 0; }
    virtual cUIState* forwardState()
    {
        return !strcmp(mOpenId, "keyboard") ? PcNewKeyboardPage(mpEngine) : PcNewDevicePage(mpEngine, mOpenId);
    }

  private:
    enum { kMaxStaged = 48, kKeyMax = 24, kValueMax = 48 };
    /** Setting @p key: its staged value, else the setting's. */
    const char* get(const char* key);
    /** Stages @p key = @p value (a value equal to the setting's drops the key's staged change). */
    void stage(const char* key, const char* value);
    /** Row @p row of tab @p tab (0 on the Controllers tab, whose lines are the controllers). */
    const sRow* rowAt(int tab, int row) { return tab == kTabControllers ? 0 : &TabDef(tab).rows[row]; }
    /** Player 1's layout (0 Default, 1 Pro): its controller's, else the game's row (the Gamepad tab's names). */
    int layout();
    /** The device whose names the Gamepad tab shows: the prompts' family, else the gamepad used last, else Xbox. */
    int padDevice();
    /** Binds row @p row of tab @p tab to @p binding (a capture's SDL name), swapping with a row that had it. */
    void bind(int tab, int row, const char* binding);
    /** Restore defaults on tab @p tab (staged). */
    void restore(int tab);
    /** The icon family of tab @p tab's binding rows (eGfxPromptFamily), and in @p device the device whose labels they
     *  show: the keyboard's keys, or padDevice()'s family. */
    int iconFamily(int tab, int* device);
    /** 1 when row @p row of tab @p tab shows its binding's icon (@p family, @p device, @p input for
     *  GfxPromptDrawInput) in place of its name: a binding row, not capturing, its input with an icon. */
    bool rowIcon(int tab, int row, int* family, int* device, int* input);
    /** Round C3: the keyboard scheme as staged (ePlatKeyScheme). */
    int scheme();
    /** Round C3: the key test starts (the keys reach no one) or ends (@p why for the log). */
    void beginTest();
    void endTest(const char* why);
    /** Round C3: the key test's panel (pc/ui over the page: the keys held, their count, the way out). */
    void drawTest();
    // ---- round C6: the Controllers tab ----
    /** The controllers plat/input lists (and each one's Player setting) into mDevs. @return 1 when the list changed */
    bool loadDevices();
    /** Controller line @p row's (1..) staged Player (ePcDevPlayer), else its setting's. */
    int devPlayer(int row);
    /** The keyboard's player as staged (-1 not used). */
    int keyboardPlayer() { return mKeyboardStaged != -2 ? mKeyboardStaged : mKeyboardPlayer; }
    /** Classic's rows: player @p p's game row (kVibration: 1 on, 0 off; kPreset: 0 Default, 1 Pro), as saved in the
     *  game's options, and as staged. */
    int savedGameRow(int kind, int p)
    {
        return kind == kVibration ? Players()->getUseDualShock(p) != 0 : Players()->getControllerMapping(p) != 0;
    }
    int gameRow(int kind, int p)
    {
        const int staged = (kind == kVibration ? mVibration : mPreset)[p];
        return staged >= 0 ? staged : savedGameRow(kind, p);
    }
    /** Line @p row's status chip text and look (ePcCtlChip). */
    void chip(int row, char* text, int size, int* look);
    /** The lines' badges, names and chips; the Identify line; the duplicate notice. */
    void drawControllers();
    void drawNotice();
    /** The duplicate notice's answer: @p swap reads the other one of the pair from now on. */
    void answerNotice(bool swap);
    /** Identify on line @p row (a controller's). */
    void identify(int row);

    struct {
        char key[kKeyMax];
        char value[kValueMax];
    } mStaged[kMaxStaged];
    int mNumStaged;
    int mCapturing;                 ///< a capture runs for row mCaptureRow of the shown tab
    int mCaptureRow;
    unsigned long long mCaptureStart;   ///< HostMonotonicNs at its start
    int mIconFamily;                ///< the icon family and device the rows were filled for (-1: not yet)
    int mIconDevice;
    int mTesting;                   ///< round C3: the key test runs
    int mTestKeys[kTestKeys];       ///< the keys held (SDL scancodes), in the order they went down
    int mTestCount;
    unsigned long long mEscSince;   ///< HostMonotonicNs when Esc went down in the test (0: up)
    sPlatController mDevs[kMaxDevices];     ///< round C6: the controllers listed (line 1 + i)
    int mDevSetting[kMaxDevices];   ///< ... each one's Player setting (ePcDevPlayer)
    int mNumDevs;
    struct {
        char id[kPcDevIdMax];
        int player;
    } mDevStaged[kMaxDevices];      ///< round C6: staged Player values, by controller
    int mNumDevStaged;
    int mKeyboardStaged;            ///< the keyboard's staged player (-1 not used, 0, 1; -2: none staged)
    int mVibration[2], mPreset[2];  ///< classic: the game's rows staged per player (vibration 1 / 0, layout 0 / 1),
                                    ///< -1: none
    int mKeyboardPlayer;            ///< ... as set
    int mNotice;                    ///< the duplicate notice shows
    char mNoticeText[200];
    char mSwapId[kPcDevIdMax];      ///< ... its used controller (Swap: the other one)
    char mOpenId[kPcDevIdMax];      ///< the controller whose page Confirm opens
    int mStartTab;                  ///< the tab and the controller to show first (PcNewControlsAt)
    char mStartId[kPcDevIdMax];
    unsigned int mDevSignature;     ///< what the lines show (a change refills them)
    int mFocusPending;              ///< the line to focus once the screen runs (-1: none), and the tries so far
    int mFocusTries;
};

const char* cPCStateControls::get(const char* key)
{
    for (int i = 0; i < mNumStaged; i++)
        if (!strcmp(mStaged[i].key, key))
            return mStaged[i].value;
    return PlatSetting(key);
}

void cPCStateControls::stage(const char* key, const char* value)
{
    int i = 0;
    while (i < mNumStaged && strcmp(mStaged[i].key, key))
        i++;
    if (!strcasecmp(PlatSetting(key), value)) {
        if (i < mNumStaged)
            mStaged[i] = mStaged[--mNumStaged];
        return;
    }
    if (i == mNumStaged && mNumStaged == kMaxStaged)
        return;
    if (i == mNumStaged)
        mNumStaged++;
    snprintf(mStaged[i].key, sizeof mStaged[i].key, "%s", key);
    snprintf(mStaged[i].value, sizeof mStaged[i].value, "%s", value);
}

int cPCStateControls::layout()
{
    char id[kPcDevIdMax], v[16];
    if (!PcClassic() && PlatInputPlayerController(0, id, sizeof id) && PlatInputControllerGet(id, "layout", v, sizeof v))
        return !strcmp(v, "pro");
    return Players()->getControllerMapping(0) != 0;
}

int cPCStateControls::padDevice()
{
    const char* v = get("button_prompts");
    for (int i = 0; i < kNumPrompts; i++)
        if (!strcmp(v, kPrompts[i].value) && kPrompts[i].device != kPlatDeviceNone)
            return kPrompts[i].device;
    int device = PlatInputPadDevice();
    return device != kPlatDeviceNone ? device : kPlatDeviceXbox;
}

bool cPCStateControls::loadDevices()
{
    sPlatController list[kMaxDevices];
    int n = PlatInputControllers(list, kMaxDevices);
    unsigned int sig = 2166136261u;             // FNV-1a over what the lines show
    for (int i = 0; i < n; i++) {
        char v[16];
        int setting = 0;
        if (PlatInputControllerGet(list[i].id, "player", v, sizeof v))
            for (int k = 0; k < 5; k++)
                if (!strcmp(v, kPlayerValue[k]))
                    setting = k;
        mDevs[i] = list[i];
        mDevSetting[i] = setting;
        const unsigned char* p = (const unsigned char*)list[i].id;
        for (; *p; p++)
            sig = (sig ^ *p) * 16777619u;
        const int facts[6] = {list[i].player, list[i].connected, list[i].open, list[i].twinUsed, setting,
                              list[i].twin[0]};
        for (int k = 0; k < 6; k++)
            sig = (sig ^ (unsigned int)(facts[k] + 7)) * 16777619u;
    }
    mKeyboardPlayer = PlatInputKeyboardPlayer();
    sig = (sig ^ (unsigned int)(mKeyboardPlayer + 7 + 16 * n)) * 16777619u;
    bool changed = sig != mDevSignature || n != mNumDevs;
    mNumDevs = n;
    mDevSignature = sig;
    return changed;
}

int cPCStateControls::devPlayer(int row)
{
    const sPlatController& d = mDevs[row - 1];
    for (int i = 0; i < mNumDevStaged; i++)
        if (!strcmp(mDevStaged[i].id, d.id))
            return mDevStaged[i].player;
    return mDevSetting[row - 1];
}

void cPCStateControls::chip(int row, char* text, int size, int* look)
{
    if (row == 0) {                             // the keyboard
        *look = mKeyboardPlayer < 0 ? kPcCtlChipOff : kPcCtlChipActive;
        snprintf(text, size, "%s", mKeyboardPlayer < 0 ? "Off" : mKeyboardPlayer ? "P2" : "P1");
        return;
    }
    const sPlatController& d = mDevs[row - 1];
    const int setting = mDevSetting[row - 1];
    if (d.twinUsed) {                           // the closed one of a pair: its twin is used
        const char* twin = "another";
        for (int i = 0; i < mNumDevs; i++)
            if (!strcmp(mDevs[i].id, d.twin))
                twin = mDevs[i].name;
        char shortName[24];
        snprintf(shortName, sizeof shortName, "%s", twin);
        if (strlen(twin) > 18)
            snprintf(shortName + 15, sizeof shortName - 15, "...");
        snprintf(text, size, "Same as %s", shortName);
        *look = kPcCtlChipDuplicate;
    } else if (setting == 4) {
        snprintf(text, size, "Closed");
        *look = kPcCtlChipOff;
    } else if (!d.connected) {
        snprintf(text, size, "Not connected");
        *look = kPcCtlChipOff;
    } else if (d.player >= 0) {
        snprintf(text, size, "P%d", d.player + 1);
        *look = kPcCtlChipActive;
    } else {
        snprintf(text, size, "%s", setting == 3 ? "Not used" : "Waiting");
        *look = kPcCtlChipWaiting;
    }
}

const char* cPCStateControls::rowLabel(int tab, int row)
{
    if (tab == kTabControllers)
        return "";                              // (the badge and the name: drawControllers)
    const sRow& r = TabDef(tab).rows[row];
    return r.pro && layout() ? r.pro : r.label;
}

int cPCStateControls::rowChoices(int tab, int row, sPlatChoice* out, int max, int* current)
{
    int n = 0;
    *current = 0;
    if (max < 7)
        return 0;
    if (tab == kTabControllers) {               // round C6: the Player value
        if (row == 0) {
            for (; n < 3; n++) {
                snprintf(out[n].value, sizeof out[n].value, "%d", kKeyboardValue[n]);
                snprintf(out[n].label, sizeof out[n].label, "%s", kKeyboardLabel[n]);
                if (kKeyboardValue[n] == keyboardPlayer())
                    *current = n;
            }
            return n;
        }
        for (; n < 5; n++) {
            snprintf(out[n].value, sizeof out[n].value, "%d", n);
            snprintf(out[n].label, sizeof out[n].label, "%s", kPlayerLabel[n]);
        }
        *current = devPlayer(row);
        return n;
    }
    const sRow& r = TabDef(tab).rows[row];
    switch (r.kind) {
    case kPromptsRow: {
        const char* v = get("button_prompts");
        for (; n < kNumPrompts; n++) {
            snprintf(out[n].value, sizeof out[n].value, "%s", kPrompts[n].value);
            snprintf(out[n].label, sizeof out[n].label, "%s", kPrompts[n].label);
            if (!strcmp(v, kPrompts[n].value))
                *current = n;
        }
        return n;
    }
    case kVibration:                    // round C6, classic: the game's rows (On / Off, Default / Pro: its texts)
    case kPreset: {
        const char* const labels[2][2] = {{"On", "Off"}, {"@098d2854", "@0896beef"}};
        const int values[2][2] = {{1, 0}, {0, 1}};
        const int k = r.kind == kPreset, now = gameRow(r.kind, r.arg);
        for (; n < 2; n++) {
            snprintf(out[n].value, sizeof out[n].value, "%d", values[k][n]);
            snprintf(out[n].label, sizeof out[n].label, "%s", labels[k][n]);
            if (values[k][n] == now)
                *current = n;
        }
        return n;
    }
    case kGuardRow: {
        const char* const labels[2] = {"Off", "On"};
        for (; n < 2; n++) {
            snprintf(out[n].value, sizeof out[n].value, "%d", n);
            snprintf(out[n].label, sizeof out[n].label, "%s", labels[n]);
        }
        *current = !strcmp(get("punch_guard"), "1");
        return n;
    }
    case kMenuBack: {                   // round C2: the face buttons' icons (rowIcon), their names without
        const char* v = get("menu_back");
        static const char* const kValue[2] = {"triangle", "circle"};
        static const char* const kPad[2] = {"y", "b"};     // north, east (by position)
        for (; n < 2; n++) {
            int family, device, input;
            snprintf(out[n].value, sizeof out[n].value, "%s", kValue[n]);
            if (rowIcon(tab, row, &family, &device, &input))
                out[n].label[0] = 0;
            else
                PlatInputBindName(kPlatBindPad, kPad[n], padDevice(), out[n].label, sizeof out[n].label);
            if (!strcmp(v, kValue[n]))
                *current = n;
        }
        return n;
    }
    case kScheme:
        for (; n < 2; n++) {
            snprintf(out[n].value, sizeof out[n].value, "%s", kSchemes[n].value);
            snprintf(out[n].label, sizeof out[n].label, "%s", kSchemes[n].label);
        }
        *current = scheme();
        return n;
    case kBind: {
        const char* key = PlatInputBindKey(TabDef(tab).family, r.arg);
        snprintf(out[0].value, sizeof out[0].value, "%s", key ? get(key) : "");
        int family, device, input;
        if (mCapturing && row == mCaptureRow)
            snprintf(out[0].label, sizeof out[0].label, "%s",
                     TabDef(tab).family == kPlatBindKeys ? "Press a key" : "Press a button");
        else if (rowIcon(tab, row, &family, &device, &input))
            out[0].label[0] = 0;        // round K3: the value is the icon onRender2D draws there
        else
            PlatInputBindName(TabDef(tab).family, out[0].value, padDevice(), out[0].label, sizeof out[0].label);
        return 1;
    }
    default:
        out[0].value[0] = out[0].label[0] = 0;
        return 1;
    }
}

bool cPCStateControls::rowStaged(int tab, int row)
{
    if (tab == kTabControllers) {
        if (row == 0)
            return mKeyboardStaged != -2;
        for (int i = 0; i < mNumDevStaged; i++)
            if (!strcmp(mDevStaged[i].id, mDevs[row - 1].id))
                return true;
        return false;
    }
    const sRow& r = TabDef(tab).rows[row];
    if (r.kind == kVibration || r.kind == kPreset)
        return (r.kind == kVibration ? mVibration : mPreset)[r.arg] >= 0;
    const char* key = r.kind == kPromptsRow ? "button_prompts" : r.kind == kGuardRow ? "punch_guard"
                      : r.kind == kMenuBack ? "menu_back" : r.kind == kScheme ? "keyboard_scheme"
                      : r.kind == kBind ? PlatInputBindKey(TabDef(tab).family, r.arg) : 0;
    for (int i = 0; key && i < mNumStaged; i++)
        if (!strcmp(mStaged[i].key, key))
            return true;
    return false;
}

void cPCStateControls::changeRow(int tab, int row, const sPlatChoice& to)
{
    if (tab == kTabControllers) {               // round C6: a Player value (staged by controller)
        int v = atoi(to.value);
        if (row == 0) {
            mKeyboardStaged = v == mKeyboardPlayer ? -2 : v;
            return;
        }
        const sPlatController& d = mDevs[row - 1];
        int i = 0;
        while (i < mNumDevStaged && strcmp(mDevStaged[i].id, d.id))
            i++;
        if (v == mDevSetting[row - 1]) {
            if (i < mNumDevStaged)
                mDevStaged[i] = mDevStaged[--mNumDevStaged];
            return;
        }
        if (i == mNumDevStaged && mNumDevStaged == kMaxDevices)
            return;
        if (i == mNumDevStaged)
            mNumDevStaged++;
        snprintf(mDevStaged[i].id, sizeof mDevStaged[i].id, "%s", d.id);
        mDevStaged[i].player = v;
        return;
    }
    const sRow& r = TabDef(tab).rows[row];
    if (r.kind == kPromptsRow) {
        stage("button_prompts", to.value);
    } else if (r.kind == kGuardRow) {
        stage("punch_guard", to.value);
    } else if (r.kind == kMenuBack) {
        stage("menu_back", to.value);
    } else if (r.kind == kVibration || r.kind == kPreset) {    // round C6, classic: the game's rows
        const int v = atoi(to.value);
        (r.kind == kVibration ? mVibration : mPreset)[r.arg] = v == savedGameRow(r.kind, r.arg) ? -1 : v;
    } else if (r.kind == kScheme) {         // round C3: a scheme brings its keys (staged)
        const int s = !strcmp(to.value, "classic") ? kPlatKeysClassic : kPlatKeysSpin;
        stage("keyboard_scheme", to.value);
        for (int k = 0; k < kPlatInputValues; k++)
            stage(PlatInputBindKey(kPlatBindKeys, k), PlatInputKeySchemeDefault(s, k));
        log("keyboard scheme %s, its keys (staged)", to.value);
    }
}

bool cPCStateControls::rowSelectable(int tab, int row)
{
    if (tab == kTabControllers)
        return true;                            // the controller page, or the keyboard's
    int kind = TabDef(tab).rows[row].kind;
    return kind == kBind || kind == kRestore || kind == kKeyTest;
}

void cPCStateControls::selectRow(int tab, int row)
{
    if (tab == kTabControllers) {
        if (row == 0) {                         // the keyboard's page (its player and layout)
            snprintf(mOpenId, sizeof mOpenId, "keyboard");
            log("opening the keyboard's page");
            forward();
            return;
        }
        snprintf(mOpenId, sizeof mOpenId, "%s", mDevs[row - 1].id);
        log("opening the controller page of %s", mDevs[row - 1].name);
        forward();
        return;
    }
    const sRow& r = TabDef(tab).rows[row];
    if (r.kind == kRestore) {
        restore(tab);
        return;
    }
    if (r.kind == kKeyTest) {
        beginTest();
        return;
    }
    if (r.kind != kBind)
        return;
    mCapturing = 1;
    mCaptureRow = row;
    mCaptureStart = HostMonotonicNs();
    PlatInputCaptureBegin(TabDef(tab).family);
    log("rebinding %s", r.label);
}

void cPCStateControls::rowHelp(int tab, int row, char* buf, int size)
{
    if (tab == kTabControllers) {               // round C6: the facts only
        if (row == 0) {
            int p = keyboardPlayer();
            snprintf(buf, size, "Keyboard. %s", p < 0 ? "Not used." : p ? "Merged into Player 2." : "Merged into Player 1.");
            return;
        }
        const sPlatController& d = mDevs[row - 1];
        char look[64];
        int kind;
        chip(row, look, sizeof look, &kind);
        if (d.twinUsed) {
            snprintf(buf, size, "The same controller as %s. Not used.", look + 8);
            return;
        }
        if (!d.connected) {
            snprintf(buf, size, "Not connected.");
            return;
        }
        const char* conn = d.isVirtual ? "Virtual" : d.wireless > 0 ? "Wireless" : d.wireless == 0 ? "USB" : 0;
        int n = snprintf(buf, size, "%s", d.player == 0 ? "Player 1. " : d.player == 1 ? "Player 2. " : "");
        if (conn && d.backend[0])
            snprintf(buf + n, size - n, "%s, %s.", conn, d.backend);
        else if (conn || d.backend[0])
            snprintf(buf + n, size - n, "%s.", conn ? conn : d.backend);
        return;
    }
    const sRow& r = TabDef(tab).rows[row];
    if (mCapturing && row == mCaptureRow)
        snprintf(buf, size, TabDef(tab).family == kPlatBindKeys
                                ? "Press a key for %s. Esc cancels."
                                : "Press a button or move a stick for %s. Esc or 5 seconds cancel.",
                 rowLabel(tab, row));
    else if (r.kind == kGuardRow)       // the approved mockup's words (CONTROLS.md 8, the General tab)
        snprintf(buf, size, "%s", !strcmp(get("punch_guard"), "1")
                                      ? "No punch right after a rail, a jump or a landing, or carried into the air."
                                      : "Punches as on the PS2.");
    else if (mTesting && r.kind == kKeyTest)
        snprintf(buf, size, "Hold Esc to leave.");
    else if (r.kind == kScheme)
        snprintf(buf, size, "%s", kSchemes[scheme()].help);
    else if (r.kind == kBind && TabDef(tab).family == kPlatBindKeys && r.arg >= 20 && scheme() == kPlatKeysSpin)
        snprintf(buf, size, "%s Spin layer: %s.", r.help, kSpinHelp[r.arg - 20]);
    else
        snprintf(buf, size, "%s", r.help);
}

int cPCStateControls::scheme()
{
    return !strcmp(get("keyboard_scheme"), "classic") ? kPlatKeysClassic : kPlatKeysSpin;
}

void cPCStateControls::bind(int tab, int row, const char* binding)
{
    int family = TabDef(tab).family, value = TabDef(tab).rows[row].arg;
    const char* key = PlatInputBindKey(family, value);
    char old[kValueMax];
    if (!key)
        return;
    snprintf(old, sizeof old, "%s", get(key));
    if (!strcasecmp(old, binding)) {
        log("%s stays %s", key, old);
        return;
    }
    for (int v = 0; v < kPlatInputValues; v++) {        // the row that had it gets this one's
        const char* other = PlatInputBindKey(family, v);
        if (v != value && other && Binds(family, v) && !strcasecmp(get(other), binding)) {
            log("%s = %s (swapped)", other, old);
            stage(other, old);
        }
    }
    log("%s = %s (staged)", key, binding);
    stage(key, binding);
}

void cPCStateControls::restore(int tab)
{
    if (tab == kTabGeneral) {                   // round C6: this tab's
        stage("button_prompts", PlatSettingDefault("button_prompts"));
        stage("menu_back", PlatSettingDefault("menu_back"));     // round C2
        stage("punch_guard", PlatSettingDefault("punch_guard"));
        for (int p = 0; PcClassic() && p < 2; p++) {    // classic: as the PS2 screen's defaults (On, Default)
            mVibration[p] = savedGameRow(kVibration, p) == 1 ? -1 : 1;
            mPreset[p] = savedGameRow(kPreset, p) == 0 ? -1 : 0;
        }
        log("defaults staged (%s)", kTabNames[tab]);
        return;
    }
    int family = TabDef(tab).family;
    for (int v = 0; v < kPlatInputValues; v++)          // round C3: the keys of the scheme as staged
        if (Binds(family, v))
            stage(PlatInputBindKey(family, v), family == kPlatBindKeys ? PlatInputKeySchemeDefault(scheme(), v)
                                                                       : PlatInputBindDefault(family, v));
    log("defaults staged (%s)", kTabNames[tab]);
}

void cPCStateControls::commit()
{
    for (int i = 0; i < mNumStaged; i++)
        PlatSettingSet(mStaged[i].key, mStaged[i].value);
    mNumStaged = 0;
    for (int i = 0; i < mNumDevStaged; i++)     // round C6: the controllers' players (controllers.ini)
        if (!PlatInputControllerSet(mDevStaged[i].id, "player", kPlayerValue[mDevStaged[i].player]))
            log("player of %s refused", mDevStaged[i].id);
    mNumDevStaged = 0;
    if (mKeyboardStaged != -2)
        PlatInputSetKeyboardPlayer(mKeyboardStaged);
    mKeyboardStaged = -2;
    cBENewPlayerInterface* players = Players();
    for (int p = 0; p < 2; p++) {               // round C6, classic: the game's rows, as Controller Settings sets them
        char id[112];
        if (mVibration[p] >= 0) {
            players->setUseDualShock(p, mVibration[p] != 0);
            cFEStateOptions_controllerChangedFlag = 1;
            if (mVibration[p] && PlatInputPlayerController(p, id, sizeof id))
                PlatInputControllerBuzz(id, 100);       // switched on: that player's pad buzzes
        }
        if (mPreset[p] >= 0) {
            players->setControllerMapping(p, mPreset[p]);
            cFEStateOptions_controllerChangedFlag = 1;
        }
        mVibration[p] = mPreset[p] = -1;
    }
    loadDevices();
}

void cPCStateControls::discard()
{
    if (mCapturing) {
        PlatInputCaptureEnd();
        mCapturing = 0;
    }
    if (mTesting)
        endTest("the page closes");
    mNumStaged = 0;
    mNumDevStaged = 0;
    mKeyboardStaged = -2;
    mVibration[0] = mVibration[1] = mPreset[0] = mPreset[1] = -1;
}

/** Round C6: opens on the tab and the controller asked for (PcNewControlsAt: back from a controller page). */
void cPCStateControls::onCreateScreen()
{
    cPCStateTabbedMenu::onCreateScreen();
    if (mStartTab > 0 && mStartTab < kTabCount)
        setTab(mStartTab);
    else if (mStartId[0]) {
        int row = !strcmp(mStartId, "keyboard") ? 0 : -1;
        for (int i = 0; i < mNumDevs && row < 0; i++)
            if (!strcmp(mDevs[i].id, mStartId))
                row = 1 + i;
        mFocusPending = row > 0 ? row : -1;     // (after the screen's intro has set its first row: onUpdate)
    }
}

void cPCStateControls::identify(int row)
{
    if (row < 1 || row > mNumDevs)
        return;
    PlatInputControllerIdentify(mDevs[row - 1].id);
    if (mpEngine->mpSound)
        mpEngine->mpSound->playSound(cUISoundInterface::kMenuSelect);
    log("identify %s", mDevs[row - 1].name);
}

void cPCStateControls::answerNotice(bool swap)
{
    mNotice = 0;
    if (swap && mSwapId[0] && PlatInputControllerSwap(mSwapId))
        log("the duplicate pair swapped");
    else
        log("the duplicate notice: kept");
    if (mpEngine->mpSound)
        mpEngine->mpSound->playSound(swap ? cUISoundInterface::kMenuSelect : cUISoundInterface::kMenuCancel);
    refresh();
}

void cPCStateControls::beginTest()
{
    mTesting = 1;
    mTestCount = 0;
    mEscSince = 0;
    PlatInputKeyTest(1);
    PcUiReset();
    if (mpEngine->mpSound)
        mpEngine->mpSound->playSound(cUISoundInterface::kMenuSelect);
    log("key test");
    refresh();
}

void cPCStateControls::endTest(const char* why)
{
    mTesting = 0;
    PlatInputKeyTest(0);                // (keys still down stay idle until released)
    if (mpEngine->mpSound)
        mpEngine->mpSound->playSound(cUISoundInterface::kMenuCancel);
    log("key test ends: %s", why);
    refresh();
}

/**
 * Round C3: while the key test runs, a gamepad's back leaves it (the keys reach no one); nothing else acts. Round C6:
 * the duplicate notice takes Square (Swap) and Cross or back (OK); on the Controllers tab the misc button (Circle)
 * identifies the focused controller.
 */
bool cPCStateControls::onInputBegin(cUIInput* input)
{
    if (mTesting) {
        if (input->isPrevious())
            endTest("back");
        return true;
    }
    if (mNotice) {
        if (input->isOption())
            answerNotice(true);
        else if (input->isNext() || input->isPrevious())
            answerNotice(false);
        return true;
    }
    if (tab() == kTabControllers && input->isMisc() && !busy() && !asking()) {
        identify(focusedRow());
        return true;
    }
    return cPCStateTabbedMenu::onInputBegin(input);
}

/**
 * The capture (a press binds, a cancel or the time-out does not) and the key test's keys. Round C6: the controllers'
 * lines follow plat/input (a controller connected, a player taken); a new duplicate pair's notice.
 */
void cPCStateControls::onUpdate()
{
    cPCStateTabbedMenu::onUpdate();
    if (mFocusPending >= 0 && tab() == kTabControllers) {
        if (focusedRow() != mFocusPending)
            reopen(mFocusPending);
        if (focusedRow() == mFocusPending || ++mFocusTries > 30)
            mFocusPending = -1;
    }
    if (!asking() && loadDevices()) {
        int row = focusedRow();
        if (tab() == kTabControllers)
            reopen(row < rowCount(tab()) ? row : rowCount(tab()) - 1);
    }
    char closedName[64], usedName[64];
    if (!mNotice && !mCapturing && !mTesting && !asking() && tab() == kTabControllers
        && PlatInputControllerNotice(closedName, sizeof closedName, usedName, sizeof usedName, mSwapId,
                                     sizeof mSwapId)) {
        mNotice = 1;
        snprintf(mNoticeText, sizeof mNoticeText, "%s is also seen as %s (another program). Using: %s", closedName,
                 usedName, usedName);
        log("duplicate notice: %s", mNoticeText);
        refresh();
    }
    if (mTesting) {                     // round C3: the keys held, in the order they went down
        int down[64], n = PlatInputKeysDown(down, 64), kept = 0;
        for (int i = 0; i < mTestCount; i++) {
            bool still = false;
            for (int k = 0; k < n && !still; k++)
                still = down[k] == mTestKeys[i];
            if (still)
                mTestKeys[kept++] = mTestKeys[i];
        }
        mTestCount = kept;
        for (int k = 0; k < n && mTestCount < kTestKeys; k++) {
            bool known = false;
            for (int i = 0; i < mTestCount && !known; i++)
                known = mTestKeys[i] == down[k];
            if (!known)
                mTestKeys[mTestCount++] = down[k];
        }
        if (!PlatInputKeyDown(kScancodeEscape))
            mEscSince = 0;
        else if (!mEscSince)
            mEscSince = HostMonotonicNs();
        else if (HostMonotonicNs() - mEscSince >= kTestLeaveNs)
            endTest("Esc held");
    }
    if (!mCapturing)
        return;
    char binding[kValueMax];
    int got = PlatInputCapturePoll(binding, sizeof binding);
    if (!got && HostMonotonicNs() - mCaptureStart > kCaptureSeconds * 1000000000ull)
        got = -1;
    if (!got)
        return;
    PlatInputCaptureEnd();
    mCapturing = 0;
    if (got > 0)
        bind(tab(), mCaptureRow, binding);
    else
        log("rebinding cancelled");
    refresh();
}

int cPCStateControls::iconFamily(int tab, int* device)
{
    if (TabDef(tab).family == kPlatBindKeys) {
        *device = kPlatDeviceKeyboard;
        return kGfxPromptKeyboard;
    }
    *device = padDevice();
    return PcPromptDeviceFamily(*device);
}

bool cPCStateControls::rowIcon(int tab, int row, int* family, int* device, int* input)
{
    const sRow* r = rowAt(tab, row);
    if (!r)
        return false;
    const char* key = r->kind == kBind ? PlatInputBindKey(TabDef(tab).family, r->arg) : 0;
    if (r->kind == kMenuBack) {         // round C2: the staged back button's icon, north or east
        *family = iconFamily(tab, device);
        *input = !strcmp(get("menu_back"), "circle") ? kPlatPadEast : kPlatPadNorth;
        return GfxPromptHasInput(*family, *device, *input) != 0;
    }
    if (!key || (mCapturing && row == mCaptureRow))
        return false;
    *family = iconFamily(tab, device);
    *input = PlatInputBindInput(TabDef(tab).family, get(key));
    return *input >= 0 && GfxPromptHasInput(*family, *device, *input);
}

/** Before the base's marking: the rows are filled again when the icons' family changes (Auto: another gamepad). */
void cPCStateControls::onPreRender2D()
{
    int device, family = iconFamily(tab(), &device);
    if (family != mIconFamily || device != mIconDevice) {
        mIconFamily = family, mIconDevice = device;
        refresh();
    }
    cPCStateTabbedMenu::onPreRender2D();
}

/**
 * The screen, then each shown binding row's icon over its empty value (round K3): where the value's text would be
 * (the list box's place and pivot), sized by its text height, at its alpha (the rows' fade) and draw layer, so it
 * scrolls, fades and sits on the focus bar as the text did; the rows' layout stays the game's at any aspect. Round C6:
 * the Controllers tab's lines and the duplicate notice (pc/ui).
 */
void cPCStateControls::onRender2D()
{
    cPCStateTabbedMenu::onRender2D();
    for (int i = 0; mpScreen && i < kScreenRows && offset() + i < rowCount(tab()); i++) {
        cUIThing* pair = RowObject(mpScreen, i, "");
        cUIListBox* box = (cUIListBox*)RowObject(mpScreen, i, "b");
        int family, device, input;
        if (!pair || !box || !pair->mAttr.isVisible() || !box->mAttr.isVisible()
            || !rowIcon(tab(), offset() + i, &family, &device, &input))
            continue;
        const cFont* font = (const cFont*)box->getFont();
        float text = font ? box->mScale.y * (float)font->MaxCharHeight * font->BaseScale.y : 0.0f;
        t3Vector at, size;                      // the value's text box, as cUIListBox::render2D places it
        box->getAbsPosition(&at);
        size.x = 0.0f, size.y = text, size.z = 0.0f;
        box->applyPivot(&at, &size);
        float cy = at.y + text * 0.5f, hw = text * kIconWidth * 0.5f, hh = text * kIconHeight * 0.5f;
        const float rect[4] = {at.x - hw, cy - hh, at.x + hw, cy + hh};
        GfxPromptDrawInput(family, device, input, rect, box->mColour.A, box->getDrawLayer());
    }
    bool lines = tab() == kTabControllers && !asking();
    if ((mTesting || lines || mNotice) && PcUiAssetsLoad()) {
        PcUiBegin();
        if (mTesting)                           // round C3: the key test's panel over the page
            drawTest();
        if (lines)
            drawControllers();
        if (mNotice && !asking())
            drawNotice();
        PcUiEnd();
    }
}

/**
 * Round C6: each shown line's badge, name (left-aligned after it, cut to fit) and status chip (right-aligned before
 * the dashed line), in the row's place, colour and fade; the misc button's Identify beside the button help.
 */
void cPCStateControls::drawControllers()
{
    for (int i = 0; i < kScreenRows && offset() + i < rowCount(kTabControllers); i++) {
        float box[4], column, alpha;
        cUIThing* text = RowObject(mpScreen, i, "t");
        if (!text || !rowGeometry(i, box, &column, &alpha) || alpha <= 0.01f)
            continue;
        const int row = offset() + i;
        const float cy = PcCtlY((box[1] + box[3]) * 0.5f), h = PcCtlLen(box[3] - box[1]);
        const float x = PcCtlX(box[0] + 6.0f), right = PcCtlX(column - 6.0f);
        const int device = row == 0 ? kPlatDeviceKeyboard : mDevs[row - 1].device;
        float bw = PcCtlBadge(x, cy, h * 0.82f, PcCtlBadgeOf(device), alpha);
        char status[64], name[96];
        int look;
        chip(row, status, sizeof status, &look);
        float cw = PcCtlChip(right, cy, h * 0.74f, status, look, alpha);
        const float size = h * 0.86f, nx = x + bw + 12.0f;
        Fit(row == 0 ? "Keyboard" : mDevs[row - 1].name, size, right - cw - 14.0f - nx, name, sizeof name);
        PcUiText(nx, cy - size * 0.5f, size, PcCtlColour(text->mColour, 1.0f), name, kPcUiShadow);
    }
    float b[4];
    if (mNotice || focusedRow() < 1 || focusedRow() > mNumDevs || !buttonLine(1, b))
        return;
    const float cy = PcCtlY((b[1] + b[3]) * 0.5f), gx = PcCtlX(b[2]) + 200.0f;
    float alpha = 1.0f, box[4], column;
    if (rowGeometry(0, box, &column, &alpha) && alpha <= 0.01f)
        return;
    float w = PcUiGlyph(gx, cy, 34.0f, kPcUiOption, alpha);
    float tw = PcUiText(gx + w + 8.0f, cy - 15.0f, 30.0f, PcUiAlpha(kPcCtlHelpInk, alpha), "Identify", 0);
    const PcUiRect hit = {gx, cy - 20.0f, w + 8.0f + tw, 40.0f};
    if (PcUiClicked(hit))
        identify(focusedRow());
}

/** Round C6: the duplicate notice (the mockup's toast): its text, then Square Swap and Cross OK (clickable). */
void cPCStateControls::drawNotice()
{
    const float w = 1000.0f, pad = 27.0f, size = 28.0f, x0 = (PcUiWidth() - w) * 0.5f, y0 = PcCtlY(150.0f);
    const float textH = PcUiTextHeight(w - 2.0f * pad, size, mNoticeText);
    const float h = pad + textH + 18.0f + 40.0f + pad;
    const PcUiRect box = {x0, y0, w, h};
    PcUiShadow(box, 0x70000000u, 9.0f, 24.0f);
    PcUiBox(box, kNoticeFill, kNoticeFill, false, 9.0f, kNoticeEdge, 4.5f);
    PcUiTextWrap(x0 + pad, y0 + pad, w - 2.0f * pad, size, kNoticeInk, mNoticeText, 0);
    const float by = y0 + pad + textH + 18.0f + 20.0f;
    float x = x0 + pad;
    const int actions[2] = {kPcUiAlt, kPcUiConfirm};
    const char* const labels[2] = {"Swap", "OK"};
    for (int k = 0; k < 2; k++) {
        float gw = PcUiGlyph(x, by, 36.0f, actions[k], 1.0f);
        float tw = PcUiText(x + gw + 8.0f, by - 14.0f, size, kNoticeInk, labels[k], 0);
        const PcUiRect hit = {x, by - 20.0f, gw + 8.0f + tw, 40.0f};
        if (PcUiClicked(hit)) {
            answerNotice(k == 0);
            return;
        }
        x += gw + 8.0f + tw + 40.0f;
    }
}

/**
 * Round C3: the key test's panel, as the mockup's (controls_keyboard.html): a box over the page's middle with its
 * title, the keys held as key caps in the order they went down (wrapping), their count, and the way out with Esc's
 * hold filling under it. pc/ui's canvas (1080 high); a click anywhere leaves.
 */
void cPCStateControls::drawTest()
{
    const unsigned int kFill = 0xFF79562Du, kEdge = 0xFF553A1Cu, kInk = 0xFFE9EFF3u;    // #2d5679 #1c3a55 #f3efe9
    const unsigned int kCap = 0xFF221F1Fu, kCapInk = 0xFFF4F4F4u;                     // #1f1f22 #f4f4f4
    const float w = 930.0f, pad = 27.0f, title = 30.0f, capH = 39.0f, gap = 9.0f, small = 24.0f;
    const float x0 = (PcUiWidth() - w) * 0.5f, y0 = 300.0f, inner = w - 2.0f * pad;
    float caps[kTestKeys];
    char name[kTestKeys][32];
    int lines = 1;
    float cx = 0.0f;
    for (int i = 0; i < mTestCount; i++) {          // the caps' widths and the rows they need
        PlatInputKeyLabel(mTestKeys[i], name[i], sizeof name[i]);
        float cw = PcUiTextWidth(21.0f, name[i]) + 15.0f, least = strlen(name[i]) > 2 ? 78.0f : capH;
        caps[i] = cw < least ? least : cw;
        if (cx > 0.0f && cx + caps[i] > inner)
            lines++, cx = 0.0f;
        cx += caps[i] + gap;
    }
    const float keysH = lines * capH + (lines - 1) * gap, keysY = y0 + 21.0f + title + 15.0f;
    const float heldY = keysY + (keysH < 60.0f ? 60.0f : keysH) + 15.0f, hintY = heldY + title + 12.0f;
    const float h = hintY + small + 18.0f - y0;
    const PcUiRect box = {x0, y0, w, h};
    PcUiShadow(box, 0x70000000u, 9.0f, 24.0f);
    PcUiBox(box, kFill, kFill, false, 9.0f, kEdge, 4.5f);
    PcUiText(x0 + pad, y0 + 21.0f, title, kInk, "Test keys", 0);
    float x = x0 + pad, y = keysY;
    for (int i = 0; i < mTestCount; i++) {
        if (x > x0 + pad && x + caps[i] > x0 + pad + inner)
            x = x0 + pad, y += capH + gap;
        const PcUiRect base = {x, y, caps[i], capH}, face = {x, y, caps[i], capH - 4.5f};
        PcUiBox(base, 0xFF000000u, 0xFF000000u, false, 7.5f, 0, 0.0f);
        PcUiBox(face, kCap, kCap, false, 7.5f, 0, 0.0f);
        PcUiText(x + caps[i] * 0.5f, y + (capH - 4.5f - 21.0f) * 0.5f, 21.0f, kCapInk, name[i], kPcUiAlignCentre);
        x += caps[i] + gap;
    }
    char held[24];
    snprintf(held, sizeof held, "Held: %d", mTestCount);
    PcUiText(x0 + pad, heldY, title, kInk, held, 0);
    const float hint = PcUiText(x0 + pad, hintY, small, PcUiAlpha(kInk, 0.8f), "Hold Esc to leave", 0);
    if (mEscSince) {                    // the hold's progress under the hint (in ms: a 64-bit float convert is x87)
        const int ms = (int)((HostMonotonicNs() - mEscSince) / 1000000ull);
        float t = (float)ms / (float)(kTestLeaveNs / 1000000ull);
        const PcUiRect bar = {x0 + pad, hintY + small + 3.0f, hint * (t > 1.0f ? 1.0f : t), 4.5f};
        PcUiBox(bar, kInk, kInk, false, 2.0f, 0, 0.0f);
    }
    const PcUiRect all = {0.0f, 0.0f, PcUiWidth(), 1080.0f};
    if (PcUiClicked(all))
        endTest("a click");
}

/** A new Controls state, for the Options list (pc/options.cpp). */
cUIState* PcNewControls(cUIEngine* engine)
{
    return new ("cPCStateControls", 0, 0) cPCStateControls(engine, 0, 0);
}

/** Round C6: a new Controls state on tab @p tab, its Controllers tab on controller @p id (ctlui.h). */
cUIState* PcNewControlsAt(cUIEngine* engine, int tab, const char* id)
{
    return new ("cPCStateControls", 0, 0) cPCStateControls(engine, tab, id);
}
