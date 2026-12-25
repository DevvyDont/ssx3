#include "common.h"
#include "fe/fepopupconfirm.h"
#include "fe/festateprofile.h"
#include "util/locale.h"
#include "sound/ssxaudio.h"
#include "fe/keyboardpopup.h"
#include "fe/festatecharselect.h"
#include "ui/uistate.h"
#include "ui/uithing.h"
#include "ui/uiengine.h"
#include "ui/uitext.h"
#include "fe/festatelodgeriderdetail.h"
#include "fe/festatelodge.h"
#include "fe/festatebuyattrib.h"
#include "main/ssxapp.h"
#include "fe/fecustom.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "be/beintstat.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "libc.h"
#include "sound/audiointerface.h"
#include "placementnew.h"
#include "be/beintecon.h"
#include "fe/uistatebuypopup.h"
#include "ui/uimenu.h"
#include "ui/uiinput.h"
#include "fe/festatecareerstats.h"
#include "be/beintscore.h"
#include "be/belibrary.h"
#include "fe/festatecharequip.h"
#include "fe/festaterewards.h"
#include "fe/ovstatemap.h"

//100%
INCLUDE_ASM("fe/festatebuyattrib", __17cFEStateBuyAttribP9cUIEngine);
#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int c, int n);


/**
 * Constructs the lodge attribute-buying state: base cUIState, cFEStateBuyAttrib_vtbl, state id 41, and a copy of the
 * rider's seven attribute values.
 *
 * Runs the cUIState constructor cUIState_cUIState() on @p engine, stores mHashName 41 and the vtable, sets mUserNum (+0x44) to
 * 0 and mCtrlBits (+0x15) to rider slot 0's controller mask (cFECustom::getPlayerCtrlMask()), and clears the 0x1C bytes at +0x84. For
 * each of the seven attributes listed in cFEStateBuyAttrib::attributeOrder it stores
 * cBEStatInterface::getStatFromProfile() (player interface, rider 0) at +0x4C[i]
 * and that value / 5 (the level) at +0x68[i]. cFECustom_getNextState() creates it.
 *
 * @param engine  the UI engine
 */
cFEStateBuyAttrib::cFEStateBuyAttrib(cUIEngine* engine) : cFEState(engine)
{
    mHashName = 41;
    mUserNum = 0;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(0);
    cBEStatInterface* iface = (cBEStatInterface*)cBE::getBE()->getInterface(3);
    MEM_fill(&mPotentialExperience[0], 0, 0x1C);
    for (int i = 0; i < 7; i++) {
        mExperience[i] = iface->getStatFromProfile(0, cFEStateBuyAttrib::attributeOrder[i]);
        mExperienceLevel[i] = (signed char)(iface->getStatFromProfile(0, cFEStateBuyAttrib::attributeOrder[i]) / 5);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebuyattrib", onCreateScreen__17cFEStateBuyAttrib);
#ifdef SKIP_ASM
extern "C" void updateTotalCost__17cFEStateBuyAttrib(cFEStateBuyAttrib* self);
extern "C" void updateLevels__17cFEStateBuyAttrib(cFEStateBuyAttrib* self);
extern "C" void updateCostPerLevel__17cFEStateBuyAttrib(cFEStateBuyAttrib* self);
extern "C" void updateExperienceDisplay__17cFEStateBuyAttrib(cFEStateBuyAttrib* self);
extern "C" void updateBank__17cFEStateBuyAttrib(cFEStateBuyAttrib* self);

/**
 * Opens the buy-attributes screen ("33buyattribs") and fills in its cost, level, bar and bank displays.
 *
 * Keeps the screen at 0x48 (On Tour mpScreen) and plays frame 0, sets the bank (0xA4, mBank) to the money of
 * user 0's character from the economy interface (11), clears the total cost (0xA0) and the prompt flag
 * (0xA8), runs the five update functions and switches the audio's front-end sound-bank mode to 3
 * (cSSXAudio::SetFrontEndMusicMode on gSSXAudio).
 */
void cFEStateBuyAttrib::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("33buyattribs"), 0);
    mpAttribScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cBEEconInterface* iface = (cBEEconInterface*)cBE::getBE()->getInterface(11);
    mBank = iface->getMoney(0, cBELibrary_getCharacterID(0));
    mBuyPrompt = 0;
    mTotalCost = 0;
    updateTotalCost();
    updateLevels();
    updateCostPerLevel();
    updateExperienceDisplay();
    updateBank();
    cAudioInterface::bxAudio()->SetFrontEndMusicMode(3);
}
#endif

