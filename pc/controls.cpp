// pc/controls.cpp: the PC's Controls page (round K2; docs/port/INPUT.md "The Controls page", OPTIONS.md). Host build
// only.
//
// The Options list's "Controls" (the PS2's Controller Settings, state 31, whose place it takes) opens this page, the
// PC's tabbed page (pc/optionsmenu.h) with two tabs:
//   - Controller: Button prompts (setting button_prompts), Punch guard (round C4: punch_guard; its windows stay in
//     settings.ini; pc/controls/punchguard.h), Menu back button (round C2: menu_back, Triangle or Circle, shown as the
//     face buttons' icons; the menus read the PS2 layout by position whatever the bindings, CONTROLS.md 3), the PS2
//     screen's four rows (Vibration 1P / 2P: the player interface's iUseDualShock; Controller 1P / 2P: its
//     cControlMap, Default = DATA/CONFIG/INPUT.MAP, Pro = INPUT2.MAP), a row per PS2 value with what it does in a race
//     (the game's names, Controller Settings'; round C2: all 24, the d-pad's spins and flips, the left stick's
//     steering and the right stick's presses too, CONTROLS.md 2 and 8; the labels follow player 1's layout), Restore
//     defaults;
//   - Keyboard (round C3, docs/port/CONTROLS.md 4 and 8): Keyboard scheme (Spin layer / Classic: settings.ini
//     keyboard_scheme; a switch stages that scheme's keys), Test keys (a panel of the keys the keyboard reports while
//     they are held: its rollover; the keys reach no one meanwhile; Esc held 1 s, a gamepad's back or a click leaves),
//     a row per PS2 value in the Spin layer's terms, Restore defaults (the scheme's keys).
// A binding row's value is the bound key's or gamepad input's icon (round K3: the keyboard atlas's key; on the
// Controller tab the family of the Button prompts row as staged, Auto and Keyboard the gamepad used last, else Xbox;
// PS2 the game's own pictures), drawn by the page over the empty value; an input with no icon shows its name. Cross
// on it asks "Press a key" / "Press a button": the next press binds it (host/plat/input.h: the capture holds every
// input back, so the press reaches no one; round C2: a gamepad's d-pad and stick directions bind too); Esc, the row's
// own input or 5 s cancel; the console's key is refused; an input bound to another row swaps with it. Every change is
// staged; square applies them (settings.ini [keys] key_* / [pad] pad_*; the game's own rows as the PS2 screen set
// them, with its changed flag: the Options list then asks to save the options). The bindings map physical inputs to
// the game's PS2 buttons, so the game is unchanged; they are global (one set for every gamepad, the keyboard's) and
// drive gameplay only (round C2: the menus' layout is fixed).
// Round C5 (the controllers, docs/port/CONTROLS.md 6): Vibration 1P / 2P and Controller 1P / 2P edit the controller
// of that player (the gamepad driving it, else the one that drove it last: host/plat/input.h): Vibration 100 %, 75 %,
// 50 %, 25 % or Off, the layout Default / Pro, both in controllers.ini, and the game's own rows with them (its save;
// pc/controls/players.cpp sets them again from the controllers at each event's start). A player with no controller
// yet, or classic = 1, edits the game's rows as before. A new duplicate pair (one controller seen twice) asks once
// here whether to swap to the other one. Round C6 replaces these rows with the Controllers tab.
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
#include "ui/ui.h"

void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern int cFEStateOptions_controllerChangedFlag;

cUIState* PcNewControls(cUIEngine* engine);

