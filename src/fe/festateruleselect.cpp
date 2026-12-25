#include "vtable.h"
#include "common.h"
#include "be/beintplayer.h"
#include "ui/uithing.h"
#include "ui/uiengine.h"
#include "ui/uitext.h"
#include "ui/uilistbox.h"
#include "fe/festateruleselect.h"
#include "fe/festateriderbio.h"
#include "be/be.h"
#include "be/beintcharacter.h"
#include "fe/fecustom.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "libc.h"
#include "be/beintoption.h"
#include "ui/uipair.h"
#include "ui/uimenu.h"
#include "be/beintnewrace.h"
#include "pc_hook.h"
#include "bx/memnew.h"
#include "main/all_in_one_main.h"
#include "fe/festateoptions.h"
#include "fe/festatenethelppopup.h"
#include "fe/screenpopup.h"
#include "ui/uiinput.h"
#include "ui/uistate.h"
#include "online/lobbyman.h"
#include "fe/festatenet.h"
#include "online/setupman.h"
#include "fe/festatenetaccount.h"
#include "fe/festatechatroom.h"
#include "fe/festateonlinemainmenu.h"

//100%
INCLUDE_ASM("fe/festateruleselect", __18cFEStateRuleSelectP9cUIEngine);
#ifdef SKIP_ASM
/**
 * Constructs the custom race rules state (allocated as "cFEStateRuleSelect", 156 bytes).
 *
 * Runs cUIState's constructor (cUIState_cUIState) with @p engine, stores cFEStateRuleSelect_vtbl, clears +0x48 (On Tour
 * mpGameEventMapping), sets mUserNum to 0 and mCtrlBits to user 0's controller bits (cFECustom::getPlayerCtrlMask on
 * the engine's front end) and mHashName to 20. It lives in the rider-bio unit.
 *
 * @param engine  the UI engine
 */
