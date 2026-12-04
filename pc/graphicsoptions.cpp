// pc/graphicsoptions.cpp: the PC's Graphics Options screen (round O1; notes/port/OPTIONS.md). Host build only.
//
// A front-end state of its own, cPCStateGraphicsOptions, on the screen data of the game's Custom Rules screen
// ("11my_rules", which cFEStateRuleSelect builds): eleven rows of a name and a value list box with arrows, the help
// line, the orange highlight bar, a scrollable menu whose rows the state can grey out. Every widget, font and sound is
// the game's; only the texts are the PC's. The objects belong to this state's own instance of the screen, so the real
// Custom Rules screen is untouched.
//
// Row "0" is the tab row (Display, Quality, Frame Rate, Interface; L1 / R1 switch tabs from any row), rows "1".."a"
// are the tab's settings. A value list box holds a window of up to three choices (the previous, the current, the
// next), so a slider or a long list of display modes fits its 32 entries: left / right selects a neighbour (a list
// wraps around at its ends, a slider stops there), the setting changes at once (round O2's PlatGfxSet, host/plat/gfxsettings.h: applied and written to settings.ini) and
// the rows are rebuilt (a change can grey out other rows or change their choices). Display rows (PlatGfxIsDisplayRow)
// ask "Keep these settings?" in the game's yes / no popup and revert after 15 s without a yes.
//
// The Interface tab's first row is the PS2's HUD Options setting, tBEOptionDB::iHUDDetail (Full / Minimal / None),
// handled as cFEStateOptionsHUD did: the HUD changed flag (the Options list's save prompt) is set, and the option
// interface is submitted when the screen is left.
#define HOST 1
#include <stdio.h>
#include <string.h>

#include "pc_hook.h"

#include "be/be.h"
#include "be/beinterface.h"
#include "be/beintoption.h"
#include "fe/festate.h"
#include "fe/fepopupoptionreset.h"
#include "ui/uiengine.h"
#include "ui/uiinput.h"
#include "ui/uilistbox.h"
#include "ui/uimenu.h"
#include "ui/uiscreen.h"
#include "ui/uistatestack.h"
#include "ui/uitext.h"

#include "../host/plat/eekernel.h"
#include "../host/plat/gfxsettings.h"
#include "../host/plat/hostlog.h"

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern tBEOptionDB cBEOptionInterface_mOption;
extern int cFEStateOptions_hudChangedFlag;
extern tARGB gStaticColour;

cUIState* PcNewGraphicsOptions(cUIEngine* engine);

