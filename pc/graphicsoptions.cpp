// pc/graphicsoptions.cpp: the PC's Graphics Options screen (round O1; notes/port/OPTIONS.md). Host build only.
//
// A front-end state of its own, cPCStateGraphicsOptions, on the screen data of the game's Custom Rules screen
// ("11my_rules", which cFEStateRuleSelect builds): eleven rows of a name and a value list box with arrows, the help
// line, the orange highlight bar, a scrollable menu whose rows the state can grey out. Every widget, font and sound is
// the game's; only the texts are the PC's. The objects belong to this state's own instance of the screen, so the real
// Custom Rules screen is untouched.
//
// The tabs (Display, Quality, Frame Rate, Interface) are a strip above the rows, made at runtime from the screen's own
// objects (round O3): the L1 and R1 button pictures of the game's help bars, every tab's name in the rows' font, the
// active one on a copy of the focus bar, over the screen's dashed line. L1 / R1 switch tabs from any row; each tab
// keeps its focused row. Rows "0".."a" are the tab's settings. A value list box holds a window of up to three choices
// (the previous, the current, the next), so a slider or a long list of display modes fits its 32 entries: left / right
// selects a neighbour (a list wraps around at its ends, a slider stops there). A change is staged (round O3:
// PlatGfxStage, host/plat/gfxsettings.h; nothing is applied or written yet), its row is drawn in the focus bar's
// orange, and the rows are rebuilt from the staged view (a change can grey out other rows or change their choices).
// Cross ("Apply changes" in the button help while changes are staged) applies them all and writes settings.ini; back
// with staged changes asks "Apply changes?" (yes applies, no drops them, back stays). When display rows
// (PlatGfxIsDisplayRow) were applied, "Keep these settings?" follows in the game's yes / no popup and reverts all of
// them after 15 s without a yes.
//
// The Interface tab's first row is the PS2's HUD Options setting, tBEOptionDB::iHUDDetail (Full / Minimal / None),
// staged like the others and applied as cFEStateOptionsHUD did: the HUD changed flag (the Options list's save prompt)
// is set, and the option interface is submitted when the screen is left.
#define HOST 1
#include <stdio.h>
#include <string.h>

#include "pc_hook.h"

#include "be/be.h"
#include "be/beinterface.h"
#include "be/beintoption.h"
#include "fe/festate.h"
#include "fe/fepopupoptionreset.h"
#include "ui/uidata.h"
#include "ui/uigroup.h"
#include "ui/uiengine.h"
#include "ui/uiicon.h"
#include "ui/uiinput.h"
#include "ui/uilistbox.h"
#include "ui/uimenu.h"
#include "ui/uiscreen.h"
#include "ui/uistatestack.h"
#include "ui/uitext.h"
#include "ui/uitexturebank.h"
#include "ui/uivector.h"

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

/** The screen's rows: "0" .. "9", "a"; the value list box "<row>b", the name text "<row>t". */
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

/** The cross's line of the button help (its text, its icon), shown as "Apply changes" while changes are staged. */
const unsigned int kApplyText = 0x069acf73;
const unsigned int kApplyIcon = 0x00077698;

/** The colours of a row with a staged change: the focus bar's orange, and on the focused row (on the bar) pale gold;
 *  a row without one gets the rows' own back (kTabOff / kTabOn). */
const tARGB kStagedOff(1.0f, 155.0f / 255.0f, 62.0f / 255.0f, 0.0f);
const tARGB kStagedOn(1.0f, 1.0f, 0.85f, 0.35f);

/** What a closing popup asks the menu to do once it is gone (a state cannot be pushed while a popup closes). */
enum { kDoNothing = 0, kDoApply = 1, kDoLeave = 2 };

/** The staged HUD detail (tBEOptionDB::iHUDDetail), -1 when none: the game's own setting, staged by the menu. */
int gHudStaged = -1;

