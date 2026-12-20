// pc/controls/devicepage.cpp: round C6, the controller page (docs/port/CONTROLS.md 6.4, 6.6). Host build only.
//
// The Controls page's Controllers tab opens it for one controller (Confirm on its line): a tabbed page (pc/optionsmenu.h)
// titled with the controller's name, three tabs (L1 / R1):
//   - Settings: Player (Auto / Player 1 / Player 2 / Not used / Ignored), Layout (Default / Pro), Vibration (100 % ..
//     Off; a change buzzes it at that strength), Button prompts (Auto / Xbox / PlayStation / Switch / PS2), Identify
//     (rumble and the light blinking, 1 s), Forget (asks; drops its saved settings and pair), Swap (only for a pair:
//     the other one of the pair is used), Restore defaults; on the right its facts and a drawn outline;
//   - Dead zones: Stick response (PS2 / Radial), the left and right stick dead zones (0-50 %; Radial only), the outer
//     edge (0-30 %; Radial only, as plat/input applies it), the L2 / R2 press points (1-60 % of the travel, in 255ths:
//     12 % = today's 30), Trigger release (0-20 %), Trigger mode (Threshold / Rapid), Restore defaults; on the right
//     the live rings (the raw dot, the game's dot through the staged response) and the trigger bars (the press point,
//     the release, the game's held state and a press counter with the game's 3-update debounce). While it shows, the
//     controller's sticks and triggers reach no one (its buttons and d-pad still navigate);
//   - Test (no rows): the controller drawn whole, every input live, the raw and game dots, the trigger bars, and a
//     column of what the game gets: the 24 PS2 values or (Select / Tab) the game's actions in its layout; whom its
//     input reaches; "Also moving: ..." when another controller moves with it. While it shows, the controller's input
//     reaches no one and does not navigate (plat/input's hold); its back button held 1 s goes to Dead zones (a ring
//     fills on the back prompt); the keyboard and the mouse navigate as usual.
// Every change is staged (orange rows); Square applies them (controllers.ini, through plat/input); back with changes
// asks "Apply changes?", then returns to the Controls page's Controllers tab on this controller. The live views read
// the staged settings (devices.c's own functions, as plat/input applies them), so a change shows before it applies.
//
// The keyboard's page (the keyboard's line; cPCStateKeyboardPage): one Settings tab with Player (Player 1 / Player 2
// / Not used), Layout (Default / Pro: controllers.ini [keyboard] layout, set at each event's start as a gamepad's,
// pc/controls/players.cpp), Keys (the Controls page's Keyboard tab), Restore defaults; no vibration, dead zones or
// buzz. On the right: the keyboard's badge, its scheme and its player.
#define HOST 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../optionsmenu.h"

#include "be/be.h"
#include "be/beinterface.h"
#include "be/beintplayer.h"
#include "ui/uiengine.h"
#include "ui/uiinput.h"
#include "ui/uiscreen.h"

#include "../../host/plat/eekernel.h"
#include "../../host/plat/input.h"
#include "../../host/plat/settings.h"
#include "../../host/gfx/prompts.h"
#include "../ui/ui.h"
#include "ctlui.h"
#include "devices.h"

void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");

namespace {

/** The front end's id of the PS2's Controller Settings state, the Controls page's (its way back: the Options list). */
enum { kStateController = 31 };

enum { kTabSettings, kTabDeadZones, kTabTest, kTabCount };
const char* const kTabNames[kTabCount] = {"Settings", "Dead zones", "Test"};

/** The rows. */
enum eRow {
    kPlayer, kLayout, kVibration, kPrompts, kIdentify, kForget, kSwap, kRestoreSettings,
    kStick, kLeftDz, kRightDz, kOuter, kL2, kR2, kRelease, kMode, kRestoreDeadZones
};

/** The back button held this long on the Test tab goes to Dead zones (ms). */
enum { kHoldBackMs = 1000 };

/** The row block (the screen's units): the focus bar's ends, and how far the names, the boxes and the right arrow move
 *  left from 11my_rules' (whose dashed line is at 460, values centred at 531, right arrow at 592). */
const float kBarLeft = 20.0f, kBarRight = 392.0f;
const float kNameShift = 232.0f, kBoxShift = 225.0f, kRightShift = 216.0f;
/** The live views' box: from x kViewLeft to the canvas's right edge (less kViewMargin), y kViewTop .. kViewBottom. */
const float kViewLeft = 400.0f, kViewMargin = 10.0f, kViewTop = 122.0f, kViewBottom = 344.0f;
/** The Test tab's box (no rows: the whole width). */
const float kTestLeft = 20.0f;
/** The views' widest (pc/ui canvas pixels): their width at 16:9, so 21:9 does not spread them out. */
const float kViewMaxWidth = 760.0f, kTestMaxWidth = 1620.0f;
/** The controller's name: right-aligned at this layout x (left of the logo at any aspect), centred on this y. */
const float kNameRight = 470.0f, kNameY = 30.0f;

// controllers.ini's names (pc/controls/devices.c)
const char* const kPlayerValue[] = {"auto", "1", "2", "unused", "ignored"};
const char* const kPlayerLabel[] = {"Auto", "Player 1", "Player 2", "Not used", "Ignored"};
const char* const kPlayerHelp[] = {"First input; last used.", "Always player 1.", "Always player 2.",
                                   "Shown here; drives no one.", "Never opened."};
const char* const kPromptValue[] = {"auto", "xbox", "playstation", "switch", "ps2"};
const char* const kPromptLabel[] = {"Auto", "Xbox", "PlayStation", "Switch", "PS2"};

/** The 24 PS2 values' names (input.h's order). */
const char* const kValueNames[kPlatInputValues] = {
    "Select", "Start", "L3", "R3", "DPadR", "DPadL", "DPadU", "DPadD", "Triangle", "Circle", "Cross", "Square",
    "L1", "R1", "L2", "R2", "RStickL", "RStickR", "RStickU", "RStickD", "LStickL", "LStickR", "LStickU", "LStickD"};

/** A press point's choices: p % of the travel as 255ths (at least 3: devices.c's range), so 12 % is today's 30. */
int PressOf(int percent)
{
    int v = percent * 255 / 100;
    return v < 3 ? 3 : v;
}

/** The trigger release's choices: p % as 255ths (20 % = 51). */
int ReleaseOf(int percent)
{
    return percent * 255 / 100;
}

/** The choice of @p n (0..@p count-1, values @p of(i + first)) nearest @p v. */
int Nearest(int v, int first, int count, int (*of)(int))
{
    int best = 0, d = 1 << 30;
    for (int i = 0; i < count; i++) {
        int e = of(i + first) - v;
        e = e < 0 ? -e : e;
        if (e < d)
            d = e, best = i;
    }
    return best;
}

/** The ePlatDevice's type name. */
/** Round C6: the keyboard's page: its tab, its rows, the Player values (-1 not used) and help. */
const char* const kKeyboardTabNames[1] = {"Settings"};
enum eKeyboardRow { kKbPlayer, kKbLayout, kKbKeys, kKbRestore, kKbRows };
const char* const kKbLabels[kKbRows] = {"Player", "Layout", "Keys", "Restore defaults"};
const char* const kKbHelp[kKbRows] = {"The player its keys control.", "Default or Pro. Taken at each event's start.",
                                      "The Keyboard tab.", "Player 1, Default."};
const int kKbPlayerValue[3] = {0, 1, -1};
const char* const kKbPlayerLabel[3] = {"Player 1", "Player 2", "Not used"};

/** The player interface (back-end interface 1). */
cBENewPlayerInterface* Players()
{
    return (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
}

const char* TypeName(int device)
{
    switch (PcCtlBadgeOf(device)) {
    case kPcCtlBadgeXbox:
        return "Xbox";
    case kPcCtlBadgePS:
        return "PlayStation";
    case kPcCtlBadgeSwitch:
        return "Switch";
    default:
        return "Gamepad";
    }
}

/** A trigger's press counter (CONTROLS.md 6.6): its physical presses (8 % of movement) and the game's (the level
 *  past the press point, through cInputPad::update's 3-update debounce). */
struct sPressCount {
    int game, debounce, gameCount;  ///< the game's held state, its updates left to ignore, its presses
    int tapped, taps;               ///< a physical press is down; the presses
    float low, high;                ///< the travel's lowest / highest point since the last change
};

void PressStep(sPressCount* c, float travel, float level)
{
    if (c->tapped) {
        c->high = travel > c->high ? travel : c->high;
        if (c->high - travel >= 0.08f || travel < 0.02f)
            c->tapped = 0, c->low = travel;
    } else {
        c->low = travel < c->low ? travel : c->low;
        if (travel - c->low >= 0.08f && travel > 0.02f)
            c->tapped = 1, c->high = travel, c->taps++;
    }
    int held = level > 0.0f;
    if (c->debounce > 0)
        c->debounce--;
    else if (held != c->game) {
        c->game = held, c->debounce = 3;
        c->gameCount += held;
    }
}

} // namespace

/** The controller page (see the file comment). */
struct cPCStateDevice : public cPCStateTabbedMenu {
    cPCStateDevice(cUIEngine* engine, const char* id, const char* title)
        : cPCStateTabbedMenu(engine, kStateController, title, "controller page", kTabNames, kTabCount), mHold(-1),
          mShownTab(-1), mBackSince(0), mBackDown(0), mView(0), mSelectDown(0), mForgetAsked(0), mHaveInfo(0), mBlank(false)
    {
        snprintf(mId, sizeof mId, "%s", id);
        memset(&mInfo, 0, sizeof mInfo);
        sPlatController list[16];
        for (int i = 0, n = PlatInputControllers(list, 16); i < n; i++)
            if (!strcmp(list[i].id, id))
                mInfo = list[i];
        memset(mTrig, 0, sizeof mTrig);
        memset(mCount, 0, sizeof mCount);
        memset(mTogether, 0, sizeof mTogether);
        memset(&mRaw, 0, sizeof mRaw);
        load();
    }