namespace {

/** The screen's rows: "0" (the tab row) .. "9", "a"; the value list box "<row>b", the name text "<row>t". */
enum { kScreenRows = 11 };

/** The front end's id of the HUD Options state (cFECustom::getNextState / getPrevState), which this one replaces. */
enum { kStateHudOptions = 30 };

/** The seconds a display change waits for "Keep these settings?" before it reverts. */
enum { kKeepSeconds = 15 };

/**
 * The button help objects of "11my_rules" that mean nothing here, by their hash names (their names are not known):
 * the first and third help texts ("Enter game", "Options") and the cross and square icons. The triangle and its
 * "Previous" stay.
 */
const unsigned int kUnusedButtonHelp[] = {0x069acf73, 0x069acf75, 0x00077698, 0x007769a1};

/** The setting row key of the game's own HUD option (tBEOptionDB::iHUDDetail); the others are gfxsettings rows. */
const char kHudKey[] = "hud";

/** A setting row: its key (a gfxsettings row, or kHudKey), name and help line. */
struct sRow {
    const char* key;
    const char* label;
    const char* help;
};

const sRow kDisplayRows[] = {
    {"window_mode", "Window mode", "Windowed, borderless or exclusive fullscreen."},
    {"resolution", "Resolution", "The window's size, or the fullscreen display mode."},
    {"refresh", "Refresh rate", "The display mode's refresh rate (exclusive fullscreen)."},
    {"monitor", "Monitor", "The monitor the game is shown on."},
    {"aspect", "Aspect ratio", "Dynamic follows the window's shape."},
    {"aspect_scaling", "Aspect scaling", "With a fixed aspect ratio: black bars, or stretched."},
    {"fov", "Field of view", "Degrees added to the PS2 camera's field of view."},
    {"widescreen", "Widescreen 3D", "A wide 3D view, in races only, or the PS2's 4:3."},
    {"brightness", "Brightness", "The picture's brightness. 50 is the PS2's."},
};

const sRow kQualityRows[] = {
    {"render_resolution", "Render resolution", "The 3D view's resolution, in percent of the window."},
    {"msaa", "Anti-aliasing", "Multisample anti-aliasing: smoother edges."},
    {"anisotropy", "Texture filtering", "Sharper textures at a distance."},
    {"shadow_scale", "Shadow quality", "The shadows' detail. Low is the PS2's."},
    {"texture_pack", "HD texture pack", "The HD texture pack. Applies at the next load."},
};

const sRow kFrameRateRows[] = {
    {"fps", "Frame rate limit", "The frame rate in races. 60 is the PS2's."},
    {"menu_fps", "Menu frame rate limit", "A lower limit for the menus and the pause menu."},
    {"vsync", "V-Sync", "Wait for the display: no tearing, more latency."},
    {"frame_smoothing", "Frame smoothing", "Above 60 fps, blend the pictures between ticks."},
    {"ps2_30fps_lock", "PS2 30 fps sections", "Split screen and heavy areas at 30 fps, as on the PS2."},
    {"background_fps", "Background frame rate", "The frame rate while the window is not focused."},
};

const sRow kInterfaceRows[] = {
    {kHudKey, "HUD", 0},    // help: kHudHelp
    {"ui", "HUD layout", "Anchored keeps the HUD in the corners; 4:3 centres it."},
    {"ui_width", "HUD width on ultrawide", "How far the HUD spreads on screens wider than 16:9."},
    {"ui_images", "Full-screen images", "Menu and full-screen pictures on a wide screen."},
    {"perf_overlay", "Performance overlay", "Frame rate and timings in a corner of the screen."},
    {"perf_fps", "Overlay: FPS", "Show the frame rate in the overlay."},
    {"perf_frametime", "Overlay: Frame time", "Show the frame time in the overlay."},
    {"perf_cpu", "Overlay: CPU", "Show the CPU time in the overlay."},
    {"perf_gpu", "Overlay: GPU", "Show the GPU time in the overlay."},
    {"perf_latency", "Overlay: Latency", "Show the input latency in the overlay."},
};

/** A tab: its name and rows. */
struct sTab {
    const char* name;
    const sRow* rows;
    int count;
};

const sTab kTabs[] = {
    {"Display", kDisplayRows, (int)(sizeof(kDisplayRows) / sizeof(kDisplayRows[0]))},
    {"Quality", kQualityRows, (int)(sizeof(kQualityRows) / sizeof(kQualityRows[0]))},
    {"Frame Rate", kFrameRateRows, (int)(sizeof(kFrameRateRows) / sizeof(kFrameRateRows[0]))},
    {"Interface", kInterfaceRows, (int)(sizeof(kInterfaceRows) / sizeof(kInterfaceRows[0]))},
};
enum { kTabCount = sizeof(kTabs) / sizeof(kTabs[0]) };

/** The HUD detail's values (tBEOptionDB::iHUDDetail 0..2): the game's names (the pause menu's) and help lines. */
const char* const kHudNames[3] = {"kT_CMNHUDFull", "kT_CMNHUDMinimal", "kT_CMNHUDNone"};
const char* const kHudHelp[3] = {"All HUD elements on screen.", "Only the main HUD elements on screen.",
                                 "No HUD on screen."};

/** Choice labels the game has text for (its shared On / Off / Yes / No), so they follow the game's language. */
struct sGameText {
    const char* label;
    const char* id;
};
const sGameText kGameTexts[] = {{"On", "kT_CMNOn"}, {"Off", "kT_CMNOff"}, {"Yes", "kT_CMNYes"}, {"No", "kT_CMNNo"}};

/** The name of screen row @p i's object with @p suffix ("", "t" or "b"): "0".."9", "a". */
const char* RowName(int i, const char* suffix)
{
    static char buf[8];
    snprintf(buf, sizeof buf, "%c%s", i < 10 ? '0' + i : 'a' + i - 10, suffix);
    return buf;
}

/** The object named @p name on @p screen, or 0. */
cUIThing* Find(cUIScreen* screen, const char* name)
{
    return screen ? screen->getObjectByHashName(GetHashValue32(name)) : 0;
}

/** Sets @p text to the ASCII @p str, word-wrapped to the text's width (cUIText::setUnicodeStringWrap). */
void SetWrapped(cUIText* text, const char* str)
{
    unsigned short buf[160];
    int i = 0;
    for (; str[i] && i < (int)(sizeof buf / sizeof buf[0]) - 1; i++)
        buf[i] = (unsigned char)str[i];
    buf[i] = 0;
    if (text->mSize.x > 0)
        text->setUnicodeStringWrap(buf);
    else
        text->setAsciiString(str);      // not laid out yet: no width to wrap at
}

/** Whether @p row is the game's HUD option. */
bool IsHud(const sRow& row)
{
    return !strcmp(row.key, kHudKey);
}

/** Whether @p row can be changed now (gfxsettings greys some out: e.g. the refresh rate outside exclusive). */
bool IsActive(const sRow& row)
{
    return IsHud(row) || PlatGfxRowActive(row.key);
}

/** Whether @p row is a slider (PlatGfxRange: field of view, brightness), which stops at its ends; lists wrap. */
bool IsSlider(const sRow& row)
{
    int lo, hi, step;
    return !IsHud(row) && PlatGfxRange(row.key, &lo, &hi, &step);
}

/**
 * The choice @p delta steps from @p current of @p n: a list wraps around (left on the first choice is the last), a
 * slider (@p wrap 0) does not. @return its index, or -1 past a slider's end
 */
int Step(int current, int delta, int n, bool wrap)
{
    if (n <= 0)
        return -1;
    if (wrap)
        return ((current + delta) % n + n) % n;
    return current + delta >= 0 && current + delta < n ? current + delta : -1;
}

/** The choices of @p row in menu order and the current one's index (@p current). @return the count */
int Choices(const sRow& row, sPlatChoice* out, int* current)
{
    int n = 0;
    *current = 0;
    if (IsHud(row)) {
        for (; n < 3; n++) {
            snprintf(out[n].value, sizeof out[n].value, "%d", n);
            snprintf(out[n].label, sizeof out[n].label, "%s", kHudNames[n]);
        }
        *current = cBEOptionInterface_mOption.iHUDDetail % 3;
        return n;
    }
    int lo, hi, step;
    if (PlatGfxRange(row.key, &lo, &hi, &step)) {
        char buf[40];
        int value = 0;
        sscanf(PlatGfxValue(row.key, buf, sizeof buf), "%d", &value);
        bool fov = !strcmp(row.key, "fov");
        for (int v = lo; v <= hi && n < kPlatChoicesMax; v += step > 0 ? step : 1, n++) {
            snprintf(out[n].value, sizeof out[n].value, "%d", v);
            if (fov)
                snprintf(out[n].label, sizeof out[n].label, v ? "%+d" : "PS2", v);
            else
                snprintf(out[n].label, sizeof out[n].label, v == 50 ? "%d (PS2)" : "%d", v);
            if (v <= value)
                *current = n;
        }
        return n;
    }
    n = PlatGfxChoices(row.key, out, kPlatChoicesMax);
    int index = PlatGfxChoiceIndex(row.key, out, n);
    *current = index < 0 ? 0 : index;
    return n;
}

/**
 * The most characters a value shows: on the focused row it sits between the list box's arrows, which are fixed
 * (11my_rules' arrw_left / arrw_right), some 165 of 1280 pixels at 1280 x 720, about 11 of the menu font's
 * characters; a longer value runs under the arrows. host/plat/gfxsettings.c keeps its labels within it.
 */
const unsigned kValueChars = 11;

/** How far each value arrow moves out (the screen's units, 640 wide), so a 9-digit resolution fits between them. */
const float kArrowSpread = 8.0f;

/** The suffix of a value set by hand in settings.ini (PlatGfxChoices: "100 (custom)"). */
const char kCustom[] = " (custom)";

/** 1 when @p label is a hand-set value's ("N (custom)"). */
int IsCustom(const char* label)
{
    size_t n = strlen(label), k = sizeof kCustom - 1;
    return n > k && !strcmp(label + n - k, kCustom);
}

/** Adds choice @p c to @p box (entry data @p data: its step from the current choice), in the game's text if any. */
void AddChoice(cUIListBox* box, const sRow& row, const sPlatChoice& c, int data)
{
    if (IsHud(row)) {
        box->addEntryByStringID(GetHashValue32(c.label), (void*)(long)data);
        return;
    }
    for (unsigned i = 0; i < sizeof(kGameTexts) / sizeof(kGameTexts[0]); i++)
        if (!strcmp(c.label, kGameTexts[i].label)) {
            box->addEntryByStringID(GetHashValue32(kGameTexts[i].id), (void*)(long)data);
            return;
        }
    if (IsCustom(c.label) && strlen(c.label) > kValueChars) {
        char value[kPlatChoiceLabelMax];                    // too long with " (custom)": the value alone
        snprintf(value, sizeof value, "%.*s", (int)(strlen(c.label) - (sizeof kCustom - 1)), c.label);
        box->addEntryByAsciiString(value, data);
        return;
    }
    box->addEntryByAsciiString(c.label, data);
}

/** Greys a row out (@p on 0) or restores it, as cFEStateRuleSelect::updateMenuColor does. */
void SetActive(cUIThing* pair, cUIText* text, cUIListBox* box, int on)
{
    text->setUseStaticColour(!on);
    text->mStaticColour = gStaticColour;
    text->setStatic(!on);
    box->setUseStaticColour(!on);
    box->mStaticColour = gStaticColour;
    box->setStatic(!on);
    pair->setStatic(!on);
}

/**
 * "Keep these settings?": the game's yes / no popup (cFEPopupOptionReset, the screen "111resetopts") with a
 * countdown; after kKeepSeconds without an answer it answers "no" and closes, as its "no" button does.
 */
struct cPCPopupKeepDisplay : public cFEPopupOptionReset {
    cPCPopupKeepDisplay(cUIEngine* engine, cUIState* owner)
        : cFEPopupOptionReset(engine, owner), mStartNs(HostMonotonicNs()), mShown(-1)
    {
    }

