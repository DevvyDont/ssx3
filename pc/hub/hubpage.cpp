// pc/hub/hubpage.cpp: the online hub's page base, cPCHubPage (round H1; pc/hub/hubpage.h). Host build only.
#include <stdio.h>
#include <string.h>

#define HOST 1
#include "hubpage.h"

#include "fe/fecustom.h"
#include "fe/festatetransition.h"
#include "fe/fepopupoptionreset.h"
#include "fe/keyboardpopup.h"
#include "ui/uiengine.h"
#include "ui/uiinput.h"
#include "ui/uiscreen.h"
#include "ui/uistatestack.h"
#include "ui/uitext.h"
#include "ui/uivector.h"

#include "../../host/plat/hostlog.h"
#include "../textentry.h"

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag) __asm__("playFrame__9cUIScreenUsi");
int cUIScreen_getFrameByLabel(cUIScreen* self, int hash) __asm__("getFrameByLabel__9cUIScreenUi");
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");

namespace {

/** The page's id: the PS2's online menu (cFECustom::getPrevState(9) builds the main menu offline). */
const int kPageId = 9;
/**
 * The layout, in the screen's units (640 x 448), as Track Packs' (pc/fe/trackpacks.cpp): the names and the values
 * move left by kShift (the values by kBoxShift), the focus bar ends at kBarRight, the panel fills kPanelX .. kPanelX
 * + kPanelW from the first row down.
 */
const float kShift = 193.0f, kBoxShift = 165.0f, kBarRight = 432.0f, kPanelX = 446.0f, kPanelW = 180.0f;
const float kHeadScale = 0.55f, kSubScale = 0.5f, kTextScale = 0.4f, kLine = 11.0f, kSubLine = 16.0f;
/** The level / progress slot: a square frame at the panel's right edge, beside the level's text. */
const float kSlot = 16.0f, kSlotEdge = 1.5f;

cUIThing* Find(cUIScreen* screen, const char* name)
{
    return screen ? screen->getObjectByHashName(GetHashValue32(name)) : 0;
}

void Absolute(cUIThing* thing, float* x, float* y)
{
    *x = *y = 0.0f;
    for (cUIThing* p = thing; p; p = p->mpParent)
        *x += p->mPosition.x, *y += p->mPosition.y;
}

void Place(cUIText* text, float x, float y, float scale, const tARGB& colour)
{
    text->mPosition.x = x;
    text->mPosition.y = y;
    text->mScale.x = text->mScale.y = scale;
    text->mAttr.mPivot = kPivotTopLeft;
    text->mColour = colour;
}

/** A filled box of the copied focus bar @p v at (@p x, @p y), @p w x @p h, colour (0-255) @p r @p g @p b. */
void Box(cUIVector* v, float x, float y, float w, float h, float alpha, float r, float g, float b, bool on)
{
    if (!v)
        return;
    const float corner[4][2] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}};
    v->mPosition.x = x;
    v->mPosition.y = y;
    for (int k = 0; k < 4; k++) {
        v->mpVertexPosition[k].x = corner[k][0] * w;
        v->mpVertexPosition[k].y = corner[k][1] * h;
        v->mpVertexColour[k] = tARGB(255.0f * alpha, r, g, b);
    }
    v->setVisible(on);
}

enum { kPopupWrap = 240 };     ///< the popup question's wrap width, in screen units (the frame is about 330 wide)

/** The game's yes / no popup ("111resetopts", Options' reset) with the page's question. */
struct cPCHubPopup : public cFEPopupOptionReset {
    cPCHubPopup(cUIEngine* engine, cUIState* owner, const char* q) : cFEPopupOptionReset(engine, owner)
    {
        snprintf(mQ, sizeof mQ, "%s", q);
    }
    virtual void onCreateScreen()
    {
        cFEPopupOptionReset::onCreateScreen();
        cUIText* text = (cUIText*)Find(mpScreen, "reset text");
        if (!text)
            return;
        unsigned short buf[160];
        int i = 0;
        for (; mQ[i] && i < (int)(sizeof buf / sizeof buf[0]) - 1; i++)
            buf[i] = (unsigned char)mQ[i];
        buf[i] = 0;
        // The reset text has no wrap width (mSize.x 0: Options' one-line question), and a 52-character question ran
        // over the frame's edges (H1's frames): cUIText::setUnicodeStringWrap breaks the lines at kPopupWrap (it
        // measures the advances times mScale.x against mSize.x), then the width goes back
        float width = text->mSize.x;
        if (width <= 0 || width > kPopupWrap)
            text->mSize.x = kPopupWrap;
        text->setUnicodeStringWrap(buf);
        text->mSize.x = width;
    }
    char mQ[160];
};

} // namespace