    virtual bool onInputBegin(cUIInput* input);
    virtual void onUpdate();
    virtual void onPreRender2D();
    virtual void onRender2D();

  protected:
    virtual int rowCount(int tab);
    virtual const char* rowLabel(int tab, int row);
    virtual int rowChoices(int tab, int row, sPlatChoice* out, int max, int* current);
    virtual bool rowWraps(int tab, int row);
    virtual bool rowActive(int tab, int row);
    virtual bool rowStaged(int tab, int row);
    virtual void changeRow(int tab, int row, const sPlatChoice& to);
    virtual bool rowSelectable(int tab, int row);
    virtual void selectRow(int tab, int row);
    virtual void rowHelp(int tab, int row, char* buf, int size);
    virtual bool pending();
    virtual void commit();
    virtual void discard() { mSet = mSaved; }
    virtual void submit() { hold(kPlatHoldNone); }
    virtual void onAnswer(bool yes);
    virtual cUIState* backState(int misc);
    virtual float valueShift() { return kNameShift; }
    virtual float valueBoxShift() { return kBoxShift; }
    virtual bool compactRows(float* bar, float* rightArrow)
    {
        bar[0] = kBarLeft, bar[1] = kBarRight, *rightArrow = kRightShift;
        return true;
    }

  private:
    /** The row (eRow) of tab @p tab's row @p row. */
    int rowOf(int tab, int row);
    /** The saved settings (controllers.ini's, through plat/input) into mSaved and mSet. */
    void load();
    /** Controller key @p key of @p s as controllers.ini writes it. */
    static void format(const PcDevSettings& s, const char* key, char* out, int size);
    /** The hold for the tab shown (ePlatHold), set when it changes. */
    void hold(int mode);
    /** The controller's sticks (lx ly rx ry) through the staged response. */
    void sticks(float* out);
    /** The right pane of Settings, Dead zones; the Test view. */
    void drawSettings(float x0, float y0, float x1, float y1, float alpha);
    void drawDeadZones(float x0, float y0, float x1, float y1, float alpha);
    void drawTest(float x0, float y0, float x1, float y1, float alpha);
    /** A stick's ring at (@p cx, @p cy), radius @p r: the dead zone, the outer edge, the raw and the game's dots. */
    void drawStick(float cx, float cy, float r, int stick, float alpha, bool detail);
    /** A trigger's bar in @p box: its travel, the press point and release, the game's held state. */
    void drawTrigger(const PcUiRect& box, int k, float alpha, bool counter);
    /** The face button at position @p face (ePlatFace) as the controller's family draws it, centred at (cx, cy). */
    void drawFace(float cx, float cy, float r, int face, bool on, float alpha);
    /** The family whose pictures the page shows (a fixed Button prompts setting's, else its prompts as staged, else
     *  its type), and in @p device the device whose face labels go with it. */
    int family(int* device);