/** Queries in the staged view (PlatGfxStagedView) while it lives. */
struct cStagedView {
    cStagedView() : mWas(PlatGfxStagedView(1)) {}
    ~cStagedView() { PlatGfxStagedView(mWas); }
    int mWas;
};

/**
 * The tab strip's pieces (round O3). The L1 / R1 pictures are the FE texture bank's elements that the help popup's
 * "ps2l1" / "ps2r1" icons show ("help_popup", cFEStateNetHelpPopup); the strip's icons are made from the button help's
 * triangle icon (so they are drawn as the help bar's are) with those elements. The tab names are made from a row's
 * name text ("0t"), the highlight from the focus bar ("hl", a filled four-vertex cUIVector), whose colours it copies
 * each frame, so it fades in with it.
 */
const int kTexL1 = 0x000699f2;
const int kTexR1 = 0x00069a51;
const unsigned int kTriangleIcon = 0x07769b89;

/** The screen's dashed lines, by their hash names (their names are not known): groups of short dash icons, the
 *  horizontal one over the rows (the strip stands on it) and the vertical one between names and values. */
const unsigned int kRuleLine = 0x05c5de78;
const unsigned int kColumnLine = 0x0e75f658;

/** The strip's layout, in the screen's units (640 x 480): the gap between a picture and the first / last tab, a tab's
 *  padding either side of its name, the space between tabs, and the gap between the strip and the line under it. */
const float kIconGap = 8.0f;
const float kTabPad = 8.0f;
const float kTabSpace = 6.0f;
const float kStripGap = 4.0f;

/** The tab names' colours: the rows' (11my_rules' keyframes): the focused row's white, the others' dark brown. */
const tARGB kTabOn(1.0f, 1.0f, 1.0f, 1.0f);
const tARGB kTabOff(1.0f, 0.15f, 0.03f, 0.02f);

/** The seconds the highlight takes to slide to a new tab (a fixed time: the same at any frame rate). */
const float kSlideSeconds = 0.12f;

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
    {"cutscene_letterbox", "Cutscene letterbox", "Auto: the PS2's letterbox only with Widescreen 3D off."},
    {"brightness", "Brightness", "The picture's brightness. 50 is the PS2's."},
};