namespace {

/** The front end's id of the PS2's Controller Settings state (cFECustom::getNextState), which this one replaces. */
enum { kStateController = 31 };

/** The seconds a capture waits for a press. */
enum { kCaptureSeconds = 5 };

/** The updates a test buzz lasts when vibration is switched on (the PS2 screen's: 60). */
enum { kBuzzUpdates = 60 };

/**
 * A binding row's icon box (round K3), in the value's text heights (its font's height: 17.4 units on this screen),
 * centred on the value's text box: as tall as the help bar's icons (18 units; the rows' 20-unit pitch and 19-unit focus
 * bar leave no room for more), and up to twice as wide (the wide keys: Tab, Space, Shift; the shoulder icons).
 */
const float kIconHeight = 1.04f;
const float kIconWidth = 2.08f;

/** What a row is. */
enum eKind { kPromptsRow, kGuardRow, kVibration, kPreset, kBind, kRestore, kMenuBack, kScheme, kKeyTest };

/** Round C3: the key test's keys shown at most, and the hold of Esc that leaves it. */
enum { kTestKeys = 24, kScancodeEscape = 41 };      // (an SDL scancode: the USB HID usage)
const unsigned long long kTestLeaveNs = 1000000000ull;

/**
 * A row: its kind, its argument (the player for kVibration / kPreset, the PS2 value for kBind: input.h), its name
 * (ASCII, or "@id" the game's text; on kBind the Default layout's), the Pro layout's name (0: the same) and the help.
 */
struct sRow {
    int kind;
    int arg;
    const char* label;
    const char* pro;
    const char* help;
};

/** The buttons' rows, in both tabs: the game's names (Controller Settings' picture, CMNAMER.LOC). */
#define BUTTON_ROWS                                                                                                   \
    {kBind, 10, "Jump", 0, "PS2 Cross."},                                                                             \
    {kBind, 11, "Boost/Tweak", 0, "PS2 Square."},                                                                     \
    {kBind, 9, "Hand plant", "No function", "PS2 Circle."},                                                           \
    {kBind, 8, "No function", "Hand plant", "PS2 Triangle."},                                                         \
    {kBind, 12, "Grab/Punch (left)", 0, "PS2 L1."},                                                                   \
    {kBind, 13, "Grab/Punch (right)", 0, "PS2 R1."},                                                                  \
    {kBind, 14, "Grab board (left)", 0, "PS2 L2."},                                                                   \
    {kBind, 15, "Grab board (right)", 0, "PS2 R2."},                                                                  \
    {kBind, 1, "Pause", 0, "PS2 Start."},                                                                             \
    {kBind, 0, "Reset", 0, "PS2 Select: back onto the course."},                                                      \
    {kBind, 2, "Left stick button", 0, "PS2 L3."},                                                                    \
    {kBind, 3, "Right stick button", 0, "PS2 R3."}

/**
 * Round C2: the Controller tab (CONTROLS.md 8's Gamepad rows, the mockup's order: the buttons, the d-pad's spins and
 * flips, the left stick's steering, the right stick's presses, then Pause, Reset and the stick buttons), after the
 * rows round C6 moves to the General tab and the controller pages. With player 1 on Pro the d-pad and left-stick rows
 * read alike (the Pro layout treats them alike).
 */
const sRow kControllerRows[] = {
    {kPromptsRow, 0, "Button prompts", 0, "The button pictures. Auto: the controller or keyboard used last."},
    {kGuardRow, 0, "Punch guard", 0, 0},
    {kMenuBack, 0, "Menu back button", 0, "Back in the menus."},
    {kVibration, 0, "@024dbae0", 0, "Player 1's controller vibration."},
    {kVibration, 1, "@024dbaf0", 0, "Player 2's controller vibration."},
    {kPreset, 0, "@0b3cfb00", 0, "Player 1's button layout: Default, or Pro (hand plant on Triangle, the left "
                                 "stick spins and flips)."},
    {kPreset, 1, "@0b3cfb10", 0, "Player 2's button layout."},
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
    {kRestore, 0, "Restore defaults", 0, "The PS2 buttons, Triangle back, vibration on, Default layouts, prompts "
                                          "Auto, punch guard Off."},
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

#undef BUTTON_ROWS

/** A tab: its rows, and the binding family of its kBind rows. */
struct sTab {
    const sRow* rows;
    int count;
    int family;
};

const sTab kTabs[] = {
    {kControllerRows, (int)(sizeof kControllerRows / sizeof kControllerRows[0]), kPlatBindPad},
    {kKeyboardRows, (int)(sizeof kKeyboardRows / sizeof kKeyboardRows[0]), kPlatBindKeys},
};
const char* const kTabNames[] = {"Controller", "Keyboard"};
enum { kTabCount = sizeof kTabs / sizeof kTabs[0] };

/** button_prompts' choices (SETTINGS.md), with the device whose names the Controller tab shows for each. */
const struct {
    const char* value;
    const char* label;
    int device;
} kPrompts[] = {{"auto", "Auto", kPlatDeviceNone}, {"xbox", "Xbox", kPlatDeviceXbox},
                {"ps4", "PS4", kPlatDevicePS4},    {"ps5", "PS5", kPlatDevicePS5},
                {"switch", "Switch", kPlatDeviceSwitch}, {"keyboard", "Keyboard", kPlatDeviceNone},
                {"ps2", "PS2", kPlatDevicePS3}};
enum { kNumPrompts = sizeof kPrompts / sizeof kPrompts[0] };

/** The player interface (back-end interface 1), whose rows the PS2 screen set. */
cBENewPlayerInterface* Players()
{
    return (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
}

/** Round C5: player @p p's controller (input.h) into @p id, or 0 when the rows edit the game's own (none, classic). */
bool PlayerController(int p, char* id, int size)
{
    return !PcClassic() && PlatInputPlayerController(p, id, size);
}

/** Round C5: controller @p id's setting @p key as a number ("pro" 1, "default" 0, a percent as it is). */
int ControllerInt(const char* id, const char* key)
{
    char v[16];
    if (!PlatInputControllerGet(id, key, v, sizeof v))
        return 0;
    return !strcmp(v, "pro") ? 1 : !strcmp(v, "default") ? 0 : atoi(v);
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

} // namespace

/** The Controls page. Its id is Controller Settings' (31), so its way back is the Options list. */
struct cPCStateControls : public cPCStateTabbedMenu {
    explicit cPCStateControls(cUIEngine* engine)
        : cPCStateTabbedMenu(engine, kStateController, "Controls", "controls", kTabNames, kTabCount), mNumStaged(0),
          mCapturing(0), mCaptureRow(0), mCaptureStart(0), mIconFamily(-1), mIconDevice(-1), mTesting(0),
          mTestCount(0), mEscSince(0)
    {
        mVibration[0] = mVibration[1] = mPreset[0] = mPreset[1] = -1;
        mBuzz[0] = mBuzz[1] = 0;
        mNoticeAsked = false;
        mSwapId[0] = 0;
    }

    virtual bool onInputBegin(cUIInput* input);
    virtual void onUpdate();
    virtual void onPreRender2D();
    virtual void onRender2D();

  protected:
    virtual int rowCount(int tab) { return kTabs[tab].count; }
    virtual const char* rowLabel(int tab, int row);
    virtual int rowChoices(int tab, int row, sPlatChoice* out, int max, int* current);
    virtual bool rowStaged(int tab, int row);
    virtual void changeRow(int tab, int row, const sPlatChoice& to);
    virtual bool rowSelectable(int tab, int row);
    virtual void selectRow(int tab, int row);
    virtual void rowHelp(int tab, int row, char* buf, int size);
    virtual bool pending() { return mNumStaged > 0 || mVibration[0] >= 0 || mVibration[1] >= 0 || mPreset[0] >= 0
                                    || mPreset[1] >= 0; }
    virtual void commit();
    virtual void discard();
    virtual void submit() { Players()->submit(); }
    virtual bool busy() { return mCapturing != 0 || mTesting != 0; }
    virtual void onAnswer(bool yes);

  private:
    enum { kMaxStaged = 48, kKeyMax = 24, kValueMax = 48 };
    /** Setting @p key: its staged value, else the setting's. */
    const char* get(const char* key);
    /** Stages @p key = @p value (a value equal to the setting's drops the key's staged change). */
    void stage(const char* key, const char* value);
    /**
     * Player @p p's vibration and layout (0 Default, 1 Pro), staged, else its controller's (vibration a percent), else
     * the game's (vibration 1 on, 0 off).
     */
    int vibration(int p) { return mVibration[p] >= 0 ? mVibration[p] : savedVibration(p); }
    int preset(int p) { return mPreset[p] >= 0 ? mPreset[p] : savedPreset(p); }
    int savedVibration(int p)
    {
        char id[112];
        if (PlayerController(p, id, sizeof id))
            return ControllerInt(id, "vibration");
        return Players()->getUseDualShock(p) != 0;
    }
    int savedPreset(int p)
    {
        char id[112];
        if (PlayerController(p, id, sizeof id))
            return ControllerInt(id, "layout");
        return Players()->getControllerMapping(p) != 0;
    }
    /** The device whose names the Controller tab shows: the prompts' family, else the gamepad used last, else Xbox. */
    int padDevice();
    /** Binds row @p row of tab @p tab to @p binding (a capture's SDL name), swapping with a row that had it. */
    void bind(int tab, int row, const char* binding);
    /** Restore defaults on tab @p tab (staged). */
    void restore(int tab);
    /** The icon family of tab @p tab's binding rows (eGfxPromptFamily), and in @p device the device whose labels they
     *  show: the keyboard's keys, or on the Controller tab padDevice()'s family. */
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

    struct {
        char key[kKeyMax];
        char value[kValueMax];
    } mStaged[kMaxStaged];
    int mNumStaged;
    int mVibration[2];              ///< the staged vibration per player (1 / 0), -1: none
    int mPreset[2];                 ///< the staged layout per player (0 / 1), -1: none
    int mBuzz[2];                   ///< updates left of a player's test buzz
    bool mNoticeAsked;              ///< round C5: the duplicate notice asked on this visit
    char mSwapId[112];              ///< ... its read controller (Swap: the other one)
    int mCapturing;                 ///< a capture runs for row mCaptureRow of the shown tab
    int mCaptureRow;
    unsigned long long mCaptureStart;   ///< HostMonotonicNs at its start
    int mIconFamily;                ///< the icon family and device the rows were filled for (-1: not yet)
    int mIconDevice;
    int mTesting;                   ///< round C3: the key test runs
    int mTestKeys[kTestKeys];       ///< the keys held (SDL scancodes), in the order they went down
    int mTestCount;
    unsigned long long mEscSince;   ///< HostMonotonicNs when Esc went down in the test (0: up)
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

int cPCStateControls::padDevice()
{
    const char* v = get("button_prompts");
    for (int i = 0; i < kNumPrompts; i++)
        if (!strcmp(v, kPrompts[i].value) && kPrompts[i].device != kPlatDeviceNone)
            return kPrompts[i].device;
    int device = PlatInputPadDevice();
    return device != kPlatDeviceNone ? device : kPlatDeviceXbox;
}

const char* cPCStateControls::rowLabel(int tab, int row)
{
    const sRow& r = kTabs[tab].rows[row];
    return r.pro && preset(0) ? r.pro : r.label;
}

int cPCStateControls::rowChoices(int tab, int row, sPlatChoice* out, int max, int* current)
{
    const sRow& r = kTabs[tab].rows[row];
    int n = 0;
    *current = 0;
    if (max < 7)
        return 0;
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
    case kGuardRow: {
        const char* const labels[2] = {"Off", "On"};
        for (; n < 2; n++) {
            snprintf(out[n].value, sizeof out[n].value, "%d", n);
            snprintf(out[n].label, sizeof out[n].label, "%s", labels[n]);
        }
        *current = !strcmp(get("punch_guard"), "1");
        return n;
    }
    case kVibration:
    case kPreset: {
        const char* const labels[2][2] = {{"On", "Off"}, {"@098d2854", "@0896beef"}};   // Default, Pro
        const int values[2][2] = {{1, 0}, {0, 1}};
        int k = r.kind == kPreset, now = k ? preset(r.arg) : vibration(r.arg);
        char id[112];
        if (!k && PlayerController(r.arg, id, sizeof id)) {    // round C5: the controller's strength
            static const int kLevels[] = {100, 75, 50, 25, 0};
            for (; n < 5; n++) {
                snprintf(out[n].value, sizeof out[n].value, "%d", kLevels[n]);
                snprintf(out[n].label, sizeof out[n].label, kLevels[n] ? "%d%%" : "Off", kLevels[n]);
                if (kLevels[n] == now)
                    *current = n;
            }
            return n;
        }
        for (; n < 2; n++) {
            snprintf(out[n].value, sizeof out[n].value, "%d", values[k][n]);
            snprintf(out[n].label, sizeof out[n].label, "%s", labels[k][n]);
            if (values[k][n] == now)
                *current = n;
        }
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
        const char* key = PlatInputBindKey(kTabs[tab].family, r.arg);
        snprintf(out[0].value, sizeof out[0].value, "%s", key ? get(key) : "");
        int family, device, input;
        if (mCapturing && row == mCaptureRow)
            snprintf(out[0].label, sizeof out[0].label, "%s",
                     kTabs[tab].family == kPlatBindKeys ? "Press a key" : "Press a button");
        else if (rowIcon(tab, row, &family, &device, &input))
            out[0].label[0] = 0;        // round K3: the value is the icon onRender2D draws there
        else
            PlatInputBindName(kTabs[tab].family, out[0].value, padDevice(), out[0].label, sizeof out[0].label);
        return 1;
    }
    default:
        out[0].value[0] = out[0].label[0] = 0;
        return 1;
    }
}

bool cPCStateControls::rowStaged(int tab, int row)
{
    const sRow& r = kTabs[tab].rows[row];
    const char* key = r.kind == kPromptsRow ? "button_prompts" : r.kind == kGuardRow ? "punch_guard"
                      : r.kind == kMenuBack ? "menu_back" : r.kind == kScheme ? "keyboard_scheme"
                      : r.kind == kBind ? PlatInputBindKey(kTabs[tab].family, r.arg) : 0;
    if (r.kind == kVibration || r.kind == kPreset)
        return (r.kind == kVibration ? mVibration : mPreset)[r.arg] >= 0;
    for (int i = 0; key && i < mNumStaged; i++)
        if (!strcmp(mStaged[i].key, key))
            return true;
    return false;
}

void cPCStateControls::changeRow(int tab, int row, const sPlatChoice& to)
{
    const sRow& r = kTabs[tab].rows[row];
    int v = atoi(to.value);
    if (r.kind == kPromptsRow) {
        stage("button_prompts", to.value);
    } else if (r.kind == kGuardRow) {
        stage("punch_guard", to.value);
    } else if (r.kind == kMenuBack) {
        stage("menu_back", to.value);
    } else if (r.kind == kScheme) {         // round C3: a scheme brings its keys (staged)
        const int s = !strcmp(to.value, "classic") ? kPlatKeysClassic : kPlatKeysSpin;
        stage("keyboard_scheme", to.value);
        for (int k = 0; k < kPlatInputValues; k++)
            stage(PlatInputBindKey(kPlatBindKeys, k), PlatInputKeySchemeDefault(s, k));
        log("keyboard scheme %s, its keys (staged)", to.value);
    } else if (r.kind == kVibration)
        mVibration[r.arg] = v == savedVibration(r.arg) ? -1 : v;
    else if (r.kind == kPreset)
        mPreset[r.arg] = v == savedPreset(r.arg) ? -1 : v;
}

bool cPCStateControls::rowSelectable(int tab, int row)
{
    int kind = kTabs[tab].rows[row].kind;
    return kind == kBind || kind == kRestore || kind == kKeyTest;
}

void cPCStateControls::selectRow(int tab, int row)
{
    const sRow& r = kTabs[tab].rows[row];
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
    PlatInputCaptureBegin(kTabs[tab].family);
    log("rebinding %s", r.label);
}

void cPCStateControls::rowHelp(int tab, int row, char* buf, int size)
{
    const sRow& r = kTabs[tab].rows[row];
    char id[112], name[64];
    if (mCapturing && row == mCaptureRow)
        snprintf(buf, size, kTabs[tab].family == kPlatBindKeys
                                ? "Press a key for %s. Esc cancels."
                                : "Press a button or move a stick for %s. Esc or 5 seconds cancel.",
                 rowLabel(tab, row));
    else if ((r.kind == kVibration || r.kind == kPreset) && PlayerController(r.arg, id, sizeof id)
             && PlatInputControllerGet(id, "name", name, sizeof name))
        snprintf(buf, size, "Player %d's controller: %s.", r.arg + 1, name);    // round C5
    else if (r.kind == kGuardRow)       // the approved mockup's words (CONTROLS.md 8, the General tab)
        snprintf(buf, size, "%s", !strcmp(get("punch_guard"), "1")
                                      ? "No punch right after a rail, a jump or a landing, or carried into the air."
                                      : "Punches as on the PS2.");
    else if (mTesting && r.kind == kKeyTest)
        snprintf(buf, size, "Hold Esc to leave.");
    else if (r.kind == kScheme)
        snprintf(buf, size, "%s", kSchemes[scheme()].help);
    else if (r.kind == kBind && kTabs[tab].family == kPlatBindKeys && r.arg >= 20 && scheme() == kPlatKeysSpin)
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
    int family = kTabs[tab].family, value = kTabs[tab].rows[row].arg;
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
    int family = kTabs[tab].family;
    for (int v = 0; v < kPlatInputValues; v++)          // round C3: the keys of the scheme as staged
        if (Binds(family, v))
            stage(PlatInputBindKey(family, v), family == kPlatBindKeys ? PlatInputKeySchemeDefault(scheme(), v)
                                                                       : PlatInputBindDefault(family, v));
    if (family == kPlatBindPad) {
        stage("button_prompts", "auto");
        stage("punch_guard", PlatSettingDefault("punch_guard"));
        stage("menu_back", "triangle");         // round C2
        for (int p = 0; p < 2; p++) {
            char id[112];
            int on = PlayerController(p, id, sizeof id) ? 100 : 1;   // round C5: a controller's full strength
            mVibration[p] = savedVibration(p) == on ? -1 : on;
            mPreset[p] = savedPreset(p) ? 0 : -1;
        }
    }
    log("defaults staged (%s)", kTabNames[tab]);
}

void cPCStateControls::commit()
{
    for (int i = 0; i < mNumStaged; i++)
        PlatSettingSet(mStaged[i].key, mStaged[i].value);
    mNumStaged = 0;
    cBENewPlayerInterface* players = Players();
    for (int p = 0; p < 2; p++) {
        char id[112], value[16];
        bool controller = PlayerController(p, id, sizeof id);
        if (controller && mVibration[p] >= 0) {     // round C5: the controller's, then the game's flag with it
            snprintf(value, sizeof value, "%d", mVibration[p]);
            PlatInputControllerSet(id, "vibration", value);
        }
        if (controller && mPreset[p] >= 0)
            PlatInputControllerSet(id, "layout", mPreset[p] ? "pro" : "default");
        if (mVibration[p] >= 0) {               // as the PS2 screen: the flag, and a test buzz when switched on
            players->setUseDualShock(p, mVibration[p] != 0);
            cFEStateOptions_controllerChangedFlag = 1;
            if (mVibration[p]) {
                PlatInputSetActuator(p, 0, 1.0f);
                PlatInputSetActuator(p, 1, 1.0f);
                mBuzz[p] = kBuzzUpdates;
            }
        }
        if (mPreset[p] >= 0) {
            players->setControllerMapping(p, mPreset[p]);
            cFEStateOptions_controllerChangedFlag = 1;
        }
        mVibration[p] = mPreset[p] = -1;
    }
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
    mVibration[0] = mVibration[1] = mPreset[0] = mPreset[1] = -1;
}

/** Round C5: the duplicate notice's answer: yes reads the other one of the pair from now on. */
void cPCStateControls::onAnswer(bool yes)
{
    if (yes && mSwapId[0] && PlatInputControllerSwap(mSwapId))
        log("the duplicate pair swapped");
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

/** Round C3: while the key test runs, a gamepad's back leaves it (the keys reach no one); nothing else acts. */
bool cPCStateControls::onInputBegin(cUIInput* input)
{
    if (mTesting) {
        if (input->isPrevious())
            endTest("back");
        return true;
    }
    return cPCStateTabbedMenu::onInputBegin(input);
}

/**
 * The capture (a press binds, a cancel or the time-out does not), the test buzzes' ends and the key test's keys.
 * Round C5: a new duplicate pair's notice, once.
 */
void cPCStateControls::onUpdate()
{
    cPCStateTabbedMenu::onUpdate();
    char closedName[64], usedName[64], question[256];
    if (!mNoticeAsked && !mCapturing && !asking()
        && PlatInputControllerNotice(closedName, sizeof closedName, usedName, sizeof usedName, mSwapId,
                                     sizeof mSwapId)) {
        mNoticeAsked = true;
        snprintf(question, sizeof question, "%s is also seen as %s (another program). Using %s. Swap?", closedName,
                 usedName, usedName);
        ask(question);
    }
    for (int p = 0; p < 2; p++)
        if (mBuzz[p] > 0) {             // renewed each update, as the game drives its own (plat/input.c's lease)
            const float level = --mBuzz[p] ? 1.0f : 0.0f;
            PlatInputSetActuator(p, 0, level);
            PlatInputSetActuator(p, 1, level);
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
    if (kTabs[tab].family == kPlatBindKeys) {
        *device = kPlatDeviceKeyboard;
        return kGfxPromptKeyboard;
    }
    *device = padDevice();
    return PcPromptDeviceFamily(*device);
}

bool cPCStateControls::rowIcon(int tab, int row, int* family, int* device, int* input)
{
    const sRow& r = kTabs[tab].rows[row];
    const char* key = r.kind == kBind ? PlatInputBindKey(kTabs[tab].family, r.arg) : 0;
    if (r.kind == kMenuBack) {          // round C2: the staged back button's icon, north or east
        *family = iconFamily(tab, device);
        *input = !strcmp(get("menu_back"), "circle") ? kPlatPadEast : kPlatPadNorth;
        return GfxPromptHasInput(*family, *device, *input) != 0;
    }
    if (!key || (mCapturing && row == mCaptureRow))
        return false;
    *family = iconFamily(tab, device);
    *input = PlatInputBindInput(kTabs[tab].family, get(key));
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
 * scrolls, fades and sits on the focus bar as the text did; the rows' layout stays the game's at any aspect.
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
    if (mTesting && PcUiAssetsLoad()) {     // round C3: the key test's panel over the page
        PcUiBegin();
        drawTest();
        PcUiEnd();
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
    return new ("cPCStateControls", 0, 0) cPCStateControls(engine);
}