cFEStateRuleSelect::cFEStateRuleSelect(cUIEngine* engine) : cFEState(engine)
{
    mpGameEventMapping = 0;
    mUserNum = 0;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(0);
    mHashName = 20;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", setupMenu__18cFEStateRuleSelectSc);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct cUIScreen;
struct cUIText;
extern "C" unsigned char addEntryByStringID__10cUIListBoxUiPv(void* box, int id, int idx);
// The entry data is unsigned here: the negative time steps are passed as 0xFFFFFFFD etc.
extern "C" unsigned char cUIListBox_addEntryByAsciiString(void* box, const char* str, unsigned int data);
extern "C" int getBEData__18cFEStateRuleSelecti(cFEStateRuleSelect* self, int rule);
extern "C" void updateMenuColor__18cFEStateRuleSelect(cFEStateRuleSelect* self);
extern char str_0b[];
extern char str_0t[];

struct sStr3_1388 { char c[3]; };


static inline cUIThing* find_1388(cFEStateRuleSelect* self, char* name)
{
    return self->mpScreen->getObjectByHashName(GetHashValue32(name));
}

/**
 * Fills the 11 visible rule rows (name text and option list box) from the rule list, starting at a scroll
 * offset.
 *
 * Each rule's kind picks its options: off/on, no/yes, off or 90-60%, +10s to -10s, 0-5, or skill levels 1-3;
 * the
 * list box selects the rule's current setting (cFEStateRuleSelect::getBEData) and rule 0 has none. Plays the "normal"
 * or "greyedout" frame for the selected row, then updates the row colours.
 *
 * @param self_  the rule select state
 * @param first  first rule shown (On Tour MenuOffset)
 */
// Fills the 11 rule rows (name text plus the option list box) starting at the given scroll row.
void cFEStateRuleSelect::setupMenu(signed char first)
{
    cFEStateRuleSelect* self = this;
    signed char i = 0;
    sStr3_1388 name;
    sStr3_1388 label;
    char* lp = label.c;
    name = *(sStr3_1388*)str_0b;
    label = *(sStr3_1388*)str_0t;
    for (; i < 11; i++) {
        cUIThing* lb = find_1388(self, name.c);
        cUIText* txt = (cUIText*)find_1388(self, lp);
        if (lb != 0 && txt != 0) {
            signed char row = i + first;
            if (row >= self->mcArraySize)
                break;
            int rule = ((signed char*)self->mpGameEventMapping)[row];
            int kind = cFEStateRuleSelect::ruleKindTable[rule];
            txt->setUnicodeStringByID(GetHashValue32(cFEStateRuleSelect::ruleTextIDs[rule]));
            ((cUIListBox*)lb)->deleteAllEntries();
            lb->mMiscData = rule;
            switch (kind) {
            case 0:
                break;
            case 1:
                ((cUIListBox*)lb)->addEntryByStringID(GetHashValue32("kT_CMNOff"), 0);
                addEntryByStringID__10cUIListBoxUiPv(lb, GetHashValue32("kT_CMNOn"), 1);
                break;
            case 2:
                ((cUIListBox*)lb)->addEntryByStringID(GetHashValue32("kT_CMNONo"), 0);
                addEntryByStringID__10cUIListBoxUiPv(lb, GetHashValue32("kT_CMNYes"), 1);
                break;
            case 3:
                ((cUIListBox*)lb)->addEntryByStringID(GetHashValue32("kT_CMNOff"), 0);
                ((cUIListBox*)lb)->addEntryByAsciiString("90%", 90);
                ((cUIListBox*)lb)->addEntryByAsciiString("80%", 80);
                ((cUIListBox*)lb)->addEntryByAsciiString("70%", 70);
                ((cUIListBox*)lb)->addEntryByAsciiString("60%", 60);
                break;
            case 4:
                ((cUIListBox*)lb)->addEntryByAsciiString("10s", 10);
                ((cUIListBox*)lb)->addEntryByAsciiString("5s", 5);
                ((cUIListBox*)lb)->addEntryByAsciiString("3s", 3);
                ((cUIListBox*)lb)->addEntryByStringID(GetHashValue32("kT_CMNOff"), 0);
                cUIListBox_addEntryByAsciiString(lb, "-3s", -3);
                cUIListBox_addEntryByAsciiString(lb, "-5s", -5);
                cUIListBox_addEntryByAsciiString(lb, "-10s", -10);
                break;
            case 5:
                ((cUIListBox*)lb)->addEntryByAsciiString("0", 0);
                ((cUIListBox*)lb)->addEntryByAsciiString("1", 0);
                ((cUIListBox*)lb)->addEntryByAsciiString("2", 0);
                ((cUIListBox*)lb)->addEntryByAsciiString("3", 0);
                ((cUIListBox*)lb)->addEntryByAsciiString("4", 0);
                ((cUIListBox*)lb)->addEntryByAsciiString("5", 0);
                break;
            case 6:
                ((cUIListBox*)lb)->addEntryByStringID(GetHashValue32("kT_CMNSkillLevel1"), 0);
                ((cUIListBox*)lb)->addEntryByStringID(GetHashValue32("kT_CMNSkillLevel2"), 0);
                ((cUIListBox*)lb)->addEntryByStringID(GetHashValue32("kT_CMNSkillLevel3"), 0);
                break;
            }
            if (rule != 0) {
                unsigned char out;
                ((cUIListBox*)lb)->getEntryByData(self->getBEData(rule), &out);
                ((cUIListBox*)lb)->setCurrentEntryByIndex(out);
            } else {
                lb->setVisible(0);
            }
        }
        if (i < 9) {
            name.c[0]++;
            label.c[0]++;
        } else {
            label.c[0] = name.c[0] = i + 88;
        }
    }
    unsigned int sel = 0xFF;
    char* menu = (char*)find_1388(self, "Menu");
    if (menu != 0)
        sel = *(unsigned char*)(menu + 0x95);
    char frame[32];
    if (((signed char*)self->mpGameEventMapping)[sel] == 0) {
        cUIThing* arrowLeft = find_1388(self, "arrw_left");
        cUIThing* arrowRight = find_1388(self, "arrw_right");
        if (arrowLeft) arrowLeft->setVisible(0);
        if (arrowRight) arrowRight->setVisible(0);
        __builtin_memcpy(frame, "normal", 7);
    } else {
        __builtin_memcpy(frame, "greyedout", 10);
    }
    int frameIndex = self->mpScreen->getFrameByLabel(GetHashValue32(frame));
    if (frameIndex != cUIScreen::kNoFrame)
        self->mpScreen->playFrame(frameIndex, 1);
    self->updateMenuColor();
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onCreateScreen__18cFEStateRuleSelect);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct cUIText;
extern "C" void setScrollableMenu__7cUIMenuUc(void* menu, int count);
extern "C" void MEM_fill(void* dst, int c, int n);
struct sStr3_19188 { char c[3]; };
struct sStr2_19188 { char c[2]; };
// PORT: the local name templates "0b" and "0" are splat-named sdata literals; copied from the symbols.
extern char str_0[];

static inline void* find_19188(cFEStateRuleSelect* state, char* name)
{
    return state->mpScreen->getObjectByHashName(GetHashValue32(name));
}

/**
 * Builds the custom rules screen ("11my_rules"): picks the rule list for the game event and fills the rows.
 *
 * The list and its length (8-11 rules) depend on the new-race game event (newRace.cGameEvent). Clears the
 * per-rule disable counters and the rule settings (cBERules_mRules), makes the menu scrollable, shows rule 0's
 * help
 * and hides the rows past the list.
 */
// Builds the rule select screen: picks the rule list for the current mode and fills the 11 rule rows.
void cFEStateRuleSelect::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("11my_rules"), 0);
    mpScreen = screen;
    if (screen != 0)
        screen->playFrame(0, 0);
    mpGameEventMapping = 0;
    int count = 0;
    cBE::getBE()->getInterface(0);
    switch (cBENewRaceInterface_newRace.cGameEvent) {
    case kGAMEEVENT_RACE:
        mpGameEventMapping = cFEStateRuleSelect::raceRuleList;
        count = 11;
        break;
    case kGAMEEVENT_SLOPESTYLE:
        mpGameEventMapping = cFEStateRuleSelect::slopestyleRuleList;
        count = 10;
        break;
    case kGAMEEVENT_BIGAIR:
        mpGameEventMapping = cFEStateRuleSelect::bigAirRuleList;
        count = 8;
        break;
    case kGAMEEVENT_SUPERPIPE:
        mpGameEventMapping = cFEStateRuleSelect::superpipeRuleList;
        count = 8;
        break;
    case kGAMEEVENT_RIVALTIME:
        mpGameEventMapping = cFEStateRuleSelect::rivalTimeRuleList;
        count = 11;
        break;
    case kGAMEEVENT_RIVALPOINTS:
        mpGameEventMapping = cFEStateRuleSelect::rivalPointsRuleList;
        count = 8;
        break;
    }
    sStr3_19188 name;
    sStr2_19188 label;
    char* lp = label.c;
    int n = 14;
    char* disableCounter = &mcRuleConflictRefTable[14];
    for (; n >= 0; n--)
        *disableCounter-- = 0;
    mcArraySize = count;
    MEM_fill(&cBERules_mRules, 0, sizeof(cBERules_mRules));
    setupMenu(0);
    cUIThing* menu = (cUIThing*)find_19188(this, "Menu");
    if (menu != 0) {
        menu->mAttr.mWrap = true;
        setScrollableMenu__7cUIMenuUc(menu, count);
        ((cUIMenu*)menu)->setSelectedByIndex(0);
        cUIText* help = (cUIText*)find_19188(this, "rule help");
        int rule = mpGameEventMapping[0];
        if (help != 0)
            help->setUnicodeStringByID(GetHashValue32(cFEStateRuleSelect::ruleHelpTextIDs[rule]));
    }
    name = *(sStr3_19188*)str_0b;
    label = *(sStr2_19188*)str_0;
    for (signed char i = 0; i < 11; i++) {
        cUIThing* rowListBox = (cUIThing*)find_19188(this, name.c);
        rowListBox->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
        cUIThing* rowItem = (cUIThing*)find_19188(this, lp);
        if (i >= count) {
            rowItem->setVisible(0);
            rowItem->setStatic(1);
        }
        if (i < 9) {
            label.c[0]++;
            name.c[0]++;
        } else {
            name.c[0] = label.c[0] = i + 88;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onGainFocus__18cFEStateRuleSelectP8cUIState);
#ifdef SKIP_ASM
/**
 * Gives the rule-select state focus using the base cUIState::onGainFocus().
 *
 * @param pPrevState  the state that had focus before, passed on
 */
void cFEStateRuleSelect::onGainFocus(cUIState* pPrevState)
{
    cUIState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onWidgetEvent__18cFEStateRuleSelectP8cUIThingUi);
#ifdef SKIP_ASM
extern "C" void updateBE__18cFEStateRuleSelectii(cFEStateRuleSelect* self, int idx, int a2);
extern "C" void checkConflictForMenu__18cFEStateRuleSelectP10cUIListBox(cFEStateRuleSelect* self, cUIListBox* item);


/**
 * Handles the rule screen's widget events: open states through the factory, apply an option change, open
 * options.
 *
 * kONNEXT (select, when the pair's widget has mMiscData 0) and kONPREV push the engine factory's state for the
 * entry (slot 4 or 5); kONPREV also resets the rule settings. kONCHANGE stores the list box's new value for the rule
 * and updates the rules it disables; kONOPTION pushes a "FEOptions" state.
 *
 * @param msg  the widget (its rule in mMiscData; a cUIPair for kONNEXT, a cUIListBox for kONCHANGE), or 0
 * @param type  widget event number (On Tour Event)
 */
void cFEStateRuleSelect::onWidgetEvent(cUIThing* msg, unsigned int type)
{
    if (msg == 0) {
        return;
    }
    switch (type) {
    case cUIState::kONNEXT:
        if (((cUIPair*)msg)->mpWidget->mMiscData == 0) {
            cUICustomInterface* custom = mpEngine->mpCustom;
            void* st = custom->getNextState((cUIState*)this, msg->mMiscData);
            if (st) {
                mpEngine->mStateStack.push((cUIState*)st);
            }
        }
        break;
    case cUIState::kONPREV: {
        cUICustomInterface* custom = mpEngine->mpCustom;
        void* st = custom->getPrevState((cUIState*)this, msg->mMiscData);
        PC_HOOK(track_packs_back, this, &st);   // PC: back to the Track Packs browser (pc/fe/trackpacks.cpp)
        if (st) {
            mpEngine->mStateStack.push((cUIState*)st);
        }
        MEM_fill(&cBERules_mRules, 0, sizeof(cBERules_mRules));
        break;
    }
    case cUIState::kONCHANGE: {
        int id = msg->mMiscData;
        updateBE(id, ((cUIListBox*)msg)->getCurrentEntryData());
        checkConflictForMenu((cUIListBox*)msg);
        break;
    }
    case cUIState::kONOPTION: {
        cUIState* st = new ("FEOptions", 0x100, 0) cFEStateOptions(mpEngine, 1);
        st->mAttrState = (st->mAttrState & ~0x3F00) | 0x100;
        mpEngine->mStateStack.pushSpecial(st, false, false);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onWidgetPair__18cFEStateRuleSelectP7cUIPairUi);
#ifdef SKIP_ASM
/**
 * Decides a widget pair event on the rule screen by the pair's name.
 *
 * @param msg  the pair (On Tour cUIPair* pPair)
 * @return 0x101 for the pair named "0", otherwise 0x100
 */
int cFEStateRuleSelect::onWidgetPair(cUIPair* msg, unsigned int)
{
    int id = msg->mHashName;
    return (id == GetHashValue32("0")) ? 257 : 0x100;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festateruleselect", onWidgetMenu__18cFEStateRuleSelectP7cUIMenuUiUi);
#ifdef SKIP_ASM
struct cUIScreen;
struct cUIText;

/**
 * Handles the rule menu's events: highlight shows the rule's help and arrows, scrolling refills the rows.
 *
 * A rule whose disable counter (+0x51 + rule) is above 0 cannot be highlighted. kONMISC is swallowed.
 *
 * @param pMenu  the menu
 * @param type  menu event number (On Tour Event)
 * @param idx  the item index for kISHIGHLIGHTABLE, the new scroll offset for kSCROLLUPDATE
 * @return for kISHIGHLIGHTABLE, 1 when the rule is enabled and 0 when it is disabled; 0x100 for kONMISC; otherwise
 *         0x101
 */
int cFEStateRuleSelect::onWidgetMenu(cUIMenu* pMenu, unsigned int type, unsigned int idx)
{
    switch (type) {
    case cUIMenu::kONMISC:
        return 0x100;
    case cUIMenu::kISHIGHLIGHTABLE: {
        int sel = ((signed char*)mpGameEventMapping)[idx];
        int play = 0;
        cUIThing* arrowLeft = mpScreen->getObjectByHashName(GetHashValue32("arrw_left"));
        cUIThing* arrowRight = mpScreen->getObjectByHashName(GetHashValue32("arrw_right"));
        int locked = mcRuleConflictRefTable[sel] < 1;
        cUIText* textHelp = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("rule help"));
        if (locked && textHelp) {
            textHelp->setUnicodeStringByID(GetHashValue32(cFEStateRuleSelect::ruleHelpTextIDs[sel]));
        }
        char label[32];
        if (sel) {
            if (locked) {
                if (arrowLeft) arrowLeft->setVisible(1);
                if (arrowRight) arrowRight->setVisible(1);
                play = 1;
                __builtin_memcpy(label, "greyedout", 10);
            }
        } else {
            if (arrowLeft) arrowLeft->setVisible(0);
            if (arrowRight) arrowRight->setVisible(0);
            play = 1;
            __builtin_memcpy(label, "normal", 7);
        }
        if (play) {
            int frameIndex = mpScreen->getFrameByLabel(GetHashValue32(label));
            if (frameIndex != cUIScreen::kNoFrame) {
                mpScreen->playFrame(frameIndex, 1);
            }
        }
        return locked;
    }
    case cUIMenu::kSCROLLUPDATE:
        setupMenu(idx);
        return 257;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", updateBE__18cFEStateRuleSelectii);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern int cBERules_mRules_2088[] __asm__("cBERules_mRules");

/**
 * Stores a custom race rule's new setting in the rule settings cBERules_mRules.
 *
 * Rule 2 stores @p ruleValue whole in cBERules_mRules.MyRules.AIHeadStartSecs. The others store bit 0 of @p ruleValue
 * as one flag: rules 3, 7 and 14 in word 0 of cBERules_mRules (bits 3, 4 and 5); rules 4, 8, 1, 5, 6 and 9-13 in word 6
 * (MyRules.Flags; bits 0, 1, 2, 3, 4 and 5-9). Unknown rules change nothing and @p self is not used.
 * cFEStateRuleSelect::getBEData reads the same bits back.
 *
 * @param idx  the rule id (1-14)
 * @param ruleValue  the new value: the list box's entry data
 */
void cFEStateRuleSelect::updateBE(int idx, int ruleValue)
{
    switch (idx) {
    case 4:
        cBERules_mRules_2088[6] = (cBERules_mRules_2088[6] & -2) | ((ruleValue & 1) << 0);
        break;
    case 3:
        cBERules_mRules_2088[0] = (cBERules_mRules_2088[0] & -9) | ((ruleValue & 1) << 3);
        break;
    case 5:
        cBERules_mRules_2088[6] = (cBERules_mRules_2088[6] & -9) | ((ruleValue & 1) << 3);
        break;
    case 14:
        cBERules_mRules_2088[0] = (cBERules_mRules_2088[0] & -33) | ((ruleValue & 1) << 5);
        break;
    case 7:
        cBERules_mRules_2088[0] = (cBERules_mRules_2088[0] & -17) | ((ruleValue & 1) << 4);
        break;
    case 8:
        cBERules_mRules_2088[6] = (cBERules_mRules_2088[6] & -3) | ((ruleValue & 1) << 1);
        break;
    case 1:
        cBERules_mRules_2088[6] = (cBERules_mRules_2088[6] & -5) | ((ruleValue & 1) << 2);
        break;
    case 2:
        cBERules_mRules.MyRules.AIHeadStartSecs = ruleValue;
        break;
    case 6:
        cBERules_mRules_2088[6] = (cBERules_mRules_2088[6] & -17) | ((ruleValue & 1) << 4);
        break;
    case 9:
        cBERules_mRules_2088[6] = (cBERules_mRules_2088[6] & -33) | ((ruleValue & 1) << 5);
        break;
    case 10:
        cBERules_mRules_2088[6] = (cBERules_mRules_2088[6] & -65) | ((ruleValue & 1) << 6);
        break;
    case 11:
        cBERules_mRules_2088[6] = (cBERules_mRules_2088[6] & -129) | ((ruleValue & 1) << 7);
        break;
    case 12:
        cBERules_mRules_2088[6] = (cBERules_mRules_2088[6] & -257) | ((ruleValue & 1) << 8);
        break;
    case 13:
        cBERules_mRules_2088[6] = (cBERules_mRules_2088[6] & -513) | ((ruleValue & 1) << 9);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", getBEData__18cFEStateRuleSelecti);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern unsigned int cBERules_mRules_192240[] __asm__("cBERules_mRules");

/**
 * Returns the current setting of a custom race rule from the rule settings cBERules_mRules.
 *
 * Rule 2 returns cBERules_mRules.MyRules.AIHeadStartSecs whole. Rules 3, 7 and 14 return bits 3, 4 and 5 of
 * cBERules_mRules's word 0; rules 4, 8, 1, 5, 6 and 9-13 return bits 0, 1, 2, 3, 4 and 5-9 of MyRules.Flags (word 6):
 * the bits cFEStateRuleSelect::updateBE writes. @p self is not used.
 *
 * @param rule  the rule id (1-14)
 * @return the rule's flag (0 or 1) or rule 2's value, or -1 for an unknown rule
 */
int cFEStateRuleSelect::getBEData(int rule)
{
    switch (rule) {
    case 4:
        return cBERules_mRules.MyRules.Flags & 1;
    case 3:
        return (cBERules_mRules_192240[0] >> 3) & 1;
    case 5:
        return (cBERules_mRules.MyRules.Flags >> 3) & 1;
    case 14:
        return (cBERules_mRules_192240[0] >> 5) & 1;
    case 7:
        return (cBERules_mRules_192240[0] >> 4) & 1;
    case 8:
        return (cBERules_mRules.MyRules.Flags >> 1) & 1;
    case 1:
        return (cBERules_mRules.MyRules.Flags >> 2) & 1;
    case 2:
        return cBERules_mRules.MyRules.AIHeadStartSecs;
    case 6:
        return (cBERules_mRules.MyRules.Flags >> 4) & 1;
    case 9:
        return (cBERules_mRules.MyRules.Flags >> 5) & 1;
    case 10:
        return (cBERules_mRules.MyRules.Flags >> 6) & 1;
    case 11: {
        int shiftedRules = cBERules_mRules.MyRules.Flags >> 7;
        return shiftedRules & 1;
    }
    case 12:
        return (cBERules_mRules.MyRules.Flags >> 8) & 1;
    case 13:
        return (cBERules_mRules.MyRules.Flags >> 9) & 1;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", checkConflictForMenu__18cFEStateRuleSelectP10cUIListBox);
#ifdef SKIP_ASM
/**
 * Updates the rule conflict counters after a rule's list box changed, and turns conflicting rules off.
 *
 * The rule is the list box's mMiscData; cFEStateRuleSelect::ruleCompatMasks[rule] << 1 has a bit for each rule (1-14)
 * that may stay on with it, so every rule whose bit is clear conflicts. When the list box's current entry data
 * (cUIListBox::getCurrentEntryData) is 0 each conflicting rule's counter in mcRuleConflictRefTable is decremented, not
 * below 0; otherwise each is incremented and that rule's setting is cleared (cFEStateRuleSelect::updateBE with 0).
 * Then the menu is recoloured (cFEStateRuleSelect::updateMenuColor).
 *
 * @param item  the rule's list box that changed
 */
void cFEStateRuleSelect::checkConflictForMenu(cUIListBox* item)
{
    int mask = cFEStateRuleSelect::ruleCompatMasks[item->mMiscData] << 1;
    if (item->getCurrentEntryData() == 0) {
        for (int i = 1; i < 15; i++) {
            int bit = 1 << i;
            if ((bit & mask) == 0) {
                int newCount = (unsigned char)mcRuleConflictRefTable[i] - 1;
                mcRuleConflictRefTable[i] = newCount;
                if ((signed char)newCount <= 0) {
                    mcRuleConflictRefTable[i] = 0;
                }
            }
        }
    } else {
        for (int i = 1; i < 15; i++) {
            int bit = 1 << i;
            if ((bit & mask) == 0) {
                mcRuleConflictRefTable[i] += 1;
                updateBE(i, 0);
            }
        }
    }
    updateMenuColor();
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", updateMenuColor__18cFEStateRuleSelect);
#ifdef SKIP_ASM
// PORT: the names are built with the builtin block move (the original likely used
// strcpy on string literals); the two strings live at these symbols.

/**
 * Greys out the visible rule rows whose rule is disabled by another rule's setting and restores the others.
 *
 */
void cFEStateRuleSelect::updateMenuColor()
{
    char name0[16];
    char name1[16];
    __builtin_memcpy(name0, str_0b, 3);
    __builtin_memcpy(name1, str_0t, 3);
    signed char n = mcArraySize < 12 ? mcArraySize : 11;
    for (signed char i = 0; i < n; i++) {
        cUIText* listBox = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name0));
        cUIText* textBox = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name1));
        if (listBox && textBox) {
            int rule = listBox->mMiscData;
            if (mcRuleConflictRefTable[rule] > 0) {
                textBox->setUseStaticColour(1);
                textBox->mStaticColour = gStaticColour;
                textBox->setStatic(1);
                listBox->setUnicode(true);
                listBox->mStaticColour = gStaticColour;
                listBox->setStatic(1);
            } else {
                textBox->setUseStaticColour(0);
                textBox->setStatic(0);
                listBox->setUnicode(false);
                listBox->setStatic(0);
            }
        }
        if (i < 9) {
            name0[0]++;
            name1[0]++;
        } else {
            name1[0] = name0[0] = i + 88;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", __19cBraggingRightsMenu);
#ifdef SKIP_ASM
/**
 * Constructs one bragging-rights choice panel (0x34 bytes; the bragging-rights state holds two at +0x6D0).
 *
 * Clears the eight list-box pointers (mpListBox), the menu (mpPlayerMenu), the group (mpGroup), the confirmed flag
 * (mbConfirmed) and the row enable mask (mcItemEnableFlag).
 */
cBraggingRightsMenu::cBraggingRightsMenu()
{
    int i;
    for (i = 7; i >= 0; i--) {
        mpListBox[i] = 0;
    }
    mpPlayerMenu = 0;
    mcItemEnableFlag = 0;
    mbConfirmed = 0;
    mpGroup = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", setConfirmed__19cBraggingRightsMenui);
#ifdef SKIP_ASM
/**
 * Sets a bragging-rights panel's confirmed flag (+0x28) and locks or unlocks its list boxes with it.
 *
 * Each of the eight list boxes (+0x8) that exists gets setStatic(@p enabled) (vtable slot 8).
 * cFEStateBraggingRights::onWidgetEvent passes 1 when a row is accepted; cFEStateBraggingRights::onCreateScreen and
 * cFEStateBraggingRights::onNetEvent pass 0.
 *
 * @param enabled  the new flag: 1 confirms (locks), 0 unlocks
 */
void cBraggingRightsMenu::setConfirmed(int enabled)
{
    int i;
    mbConfirmed = enabled;
    for (i = 0; i < 8; i++) {
        cUIThing* item = ((cUIThing*)mpListBox[i]);
        if (item != 0) {
            item->setStatic(enabled);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", setMenuItemColor__19cBraggingRightsMenu);
#ifdef SKIP_ASM
extern "C" bool isItemEnable__19cBraggingRightsMenui(cBraggingRightsMenu* self, int idx);

// A tARGB built from its four components (A, R, G, B), as setColour takes it.
struct tARGBInit : tARGB {
    tARGBInit(float a, float r, float g, float b) { A = a; R = r; G = g; B = b; }
};

/**
 * Colours a bragging-rights panel's rows: the selected row white, the others by their current value.
 *
 * Does nothing without a menu (mpPlayerMenu). Skips missing list boxes and rows not enabled
 * (cBraggingRightsMenu::isItemEnable). The row equal to the menu's mScrollItemCurrent gets (A, R, G, B) = (1, 1, 1, 1);
 * a row whose current entry data (cUIListBox::getCurrentEntryData) is non-zero gets (1, 0.592, 0.043, 0) and the rest
 * (1, 0.145, 0.027, 0.020), through setColour (vtable slot 11).
 */
void cBraggingRightsMenu::setMenuItemColor()
{
    cUIMenu* menu = mpPlayerMenu;
    if (menu == 0) {
        return;
    }
    int sel = (signed char)menu->mScrollItemCurrent;
    for (int i = 0; i < 8; i++) {
        if (mpListBox[i] == 0) {
            continue;
        }
        if (isItemEnable(i) == 0) {
            continue;
        }
        if (i == sel) {
            cUIThing* item = mpListBox[i];
            item->setColour(tARGBInit(1.0f, 1.0f, 1.0f, 1.0f));
        } else if (mpListBox[i]->getCurrentEntryData()) {
            cUIThing* item = mpListBox[i];
            item->setColour(tARGBInit(1.0f, 151.0f / 255.0f, 11.0f / 255.0f, 0.0f));
        } else {
            cUIThing* item = mpListBox[i];
            item->setColour(tARGBInit(1.0f, 0.14509805f, 0.027450982f, 0.019607844f));
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", findListBoxP__19cBraggingRightsMenuP10cUIListBox);
#ifdef SKIP_ASM
/**
 * Returns the row index (0-7) of a list box in a bragging-rights panel's eight list boxes (mpListBox), or -1.
 *
 * @param val  the list box to look for
 * @return its index, or -1 when the panel does not hold it
 */
int cBraggingRightsMenu::findListBoxP(cUIListBox* val)
{
    int i;
    for (i = 0; i < 8; i++) {
        if (mpListBox[i] == val) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", isItemEnable__19cBraggingRightsMenui);
#ifdef SKIP_ASM
/**
 * Tells whether a bragging-rights panel's row is enabled in its enable mask (+0x2C).
 *
 * Quirk: the mask is built as (0x1000000 << @p itemIndex) >> 24, a sign-extended byte, so for row 7 the test also
 * covers bits 8-31.
 *
 * @param itemIndex  the row (0-7)
 * @return true when the row's bit is set
 */
bool cBraggingRightsMenu::isItemEnable(int itemIndex)
{
    int mask = (int)(0x1000000 << itemIndex) >> 24;
    return (mcItemEnableFlag & mask) != 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", setEnableFlag__19cBraggingRightsMenui);
#ifdef SKIP_ASM
/**
 * Stores a bragging-rights panel's row enable mask (+0x2C).
 *
 * cFEStateBraggingRights::onCreateScreen passes a bit for each rule row of the current event.
 *
 * @param val  the mask, bit i for row i
 */
void cBraggingRightsMenu::setEnableFlag(int val)
{
    mcItemEnableFlag = val;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", setEnableItem__19cBraggingRightsMenuP9cUIScreen);
#ifdef SKIP_ASM
struct sName11_00192970 { char c[11]; };
struct sName12_00192970 { char c[12]; };
struct sName13_00192970 { char c[13]; };
struct sName4_00192970 { char c[4]; };
struct sName2_00192970 { char c[2]; };
struct sName5_00192970 { char c[5]; };

extern char str_0arrw_left[];
extern char str_0arrw_right[];
extern char str_0arrw_left1[];
extern char str_0arrw_right1[];
extern char str_w11[];
extern char str_w21[];
extern char str_1_c[];
extern char str_box1[];

static inline void Hide_00192970(void* screen, char* name)
{
    cUIThing* t = (cUIThing*)((cUIScreen*)screen)->getObjectByHashName(GetHashValue32(name));
    if (t != 0) {
        t->setVisible(0);
    }
}

/**
 * Locks and hides the rows that a bragging-rights panel's enable mask leaves out, with their arrows and labels.
 *
 * For each row i (0-7) whose bit in mcItemEnableFlag is clear and whose list box exists, the list box gets setStatic(1)
 * and setVisible(0) (vtable slots 8 and 9), and the objects named "<i>arrw_left", "<i>arrw_right", "<i>arrw_left1",
 * "<i>arrw_right1", the row label "<i+1>", "box<i+1>", "w1<i+1>" and "w2<i+1>" are hidden on @p screen (setVisible(0)).
 * The names are stack copies of the strings with the digit patched in.
 *
 * @param screen  the screen holding the panel's widgets
 */
void cBraggingRightsMenu::setEnableItem(cUIScreen* screen)
{
    sName11_00192970 leftArrowName = *(sName11_00192970*)str_0arrw_left;
    sName12_00192970 rightArrowName = *(sName12_00192970*)str_0arrw_right;
    sName12_00192970 leftArrow1Name = *(sName12_00192970*)str_0arrw_left1;
    sName13_00192970 rightArrow1Name = *(sName13_00192970*)str_0arrw_right1;
    sName4_00192970 w1Name = *(sName4_00192970*)str_w11;
    sName4_00192970 w2Name = *(sName4_00192970*)str_w21;
    sName2_00192970 rowLabelName = *(sName2_00192970*)str_1_c;
    sName5_00192970 boxName = *(sName5_00192970*)str_box1;
    for (int i = 0; i < 8; i++) {
        if (((mcItemEnableFlag >> i) & 1) == 0) {
            if (mpListBox[i] != 0) {
                mpListBox[i]->setStatic(1);
                mpListBox[i]->setVisible(0);
                leftArrowName.c[0] = i + '0';
                rightArrowName.c[0] = i + '0';
                leftArrow1Name.c[0] = i + '0';
                rightArrow1Name.c[0] = i + '0';
                rowLabelName.c[0] = i + '1';
                boxName.c[3] = i + '1';
                w1Name.c[2] = i + '1';
                w2Name.c[2] = i + '1';
                Hide_00192970(screen, leftArrowName.c);
                Hide_00192970(screen, rightArrowName.c);
                Hide_00192970(screen, leftArrow1Name.c);
                Hide_00192970(screen, rightArrow1Name.c);
                Hide_00192970(screen, rowLabelName.c);
                Hide_00192970(screen, boxName.c);
                Hide_00192970(screen, w1Name.c);
                Hide_00192970(screen, w2Name.c);
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festateruleselect", __22cFEStateBraggingRightsP9cUIEngine);
#ifdef SKIP_ASM
/**
 * Constructs the bragging-rights state (allocated as "cFEStateBraggingRights", 1852 bytes).
 *
 * The cFEStateNet part gets @p engine and no owner; then the two choice panels mMenuCtrl are built, mHashName is
 * set to 20 and mpGameEventMapping is cleared.
 *
 * @param engine  the UI engine
 */
cFEStateBraggingRights::cFEStateBraggingRights(cUIEngine* engine) : cFEStateNet(engine, 0)
{
    mHashName = 20;
    mpGameEventMapping = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onCreateScreen__22cFEStateBraggingRights);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct cUIText;
// PORT: several callees are declared with other parameter types elsewhere; bind local views by asm label
extern "C" int getBEData__22cFEStateBraggingRightsii(cFEStateBraggingRights* self, int player, int which);
extern "C" unsigned char cUIListBox_addEntryByStringID_2DB0(void* box, int id, int idx) __asm__("addEntryByStringID__10cUIListBoxUiPv");
extern char str_1_c[];

struct sStr2_2DB0 { char c[2]; };


static inline cUIThing* find_2DB0(cFEStateBraggingRights* self, char* name)
{
    return self->mpScreen->getObjectByHashName(GetHashValue32(name));
}

static inline bool isNet_2DB0()
{
    return cFEStateNet::fePath == cFEStateNet::kFEPathOnline;
}

/**
 * Builds the bragging-rights screen: the rule rows of the current event and both players' choice lists.
 *
 * Creates "65bragrights", unlocks both panels when bit 4 of +0x1C is set, and picks the rule table and row
 * count (5-7) from the game event. Each row's label gets the rule's text id (cFEStateBraggingRights::ruleTextIdTable),
 * and each panel's list gets No/Yes for kBRAGRIGHTS_GIVEFULLBOOST .. kBRAGRIGHTS_TAKEHALFPOINTS, Off/5s-20s for
 * kBRAGRIGHTS_GIVEHEADSTART and Off/3000-15000 for kBRAGRIGHTS_STARTINHOLE, with the current value
 * (cFEStateBraggingRights::getBEData) selected. Online (cFEStateNet::fePath == cFEStateNet::kFEPathOnline) shows
 * "ongroup" and hides the second player's widgets.
 */
// Bragging rights screen: builds the rule rows of both player panels for the current mode.
void cFEStateBraggingRights::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("65bragrights"), 0);
    mpScreen = screen;
    if (screen != 0)
        screen->playFrame(0, 0);
    cBraggingRightsMenu* firstPanel = &mMenuCtrl[0];
    cBraggingRightsMenu* secondPanel = &mMenuCtrl[1];
    if ((mAttrState >> 4) & 1) {
        firstPanel->setConfirmed(0);
        secondPanel->setConfirmed(0);
    }
    int n = 0;
    cBE::getBE()->getInterface(0);
    unsigned int mask = 0;
    switch (cBENewRaceInterface_newRace.cGameEvent) {
    case kGAMEEVENT_RACE:
        (*(signed char**)&mpGameEventMapping) = cFEStateBraggingRights::raceRuleList;
        n = 6;
        break;
    case kGAMEEVENT_SLOPESTYLE:
        (*(signed char**)&mpGameEventMapping) = cFEStateBraggingRights::slopestyleRuleList;
        n = 7;
        break;
    case kGAMEEVENT_BIGAIR:
        (*(signed char**)&mpGameEventMapping) = cFEStateBraggingRights::bigAirRuleList;
        n = 7;
        break;
    case kGAMEEVENT_SUPERPIPE:
        (*(signed char**)&mpGameEventMapping) = cFEStateBraggingRights::superpipeRuleList;
        n = 7;
        break;
    case kGAMEEVENT_RIVALTIME:
        (*(signed char**)&mpGameEventMapping) = cFEStateBraggingRights::rivalTimeRuleList;
        n = 5;
        break;
    case kGAMEEVENT_RIVALPOINTS:
        (*(signed char**)&mpGameEventMapping) = cFEStateBraggingRights::rivalPointsRuleList;
        n = 7;
        break;
    }
    for (int i = 0; i < n; i++)
        mask |= 1 << i;
    firstPanel->setEnableFlag(mask);
    secondPanel->setEnableFlag(mask);
    firstPanel->setEnableItem(mpScreen);
    secondPanel->setEnableItem(mpScreen);
    sStr2_2DB0 name = *(sStr2_2DB0*)str_1_c;
    for (int row = 0; row < n; row++) {
        name.c[0] = row + '1';
        cUIText* txt = (cUIText*)find_2DB0(this, name.c);
        if (txt != 0)
            txt->setUnicodeStringByID(
                    GetHashValue32(cFEStateBraggingRights::ruleTextIdTable[((signed char*)mpGameEventMapping)[row]]));
        for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
            unsigned char out = 0;
            cUIListBox* lb = (&((cBraggingRightsMenu*)(&mMenuCtrl[0]))[playerIndex].mpListBox[0])[row];
            switch (((signed char*)mpGameEventMapping)[row]) {
            case kBRAGRIGHTS_GIVEFULLBOOST:
            case kBRAGRIGHTS_GIVEFASTRECOVERY:
            case kBRAGRIGHTS_TAKENOUBER:
            case kBRAGRIGHTS_TAKELEAKYAD:
            case kBRAGRIGHTS_TAKELV1CHAR:
            case kBRAGRIGHTS_TAKEHALFPOINTS:
                lb->addEntryByStringID(GetHashValue32("kT_CMNNo"), 0);
                cUIListBox_addEntryByStringID_2DB0(lb, GetHashValue32("kT_CMNYes"), 1);
                lb->getEntryByData(this->getBEData(playerIndex,
                        ((signed char*)mpGameEventMapping)[row]), &out);
                lb->setCurrentEntryByIndex(out);
                break;
            case kBRAGRIGHTS_GIVEHEADSTART:
                lb->addEntryByStringID(GetHashValue32("kT_CMNOff"), 0);
                lb->addEntryByAsciiString("5s", 5);
                lb->addEntryByAsciiString("10s", 10);
                lb->addEntryByAsciiString("15s", 15);
                lb->addEntryByAsciiString("20s", 20);
                lb->getEntryByData(this->getBEData(playerIndex,
                        ((signed char*)mpGameEventMapping)[row]), &out);
                lb->setCurrentEntryByIndex(out);
                break;
            case kBRAGRIGHTS_STARTINHOLE:
                lb->addEntryByStringID(GetHashValue32("kT_CMNOff"), 0);
                lb->addEntryByAsciiString("3000", 3000);
                lb->addEntryByAsciiString("5000", 5000);
                lb->addEntryByAsciiString("10000", 10000);
                lb->addEntryByAsciiString("15000", 15000);
                lb->getEntryByData(this->getBEData(playerIndex,
                        ((signed char*)mpGameEventMapping)[row]), &out);
                lb->setCurrentEntryByIndex(out);
                break;
            }
        }
    }
    cUIThing* onGroupWidget = find_2DB0(this, "ongroup");
    if (onGroupWidget != 0) {
        if (isNet_2DB0()) {
            onGroupWidget->setVisible(1);
            cUIThing* hiddenWidget = find_2DB0(this, "x_continue2");
            if (hiddenWidget != 0)
                hiddenWidget->setVisible(0);
            cUIThing* player2Widget = find_2DB0(this, "nml_player2");
            if (player2Widget != 0)
                player2Widget->setVisible(0);
        } else {
            onGroupWidget->setVisible(0);
        }
    }
    if (isNet_2DB0()) {
        cUIThing* hiddenWidget = find_2DB0(this, "fegroup");
        if (hiddenWidget != 0)
            hiddenWidget->setVisible(0);
        cUIThing* player2Widget = find_2DB0(this, "x nml_player2");
        if (player2Widget != 0)
            player2Widget->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onGainTransition__22cFEStateBraggingRightsb);
#ifdef SKIP_ASM
/**
 * Does no gain-transition work for the bragging-rights state.
 *
 * Returns 0, as the base cUIState::onGainTransition() does.
 *
 * @return always 0
 */
bool cFEStateBraggingRights::onGainTransition(bool)
{
    return false;
}
#endif


//100%
INCLUDE_ASM("fe/festateruleselect", onRender2D__22cFEStateBraggingRights);
#ifdef SKIP_ASM
/**
 * Renders the bragging-rights state's 2D layer with the shared UI-state render routine cUIState::onRender2D().
 */
void cFEStateBraggingRights::onRender2D()
{
    cUIState::onRender2D();
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onUpdate__22cFEStateBraggingRights);
#ifdef SKIP_ASM
struct cUIScreen;
// From peak3project's fork (github.com/peak3project/ssx3).
#include "vtable.h"






// PORT: several callees are declared with other parameter types elsewhere; bind local views by asm label


extern char str_11[];

struct sStr3_3338 { char c[3]; };

// A panel's mMenuCtrl[i].mbConfirmed and mpPlayerMenu. The PS2 build reads them as the words at 0x6F8 / 0x6D0 from
// this + i * 0x34: written as the member paths, g++ keeps this + 0x6F8 in a register of its own (one more saved
// register than retail).
#if RETAIL_VTABLES
static inline int get6F8_3338(void* p) { return *(int*)((char*)p + 0x6F8); }
#else
// The host reads mMenuCtrl[i] through the class (below).
#endif /* RETAIL_VTABLES */

static inline int isConfirmed_3338(cFEStateBraggingRights* self, int i)
{
#if RETAIL_VTABLES
    return get6F8_3338((char*)self + i * 0x34);
#else
    return self->mMenuCtrl[i].mbConfirmed;
#endif /* RETAIL_VTABLES */
}

static inline void* playerMenu_3338(cFEStateBraggingRights* self, int i)
{
#if RETAIL_VTABLES
    return *(void**)((char*)self + i * 0x34 + 0x6D0);
#else
    return self->mMenuCtrl[i].mpPlayerMenu;
#endif /* RETAIL_VTABLES */
}

/**
 * Feeds each player's controller to their bragging-rights panel and handles unlocking a locked panel.
 *
 * One panel online, else two. The UI input is pointed at the player's controller (cUIInput::setPadNum); when a key
 * is pressed (keyPressed) and the panel is unlocked, the input goes to the panel's menu (cUIMenu::onInput). Back
 * (isPrevious) on a locked panel unlocks it, rebuilds it, selects its first row and plays the label "11" or "21";
 * online that is also sent to the peer (cSetupMan::unlockBragging).
 */
void cFEStateBraggingRights::onUpdate()
{
    int n = isNet_2DB0() ? 1 : 2;
    int i;
    cUIInput* obj = (cUIInput*)(mpEngine->mpInput);
    cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    for (i = 0; i < n; i++) {
        int panelIdx;
        char id;
        if (isNet_2DB0()) {
            id = iface->getPlayerCtrlID(0);
            panelIdx = 0;
        } else {
            id = iface->getPlayerCtrlID(i);
            panelIdx = i;
        }
        obj->setPadNum((unsigned char)id);
        if (obj->keyPressed() != 0 && isConfirmed_3338(this, panelIdx) == 0) {
            mMenuCtrl[panelIdx].mpPlayerMenu->onInput(obj);
        } else {
            if (obj->isPrevious() != 0 && isConfirmed_3338(this, panelIdx) != 0) {
                char label[5];  // "11", "21" for the second panel
                *(struct sStr3_3338*)label = *(struct sStr3_3338*)str_11;
                memset(label + 3, 0, 2);
                ((&mMenuCtrl[0]))[panelIdx].setConfirmed(0);
                ((&mMenuCtrl[0]))[panelIdx].setEnableItem(mpScreen);
                if (panelIdx != 0)
                    label[0] = '2';
                ((cUIMenu*)playerMenu_3338(this, panelIdx))->setSelectedByIndex(0);
                int frame = mpScreen->getFrameByLabel(GetHashValue32(label));
                if (frame != cUIScreen::kNoFrame)
                    mpScreen->playFrame(frame, 1);
                if (isNet_2DB0())
                    ((cSetupMan*)cSetupMan::mSetupMan)->unlockBragging();
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onGainFocus__22cFEStateBraggingRightsP8cUIState);
#ifdef SKIP_ASM
struct cUIScreen;
// cUIState::onGainFocus returns nothing (ends in a void vcall).
void cUIState_onGainFocus_v(void* self) __asm__("onGainFocus__8cUIStateP8cUIState");

static inline int isOn00193568()
{
    return cFEStateNet::fePath == cFEStateNet::kFEPathOnline;
}

// mMenuCtrl[0].mbConfirmed read again: the PS2 build reads the word at 0x6F8 (the member read lets g++ reuse the
// first test's load, which retail does not).
static inline int isFirstConfirmed_3568(cFEStateBraggingRights* self)
{
    return self->mMenuCtrl[0].mbConfirmed;
}

/**
 * Gives the bragging-rights screen the focus: plays a "wait" label and recolours the panels.
 *
 * Online it runs the online states' handler (cFEStateNet::onGainFocus) instead. Otherwise cUIState's handler runs,
 * "wait 1" or "wait 2" plays when exactly one panel is locked (+0x6F8, +0x72C), and both panels are recoloured
 * (cBraggingRightsMenu::setMenuItemColor).
 *
 * @param pPrevState  the state that had focus before (passed on online only)
 */
void cFEStateBraggingRights::onGainFocus(cUIState* pPrevState)
{
    if (isOn00193568()) {
        cFEStateNet::onGainFocus(pPrevState);
        return;
    }
    cUIState_onGainFocus_v(this);
    if (mMenuCtrl[0].mbConfirmed != 0 && mMenuCtrl[1].mbConfirmed == 0) {
        int frame = mpScreen->getFrameByLabel(GetHashValue32("wait 1"));
        if (frame != cUIScreen::kNoFrame) {
            mpScreen->playFrame(frame, 1);
        }
    } else if (isFirstConfirmed_3568(this) == 0 && mMenuCtrl[1].mbConfirmed != 0) {
        int frame = mpScreen->getFrameByLabel(GetHashValue32("wait 2"));
        if (frame != cUIScreen::kNoFrame) {
            mpScreen->playFrame(frame, 1);
        }
    }
    mMenuCtrl[0].setMenuItemColor();
    mMenuCtrl[1].setMenuItemColor();
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onWidgetCreate__22cFEStateBraggingRightsP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;

static inline int Is_193650(int id, char* s) { return id == GetHashValue32(s); }

/**
 * Binds the bragging-rights widgets as they are created: the two menus, the rider names and the rule rows.
 *
 * "1Menu" and "2Menu" become the panels' menus; "Player1/2 title" and "Player1/2 name" show the human riders'
 * short character names; "player1 info" and "player2 info" go to the panels' +0x4. Widgets named "ij" (panel
 * i 1-2, row j 1-8) become row j of panel i and are tagged with the panel index.
 *
 * @param pWidget  the widget being created
 */
void cFEStateBraggingRights::onWidgetCreate(cUIThing* pWidget)
{
    if (Is_193650(pWidget->mHashName, "1Menu")) {
        mMenuCtrl[0].mpPlayerMenu = 0;
        pWidget->setFocus(1);
        mMenuCtrl[0].mpPlayerMenu = static_cast<cUIMenu*>(pWidget);
        pWidget->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
        *(int*)&static_cast<cUIMenu*>(pWidget)->mAttrMenu |= 1;
    } else if (Is_193650(pWidget->mHashName, "2Menu")) {
        mMenuCtrl[1].mpPlayerMenu = 0;
        pWidget->setFocus(1);
        mMenuCtrl[1].mpPlayerMenu = static_cast<cUIMenu*>(pWidget);
        pWidget->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
        *(int*)&static_cast<cUIMenu*>(pWidget)->mAttrMenu |= 1;
    } else if (Is_193650(pWidget->mHashName, "Player1 title") || Is_193650(pWidget->mHashName, "Player1 name")) {
        cBENewPlayerInterface* newPlayer = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        cBECharacterInterface* character = (cBECharacterInterface*)cBE::getBE()->getInterface(2);
        ((cUIText*)pWidget)->setAsciiString((const char*)character->getShortName(newPlayer->getHumanRider(false)));
    } else if (Is_193650(pWidget->mHashName, "Player2 title") || Is_193650(pWidget->mHashName, "Player2 name")) {
        cBENewPlayerInterface* newPlayer = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        cBECharacterInterface* character = (cBECharacterInterface*)cBE::getBE()->getInterface(2);
        ((cUIText*)pWidget)->setAsciiString((const char*)character->getShortName(newPlayer->getHumanRider(true)));
    } else if (Is_193650(pWidget->mHashName, "player1 info")) {
        mMenuCtrl[0].mpGroup = (cUIGroup*)pWidget;
    } else if (Is_193650(pWidget->mHashName, "player2 info")) {
        mMenuCtrl[1].mpGroup = (cUIGroup*)pWidget;
    } else {
        char name[3];
        name[2] = 0;
        for (int i = 0; i < 2; i++) {
            void** slots = (void**)&mMenuCtrl[i].mpListBox[0];
            for (int j = 0; j < 8; j++) {
                name[0] = '1' + i;
                name[1] = '1' + j;
                if (pWidget->mHashName == GetHashValue32(name)) {
                    slots[j] = pWidget;
                    pWidget->mMiscData = i;
                    pWidget->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
                    ((cUIListBox*)pWidget)->setUseStaticColour(true);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onWidgetEvent__22cFEStateBraggingRightsP8cUIThingUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void updateConfirmedState__22cFEStateBraggingRights(cFEStateBraggingRights* self);
extern "C" void updateBE__22cFEStateBraggingRightsiii(cFEStateBraggingRights* self, int player, int which, int value);
extern "C" void MEM_fill(void* dst, int c, int n);

static inline int isOn_38F8()
{
    return cFEStateNet::fePath == cFEStateNet::kFEPathOnline;
}

/**
 * Handles the bragging-rights widgets: locking a panel, leaving, highlighting and changing a rule's value.
 *
 * kONNEXT on a row locks its panel (cBraggingRightsMenu::setConfirmed) and plays the wait labels; offline, once both
 * panels are locked, the custom interface's next state is pushed. kONPREV online asks "kT_POPUPCMNCancelChallenge"
 * (popup id kCancelChallengePopup), offline pushes the previous state and clears the rule records cBERules_mRules.
 * kONGAINFOCUS and kONLOSEFOCUS recolour the panel; kONCHANGE stores the new value with
 * cFEStateBraggingRights::updateBE (online it is sent to the peer instead).
 *
 * @param w  the widget
 * @param event  the widget event
 */
// Widget event handler of the big radio-button screen (two radio panels at +0x6D0).
void cFEStateBraggingRights::onWidgetEvent(cUIThing* w, unsigned int event)
{
    int panel;
    switch (event) {
    case cUIState::kONNEXT: {
        int i = 0;
        do {
            if (mMenuCtrl[i].findListBoxP((cUIListBox*)w) != cBraggingRightsMenu::kNotFound) {
                if (isOn_38F8() && i == 0)
                    ((cSetupMan*)cSetupMan::mSetupMan)->lockBragging();
                mMenuCtrl[i].setConfirmed(1);
                updateConfirmedState();
                break;
            }
            i++;
        } while (i < 2);
        if (isOn_38F8())
            break;
        if (mMenuCtrl[0].mbConfirmed == 0)
            break;
        if (mMenuCtrl[1].mbConfirmed == 0)
            break;
        cUIState* nextState = mpEngine->mpCustom->getNextState(this, w->mMiscData);
        if (nextState != 0)
            mpEngine->mStateStack.push(nextState);
        break;
    }
    case cUIState::kONPREV:
        if (isOn_38F8()) {
            cScreenPopup* popup = (cScreenPopup*)((char*)createPopup());
            cPopupInfo* sub = &popup->info;
            popup->info.meType = 2;
            popup->info.mtMessage.ui = GetHashValue32("kT_POPUPCMNCancelChallenge");
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
            sub->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
            popup->info.miMiscData = cFEStateBraggingRights::kCancelChallengePopup;
            popup->info.miDefaultOption = 1;
            showPopup(popup);
        } else {
            cUIState* nextState = mpEngine->mpCustom->getPrevState(this, w->mMiscData);
            PC_HOOK(track_packs_back, this, (void**)&nextState);    // PC: back to Track Packs (pc/fe/trackpacks.cpp)
            if (nextState != 0)
                mpEngine->mStateStack.push(nextState);
            MEM_fill(&cBERules_mRules, 0, 0x20);
        }
        break;
    case cUIState::kONGAINFOCUS:
    case cUIState::kONLOSEFOCUS:
        panel = w->mMiscData;
        mMenuCtrl[panel].setMenuItemColor();
        break;
    case cUIState::kONOPTION:
        if (isOn_38F8())
            cFEStateNet::onWidgetEvent(w, event);
        break;
    case cUIState::kONCHANGE:
        if (isOn_38F8()) {
            cSetupMan* snd = (cSetupMan*)cSetupMan::mSetupMan;
            int slot = mMenuCtrl[0].findListBoxP((cUIListBox*)w);
            snd->sendBraggingRule(slot, ((cUIListBox*)w)->getCurrentEntryData());
        } else {
            panel = w->mMiscData;
            int slot = mMenuCtrl[panel].findListBoxP((cUIListBox*)w);
            int which = ((signed char*)mpGameEventMapping)[slot];
            if (which != cFEStateBraggingRights::kNoRule)
                updateBE(panel, which, ((cUIListBox*)w)->getCurrentEntryData());
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", fillHelpPopup__22cFEStateBraggingRightsP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the bragging-rights help popup (vtable word 51, the cFEStateNet help-popup entry).
 *
 * Sets four options, the title kT_HELP65BraggingRights (+0x54), the two description lines
 * kT_HELP65BraggingRightsMessage and Message2, and the options kT_HELPCmnToggleHighlight (button 4),
 * kT_HELPCmnChangeHighlight (3), kT_HELP65Confirm (0) and kT_HELP65Cancel (1).
 *
 * @param popup  the help popup (cFEStateNetHelpPopup)
 */
void cFEStateBraggingRights::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(4);
    popup->muiScreenName = GetHashValue32("kT_HELP65BraggingRights");
    popup->setDescription(0, GetHashValue32("kT_HELP65BraggingRightsMessage"));
    popup->setDescription(1, GetHashValue32("kT_HELP65BraggingRightsMessage2"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnToggleHighlight"), 4);
    popup->setOption(1, GetHashValue32("kT_HELPCmnChangeHighlight"), 3);
    popup->setOption(2, GetHashValue32("kT_HELP65Confirm"), 0);
    popup->setOption(3, GetHashValue32("kT_HELP65Cancel"), 1);
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onWidgetMenu__22cFEStateBraggingRightsP7cUIMenuUiUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
static inline int isOn00193CF8()
{
    return cFEStateNet::fePath == cFEStateNet::kFEPathOnline;
}
/**
 * Handles menu events of the two bragging-rights menus: recolouring and which events pass on.
 *
 * kONOPTION and kONMISC return 0x100. kSCROLLCHANGE recolours the menu's panel (online, panel 0's selection is also
 * sent to the peer). kONNEXT returns 1 while either panel is unlocked. kONPREVIOUS returns 0 online.
 *
 * @param ctrl  the menu (On Tour: cUIMenu *pMenu)
 * @param msg  the menu event
 * @return 0x100, 1 or 0 as above, else 0x101
 */
// Handles a menu event for one of the two radio list controls.
int cFEStateBraggingRights::onWidgetMenu(cUIMenu* ctrl, unsigned int msg, unsigned int)
{
    int found = 0;
    cBraggingRightsMenu* item;
    cBraggingRightsMenu* first = &mMenuCtrl[0];
    if (first->mpPlayerMenu == ctrl) {
        item = first;
        found = 1;
    } else {
        item = &mMenuCtrl[1];
        if (item->mpPlayerMenu != ctrl) item = 0;
    }
    switch (msg) {
    case cUIMenu::kONOPTION: case cUIMenu::kONMISC:
        return 0x100;
    case cUIMenu::kSCROLLCHANGE:
        if (isOn00193CF8() && found) {
            ((cSetupMan*)cSetupMan::mSetupMan)->sendBraggingSelection(ctrl->mScrollItemCurrent);
        }
        item->setMenuItemColor();
        return 257;
    case cUIMenu::kONNEXT:
        if (mMenuCtrl[0].mbConfirmed == 0 || mMenuCtrl[1].mbConfirmed == 0) return 1;
        return 257;
    case cUIMenu::kONPREVIOUS:
        if (isOn00193CF8()) return 0;
        break;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", updateBE__22cFEStateBraggingRightsiii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
static inline int other_193DE0(int p)
{
    return p == 0;
}

/**
 * Stores the value of one bragging-rights rule for a player in the rule records cBERules_mRules.Bragging.
 *
 * kBRAGRIGHTS_GIVEHEADSTART (HeadStartSecs), kBRAGRIGHTS_GIVEFULLBOOST (StartFullBoost), kBRAGRIGHTS_GIVEFASTRECOVERY
 * (FastRecovery) and kBRAGRIGHTS_STARTINHOLE (StartingPoints) go into the other player's record;
 * kBRAGRIGHTS_TAKENOUBER (NoUberTricks), kBRAGRIGHTS_TAKELEAKYAD (LooseAdrenalin), kBRAGRIGHTS_TAKELV1CHAR
 * (Level1Character) and kBRAGRIGHTS_TAKEHALFPOINTS (HalfPoints) into the player's own. Other rules are ignored.
 * The bragging-rights widget handler calls it when a choice changes, and cFEStateBraggingRights::onNetEvent when the
 * online peer reports one.
 *
 * @param player  the player whose panel set the rule (0 or 1)
 * @param which   the rule (eBRAGRIGHTs)
 * @param value   the chosen value
 */
void cFEStateBraggingRights::updateBE(int player, int which, int value)
{
    switch (which) {
    case kBRAGRIGHTS_GIVEHEADSTART: cBERules_mRules.Bragging[other_193DE0(player)].HeadStartSecs = value; break;
    case kBRAGRIGHTS_GIVEFULLBOOST: cBERules_mRules.Bragging[other_193DE0(player)].StartFullBoost = value; break;
    case kBRAGRIGHTS_GIVEFASTRECOVERY: cBERules_mRules.Bragging[other_193DE0(player)].FastRecovery = value; break;
    case kBRAGRIGHTS_TAKENOUBER: cBERules_mRules.Bragging[player].NoUberTricks = value; break;
    case kBRAGRIGHTS_TAKELEAKYAD: cBERules_mRules.Bragging[player].LooseAdrenalin = value; break;
    case kBRAGRIGHTS_TAKELV1CHAR: cBERules_mRules.Bragging[player].Level1Character = value; break;
    case kBRAGRIGHTS_TAKEHALFPOINTS: cBERules_mRules.Bragging[player].HalfPoints = value; break;
    case kBRAGRIGHTS_STARTINHOLE: cBERules_mRules.Bragging[other_193DE0(player)].StartingPoints = value; break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", getBEData__22cFEStateBraggingRightsii);
#ifdef SKIP_ASM
static inline int other_3F38(int c) { return c == 0; }

/**
 * Returns the value of one bragging-rights rule for a player from the rule records cBERules_mRules.Bragging.
 *
 * Reads the same fields cFEStateBraggingRights::updateBE writes: the GIVE rules and kBRAGRIGHTS_STARTINHOLE from the
 * other player's record, the TAKE rules from the player's own.
 *
 * @param chan  the player (0 or 1)
 * @param kind  the rule (eBRAGRIGHTs)
 * @return the rule's value, or -1 for other rules
 */
int cFEStateBraggingRights::getBEData(int chan, int kind)
{
    switch (kind) {
    case kBRAGRIGHTS_GIVEHEADSTART:
        return cBERules_mRules.Bragging[other_3F38(chan)].HeadStartSecs;
    case kBRAGRIGHTS_GIVEFULLBOOST:
        return cBERules_mRules.Bragging[other_3F38(chan)].StartFullBoost;
    case kBRAGRIGHTS_GIVEFASTRECOVERY:
        return cBERules_mRules.Bragging[other_3F38(chan)].FastRecovery;
    case kBRAGRIGHTS_TAKENOUBER:
        return cBERules_mRules.Bragging[chan].NoUberTricks;
    case kBRAGRIGHTS_TAKELEAKYAD:
        return cBERules_mRules.Bragging[chan].LooseAdrenalin;
    case kBRAGRIGHTS_TAKELV1CHAR:
        return cBERules_mRules.Bragging[chan].Level1Character;
    case kBRAGRIGHTS_TAKEHALFPOINTS:
        return cBERules_mRules.Bragging[chan].HalfPoints;
    case kBRAGRIGHTS_STARTINHOLE:
        return cBERules_mRules.Bragging[other_3F38(chan)].StartingPoints;
    default:
        return -1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", updateConfirmedState__22cFEStateBraggingRights);
#ifdef SKIP_ASM
struct cUIScreen;

// The first panel's lock flag (an inline read; the direct member read schedules differently).
static inline int firstPanelConfirmed(cFEStateBraggingRights* state) { return state->mMenuCtrl[0].mbConfirmed; }
/**
 * Plays the bragging-rights screen's "wait 1" or "wait 2" label when exactly one of the two panels is locked.
 *
 * "wait 1" when the first panel's mbConfirmed is set and the second's clear, "wait 2" the other way round;
 * nothing when both or neither are locked.
 */
void cFEStateBraggingRights::updateConfirmedState()
{
    if (mMenuCtrl[0].mbConfirmed != 0 && mMenuCtrl[1].mbConfirmed == 0) {
        int frame = mpScreen->getFrameByLabel(GetHashValue32("wait 1"));
        if (frame != cUIScreen::kNoFrame) {
            mpScreen->playFrame(frame, 1);
        }
    } else if (firstPanelConfirmed(this) == 0 && mMenuCtrl[1].mbConfirmed != 0) {
        int frame = mpScreen->getFrameByLabel(GetHashValue32("wait 2"));
        if (frame != cUIScreen::kNoFrame) {
            mpScreen->playFrame(frame, 1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", handleEvent__22cFEStateBraggingRightsiPv);
#ifdef SKIP_ASM
static inline int isOn00194138()
{
    return cFEStateNet::fePath == cFEStateNet::kFEPathOnline;
}

/**
 * Passes an event on to the online states' shared handler while the game is online.
 *
 * When cFEStateNet::fePath is 1 it returns cFEStateNet::handleEvent(this, @p msgId, @p data), the slot-24 handler that
 * every cFEStateNet-derived state uses; otherwise it ignores the event and returns 0.
 *
 * @param msgId  the event id (On Tour: int msg)
 * @param data   the event data (On Tour: void *pParam)
 * @return the handler's result, or 0
 */
int cFEStateBraggingRights::handleEvent(int msgId, void* data)
{
    if (isOn00194138()) {
        return cFEStateNet::handleEvent(msgId, data);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onPopupEvent__22cFEStateBraggingRightsP8cUIStateUi);
#ifdef SKIP_ASM
extern "C" void onCancelChallengePopupEvent__22cFEStateBraggingRightsP8cUIStatei(cFEStateBraggingRights* self, cUIState* a1, int a2);

static inline int isOn00194168()
{
    return cFEStateNet::fePath == cFEStateNet::kFEPathOnline;
}

/**
 * Handles popup events online: the cancel-challenge popup (id 0x838) separately, others with cFEStateNet::onPopupEvent.
 *
 * Does nothing offline.
 *
 * @param pPopup  the popup that sent the event
 * @param Event  the popup event
 */
void cFEStateBraggingRights::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    if (isOn00194168()) {
        if (pPopup->miMiscData == cFEStateBraggingRights::kCancelChallengePopup) {
            onCancelChallengePopupEvent(pPopup, Event);
        } else {
            cFEStateNet::onPopupEvent(pPopup, Event);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onNetEvent__22cFEStateBraggingRightsiPv);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: several callees are declared with other parameter types elsewhere; bind local views by asm label
extern "C" int cUIListBox_getEntryByData_41B0(void* item, int key, unsigned char* out) __asm__("cUIListBox_getEntryByData");
extern "C" int LobbyMan_getRoomName_41B0(void* self) __asm__("getRoomName__8LobbyMan");

struct sRadioMsg_41B0 {
    char pad0[8];
    int panel;           // 0x8
    int idx;             // 0xC
    int key;             // 0x10
};

/**
 * Handles the online messages of the bragging-rights screen (vtable word 63, cFEStateNet entry 31).
 *
 * 251 selects the data's row idx in the given panel's menu. 252 finds the list entry whose data is the message's key in
 * the given panel's list idx, selects it and stores the value for the row's rule (+0x738 table; cFEStateBraggingRights::updateBE) unless
 * the rule is kNoRule. 253 locks the panel (cBraggingRightsMenu::setConfirmed with 1) and refreshes the wait labels
 * (cFEStateBraggingRights::updateConfirmedState). 254 unlocks it, recolours it (cBraggingRightsMenu::setEnableItem),
 * selects its row 0 and plays label "11" (panel 0) or "21". 238, 241, 248, 250, 274 and 275 call cFEStateNet::showChallengeLostPopup. 268
 * hands cFEStateNet::pushState a new chat room (cFEStateChatRoom, 1852 bytes) when LobbyMan::getRoomName(LobbyMan_mLobbyMan) is true,
 * else a new online main menu (1744 bytes). Others go to cFEStateNet::onNetEvent.
 *
 * @param msg   the message
 * @param baseData  the message data (+0x8 panel, +0xC row or list index, +0x10 key)
 * @return 0, or cFEStateNet::onNetEvent's result for other messages
 */
int cFEStateBraggingRights::onNetEvent(int msg, void* baseData)
{
    sRadioMsg_41B0* data = (sRadioMsg_41B0*)baseData;
    switch (msg) {
    case 251:
        (((&mMenuCtrl[0])))[data->panel].mpPlayerMenu->setSelectedByIndex(*(unsigned char*)&data->idx);
        break;
    case 252: {
        unsigned char out;
        void* item = (&(((&mMenuCtrl[0])))[data->panel].mpListBox[0])[data->idx];
        if (!cUIListBox_getEntryByData_41B0(item, data->key, &out)) {
            break;
        }
        ((cUIListBox*)item)->setCurrentEntryByIndex(out);
        int slot = (((&mMenuCtrl[0])))[data->panel].findListBoxP((cUIListBox*)item);
        int which = ((signed char*)mpGameEventMapping)[slot];
        if (which == cFEStateBraggingRights::kNoRule) {
            break;
        }
        int panel = data->panel;
        updateBE(panel, which, ((cUIListBox*)item)->getCurrentEntryData());
        break;
    }
    case 253:
        (((&mMenuCtrl[0])))[data->panel].setConfirmed(1);
        updateConfirmedState();
        break;
    case 238: case 241: case 248: case 250: case 274: case 275:
        showChallengeLostPopup(msg);
        break;
    case 268:
        if (LobbyMan_getRoomName_41B0(LobbyMan_mLobbyMan)) {
            pushState(new ("cFEStateChatRoom", 0, 0) cFEStateChatRoom(mpEngine));
        } else {
            pushState(new ("cFEStateOnlineMainMenu", 0, 0) cFEStateOnlineMainMenu(mpEngine));
        }
        break;
    case 254: {
        (((&mMenuCtrl[0])))[data->panel].setConfirmed(0);
        (((&mMenuCtrl[0])))[data->panel].setEnableItem(mpScreen);
        (((&mMenuCtrl[0])))[data->panel].mpPlayerMenu->setSelectedByIndex(0);
        int frame = data->panel == 0 ? mpScreen->getFrameByLabel(GetHashValue32("11"))
                                     : mpScreen->getFrameByLabel(GetHashValue32("21"));
        if (frame == cUIScreen::kNoFrame) {
            break;
        }
        mpScreen->playFrame(frame, 1);
        break;
    }
    default:
        return cFEStateNet::onNetEvent(msg, data);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onCancelChallengePopupEvent__22cFEStateBraggingRightsP8cUIStatei);
#ifdef SKIP_ASM
/**
 * Handles an event of the bragging-rights screen's cancel-challenge popup (id kCancelChallengePopup).
 *
 * kONSCREENPOPUPOPTION0 (confirmed) cancels the online race setup (cSetupMan::cancelSetup(cSetupMan::mSetupMan, 249)
 * when cSetupMan::mSetupMan is set) and calls the empty func_001A94D8; other events go to cFEStateNet::onPopupEvent.
 * cFEStateBraggingRights::onPopupEvent calls it online for that popup.
 *
 * @param popup  the popup
 * @param popupEvent  the popup event
 */
void cFEStateBraggingRights::onCancelChallengePopupEvent(cUIState* popup, int popupEvent)
{
    if (popupEvent == cUIState::kONSCREENPOPUPOPTION0) {
        if (cSetupMan::mSetupMan != 0) {
            ((cSetupMan*)cSetupMan::mSetupMan)->cancelSetup(249);
        }
        func_001A94D8(this);
    } else {
        cFEStateNet::onPopupEvent(popup, popupEvent);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", DisableTextWidget);
#ifdef SKIP_ASM
/**
 * Greys out a text widget.
 *
 * Calls the widget's virtual slot 8 with 1, then caps the first component of its colour (+0x1C) at 0.5 and
 * applies it with virtual slot 11 when it was brighter.
 *
 * @param self  the widget (not a method: a free function)
 */
extern "C" void DisableTextWidget(cUIThing* self)
{
    self->setStatic(1);
    tARGB colour = self->mColour;
    if (colour.A > 0.5f) {
        colour.A = 0.5f;
        self->setColour(colour);
    }
}
#endif