const sRow kQualityRows[] = {
    {"render_resolution", "Render resolution", "The 3D view's resolution, in percent of the window. TAA upscales it."},
    {"antialiasing", "Anti-aliasing", "Smoother edges. FXAA and TAA cost the least; MSAA is the sharpest."},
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

/** The object record named @p name (or with the hash @p hash) in @p screen's own data, or 0. */
tUIBaseObject* Record(cUIScreen* screen, unsigned int hash)
{
    tUIObjectBlock* block = screen ? screen->mpObjectBlock : 0;
    if (!block)
        return 0;
    tUIBaseObject* rec = (tUIBaseObject*)(block + 1);
    for (unsigned int i = 0; i < block->mNumObjects; i++, rec = (tUIBaseObject*)((char*)rec + rec->mByteSize))
        if (rec->mHashID == hash)
            return rec;
    return 0;
}

/** A new object of @p screen made from its record @p hash, added to the screen's root group (drawn, updated and
 *  deleted with the screen's own objects), or 0. Not in the screen's object list: the keyframes never move it. */
cUIThing* MakeObject(cUIScreen* screen, unsigned int hash, const char* name)
{
    tUIBaseObject* rec = Record(screen, hash);
    cUIThing* thing = rec ? screen->createObjectByStruct(rec) : 0;
    if (!thing)
        return 0;
    thing->mHashName = GetHashValue32(name);
    thing->mpEvents = 0;                        // no keyframer events of the record's object
    screen->rootGroupPushBack(thing);
    return thing;
}

/** The box of a group's children (@p box: left, top, right, bottom, absolute). @return 0 if it has none */
int ChildrenBox(cUIThing* group, float* box)
{
    cList& list = ((cUIGroup*)group)->mList;
    int n = 0;
    for (cUIThing* c = (cUIThing*)list.first(); c && !c->isSentinel(); c = (cUIThing*)c->mpNext, n++) {
        float l = group->mPosition.x + c->mPosition.x, t = group->mPosition.y + c->mPosition.y;
        if (!n || l < box[0])
            box[0] = l;
        if (!n || t < box[1])
            box[1] = t;
        if (!n || l + c->mSize.x > box[2])
            box[2] = l + c->mSize.x;
        if (!n || t + c->mSize.y > box[3])
            box[3] = t + c->mSize.y;
    }
    return n;
}

/** Shortens the top of a vertical dashed line (a group of dashes) so that it starts at @p y (absolute). */
void ClipLineTop(cUIThing* group, float y)
{
    cList& list = ((cUIGroup*)group)->mList;
    for (cUIThing* c = (cUIThing*)list.first(); c && !c->isSentinel(); c = (cUIThing*)c->mpNext) {
        float over = y - (group->mPosition.y + c->mPosition.y);
        if (over <= 0.0f)
            continue;
        if (over >= c->mSize.y) {
            c->setVisible(0);
            continue;
        }
        c->mPosition.y += over;
        c->mSize.y -= over;
    }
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
        *current = (gHudStaged >= 0 ? gHudStaged : cBEOptionInterface_mOption.iHUDDetail) % 3;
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
 * The game's yes / no popup (cFEPopupOptionReset, the screen "111resetopts": "Would you like to save your Options?")
 * with the PC's question on its "reset text"; getData(2) is the answer (1 yes, 0 no).
 */
struct cPCPopupYesNo : public cFEPopupOptionReset {
    cPCPopupYesNo(cUIEngine* engine, cUIState* owner) : cFEPopupOptionReset(engine, owner) {}

    /** Shows @p question on the popup. */
    void ask(const char* question)
    {
        cUIText* text = (cUIText*)Find(mpScreen, "reset text");
        if (text)
            SetWrapped(text, question);
    }

    /**
     * Answers "no" as pressing it does (cUIMenu::onInput's "next" on it): the popup's answer, then the item's select
     * animation, whose end lets the popup close (cUIState::onLoseTransition waits for it).
     */
    void answerNo()
    {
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
};

/**
 * "Keep these settings?" with a countdown; after kKeepSeconds without an answer it answers "no" and closes, as its
 * "no" button does.
 */
struct cPCPopupKeepDisplay : public cPCPopupYesNo {
    cPCPopupKeepDisplay(cUIEngine* engine, cUIState* owner)
        : cPCPopupYesNo(engine, owner), mStartNs(HostMonotonicNs()), mShown(-1)
    {
    }

    /** The question with the seconds left. */
    void showQuestion(int seconds)
    {
        char buf[64];
        if (seconds == mShown)
            return;
        mShown = seconds;
        snprintf(buf, sizeof buf, "Keep these settings? Reverting in %d s.", seconds);
        ask(buf);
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
        answerNo();
    }

    unsigned long long mStartNs;
    int mShown;
};

/** "Apply changes?" when backing out with staged changes: yes, no, or back (mBack: stay in the menu). */
struct cPCPopupApply : public cPCPopupYesNo {
    cPCPopupApply(cUIEngine* engine, cUIState* owner) : cPCPopupYesNo(engine, owner), mBack(0) {}

    virtual void onCreateScreen()
    {
        cFEPopupOptionReset::onCreateScreen();
        ask("Apply changes?");
    }

    /** Back closes the popup as "no" does, marked as a back (the menu stays). */
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event)
    {
        if (event == cUIState::kONPREV && !mBack) {
            mBack = 1;
            if (mpEngine->mpSound)
                mpEngine->mpSound->playSound(cUISoundInterface::kMenuCancel);
            answerNo();
            return;
        }
        cFEPopupOptionReset::onWidgetEvent(widget, event);
    }

    int mBack;
};

} // namespace

/**
 * The Graphics Options state: the settings of OPTIONS.md in four tabs. Its id is HUD Options' (30), which it
 * replaces in the Options list, so the front end's way back (cFECustom::getPrevState) is the Options list's.
 */
struct cPCStateGraphicsOptions : public cFEState {
    explicit cPCStateGraphicsOptions(cUIEngine* engine)
        : cFEState(engine), mTab(0), mTabBar(0), mSlideFrom(-1.0f), mSlideFromW(0.0f), mSlideStart(0), mAsking(0),
          mLeaveAfter(0), mDeferred(0), mMarked(0)
    {
        mHashName = kStateHudOptions;
        for (int t = 0; t < kTabCount; t++) {
            mTabText[t] = 0;
            mFocus[t] = -1;
            mBox[t][0] = mBox[t][1] = 0.0f;
        }
        mShoulder[0] = mShoulder[1] = 0;
        mBarAt[0] = mBarAt[1] = 0.0f;
    }

    virtual void onCreateScreen();
    virtual bool onInputBegin(cUIInput* input);
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event);
    virtual int onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int index);
    virtual void onPopupEvent(cUIState* popup, unsigned int event);
    virtual void onPreRender2D();
    virtual void onUpdate();

  private:
    cUIMenu* menu() { return (cUIMenu*)Find(mpScreen, "Menu"); }
    /** Fills screen row @p i with @p row, or hides it (@p row null). */
    void fillRow(int i, const sRow* row);
    /** Fills the current tab's rows. */
    void fill();
    /** Makes the tab strip's objects (the pictures, the names, the highlight). */
    void makeStrip();
    /** Lays the strip out over the menu and slides the highlight; each frame, transitions included. */
    void layoutStrip();
    /** The first row of the current tab the menu can select from row @p from on (wrapping), or 0. */
    int selectableRow(int from);
    /** 1 when changes are staged (gfxsettings' or the HUD detail). */
    bool pending();
    /** Applies the staged changes (then "Keep these settings?" when display rows were among them). */
    void apply();
    /** Leaves for the Options list, as HUD Options' back did (@p misc: the back widget's misc data). */
    void leave(int misc);
    /** Backs out as the menu's back press does: leave, then the selected row's back animation (the screen's exit,
     *  which the state's leaving waits for). For a back decided in a popup. */
    void back();
    /** The button help's cross line: "Apply changes" while changes are staged, else hidden. */
    void showApply();
    /** Draws the rows with a staged change in kStagedOff / kStagedOn, and the others back in the rows' colours. */
    void markRows();
    /** Moves setting row @p row of the current tab @p delta choices: applies it, then refills. */
    void change(int row, int delta);
    /** Shows tab @p tab (wrapping) and selects the row it had focused (its first selectable one the first time). */
    void setTab(int tab);
    /** The help line of the menu's selected row. */
    void showHelp();

    int mTab;
    int mFocus[kTabCount];          ///< each tab's focused row (-1: not shown yet)
    cUIText* mTabText[kTabCount];   ///< the strip's tab names
    cUIIcon* mShoulder[2];          ///< the L1 and R1 pictures
    cUIVector* mTabBar;             ///< the active tab's highlight (a copy of the focus bar)
    float mBox[kTabCount][2];       ///< each tab's box: left x and width (the screen's units), from the last layout
    float mBarAt[2];                ///< the highlight's box now (x, width)
    float mSlideFrom;               ///< the highlight's x when the slide began (-1: no slide; placed at once)
    float mSlideFromW;              ///< ... and its width
    unsigned long long mSlideStart; ///< the slide's start (HostMonotonicNs)
    int mAsking;                    ///< the popup up: 0 none, 1 "Apply changes?", 2 "Keep these settings?"
    int mLeaveAfter;                ///< leave once the keep popup is answered (back, then "yes" to apply)
    int mDeferred;                  ///< what a closing popup asked for, done at the next update: kDoApply / kDoLeave
    unsigned int mMarked;           ///< the rows drawn in the staged colours (bit per screen row)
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
    PlatGfxDiscard();
    gHudStaged = -1;
    makeStrip();
    fill();
    cUIMenu* m = menu();
    if (m) {
        m->mAttr.mWrap = true;
        m->setScrollableMenu(kScreenRows);
        m->setSelectedByIndex(selectableRow(0));
    }
    showHelp();
    showApply();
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
    cStagedView view;
    const sTab& tab = kTabs[mTab];
    for (int i = 0; i < kScreenRows; i++)
        fillRow(i, i < tab.count ? &tab.rows[i] : 0);
}

