#include "common.h"
#include "be/beinterface.h"
#include "be/beintplayer.h"
#include "fe/festateoptions.h"
#include "ui/uiengine.h"
#include "fe/ovstatehud.h"
#include "sound/ssxaudio.h"
#include "fe/fereal.h"
#include "fe/keyboardpopup.h"
#include "fe/festatecharselect.h"
#include "fe/festateriderdetail.h"
#include "ui/uistate.h"
#include "ui/uithing.h"
#include "fe/festateubertrick.h"
#include "main/ssxapp.h"
#include "be/be.h"
#include "fe/fecustom.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "libc.h"
#include "sound/audiointerface.h"
#include "bx/math3d.h"
#include "be/beintbagt.h"
#include "ui/uitext.h"
#include "ui/uiicon.h"
#include "be/beintecon.h"
#include "bx/mathconst.h"
#include "fe/festatecharequip.h"
#include "eeasm.h"
#include "ui/uimenu.h"
#include "fe/ferider.h"
#include "fe/uistatebuypopup.h"
#include "be/beintnewrace.h"
#include "fe/festatecredits.h"
#include "units.h"
#include "ai/rideranim.h"
#include "animation/rideranimbase.h"
#include "ai/ridermetrix.h"
#include "bx/ps2main.h"
#include "fe/festaterewards.h"

//100%
INCLUDE_ASM("fe/festateubertrick", cFEStateUberTrick_cFEStateUberTrick);
#ifdef SKIP_ASM
/**
 * Constructs the uber-trick store state for a user (allocated as "cFEStateUberTrick", 0x60 bytes).
 *
 * Runs cUIState's constructor (cUIState_cUIState) with @p engine, stores the vtable cFEStateUberTrick_vtbl and
 * mHashName 18, sets mUserNum to @p userNum and mCtrlBits to that user's controller bits (cFECustom_getPlayerCtrlMask
 * on the engine's front end), and clears the two menu pointers +0x4C and +0x50 (On Tour mpMainMenu, mpTrickMenu) and
 * the rider-shown flag +0x48 (On Tour mbModelVisible).
 *
 * @param engine  the UI engine (only passed on to cUIState's constructor)
 * @param userNum  the user number
 */