cPCHubPage::cPCHubPage(cUIEngine* engine, const char* title, const char* logName, const char* const* tabs,
                       int numTabs)
    : cPCStateTabbedMenu(engine, kPageId, title, logName, tabs, numTabs), mHead(0), mLevel(0), mBarLeft(0.0f),
      mBarSaved(false), mFrames(0), mAskId(0), mLeaving(false), mIntroFocus(0),
      mKeyboard(0)
{
    for (int k = 0; k < kMaxLines; k++)
        mLine[k] = 0;
    mSlot[0] = mSlot[1] = 0;
    memset(mLabels, 0, sizeof mLabels);
}

float cPCHubPage::valueShift() { return kShift; }
float cPCHubPage::valueBoxShift() { return kBoxShift; }

char* cPCHubPage::label(int row)
{
    return mLabels[(row < 0 ? 0 : row) % kMaxRows];
}

int cPCHubPage::value(sPlatChoice* out, int max, int* current, const char* text)
{
    *current = 0;
    if (!text || !text[0] || max < 1)
        return 0;
    snprintf(out[0].value, sizeof out[0].value, "0");
    snprintf(out[0].label, sizeof out[0].label, "%s", text);
    return 1;
}

void cPCHubPage::makePanel()
{
    unsigned int text = GetHashValue32("0t");
    mHead = (cUIText*)makeObject(text, "pc hub head");
    for (int k = 0; k < kMaxLines; k++) {
        char name[24];
        snprintf(name, sizeof name, "pc hub line %d", k);
        mLine[k] = (cUIText*)makeObject(text, name);
    }
    if (badge()) {
        mLevel = (cUIText*)makeObject(text, "pc hub level");
        for (int k = 0; k < 2; k++) {
            mSlot[k] = (cUIVector*)makeObject(GetHashValue32("hl"), k ? "pc hub slot in" : "pc hub slot");
            if (mSlot[k] && mSlot[k]->mAttrVector.mNumVertices != 4)
                mSlot[k]->setVisible(0), mSlot[k] = 0;
        }
    }
}

void cPCHubPage::onCreateScreen()
{
    cPCStateTabbedMenu::onCreateScreen();
    if (!mpScreen)
        return;
    makePanel();
}

void cPCHubPage::onDestroyScreen()
{
    cPCStateTabbedMenu::onDestroyScreen();
}

void cPCHubPage::onUpdate()
{
    cPCStateTabbedMenu::onUpdate();
    mFrames++;
    if (mIntroFocus >= 0 && mFrames == 20) {
        reopen(mIntroFocus);
        mIntroFocus = -1;
    }
    if (mLeaving)                           // on its way out: the next page takes the events
        return;
    PcHubUpdate();
    PcHubEvent ev;
    while (!mLeaving && PcHubPoll(&ev))
        onHubEvent(ev);
    if (!mLeaving && !PcHubRacing() && PcHubNeedsSignIn()) {
        // round H6: H1's pages (online_ui = h1) go to the sign-in screen when the sign-in ends, as the pc/ui ones do
        log("not signed in: the sign-in screen");
        go(PcHubNewSignIn(mpEngine));
    }
}