void cPCStateGraphicsOptions::setTab(int tab)
{
    cUIMenu* m = menu();
    if (m)
        mFocus[mTab] = m->mScrollItemCurrent;
    mTab = (tab + kTabCount) % kTabCount;
    mSlideFrom = mBarAt[0];                 // the highlight slides from where it is now (mid-slide too)
    mSlideFromW = mBarAt[1];
    mSlideStart = HostMonotonicNs();
    fill();
    if (m)
        m->setSelectedByIndex(selectableRow(mFocus[mTab] < 0 ? 0 : mFocus[mTab]));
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
    {
        cStagedView view;
        int n = Choices(r, choices, &current);
        int next = Step(current, delta, n, !IsSlider(r));
        if (next < 0 || next == current)
            return;
        HostLog("pc", "graphics options: %s = %s (staged)", r.key, choices[next].value);
        if (IsHud(r))
            gHudStaged = next == (int)(cBEOptionInterface_mOption.iHUDDetail % 3) ? -1 : next;
        else
            PlatGfxStage(r.key, choices[next].value);
    }
    fill();
    showHelp();
    showApply();
}

bool cPCStateGraphicsOptions::pending()
{
    return PlatGfxStagedCount() > 0 || gHudStaged >= 0;
}

void cPCStateGraphicsOptions::apply()
{
    if (gHudStaged >= 0) {
        cBEOptionInterface_mOption.iHUDDetail = gHudStaged;
        cFEStateOptions_hudChangedFlag = 1;
        gHudStaged = -1;
    }
    PlatGfxCommit();
    HostLog("pc", "graphics options: changes applied");
    fill();
    showHelp();
    showApply();
    if (PlatGfxDisplayPending()) {
        mAsking = 2;
        mpEngine->mStateStack.pushPopup(new ("cPCPopupKeepDisplay", 0x100, 0) cPCPopupKeepDisplay(mpEngine, this));
    } else if (mLeaveAfter) {
        back();
    }
}