    /** The question with the seconds left, on the popup's "reset text". */
    void showQuestion(int seconds)
    {
        cUIText* text = (cUIText*)Find(mpScreen, "reset text");
        char buf[64];
        if (!text || seconds == mShown)
            return;
        mShown = seconds;
        snprintf(buf, sizeof buf, "Keep these settings? Reverting in %d s.", seconds);
        SetWrapped(text, buf);
    }

    virtual void onCreateScreen()
    {
        cFEPopupOptionReset::onCreateScreen();
        showQuestion(kKeepSeconds);
        cUIThing* no = Find(mpScreen, "no");
        if (no && no->mpParent)     // the yes / no menu: "no", so a blind press does not keep a mode not shown
            ((cUIMenu*)no->mpParent)->setSelectedByIndex(1);
    }

    /** The countdown (the base routes the input first); at 0, "no" is selected as if pressed. */
    virtual void onUpdate()
    {
        cUIState::onUpdate();
        int left = kKeepSeconds - (int)((HostMonotonicNs() - mStartNs) / 1000000000ull);
        if (left > 0) {
            showQuestion(left);
            return;
        }
        if (mShown == 0)
            return;
        mShown = 0;
        // What cUIMenu::onInput does for "next" on "no": the popup's answer, then the item's select animation, whose
        // end lets the popup close (cUIState::onLoseTransition waits for it).
        cUIThing* no = Find(mpScreen, "no");
        cUIMenu* menu = no ? (cUIMenu*)no->mpParent : 0;
        if (!menu) {
            mAccept = 0;
            mpEngine->mStateStack.pop(1);
            return;
        }
        onWidgetEvent(no, cUIState::kONNEXT);
        if (onWidgetMenu(menu, cUIMenu::kONNEXT, 1) & 0x100) {
            unsigned short frame = no->getKeyframerEvent(2);
            if (frame != cUIScreen::kNoFrame)
                cUIScreen_playFrame(mpScreen, frame, 1);
        }
    }