    char mId[kPcDevIdMax];
    PcDevSettings mSaved, mSet;     ///< as applied, as staged
    sPlatController mInfo;          ///< the controller as plat/input lists it (each update)
    int mHold;                      ///< the hold set (ePlatHold), -1: none yet
    int mShownTab;                  ///< the tab the hold was set for
    unsigned int mBackSince;        ///< PcUiNowMs when the back button went down on Test (0: up)
    int mBackDown;
    int mView;                      ///< Test's column: 0 the PS2 values, 1 the actions
    int mSelectDown;                ///< Select held (its edge switches mView)
    int mForgetAsked;
    int mHaveInfo;
    bool mBlank;                    ///< the focus bar and the dashed line hidden (the Test tab)
    sPlatPadRaw mRaw;               ///< its inputs this update
    PcDevTrigger mTrig[2];          ///< the triggers through the staged settings (the page's own state)
    float mLevel[2];                ///< ... their levels this update
    sPressCount mCount[2];
    unsigned int mTogether[8];      ///< PcUiNowMs when another controller (by list index) last moved with this one
    char mTogetherName[8][kPcDevNameMax];
};

int cPCStateDevice::rowOf(int tab, int row)
{
    if (tab == kTabDeadZones)
        return kStick + row;
    if (tab != kTabSettings)
        return -1;
    if (row >= kSwap && !mInfo.twin[0])         // Swap only for a pair
        row++;
    return row;
}

int cPCStateDevice::rowCount(int tab)
{
    if (tab == kTabSettings)
        return mInfo.twin[0] ? 8 : 7;
    return tab == kTabDeadZones ? 9 : 0;
}

const char* cPCStateDevice::rowLabel(int tab, int row)
{
    static const char* const kLabels[] = {"Player", "Layout", "Vibration", "Button prompts", "Identify", "Forget",
                                          "Swap", "Restore defaults", "Stick response", "Left stick",
                                          "Right stick", "Outer edge", "L2 press point", "R2 press point",
                                          "Trigger release", "Trigger mode", "Restore defaults"};
    int r = rowOf(tab, row);
    return r >= 0 ? kLabels[r] : "";
}

int cPCStateDevice::rowChoices(int tab, int row, sPlatChoice* out, int max, int* current)
{
    int r = rowOf(tab, row), n = 0;
    *current = 0;
    if (max < 64)
        return 0;
    switch (r) {
    case kPlayer:
        for (; n < 5; n++) {
            snprintf(out[n].value, sizeof out[n].value, "%d", n);
            snprintf(out[n].label, sizeof out[n].label, "%s", kPlayerLabel[n]);
        }
        *current = mSet.player;
        return n;
    case kLayout:
        snprintf(out[0].value, sizeof out[0].value, "0");
        snprintf(out[0].label, sizeof out[0].label, "@098d2854");     // the game's Default
        snprintf(out[1].value, sizeof out[1].value, "1");
        snprintf(out[1].label, sizeof out[1].label, "@0896beef");     // ... Pro
        *current = mSet.layout != 0;
        return 2;
    case kVibration: {
        static const int kLevels[] = {100, 75, 50, 25, 0};
        for (; n < 5; n++) {
            snprintf(out[n].value, sizeof out[n].value, "%d", kLevels[n]);
            snprintf(out[n].label, sizeof out[n].label, kLevels[n] ? "%d %%" : "Off", kLevels[n]);
            if (kLevels[n] == mSet.vibration)
                *current = n;
        }
        return n;
    }
    case kPrompts:
        for (; n < 5; n++) {
            snprintf(out[n].value, sizeof out[n].value, "%d", n);
            snprintf(out[n].label, sizeof out[n].label, "%s", kPromptLabel[n]);
        }
        *current = mSet.prompts;
        return n;
    case kStick:
        snprintf(out[0].value, sizeof out[0].value, "0");
        snprintf(out[0].label, sizeof out[0].label, "PS2");
        snprintf(out[1].value, sizeof out[1].value, "1");
        snprintf(out[1].label, sizeof out[1].label, "Radial");
        *current = mSet.stick;
        return 2;
    case kLeftDz:
    case kRightDz:
        if (mSet.stick != kPcDevStickRadial) {  // the PS2's fixed curve
            snprintf(out[0].value, sizeof out[0].value, "-1");
            snprintf(out[0].label, sizeof out[0].label, "PS2");
            return 1;
        }
        for (; n <= 50; n++) {
            snprintf(out[n].value, sizeof out[n].value, "%d", n);
            snprintf(out[n].label, sizeof out[n].label, "%d %%", n);
        }
        *current = r == kLeftDz ? mSet.lsDeadzone : mSet.rsDeadzone;
        return n;
    case kOuter:
        for (; n <= 30; n++) {
            snprintf(out[n].value, sizeof out[n].value, "%d", n);
            snprintf(out[n].label, sizeof out[n].label, "%d %%", n);
        }
        *current = mSet.stickOuter;
        return n;
    case kL2:
    case kR2:
        for (; n < 60; n++) {
            snprintf(out[n].value, sizeof out[n].value, "%d", PressOf(n + 1));
            snprintf(out[n].label, sizeof out[n].label, "%d %%", n + 1);
        }
        *current = Nearest(r == kL2 ? mSet.l2Press : mSet.r2Press, 1, 60, PressOf);
        return n;
    case kRelease:
        for (; n <= 20; n++) {
            snprintf(out[n].value, sizeof out[n].value, "%d", ReleaseOf(n));
            snprintf(out[n].label, sizeof out[n].label, "%d %%", n);
        }
        *current = Nearest(mSet.triggerRelease, 0, 21, ReleaseOf);
        return n;
    case kMode:
        snprintf(out[0].value, sizeof out[0].value, "0");
        snprintf(out[0].label, sizeof out[0].label, "Threshold");
        snprintf(out[1].value, sizeof out[1].value, "1");
        snprintf(out[1].label, sizeof out[1].label, "Rapid");
        *current = mSet.triggerMode;
        return 2;
    default:
        out[0].value[0] = out[0].label[0] = 0;
        return 1;
    }
}

bool cPCStateDevice::rowWraps(int tab, int row)
{
    int r = rowOf(tab, row);
    return !(r == kLeftDz || r == kRightDz || r == kOuter || r == kL2 || r == kR2 || r == kRelease);
}

bool cPCStateDevice::rowActive(int tab, int row)
{
    int r = rowOf(tab, row);
    if (r == kLeftDz || r == kRightDz || r == kOuter)
        return mSet.stick == kPcDevStickRadial;     // Radial only (plat/input: the PS2's curve has its own)
    return r >= 0;
}

bool cPCStateDevice::rowStaged(int tab, int row)
{
    switch (rowOf(tab, row)) {
    case kPlayer:
        return mSet.player != mSaved.player;
    case kLayout:
        return mSet.layout != mSaved.layout;
    case kVibration:
        return mSet.vibration != mSaved.vibration;
    case kPrompts:
        return mSet.prompts != mSaved.prompts;
    case kStick:
        return mSet.stick != mSaved.stick;
    case kLeftDz:
        return mSet.lsDeadzone != mSaved.lsDeadzone;
    case kRightDz:
        return mSet.rsDeadzone != mSaved.rsDeadzone;
    case kOuter:
        return mSet.stickOuter != mSaved.stickOuter;
    case kL2:
        return mSet.l2Press != mSaved.l2Press;
    case kR2:
        return mSet.r2Press != mSaved.r2Press;
    case kRelease:
        return mSet.triggerRelease != mSaved.triggerRelease;
    case kMode:
        return mSet.triggerMode != mSaved.triggerMode;
    default:
        return false;
    }
}

void cPCStateDevice::changeRow(int tab, int row, const sPlatChoice& to)
{
    int v = atoi(to.value);
    switch (rowOf(tab, row)) {
    case kPlayer:
        mSet.player = v;
        break;
    case kLayout:
        mSet.layout = v;
        break;
    case kVibration:
        mSet.vibration = v;
        PlatInputControllerBuzz(mId, v);        // the strength, felt now (the mockup's test buzz)
        break;
    case kPrompts:
        mSet.prompts = v;
        break;
    case kStick:
        mSet.stick = v;
        break;
    case kLeftDz:
        mSet.lsDeadzone = v < 0 ? mSet.lsDeadzone : v;
        break;
    case kRightDz:
        mSet.rsDeadzone = v < 0 ? mSet.rsDeadzone : v;
        break;
    case kOuter:
        mSet.stickOuter = v;
        break;
    case kL2:
        mSet.l2Press = v;
        break;
    case kR2:
        mSet.r2Press = v;
        break;
    case kRelease:
        mSet.triggerRelease = v;
        break;
    case kMode:
        mSet.triggerMode = v;
        break;
    }
}

bool cPCStateDevice::rowSelectable(int tab, int row)
{
    int r = rowOf(tab, row);
    return r == kIdentify || r == kForget || r == kSwap || r == kRestoreSettings || r == kRestoreDeadZones;
}

void cPCStateDevice::selectRow(int tab, int row)
{
    PcDevSettings d;
    PcDevDefaults(&d);
    switch (rowOf(tab, row)) {
    case kIdentify:
        PlatInputControllerIdentify(mId);
        log("identify");
        break;
    case kForget: {
        char q[160];
        snprintf(q, sizeof q, "Forget %s's settings?", mInfo.name[0] ? mInfo.name : "this controller");
        mForgetAsked = 1;
        ask(q);
        break;
    }
    case kSwap:
        if (PlatInputControllerSwap(mId))
            log("the pair swapped");
        break;
    case kRestoreSettings:
        mSet.player = d.player, mSet.layout = d.layout, mSet.vibration = d.vibration, mSet.prompts = d.prompts;
        log("settings' defaults staged");
        break;
    case kRestoreDeadZones: {
        PcDevSettings keep = mSet;
        mSet = d;
        mSet.player = keep.player, mSet.layout = keep.layout, mSet.vibration = keep.vibration;
        mSet.prompts = keep.prompts;
        log("dead zones' defaults staged");
        break;
    }
    }
}

void cPCStateDevice::rowHelp(int tab, int row, char* buf, int size)
{
    switch (rowOf(tab, row)) {
    case kPlayer:
        snprintf(buf, size, "%s", kPlayerHelp[mSet.player]);
        return;
    case kLayout:
        snprintf(buf, size, "%s", mSet.layout ? "Hand plant on Triangle; the stick spins and flips."
                                              : "The PS2 default buttons.");
        return;
    case kVibration:
        snprintf(buf, size, "Rumble strength.");
        return;
    case kPrompts:
        snprintf(buf, size, "Auto: by its type.");
        return;
    case kIdentify:
        snprintf(buf, size, "Rumbles and blinks its light.");
        return;
    case kForget:
        snprintf(buf, size, "Drops its saved settings.");
        return;
    case kSwap:
        snprintf(buf, size, "Use the other one of this pair.");
        return;
    case kRestoreSettings:
    case kRestoreDeadZones:
        snprintf(buf, size, "The PS2 values.");
        return;
    case kStick:
        snprintf(buf, size, "PS2: the PS2 game's curve. Radial: round.");
        return;
    case kLeftDz:
        snprintf(buf, size, "Left stick: no movement below this.");
        return;
    case kRightDz:
        snprintf(buf, size, "Right stick: no movement below this.");
        return;
    case kOuter:
        snprintf(buf, size, "Full movement from this far before the edge.");
        return;
    case kL2:
        snprintf(buf, size, "L2 counts as pressed from here.");
        return;
    case kR2:
        snprintf(buf, size, "R2 counts as pressed from here.");
        return;
    case kRelease:
        snprintf(buf, size, "How far below the press point a trigger lets go.");
        return;
    case kMode:
        snprintf(buf, size, "Rapid: a press and a release on any movement of 8 %%.");
        return;
    default:
        snprintf(buf, size, "%s", tab == kTabTest ? "Reaches no one. Hold Previous to leave." : "");
    }
}

bool cPCStateDevice::pending()
{
    return memcmp(&mSet, &mSaved, sizeof mSet) != 0;
}

void cPCStateDevice::format(const PcDevSettings& s, const char* key, char* out, int size)
{
    static const char* const kStick[] = {"ps2", "radial"};
    static const char* const kMode[] = {"threshold", "rapid"};
    if (!strcmp(key, "player"))
        snprintf(out, size, "%s", kPlayerValue[s.player]);
    else if (!strcmp(key, "layout"))
        snprintf(out, size, "%s", s.layout ? "pro" : "default");
    else if (!strcmp(key, "vibration"))
        snprintf(out, size, "%d", s.vibration);
    else if (!strcmp(key, "prompts"))
        snprintf(out, size, "%s", kPromptValue[s.prompts]);
    else if (!strcmp(key, "stick_response"))
        snprintf(out, size, "%s", kStick[s.stick]);
    else if (!strcmp(key, "ls_deadzone"))
        snprintf(out, size, "%d", s.lsDeadzone);
    else if (!strcmp(key, "rs_deadzone"))
        snprintf(out, size, "%d", s.rsDeadzone);
    else if (!strcmp(key, "stick_outer"))
        snprintf(out, size, "%d", s.stickOuter);
    else if (!strcmp(key, "l2_press"))
        snprintf(out, size, "%d", s.l2Press);
    else if (!strcmp(key, "r2_press"))
        snprintf(out, size, "%d", s.r2Press);
    else if (!strcmp(key, "trigger_release"))
        snprintf(out, size, "%d", s.triggerRelease);
    else if (!strcmp(key, "trigger_mode"))
        snprintf(out, size, "%s", kMode[s.triggerMode]);
    else
        out[0] = 0;
}

const char* const kKeys[] = {"player", "layout", "vibration", "prompts", "stick_response", "ls_deadzone",
                             "rs_deadzone", "stick_outer", "l2_press", "r2_press", "trigger_release",
                             "trigger_mode"};

void cPCStateDevice::load()
{
    PcDevDefaults(&mSaved);
    char v[32];
    for (unsigned k = 0; k < sizeof kKeys / sizeof kKeys[0]; k++) {
        if (!PlatInputControllerGet(mId, kKeys[k], v, sizeof v))
            continue;
        int n = atoi(v);
        switch (k) {
        case 0:
            for (int i = 0; i < 5; i++)
                if (!strcmp(v, kPlayerValue[i]))
                    mSaved.player = i;
            break;
        case 1:
            mSaved.layout = !strcmp(v, "pro");
            break;
        case 2:
            mSaved.vibration = n;
            break;
        case 3:
            for (int i = 0; i < 5; i++)
                if (!strcmp(v, kPromptValue[i]))
                    mSaved.prompts = i;
            break;
        case 4:
            mSaved.stick = !strcmp(v, "radial") ? kPcDevStickRadial : kPcDevStickPS2;
            break;
        case 5:
            mSaved.lsDeadzone = n;
            break;
        case 6:
            mSaved.rsDeadzone = n;
            break;
        case 7:
            mSaved.stickOuter = n;
            break;
        case 8:
            mSaved.l2Press = n;
            break;
        case 9:
            mSaved.r2Press = n;
            break;
        case 10:
            mSaved.triggerRelease = n;
            break;
        case 11:
            mSaved.triggerMode = !strcmp(v, "rapid") ? kPcDevRapid : kPcDevThreshold;
            break;
        }
    }
    mSet = mSaved;
}

void cPCStateDevice::commit()
{
    for (unsigned k = 0; k < sizeof kKeys / sizeof kKeys[0]; k++) {
        char now[32], was[32];
        format(mSet, kKeys[k], now, sizeof now);
        format(mSaved, kKeys[k], was, sizeof was);
        if (strcmp(now, was) && !PlatInputControllerSet(mId, kKeys[k], now))
            log("%s = %s refused", kKeys[k], now);
    }
    load();
}

void cPCStateDevice::onAnswer(bool yes)
{
    if (!mForgetAsked)
        return;
    mForgetAsked = 0;
    if (yes && PlatInputControllerForget(mId)) {
        log("forgotten");
        load();
    }
}

cUIState* cPCStateDevice::backState(int)
{
    return PcNewControlsAt(mpEngine, 0, mId);
}

void cPCStateDevice::hold(int mode)
{
    if (mode == mHold)
        return;
    mHold = mode;
    PlatInputControllerHold(mId, mode);
}

void cPCStateDevice::sticks(float* out)
{
    const short* a = mRaw.axes;
    if (mSet.stick == kPcDevStickRadial) {
        PcDevStickRadial(a[0], a[1], mSet.lsDeadzone / 100.0f, mSet.stickOuter / 100.0f, &out[0], &out[1]);
        PcDevStickRadial(a[2], a[3], mSet.rsDeadzone / 100.0f, mSet.stickOuter / 100.0f, &out[2], &out[3]);
    } else {
        PcDevStickPs2(a[0], a[1], &out[0], &out[1]);
        PcDevStickPs2(a[2], a[3], &out[2], &out[3]);
    }
}

int cPCStateDevice::family(int* device)
{
    const char* fixed = PlatSetting("button_prompts");
    if (fixed && *fixed && strcmp(fixed, "auto"))   // one family for every prompt (the button help's too), its labels
        return PcPromptFamily(-1, device);
    static const int kByPrompts[] = {kPlatDeviceNone, kPlatDeviceXbox, kPlatDevicePS5, kPlatDeviceSwitch,
                                     kPlatDeviceNone};
    int d = kByPrompts[mSet.prompts];
    *device = d != kPlatDeviceNone ? d : mInfo.device != kPlatDeviceNone ? mInfo.device : kPlatDeviceXbox;
    return PcPromptDeviceFamily(*device);
}

/**
 * The Test tab's inputs: Select (the keyboard's Tab) switches the column; up / down / left / right and Confirm do
 * nothing there (no rows); back, L1 / R1 and Square as on any tab. The tested controller's own input never arrives
 * here (plat/input's hold): onUpdate reads it.
 */
bool cPCStateDevice::onInputBegin(cUIInput* input)
{
    if (tab() == kTabTest && !busy() && !asking()) {
        if (input->isSelect()) {
            mView = !mView;
            if (mpEngine->mpSound)
                mpEngine->mpSound->playSound(cUISoundInterface::kMenuNavHorizontal);
            return true;
        }
        if (input->isUp() || input->isDown() || input->isLeft() || input->isRight() || input->isNext()
            || input->isMisc())
            return true;
    }
    return cPCStateTabbedMenu::onInputBegin(input);
}

void cPCStateDevice::onUpdate()
{
    cPCStateTabbedMenu::onUpdate();
    sPlatController list[16];
    int n = PlatInputControllers(list, 16), me = -1;
    for (int i = 0; i < n && me < 0; i++)
        if (!strcmp(list[i].id, mId))
            me = i;
    if (me >= 0) {
        bool twin = (mInfo.twin[0] != 0) != (list[me].twin[0] != 0);
        mInfo = list[me];
        if (twin || !mHaveInfo)
            reopen(focusedRow());               // (Swap shows with a pair)
        mHaveInfo = 1;
    }
    if (tab() != mShownTab) {                   // the hold follows the tab
        mShownTab = tab();
        hold(tab() == kTabTest ? kPlatHoldAll : tab() == kTabDeadZones ? kPlatHoldSticks : kPlatHoldNone);
        mBackSince = 0;
        mBackDown = 1;                          // (a press already down when the tab opened does not count)
        if (tab() == kTabTest)
            setHelp("Reaches no one. Hold Previous to leave.");
    }
    PlatInputControllerRaw(mId, &mRaw);
    for (int k = 0; k < 2; k++) {
        int v = mRaw.axes[4 + k];
        mLevel[k] = PcDevTriggerRead(&mTrig[k], v, k ? mSet.r2Press : mSet.l2Press, mSet.triggerRelease,
                                     mSet.triggerMode);
        PressStep(&mCount[k], v / 32767.0f, mLevel[k]);
    }
    unsigned int now = PcUiNowMs();
    bool active = mRaw.buttons != 0;            // "Also moving": another controller's input in the same update
    for (int a = 0; a < 6; a++)
        active = active || mRaw.axes[a] > 8192 || mRaw.axes[a] < -8192;
    for (int i = 0, k = 0; i < n && k < 8; i++) {
        if (i == me || !list[i].open)
            continue;
        sPlatPadRaw other;
        bool moving = PlatInputControllerRaw(list[i].id, &other) && other.buttons != 0;
        for (int a = 0; a < 6 && !moving; a++)
            moving = other.axes[a] > 8192 || other.axes[a] < -8192;
        if (active && moving) {
            mTogether[k] = now ? now : 1;
            snprintf(mTogetherName[k], sizeof mTogetherName[k], "%s", list[i].name);
        }
        k++;
    }
    if (tab() != kTabTest || asking())
        return;
    const int back = !strcmp(PlatSetting("menu_back"), "circle") ? kPlatPadEast : kPlatPadNorth;
    bool down = (mRaw.buttons >> back) & 1, select = (mRaw.buttons >> kPlatPadBack) & 1;
    if (select && !mSelectDown)
        mView = !mView;
    mSelectDown = select;
    if (!down) {
        mBackDown = 0;
        mBackSince = 0;
    } else if (!mBackDown) {
        mBackDown = 1;
        mBackSince = now ? now : 1;
    } else if (mBackSince && now - mBackSince >= (unsigned int)kHoldBackMs) {
        mBackSince = 0;                         // held 1 s: Dead zones (the button idle until released)
        log("back held: Dead zones");
        if (mpEngine->mpSound)
            mpEngine->mpSound->playSound(cUISoundInterface::kMenuNavHorizontal);
        setTab(kTabDeadZones);
    }
}

/** The Test tab has no rows: no focus bar, no dashed line (shown again on the other tabs). */
void cPCStateDevice::onPreRender2D()
{
    cPCStateTabbedMenu::onPreRender2D();
    bool test = tab() == kTabTest;
    if (!mpScreen || test == mBlank)
        return;
    mBlank = test;
    cUIThing* parts[2] = {mpScreen->getObjectByHashName(GetHashValue32("hl")),
                          mpScreen->getObjectByHashName(0x0e75f658u)};     // 11my_rules' dashed line (kColumnLine)
    for (int i = 0; i < 2; i++)
        if (parts[i])
            parts[i]->setVisible(!test);
}

void cPCStateDevice::onRender2D()
{
    cPCStateTabbedMenu::onRender2D();
    if (!mpScreen || asking() || !PcUiAssetsLoad())
        return;
    float box[4], column, alpha = 0.0f;
    cUIThing* help = mpScreen->getObjectByHashName(GetHashValue32("rule help"));
    alpha = help ? help->mColour.A : 1.0f;      // the rows' fade (the screen's keyframes)
    (void)box;
    (void)column;
    if (alpha <= 0.01f)
        return;
    PcUiBegin();
    PcUiText(PcCtlX(kNameRight), PcCtlY(kNameY) - 15.0f, 30.0f, PcUiAlpha(0xFFDCE6EFu, alpha), mInfo.name,
             kPcUiAlignRight | kPcUiBold | kPcUiShadow);   // (the title plate reads Controller, as the mockup)
    float right = PcUiWidth() - PcCtlLen(kViewMargin);    // (no wider than at 16:9: wider windows add margin)
    const float cap = tab() == kTabTest ? PcCtlX(kTestLeft) + kTestMaxWidth : PcCtlX(kViewLeft) + kViewMaxWidth;
    right = right > cap ? cap : right;
    const float y0 = PcCtlY(kViewTop), y1 = PcCtlY(kViewBottom);
    if (tab() != kTabTest) {                    // the view's panel (the Test tab draws its own two)
        const PcUiRect r = {PcCtlX(kViewLeft), y0, right - PcCtlX(kViewLeft), y1 - y0};
        PcUiBox(r, PcUiAlpha(kPcCtlPanel, alpha), PcUiAlpha(kPcCtlPanel, alpha), false, 10.0f, 0, 0.0f);
    }
    if (tab() == kTabTest)
        drawTest(PcCtlX(kTestLeft), y0, right, y1, alpha);
    else if (tab() == kTabDeadZones)
        drawDeadZones(PcCtlX(kViewLeft), y0, right, y1, alpha);
    else
        drawSettings(PcCtlX(kViewLeft), y0, right, y1, alpha);
    if (tab() == kTabTest) {                    // the hold's ring on the back prompt, the Select line beside it
        float b[4];
        if (buttonLine(1, b)) {
            const float cx = PcCtlX((b[0] + b[2]) * 0.5f), cy = PcCtlY((b[1] + b[3]) * 0.5f);
            const float r = PcCtlLen((b[3] - b[1]) * 0.5f) + 6.0f;
            if (mBackSince) {
                unsigned int ms = PcUiNowMs() - mBackSince;
                float t = (float)(int)(ms > (unsigned int)kHoldBackMs ? kHoldBackMs : ms) / (float)kHoldBackMs;
                static const float kRing[24][2] = {    // sin, cos of k x 15 degrees (no libm: x87 on this host)
                    {0.0f, 1.0f},       {0.2588f, 0.9659f},  {0.5f, 0.8660f},    {0.7071f, 0.7071f},
                    {0.8660f, 0.5f},    {0.9659f, 0.2588f},  {1.0f, 0.0f},       {0.9659f, -0.2588f},
                    {0.8660f, -0.5f},   {0.7071f, -0.7071f}, {0.5f, -0.8660f},   {0.2588f, -0.9659f},
                    {0.0f, -1.0f},      {-0.2588f, -0.9659f}, {-0.5f, -0.8660f}, {-0.7071f, -0.7071f},
                    {-0.8660f, -0.5f},  {-0.9659f, -0.2588f}, {-1.0f, 0.0f},     {-0.9659f, 0.2588f},
                    {-0.8660f, 0.5f},   {-0.7071f, 0.7071f}, {-0.5f, 0.8660f},   {-0.2588f, 0.9659f}};
                for (int k = 0; k < 24; k++)        // the ring fills clockwise from the top
                    if ((float)k < t * 24.0f)
                        PcUiCircle(cx + r * kRing[k][0], cy - r * kRing[k][1], 4.0f, PcUiAlpha(kPcUiOrange, alpha),
                                   0, 0.0f);
            }
            float c[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            if (buttonLine(0, c) || c[2] > c[0]) {  // the cross line's slot (no row to select on Test)
                const float gx = PcCtlX(c[0]), gy = PcCtlY((c[1] + c[3]) * 0.5f);
                float w = PcUiGlyph(gx, gy, PcCtlLen(c[3] - c[1]), kPcUiView, alpha);
                PcUiText(gx + w + 8.0f, gy - 14.0f, 28.0f, PcUiAlpha(kPcCtlHelpInk, alpha), mView ? "Values" : "Actions",
                         0);
            }
        }
    }
    PcUiEnd();
}

void cPCStateDevice::drawSettings(float x0, float y0, float x1, float y1, float alpha)
{
    const float w = x1 - x0, ow = w * 0.62f > 330.0f ? 330.0f : w * 0.62f;
    PcCtlOutline(x0 + (w - ow) * 0.5f, y0 + 6.0f, ow, 0xFFEBDCCFu, 0xFF553A1Cu, alpha * 0.9f);
    int device;
    family(&device);
    PcCtlBadge(x0 + (w - 84.0f) * 0.5f, y0 + 6.0f + ow * 0.26f, 62.0f, PcCtlBadgeOf(mInfo.device), alpha);
    char id[16], role[24];
    snprintf(id, sizeof id, "%04X:%04X", mInfo.vid, mInfo.pid);
    snprintf(role, sizeof role, "%s", mInfo.player == 0 ? "Player 1" : mInfo.player == 1 ? "Player 2" : "Not used");
    const char* conn = !mInfo.connected ? "Not connected"
                       : mInfo.isVirtual ? "Virtual" : mInfo.wireless > 0 ? "Wireless" : mInfo.wireless == 0 ? "USB"
                                                                                                          : "Unknown";
    const char* facts[5][2] = {{"Type", TypeName(mInfo.device)}, {"Connection", conn},
                               {"Back end", mInfo.backend[0] ? mInfo.backend : "-"}, {"ID", id}, {"Now", role}};
    float y = y0 + 6.0f + ow * 0.6f + 18.0f;
    const float line = (y1 - y) / 5.0f > 44.0f ? 44.0f : (y1 - y) / 5.0f, size = line * 0.72f;
    for (int k = 0; k < 5; k++, y += line) {
        PcUiText(x0 + w * 0.47f, y, size, PcUiAlpha(kPcUiMuted, alpha), facts[k][0], kPcUiAlignRight | kPcUiShadow);
        PcUiText(x0 + w * 0.47f + 22.0f, y, size, PcUiAlpha(kPcUiInk, alpha), facts[k][1], kPcUiShadow);
    }
}

void cPCStateDevice::drawStick(float cx, float cy, float r, int stick, float alpha, bool detail)
{
    const float o = mSet.stick == kPcDevStickRadial ? mSet.stickOuter / 100.0f : 0.0f;
    PcUiCircle(cx, cy, r, PcUiAlpha(0xFFF8F1E9u, alpha), PcUiAlpha(0xFF553A1Cu, alpha), 3.0f);
    if (mSet.stick == kPcDevStickRadial) {
        const float dz = (stick ? mSet.rsDeadzone : mSet.lsDeadzone) / 100.0f;
        if (dz > 0.0f)
            PcUiCircle(cx, cy, r * dz, PcUiAlpha(0xFFAE8F6Fu, alpha), 0, 0.0f);
        if (o > 0.0f)
            PcUiCircle(cx, cy, r * (1.0f - o), 0, PcUiAlpha(0xFF0B43A8u, alpha), 2.0f);
    } else {                                    // the PS2's dead square: 96 of 256 steps per axis
        const float d = 0.375f * r;
        const PcUiRect v = {cx - d, cy - r * 0.92f, 2.0f * d, 1.84f * r}, h = {cx - r * 0.92f, cy - d, 1.84f * r, 2.0f * d};
        PcUiBox(v, PcUiAlpha(0x80CFB79Du, alpha), PcUiAlpha(0x80CFB79Du, alpha), false, 0.0f, 0, 0.0f);
        PcUiBox(h, PcUiAlpha(0x80CFB79Du, alpha), PcUiAlpha(0x80CFB79Du, alpha), false, 0.0f, 0, 0.0f);
        const PcUiRect c = {cx - d, cy - d, 2.0f * d, 2.0f * d};
        PcUiBox(c, PcUiAlpha(0xFFAE8F6Fu, alpha), PcUiAlpha(0xFFAE8F6Fu, alpha), false, 0.0f, 0, 0.0f);
    }
    float g[4];
    sticks(g);
    const float rx = mRaw.axes[2 * stick] / 32767.0f, ry = mRaw.axes[2 * stick + 1] / 32767.0f;
    const float gx = g[2 * stick], gy = g[2 * stick + 1];
    PcUiCircle(cx + rx * r, cy + ry * r, r * 0.07f + 2.0f, PcUiAlpha(0xFFFFFFFFu, alpha), PcUiAlpha(0xFF10151Du, alpha),
               2.0f);
    PcUiCircle(cx + gx * r, cy + gy * r, r * 0.09f + 2.0f, PcUiAlpha(0xFF1D67E1u, alpha), PcUiAlpha(0xFF10151Du, alpha),
               2.0f);
    if (!detail)
        return;
    char buf[32];
    snprintf(buf, sizeof buf, "%+.2f  %+.2f", (double)gx, (double)-gy);
    PcUiText(cx, cy + r + 8.0f, 26.0f, PcUiAlpha(kPcUiInk, alpha), buf, kPcUiAlignCentre | kPcUiShadow);
    PcUiText(cx, cy - r - 36.0f, 28.0f, PcUiAlpha(kPcUiInk, alpha), stick ? "Right stick" : "Left stick",
             kPcUiAlignCentre | kPcUiShadow);
}

void cPCStateDevice::drawTrigger(const PcUiRect& box, int k, float alpha, bool counter)
{
    const float travel = mRaw.axes[4 + k] / 32767.0f;
    const int press = k ? mSet.r2Press : mSet.l2Press;
    PcUiBox(box, PcUiAlpha(0xFFF8F1E9u, alpha), PcUiAlpha(0xFFF8F1E9u, alpha), false, 4.0f, PcUiAlpha(0xFF553A1Cu, alpha),
            3.0f);
    const PcUiRect fill = {box.x + 3.0f, box.y + 3.0f, (box.w - 6.0f) * (travel < 0.0f ? 0.0f : travel), box.h - 6.0f};
    const unsigned int on = mCount[k].game ? 0xFF1D67E1u : 0xFFAE8F6Fu;
    if (fill.w > 0.0f)
        PcUiBox(fill, PcUiAlpha(on, alpha), PcUiAlpha(on, alpha), false, 3.0f, 0, 0.0f);
    if (mSet.triggerMode == kPcDevThreshold) {  // the press point, and the release below it
        const float px = box.x + box.w * (float)press / 255.0f;
        const PcUiRect mark = {px - 2.0f, box.y - 6.0f, 4.0f, box.h + 12.0f};
        PcUiBox(mark, PcUiAlpha(0xFF10151Du, alpha), PcUiAlpha(0xFF10151Du, alpha), false, 0.0f, 0, 0.0f);
        if (mSet.triggerRelease > 0) {
            int lo = press - mSet.triggerRelease;
            const float rx = box.x + box.w * (float)(lo < 0 ? 0 : lo) / 255.0f;
            const PcUiRect rel = {rx - 2.0f, box.y + 4.0f, 4.0f, box.h - 8.0f};
            PcUiBox(rel, PcUiAlpha(0xFF0B43A8u, alpha), PcUiAlpha(0xFF0B43A8u, alpha), false, 0.0f, 0, 0.0f);
        }
    }
    if (!counter)
        return;
    char buf[48];
    snprintf(buf, sizeof buf, "%d %%   taps %d   game %d", (int)(travel * 100.0f + 0.5f), mCount[k].taps,
             mCount[k].gameCount);
    PcUiText(box.x + box.w * 0.5f, box.y + box.h + 8.0f, 24.0f, PcUiAlpha(kPcUiInk, alpha), buf,
             kPcUiAlignCentre | kPcUiShadow);
    PcUiText(box.x + box.w * 0.5f, box.y - 36.0f, 28.0f, PcUiAlpha(kPcUiInk, alpha), k ? "R2" : "L2",
             kPcUiAlignCentre | kPcUiShadow);
}

void cPCStateDevice::drawDeadZones(float x0, float y0, float x1, float y1, float alpha)
{
    const float w = x1 - x0, h = y1 - y0, text = w * 0.05f < 26.0f ? (w * 0.05f < 20.0f ? 20.0f : w * 0.05f) : 26.0f;
    float r = w * 0.19f;
    r = r > h * 0.24f ? h * 0.24f : r;
    const float cy = y0 + text + 18.0f + r;
    for (int k = 0; k < 2; k++) {
        const float cx = x0 + w * (k ? 0.75f : 0.25f);
        PcUiText(cx, y0 + 4.0f, text, PcUiAlpha(kPcUiInk, alpha), k ? "Right stick" : "Left stick",
                 kPcUiAlignCentre | kPcUiShadow);
        drawStick(cx, cy, r, k, alpha, false);
        float g[4];
        sticks(g);
        char buf[32];
        snprintf(buf, sizeof buf, "%+.2f  %+.2f", (double)g[2 * k], (double)-g[2 * k + 1]);
        PcUiText(cx, cy + r + 6.0f, text * 0.9f, PcUiAlpha(kPcUiSoft, alpha), buf, kPcUiAlignCentre | kPcUiShadow);
    }
    const float tw = w * 0.4f, ty = cy + r + 6.0f + text + 40.0f;
    for (int k = 0; k < 2; k++) {               // the triggers: the name, the bar, its travel and the press counter
        const float cx = x0 + w * (k ? 0.75f : 0.25f);
        const PcUiRect bar = {cx - tw * 0.5f, ty, tw, 26.0f};
        PcUiText(cx, ty - text - 8.0f, text, PcUiAlpha(kPcUiInk, alpha), k ? "R2" : "L2", kPcUiAlignCentre | kPcUiShadow);
        drawTrigger(bar, k, alpha, false);
        char a[24], b[40];
        snprintf(a, sizeof a, "%d %%", (int)(mRaw.axes[4 + k] / 327.67f + 0.5f));
        snprintf(b, sizeof b, "taps %d  game %d", mCount[k].taps, mCount[k].gameCount);
        PcUiText(cx, ty + 34.0f, text * 0.9f, PcUiAlpha(kPcUiSoft, alpha), a, kPcUiAlignCentre | kPcUiShadow);
        PcUiText(cx, ty + 34.0f + text, text * 0.9f, PcUiAlpha(kPcUiSoft, alpha), b, kPcUiAlignCentre | kPcUiShadow);
    }
}

void cPCStateDevice::drawFace(float cx, float cy, float r, int face, bool on, float alpha)
{
    int device, fam = family(&device);
    int label = PlatInputFaceLabel(device, face);
    float uv[4], aspect = 1.0f;
    PcUiCircle(cx, cy, r, PcUiAlpha(on ? 0xFF1D67E1u : 0xFF362F2Bu, alpha), PcUiAlpha(0xFF000000u, alpha), 2.0f);
    if (label > 0 && PcUiFamilyCell(fam, (label - 1) & 3, uv, &aspect)) {
        const PcUiRect ir = {cx - r * 0.8f, cy - r * 0.8f, r * 1.6f, r * 1.6f};
        PcUiImage(ir, uv, PcUiAlpha(0xFFFFFFFFu, on ? alpha : alpha * 0.75f), 0.0f, false);
        return;
    }
    static const char* const kText[9] = {"?", "A", "B", "X", "Y", "X", "O", "[]", "/\\"};
    PcUiText(cx, cy - r * 0.6f, r * 1.2f, PcUiAlpha(on ? 0xFF10151Du : 0xFFF5EEE8u, alpha),
             kText[label >= 0 && label < 9 ? label : 0], kPcUiAlignCentre | kPcUiBold);
}

void cPCStateDevice::drawTest(float x0, float y0, float x1, float y1, float alpha)
{
    const unsigned int panel = kPcCtlPanel;
    const float W = x1 - x0, H = y1 - y0, padW = W * 0.58f, colX = x0 + padW + 16.0f, colW = x1 - colX;
    const PcUiRect left = {x0, y0, padW, H}, col = {colX, y0, colW, H};
    PcUiBox(left, PcUiAlpha(panel, alpha), PcUiAlpha(panel, alpha), false, 10.0f, 0, 0.0f);
    PcUiBox(col, PcUiAlpha(panel, alpha), PcUiAlpha(panel, alpha), false, 10.0f, 0, 0.0f);
    // the controller: its outline, shoulders and triggers above, d-pad, faces, Select / Start, the sticks
    const float strip = 76.0f;                  // the status lines under the drawing
    float s = padW / 760.0f;                    // the mockup's 760 x 400 drawing
    s = s * 400.0f > H - strip ? (H - strip) / 400.0f : s;
    const float ox = x0 + (padW - 760.0f * s) * 0.5f, oy = y0 + 4.0f;
    PcCtlOutline(ox + 50.0f * s, oy + 40.0f * s, 650.0f * s, 0xFFEBDCCFu, 0xFF553A1Cu, alpha);
    const unsigned long long b = mRaw.buttons;
    const unsigned int ink = PcUiAlpha(0xFFF5EEE8u, alpha), dark = PcUiAlpha(0xFF362F2Bu, alpha);
    const unsigned int lit = PcUiAlpha(0xFF1D67E1u, alpha), edge = PcUiAlpha(0xFF000000u, alpha);
    struct {
        int button;
        float x, y, w, h;
        const char* label;
    } const rects[] = {{kPlatPadLeftShoulder, 130, 16, 90, 26, "L1"}, {kPlatPadRightShoulder, 520, 16, 90, 26, "R1"},
                       {kPlatPadDpadUp, 170, 128, 30, 30, ""},       {kPlatPadDpadDown, 170, 188, 30, 30, ""},
                       {kPlatPadDpadLeft, 140, 158, 30, 30, ""},     {kPlatPadDpadRight, 200, 158, 30, 30, ""},
                       {kPlatPadBack, 290, 120, 70, 22, "Select"},   {kPlatPadStart, 380, 120, 70, 22, "Start"}};
    for (unsigned k = 0; k < sizeof rects / sizeof rects[0]; k++) {
        const bool on = (b >> rects[k].button) & 1;
        const PcUiRect r = {ox + rects[k].x * s, oy + rects[k].y * s, rects[k].w * s, rects[k].h * s};
        PcUiBox(r, on ? lit : dark, on ? lit : dark, false, 6.0f * s, edge, 2.0f);
        if (rects[k].label[0])
            PcUiText(r.x + r.w * 0.5f, r.y + r.h * 0.5f - 8.0f * s, 16.0f * s, on ? edge : ink, rects[k].label,
                     kPcUiAlignCentre | kPcUiBold);
    }
    for (int k = 0; k < 2; k++) {               // the triggers' bars (the press point, the game's held state)
        const PcUiRect bar = {ox + (k ? 520.0f : 130.0f) * s, oy + 48.0f * s, 90.0f * s, 16.0f * s};
        drawTrigger(bar, k, alpha, false);
        PcUiText(k ? bar.x + bar.w + 8.0f : bar.x - 8.0f, bar.y - 4.0f, 20.0f * s + 4.0f, ink, k ? "R2" : "L2",
                 (k ? kPcUiAlignLeft : kPcUiAlignRight) | kPcUiShadow);
    }
    const float fr = 17.0f * s;                 // the faces by position
    drawFace(ox + 560.0f * s, oy + 128.0f * s, fr, kPlatFaceNorth, (b >> kPlatPadNorth) & 1, alpha);
    drawFace(ox + 560.0f * s, oy + 198.0f * s, fr, kPlatFaceSouth, (b >> kPlatPadSouth) & 1, alpha);
    drawFace(ox + 525.0f * s, oy + 163.0f * s, fr, kPlatFaceWest, (b >> kPlatPadWest) & 1, alpha);
    drawFace(ox + 595.0f * s, oy + 163.0f * s, fr, kPlatFaceEast, (b >> kPlatPadEast) & 1, alpha);
    for (int k = 0; k < 2; k++) {               // the sticks (a click lights the ring)
        const float cx = ox + (k ? 470.0f : 270.0f) * s, cy = oy + 250.0f * s;
        if ((b >> (k ? kPlatPadRightStick : kPlatPadLeftStick)) & 1)
            PcUiCircle(cx, cy, 52.0f * s, lit, 0, 0.0f);
        drawStick(cx, cy, 46.0f * s, k, alpha, false);
    }
    char who[64];
    snprintf(who, sizeof who, "%s", mInfo.player == 0 ? "Drives Player 1" : mInfo.player == 1 ? "Drives Player 2"
                                                                                               : "Not used");
    const float centre = x0 + padW * 0.5f, sy = y1 - strip + 4.0f;
    PcUiText(centre, sy, 30.0f, PcUiAlpha(mInfo.player >= 0 ? kPcUiLime : kPcUiMuted, alpha), who,
             kPcUiAlignCentre | kPcUiShadow);
    char also[160];
    int n = 0;
    also[0] = 0;
    for (int k = 0; k < 8; k++)
        if (mTogether[k] && PcUiNowMs() - mTogether[k] < 600u)
            n += snprintf(also + n, sizeof also - n, "%s%s", n ? ", " : "Also moving: ", mTogetherName[k]);
    if (n)
        PcUiText(centre, sy + 34.0f, 26.0f, PcUiAlpha(kPcUiAmber, alpha), also, kPcUiAlignCentre | kPcUiShadow);
    // what the game gets
    float v[kPlatInputValues], st[4];
    sticks(st);
    PlatInputPadValues(&mRaw, mLevel, st, v);
    const float tx = colX + 16.0f, size = 24.0f;
    PcUiText(tx, y0 + 12.0f, 28.0f, PcUiAlpha(kPcUiInk, alpha),
             mView ? (mSet.layout ? "The game gets: actions (Pro)" : "The game gets: actions (Default)")
                   : "The game gets: PS2 values", kPcUiShadow);
    const float top = y0 + 52.0f;
    if (!mView) {
        const float rowH = (H - 60.0f) / 12.0f, half = (colW - 32.0f) * 0.5f;
        for (int k = 0; k < kPlatInputValues; k++) {
            const float x = tx + (k / 12) * half, y = top + (k % 12) * rowH;
            const float bw = half * 0.42f, bx = x + half * 0.44f;
            PcUiText(x, y, size, PcUiAlpha(kPcUiSoft, alpha), kValueNames[k], 0);
            const PcUiRect bg = {bx, y + 3.0f, bw, rowH * 0.6f};
            PcUiBox(bg, PcUiAlpha(0xFF6B5030u, alpha), PcUiAlpha(0xFF6B5030u, alpha), false, 2.0f, 0, 0.0f);
            float f = v[k] < 0.0f ? 0.0f : v[k] > 1.0f ? 1.0f : v[k];
            if (f > 0.0f) {
                const PcUiRect fg = {bx, y + 3.0f, bw * f, rowH * 0.6f};
                PcUiBox(fg, lit, lit, false, 2.0f, 0, 0.0f);
            }
        }
        return;
    }
    // the actions in the layout (Default / Pro), from the 24 values as the game's control maps read them
    const bool pro = mSet.layout != 0;
    float turn = (v[4] > v[21] ? v[4] : v[21]) - (v[5] > v[20] ? v[5] : v[20]);
    float tilt = (v[6] > v[22] ? v[6] : v[22]) - (v[7] > v[23] ? v[7] : v[23]);
    int grab = (v[12] > 0.0f) | (v[14] > 0.0f) << 1 | (v[13] > 0.0f) << 2 | (v[15] > 0.0f) << 3;
    const struct {
        const char* name;
        float value;
    } acts[] = {{"Steer", turn},
                {"Crouch", v[6] > v[22] ? v[6] : v[22]},
                {"Brake", v[7] > v[23] ? v[7] : v[23]},
                {"Prewind spin", pro ? turn : v[4] - v[5]},
                {"Prewind flip", pro ? tilt : v[6] - v[7]},
                {"Spin (air)", pro ? 0.0f : v[4] - v[5]},
                {"Flip (air)", pro ? 0.0f : v[6] - v[7]},
                {"Air adjust L-R", pro ? turn : v[21] - v[20]},
                {"Air adjust F-B", pro ? tilt : v[22] - v[23]},
                {"Board press", v[18] - v[19]},
                {"Pivot", v[17] - v[16]},
                {"Jump", v[10]},
                {"Boost / Tweak", v[11]},
                {"Hand plant", pro ? v[8] : v[9]},
                {"Punch left", v[12] > v[14] ? v[12] : v[14]},
                {"Punch right", v[13] > v[15] ? v[13] : v[15]}};
    const int count = sizeof acts / sizeof acts[0];
    const float rowH = (H - 60.0f) / (count + 1), bw = colW * 0.42f, mid = colX + colW * 0.52f + bw * 0.5f;
    for (int k = 0; k <= count; k++) {
        const float y = top + k * rowH;
        PcUiText(tx, y, size * 0.92f, PcUiAlpha(kPcUiSoft, alpha), k < count ? acts[k].name : "Grab (trick)", 0);
        if (k == count) {
            char g[16];
            snprintf(g, sizeof g, grab ? "Trick %d" : "none", grab);
            PcUiText(mid - bw * 0.5f, y, size * 0.92f, PcUiAlpha(kPcUiInk, alpha), g, 0);
            break;
        }
        const PcUiRect bg = {mid - bw * 0.5f, y + 3.0f, bw, rowH * 0.62f};
        PcUiBox(bg, PcUiAlpha(0xFF6B5030u, alpha), PcUiAlpha(0xFF6B5030u, alpha), false, 2.0f, 0, 0.0f);
        float f = acts[k].value < -1.0f ? -1.0f : acts[k].value > 1.0f ? 1.0f : acts[k].value;
        if (f != 0.0f) {
            const PcUiRect fg = {f > 0.0f ? mid : mid + bw * 0.5f * f, y + 3.0f, bw * 0.5f * (f > 0.0f ? f : -f),
                                 rowH * 0.62f};
            PcUiBox(fg, lit, lit, false, 2.0f, 0, 0.0f);
        }
        const PcUiRect zero = {mid - 1.0f, y + 1.0f, 2.0f, rowH * 0.62f + 4.0f};
        PcUiBox(zero, PcUiAlpha(kPcUiInk, alpha), PcUiAlpha(kPcUiInk, alpha), false, 0.0f, 0, 0.0f);
    }
}

/** A new controller page for controller @p id (the Controls page's Controllers tab). */
/** Round C6: the keyboard's page (see the file comment). */
struct cPCStateKeyboardPage : public cPCStateTabbedMenu {
    explicit cPCStateKeyboardPage(cUIEngine* engine)
        : cPCStateTabbedMenu(engine, kStateController, "Controller", "keyboard page", kKeyboardTabNames, 1)
    {
        mSavedPlayer = mPlayer = PlatInputKeyboardPlayer();
        mSavedLayout = mLayout = PlatInputKeyboardLayout();
        if (mSavedLayout < 0) {                 // not set yet: the game's row of its player (adopted at the start)
            cBENewPlayerInterface* players = Players();
            mSavedLayout = mLayout = players && players->getControllerMapping(mPlayer > 0 ? 1 : 0) != 0;
            mUnset = true;
        } else {
            mUnset = false;
        }
    }

    virtual void onRender2D();

  protected:
    virtual int rowCount(int) { return kKbRows; }
    virtual const char* rowLabel(int, int row) { return kKbLabels[row]; }
    virtual int rowChoices(int, int row, sPlatChoice* out, int max, int* current)
    {
        int n = 0;
        *current = 0;
        if (max < 3 || row > kKbLayout)
            return 0;
        for (; n < (row == kKbPlayer ? 3 : 2); n++) {
            const int v = row == kKbPlayer ? kKbPlayerValue[n] : n;
            snprintf(out[n].value, sizeof out[n].value, "%d", v);
            snprintf(out[n].label, sizeof out[n].label, "%s", row == kKbPlayer ? kKbPlayerLabel[n]
                                                                : n ? "Pro" : "Default");
            if (v == (row == kKbPlayer ? mPlayer : mLayout))
                *current = n;
        }
        return n;
    }
    virtual bool rowStaged(int, int row)
    {
        return row == kKbPlayer ? mPlayer != mSavedPlayer : row == kKbLayout && mLayout != mSavedLayout;
    }
    virtual void changeRow(int, int row, const sPlatChoice& to)
    {
        (row == kKbPlayer ? mPlayer : mLayout) = atoi(to.value);
    }
    virtual bool rowSelectable(int, int row) { return row >= kKbKeys; }
    virtual void selectRow(int, int row)
    {
        if (row == kKbKeys) {
            forward();                          // (asks "Apply changes?" first when something is staged)
            return;
        }
        mPlayer = 0;                            // Restore defaults (staged)
        mLayout = 0;
        refresh();
    }
    virtual void rowHelp(int, int row, char* buf, int size) { snprintf(buf, size, "%s", kKbHelp[row]); }
    virtual bool pending() { return mPlayer != mSavedPlayer || mLayout != mSavedLayout; }
    virtual void commit()
    {
        if (mPlayer != mSavedPlayer)
            PlatInputSetKeyboardPlayer(mPlayer);
        if (mLayout != mSavedLayout || mUnset)
            PlatInputSetKeyboardLayout(mLayout);
        mSavedPlayer = mPlayer;
        mSavedLayout = mLayout;
        mUnset = false;
    }
    virtual void discard()
    {
        mPlayer = mSavedPlayer;
        mLayout = mSavedLayout;
    }
    virtual void submit() {}
    virtual cUIState* backState(int) { return PcNewControlsAt(mpEngine, 0, "keyboard"); }
    virtual cUIState* forwardState() { return PcNewControlsAt(mpEngine, 2, 0); }    // the Keyboard tab
    virtual float valueShift() { return kNameShift; }
    virtual float valueBoxShift() { return kBoxShift; }
    virtual bool compactRows(float* bar, float* rightArrow)
    {
        bar[0] = kBarLeft, bar[1] = kBarRight, *rightArrow = kRightShift;
        return true;
    }

  private:
    int mPlayer, mSavedPlayer;      ///< staged, saved (-1 not used, 0, 1)
    int mLayout, mSavedLayout;      ///< staged, saved (0 Default, 1 Pro)
    bool mUnset;                    ///< the layout not set yet (shown: the game's row; applying writes it)
};

void cPCStateKeyboardPage::onRender2D()
{
    cPCStateTabbedMenu::onRender2D();
    if (!mpScreen || asking() || !PcUiAssetsLoad())
        return;
    cUIThing* help = mpScreen->getObjectByHashName(GetHashValue32("rule help"));
    const float alpha = help ? help->mColour.A : 1.0f;
    if (alpha <= 0.01f)
        return;
    PcUiBegin();
    PcUiText(PcCtlX(kNameRight), PcCtlY(kNameY) - 15.0f, 30.0f, PcUiAlpha(0xFFDCE6EFu, alpha), "Keyboard",
             kPcUiAlignRight | kPcUiBold | kPcUiShadow);
    float x1 = PcUiWidth() - PcCtlLen(kViewMargin);
    const float x0 = PcCtlX(kViewLeft), y0 = PcCtlY(kViewTop), y1 = PcCtlY(kViewBottom);
    x1 = x1 > x0 + kViewMaxWidth ? x0 + kViewMaxWidth : x1;
    const PcUiRect r = {x0, y0, x1 - x0, y1 - y0};
    PcUiBox(r, PcUiAlpha(kPcCtlPanel, alpha), PcUiAlpha(kPcCtlPanel, alpha), false, 10.0f, 0, 0.0f);
    const float w = x1 - x0, bh = 120.0f;
    PcCtlBadge(x0 + (w - bh * 1.4f) * 0.5f, y0 + 20.0f + bh * 0.5f, bh, kPcCtlBadgeKeyboard, alpha);
    const char* scheme = !strcmp(PlatSetting("keyboard_scheme"), "classic") ? "Classic" : "Spin layer";
    const char* now = mSavedPlayer < 0 ? "Not used" : mSavedPlayer ? "Player 2" : "Player 1";
    const char* facts[3][2] = {{"Type", "Keyboard"}, {"Scheme", scheme}, {"Now", now}};
    float y = y0 + 40.0f + bh;
    const float line = (y1 - y) / 4.0f > 44.0f ? 44.0f : (y1 - y) / 4.0f, size = line * 0.72f;
    for (int k = 0; k < 3; k++, y += line) {
        PcUiText(x0 + w * 0.47f, y, size, PcUiAlpha(kPcUiMuted, alpha), facts[k][0], kPcUiAlignRight | kPcUiShadow);
        PcUiText(x0 + w * 0.47f + 22.0f, y, size, PcUiAlpha(kPcUiInk, alpha), facts[k][1], kPcUiShadow);
    }
    PcUiEnd();
}

cUIState* PcNewKeyboardPage(cUIEngine* engine)
{
    return new ("cPCStateKeyboardPage", 0, 0) cPCStateKeyboardPage(engine);
}

cUIState* PcNewDevicePage(cUIEngine* engine, const char* id)
{
    return new ("cPCStateDevice", 0, 0) cPCStateDevice(engine, id, "Controller");
}