void cPCStateGraphicsOptions::leave(int misc)
{
    mLeaveAfter = 0;
    PlatGfxDiscard();
    gHudStaged = -1;
    cBE::getBE()->getInterface(kInt_Option)->submit();
    cUIState* prev = mpEngine->mpCustom->getPrevState(this, misc);
    if (prev)
        mpEngine->mStateStack.push(prev);
}

void cPCStateGraphicsOptions::showApply()
{
    cUIText* text = mpScreen ? (cUIText*)mpScreen->getObjectByHashName(kApplyText) : 0;
    cUIThing* icon = mpScreen ? mpScreen->getObjectByHashName(kApplyIcon) : 0;
    bool on = pending();
    if (text) {
        if (on)
            text->setAsciiString("Apply changes");
        text->setVisible(on);
    }
    if (icon)
        icon->setVisible(on);
}

void cPCStateGraphicsOptions::markRows()
{
    cUIMenu* m = menu();
    const sTab& tab = kTabs[mTab];
    unsigned int marked = 0;
    for (int i = 0; pending() && i < kScreenRows && i < tab.count; i++) {   // (nothing staged: no queries)
        const sRow& r = tab.rows[i];
        if (IsHud(r) ? gHudStaged >= 0 : PlatGfxRowStaged(r.key))
            marked |= 1u << i;
    }
    for (int i = 0; i < kScreenRows; i++) {
        unsigned int bit = 1u << i;
        if (!((marked | mMarked) & bit))
            continue;                           // never marked: the game's own colours
        bool focused = m && (int)m->mScrollItemCurrent == i;
        const tARGB& colour = marked & bit ? (focused ? kStagedOn : kStagedOff) : (focused ? kTabOn : kTabOff);
        cUIThing* parts[2] = {Find(mpScreen, RowName(i, "t")), Find(mpScreen, RowName(i, "b"))};
        for (int k = 0; k < 2; k++) {
            if (!parts[k])
                continue;
            float alpha = parts[k]->mColour.A;
            parts[k]->mColour = colour;
            parts[k]->mColour.A = alpha;
        }
    }
    mMarked = marked;
}