void cPCHubPage::layoutPanel()
{
    cUIThing* row0 = Find(mpScreen, "0t");
    cUIThing* help = Find(mpScreen, "rule help");
    cUIVector* bar = (cUIVector*)Find(mpScreen, "hl");
    if (!row0 || !help || !bar || !mHead || bar->mAttrVector.mNumVertices != 4)
        return;
    float alpha = help->mColour.A;          // the screen's fade (keyframed)
    float unit = help->mColour.R > 0.0f ? help->mColour.R / 28.0f : 1.0f / 255.0f;
    tARGB body = tARGB(alpha, help->mColour.R, help->mColour.G, help->mColour.B);
    tARGB heading = tARGB(alpha, 154.0f * unit, 62.0f * unit, 2.0f * unit);
    float bx, by, rx, ry;
    Absolute(bar, &bx, &by);
    Absolute(row0, &rx, &ry);
    if (!mBarSaved)
        mBarLeft = bar->mpVertexPosition[0].x, mBarSaved = true;
    for (int v = 0; v < 4; v++)             // the focus bar stops short of the panel
        bar->mpVertexPosition[v].x = (v == 1 || v == 2 ? kBarRight : bx + mBarLeft) - bx;
    char head[kLineMax];
    char lines[kMaxLines][kLineMax];
    head[0] = 0;
    memset(lines, 0, sizeof lines);
    int n = panel(head, lines);
    float y = ry;
    Place(mHead, kPanelX, y, kHeadScale, heading);
    mHead->setAsciiString(head);
    if (mLevel) {                           // the level / progress slot (HUB.md section 11): empty until progression
        const PcHubMe& me = PcHubGetMe();
        char lv[16];
        if (me.known && me.level > 0)
            snprintf(lv, sizeof lv, "Lv %d", me.level);
        else
            snprintf(lv, sizeof lv, "Lv -");
        Place(mLevel, kPanelX + kPanelW - kSlot - 34.0f, y + 3.0f, kTextScale, body);
        mLevel->setAsciiString(lv);
        Box(mSlot[0], kPanelX + kPanelW - kSlot, y, kSlot, kSlot, alpha, 155.0f, 62.0f, 0.0f, true);
        Box(mSlot[1], kPanelX + kPanelW - kSlot + kSlotEdge, y + kSlotEdge, kSlot - 2.0f * kSlotEdge,
            kSlot - 2.0f * kSlotEdge, alpha, 16.0f, 16.0f, 20.0f, true);
    }
    y += 20.0f * kHeadScale / 0.6f + 2.0f;
    for (int k = 0; k < kMaxLines; k++) {
        if (!mLine[k])
            continue;
        if (k >= n) {
            mLine[k]->setAsciiString("");
            continue;
        }
        bool sub = lines[k][0] == '#';
        Place(mLine[k], kPanelX, y, sub ? kSubScale : kTextScale, sub ? heading : body);
        mLine[k]->setAsciiString(sub ? lines[k] + 1 : lines[k]);
        y += sub ? kSubLine : kLine;
    }
}

void cPCHubPage::onPreRender2D()
{
    cPCStateTabbedMenu::onPreRender2D();
    if (mpScreen)
        layoutPanel();
}

bool cPCHubPage::onInputBegin(cUIInput* input)
{
    if (input && input->isPrevious() && onBack()) {
        if (mpEngine->mpSound)
            mpEngine->mpSound->playSound(cUISoundInterface::kMenuCancel);
        return true;
    }
    return cPCStateTabbedMenu::onInputBegin(input);
}

void cPCHubPage::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (event == cUIState::kONKEYBOARDEND || event == cUIState::kONKEYBOARDCANCEL) {
        char text[sizeof mKeyboard->mszEditString + 1];
        bool ok = mKeyboard && event == cUIState::kONKEYBOARDEND && mKeyboard->mbAcceptText;
        if (ok)
            snprintf(text, sizeof text, "%s", mKeyboard->mszEditString);
        PcTextEntryRulesEnd(mKeyboard);     // round UX2
        mKeyboard = 0;
        log("keyboard %s%s%s", ok ? "accepted: \"" : "cancelled", ok ? text : "", ok ? "\"" : "");
        onTyped(ok ? text : 0);
        return;
    }
    if (event == cUIState::kONPREV) {       // the menu's back (onBack declined it): leave for the parent
        log("back");
        leaveBack(true);
        return;
    }
    cPCStateTabbedMenu::onWidgetEvent(widget, event);
}