cFEStateUberTrick::cFEStateUberTrick(cUIEngine* engine, signed char userNum) : cFEState(engine)
{
    signed char idx = userNum;
    mHashName = 18;
    mUserNum = idx;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(idx);
    mpMainMenu = 0;
    mpTrickMenu = 0;
    mbModelVisible = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", cFEStateUberTrick_activateMainMenu);
#ifdef SKIP_ASM
/**
 * Switches the uber-trick screen's highlight and help text to the category menu.
 *
 * On mpScreen it hides "hilite_right" and "helptext_custom" and shows "hilite_left" and "helptext_choose"
 * (setVisible, vtable slot 9); objects that are missing are skipped. cFEStateUberTrick_activateTrickMenu does the opposite. Called when the
 * state gains focus (cFEStateUberTrick_onGainFocus) and when the trick menu is left (event 6 in cFEStateUberTrick_onWidgetEvent).
 */
void cFEStateUberTrick::activateMainMenu()
{
    cUIThing* hiliteRight = mpScreen->getObjectByHashName(GetHashValue32("hilite right"));
    if (hiliteRight != 0) {
        hiliteRight->setVisible(0);
    }
    cUIThing* hiliteLeft = mpScreen->getObjectByHashName(GetHashValue32("hilite left"));
    if (hiliteLeft != 0) {
        hiliteLeft->setVisible(1);
    }
    cUIThing* helpChoose = mpScreen->getObjectByHashName(GetHashValue32("helptext_choose"));
    if (helpChoose != 0) {
        helpChoose->setVisible(1);
    }
    cUIThing* helpCustom = mpScreen->getObjectByHashName(GetHashValue32("helptext_custom"));
    if (helpCustom != 0) {
        helpCustom->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", cFEStateUberTrick_activateTrickMenu);
#ifdef SKIP_ASM
/**
 * Switches the uber-trick screen's highlight and help text to the trick menu.
 *
 * On mpScreen it shows "hilite_right" and "helptext_custom" and hides "hilite_left" and "helptext_choose"
 * (setVisible, vtable slot 9); objects that are missing are skipped. cFEStateUberTrick_activateMainMenu does the opposite. Called when a
 * category is accepted (event 5 in cFEStateUberTrick_onWidgetEvent).
 */
void cFEStateUberTrick::activateTrickMenu()
{
    cUIThing* hiliteRight = mpScreen->getObjectByHashName(GetHashValue32("hilite right"));
    if (hiliteRight != 0) {
        hiliteRight->setVisible(1);
    }
    cUIThing* hiliteLeft = mpScreen->getObjectByHashName(GetHashValue32("hilite left"));
    if (hiliteLeft != 0) {
        hiliteLeft->setVisible(0);
    }
    cUIThing* helpChoose = mpScreen->getObjectByHashName(GetHashValue32("helptext_choose"));
    if (helpChoose != 0) {
        helpChoose->setVisible(0);
    }
    cUIThing* helpCustom = mpScreen->getObjectByHashName(GetHashValue32("helptext_custom"));
    if (helpCustom != 0) {
        helpCustom->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", fitThingToTexture);
#ifdef SKIP_ASM
/**
 * Sizes a UI object to a texture element and shows it, or hides the object when there is no element.
 *
 * With @p rect it reads the object's size (getSize, vtable slot 20), sets x to (mRight - mLeft) * 256 * @p scale and y
 * to (mBottom - mTop) * 256 * @p scale from the cTextureElement (+0x14, +0x10, +0x18, +0xC), writes the size back
 * (setSize, slot 21) and shows the object (setVisible(1), slot 9). A null @p rect only hides it (setVisible(0)).
 * cFEStateUberTrick_updateTrickMenu uses it for the uber-trick screen's "InstBtn" button icons with scale 0.8.
 *
 * @param rect  the texture element (cTextureElement), or 0
 * @param scale  size factor on top of 256 per texture-coordinate unit
 */
extern "C" void fitThingToTexture(cUIThing* self, cTextureElement* rect, float scale)
{
    if (((void*)rect)) {
        t3Vector pos;
        self->getSize(&pos);
        float k = scale * 256.0f;
        pos.x = (rect->mRight - rect->mLeft) * k;
        pos.y = (rect->mBottom - rect->mTop) * k;
        self->setSize(pos);
        self->setVisible(1);
    } else {
        self->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", cFEStateUberTrick_updateTrickMenu);
#ifdef SKIP_ASM
struct cUIText;
extern "C" tBEUber* cBEBAGTInterface_getUberVariants(void* iface, int player, int slot, void* out);
extern "C" const char* gGetGrabName_2(unsigned short id) __asm__("gGetGrabName");
extern "C" int cUITextureBank_getElementByHashname(void* self, int id);
extern "C" void fitThingToTexture_2(void* obj, int colour, float a) __asm__("fitThingToTexture");


struct sGateEntry_3DE0 {
    int f0;
    unsigned short name;    // 0x4
    unsigned short id;      // 0x6
};

static inline int lookup_3DE0(char* self, char* name)
{
    char* mgr = *(char**)(self + 0x10);
    int h = GetHashValue32(name);
    return cUITextureBank_getElementByHashname(mgr + 0x58, h);
}

static inline char* getObj_3DE0(void* screen, char* name)
{
    return (char*)((cUIScreen*)screen)->getObjectByHashName(GetHashValue32(name));
}

// colours a gate tab (a cUIIcon) and gives it its colour as the highlight: the icon shows texture element c
static inline void setHighlight_3DE0(cUIThing* thing, int c)
{
    cUIIcon* icon = static_cast<cUIIcon*>(thing);
    icon->mTextureID = -1;
    icon->mpTextureElem = (const cTextureElement*)c;
}

static inline void setTab_3DE0(cUIThing* t, int c)
{
    fitThingToTexture_2(t, c, 0.8f);
    setHighlight_3DE0(t, c);
}

/**
 * Fills the store's uber-trick screen with the tricks of the selected category; the name does not fit the
 * body.
 *
 * Shows each unlocked trick of the category (a grab, eGrabButtons: the selected menu item's misc data, default
 * kGrabButtons_L1) in "Trick00".."Trick08" with its check mark "ck00".., coloured as owned (+0x5C), current pick
 * (+0x54) or neither (+0x58). Then sets the button icons "InstBtn0".."InstBtn2" for the category's buttons
 * (bsl1/bsl2/bsr1/bsr2, "square NML") and lays out the instruction texts "inst0".."inst2" around them. Called by the
 * store's uber-trick states (fe/festatestore).
 *
 */
void cFEStateUberTrick::updateTrickMenu()
{
    cUIScreen* screen = (cUIScreen*)mScreens.first();
    char* labels[9];
    char* marks[9];
    for (int i = 0; i < 9; i++) {
        char name[0x10];
        sprintf(name, "Trick%02d", i);
        cUIThing* uiObj = (cUIThing*)screen->getObjectByHashName(GetHashValue32(name));
        if (((char*)uiObj) != 0) {
            labels[i] = ((char*)uiObj);
            uiObj->setStatic(1);
            uiObj->setVisible(0);
            uiObj->mMiscData = -1;
        } else {
            labels[i] = 0;
        }
        sprintf(name, "ck%02d", i);
        uiObj = (cUIThing*)screen->getObjectByHashName(GetHashValue32(name));
        if (((char*)uiObj) != 0) {
            marks[i] = ((char*)uiObj);
            uiObj->setVisible(0);
            uiObj->mMiscData = -1;
        } else {
            marks[i] = 0;
        }
    }
    t3Vector textSize0, textSize1, textSize2, spareVec, instPos0, instPos1, instPos2, btnPos0, btnPos1, btnPos2, btnSize0, btnSize1, btnSize2;
    int count;
    int cur;
    int slot = kGrabButtons_L1;
    char* rider = *(char**)((char*)mpMainMenu + 0xA0);
    if (rider != 0)
        slot = *(signed char*)(rider + 0x18);
    int shown = 0;
    cBEBAGTInterface* iface = (cBEBAGTInterface*)cBE::getBE()->getInterface(6);
    sGateEntry_3DE0* tbl = (sGateEntry_3DE0*)cBEBAGTInterface_getUberVariants(iface, mUserNum, slot, &count);
    cur = iface->chooseUberVar(mUserNum, slot, 1);
    for (int j = 0; j < count; j++) {
        if (iface->isUberOffered(mUserNum, slot, j)) {
            cUIThing* uiObj = (cUIThing*)labels[shown];
            if (((char*)uiObj) != 0) {
                ((cUIText*)uiObj)->setAsciiString(gGetGrabName_2(tbl[j].name));
                uiObj->setVisible(1);
                uiObj->setStatic(0);
                uiObj->mMiscData = j;
            }
            uiObj = (cUIThing*)marks[shown];
            if (((char*)uiObj) != 0) {
                uiObj->setVisible(1);
                if (iface->isUberForSale(mUserNum, slot, j))
                    setHighlight_3DE0(uiObj, (int)mpDollarSign);
                else if (cur == j)
                    setHighlight_3DE0(uiObj, (int)mpCheckmark);
                else
                    setHighlight_3DE0(uiObj, (int)mpCheckbox);
            }
            shown++;
        }
    }
    int ca = 0;
    int cb = 0;
    int iconL2 = lookup_3DE0(((char*)this), "bsl2");
    int iconL1 = lookup_3DE0(((char*)this), "bsl1");
    int iconR1 = lookup_3DE0(((char*)this), "bsr1");
    int iconR2 = lookup_3DE0(((char*)this), "bsr2");
    int iconSquare = lookup_3DE0(((char*)this), "square NML");
    switch (slot) {
    case kGrabButtons_L1:
        ca = iconL1;
        break;
    case kGrabButtons_R2:
        ca = iconR2;
        break;
    case kGrabButtons_L2:
        ca = iconL2;
        break;
    case kGrabButtons_L2L1:
        ca = iconL2;
        cb = iconL1;
        break;
    case kGrabButtons_R1R2:
        cb = iconR2;
        ca = iconR1;
        break;
    case kGrabButtons_R1:
        ca = iconR1;
        break;
    }
    float gap = 10.0f;
    cUIThing* instBtn0 = (cUIThing*)getObj_3DE0(screen, "InstBtn0");
    setTab_3DE0(instBtn0, ca);
    cUIThing* instBtn1 = (cUIThing*)getObj_3DE0(screen, "InstBtn1");
    setTab_3DE0(instBtn1, cb);
    cUIThing* instBtn2 = (cUIThing*)getObj_3DE0(screen, "InstBtn2");
    setTab_3DE0(instBtn2, iconSquare);
    char* w0 = getObj_3DE0(screen, "inst0");
    cUIThing* w1 = (cUIThing*)getObj_3DE0(screen, "inst1");
    cUIText* w2 = (cUIText*)getObj_3DE0(screen, "inst2");
    ((cUIText*)w0)->getTextExtent(&textSize0);
    textSize0.x += gap;
    ((cUIText*)w1)->getTextExtent(&textSize1);
    w2->getTextExtent(&textSize2);
    textSize2.x += gap;
    ((cUIThing*)w0)->getAbsPosition(&instPos0);
    ((cUIThing*)w2)->getAbsPosition(&instPos2);
    btnPos0 = *(t3Vector*)&instBtn0->mPosition;
    btnPos1 = *(t3Vector*)&instBtn1->mPosition;
    btnPos2 = *(t3Vector*)&instBtn2->mPosition;
    instBtn0->getSize(&btnSize0);
    instBtn1->getSize(&btnSize1);
    instBtn2->getSize(&btnSize2);
    float x = instPos0.x + textSize0.x;
    btnPos0.x = x;
    btnPos1.x = x;
    if (static_cast<cUIIcon*>(instBtn1)->mpTextureElem != 0) {
        btnSize1.x += gap;
        btnPos1.x = x + (btnSize0.x + gap);
    } else {
        btnSize1 = t3vect_Zero;
    }
    btnPos2.x = instPos2.x + textSize2.x;
    *(t3Vector*)&instBtn0->mPosition = btnPos0;
    *(t3Vector*)&instBtn1->mPosition = btnPos1;
    *(t3Vector*)&instBtn2->mPosition = btnPos2;
    instPos0 = *(t3Vector*)(w0 + 0x44);
    instPos1 = *(t3Vector*)&w1->mPosition;
    instPos1.x = instPos0.x + textSize0.x + 10.0f + btnSize0.x + btnSize1.x;
    *(t3Vector*)&w1->mPosition = instPos1;
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", cFEStateUberTrick_updateTrickMenuEntry);
#ifdef SKIP_ASM
struct cUIText;


struct sWSMRider4520 {
    char pad0[0x18];
    signed char slot;           // 0x18
};

struct sWSMPlayer4520 {
    char pad0[0xA0];
    sWSMRider4520* rider;       // 0xA0
};


int cBENewPlayerInterface_getPlayerCharID(void* self, int index) __asm__("cBENewPlayerInterface_getPlayerCharID__FPvi");

/**
 * Refreshes the uber-trick screen's price readouts: "cost_num" shows the selected trick's cost and "have_num" the
 * player's money.
 *
 * Takes the selected items' mMiscData of the category menu (+0x4C) and trick menu (+0x50), gets the category's trick
 * table with cBEBAGTInterface_getUberVariants on cBE interface 6 for the player (+0x44), and on the first screen of the state's list
 * (+0x24) sets "cost_num" to getDollarString of the trick entry's cost (halfword at +0x6 of its 8-byte entry) and
 * "have_num" to getDollarString of cBEEconInterface_getMoney (interface 11) for the player and their character
 * (cBENewPlayerInterface_getPlayerCharID on interface 1). A missing text object is skipped.
 * cFEStateUberTrick_onPopupEvent calls it after a trick is bought, cFEStateUberTrick_onWidgetEvent when a trick is
 * highlighted.
 */
void cFEStateUberTrick::updateTrickMenuEntry()
{
    signed char categoryIndex = ((sWSMPlayer4520*)mpMainMenu)->rider->slot;
    signed char trickIndex = ((sWSMPlayer4520*)mpTrickMenu)->rider->slot;
    char buf[16];
    tBEUber* tbl = cBEBAGTInterface_getUberVariants(cBE::getBE()->getInterface(6), mUserNum, categoryIndex, buf);
    cUIScreen* screen = (cUIScreen*)mScreens.first();
    cUIText* costText = (cUIText*)screen->getObjectByHashName(GetHashValue32("cost_num"));
    if (costText != 0) {
        costText->setAsciiString(getDollarString(tbl[trickIndex].cost));
    }
    cUIText* moneyText = (cUIText*)screen->getObjectByHashName(GetHashValue32("have_num"));
    if (moneyText != 0) {
        signed char cid = cBENewPlayerInterface_getPlayerCharID(cBE::getBE()->getInterface(1), mUserNum);
        moneyText->setAsciiString(
                getDollarString(((cBEEconInterface*)cBE::getBE()->getInterface(11))->getMoney(mUserNum, cid)));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", cFEStateUberTrick_costVisible);
#ifdef SKIP_ASM
/**
 * Shows or hides the uber-trick store's cost display: "cost_num", "cost_text", "have_num" and "have_text".
 *
 * Looks the objects up on the state's first screen (cUIState::mScreens), skips missing ones and calls each
 * one's setVisible (vtable slot 9).
 *
 * @param on  nonzero to show, zero to hide (On Tour v)
 */
void cFEStateUberTrick::costVisible(int on)
{
    cUIScreen* screen = (cUIScreen*)mScreens.first();
    cUIThing* costNum = screen->getObjectByHashName(GetHashValue32("cost_num"));
    if (costNum) {
        costNum->setVisible(on);
    }
    cUIThing* costText = screen->getObjectByHashName(GetHashValue32("cost_text"));
    if (costText) {
        costText->setVisible(on);
    }
    cUIThing* haveNum = screen->getObjectByHashName(GetHashValue32("have_num"));
    if (haveNum) {
        haveNum->setVisible(on);
    }
    cUIThing* haveText = screen->getObjectByHashName(GetHashValue32("have_text"));
    if (haveText) {
        haveText->setVisible(on);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", cFEStateUberTrick_previewVisible);
#ifdef SKIP_ASM
/**
 * Shows or hides the uber-trick screen's "btext5" and "ps2sq" objects.
 *
 * Looks both up on the state's first screen (cList_first on mScreens) and calls setVisible (vtable slot 9).
 * cFEStateUberTrick_onWidgetEvent shows them with the cost display when the trick menu gets focus and hides them when
 * it is left; cFEStateUberTrick_onCreateScreen hides them.
 *
 * @param on  1 to show, 0 to hide
 */
void cFEStateUberTrick::previewVisible(int on)
{
    cUIScreen* screen = (cUIScreen*)mScreens.first();
    cUIThing* w = screen->getObjectByHashName(GetHashValue32("btext5"));
    if (w) {
        w->setVisible(on);
    }
    w = screen->getObjectByHashName(GetHashValue32("ps2sq"));
    if (w) {
        w->setVisible(on);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", cFEStateUberTrick_trickVisible);
#ifdef SKIP_ASM
/**
 * Shows or hides the uber-trick store's trick menu: its info text, checkboxes, menu and the three "InstBtn"
 * objects.
 *
 * The objects are "To Execute info", "Checkboxes", "MenuTrick" and "InstBtn0" to "InstBtn2". Looks them up on
 * the state's first screen (cUIState::mScreens), skips missing ones and calls each one's setVisible (vtable
 * slot 9).
 *
 * @param on  nonzero to show, zero to hide (On Tour v)
 */
void cFEStateUberTrick::trickVisible(int on)
{
    cUIScreen* screen = (cUIScreen*)mScreens.first();
    cUIThing* w = screen->getObjectByHashName(GetHashValue32("To Execute info"));
    if (w) {
        w->setVisible(on);
    }
    w = screen->getObjectByHashName(GetHashValue32("Checkboxes"));
    if (w) {
        w->setVisible(on);
    }
    w = screen->getObjectByHashName(GetHashValue32("MenuTrick"));
    if (w) {
        w->setVisible(on);
    }
    w = screen->getObjectByHashName(GetHashValue32("InstBtn0"));
    if (w) {
        w->setVisible(on);
    }
    w = screen->getObjectByHashName(GetHashValue32("InstBtn1"));
    if (w) {
        w->setVisible(on);
    }
    w = screen->getObjectByHashName(GetHashValue32("InstBtn2"));
    if (w) {
        w->setVisible(on);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", cFEStateUberTrick_onCreateScreen);
#ifdef SKIP_ASM
int cBENewPlayerInterface_getPlayerCharID(void* self, int index) __asm__("cBENewPlayerInterface_getPlayerCharID__FPvi");



/**
 * Builds the uber-trick store screen ("66ut_btnmap") and sets up the rider preview, the camera and the icons.
 *
 * Adds the screen through mpEngine into mpScreen (+0x40) and plays frame 0. Calls the player interface's (cBE interface
 * 1) vtable slot 2, has the FE rider manager (RealFE + 0xB0) set the user's rider to the user's character
 * (cFERiderManager_setHumanCharacter) and hides that rider (cFERiderManager_setHumanVisible with 0). Points the FE camera (RealFE + 0x10, cSimpleCamera_setupCamWithPosAndTarget) from
 * (0, 660, 80) at (0, 0, 80) and sets its first float to 0.4363 (25 degrees). Looks up the "empty_box", "checkbox" and
 * "yell_dollar_sign" texture elements (mpEngine + 0x58) into +0x58, +0x54 and +0x5C (On Tour mpCheckbox, mpCheckmark,
 * mpDollarSign), sets the sound bank manager's mode 5 (cSSXAudio_SetFrontEndMusicMode on cAudioInterface_bxAudio()) and hides the cost display
 * (cFEStateUberTrick_costVisible) and cFEStateUberTrick_previewVisible's objects. onCreateScreen slot (+0x24) of the vtable cFEStateUberTrick_vtbl.
 */
void cFEStateUberTrick::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("66ut_btnmap"), 0);
    mpScreen = screen;
    if (screen != 0)
        screen->playFrame(0, 0);
    cBEInterface* player = cBE::getBE()->getInterface(1);
    signed char charID = cBENewPlayerInterface_getPlayerCharID(player, mUserNum);
    {
        player->discard();
    }
    SSXApp->RealFE->mRiderManager.setHumanCharacter(mUserNum, charID, 0);
    SSXApp->RealFE->mRiderManager.setHumanVisible(mUserNum, 0);
    cFE* realFe = SSXApp->RealFE;
    t4Vector camPos;
    t4Vector lookAt;
    float z = 80.0f;
    float w = 1.0f;
    float y = 660.0f;
    camPos.x = 0.0f;
    camPos.y = y;
    camPos.z = z;
    camPos.w = w;
    lookAt.x = 0.0f;
    lookAt.y = 0.0f;
    lookAt.z = z;
    lookAt.w = w;
    realFe->mCamera.setupCamWithPosAndTarget(&camPos, &lookAt);
    realFe->mCamera.View = deg2rad(25.0f);
    {
        cUIEngine* uiEngine = mpEngine;
        int iconHash = GetHashValue32("empty box");
        mpCheckbox = (cTextureElement*)uiEngine->mTextureBank.getElementByHashname(iconHash);
    }
    {
        cUIEngine* uiEngine = mpEngine;
        int iconHash = GetHashValue32("checkbox");
        mpCheckmark = (cTextureElement*)uiEngine->mTextureBank.getElementByHashname(iconHash);
    }
    {
        cUIEngine* uiEngine = mpEngine;
        int iconHash = GetHashValue32("yell_dollar sign");
        mpDollarSign = (cTextureElement*)uiEngine->mTextureBank.getElementByHashname(iconHash);
    }
    cAudioInterface_bxAudio()->SetFrontEndMusicMode(5);
    costVisible(0);
    previewVisible(0);
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", cFEStateUberTrick_onDestroyScreen);
#ifdef SKIP_ASM
/**
 * Hides the user's FE rider when the uber-trick screen goes away, then runs cUIState_onDestroyScreen.
 *
 * The rider is hidden with cFERiderManager_setHumanVisible (user mUserNum, 0) on RealFE + 0xB0, skipped when there is no front end.
 * onDestroyScreen slot (+0x2C) of the vtable cFEStateUberTrick_vtbl.
 */
void cFEStateUberTrick::onDestroyScreen()
{
    cFE* mgr = SSXApp->RealFE;
    if (((char*)mgr) != 0) {
        mgr->mRiderManager.setHumanVisible(mUserNum, 0);
    }
    // retail calls cUIState::onDestroyScreen directly (not virtually)
    cUIState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", cFEStateUberTrick_onGainTransition);
#ifdef SKIP_ASM
/**
 * Refills the uber-trick screen's trick list (cFEStateUberTrick_updateTrickMenu) when @p on is set.
 *
 * onGainTransition slot (+0x3C) of the vtable cFEStateUberTrick_vtbl.
 *
 * @param on  non-zero to refill the trick list
 * @return 0
 */
bool cFEStateUberTrick::onGainTransition(bool on)
{
    if (on != 0) {
        updateTrickMenu();
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", cFEStateUberTrick_onGainFocus);
#ifdef SKIP_ASM
/**
 * Gives the uber-trick screen's category menu the focus when the state gains focus.
 *
 * Runs cFEStateUberTrick_activateMainMenu, calls setFocus(1) on the category menu +0x4C and setFocus(0) on the trick menu +0x50 (vtable slot
 * 7; skipped when missing), then cUIState_onGainFocus. onGainFocus slot (+0x34) of the vtable cFEStateUberTrick_vtbl.
 *
 * @param prevState  the state that had focus before, passed on to cUIState_onGainFocus
 */
void cFEStateUberTrick::onGainFocus(cUIState* prevState)
{
    cUIThing* menu;
    activateMainMenu();
    menu = (cUIThing*)mpMainMenu;
    if (menu != 0) {
        menu->setFocus(1);
    }
    menu = (cUIThing*)mpTrickMenu;
    if (menu != 0) {
        menu->setFocus(0);
    }
    cUIState::onGainFocus(prevState);
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", cFEStateUberTrick_onUpdate);
#ifdef SKIP_ASM
// A t4Vector built from its four components (the pose's position and rotation quaternions below).
struct t4VectorXYZW : t4Vector {
    t4VectorXYZW() {}
    t4VectorXYZW(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};


// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline t4VectorXYZW QuatMul_184C60(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorXYZW r;
    __asm__(
        "lqc2       $vf4, %1\n"
        "lqc2       $vf5, %2\n"
        "vmul.xyzw  $vf7, $vf4, $vf5\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vmulaw.xyz ACC, $vf4, $vf5w\n"
        "vmaddaw.xyz ACC, $vf5, $vf4w\n"
        "vsubax.w   ACC, $vf7, $vf7x\n"
        "vmsubay.w  ACC, $vf0, $vf7y\n"
        "vmsubz.w   $vf8, $vf0, $vf7z\n"
        "vmaddw.xyz $vf8, $vf6, $vf0w\n"
        "sqc2       $vf8, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorXYZW r;
    r.x = a.x * b.w + b.x * a.w + (a.y * b.z - b.y * a.z);
    r.y = a.y * b.w + b.y * a.w + (a.z * b.x - b.z * a.x);
    r.z = a.z * b.w + b.z * a.w + (a.x * b.y - b.x * a.y);
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline t4VectorXYZW AxisAngle_184C60(const t4Vector& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    return t4VectorXYZW(s * axis.x, s * axis.y, s * axis.z, c);
}

/**
 * Poses the user's FE rider on the uber-trick screen once it has loaded, then runs cUIState_onUpdate.
 *
 * Until mbModelVisible is set it takes the user's FE rider (cFERiderManager_getHuman1 on RealFE's mRiderManager).
 * When the rider's mCharID is below 10 and mDoneLoadingTextures and mCompiledModel are both set, it sets the rider's
 * mAnimateBoard, resets its animation (mpRiderAnim, cRiderAnimBase_reset) and plays animation 436
 * (cRiderAnimBase_play, blend -1), places it at (-228, -205, 63) turned 1.0821 rad (62 degrees) about Z (the X and Y
 * turns are 0; fSinCos gives the sines) with cFERider_setPose, shows it (cFERiderManager_setHumanVisible with 1) and
 * sets mbModelVisible. onUpdate slot (+0x64) of the vtable cFEStateUberTrick_vtbl.
 */
void cFEStateUberTrick::onUpdate()
{
    if (mbModelVisible == 0) {
        cFERider* rider = SSXApp->RealFE->mRiderManager.getHuman1(mUserNum);
        int ok = 0;
        if ((unsigned int)rider->mCharID < 10 && rider->mDoneLoadingTextures != 0) {
            ok = rider->mCompiledModel != 0;
        }
        if (ok) {
            rider->mAnimateBoard = 1;
            cRiderAnimBase* anim = rider->mpRiderAnim;
            if (anim != 0) {
                anim->reset();
                anim->play(436, false, -1.0f);
            }
            t4VectorXYZW pos;
            tPose xf;
            {
                t4VectorXYZW position;
                position.x = -228.0f;
                position.y = -205.0f;
                position.z = 63.0f;
                position.w = 1.0f;
                pos = position;
                xf.P = position;
                mbModelVisible = 1;
                xf.Q.x = 0.0f;
                xf.Q.y = 0.0f;
                xf.Q.z = 0.0f;
                xf.Q.w = 1.0f;
                xf.Q = QuatMul_184C60(xf.Q, AxisAngle_184C60(t4vect_XAxis, 0.0f));
            }
            xf.Q = QuatMul_184C60(xf.Q, AxisAngle_184C60(t4vect_YAxis, 0.0f));
            xf.Q = QuatMul_184C60(xf.Q, AxisAngle_184C60(t4vect_ZAxis, deg2rad(62.0f)));
            rider->setPose(xf);
            SSXApp->RealFE->mRiderManager.setHumanVisible(mUserNum, 1);
        }
    }
    cUIState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", cFEStateUberTrick_onPopupEvent);
#ifdef SKIP_ASM
struct cUIText;
void cUIText_setUnicodeStringByID(cUIText* t, int id) __asm__("cUIText_setUnicodeStringByID__FP7cUITexti");


/**
 * Pays for and unlocks the selected uber trick when the buy popup closes accepted.
 *
 * On kONPOPUPDESTROY, when the popup's mbAccept (+0x6C) is set: subtracts its mInfo.mCost (+0x48) from the character's
 * money (cBEEconInterface_reduceMoney on cBE interface 11), clears flag bit "trick" (the trick menu's selected
 * mMiscData) of the category's entry (the category menu's selected mMiscData) with cBEBAGTInterface_clearUberForSale on interface 6, calls
 * that interface's vtable slot 1, sets "helptext_custom" to "kT_66HELPCustomUber" and refreshes the cost numbers
 * (cFEStateUberTrick_updateTrickMenuEntry). On kONPOPUPDESTROY the trick list is refilled either way
 * (cFEStateUberTrick_updateTrickMenu). Other events do nothing. onPopupEvent slot (+0x8C) of the vtable
 * cFEStateUberTrick_vtbl.
 *
 * @param item  the popup (the cUIStateBuyPopup)
 * @param msg  the popup event
 */
void cFEStateUberTrick::onPopupEvent(cUIState* item, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONPOPUPCREATE:
        break;
    case cUIState::kONPOPUPDESTROY:
        if (((cUIStateBuyPopup*)item)->mbAccept != 0) {
            int charID = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerCharID(mUserNum);
            ((cBEEconInterface*)cBE::getBE()->getInterface(11))->reduceMoney(mUserNum, charID,
                                                                             ((cUIStateBuyPopup*)item)->mInfo.mCost);
            int entryIndex = *(signed char*)&mpMainMenu->mpSelected->mMiscData;
            int flagBit = *(signed char*)&mpTrickMenu->mpSelected->mMiscData;
            cBEBAGTInterface* pi = (cBEBAGTInterface*)cBE::getBE()->getInterface(6);
            pi->clearUberForSale(mUserNum, entryIndex, flagBit);
            pi->submit();
            cUIText* helpText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("helptext_custom"));
            if (helpText != 0) {
                helpText->setUnicodeStringByID(GetHashValue32("kT_66HELPCustomUber"));
            }
            updateTrickMenuEntry();
        }
        updateTrickMenu();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", cFEStateUberTrick_onWidgetCreate);
#ifdef SKIP_ASM
struct cUIText;
extern char str_Nose_Grab[];
extern char str_Tail_Grab[];

static inline int Is_185080(int id, char* s)
{
    return id == GetHashValue32(s);
}

/**
 * Sets up the uber-trick store's widgets as they are created: labels the trick buttons, remembers the menus.
 *
 * By mHashName: "mute", "indy", "stalefish", "method", "nose" and "tail" get the texts "Mute", "Indy",
 * "Stalefish", "Method", "Nose Grab" and "Tail Grab" and mMiscData 1, 3, 2, 0, 4 and 9; "done" gets -1.
 * "MenuMain" is kept at +0x4C and "MenuTrick" at +0x50.
 *
 * The six trick tests sit in a loop that runs six times without using its counter.
 *
 * @param widget  the widget just created (On Tour pWidget)
 */
void cFEStateUberTrick::onWidgetCreate(cUIThing* widget)
{
    cUIText* text = (cUIText*)widget;
    for (int i = 0; i < 6; i++) {
        if (Is_185080(widget->mHashName, "mute")) {
            text->setAsciiString("Mute");
            widget->mMiscData = 1;
            return;
        }
        if (Is_185080(widget->mHashName, "indy")) {
            text->setAsciiString("Indy");
            widget->mMiscData = 3;
            return;
        }
        if (Is_185080(widget->mHashName, "stalefish")) {
            text->setAsciiString("Stalefish");
            widget->mMiscData = 2;
            return;
        }
        if (Is_185080(widget->mHashName, "method")) {
            text->setAsciiString("Method");
            widget->mMiscData = 0;
            return;
        }
        if (Is_185080(widget->mHashName, "nose")) {
            text->setAsciiString(str_Nose_Grab);
            widget->mMiscData = 4;
            return;
        }
        if (Is_185080(widget->mHashName, "tail")) {
            text->setAsciiString(str_Tail_Grab);
            widget->mMiscData = 9;
            return;
        }
    }
    if (Is_185080(widget->mHashName, "done")) {
        widget->mMiscData = -1;
    } else if (Is_185080(widget->mHashName, "MenuMain")) {
        mpMainMenu = (cUIMenu*)widget;
    } else if (Is_185080(widget->mHashName, "MenuTrick")) {
        mpTrickMenu = (cUIMenu*)widget;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", cFEStateUberTrick_onWidgetEvent);
#ifdef SKIP_ASM
struct cUIText;
extern "C" tBEUber* cBEBAGTInterface_getUberVariants_2(void* iface, int rider, int a, int* out)
    __asm__("cBEBAGTInterface_getUberVariants");


// A tARGB built from its four components (A, R, G, B), as setColour takes it.
struct tARGBInit : tARGB {
    tARGBInit(float a, float r, float g, float b) { A = a; R = r; G = g; B = b; }
};

static inline int Is_185268(int id, char* s)
{
    return id == GetHashValue32(s);
}

static inline void SetActive_185268(cUIThing* menu, int on)
{
    menu->setFocus(on);
}

static inline void PlaySound_185268(cFEStateUberTrick* self, int id)
{
    cUISoundInterface* snd = self->mpEngine->mpSound;
    if (snd == 0)
        snd = &gUISoundNull;
    if (snd != 0)
        snd->playSound(id);
}

static inline void Back_185268(cFEStateUberTrick* self)
{
    cUICustomInterface* custom = self->mpEngine->mpCustom;
    void* r = custom->getPrevState(self, 0);
    if (r != 0)
        self->mpEngine->mStateStack.push((cUIState*)r);
}

/**
 * Handles the uber-trick screen's widget events: moving between the menus, equipping or buying a trick, previewing it,
 * and the help texts.
 *
 * A widget's menu is its mpParent: the category menu mpMainMenu or the trick menu mpTrickMenu. The category and
 * trick are the menus' selected items' (mpSelected) mMiscData; the trick table (tBEUber) comes from cBEBAGTInterface_getUberVariants on
 * cBE interface 6. "Back" pushes the state that the engine's mpCustom returns from getPrevState (slot 5,
 * cFECustom_getPrevState). onWidgetEvent slot (+0x9C) of the vtable cFEStateUberTrick_vtbl.
 * - 5 (accept) on the category menu: "done" goes back; another item gives the trick menu focus at row 0 (setFocus,
 *   vtable slot 7), runs cFEStateUberTrick_activateTrickMenu and shows the cost display
 *   (cFEStateUberTrick_costVisible) and cFEStateUberTrick_previewVisible's objects. On the trick menu: an unlocked
 *   trick (cBEBAGTInterface_isUberOffered) that is not for sale (cBEBAGTInterface_isUberForSale) becomes the category's trick (cBEBAGTInterface_setSuperUberVar),
 *   interface 6 is submitted (slot 1) and the list is refilled (cFEStateUberTrick_updateTrickMenu). Otherwise,
 *   outside game path 0 (newRace.cGamePath) UI sound 4 plays; a trick for sale opens a
 *   "UITRICKBUY" cUIStateBuyPopup (cUIStateBuyPopup_initBuyTrick with the trick's name, cost and the character's money)
 *   when the money covers the cost, else sound 4 plays.
 * - 6 (back) on the trick menu: gives the category menu focus, colours the trick menu's selected item opaque black
 *   (setColour, slot 11), deselects it (index 0xFF), runs cFEStateUberTrick_activateMainMenu and hides the cost
 *   display and cFEStateUberTrick_previewVisible's objects. On the category menu it goes back.
 * - 7 on the trick menu: once the rider is shown (mbModelVisible) plays the trick's animation (its table entry's
 *   anim).
 * - 1 (highlight) sets the FE rider's mUberIrradiance. On the category menu an item with a category (mMiscData not
 *   -1) shows the trick widgets (cFEStateUberTrick_trickVisible), refills the list and sets "helptext_choose" to
 *   "kT_66HELPChooseCat"; other items hide them and set "kT_FEHELPAcceptTrick". On the trick menu "helptext_custom"
 *   says "kT_66HELPCustomUber" for an equippable trick, "kT_FEHELPTrickAvailBuy" or "kT_OVRCMNSaveCashUber" for a trick
 *   for sale by whether the money covers it, "kT_FEHELPTrickBuyCTM" outside game path 0; then the cost numbers are
 *   refreshed (cFEStateUberTrick_updateTrickMenuEntry).
 * - 2 clears the FE rider's mUberIrradiance.
 *
 * @param item  the widget that sent the event
 * @param msg  the widget event
 */
void cFEStateUberTrick::onWidgetEvent(cUIThing* item, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONNEXT:
        if ((char*)item->mpParent == (char*)mpMainMenu) {
            if (Is_185268(item->mHashName, "done")) {
                Back_185268(this);
            } else {
                SetActive_185268(mpMainMenu, 0);
                mpTrickMenu->setSelectedByIndex(0);
                SetActive_185268(mpTrickMenu, 1);
                activateTrickMenu();
                costVisible(1);
                previewVisible(1);
            }
        } else if ((char*)item->mpParent == (char*)mpTrickMenu) {
            cUIThing* categoryItem = (cUIThing*)mpMainMenu->mpSelected;
            cUIThing* trickItem = (cUIThing*)mpTrickMenu->mpSelected;
            if (((char*)categoryItem) != 0 && ((char*)trickItem) != 0) {
                int ai = *(signed char*)&categoryItem->mMiscData;
                int bi = *(signed char*)&trickItem->mMiscData;
                cBEBAGTInterface* pi = (cBEBAGTInterface*)cBE::getBE()->getInterface(6);
                cBE::getBE()->getInterface(0);
                if (pi->isUberOffered(mUserNum, ai, bi) && !pi->isUberForSale(mUserNum, ai, bi)) {
                    pi->setSuperUberVar(mUserNum, ai, bi);
                    pi->submit();
                    updateTrickMenu();
                } else if (cBENewRaceInterface_newRace.cGamePath != 0) {
                    PlaySound_185268(this, 4);
                } else if (pi->isUberForSale(mUserNum, ai, bi)) {
                    cBEInterface* player = cBE::getBE()->getInterface(1);
                    signed char charID = cBENewPlayerInterface_getPlayerCharID(player, mUserNum);
                    player->discard();
                    int points = ((cBEEconInterface*)cBE::getBE()->getInterface(11))->getMoney(mUserNum, charID);
                    int n;
                    tBEUber* tbl = cBEBAGTInterface_getUberVariants_2(pi, mUserNum, ai, &n);
                    int trick = gGetGrabName(tbl[bi].id);
                    if (points >= tbl[bi].cost) {
                        cUIStateBuyPopup* popup = new ("UITRICKBUY", 0x100, 0) cUIStateBuyPopup(
                                mpEngine, this, mUserNum);
                        popup->initBuyTrick(trick, tbl[bi].cost, points);
                        mpEngine->mStateStack.pushPopup((cUIState*)popup);
                    } else {
                        PlaySound_185268(this, 4);
                    }
                }
            }
        }
        break;
    case cUIState::kONPREV:
        if ((char*)item->mpParent == (char*)mpTrickMenu) {
            SetActive_185268(mpMainMenu, 1);
            SetActive_185268(mpTrickMenu, 0);
            {
                cUIThing* trickSelection = mpTrickMenu->mpSelected;
                if (trickSelection != 0) {
                    trickSelection->setColour(tARGBInit(1.0f, 0.0f, 0.0f, 0.0f));
                }
            }
            mpTrickMenu->setSelectedByIndex(0xFF);
            activateMainMenu();
            costVisible(0);
            previewVisible(0);
        } else {
            Back_185268(this);
        }
        break;
    case cUIState::kONOPTION:
        if ((char*)item->mpParent == (char*)mpTrickMenu) {
            cUIThing* categoryItem = (cUIThing*)mpMainMenu->mpSelected;
            cUIThing* trickItem = (cUIThing*)mpTrickMenu->mpSelected;
            if (((char*)categoryItem) != 0 && ((char*)trickItem) != 0) {
                cBEInterface* pi = cBE::getBE()->getInterface(6);
                int bi = *(signed char*)&trickItem->mMiscData;
                int ai = *(signed char*)&categoryItem->mMiscData;
                int n = 0;
                tBEUber* tbl = cBEBAGTInterface_getUberVariants_2(pi, mUserNum, ai, &n);
                if (mbModelVisible != 0) {
                    cFERider* feRider = SSXApp->RealFE->mRiderManager.getHuman1(mUserNum);
                    feRider->mpRiderAnim->play(tbl[bi].anim, false, -1.0f);
                }
            }
        }
        break;
    case cUIState::kONGAINFOCUS:
        SSXApp->RealFE->mRiderManager.getHuman1(mUserNum)->mUberIrradiance = 1;
        if ((char*)item->mpParent == (char*)mpMainMenu) {
            if (mpTrickMenu != 0 && item->mMiscData != -1) {
                trickVisible(1);
                updateTrickMenu();
                cUIText* helpText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("helptext_choose"));
                if (helpText != 0)
                    helpText->setUnicodeStringByID(GetHashValue32("kT_66HELPChooseCat"));
            } else {
                trickVisible(0);
                cUIText* helpText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("helptext_choose"));
                if (helpText != 0)
                    helpText->setUnicodeStringByID(GetHashValue32("kT_FEHELPAcceptTrick"));
            }
        } else if ((char*)mpTrickMenu != 0 && (char*)item->mpParent == (char*)mpTrickMenu) {
            cUIText* helpText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("helptext_custom"));
            cUIThing* categoryItem = (cUIThing*)mpMainMenu->mpSelected;
            cUIThing* trickItem = (cUIThing*)mpTrickMenu->mpSelected;
            if (((char*)categoryItem) != 0 && ((char*)trickItem) != 0 && helpText != 0) {
                int ai = *(signed char*)&categoryItem->mMiscData;
                int bi = *(signed char*)&trickItem->mMiscData;
                cBEBAGTInterface* pi = (cBEBAGTInterface*)cBE::getBE()->getInterface(6);
                cBE::getBE()->getInterface(0);
                if (pi->isUberOffered(mUserNum, ai, bi) && !pi->isUberForSale(mUserNum, ai, bi)) {
                    cUIText_setUnicodeStringByID(helpText, GetHashValue32("kT_66HELPCustomUber"));
                } else if (cBENewRaceInterface_newRace.cGamePath == 0) {
                    if (pi->isUberForSale(mUserNum, ai, bi)) {
                        cBEInterface* player = cBE::getBE()->getInterface(1);
                        signed char charID = cBENewPlayerInterface_getPlayerCharID(player, mUserNum);
                        player->discard();
                        int points = ((cBEEconInterface*)cBE::getBE()->getInterface(11))->getMoney(mUserNum, charID);
                        int n;
                        tBEUber* tbl = cBEBAGTInterface_getUberVariants_2(pi, mUserNum, ai, &n);
                        if (points >= tbl[bi].cost)
                            cUIText_setUnicodeStringByID(helpText, GetHashValue32("kT_FEHELPTrickAvailBuy"));
                        else
                            cUIText_setUnicodeStringByID(helpText, GetHashValue32("kT_OVRCMNSaveCashUber"));
                    }
                } else {
                    helpText->setUnicodeStringByID(GetHashValue32("kT_FEHELPTrickBuyCTM"));
                }
                updateTrickMenuEntry();
            }
        }
        break;
    case cUIState::kONLOSEFOCUS:
        SSXApp->RealFE->mRiderManager.getHuman1(mUserNum)->mUberIrradiance = 0;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", cFEStateUberTrick_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Answers the uber-trick screen's menu events: 0x100 for kONMISC on the trick menu and for kONOPTION and kONMISC on the
 * category menu, otherwise 0x101.
 *
 * The trick menu is +0x50. onWidgetMenu slot (+0xA4) of the vtable cFEStateUberTrick_vtbl.
 *
 * @param menu  the menu that asks
 * @param event  the menu event
 * @return 0x100 or 0x101 as above
 */
int cFEStateUberTrick::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    if (menu == mpTrickMenu) {
        switch (event) {
        case cUIMenu::kONMISC:
            return 0x100;
        }
    } else {
        switch (event) {
        case cUIMenu::kONOPTION:
        case cUIMenu::kONMISC:
            return 0x100;
        }
    }
    return 257;
}
#endif