void cPCStateGraphicsOptions::showHelp()
{
    cUIText* help = (cUIText*)Find(mpScreen, "rule help");
    cUIMenu* m = menu();
    if (!help || !m)
        return;
    int row = m->mScrollItemCurrent;
    const sTab& tab = kTabs[mTab];
    cStagedView view;
    if (row < tab.count && IsHud(tab.rows[row]))
        SetWrapped(help, kHudHelp[(gHudStaged >= 0 ? gHudStaged : cBEOptionInterface_mOption.iHUDDetail) % 3]);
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

/**
 * L1 / R1 switch tabs from any row, with the menu's left-right sound. With staged changes, cross applies them and
 * back asks "Apply changes?" first.
 */
bool cPCStateGraphicsOptions::onInputBegin(cUIInput* input)
{
    if ((input->isNext() || input->isPrevious()) && pending()) {
        if (mpEngine->mpSound)
            mpEngine->mpSound->playSound(cUISoundInterface::kMenuSelect);
        if (input->isNext()) {
            apply();
        } else {
            mAsking = 1;
            mpEngine->mStateStack.pushPopup(new ("cPCPopupApply", 0x100, 0) cPCPopupApply(mpEngine, this));
        }
        return true;
    }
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
        for (int i = 0; i < kScreenRows; i++)
            if (widget->mHashName == GetHashValue32(RowName(i, "b")))
                change(i, data);
        break;
    }
    case cUIState::kONGAINFOCUS:
        showHelp();
        break;
    case cUIState::kONPREV:                     // nothing staged (onInputBegin asks first otherwise)
        leave(widget->mMiscData);
        break;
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
        int row = (int)index;
        cStagedView view;
        return row < tab.count && IsActive(tab.rows[row]);
    }
    }
    return 0x101;
}

int cPCStateGraphicsOptions::selectableRow(int from)
{
    const sTab& tab = kTabs[mTab];
    cStagedView view;
    for (int k = 0; k < tab.count; k++) {
        int row = (from + k) % tab.count;
        if (IsActive(tab.rows[row]))
            return row;
    }
    return 0;
}

void cPCStateGraphicsOptions::makeStrip()
{
    for (int t = 0; t < kTabCount; t++) {
        char name[24];
        snprintf(name, sizeof name, "pc tab %d", t);
        mTabText[t] = (cUIText*)MakeObject(mpScreen, GetHashValue32(RowName(0, "t")), name);
        if (mTabText[t]) {
            mTabText[t]->setAsciiString(kTabs[t].name);
            mTabText[t]->mAttr.mPivot = kPivotMiddleCenter;
        }
    }
    // The highlight after the names in the list, but on the focus bar's draw layer, below the text's.
    mTabBar = (cUIVector*)MakeObject(mpScreen, GetHashValue32("hl"), "pc tab bar");
    if (mTabBar && mTabBar->mAttrVector.mNumVertices != 4)
        mTabBar->setVisible(0), mTabBar = 0;
    cUITextureBank& bank = mpEngine->mTextureBank;
    const int textures[2] = {kTexL1, kTexR1};
    for (int i = 0; i < 2; i++) {
        mShoulder[i] = (cUIIcon*)MakeObject(mpScreen, kTriangleIcon, i ? "pc tab r1" : "pc tab l1");
        const cTextureElement* element = bank.getElementByHashname(textures[i]);
        if (mShoulder[i] && element) {
            mShoulder[i]->setElement(element);
            mShoulder[i]->mAttr.mPivot = kPivotMiddleCenter;
        } else if (mShoulder[i]) {
            mShoulder[i]->setVisible(0);
        }
    }
}