    unsigned long long mStartNs;
    int mShown;
};

} // namespace

/**
 * The Graphics Options state: the settings of OPTIONS.md in four tabs. Its id is HUD Options' (30), which it
 * replaces in the Options list, so the front end's way back (cFECustom::getPrevState) is the Options list's.
 */
struct cPCStateGraphicsOptions : public cFEState {
    explicit cPCStateGraphicsOptions(cUIEngine* engine) : cFEState(engine), mTab(0)
    {
        mHashName = kStateHudOptions;
    }

    virtual void onCreateScreen();
    virtual bool onInputBegin(cUIInput* input);
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event);
    virtual int onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int index);
    virtual void onPopupEvent(cUIState* popup, unsigned int event);

  private:
    cUIMenu* menu() { return (cUIMenu*)Find(mpScreen, "Menu"); }
    /** Fills screen row @p i (1..) with @p row, or hides it (@p row null). */
    void fillRow(int i, const sRow* row);
    /** Fills the tab row and the current tab's rows. */
    void fill();
    /** Moves setting row @p row of the current tab @p delta choices: applies it, then refills. */
    void change(int row, int delta);
    /** Shows tab @p tab (wrapping); the selection stays on its row when that row can be selected. */
    void setTab(int tab);
    /** The help line of the menu's selected row. */
    void showHelp();

    int mTab;
};