//100%
INCLUDE_ASM("fe/festatebuyattrib", onWidgetCreate__17cFEStateBuyAttribP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;

static inline int IsHash_4910(int id, char* s) { return id == GetHashValue32(s); }

/**
 * Sets up the buy-attributes screen's widgets as they are created, matched by their hashed names.
 *
 * "BuyAttributesPrompt" gets the text kT_OVRCMNBuyAttributesColon, "AttribMenu" is kept at 0xAC (On Tour
 * pAttribMenu), and "Buy_yes" and "Buy_no" get misc data 0 and 1.
 *
 * @param widget  the widget just created (its hash name is at +0x38)
 */
void cFEStateBuyAttrib::onWidgetCreate(cUIThing* widget)
{
    if (IsHash_4910(widget->mHashName, "BuyAttributesPrompt")) {
        ((cUIText*)widget)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNBuyAttributesColon"));
    } else if (IsHash_4910(widget->mHashName, "AttribMenu")) {
        pAttribMenu = (cUIMenu*)widget;
    } else if (IsHash_4910(widget->mHashName, "Buy_yes")) {
        widget->mMiscData = 0;
    } else if (IsHash_4910(widget->mHashName, "Buy_no")) {
        widget->mMiscData = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebuyattrib", onGainTransition__17cFEStateBuyAttribb);
#ifdef SKIP_ASM
/**
 * Refreshes the experience display when the buy-attribute state's gain transition starts.
 *
 * Calls cFEStateBuyAttrib::updateExperienceDisplay() only when @p on is nonzero, and returns 0 like the base
 * cUIState::onGainTransition().
 *
 * @param on  the state's first-time flag as passed by the state stack; nonzero on the transition's first call
 * @return always 0
 */
bool cFEStateBuyAttrib::onGainTransition(bool on)
{
    if (on != 0) {
        updateExperienceDisplay();
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatebuyattrib", onGainFocus__17cFEStateBuyAttribP8cUIState);
#ifdef SKIP_ASM
/**
 * Gives the buy-attribute state focus, then focuses its "AttribMenu" widget.
 *
 * Runs the base cFEState::onGainFocus() and calls setFocus(1) (vtable slot 7) on the widget that
 * cFEStateBuyAttrib::onWidgetCreate() stored at 0xAC, without a null check.
 *
 * @param pPrevState  the state that had focus before, passed on to cFEState::onGainFocus()
 */
void cFEStateBuyAttrib::onGainFocus(cUIState* pPrevState)
{
    cFEState::onGainFocus(pPrevState);
    cUIMenu* obj = pAttribMenu;
    obj->setFocus(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatebuyattrib", onWidgetMenu__17cFEStateBuyAttribP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Answers the attribute menu's events: 0x100 for the option and misc buttons (8 and 9), 0x101 for the rest.
 *
 * cUIMenu::onInput() sends 6 for the next button, 7 for previous, 8 for option and 9 for misc. Bit 0x100 plays
 * the selected item's feedback frame and bit 0 also plays its mSound[1], so a 0x100 answer leaves the button
 * silent.
 *
 * @param pMenu  the menu that sent the event (unused; On Tour pMenu)
 * @param key  the menu event
 * @return 0x100 for events 8 and 9, otherwise 0x101
 */
// Key filter: keys 8 and 9 return 0x100, every other key 0x101.
int cFEStateBuyAttrib::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
{
    int result = 257;
    if (key < 10) {
        if (key < 8) {
            result = 257;
        } else {
            return 0x100;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/festatebuyattrib", onPopupEvent__17cFEStateBuyAttribP8cUIStateUi);
#ifdef SKIP_ASM
extern "C" void buyExperience__17cFEStateBuyAttrib(cFEStateBuyAttrib* self);

/**
 * Buys the chosen attribute points when the buy popup closes with a yes.
 *
 * On kONPOPUPDESTROY (a popup was popped) with the popup's result word (+0x6C) set, calls
 * cFEStateBuyAttrib::buyExperience() (On Tour buyExperience), which pays the total cost and records the points with the
 * economy interface.
 *
 * @param sender  the popup that closed (the cUIStateBuyPopup)
 * @param msg  the popup event (0x15 opened, 0x16 closed)
 */
void cFEStateBuyAttrib::onPopupEvent(cUIState* sender, unsigned int msg)
{
    if (msg == cUIState::kONPOPUPDESTROY) {
        if (((cUIStateBuyPopup*)sender)->mbAccept != 0) {
            buyExperience();
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebuyattrib", onWidgetEvent__17cFEStateBuyAttribP8cUIThingUi);
#ifdef SKIP_ASM
struct cUIScreen;


/**
 * Handles accept and back on the buy-attributes screen: opens the buy popup, closes the prompt, or leaves.
 *
 * kONNEXT (accept): when the bank (0xA4) covers a positive total cost (0xA0), pushes a 0x70-byte "UITRICKBUY"
 * cUIStateBuyPopup (cUIStateBuyPopup::cUIStateBuyPopup, given the cost and bank by cUIStateBuyPopup::initBuyAttributes) as a popup; otherwise plays UI
 * sound 4 through the engine's sound interface (+0x14).
 *
 * kONPREV (back): with the prompt flag (0xA8) set, clears it, hides "PopupGroup" and refocuses the attribute
 * menu; otherwise asks the engine's custom interface (getPrevState, vtable slot 5) for a state with the
 * widget's misc data and, when it gives one, plays "TransitionOut" and pushes it.
 *
 * @param obj  the widget that sent the event; nothing happens when null
 * @param msg  the widget event (5 accept, 6 back)
 */
void cFEStateBuyAttrib::onWidgetEvent(cUIThing* obj, unsigned int msg)
{
    if (obj == 0)
        return;
    switch (msg) {
    case cUIState::kONNEXT:
        if (mBank >= mTotalCost && mTotalCost > 0) {
            cUIStateBuyPopup* pPopup = new ("UITRICKBUY", 0x100, 0) cUIStateBuyPopup(mpEngine, this, mUserNum);
            pPopup->initBuyAttributes(0, mTotalCost, mBank);
            mpEngine->mStateStack.pushPopup((cUIState*)pPopup);
        } else {
            cUISoundInterface* sound = mpEngine->mpSound;
            if (sound == 0)
                sound = &gUISoundNull;
            if (sound != 0)
                sound->playSound(4);
        }
        break;
    case cUIState::kONPREV:
        if (mBuyPrompt != 0) {
            mBuyPrompt = 0;
            hideObjSafe("PopupGroup");
            cUIMenu* attribMenu = pAttribMenu;
            attribMenu->setFocus(1);
        } else {
            cUICustomInterface* mgr = mpEngine->mpCustom;
            void* nextState = mgr->getPrevState((cUIState*)this, obj->mMiscData);
            if (nextState != 0) {
                int frame = mpAttribScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
                if (frame != cUIScreen::kNoFrame)
                    mpAttribScreen->playFrame(frame, 1);
                mpEngine->mStateStack.push((cUIState*)nextState);
            }
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebuyattrib", onInputAlways__17cFEStateBuyAttribP8cUIInput);
#ifdef SKIP_ASM
static inline void defaultMsg_4C30(cFEStateBuyAttrib* s, int msg)
{
    cUISoundInterface* p = s->mpEngine->mpSound;
    if (p == 0)
        p = &gUISoundNull;
    if (p != 0)
        p->playSound(msg);
}

static inline void playFrame_4C30(cFEStateBuyAttrib* s, char* name)
{
    unsigned short frame = s->mpAttribScreen->getFrameByLabel(GetHashValue32(name));
    if (frame != cUIScreen::kNoFrame)
        s->mpAttribScreen->playFrame(frame, 1);
    defaultMsg_4C30(s, 1);
}

/**
 * Adds or takes back a point of the selected attribute with right and left and updates the total cost.
 *
 * Works on the row selected in "AttribMenu". Left (input slot 19) takes back one of the points bought this
 * visit (0x84); right (slot 20) adds one while the level (0x68) is below 11, the bank covers the new total
 * and the points stay below (level + 1) * 5. A point costs cBEEconInterface::getAttribCost(level - 1). A change plays "hl left"
 * or "hl right" with UI sound 1; nothing to take back, level 11 or too little money plays sound 4, while a
 * point at the level boundary is refused silently. Either key refreshes the bars. Nothing happens while the
 * prompt flag (0xA8) is set.
 *
 * @param w  the controller input (cUIInput)
 */
void cFEStateBuyAttrib::onInputAlways(cUIInput* w)
{
    int changed = 0;
    cUIState::onInputAlways(w);
    cBEEconInterface* iface = (cBEEconInterface*)cBE::getBE()->getInterface(11);
    unsigned char idx = ((cUIMenu*)mpAttribScreen->getObjectByHashName(
            GetHashValue32("AttribMenu")))->mScrollItemCurrent;
    if (mBuyPrompt == 0) {
        if (w->isLeft() != 0) {
            int* bought = mPotentialExperience;
            int* cnt = &bought[idx];
            changed = 1;
            if (*cnt > 0) {
                (*cnt)--;
                mTotalCost -= iface->getAttribCost(mExperienceLevel[idx] - 1);
                updateTotalCost();
                playFrame_4C30((this), "hl left");
            } else {
                defaultMsg_4C30((this), 4);
            }
        } else {
            if (w->isRight() != 0) {
                int* level = mExperienceLevel;
                int* lvl = &level[idx];
                changed = 1;
                int total = iface->getAttribCost(*lvl - 1) + mTotalCost;
                if (*lvl < 11 && total <= mBank) {
                    int* bought = mPotentialExperience;
                    int* cnt = &bought[idx];
                    if (mExperience[idx] + *cnt < (*lvl + 1) * 5) {
                        (*cnt)++;
                        mTotalCost += iface->getAttribCost(*lvl - 1);
                        updateTotalCost();
                        playFrame_4C30((this), "hl right");
                    }
                } else {
                    defaultMsg_4C30((this), 4);
                }
            }
        }
    }
    if (changed) {
        updateExperienceDisplay();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebuyattrib", updateLevels__17cFEStateBuyAttrib);
#ifdef SKIP_ASM
struct cUIText;


/**
 * Shows each of the seven attributes' level as "level.fraction" in its "lvl%d" text.
 *
 * The level is the attribute's points (0x4C) / 5 and raises the stored level (0x68) when higher; the text is
 * "%d.%d" of the level and the leftover points times 2 (each point is 0.2 of a level).
 *
 */
void cFEStateBuyAttrib::updateLevels()
{
    cFEStateBuyAttrib* self = this;
    char name[0x20];
    char text[0x10];
    int i;
    for (i = 0; i < 7; i++) {
        int lvl = self->mExperience[i] / 5;
        if (self->mExperienceLevel[i] < lvl)
            self->mExperienceLevel[i] = lvl;
        int rem = self->mExperience[i] - lvl * 5;
        sprintf(name, "lvl%d", i);
        cUIText* levelText = (cUIText*)self->mpAttribScreen->getObjectByHashName(GetHashValue32(name));
        if (levelText != 0) {
            sprintf(text, "%d.%d", lvl, rem * 2);
            levelText->setAsciiString(text);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebuyattrib", updateCostPerLevel__17cFEStateBuyAttrib);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Shows the price of one more point for each of the seven attributes in its "cost%d" text.
 *
 * The price is cBEEconInterface::getAttribCost(level - 1) for the attribute's level (0x68), formatted by getDollarString(); at
 * level 11 or more the text is hidden instead (setVisible(0), vtable slot 9).
 */
void cFEStateBuyAttrib::updateCostPerLevel()
{
    char buf[32];
    int i;
    int* levels = (int*)&mExperienceLevel;
    cBEEconInterface* iface = (cBEEconInterface*)cBE::getBE()->getInterface(11);
    for (i = 0; i < 7; i++, levels++) {
        sprintf(buf, "cost%d", i);
        cUIText* text = (cUIText*)mpAttribScreen->getObjectByHashName(GetHashValue32(buf));
        if (text != 0) {
            text->setAsciiString(getDollarString(iface->getAttribCost(*levels - 1)));
            if (*levels >= 11) {
                text->setVisible(0);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebuyattrib", updateExperienceDisplay__17cFEStateBuyAttrib);
#ifdef SKIP_ASM
/**
 * Sizes the seven attributes' bars: "Vector%d" for the points owned and "under%d" for owned plus bought.
 *
 * Each bar is set (setSize, vtable slot 21) to 37/11 pixels per point and 12 high, so 55 points fill 185
 * pixels, then shown (setVisible(1)).
 *
 */
void cFEStateBuyAttrib::updateExperienceDisplay()
{
    cFEStateBuyAttrib* self = this;
    char name[0x20];
    int i;
    for (i = 0; i < 7; i++) {
        sprintf(name, "Vector%d", i);
        cUIThing* bar = (cUIThing*)((char*)self->mpAttribScreen->getObjectByHashName(GetHashValue32(name)));
        if (((char*)bar) != 0) {
            t3Vector barSize;
            barSize.y = 12.0f;
            barSize.x = (float)self->mExperience[i] * 3.3636363f;
            barSize.z = 0.0f;
            bar->setSize(barSize);
            bar->setVisible(1);
        }
        sprintf(name, "under%d", i);
        bar = (cUIThing*)((char*)self->mpAttribScreen->getObjectByHashName(GetHashValue32(name)));
        if (((char*)bar) != 0) {
            t3Vector barSize;
            barSize.x = (float)(self->mPotentialExperience[i] + self->mExperience[i]) * 3.3636363f;
            barSize.y = 12.0f;
            barSize.z = 0.0f;
            bar->setSize(barSize);
            bar->setVisible(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebuyattrib", updateTotalCost__17cFEStateBuyAttrib);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Shows the total cost of the chosen points (0xA0) as dollars in the "AttributeCost" text, if it exists.
 */
void cFEStateBuyAttrib::updateTotalCost()
{
    cUIText* text = (cUIText*)mpAttribScreen->getObjectByHashName(GetHashValue32("AttributeCost"));
    if (text != 0) {
        text->setAsciiString(getDollarString(mTotalCost));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebuyattrib", updateBank__17cFEStateBuyAttrib);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Shows the bank (0xA4) as dollars in the "CurrentMoney" text, if it exists.
 */
void cFEStateBuyAttrib::updateBank()
{
    cUIText* text = (cUIText*)mpAttribScreen->getObjectByHashName(GetHashValue32("CurrentMoney"));
    if (text != 0) {
        text->setAsciiString(getDollarString(mBank));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebuyattrib", buyExperience__17cFEStateBuyAttrib);
#ifdef SKIP_ASM
/**
 * Buys the attribute points the player has added: pays for them, records them with the economy and resets the counters.
 *
 * Takes the total cost (+0xA0) from the bank (+0xA4) and zeroes it (cFEStateBuyAttrib::updateTotalCost), clears the
 * prompt flag (+0xA8), hides "PopupGroup" and focuses the attribute menu (+0xAC, vtable entry 7 with 1). For each of
 * the seven attributes it calls cBEEconInterface::buyAttribute(BE interface 11, 0, character,
 * cFEStateBuyAttrib::attributeOrder[i]) once per point bought (+0x84), then calls that interface's vtable entry 1;
 * adds the bought points to the experience (+0x4C) and zeroes them, and refreshes the levels, cost per level,
 * experience display and bank. cFEStateBuyAttrib::onPopupEvent calls it
 * when the confirm popup closes with a yes.
 *
 */
void cFEStateBuyAttrib::buyExperience()
{
    cFEStateBuyAttrib* self = this;
    self->mBank -= self->mTotalCost;
    self->mTotalCost = 0;
    self->updateTotalCost();
    self->mBuyPrompt = 0;
    self->hideObjSafe("PopupGroup");
    cUIMenu* attribMenu = (self->pAttribMenu);
    attribMenu->setFocus(1);
    cBEEconInterface* iface = (cBEEconInterface*)cBE::getBE()->getInterface(11);
    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < self->mPotentialExperience[i]; j++) {
            iface->buyAttribute(0, cBELibrary_getCharacterID(0), cFEStateBuyAttrib::attributeOrder[i]);
        }
    }
    iface->submit();
    int* max = self->mExperience;
    int* added = self->mPotentialExperience;
    for (int i = 0; i < 7; i++) {
        max[i] += added[i];
        added[i] = 0;
    }
    self->updateLevels();
    self->updateCostPerLevel();
    self->updateExperienceDisplay();
    self->updateBank();
}
#endif

//100%
INCLUDE_ASM("fe/festatebuyattrib", func_001F54A8);
#ifdef SKIP_ASM
/**
 * Does nothing: an empty function that returns at once. Nothing in the build references it.
 */
extern "C" void func_001F54A8(void) {

}
#endif
