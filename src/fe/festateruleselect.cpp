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
#include "online/onlineevent.h"
#include "online/lobbyman.h"
#include "fe/festatenet.h"
#include "online/setupman.h"
#include "fe/festatenetaccount.h"
#include "fe/festatechatroom.h"
#include "fe/festateonlinemainmenu.h"

//100%
INCLUDE_ASM("fe/festateruleselect", __18cFEStateRuleSelectP9cUIEngine);
#ifdef SKIP_ASM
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
// Found by peak3project (github.com/peak3project/ssx3).
extern "C" void MEM_fill(void* dst, int c, int n);

static inline cUIThing* findWidget(cUIState* state, char* name)
{
    return state->mpScreen->getObjectByHashName(GetHashValue32(name));
}

// Fills the rows (list box "0b" to "ab", text "0t" to "at") with the rules from `first` on. The time and count rows
// pass 0 or a number as the data of each choice, updateBE's value.
void cFEStateRuleSelect::setupMenu(signed char first)
{
    signed char i = 0;
    char boxName[] = "0b";
    char textName[] = "0t";
    char* text0 = textName;             // (through a pointer: retail keeps its address in a register)
    for (; i < kNumRows; i++) {
        cUIListBox* box = (cUIListBox*)findWidget(this, boxName);
        cUIText* text = (cUIText*)findWidget(this, text0);
        if (box != 0 && text != 0) {
            signed char row = i + first;
            if (row >= mcArraySize) {
                break;
            }
            int rule = mpGameEventMapping[row];
            int kind = ruleKindTable[rule];
            text->setUnicodeStringByID(GetHashValue32(ruleTextIDs[rule]));
            box->deleteAllEntries();
            box->mMiscData = rule;
            switch (kind) {
            case kKind_None:
                break;
            case kKind_OffOn:
                box->addEntryByStringID(GetHashValue32("kT_CMNOff"), 0);
                box->addEntryByStringID(GetHashValue32("kT_CMNOn"), (void*)1);
                break;
            case kKind_NoYes:
                box->addEntryByStringID(GetHashValue32("kT_CMNONo"), 0);
                box->addEntryByStringID(GetHashValue32("kT_CMNYes"), (void*)1);
                break;
            case kKind_Percent:
                box->addEntryByStringID(GetHashValue32("kT_CMNOff"), 0);
                box->addEntryByAsciiString("90%", 90);
                box->addEntryByAsciiString("80%", 80);
                box->addEntryByAsciiString("70%", 70);
                box->addEntryByAsciiString("60%", 60);
                break;
            case kKind_Seconds:
                box->addEntryByAsciiString("10s", 10);
                box->addEntryByAsciiString("5s", 5);
                box->addEntryByAsciiString("3s", 3);
                box->addEntryByStringID(GetHashValue32("kT_CMNOff"), 0);
                box->addEntryByAsciiString("-3s", -3);
                box->addEntryByAsciiString("-5s", -5);
                box->addEntryByAsciiString("-10s", -10);
                break;
            case kKind_Count:
                box->addEntryByAsciiString("0", 0);
                box->addEntryByAsciiString("1", 0);
                box->addEntryByAsciiString("2", 0);
                box->addEntryByAsciiString("3", 0);
                box->addEntryByAsciiString("4", 0);
                box->addEntryByAsciiString("5", 0);
                break;
            case kKind_SkillLevel:
                box->addEntryByStringID(GetHashValue32("kT_CMNSkillLevel1"), 0);
                box->addEntryByStringID(GetHashValue32("kT_CMNSkillLevel2"), 0);
                box->addEntryByStringID(GetHashValue32("kT_CMNSkillLevel3"), 0);
                break;
            }
            if (rule != kRule_None) {
                unsigned char index;
                box->getEntryByData(getBEData(rule), &index);
                box->setCurrentEntryByIndex(index);
            } else {
                box->setVisible(0);
            }
        }
        if (i < 9) {
            boxName[0]++;
            textName[0]++;
        } else {
            textName[0] = boxName[0] = i + 'a' - 9;
        }
    }
    unsigned int current = cUIMenu::kNoItem;
    cUIMenu* menu = (cUIMenu*)findWidget(this, "Menu");
    if (menu != 0) {
        current = menu->mScrollItemCurrent;
    }
    char label[32];
    if (mpGameEventMapping[current] == kRule_None) {
        cUIThing* arrowLeft = findWidget(this, "arrw_left");
        cUIThing* arrowRight = findWidget(this, "arrw_right");
        if (arrowLeft) {
            arrowLeft->setVisible(0);
        }
        if (arrowRight) {
            arrowRight->setVisible(0);
        }
        __builtin_memcpy(label, "normal", 7);
    } else {
        __builtin_memcpy(label, "greyedout", 10);
    }
    int frame = mpScreen->getFrameByLabel(GetHashValue32(label));
    if (frame != cUIScreen::kNoFrame) {
        mpScreen->playFrame(frame, 1);
    }
    updateMenuColor();
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onCreateScreen__18cFEStateRuleSelect);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
extern char str_0[];                    // "0"
extern char str_0b[];                   // "0b"
extern char str_0t[];                   // "0t"