/** Builds the screen: the Custom Rules layout with the PC's title, the tab row and the first tab. */
void cPCStateGraphicsOptions::onCreateScreen()
{
    mpScreen = (cUIScreen*)cUIEngine_addScreenByHashName(mpEngine, this, GetHashValue32("11my_rules"), 0);
    if (!mpScreen)
        return;
    cUIScreen_playFrame(mpScreen, 0, 0);
    cUIText* title = (cUIText*)Find(mpScreen, "Title");
    if (title)
        title->setAsciiString("Graphics Options");
    for (unsigned i = 0; i < sizeof(kUnusedButtonHelp) / sizeof(kUnusedButtonHelp[0]); i++) {
        cUIThing* thing = mpScreen->getObjectByHashName(kUnusedButtonHelp[i]);
        if (thing)
            thing->setVisible(0);
    }
    cUIThing* left = Find(mpScreen, "arrw_left");          // the arrows a little apart for the PC's longer values
    cUIThing* right = Find(mpScreen, "arrw_right");        // (the focus bar hides the dashed line they move over)
    if (left)
        left->mPosition.x -= kArrowSpread;
    if (right)
        right->mPosition.x += kArrowSpread;
    for (int i = 0; i < kScreenRows; i++) {
        cUIThing* box = Find(mpScreen, RowName(i, "b"));
        if (box)
            box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    }
    fill();
    cUIMenu* m = menu();
    if (m) {
        m->mAttr.mWrap = true;
        m->setScrollableMenu(kScreenRows);
        m->setSelectedByIndex(0);
    }
    showHelp();
    HostLog("pc", "graphics options: opened");
}