void cPCStateGraphicsOptions::layoutStrip()
{
    cUIText* row = (cUIText*)Find(mpScreen, RowName(0, "t"));
    cUIThing* focusBar = Find(mpScreen, "hl");
    cUIThing* triangle = mpScreen ? mpScreen->getObjectByHashName(kTriangleIcon) : 0;
    cUIThing* help = Find(mpScreen, "rule help");
    cUIThing* rule = mpScreen ? mpScreen->getObjectByHashName(kRuleLine) : 0;
    cUIThing* column = mpScreen ? mpScreen->getObjectByHashName(kColumnLine) : 0;
    float line[4];
    if (!row || !focusBar || !triangle || !help || !rule || !ChildrenBox(rule, line))
        return;
    if (column)                             // the column line starts under the strip's line, not across the strip
        ClipLineTop(column, line[3]);
    // Widths at the rows' scale (keyframed: known once the screen has run a frame), centred on the line.
    float width[kTabCount], total = 0.0f;
    for (int t = 0; t < kTabCount; t++) {
        width[t] = 0.0f;
        if (!mTabText[t])
            continue;
        mTabText[t]->mScale = row->mScale;
        t3Vector extent;
        mTabText[t]->getTextExtent(&extent);
        width[t] = extent.x + 2.0f * kTabPad;
        total += width[t] + (t ? kTabSpace : 0.0f);
    }
    float icon = triangle->mSize.x;
    cUIVector* bar = (cUIVector*)focusBar;
    float height = bar->mAttrVector.mNumVertices >= 3 ? bar->mpVertexPosition[2].y : 20.0f;
    float centre = (line[0] + line[2]) * 0.5f;
    float top = line[1] - kStripGap - height;
    float x = centre - total * 0.5f;
    float alpha = help->mColour.A;          // the rows' fade in (the screen's keyframes)
    // The active name turns white as the focus bar appears (its vertex colours are 0..255), as the focused row's does.
    float on = bar->mAttrVector.mNumVertices ? bar->mpVertexColour[0].A / 255.0f : 1.0f;
    on = on < 0.0f ? 0.0f : on > 1.0f ? 1.0f : on;
    for (int t = 0; t < kTabCount; t++) {
        mBox[t][0] = x;
        mBox[t][1] = width[t];
        if (mTabText[t]) {
            mTabText[t]->mPosition.x = x + width[t] * 0.5f;
            mTabText[t]->mPosition.y = top + height * 0.5f;
            float k = t == mTab ? on : 0.0f;
            mTabText[t]->mColour = tARGB(alpha, kTabOff.R + (kTabOn.R - kTabOff.R) * k,
                                         kTabOff.G + (kTabOn.G - kTabOff.G) * k,
                                         kTabOff.B + (kTabOn.B - kTabOff.B) * k);
        }
        x += width[t] + kTabSpace;
    }
    for (int i = 0; i < 2; i++) {
        if (!mShoulder[i])
            continue;
        mShoulder[i]->mSize = triangle->mSize;
        mShoulder[i]->mPosition.x = i ? centre + total * 0.5f + kIconGap + icon * 0.5f
                                      : centre - total * 0.5f - kIconGap - icon * 0.5f;
        mShoulder[i]->mPosition.y = top + height * 0.5f;
        mShoulder[i]->mColour.A = alpha;
    }
    // The highlight: the active tab's box, sliding there over kSlideSeconds after a switch.
    float to = mBox[mTab][0], toW = mBox[mTab][1];
    float f = 1.0f;
    if (mSlideFrom >= 0.0f && mSlideFromW > 0.0f) {
        f = (float)((HostMonotonicNs() - mSlideStart) / 1e9) / kSlideSeconds;
        if (f >= 1.0f)
            f = 1.0f, mSlideFrom = -1.0f;
    }
    float e = 1.0f - (1.0f - f) * (1.0f - f) * (1.0f - f);      // ease out
    mBarAt[0] = f < 1.0f ? mSlideFrom + (to - mSlideFrom) * e : to;
    mBarAt[1] = f < 1.0f ? mSlideFromW + (toW - mSlideFromW) * e : toW;
    if (mTabBar) {
        mTabBar->mPosition.x = mBarAt[0];
        mTabBar->mPosition.y = top;
        const float corner[4][2] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}};
        for (int v = 0; v < 4; v++) {
            mTabBar->mpVertexPosition[v].x = corner[v][0] * mBarAt[1];
            mTabBar->mpVertexPosition[v].y = corner[v][1] * height;
            mTabBar->mpVertexColour[v] = bar->mpVertexColour[v];
        }
    }
}