void cPCHubPage::onPopupEvent(cUIState* popup, unsigned int event)
{
    if (mAskId && event == cUIState::kONPOPUPDESTROY && popup->mHashName == GetHashValue32("111resetopts")) {
        int id = mAskId;
        bool yes = popup->getData(2) != 0;
        mAskId = 0;
        log("question %d answered %s", id, yes ? "yes" : "no");
        onAnswer(id, yes);
        return;
    }
    if (mAskId)
        return;
    cPCStateTabbedMenu::onPopupEvent(popup, event);
}

void cPCHubPage::ask(int id, const char* question)
{
    if (mAskId)
        return;
    mAskId = id;
    log("question %d: %s", id, question);
    mpEngine->mStateStack.pushPopup(new ("cPCHubPopup", 0x100, 0) cPCHubPopup(mpEngine, this, question));
}

void cPCHubPage::type(const char* title, int max)
{
    if (mKeyboard)
        return;
    cKeyboardPopup* kb = new ("cKeyboardPopup", 0x100, 0) cKeyboardPopup(mpEngine, this, 0, mCtrlBits);
    kb->setInputText("");
    kb->setStatic2(title);
    kb->setMaxCharacters(max);
    mKeyboard = kb;
    mpEngine->mStateStack.pushPopup(kb);
    log("keyboard: %s", title);
}

void cPCHubPage::typeCode()
{
    if (!mKeyboard)
        mKeyboard = PcHubCodeKeyboard(this, "");
}

void cPCHubPage::go(cUIState* next)
{
    if (!next)
        return;
    cFEStateTransition* c = static_cast<cFECustom*>(mpEngine->mpCustom)->mpTransitionState;
    if (c)
        c->handleEvent(1, 0);
    int frame = cUIScreen_getFrameByLabel(mpScreen, GetHashValue32("TransitionOut"));
    if (frame != 0xFFFF)
        cUIScreen_playFrame(mpScreen, (unsigned short)frame, 1);
    mLeaving = true;
    mpEngine->mStateStack.push(next);
}

void cPCHubPage::leaveBack(bool fromMenu)
{
    cUIState* prev = backState();
    if (!prev)
        prev = mpEngine->mpCustom->getPrevState(this, 0);
    if (!fromMenu) {
        go(prev);                           // the stack swaps once the screen's transition has played
        return;
    }
    mLeaving = true;
    if (prev)
        mpEngine->mStateStack.push(prev);
}

// ---- round H7: a lobby code on the game's on-screen keyboard ----

const char kPcHubCodeChars[] = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";

extern signed char cKeyboardPopup_m_KeyValues[];    // each key's character (fe/fepopup.cpp; '@': none)

cKeyboardPopup* PcHubCodeKeyboard(cUIState* parent, const char* text)
{
    cKeyboardPopup* kb = new ("cKeyboardPopup", 0x100, 0) cKeyboardPopup(parent->mpEngine, parent, 0,
                                                                          parent->mCtrlBits);
    static const int kKeep[] = {eKeyboard_BACKSPACE, eKeyboard_ENTER, eKeyboard_CLEAR, eKeyboard_LARROW,
                                eKeyboard_RARROW, eKeyboard_UARROW, eKeyboard_DARROW};
    for (int i = 0; i < eKeyboard_Count; i++) {
        bool keep = false;
        for (unsigned k = 0; k < sizeof kKeep / sizeof kKeep[0]; k++)
            keep = keep || kKeep[k] == i;
        if (keep)
            continue;
        int c = cKeyboardPopup_m_KeyValues[i];
        bool code = c > 0 && (c == '-' || strchr(kPcHubCodeChars, c));
        kb->setIncludeKey(i, code ? 1 : 0, eKeyStateType_Reg);
        kb->setIncludeKey(i, 0, eKeyStateType_Alt);      // the small letters and symbols: never
    }
    kb->setInputText(text ? text : "");
    kb->setStatic2("Lobby code");
    kb->setMaxCharacters(kPcHubCodeLen + 1);    // the dash may be typed
    kb->setMinCharacters(kPcHubCodeLen);
    PcTextEntryRules(kb, 1, "01ILO", "Lobby code", "Codes have no 0, 1, I, L or O");
    parent->mpEngine->mStateStack.pushPopup(kb);
    HostLog("hub", "the lobby code's keyboard");
    return kb;
}