void cPCStateGraphicsOptions::fillRow(int i, const sRow* row)
{
    cUIThing* pair = Find(mpScreen, RowName(i, ""));
    cUIText* text = (cUIText*)Find(mpScreen, RowName(i, "t"));
    cUIListBox* box = (cUIListBox*)Find(mpScreen, RowName(i, "b"));
    if (!pair || !text || !box)
        return;
    if (!row) {
        pair->setVisible(0);
        pair->setStatic(1);
        return;
    }
    pair->setVisible(1);
    text->setAsciiString(row->label);
    box->deleteAllEntries();
    static sPlatChoice choices[kPlatChoicesMax];
    int current;
    int n = Choices(*row, choices, &current);
    // The list box holds the previous choice (data -1), the current one (0) and the next (+1). It wraps at its ends,
    // so on a list the previous and next are the wrapped neighbours (two choices: the other one, once); on a slider
    // the box does not wrap and an end has no neighbour that side.
    bool wrap = !IsSlider(*row);
    int prev = Step(current, -1, n, wrap), next = Step(current, 1, n, wrap);
    int index = 0;
    if (prev >= 0 && prev != current) {
        AddChoice(box, *row, choices[prev], -1);
        index = 1;
    }
    if (n > 0)
        AddChoice(box, *row, choices[current], 0);
    if (next >= 0 && next != current && next != prev)
        AddChoice(box, *row, choices[next], 1);
    if (n > 0)
        box->setCurrentEntryByIndex(index);
    box->setWrapping(wrap);
    SetActive(pair, text, box, IsActive(*row));
}

void cPCStateGraphicsOptions::fill()
{
    if (!mpScreen)
        return;
    cUIText* text = (cUIText*)Find(mpScreen, RowName(0, "t"));
    cUIListBox* box = (cUIListBox*)Find(mpScreen, RowName(0, "b"));
    if (text)
        text->setAsciiString("Tab");
    if (box) {
        box->deleteAllEntries();
        for (int t = 0; t < kTabCount; t++)
            box->addEntryByAsciiString(kTabs[t].name, t);
        box->setCurrentEntryByIndex(mTab);
    }
    const sTab& tab = kTabs[mTab];
    for (int i = 1; i < kScreenRows; i++)
        fillRow(i, i - 1 < tab.count ? &tab.rows[i - 1] : 0);
}

void cPCStateGraphicsOptions::setTab(int tab)
{
    mTab = (tab + kTabCount) % kTabCount;
    fill();
    cUIMenu* m = menu();
    if (m && !onWidgetMenu(m, cUIMenu::kISHIGHLIGHTABLE, m->mScrollItemCurrent))
        m->setSelectedByIndex(0);
    showHelp();
}

void cPCStateGraphicsOptions::change(int row, int delta)
{
    const sTab& tab = kTabs[mTab];
    if (row < 0 || row >= tab.count || !delta)
        return;
    const sRow& r = tab.rows[row];
    static sPlatChoice choices[kPlatChoicesMax];
    int current;
    int n = Choices(r, choices, &current);
    int next = Step(current, delta, n, !IsSlider(r));
    if (next < 0 || next == current)
        return;
    HostLog("pc", "graphics options: %s = %s", r.key, choices[next].value);
    if (IsHud(r)) {
        cBEOptionInterface_mOption.iHUDDetail = next;
        cFEStateOptions_hudChangedFlag = 1;
    } else if (PlatGfxIsDisplayRow(r.key)) {
        if (!PlatGfxDisplayPending())
            PlatGfxDisplayBegin();
        PlatGfxSet(r.key, choices[next].value);
        mpEngine->mStateStack.pushPopup(new ("cPCPopupKeepDisplay", 0x100, 0) cPCPopupKeepDisplay(mpEngine, this));
    } else {
        PlatGfxSet(r.key, choices[next].value);
    }
    fill();
    showHelp();
}

