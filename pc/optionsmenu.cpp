// pc/optionsmenu.cpp: the PC's tabbed option pages (see optionsmenu.h; rounds O1, O3, K2; docs/port/OPTIONS.md).
// Host build only.
//
// Round K2 moved the page itself here from pc/graphicsoptions.cpp (round O1 / O3), so that Graphics Options and
// Controls share it: the screen, the tab strip, the scrolling, the staged changes and the popups.
#define HOST 1
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "optionsmenu.h"

#include "fe/fepopupoptionreset.h"
#include "ui/uidata.h"
#include "ui/uigroup.h"
#include "ui/uiengine.h"
#include "ui/uiicon.h"
#include "ui/uiinput.h"
#include "ui/uilistbox.h"
#include "ui/uimenu.h"
#include "ui/uiscreen.h"
#include "ui/uislider.h"
#include "ui/uistatestack.h"
#include "ui/uitext.h"
#include "ui/uitexturebank.h"
#include "ui/uivector.h"

#include "../host/plat/eekernel.h"
#include "../host/plat/hostlog.h"

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag) __asm__("playFrame__9cUIScreenUsi");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern tARGB gStaticColour;

namespace {

/** The seconds "Keep these settings?" waits before it reverts. */
enum { kKeepSeconds = 15 };

/**
 * The button help of "11my_rules", by its objects' hash names (their names are not known): the cross line ("Enter
 * game" on Custom Rules; "Select" here on a row with an action), the square line ("Options"; "Apply changes" here
 * while changes are staged, round K2), each a text and an icon. The triangle and its "Previous" stay.
 */
const unsigned int kCrossText = 0x069acf73;
const unsigned int kCrossIcon = 0x00077698;
const unsigned int kSquareText = 0x069acf75;
const unsigned int kSquareIcon = 0x007769a1;

/** The colours of a row with a staged change: the focus bar's orange, and on the focused row (on the bar) pale gold;
 *  a row without one gets the rows' own back (kTabOff / kTabOn). */
const tARGB kStagedOff(1.0f, 155.0f / 255.0f, 62.0f / 255.0f, 0.0f);
const tARGB kStagedOn(1.0f, 1.0f, 0.85f, 0.35f);

/** What a closing popup asks the menu to do once it is gone (a state cannot be pushed while a popup closes). */
enum { kDoNothing = 0, kDoApply = 1, kDoLeave = 2 };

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

/**
 * Round F2: the game's slider, as Sound Options draws its volumes ("141advsettings": the cUISlider "2sl" .. "4sl"):
 * its bar and knob are the FE texture bank's elements, a 160 x 18 bar and an 18 x 15 knob 2 below the bar's top, on
 * draw layers 11 and 12 (the screen's units, 640 x 480).
 */
const int kTexSliderBar = 0x07a2fac2;
const int kTexSliderKnob = 0x07bbb1e8;
const float kBarHeight = 18.0f;
const float kKnobWidth = 18.0f, kKnobHeight = 15.0f, kKnobTop = 2.0f;
const unsigned kBarLayer = 11, kKnobLayer = 12;

/** A slider row's layout between the value arrows: the gap after the left arrow, the bar's width (it shows a place,
 *  so it is shorter than Sound Options' 160), and the gap between the bar and the value. */
const float kBarGap = 4.0f;
const float kBarWidth = 56.0f;
const float kValueGap = 6.0f;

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


/**
 * Adds @p label to @p box (entry data @p data: its step from the current choice): "kT_NAME" the game's text of that
 * name, "@xxxxxxxx" the game's text with that string id, On / Off / Yes / No the game's own, a hand-set value too long
 * with " (custom)" the value alone, else the ASCII text.
 */
void AddLabel(cUIListBox* box, const char* label, int data)
{
    if (!strncmp(label, "kT_", 3)) {
        box->addEntryByStringID(GetHashValue32(label), (void*)(long)data);
        return;
    }
    if (label[0] == '@') {
        box->addEntryByStringID((int)strtoul(label + 1, 0, 16), (void*)(long)data);
        return;
    }
    for (unsigned i = 0; i < sizeof(kGameTexts) / sizeof(kGameTexts[0]); i++)
        if (!strcmp(label, kGameTexts[i].label)) {
            box->addEntryByStringID(GetHashValue32(kGameTexts[i].id), (void*)(long)data);
            return;
        }
    if (IsCustom(label) && strlen(label) > kValueChars) {
        char value[kPlatChoiceLabelMax];                    // too long with " (custom)": the value alone
        snprintf(value, sizeof value, "%.*s", (int)(strlen(label) - (sizeof kCustom - 1)), label);
        box->addEntryByAsciiString(value, data);
        return;
    }
    box->addEntryByAsciiString(label, data);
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

/** Round C5: a page's own yes / no question (cPCStateTabbedMenu::ask); back answers no. */
struct cPCPopupQuestion : public cPCPopupYesNo {
    cPCPopupQuestion(cUIEngine* engine, cUIState* owner, const char* question) : cPCPopupYesNo(engine, owner)
    {
        snprintf(mQuestion, sizeof mQuestion, "%s", question);
    }

    virtual void onCreateScreen()
    {
        cFEPopupOptionReset::onCreateScreen();
        ask(mQuestion);
    }

    virtual void onWidgetEvent(cUIThing* widget, unsigned int event)
    {
        if (event == cUIState::kONPREV) {
            if (mpEngine->mpSound)
                mpEngine->mpSound->playSound(cUISoundInterface::kMenuCancel);
            answerNo();
            return;
        }
        cFEPopupOptionReset::onWidgetEvent(widget, event);
    }

    char mQuestion[256];
};

} // namespace

cPCStateTabbedMenu::cPCStateTabbedMenu(cUIEngine* engine, int stateId, const char* title, const char* logName,
                                       const char* const* tabs, int numTabs)
    : cFEState(engine), mTitle(title), mLogName(logName), mTabNames(tabs),
      mNumTabs(numTabs < 1 ? 1 : numTabs > kMaxTabs ? kMaxTabs : numTabs), mTab(0), mOffset(0), mTabBar(0),
      mSlideFrom(-1.0f), mSlideFromW(0.0f), mSlideStart(0), mAsking(0), mLeaveAfter(0), mForwarding(0), mDeferred(0),
      mMarked(0), mLists(0), mArrowsHidden(false), mSliders(0)
{
    const sPCTrack none = {0.0f, 0.0f, false};
    for (int i = 0; i < kScreenRows; i++) {
        mSlider[i] = 0;
        mTextTrack[i] = mBoxTrack[i] = none;
    }
    mArrowTrack = mColumnTrack = mRightTrack = none;
    mHashName = stateId;
    for (int t = 0; t < kMaxTabs; t++) {
        mTabText[t] = 0;
        mFocus[t] = -1;
        mBox[t][0] = mBox[t][1] = 0.0f;
    }
    mShoulder[0] = mShoulder[1] = 0;
    mBarAt[0] = mBarAt[1] = 0.0f;
}

bool cPCStateTabbedMenu::rowWraps(int, int)
{
    return true;
}

bool cPCStateTabbedMenu::rowSlider(int, int)
{
    return false;
}

float cPCStateTabbedMenu::valueShift()
{
    return 0.0f;
}

float cPCStateTabbedMenu::valueBoxShift()
{
    return valueShift() * 0.5f;
}

bool cPCStateTabbedMenu::rowActive(int, int)
{
    return true;
}

bool cPCStateTabbedMenu::rowSelectable(int, int)
{
    return false;
}

void cPCStateTabbedMenu::selectRow(int, int)
{
}

void cPCStateTabbedMenu::onAnswer(bool)
{
}

cUIState* cPCStateTabbedMenu::backState(int misc)
{
    return mpEngine->mpCustom->getPrevState(this, misc);
}

cUIState* cPCStateTabbedMenu::forwardState()
{
    return 0;
}

bool cPCStateTabbedMenu::compactRows(float*, float*)
{
    return false;
}

/** Round C6: @p t's place on the screen (its parents' positions added: the screen's units). */
static void AbsXY(cUIThing* t, float* x, float* y)
{
    *x = *y = 0.0f;
    for (cUIThing* p = t; p; p = p->mpParent)
        *x += p->mPosition.x, *y += p->mPosition.y;
}

bool cPCStateTabbedMenu::rowGeometry(int i, float* box, float* column, float* alpha)
{
    cUIThing* pair = Find(mpScreen, RowName(i, ""));
    cUIThing* text = Find(mpScreen, RowName(i, "t"));
    cUIThing* bar = Find(mpScreen, "hl");
    cUIThing* line = mpScreen ? mpScreen->getObjectByHashName(kColumnLine) : 0;
    float lb[4];
    if (!pair || !text || !pair->mAttr.isVisible())
        return false;
    float x, y, bx, by;
    AbsXY(pair, &x, &y);
    box[1] = y, box[3] = y + pair->mSize.y;
    box[0] = x, box[2] = x + pair->mSize.x;
    cUIVector* v = (cUIVector*)bar;
    if (v && v->mAttrVector.mNumVertices >= 3) {    // across: the focus bar's extent
        AbsXY(bar, &bx, &by);
        float lo = v->mpVertexPosition[0].x, hi = lo;
        for (int k = 1; k < (int)v->mAttrVector.mNumVertices; k++) {
            lo = v->mpVertexPosition[k].x < lo ? v->mpVertexPosition[k].x : lo;
            hi = v->mpVertexPosition[k].x > hi ? v->mpVertexPosition[k].x : hi;
        }
        box[0] = bx + lo, box[2] = bx + hi;
    }
    *column = line && ChildrenBox(line, lb) ? lb[0] : (box[0] + box[2]) * 0.5f;
    *alpha = text->mColour.A;
    return true;
}

bool cPCStateTabbedMenu::buttonLine(int k, float* box)
{
    static const unsigned int kIcons[3] = {kCrossIcon, kTriangleIcon, kSquareIcon};
    cUIThing* icon = k >= 0 && k < 3 && mpScreen ? mpScreen->getObjectByHashName(kIcons[k]) : 0;
    if (!icon)
        return false;
    float x, y;
    AbsXY(icon, &x, &y);
    t3Vector at, size = icon->mSize;
    at.x = x, at.y = y, at.z = 0.0f;
    icon->applyPivot(&at, size);
    box[0] = at.x, box[1] = at.y, box[2] = at.x + icon->mSize.x, box[3] = at.y + icon->mSize.y;
    return icon->mAttr.isVisible() != 0;
}

void cPCStateTabbedMenu::setHelp(const char* text)
{
    cUIText* help = (cUIText*)Find(mpScreen, "rule help");
    if (help)
        SetWrapped(help, text);
}

void cPCStateTabbedMenu::forward()
{
    mForwarding = 1;
    if (!pending()) {
        back();                                 // (the screen's way out: its event, then its animation)
        return;
    }
    mAsking = 1;                                // "Apply changes?" (onPopupEvent), then leave forward
    mpEngine->mStateStack.pushPopup(new ("cPCPopupApply", 0x100, 0) cPCPopupApply(mpEngine, this));
}

void cPCStateTabbedMenu::ask(const char* question)
{
    mAsking = 3;
    mpEngine->mStateStack.pushPopup(new ("cPCPopupQuestion", 0x100, 0) cPCPopupQuestion(mpEngine, this, question));
    log("asks: %s", question);
}

bool cPCStateTabbedMenu::keepPrompt()
{
    return false;
}

void cPCStateTabbedMenu::onKeep(bool)
{
}

bool cPCStateTabbedMenu::busy()
{
    return false;
}

void cPCStateTabbedMenu::log(const char* fmt, ...)
{
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    HostLog("pc", "%s: %s", mLogName, buf);
}

cUIMenu* cPCStateTabbedMenu::menu()
{
    return (cUIMenu*)Find(mpScreen, "Menu");
}

int cPCStateTabbedMenu::focusedRow()
{
    cUIMenu* m = menu();
    return m ? (int)m->mScrollItemCurrent : 0;
}

/** Builds the screen: the Custom Rules layout with the page's title, the tab strip and the first tab. */
void cPCStateTabbedMenu::onCreateScreen()
{
    mpScreen = (cUIScreen*)cUIEngine_addScreenByHashName(mpEngine, this, GetHashValue32("11my_rules"), 0);
    if (!mpScreen)
        return;
    cUIScreen_playFrame(mpScreen, 0, 0);
    cUIText* title = (cUIText*)Find(mpScreen, "Title");
    if (title)
        title->setAsciiString(mTitle);
    const unsigned int hidden[] = {kCrossText, kCrossIcon, kSquareText, kSquareIcon};
    for (unsigned i = 0; i < sizeof(hidden) / sizeof(hidden[0]); i++) {
        cUIThing* thing = mpScreen->getObjectByHashName(hidden[i]);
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
    discard();
    makeStrip();
    makeSliders();
    cUIMenu* m = menu();
    if (m) {
        m->mAttr.mWrap = true;
        m->setScrollableMenu(rowCount(mTab) > 0 ? rowCount(mTab) : 1);
    }
    mOffset = 0;
    fill();
    if (m)
        m->setSelectedByIndex(selectableRow(0));
    showHelp();
    showButtons();
    log("opened");
}

void cPCStateTabbedMenu::fillRow(int i, int row)
{
    cUIThing* pair = Find(mpScreen, RowName(i, ""));
    cUIText* text = (cUIText*)Find(mpScreen, RowName(i, "t"));
    cUIListBox* box = (cUIListBox*)Find(mpScreen, RowName(i, "b"));
    if (!pair || !text || !box)
        return;
    mLists &= ~(1u << i);
    mSliders &= ~(1u << i);
    if (mSlider[i])
        mSlider[i]->setVisible(0);
    if (row < 0 || row >= rowCount(mTab)) {
        pair->setVisible(0);
        pair->setStatic(1);
        return;
    }
    pair->setVisible(1);
    const char* label = rowLabel(mTab, row);
    if (label[0] == '@')
        text->setUnicodeStringByID((int)strtoul(label + 1, 0, 16));
    else
        text->setAsciiString(label);
    box->deleteAllEntries();
    static sPlatChoice choices[kPlatChoicesMax];
    int current = 0;
    int n = rowChoices(mTab, row, choices, kPlatChoicesMax, &current);
    current = current < 0 || current >= n ? 0 : current;
    // The list box holds the previous choice (data -1), the current one (0) and the next (+1). It wraps at its ends,
    // so on a list the previous and next are the wrapped neighbours (two choices: the other one, once); on a slider
    // the box does not wrap and an end has no neighbour that side.
    bool slider = rowSlider(mTab, row) && mSlider[i] && n > 1;
    bool wrap = rowWraps(mTab, row) && !slider;
    int prev = Step(current, -1, n, wrap), next = Step(current, 1, n, wrap);
    int index = 0;
    if (prev >= 0 && prev != current) {
        AddLabel(box, choices[prev].label, -1);
        index = 1;
    }
    if (n > 0)
        AddLabel(box, choices[current].label, 0);
    if (next >= 0 && next != current && next != prev)
        AddLabel(box, choices[next].label, 1);
    if (n > 0)
        box->setCurrentEntryByIndex(index);
    if (n > 1)
        mLists |= 1u << i;
    box->setWrapping(wrap);
    if (slider) {                               // placed each frame (layoutColumns)
        mSliders |= 1u << i;
        mSlider[i]->mNumValues = n;
        mSlider[i]->mValue = current;
        mSlider[i]->setVisible(1);
    }
    SetActive(pair, text, box, rowActive(mTab, row));
}

void cPCStateTabbedMenu::fill()
{
    if (!mpScreen)
        return;
    for (int i = 0; i < kScreenRows; i++)
        fillRow(i, mOffset + i);
}

void cPCStateTabbedMenu::refresh()
{
    fill();
    showHelp();
    showButtons();
}

void cPCStateTabbedMenu::setTab(int tab)
{
    cUIMenu* m = menu();
    if (m)
        mFocus[mTab] = m->mScrollItemCurrent;
    mTab = (tab + mNumTabs) % mNumTabs;
    mSlideFrom = mBarAt[0];                 // the highlight slides from where it is now (mid-slide too)
    mSlideFromW = mBarAt[1];
    mSlideStart = HostMonotonicNs();
    if (m)
        m->setScrollableMenu(rowCount(mTab) > 0 ? rowCount(mTab) : 1);
    mOffset = 0;
    fill();
    if (m)
        m->setSelectedByIndex(selectableRow(mFocus[mTab] < 0 ? 0 : mFocus[mTab]));    // scrolls to it (kSCROLLUPDATE)
    showHelp();
    showButtons();
}

void cPCStateTabbedMenu::reopen(int row)
{
    cUIMenu* m = menu();
    if (m)
        m->setScrollableMenu(rowCount(mTab) > 0 ? rowCount(mTab) : 1);
    mOffset = 0;
    fill();
    if (m)
        m->setSelectedByIndex(selectableRow(row < 0 ? 0 : row));
    showHelp();
    showButtons();
}

cUIThing* cPCStateTabbedMenu::makeObject(unsigned int from, const char* name)
{
    return MakeObject(mpScreen, from, name);
}

void cPCStateTabbedMenu::change(int row, int delta)
{
    if (row < 0 || row >= rowCount(mTab) || !delta)
        return;
    static sPlatChoice choices[kPlatChoicesMax];
    int current = 0;
    int n = rowChoices(mTab, row, choices, kPlatChoicesMax, &current);
    int next = Step(current, delta, n, rowWraps(mTab, row) && !rowSlider(mTab, row));
    if (next < 0 || next == current)
        return;
    log("%s = %s (staged)", rowLabel(mTab, row), choices[next].value);
    changeRow(mTab, row, choices[next]);
    refresh();
}

void cPCStateTabbedMenu::apply()
{
    commit();
    log("changes applied");
    refresh();
    if (keepPrompt()) {
        mAsking = 2;
        mpEngine->mStateStack.pushPopup(new ("cPCPopupKeepDisplay", 0x100, 0) cPCPopupKeepDisplay(mpEngine, this));
    } else if (mLeaveAfter) {
        back();
    }
}

void cPCStateTabbedMenu::leave(int misc)
{
    mLeaveAfter = 0;
    discard();
    submit();
    cUIState* prev = mForwarding ? forwardState() : backState(misc);     // round C6: forward() or back
    mForwarding = 0;
    if (prev)
        mpEngine->mStateStack.push(prev);
}

void cPCStateTabbedMenu::showButtons()
{
    if (!mpScreen)
        return;
    bool staged = pending(), select = rowSelectable(mTab, focusedRow()) && !busy();
    const struct {
        unsigned int text, icon;
        bool on;
        const char* label;
    } lines[2] = {{kSquareText, kSquareIcon, staged, "Apply changes"}, {kCrossText, kCrossIcon, select, "Select"}};
    for (int i = 0; i < 2; i++) {
        cUIText* text = (cUIText*)mpScreen->getObjectByHashName(lines[i].text);
        cUIThing* icon = mpScreen->getObjectByHashName(lines[i].icon);
        if (text) {
            if (lines[i].on)
                text->setAsciiString(lines[i].label);
            text->setVisible(lines[i].on);
        }
        if (icon)
            icon->setVisible(lines[i].on);
    }
}

void cPCStateTabbedMenu::markRows()
{
    cUIMenu* m = menu();
    unsigned int marked = 0;
    int count = rowCount(mTab);
    for (int i = 0; pending() && i < kScreenRows && mOffset + i < count; i++)   // (nothing staged: no queries)
        if (rowStaged(mTab, mOffset + i))
            marked |= 1u << i;
    for (int i = 0; i < kScreenRows; i++) {
        unsigned int bit = 1u << i;
        if (!((marked | mMarked) & bit))
            continue;                           // never marked: the game's own colours
        bool focused = m && (int)m->mScrollItemCurrent - mOffset == i;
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

void cPCStateTabbedMenu::showHelp()
{
    cUIText* help = (cUIText*)Find(mpScreen, "rule help");
    int row = focusedRow();
    if (!help || row >= rowCount(mTab))
        return;
    char text[200];
    text[0] = 0;
    rowHelp(mTab, row, text, sizeof text);
    SetWrapped(help, text);
}

/**
 * L1 / R1 switch tabs from any row, with the menu's left-right sound. With staged changes, square applies them and
 * back asks "Apply changes?" first. Cross on a row with an action does it. While the page is busy (a rebinding's
 * capture), it takes every input.
 */
bool cPCStateTabbedMenu::onInputBegin(cUIInput* input)
{
    if (busy())
        return true;
    if (input->isOption()) {                    // square: "Apply changes" (nothing staged: the screen's own is unused)
        if (pending()) {
            if (mpEngine->mpSound)
                mpEngine->mpSound->playSound(cUISoundInterface::kMenuSelect);
            apply();
        }
        return true;
    }
    if (input->isPrevious() && pending()) {
        if (mpEngine->mpSound)
            mpEngine->mpSound->playSound(cUISoundInterface::kMenuSelect);
        mAsking = 1;
        mpEngine->mStateStack.pushPopup(new ("cPCPopupApply", 0x100, 0) cPCPopupApply(mpEngine, this));
        return true;
    }
    if (input->isNext() && rowSelectable(mTab, focusedRow())) {
        if (mpEngine->mpSound)
            mpEngine->mpSound->playSound(cUISoundInterface::kMenuSelect);
        selectRow(mTab, focusedRow());
        refresh();
        return true;
    }
    if (!input->isLShift1() && !input->isRShift1())
        return false;
    setTab(mTab + (input->isRShift1() ? 1 : -1));
    if (mpEngine->mpSound)
        mpEngine->mpSound->playSound(cUISoundInterface::kMenuNavHorizontal);
    return true;
}

void cPCStateTabbedMenu::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (!widget)
        return;
    switch (event) {
    case cUIState::kONCHANGE: {
        int data = ((cUIListBox*)widget)->getCurrentEntryData();
        for (int i = 0; i < kScreenRows; i++)
            if (widget->mHashName == GetHashValue32(RowName(i, "b")))
                change(mOffset + i, data);
        break;
    }
    case cUIState::kONGAINFOCUS:
        showHelp();
        showButtons();
        break;
    case cUIState::kONPREV:                     // nothing staged (onInputBegin asks first otherwise)
        leave(widget->mMiscData);
        break;
    }
}

/**
 * The menu: kISHIGHLIGHTABLE skips greyed-out rows and those past the tab's; kSCROLLUPDATE (the menu scrolled to a new
 * offset) refills the rows, as Custom Rules does; kONMISC is swallowed as on the game's screens.
 */
int cPCStateTabbedMenu::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int index)
{
    switch (event) {
    case cUIMenu::kONMISC:
        return 0x100;
    case cUIMenu::kISHIGHLIGHTABLE:
        return (int)index < rowCount(mTab) && rowActive(mTab, (int)index);
    case cUIMenu::kSCROLLUPDATE:
        mOffset = (int)index;
        fill();
        return 0x101;
    }
    return 0x101;
}

int cPCStateTabbedMenu::selectableRow(int from)
{
    int count = rowCount(mTab);
    for (int k = 0; k < count; k++) {
        int row = (from + k) % count;
        if (rowActive(mTab, row))
            return row;
    }
    return 0;
}

/**
 * Round F2: @p t's x as the screen last set it: the x this page gave it (@p track) stands until the screen's
 * keyframes move it again (the intro, a row's focus), whose x is then the new base.
 */
static float BaseX(cUIThing* t, sPCTrack& track)
{
    if (!track.valid || t->mPosition.x != track.set)
        track.base = t->mPosition.x, track.valid = true;
    return track.base;
}

/** Round F2: sets @p t's x to @p x and notes it (BaseX). */
static void PlaceX(cUIThing* t, sPCTrack& track, float x)
{
    t->mPosition.x = track.set = x;
}

/** The 3-float vector (@p x, @p y, 0). */
static t3Vector V3(float x, float y)
{
    t3Vector v;
    v.x = x, v.y = y, v.z = 0.0f;
    return v;
}

/** An icon of the game's slider (round F2): made from the triangle icon's record, showing @p texture, on @p layer. */
static cUIIcon* SliderPart(cUIScreen* screen, cUITextureBank& bank, int texture, unsigned layer, const char* name)
{
    tUIBaseObject* rec = Record(screen, kTriangleIcon);
    const cTextureElement* element = bank.getElementByHashname(texture);
    cUIIcon* icon = rec && element ? (cUIIcon*)screen->createObjectByStruct(rec) : 0;
    if (!icon)
        return 0;
    icon->mHashName = GetHashValue32(name);
    icon->mpEvents = 0;
    icon->setElement(element);
    icon->mAttr.mPivot = kPivotTopLeft;
    icon->mAttr.mLayer = layer;
    icon->mColour = tARGB(1.0f, 1.0f, 1.0f, 1.0f);
    icon->setVisible(1);
    return icon;
}

/**
 * Round F2: a slider for each screen row, built as the screen data builds Sound Options' (cUIScreen::
 * createObjectByStruct, kUIObj_Slider): a cUISlider owning a bar and a knob icon, which it draws (render2D: the knob
 * at mValue of mNumValues along the bar). In the screen's root group, placed each frame (layoutColumns); hidden
 * until a slider row shows on its screen row. The rows' list boxes keep the input, so a slider moves as a list does.
 */
void cPCStateTabbedMenu::makeSliders()
{
    cUITextureBank& bank = mpEngine->mTextureBank;
    for (int i = 0; i < kScreenRows; i++) {
        char name[24];
        snprintf(name, sizeof name, "pc slider bar %d", i);
        cUIIcon* bar = SliderPart(mpScreen, bank, kTexSliderBar, kBarLayer, name);
        snprintf(name, sizeof name, "pc slider knob %d", i);
        cUIIcon* knob = SliderPart(mpScreen, bank, kTexSliderKnob, kKnobLayer, name);
        if (!bar || !knob) {
            delete bar;
            delete knob;
            continue;
        }
        cUISlider* slider = new ("cUISlider", 0x20000000, 0) cUISlider(mpScreen, 0);
        snprintf(name, sizeof name, "pc slider %d", i);
        slider->mHashName = GetHashValue32(name);
        slider->mAttr.mPivot = kPivotTopLeft;
        bar->mpParent = knob->mpParent = slider;
        bar->mPosition = V3(0.0f, 0.0f);
        bar->mSize = V3(kBarWidth, kBarHeight);
        knob->mPosition = V3(0.0f, kKnobTop);
        knob->mSize = V3(kKnobWidth, kKnobHeight);
        slider->mpObjBackground = bar;
        slider->mpObjKnob = knob;
        slider->mNumValues = 2;
        slider->setVisible(0);
        mpScreen->rootGroupPushBack(slider);
        mSlider[i] = slider;
    }
}

/**
 * Round F2, each frame: the value column valueShift() to the left of the screen's (the rows' names, the dashed line
 * between names and values, the left value arrow; a list row's value stays centred between the arrows), and each
 * slider row's parts between the arrows: the slider (on the row's fade, dimmed on a greyed-out row), then the value.
 * The screen's keyframes place these objects (BaseX follows them).
 */
void cPCStateTabbedMenu::layoutColumns()
{
    float shift = valueShift();
    cUIThing* left = Find(mpScreen, "arrw_left");
    cUIThing* right = Find(mpScreen, "arrw_right");
    cUIThing* column = mpScreen->getObjectByHashName(kColumnLine);
    if (!left || !right)
        return;
    PlaceX(left, mArrowTrack, BaseX(left, mArrowTrack) - shift);
    if (column)
        PlaceX(column, mColumnTrack, BaseX(column, mColumnTrack) - shift);
    float bar[2], rightX;
    if (compactRows(bar, &rightX)) {            // round C6: a narrower block (the controller page)
        cUIVector* hl = (cUIVector*)Find(mpScreen, "hl");
        float px, py;
        PlaceX(right, mRightTrack, BaseX(right, mRightTrack) - rightX);
        if (hl && hl->mAttrVector.mNumVertices == 4) {
            float lo = hl->mpVertexPosition[0].x, hi = lo;
            for (int v = 1; v < 4; v++) {
                lo = hl->mpVertexPosition[v].x < lo ? hl->mpVertexPosition[v].x : lo;
                hi = hl->mpVertexPosition[v].x > hi ? hl->mpVertexPosition[v].x : hi;
            }
            for (int v = 0; v < 4; v++)         // its left corners at 0, its right ones at the width
                hl->mpVertexPosition[v].x = hl->mpVertexPosition[v].x > lo + 0.5f * (hi - lo) ? bar[1] - bar[0] : 0.0f;
            AbsXY(hl->mpParent, &px, &py);
            hl->mPosition.x = bar[0] - px;
        }
    }
    for (int i = 0; i < kScreenRows; i++) {
        cUIThing* pair = Find(mpScreen, RowName(i, ""));
        cUIThing* text = Find(mpScreen, RowName(i, "t"));
        cUIThing* box = Find(mpScreen, RowName(i, "b"));
        if (!pair || !text || !box)
            continue;
        PlaceX(text, mTextTrack[i], BaseX(text, mTextTrack[i]) - shift);
        float boxX = BaseX(box, mBoxTrack[i]) - valueBoxShift();
        bool slider = (mSliders >> i) & 1 && mSlider[i];
        box->mAttr.mPivot = slider ? kPivotTopLeft : kPivotTopCenter;
        if (!slider) {
            PlaceX(box, mBoxTrack[i], boxX);
            continue;
        }
        float x = 0.0f, y = 0.0f;               // the row on the screen (the arrows are the screen's own objects)
        for (cUIThing* p = pair; p; p = p->mpParent)
            x += p->mPosition.x, y += p->mPosition.y;
        float bar = left->mPosition.x + left->mSize.x + kBarGap;
        PlaceX(box, mBoxTrack[i], bar + kBarWidth + kValueGap - x);
        cUISlider* s = mSlider[i];
        s->mPosition = V3(bar, y + (pair->mSize.y - kBarHeight) * 0.5f);
        float grey = pair->mAttr.mStatic ? 0.5f : 1.0f;     // a greyed-out row (SetActive)
        tARGB colour(text->mColour.A * grey, 1.0f, 1.0f, 1.0f);
        s->mpObjBackground->mColour = colour;
        s->mpObjKnob->mColour = colour;
    }
}

void cPCStateTabbedMenu::makeStrip()
{
    for (int t = 0; t < mNumTabs; t++) {
        char name[24];
        snprintf(name, sizeof name, "pc tab %d", t);
        mTabText[t] = (cUIText*)MakeObject(mpScreen, GetHashValue32(RowName(0, "t")), name);
        if (mTabText[t]) {
            mTabText[t]->setAsciiString(mTabNames[t]);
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

void cPCStateTabbedMenu::layoutStrip()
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
    float width[mNumTabs], total = 0.0f;
    for (int t = 0; t < mNumTabs; t++) {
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
    for (int t = 0; t < mNumTabs; t++) {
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

/**
 * Each frame, before the screen draws (its transitions included): the strip follows the menu, the staged rows are
 * marked, and the value arrows show only on a row whose value left / right changes.
 */
void cPCStateTabbedMenu::onPreRender2D()
{
    cUIState::onPreRender2D();
    layoutStrip();
    layoutColumns();
    markRows();
    cUIMenu* m = menu();
    int screen = m ? (int)m->mScrollItemCurrent - mOffset : -1;
    bool list = screen >= 0 && screen < kScreenRows && (mLists >> screen) & 1;
    if (list == !mArrowsHidden)
        return;                                 // as they are (a page whose rows all change: never touched)
    mArrowsHidden = !list;
    const char* const arrows[2] = {"arrw_left", "arrw_right"};
    for (int i = 0; i < 2; i++) {
        cUIThing* arrow = Find(mpScreen, arrows[i]);
        if (arrow)
            arrow->setVisible(list);
    }
}

/**
 * A popup closed. "Apply changes?": yes applies, then leaves (after "Keep these settings?" when the page asks it); no
 * drops the changes and leaves; back stays. "Keep these settings?": onKeep (yes, or no / the time-out), then leaves if
 * that was the way out.
 */
void cPCStateTabbedMenu::onPopupEvent(cUIState* popup, unsigned int event)
{
    if (event != cUIState::kONPOPUPDESTROY || popup->mHashName != GetHashValue32("111resetopts"))
        return;
    int asking = mAsking;
    bool yes = popup->getData(2) != 0;
    mAsking = 0;
    if (asking == 3) {                          // round C5: the page's own question
        log("answered %s", yes ? "yes" : "no");
        onAnswer(yes);
        refresh();
        return;
    }
    if (asking == 1) {
        if (((cPCPopupApply*)popup)->mBack) {
            mForwarding = 0;                    // round C6: back stays (a forward() too)
            log("apply prompt backed out of");
        } else if (yes) {
            mLeaveAfter = 1;
            mDeferred = kDoApply;
        } else {
            mDeferred = kDoLeave;
        }
        return;
    }
    onKeep(yes);
    refresh();
    if (mLeaveAfter)
        mDeferred = kDoLeave;
}

/** The deferred action of a closed popup (onPopupEvent), once it is gone. */
void cPCStateTabbedMenu::onUpdate()
{
    cUIState::onUpdate();
    int what = mDeferred;
    mDeferred = kDoNothing;
    if (what == kDoApply)
        apply();
    else if (what == kDoLeave)
        back();
}

void cPCStateTabbedMenu::back()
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