cKeyboardPopup* PcHubReplayKeyboard(cUIState* parent, const char* text)
{
    cKeyboardPopup* kb = new ("cKeyboardPopup", 0x100, 0) cKeyboardPopup(parent->mpEngine, parent, 0,
                                                                          parent->mCtrlBits);
    static const int kKeep[] = {eKeyboard_BACKSPACE, eKeyboard_ENTER, eKeyboard_CLEAR, eKeyboard_LARROW,
                                eKeyboard_RARROW, eKeyboard_UARROW, eKeyboard_DARROW};
    for (int i = 0; i < eKeyboard_Count; i++) {
        bool keep = false;
        for (unsigned k = 0; k < sizeof kKeep / sizeof kKeep[0]; k++)
            keep = keep || kKeep[k] == i;
        if (keep)
            continue;
        int c = cKeyboardPopup_m_KeyValues[i];
        bool code = c > 0 && (c == '-' || strchr(kPcHubCodeChars, c));
        kb->setIncludeKey(i, code ? 1 : 0, eKeyStateType_Reg);
        kb->setIncludeKey(i, 0, eKeyStateType_Alt);
    }
    kb->setInputText(text ? text : "");
    kb->setStatic2("Replay code");
    kb->setMaxCharacters(kPcHubReplayCodeLen + 1);  // the dash may be typed
    kb->setMinCharacters(kPcHubReplayCodeLen);
    PcTextEntryRules(kb, 1, "01ILO", "Replay code", "Codes have no 0, 1, I, L or O");
    parent->mpEngine->mStateStack.pushPopup(kb);
    HostLog("hub", "the replay code's keyboard");
    return kb;
}

// ---- round UX2: the rider name on the game's on-screen keyboard (HUB.md section 28) ----

extern signed char cKeyboardPopup_m_AltValues[];    // each key's alternate character (the small letters, symbols)

/** A rider name's characters: letters, digits, - and _ (PcHubNameValid's). */
static bool NameChar(int c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
}

cKeyboardPopup* PcHubNameKeyboard(cUIState* parent, const char* text)
{
    cKeyboardPopup* kb = new ("cKeyboardPopup", 0x100, 0) cKeyboardPopup(parent->mpEngine, parent, 0,
                                                                          parent->mCtrlBits);
    static const int kKeep[] = {eKeyboard_BACKSPACE, eKeyboard_ENTER, eKeyboard_CLEAR, eKeyboard_LARROW,
                                eKeyboard_RARROW, eKeyboard_UARROW, eKeyboard_DARROW, eKeyboard_CAPS,
                                eKeyboard_LSHIFT};
    for (int i = 0; i < eKeyboard_Count; i++) {
        bool keep = false;
        for (unsigned k = 0; k < sizeof kKeep / sizeof kKeep[0]; k++)
            keep = keep || kKeep[k] == i;
        if (keep)
            continue;
        kb->setIncludeKey(i, NameChar(cKeyboardPopup_m_KeyValues[i]) ? 1 : 0, eKeyStateType_Reg);
        kb->setIncludeKey(i, NameChar(cKeyboardPopup_m_AltValues[i]) ? 1 : 0, eKeyStateType_Alt);
    }
    kb->setInputText(text ? text : "");
    kb->setStatic2("Rider name");
    kb->setMaxCharacters(kPcHubNameMax - 1);
    kb->setMinCharacters(3);
    PcTextEntryRules(kb, 0, "*", "Rider name", "Letters, digits, - and _ only");
    parent->mpEngine->mStateStack.pushPopup(kb);
    HostLog("hub", "the rider name's keyboard");
    return kb;
}

int PcHubCodeFrom(const char* text, char* code)
{
    int n = 0;
    code[0] = 0;
    for (int i = 0; text && text[i]; i++) {
        char c = text[i] >= 'a' && text[i] <= 'z' ? (char)(text[i] - 32) : text[i];
        if (c == '-' || c == ' ')
            continue;
        if (n == kPcHubCodeLen || !strchr(kPcHubCodeChars, c))
            return 0;
        code[n++] = c;
        code[n] = 0;
    }
    return n == kPcHubCodeLen;
}