void cPCStateGraphicsOptions::showHelp()
{
    cUIText* help = (cUIText*)Find(mpScreen, "rule help");
    cUIMenu* m = menu();
    if (!help || !m)
        return;
    int row = m->mScrollItemCurrent - 1;
    const sTab& tab = kTabs[mTab];
    if (row < 0)
        SetWrapped(help, "Press L1 / R1 to change tabs.");
    else if (row < tab.count && IsHud(tab.rows[row]))
        SetWrapped(help, kHudHelp[cBEOptionInterface_mOption.iHUDDetail % 3]);
    else if (row < tab.count) {
        sPlatChoice choices[kPlatChoicesMax];
        int current = -1;
        int n = Choices(tab.rows[row], choices, &current);
        char text[160];
        int custom = current >= 0 && current < n && IsCustom(choices[current].label);
        snprintf(text, sizeof text, "%s%s", tab.rows[row].help, custom ? " A value set in settings.ini." : "");
        SetWrapped(help, text);
    }
}

/** L1 / R1 switch tabs from any row, with the menu's left-right sound. */
bool cPCStateGraphicsOptions::onInputBegin(cUIInput* input)
{
    if (!input->isLShift1() && !input->isRShift1())
        return false;
    setTab(mTab + (input->isRShift1() ? 1 : -1));
    if (mpEngine->mpSound)
        mpEngine->mpSound->playSound(cUISoundInterface::kMenuNavHorizontal);
    return true;
}

void cPCStateGraphicsOptions::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (!widget)
        return;
    switch (event) {
    case cUIState::kONCHANGE: {
        int data = ((cUIListBox*)widget)->getCurrentEntryData();
        if (widget->mHashName == GetHashValue32(RowName(0, "b"))) {
            setTab(data);
            break;
        }
        for (int i = 1; i < kScreenRows; i++)
            if (widget->mHashName == GetHashValue32(RowName(i, "b")))
                change(i - 1, data);
        break;
    }
    case cUIState::kONGAINFOCUS:
        showHelp();
        break;
    case cUIState::kONPREV: {
        // As HUD Options' back did: submit the option interface, then the front end's previous state.
        cBE::getBE()->getInterface(kInt_Option)->submit();
        cUIState* prev = mpEngine->mpCustom->getPrevState(this, widget->mMiscData);
        if (prev)
            mpEngine->mStateStack.push(prev);
        break;
    }
    }
}

/** The menu: kISHIGHLIGHTABLE skips hidden and greyed-out rows; kONMISC is swallowed as on the game's screens. */
int cPCStateGraphicsOptions::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int index)
{
    switch (event) {
    case cUIMenu::kONMISC:
        return 0x100;
    case cUIMenu::kISHIGHLIGHTABLE: {
        const sTab& tab = kTabs[mTab];
        int row = (int)index - 1;
        return row < 0 || (row < tab.count && IsActive(tab.rows[row]));
    }
    }
    return 0x101;
}

/** The keep popup closed: a yes keeps the display settings; a no or the timeout reverts them. */
void cPCStateGraphicsOptions::onPopupEvent(cUIState* popup, unsigned int event)
{
    if (event != cUIState::kONPOPUPDESTROY || popup->mHashName != GetHashValue32("111resetopts"))
        return;
    bool keep = popup->getData(2) != 0;
    if (keep)
        PlatGfxDisplayConfirm();
    else
        PlatGfxDisplayRevert();
    HostLog("pc", "graphics options: display settings %s", keep ? "kept" : "reverted");
    fill();
    showHelp();
}

/** A new Graphics Options state, for the Options list (pc/options.cpp). */
cUIState* PcNewGraphicsOptions(cUIEngine* engine)
{
    return new ("cPCStateGraphicsOptions", 0, 0) cPCStateGraphicsOptions(engine);
}