/** Each frame, before the screen draws (its transitions included): the strip follows the menu. */
void cPCStateGraphicsOptions::onPreRender2D()
{
    cUIState::onPreRender2D();
    layoutStrip();
    markRows();
}

/**
 * A popup closed. "Apply changes?": yes applies, then leaves (after "Keep these settings?" when display rows were
 * applied); no drops the changes and leaves; back stays. "Keep these settings?": a yes keeps the display settings,
 * a no or the timeout reverts them (then leaves, if that was the way out).
 */
void cPCStateGraphicsOptions::onPopupEvent(cUIState* popup, unsigned int event)
{
    if (event != cUIState::kONPOPUPDESTROY || popup->mHashName != GetHashValue32("111resetopts"))
        return;
    int asking = mAsking;
    bool yes = popup->getData(2) != 0;
    mAsking = 0;
    if (asking == 1) {
        if (((cPCPopupApply*)popup)->mBack) {
            HostLog("pc", "graphics options: apply prompt backed out of");
        } else if (yes) {
            mLeaveAfter = 1;
            mDeferred = kDoApply;
        } else {
            mDeferred = kDoLeave;
        }
        return;
    }
    if (yes)
        PlatGfxDisplayConfirm();
    else
        PlatGfxDisplayRevert();
    HostLog("pc", "graphics options: display settings %s", yes ? "kept" : "reverted");
    fill();
    showHelp();
    if (mLeaveAfter)
        mDeferred = kDoLeave;
}

/** The deferred action of a closed popup (onPopupEvent), once it is gone. */
void cPCStateGraphicsOptions::onUpdate()
{
    cUIState::onUpdate();
    int what = mDeferred;
    mDeferred = kDoNothing;
    if (what == kDoApply)
        apply();
    else if (what == kDoLeave)
        back();
}

void cPCStateGraphicsOptions::back()
{
    cUIMenu* m = menu();
    cUIThing* item = m ? m->mpSelected : 0;
    if (!item) {
        leave(0);
        return;
    }
    onWidgetEvent(item, cUIState::kONPREV);     // as cUIMenu::onInput's back: the state's event, then the animation
    if (onWidgetMenu(m, cUIMenu::kONPREVIOUS, m->mScrollItemCurrent - m->mScrollItemOffset) & 0x100) {
        unsigned short frame = item->getKeyframerEvent(3);
        if (frame != cUIScreen::kNoFrame)
            cUIScreen_playFrame(mpScreen, frame, 1);
    }
}

/** A new Graphics Options state, for the Options list (pc/options.cpp). */
cUIState* PcNewGraphicsOptions(cUIEngine* engine)
{
    return new ("cPCStateGraphicsOptions", 0, 0) cPCStateGraphicsOptions(engine);
}