// The names are copied from retail's strings: from literals g++ copies them by halfwords, or too early.
void cFEStateRuleSelect::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("11my_rules"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    mpGameEventMapping = 0;
    int count = 0;
    cBE::getBE()->getInterface(kInt_Newrace);
    switch (cBENewRaceInterface_newRace.cGameEvent) {
    case kGAMEEVENT_RACE:
        mpGameEventMapping = raceRuleList;
        count = 11;
        break;
    case kGAMEEVENT_SLOPESTYLE:
        mpGameEventMapping = slopestyleRuleList;
        count = 10;
        break;
    case kGAMEEVENT_BIGAIR:
        mpGameEventMapping = bigAirRuleList;
        count = 8;
        break;
    case kGAMEEVENT_SUPERPIPE:
        mpGameEventMapping = superpipeRuleList;
        count = 8;
        break;
    case kGAMEEVENT_RIVALTIME:
        mpGameEventMapping = rivalTimeRuleList;
        count = 11;
        break;
    case kGAMEEVENT_RIVALPOINTS:
        mpGameEventMapping = rivalPointsRuleList;
        count = 8;
        break;
    }
    char boxName[3];
    char rowName[2];
    char* row0 = rowName;
    int j = kNum_Rules - 1;
    char* conflicts = &mcRuleConflictRefTable[kNum_Rules - 1];
    for (; j >= 0; j--) {
        *conflicts-- = 0;
    }
    mcArraySize = count;
    MEM_fill(&cBERules_mRules, 0, sizeof(cBERules_mRules));
    setupMenu(0);
    cUIMenu* menu = (cUIMenu*)findWidget(this, "Menu");
    if (menu != 0) {
        menu->mAttr.mWrap = true;
        menu->setScrollableMenu(count);
        menu->setSelectedByIndex(0);
        cUIText* help = (cUIText*)findWidget(this, "rule help");
        int rule = mpGameEventMapping[0];
        if (help != 0) {
            help->setUnicodeStringByID(GetHashValue32(ruleHelpTextIDs[rule]));
        }
    }
    __builtin_memcpy(boxName, str_0b, 3);
    __builtin_memcpy(rowName, str_0, 2);
    for (signed char i = 0; i < kNumRows; i++) {
        cUIThing* box = findWidget(this, boxName);
        box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
        cUIThing* row = findWidget(this, row0);
        if (i >= count) {
            row->setVisible(0);
            row->setStatic(1);
        }
        if (i < 9) {
            rowName[0]++;
            boxName[0]++;
        } else {
            boxName[0] = rowName[0] = i + 'a' - 9;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onGainFocus__18cFEStateRuleSelectP8cUIState);
#ifdef SKIP_ASM
void cFEStateRuleSelect::onGainFocus(cUIState* pPrevState)
{
    cUIState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onWidgetEvent__18cFEStateRuleSelectP8cUIThingUi);
#ifdef SKIP_ASM
void cFEStateRuleSelect::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    if (pWidget == 0) {
        return;
    }
    switch (msg) {
    case kONNEXT:
        if (((cUIPair*)pWidget)->mpWidget->mMiscData == kRule_None) {
            cUICustomInterface* custom = mpEngine->mpCustom;
            void* st = custom->getNextState(this, pWidget->mMiscData);
            if (st) {
                mpEngine->mStateStack.push((cUIState*)st);
            }
        }
        break;
    case kONPREV: {
        cUICustomInterface* custom = mpEngine->mpCustom;
        void* st = custom->getPrevState(this, pWidget->mMiscData);
        PC_HOOK(track_packs_back, this, &st);   // PC: back to the Track Packs browser (pc/fe/trackpacks.cpp)
        if (st) {
            mpEngine->mStateStack.push((cUIState*)st);
        }
        MEM_fill(&cBERules_mRules, 0, sizeof(cBERules_mRules));
        break;
    }
    case kONCHANGE: {
        int rule = pWidget->mMiscData;
        updateBE(rule, ((cUIListBox*)pWidget)->getCurrentEntryData());
        checkConflictForMenu((cUIListBox*)pWidget);
        break;
    }
    case kONOPTION: {
        cUIState* options = new ("FEOptions", 0x100, 0) cFEStateOptions(mpEngine, 1);
        options->mAttrState = (options->mAttrState & ~0x3F00) | (kPENDINGNEXT << 8);
        mpEngine->mStateStack.pushSpecial(options, false, false);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onWidgetPair__18cFEStateRuleSelectP7cUIPairUi);
#ifdef SKIP_ASM
int cFEStateRuleSelect::onWidgetPair(cUIPair* pPair, unsigned int)
{
    int id = pPair->mHashName;
    return (id == GetHashValue32("0")) ? cUIMenu::kREPLY_DEFAULT : cUIMenu::kREPLY_PLAYEVENT;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onWidgetMenu__18cFEStateRuleSelectP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cFEStateRuleSelect::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int row)
{
    switch (key) {
    case cUIMenu::kONMISC:
        return cUIMenu::kREPLY_PLAYEVENT;
    case cUIMenu::kISHIGHLIGHTABLE: {
        int rule = mpGameEventMapping[row];
        int play = 0;
        cUIThing* arrowLeft = mpScreen->getObjectByHashName(GetHashValue32("arrw_left"));
        cUIThing* arrowRight = mpScreen->getObjectByHashName(GetHashValue32("arrw_right"));
        int isAllowed = mcRuleConflictRefTable[rule] < 1;
        cUIText* help = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("rule help"));
        if (isAllowed && help) {
            help->setUnicodeStringByID(GetHashValue32(ruleHelpTextIDs[rule]));
        }
        char label[32];
        if (rule) {
            if (isAllowed) {
                if (arrowLeft) {
                    arrowLeft->setVisible(1);
                }
                if (arrowRight) {
                    arrowRight->setVisible(1);
                }
                play = 1;
                __builtin_memcpy(label, "greyedout", 10);
            }
        } else {
            if (arrowLeft) {
                arrowLeft->setVisible(0);
            }
            if (arrowRight) {
                arrowRight->setVisible(0);
            }
            play = 1;
            __builtin_memcpy(label, "normal", 7);
        }
        if (play) {
            int frame = mpScreen->getFrameByLabel(GetHashValue32(label));
            if (frame != cUIScreen::kNoFrame) {
                mpScreen->playFrame(frame, 1);
            }
        }
        return isAllowed;
    }
    case cUIMenu::kSCROLLUPDATE:
        setupMenu(row);
        return cUIMenu::kREPLY_DEFAULT;
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", updateBE__18cFEStateRuleSelectii);
#ifdef SKIP_ASM
// Found by candidtheartist (github.com/candidtheartist/ssx3).
// The per-player rules go to the first player's record: a single player has no opponent to give them to.
void cFEStateRuleSelect::updateBE(int rule, int value)
{
    switch (rule) {
    case kRule_UnlimitedBoost:
        cBERules_mRules.MyRules.UnlimitedBoost = value;
        break;
    case kRule_StartFullBoost:
        cBERules_mRules.Bragging[0].StartFullBoost = value;
        break;
    case kRule_NoBoost:
        cBERules_mRules.MyRules.NoBoost = value;
        break;
    case kRule_LooseAdrenalin:
        cBERules_mRules.Bragging[0].LooseAdrenalin = value;
        break;
    case kRule_NoUberTricks:
        cBERules_mRules.Bragging[0].NoUberTricks = value;
        break;
    case kRule_NoUberRails:
        cBERules_mRules.MyRules.NoUberRails = value;
        break;
    case kRule_SuperAI:
        cBERules_mRules.MyRules.SuperAI = value;
        break;
    case kRule_AIHeadStart:
        cBERules_mRules.MyRules.AIHeadStartSecs = value;
        break;
    case kRule_KOBoostOnly:
        cBERules_mRules.MyRules.KOBoostOnly = value;
        break;
    case kRule_NoKnockDowns:
        cBERules_mRules.MyRules.NoKnockDowns = value;
        break;
    case kRule_NoIconMultiplier:
        cBERules_mRules.MyRules.NoIconMultiplier = value;
        break;
    case kRule_NoIconPoints:
        cBERules_mRules.MyRules.NoIconPoints = value;
        break;
    case kRule_NoIconPowerUp:
        cBERules_mRules.MyRules.NoIconPowerUp = value;
        break;
    case kRule_NoCheckPoints:
        cBERules_mRules.MyRules.NoCheckPoints = value;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", getBEData__18cFEStateRuleSelecti);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
// (The bits read out of the whole word: retail shifts MyRules' as a signed one.)
int cFEStateRuleSelect::getBEData(int rule)
{
    switch (rule) {
    case kRule_UnlimitedBoost:
        return cBERules_mRules.MyRules.Flags & 1;
    case kRule_StartFullBoost:
        return cBERules_mRules.Bragging[0].Flags >> 3 & 1;
    case kRule_NoBoost:
        return cBERules_mRules.MyRules.Flags >> 3 & 1;
    case kRule_LooseAdrenalin:
        return cBERules_mRules.Bragging[0].Flags >> 5 & 1;
    case kRule_NoUberTricks:
        return cBERules_mRules.Bragging[0].Flags >> 4 & 1;
    case kRule_NoUberRails:
        return cBERules_mRules.MyRules.Flags >> 1 & 1;
    case kRule_SuperAI:
        return cBERules_mRules.MyRules.Flags >> 2 & 1;
    case kRule_AIHeadStart:
        return cBERules_mRules.MyRules.AIHeadStartSecs;
    case kRule_KOBoostOnly:
        return cBERules_mRules.MyRules.Flags >> 4 & 1;
    case kRule_NoKnockDowns:
        return cBERules_mRules.MyRules.Flags >> 5 & 1;
    case kRule_NoIconMultiplier:
        return cBERules_mRules.MyRules.Flags >> 6 & 1;
    case kRule_NoIconPoints: {
        int shiftedRules = cBERules_mRules.MyRules.Flags >> 7;
        return shiftedRules & 1;
    }
    case kRule_NoIconPowerUp:
        return cBERules_mRules.MyRules.Flags >> 8 & 1;
    case kRule_NoCheckPoints:
        return cBERules_mRules.MyRules.Flags >> 9 & 1;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", checkConflictForMenu__18cFEStateRuleSelectP10cUIListBox);
#ifdef SKIP_ASM
// Counts the changed rule in or out of every rule it can't go with (a clear bit in its ruleCompatMasks entry), which
// also turns those off.
void cFEStateRuleSelect::checkConflictForMenu(cUIListBox* item)
{
    int compatible = ruleCompatMasks[item->mMiscData] << 1;
    if (item->getCurrentEntryData() == 0) {
        for (int i = 1; i < kNum_Rules; i++) {
            int bit = 1 << i;
            if ((bit & compatible) == 0) {
                int newCount = (unsigned char)mcRuleConflictRefTable[i] - 1;
                mcRuleConflictRefTable[i] = newCount;
                if ((signed char)newCount <= 0) {
                    mcRuleConflictRefTable[i] = 0;
                }
            }
        }
    } else {
        for (int i = 1; i < kNum_Rules; i++) {
            int bit = 1 << i;
            if ((bit & compatible) == 0) {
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
// Greys the rows that a rule already on rules out.
void cFEStateRuleSelect::updateMenuColor()
{
    char boxName[16];
    char textName[16];
    __builtin_memcpy(boxName, str_0b, 3);
    __builtin_memcpy(textName, str_0t, 3);
    signed char numRows = mcArraySize < kNumRows + 1 ? mcArraySize : kNumRows;
    for (signed char i = 0; i < numRows; i++) {
        cUIText* box = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(boxName));
        cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(textName));
        if (box && text) {
            int rule = box->mMiscData;
            if (mcRuleConflictRefTable[rule] > 0) {
                text->setUseStaticColour(1);
                text->mStaticColour = gStaticColour;
                text->setStatic(1);
                box->setUnicode(true);
                box->mStaticColour = gStaticColour;
                box->setStatic(1);
            } else {
                text->setUseStaticColour(0);
                text->setStatic(0);
                box->setUnicode(false);
                box->setStatic(0);
            }
        }
        if (i < 9) {
            boxName[0]++;
            textName[0]++;
        } else {
            textName[0] = boxName[0] = i + 'a' - 9;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", __19cBraggingRightsMenu);
#ifdef SKIP_ASM
cBraggingRightsMenu::cBraggingRightsMenu()
{
    int i;
    for (i = kNumItems - 1; i >= 0; i--) {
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
void cBraggingRightsMenu::setConfirmed(int enabled)
{
    int i;
    mbConfirmed = enabled;
    for (i = 0; i < kNumItems; i++) {
        cUIThing* item = mpListBox[i];
        if (item != 0) {
            item->setStatic(enabled);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", setMenuItemColor__19cBraggingRightsMenu);
#ifdef SKIP_ASM
// A tARGB built from its four components (A, R, G, B), as setColour takes it.
struct tARGBInit : tARGB {
    tARGBInit(float a, float r, float g, float b)
    {
        A = a;
        R = r;
        G = g;
        B = b;
    }
};

// White for the row the player is on, orange for a rule that is on, dark brown for the others.
void cBraggingRightsMenu::setMenuItemColor()
{
    cUIMenu* menu = mpPlayerMenu;
    if (menu == 0) {
        return;
    }
    int current = (signed char)menu->mScrollItemCurrent;
    for (int i = 0; i < kNumItems; i++) {
        if (mpListBox[i] == 0) {
            continue;
        }
        if (isItemEnable(i) == 0) {
            continue;
        }
        if (i == current) {
            cUIThing* item = mpListBox[i];
            item->setColour(tARGBInit(1.0f, 1.0f, 1.0f, 1.0f));
        } else if (mpListBox[i]->getCurrentEntryData()) {
            cUIThing* item = mpListBox[i];
            item->setColour(tARGBInit(1.0f, 151.0f / 255.0f, 11.0f / 255.0f, 0.0f));
        } else {
            cUIThing* item = mpListBox[i];
            // (green is 7 / 255 as EA's compiler rounded it; the PC's gives a last bit less)
            item->setColour(tARGBInit(1.0f, 37.0f / 255.0f, 0.027450982f, 5.0f / 255.0f));
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", findListBoxP__19cBraggingRightsMenuP10cUIListBox);
#ifdef SKIP_ASM
int cBraggingRightsMenu::findListBoxP(cUIListBox* listBox)
{
    int i;
    for (i = 0; i < kNumItems; i++) {
        if (mpListBox[i] == listBox) {
            return i;
        }
    }
    return kNotFound;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", isItemEnable__19cBraggingRightsMenui);
#ifdef SKIP_ASM
bool cBraggingRightsMenu::isItemEnable(int itemIndex)
{
    int mask = (int)(0x1000000 << itemIndex) >> 24;
    return (mcItemEnableFlag & mask) != 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", setEnableFlag__19cBraggingRightsMenui);
#ifdef SKIP_ASM
void cBraggingRightsMenu::setEnableFlag(int flags)
{
    mcItemEnableFlag = flags;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", setEnableItem__19cBraggingRightsMenuP9cUIScreen);
#ifdef SKIP_ASM
static inline void hideWidget(cUIScreen* screen, char* name)
{
    cUIThing* widget = screen->getObjectByHashName(GetHashValue32(name));
    if (widget != 0) {
        widget->setVisible(0);
    }
}

// Hides the rows that this event has no rule for: the list box, its arrows, its label and its boxes.
void cBraggingRightsMenu::setEnableItem(cUIScreen* screen)
{
    char leftArrowName[] = "0arrw_left";
    char rightArrowName[] = "0arrw_right";
    char leftArrow1Name[] = "0arrw_left1";
    char rightArrow1Name[] = "0arrw_right1";
    char w1Name[] = "w11";
    char w2Name[] = "w21";
    char labelName[] = "1";
    char boxName[] = "box1";
    for (int i = 0; i < kNumItems; i++) {
        if (((mcItemEnableFlag >> i) & 1) == 0) {
            if (mpListBox[i] != 0) {
                mpListBox[i]->setStatic(1);
                mpListBox[i]->setVisible(0);
                leftArrowName[0] = i + '0';
                rightArrowName[0] = i + '0';
                leftArrow1Name[0] = i + '0';
                rightArrow1Name[0] = i + '0';
                labelName[0] = i + '1';
                boxName[3] = i + '1';
                w1Name[2] = i + '1';
                w2Name[2] = i + '1';
                hideWidget(screen, leftArrowName);
                hideWidget(screen, rightArrowName);
                hideWidget(screen, leftArrow1Name);
                hideWidget(screen, rightArrow1Name);
                hideWidget(screen, labelName);
                hideWidget(screen, boxName);
                hideWidget(screen, w1Name);
                hideWidget(screen, w2Name);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", __22cFEStateBraggingRightsP9cUIEngine);
#ifdef SKIP_ASM
cFEStateBraggingRights::cFEStateBraggingRights(cUIEngine* engine) : cFEStateNet(engine, 0)
{
    mHashName = 20;
    mpGameEventMapping = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onCreateScreen__22cFEStateBraggingRights);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
static inline bool isOnlinePath()
{
    return cFEStateNet::fePath == cFEStateNet::kFEPathOnline;
}

// Online each player sees one panel (its own) and the opponent's choices; offline both players choose at once.
void cFEStateBraggingRights::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("65bragrights"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cBraggingRightsMenu* firstPanel = &mMenuCtrl[0];
    cBraggingRightsMenu* secondPanel = &mMenuCtrl[1];
    if (mAttrState >> 4 & 1) {              // tAttrState::mFirstTime
        firstPanel->setConfirmed(0);
        secondPanel->setConfirmed(0);
    }
    int numRules = 0;
    cBE::getBE()->getInterface(kInt_Newrace);
    unsigned int enabled = 0;
    switch (cBENewRaceInterface_newRace.cGameEvent) {
    case kGAMEEVENT_RACE:
        mpGameEventMapping = raceRuleList;
        numRules = 6;
        break;
    case kGAMEEVENT_SLOPESTYLE:
        mpGameEventMapping = slopestyleRuleList;
        numRules = 7;
        break;
    case kGAMEEVENT_BIGAIR:
        mpGameEventMapping = bigAirRuleList;
        numRules = 7;
        break;
    case kGAMEEVENT_SUPERPIPE:
        mpGameEventMapping = superpipeRuleList;
        numRules = 7;
        break;
    case kGAMEEVENT_RIVALTIME:
        mpGameEventMapping = rivalTimeRuleList;
        numRules = 5;
        break;
    case kGAMEEVENT_RIVALPOINTS:
        mpGameEventMapping = rivalPointsRuleList;
        numRules = 7;
        break;
    }
    for (int i = 0; i < numRules; i++) {
        enabled |= 1 << i;
    }
    firstPanel->setEnableFlag(enabled);
    secondPanel->setEnableFlag(enabled);
    firstPanel->setEnableItem(mpScreen);
    secondPanel->setEnableItem(mpScreen);
    char name[] = "1";
    for (int row = 0; row < numRules; row++) {
        name[0] = row + '1';
        cUIText* label = (cUIText*)findWidget(this, name);
        if (label != 0) {
            label->setUnicodeStringByID(GetHashValue32(ruleTextIdTable[mpGameEventMapping[row]]));
        }
        for (int player = 0; player < 2; player++) {
            unsigned char index = 0;
            cUIListBox** boxes = mMenuCtrl[player].mpListBox;
            cUIListBox* box = boxes[row];
            switch (mpGameEventMapping[row]) {
            case kBRAGRIGHTS_GIVEFULLBOOST:
            case kBRAGRIGHTS_GIVEFASTRECOVERY:
            case kBRAGRIGHTS_TAKENOUBER:
            case kBRAGRIGHTS_TAKELEAKYAD:
            case kBRAGRIGHTS_TAKELV1CHAR:
            case kBRAGRIGHTS_TAKEHALFPOINTS:
                box->addEntryByStringID(GetHashValue32("kT_CMNNo"), 0);
                box->addEntryByStringID(GetHashValue32("kT_CMNYes"), (void*)1);
                box->getEntryByData(getBEData(player, mpGameEventMapping[row]), &index);
                box->setCurrentEntryByIndex(index);
                break;
            case kBRAGRIGHTS_GIVEHEADSTART:
                box->addEntryByStringID(GetHashValue32("kT_CMNOff"), 0);
                box->addEntryByAsciiString("5s", 5);
                box->addEntryByAsciiString("10s", 10);
                box->addEntryByAsciiString("15s", 15);
                box->addEntryByAsciiString("20s", 20);
                box->getEntryByData(getBEData(player, mpGameEventMapping[row]), &index);
                box->setCurrentEntryByIndex(index);
                break;
            case kBRAGRIGHTS_STARTINHOLE:
                box->addEntryByStringID(GetHashValue32("kT_CMNOff"), 0);
                box->addEntryByAsciiString("3000", 3000);
                box->addEntryByAsciiString("5000", 5000);
                box->addEntryByAsciiString("10000", 10000);
                box->addEntryByAsciiString("15000", 15000);
                box->getEntryByData(getBEData(player, mpGameEventMapping[row]), &index);
                box->setCurrentEntryByIndex(index);
                break;
            }
        }
    }
    cUIThing* onlineGroup = findWidget(this, "ongroup");
    if (onlineGroup != 0) {
        if (isOnlinePath()) {
            onlineGroup->setVisible(1);
            cUIThing* continue2 = findWidget(this, "x_continue2");
            if (continue2 != 0) {
                continue2->setVisible(0);
            }
            cUIThing* player2 = findWidget(this, "nml_player2");
            if (player2 != 0) {
                player2->setVisible(0);
            }
        } else {
            onlineGroup->setVisible(0);
        }
    }
    if (isOnlinePath()) {
        cUIThing* offlineGroup = findWidget(this, "fegroup");
        if (offlineGroup != 0) {
            offlineGroup->setVisible(0);
        }
        cUIThing* player2 = findWidget(this, "x nml_player2");
        if (player2 != 0) {
            player2->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onGainTransition__22cFEStateBraggingRightsb);
#ifdef SKIP_ASM
bool cFEStateBraggingRights::onGainTransition(bool)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onRender2D__22cFEStateBraggingRights);
#ifdef SKIP_ASM
void cFEStateBraggingRights::onRender2D()
{
    cUIState::onRender2D();
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onUpdate__22cFEStateBraggingRights);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3). Two members of mMenuCtrl[i]. Written as member paths g++
// keeps the array's address in a register, which retail doesn't.
#if RETAIL_VTABLES
static inline int wordAt6F8(char* p) { return *(int*)(p + 0x6F8); }
static inline int isConfirmed(cFEStateBraggingRights* state, int i) { return wordAt6F8((char*)state + i * 0x34); }
static inline cUIMenu* panelMenu(cFEStateBraggingRights* state, int i)
{
    return *(cUIMenu**)((char*)state + i * 0x34 + 0x6D0);
}
#else
static inline int isConfirmed(cFEStateBraggingRights* state, int i) { return state->mMenuCtrl[i].mbConfirmed; }
static inline cUIMenu* panelMenu(cFEStateBraggingRights* state, int i) { return state->mMenuCtrl[i].mpPlayerMenu; }
#endif /* RETAIL_VTABLES */

// Each player's pad drives its own panel; the previous button takes a confirmed panel back.
void cFEStateBraggingRights::onUpdate()
{
    int numPanels = isOnlinePath() ? 1 : 2;
    int i;
    cUIInput* input = (cUIInput*)mpEngine->mpInput;
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    for (i = 0; i < numPanels; i++) {
        int panel;
        char pad;
        if (isOnlinePath()) {
            pad = player->getPlayerCtrlID(0);
            panel = 0;
        } else {
            pad = player->getPlayerCtrlID(i);
            panel = i;
        }
        input->setPadNum((unsigned char)pad);
        if (input->keyPressed() != 0 && isConfirmed(this, panel) == 0) {
            mMenuCtrl[panel].mpPlayerMenu->onInput(input);
        } else {
            if (input->isPrevious() != 0 && isConfirmed(this, panel) != 0) {
                char label[5] = "11";           // "21" for the second panel
                mMenuCtrl[panel].setConfirmed(0);
                mMenuCtrl[panel].setEnableItem(mpScreen);
                if (panel != 0) {
                    label[0] = '2';
                }
                panelMenu(this, panel)->setSelectedByIndex(0);
                int frame = mpScreen->getFrameByLabel(GetHashValue32(label));
                if (frame != cUIScreen::kNoFrame) {
                    mpScreen->playFrame(frame, 1);
                }
                if (isOnlinePath()) {
                    cSetupMan::mSetupMan->unlockBragging();
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onGainFocus__22cFEStateBraggingRightsP8cUIState);
#ifdef SKIP_ASM
// mbConfirmed of the first panel, read again: the plain member lets g++ reuse the first test's load.
static inline int isFirstConfirmed(cFEStateBraggingRights* state)
{
    return state->mMenuCtrl[0].mbConfirmed;
}

void cFEStateBraggingRights::onGainFocus(cUIState* pPrevState)
{
    if (isOnlinePath()) {
        cFEStateNet::onGainFocus(pPrevState);
        return;
    }
    cUIState::onGainFocus(pPrevState);
    if (mMenuCtrl[0].mbConfirmed != 0 && mMenuCtrl[1].mbConfirmed == 0) {
        int frame = mpScreen->getFrameByLabel(GetHashValue32("wait 1"));
        if (frame != cUIScreen::kNoFrame) {
            mpScreen->playFrame(frame, 1);
        }
    } else if (isFirstConfirmed(this) == 0 && mMenuCtrl[1].mbConfirmed != 0) {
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
static inline int isNamed(int id, char* name)
{
    return id == GetHashValue32(name);
}

// The list boxes are named by panel and row: "11" to "18", "21" to "28".
void cFEStateBraggingRights::onWidgetCreate(cUIThing* pWidget)
{
    if (isNamed(pWidget->mHashName, "1Menu")) {
        mMenuCtrl[0].mpPlayerMenu = 0;
        pWidget->setFocus(1);
        mMenuCtrl[0].mpPlayerMenu = static_cast<cUIMenu*>(pWidget);
        pWidget->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
        static_cast<cUIMenu*>(pWidget)->mAttrMenu.mCreateThread = 1;
    } else if (isNamed(pWidget->mHashName, "2Menu")) {
        mMenuCtrl[1].mpPlayerMenu = 0;
        pWidget->setFocus(1);
        mMenuCtrl[1].mpPlayerMenu = static_cast<cUIMenu*>(pWidget);
        pWidget->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
        static_cast<cUIMenu*>(pWidget)->mAttrMenu.mCreateThread = 1;
    } else if (isNamed(pWidget->mHashName, "Player1 title") || isNamed(pWidget->mHashName, "Player1 name")) {
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        cBECharacterInterface* character = (cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character);
        ((cUIText*)pWidget)->setAsciiString(character->getShortName(player->getHumanRider(false)));
    } else if (isNamed(pWidget->mHashName, "Player2 title") || isNamed(pWidget->mHashName, "Player2 name")) {
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        cBECharacterInterface* character = (cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character);
        ((cUIText*)pWidget)->setAsciiString(character->getShortName(player->getHumanRider(true)));
    } else if (isNamed(pWidget->mHashName, "player1 info")) {
        mMenuCtrl[0].mpGroup = (cUIGroup*)pWidget;
    } else if (isNamed(pWidget->mHashName, "player2 info")) {
        mMenuCtrl[1].mpGroup = (cUIGroup*)pWidget;
    } else {
        char name[3];
        name[2] = 0;
        for (int i = 0; i < 2; i++) {
            cUIListBox** boxes = mMenuCtrl[i].mpListBox;
            for (int j = 0; j < cBraggingRightsMenu::kNumItems; j++) {
                name[0] = '1' + i;
                name[1] = '1' + j;
                if (pWidget->mHashName == GetHashValue32(name)) {
                    boxes[j] = (cUIListBox*)pWidget;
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
// Found by peak3project (github.com/peak3project/ssx3).
void cFEStateBraggingRights::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    int panel;
    switch (msg) {
    case kONNEXT: {
        int i = 0;
        do {
            if (mMenuCtrl[i].findListBoxP((cUIListBox*)pWidget) != cBraggingRightsMenu::kNotFound) {
                if (isOnlinePath() && i == 0) {
                    cSetupMan::mSetupMan->lockBragging();
                }
                mMenuCtrl[i].setConfirmed(1);
                updateConfirmedState();
                break;
            }
            i++;
        } while (i < 2);
        if (isOnlinePath()) {
            break;
        }
        if (mMenuCtrl[0].mbConfirmed == 0) {
            break;
        }
        if (mMenuCtrl[1].mbConfirmed == 0) {
            break;
        }
        cUIState* nextState = mpEngine->mpCustom->getNextState(this, pWidget->mMiscData);
        if (nextState != 0) {
            mpEngine->mStateStack.push(nextState);
        }
        break;
    }
    case kONPREV:
        if (isOnlinePath()) {
            cScreenPopup* popup = createPopup();
            cPopupInfo* info = &popup->info;
            popup->info.meType = ePopupType_2Option;
            popup->info.mtMessage.setID(GetHashValue32("kT_POPUPCMNCancelChallenge"));
            info->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
            info->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
            popup->info.miMiscData = kCancelChallengePopup;
            popup->info.miDefaultOption = 1;
            showPopup(popup);
        } else {
            cUIState* nextState = mpEngine->mpCustom->getPrevState(this, pWidget->mMiscData);
            PC_HOOK(track_packs_back, this, (void**)&nextState);    // PC: back to Track Packs (pc/fe/trackpacks.cpp)
            if (nextState != 0) {
                mpEngine->mStateStack.push(nextState);
            }
            MEM_fill(&cBERules_mRules, 0, sizeof(cBERules_mRules));
        }
        break;
    case kONGAINFOCUS:
    case kONLOSEFOCUS:
        panel = pWidget->mMiscData;
        mMenuCtrl[panel].setMenuItemColor();
        break;
    case kONOPTION:
        if (isOnlinePath()) {
            cFEStateNet::onWidgetEvent(pWidget, msg);
        }
        break;
    case kONCHANGE:
        if (isOnlinePath()) {
            cSetupMan* setupMan = cSetupMan::mSetupMan;
            int slot = mMenuCtrl[0].findListBoxP((cUIListBox*)pWidget);
            setupMan->sendBraggingRule(slot, ((cUIListBox*)pWidget)->getCurrentEntryData());
        } else {
            panel = pWidget->mMiscData;
            int slot = mMenuCtrl[panel].findListBoxP((cUIListBox*)pWidget);
            int rule = mpGameEventMapping[slot];
            if (rule != kNoRule) {
                updateBE(panel, rule, ((cUIListBox*)pWidget)->getCurrentEntryData());
            }
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", fillHelpPopup__22cFEStateBraggingRightsP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
void cFEStateBraggingRights::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(4);
    popup->muiScreenName = GetHashValue32("kT_HELP65BraggingRights");
    popup->setDescription(0, GetHashValue32("kT_HELP65BraggingRightsMessage"));
    popup->setDescription(1, GetHashValue32("kT_HELP65BraggingRightsMessage2"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnToggleHighlight"), kHelpObject_LeftRight);
    popup->setOption(1, GetHashValue32("kT_HELPCmnChangeHighlight"), kHelpObject_UpDown);
    popup->setOption(2, GetHashValue32("kT_HELP65Confirm"), kHelpObject_Cross);
    popup->setOption(3, GetHashValue32("kT_HELP65Cancel"), kHelpObject_Triangle);
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onWidgetMenu__22cFEStateBraggingRightsP7cUIMenuUiUi);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
int cFEStateBraggingRights::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
{
    int isFirst = 0;
    cBraggingRightsMenu* panel;
    cBraggingRightsMenu* first = &mMenuCtrl[0];
    if (first->mpPlayerMenu == pMenu) {
        panel = first;
        isFirst = 1;
    } else {
        panel = &mMenuCtrl[1];
        if (panel->mpPlayerMenu != pMenu) {
            panel = 0;
        }
    }
    switch (key) {
    case cUIMenu::kONOPTION:
    case cUIMenu::kONMISC:
        return cUIMenu::kREPLY_PLAYEVENT;
    case cUIMenu::kSCROLLCHANGE:
        if (isOnlinePath() && isFirst) {
            cSetupMan::mSetupMan->sendBraggingSelection(pMenu->mScrollItemCurrent);
        }
        panel->setMenuItemColor();
        return cUIMenu::kREPLY_DEFAULT;
    case cUIMenu::kONNEXT:
        if (mMenuCtrl[0].mbConfirmed == 0 || mMenuCtrl[1].mbConfirmed == 0) {
            return 1;
        }
        return cUIMenu::kREPLY_DEFAULT;
    case cUIMenu::kONPREVIOUS:
        if (isOnlinePath()) {
            return 0;
        }
        break;
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", updateBE__22cFEStateBraggingRightsiii);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
static inline int otherPlayer(int player)
{
    return player == 0;
}

// What a player gives goes into the opponent's record, what they take on into their own.
void cFEStateBraggingRights::updateBE(int player, int rule, int value)
{
    switch (rule) {
    case kBRAGRIGHTS_GIVEHEADSTART:
        cBERules_mRules.Bragging[otherPlayer(player)].HeadStartSecs = value;
        break;
    case kBRAGRIGHTS_GIVEFULLBOOST:
        cBERules_mRules.Bragging[otherPlayer(player)].StartFullBoost = value;
        break;
    case kBRAGRIGHTS_GIVEFASTRECOVERY:
        cBERules_mRules.Bragging[otherPlayer(player)].FastRecovery = value;
        break;
    case kBRAGRIGHTS_TAKENOUBER:
        cBERules_mRules.Bragging[player].NoUberTricks = value;
        break;
    case kBRAGRIGHTS_TAKELEAKYAD:
        cBERules_mRules.Bragging[player].LooseAdrenalin = value;
        break;
    case kBRAGRIGHTS_TAKELV1CHAR:
        cBERules_mRules.Bragging[player].Level1Character = value;
        break;
    case kBRAGRIGHTS_TAKEHALFPOINTS:
        cBERules_mRules.Bragging[player].HalfPoints = value;
        break;
    case kBRAGRIGHTS_STARTINHOLE:
        cBERules_mRules.Bragging[otherPlayer(player)].StartingPoints = value;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", getBEData__22cFEStateBraggingRightsii);
#ifdef SKIP_ASM
int cFEStateBraggingRights::getBEData(int player, int rule)
{
    switch (rule) {
    case kBRAGRIGHTS_GIVEHEADSTART:
        return cBERules_mRules.Bragging[otherPlayer(player)].HeadStartSecs;
    case kBRAGRIGHTS_GIVEFULLBOOST:
        return cBERules_mRules.Bragging[otherPlayer(player)].StartFullBoost;
    case kBRAGRIGHTS_GIVEFASTRECOVERY:
        return cBERules_mRules.Bragging[otherPlayer(player)].FastRecovery;
    case kBRAGRIGHTS_TAKENOUBER:
        return cBERules_mRules.Bragging[player].NoUberTricks;
    case kBRAGRIGHTS_TAKELEAKYAD:
        return cBERules_mRules.Bragging[player].LooseAdrenalin;
    case kBRAGRIGHTS_TAKELV1CHAR:
        return cBERules_mRules.Bragging[player].Level1Character;
    case kBRAGRIGHTS_TAKEHALFPOINTS:
        return cBERules_mRules.Bragging[player].HalfPoints;
    case kBRAGRIGHTS_STARTINHOLE:
        return cBERules_mRules.Bragging[otherPlayer(player)].StartingPoints;
    default:
        return -1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", updateConfirmedState__22cFEStateBraggingRights);
#ifdef SKIP_ASM
void cFEStateBraggingRights::updateConfirmedState()
{
    if (mMenuCtrl[0].mbConfirmed != 0 && mMenuCtrl[1].mbConfirmed == 0) {
        int frame = mpScreen->getFrameByLabel(GetHashValue32("wait 1"));
        if (frame != cUIScreen::kNoFrame) {
            mpScreen->playFrame(frame, 1);
        }
    } else if (isFirstConfirmed(this) == 0 && mMenuCtrl[1].mbConfirmed != 0) {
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
int cFEStateBraggingRights::handleEvent(int eventType, void* eventData)
{
    if (isOnlinePath()) {
        return cFEStateNet::handleEvent(eventType, eventData);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onPopupEvent__22cFEStateBraggingRightsP8cUIStateUi);
#ifdef SKIP_ASM
void cFEStateBraggingRights::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    if (isOnlinePath()) {
        if (pPopup->miMiscData == kCancelChallengePopup) {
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
// Found by peak3project (github.com/peak3project/ssx3).
// The setup events say what the opponent, or this player, did on a panel (cSetupMan); the opponent's have no other
// way to the screen.
int cFEStateBraggingRights::onNetEvent(int eventType, void* eventData)
{
    online::SetupRuleEvent* event = (online::SetupRuleEvent*)eventData;     // the others begin like it
    switch (eventType) {
    case kNetEvent_SetupRow:
        mMenuCtrl[event->mFlag].mpPlayerMenu->setSelectedByIndex(((online::SetupRowEvent*)eventData)->mRow);
        break;
    case kNetEvent_SetupRule: {
        unsigned char index;
        cUIListBox** boxes = mMenuCtrl[event->mFlag].mpListBox;
        cUIListBox* box = boxes[event->mRuleSlot];
        if (!box->getEntryByData(event->mRuleValue, &index)) {
            break;
        }
        box->setCurrentEntryByIndex(index);
        int slot = mMenuCtrl[event->mFlag].findListBoxP(box);
        int rule = mpGameEventMapping[slot];
        if (rule == kNoRule) {
            break;
        }
        int panel = event->mFlag;
        updateBE(panel, rule, box->getCurrentEntryData());
        break;
    }
    case kNetEvent_SetupLock:
        mMenuCtrl[event->mFlag].setConfirmed(1);
        updateConfirmedState();
        break;
    case kNetEvent_ChallengeAborted:
    case 241:
    case kNetEvent_OpponentCancelledSetup:
    case 250:
    case kNetEvent_ChallengeTimeout:
    case kNetEvent_ConnectionLost:
        showChallengeLostPopup(eventType);
        break;
    case kNetEvent_ChallengeCancelled:
        if (LobbyMan_mLobbyMan->getRoomName()) {
            pushState(new ("cFEStateChatRoom", 0, 0) cFEStateChatRoom(mpEngine));
        } else {
            pushState(new ("cFEStateOnlineMainMenu", 0, 0) cFEStateOnlineMainMenu(mpEngine));
        }
        break;
    case kNetEvent_SetupUnlock: {
        mMenuCtrl[event->mFlag].setConfirmed(0);
        mMenuCtrl[event->mFlag].setEnableItem(mpScreen);
        mMenuCtrl[event->mFlag].mpPlayerMenu->setSelectedByIndex(0);
        int frame = event->mFlag == 0 ? mpScreen->getFrameByLabel(GetHashValue32("11"))
                                      : mpScreen->getFrameByLabel(GetHashValue32("21"));
        if (frame == cUIScreen::kNoFrame) {
            break;
        }
        mpScreen->playFrame(frame, 1);
        break;
    }
    default:
        return cFEStateNet::onNetEvent(eventType, eventData);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", onCancelChallengePopupEvent__22cFEStateBraggingRightsP8cUIStatei);
#ifdef SKIP_ASM
void cFEStateBraggingRights::onCancelChallengePopupEvent(cUIState* popup, int event)
{
    if (event == kONSCREENPOPUPOPTION0) {
        if (cSetupMan::mSetupMan != 0) {
            cSetupMan::mSetupMan->cancelSetup(kNetEvent_CancelledSetup);
        }
        func_001A94D8(this);                // does nothing
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateruleselect", DisableTextWidget);
#ifdef SKIP_ASM
// Greys a widget: static, and at most half opaque.
extern "C" void DisableTextWidget(cUIThing* widget)
{
    widget->setStatic(1);
    tARGB colour = widget->mColour;
    if (colour.A > 0.5f) {
        colour.A = 0.5f;
        widget->setColour(colour);
    }
}
#endif
