#include "common.h"
#include "ui/uithing.h"
#include "ui/uistate.h"
#include "ui/uiengine.h"
#include "ui/uiscreen.h"
#include "ui/uimenu.h"
#include "ui/uitext.h"
#include "ui/uiicon.h"
#include "be/be.h"
#include "be/beinterface.h"
#include "be/beintbagt.h"
#include "be/beintecon.h"
#include "be/beintnewrace.h"
#include "be/beintplayer.h"
#include "fe/festateubertrick.h"
#include "fe/festatecharequip.h"
#include "fe/fecustom.h"
#include "fe/fereal.h"
#include "fe/ferider.h"
#include "fe/ovstatehud.h"
#include "fe/uistatebuypopup.h"
#include "main/ssxapp.h"
#include "ai/rideranim.h"
#include "ai/ridermetrix.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "units.h"
#include "libc.h"

#ifdef SKIP_ASM
// (On the screen as they stand: the game's own words are not repeated here.)
extern char str_Nose_Grab[];
extern char str_Tail_Grab[];
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", __17cFEStateUberTrickP9cUIEngineSc);
#ifdef SKIP_ASM
cFEStateUberTrick::cFEStateUberTrick(cUIEngine* engine, signed char userNum) : cFEState(engine)
{
    mHashName = 18;
    mUserNum = userNum;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(userNum);
    mpMainMenu = 0;
    mpTrickMenu = 0;
    mbModelVisible = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", activateMainMenu__17cFEStateUberTrick);
#ifdef SKIP_ASM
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
INCLUDE_ASM("fe/festateubertrick", activateTrickMenu__17cFEStateUberTrick);
#ifdef SKIP_ASM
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
// Gives the widget its picture's own size, times scale. Without a picture it is hidden.
extern "C" void fitThingToTexture(cUIThing* widget, const cTextureElement* texture, float scale)
{
    if (texture) {
        t3Vector size;
        widget->getSize(&size);
        float pixels = scale * 256.0f;
        size.x = (texture->mRight - texture->mLeft) * pixels;
        size.y = (texture->mBottom - texture->mTop) * pixels;
        widget->setSize(size);
        widget->setVisible(1);
    } else {
        widget->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", updateTrickMenu__17cFEStateUberTrick);
#ifdef SKIP_ASM
static inline void setButton(cUIIcon* icon, const cTextureElement* texture)
{
    fitThingToTexture(icon, texture, 0.8f);
    icon->setElement(texture);
}

// Lists the uber tricks of the grab chosen in the main menu, each with its mark (for sale, chosen, owned), and shows
// how the grab is done: a line of text with the pictures of its buttons in it.
void cFEStateUberTrick::updateTrickMenu()
{
    enum { kNumRows = 9 };
    cUIScreen* screen = (cUIScreen*)mScreens.first();
    cUIText* names[kNumRows];
    cUIIcon* marks[kNumRows];
    for (int i = 0; i < kNumRows; i++) {
        char name[0x10];
        sprintf(name, "Trick%02d", i);
        cUIThing* widget = screen->getObjectByHashName(GetHashValue32(name));
        if (widget != 0) {
            names[i] = (cUIText*)widget;
            widget->setStatic(1);
            widget->setVisible(0);
            widget->setMiscData(-1);
        } else {
            names[i] = 0;
        }
        sprintf(name, "ck%02d", i);
        widget = screen->getObjectByHashName(GetHashValue32(name));
        if (widget != 0) {
            marks[i] = (cUIIcon*)widget;
            widget->setVisible(0);
            widget->setMiscData(-1);
        } else {
            marks[i] = 0;
        }
    }

    t3Vector textSize0, textSize1, textSize2, unused, textPos0, textPos1, textPos2;
    t3Vector buttonPos0, buttonPos1, buttonPos2, buttonSize0, buttonSize1, buttonSize2;
    int numTricks;
    int chosen;
    int grab = kGrabButtons_L1;
    cUIThing* selected = mpMainMenu->mpSelected;
    if (selected != 0)
        grab = (signed char)selected->getMiscData();
    int numRows = 0;
    cBEBAGTInterface* grabs = (cBEBAGTInterface*)cBE::getBE()->getInterface(kInt_BAGT);
    const tBEUber* tricks = grabs->getUberVariants(mUserNum, grab, &numTricks);
    chosen = grabs->chooseUberVar(mUserNum, grab, 1);
    for (int i = 0; i < numTricks; i++) {
        if (grabs->isUberOffered(mUserNum, grab, i)) {
            cUIText* name = names[numRows];
            if (name != 0) {
                name->setAsciiString(gGetGrabName(tricks[i].id));
                name->setVisible(1);
                name->setStatic(0);
                name->setMiscData(i);
            }
            cUIIcon* mark = marks[numRows];
            if (mark != 0) {
                mark->setVisible(1);
                if (grabs->isUberForSale(mUserNum, grab, i))
                    mark->setElement(mpDollarSign);
                else if (chosen == i)
                    mark->setElement(mpCheckmark);
                else
                    mark->setElement(mpCheckbox);
            }
            numRows++;
        }
    }

    cTextureElement* texture0 = 0;
    cTextureElement* texture1 = 0;
    cTextureElement* textureL2 = getEngine()->getElement(GetHashValue32("bsl2"));
    cTextureElement* textureL1 = getEngine()->getElement(GetHashValue32("bsl1"));
    cTextureElement* textureR1 = getEngine()->getElement(GetHashValue32("bsr1"));
    cTextureElement* textureR2 = getEngine()->getElement(GetHashValue32("bsr2"));
    cTextureElement* textureSquare = getEngine()->getElement(GetHashValue32("square NML"));
    switch (grab) {
    case kGrabButtons_L1:
        texture0 = textureL1;
        break;
    case kGrabButtons_R2:
        texture0 = textureR2;
        break;
    case kGrabButtons_L2:
        texture0 = textureL2;
        break;
    case kGrabButtons_L2L1:
        texture0 = textureL2;
        texture1 = textureL1;
        break;
    case kGrabButtons_R1R2:
        texture1 = textureR2;
        texture0 = textureR1;
        break;
    case kGrabButtons_R1:
        texture0 = textureR1;
        break;
    }
    float gap = 10.0f;
    cUIIcon* button0 = (cUIIcon*)screen->getObjectByHashName(GetHashValue32("InstBtn0"));
    setButton(button0, texture0);
    cUIIcon* button1 = (cUIIcon*)screen->getObjectByHashName(GetHashValue32("InstBtn1"));
    setButton(button1, texture1);
    cUIIcon* button2 = (cUIIcon*)screen->getObjectByHashName(GetHashValue32("InstBtn2"));
    setButton(button2, textureSquare);
    // text 0, button 0, button 1 (when there are two), text 1; text 2, button 2
    cUIText* text0 = (cUIText*)screen->getObjectByHashName(GetHashValue32("inst0"));
    cUIText* text1 = (cUIText*)screen->getObjectByHashName(GetHashValue32("inst1"));
    cUIText* text2 = (cUIText*)screen->getObjectByHashName(GetHashValue32("inst2"));
    text0->getTextExtent(&textSize0);
    textSize0.x += gap;
    text1->getTextExtent(&textSize1);
    text2->getTextExtent(&textSize2);
    textSize2.x += gap;
    text0->getAbsPosition(&textPos0);
    text2->getAbsPosition(&textPos2);
    button0->getPosition(buttonPos0);
    button1->getPosition(buttonPos1);
    button2->getPosition(buttonPos2);
    button0->getSize(&buttonSize0);
    button1->getSize(&buttonSize1);
    button2->getSize(&buttonSize2);
    float x = textPos0.x + textSize0.x;
    buttonPos0.x = x;
    buttonPos1.x = x;
    if (button1->mpTextureElem != 0) {
        buttonSize1.x += gap;
        buttonPos1.x = x + (buttonSize0.x + gap);
    } else {
        buttonSize1 = t3vect_Zero;
    }
    buttonPos2.x = textPos2.x + textSize2.x;
    button0->setPosition(buttonPos0);
    button1->setPosition(buttonPos1);
    button2->setPosition(buttonPos2);
    text0->getPosition(textPos0);
    text1->getPosition(textPos1);
    textPos1.x = textPos0.x + textSize0.x + 10.0f + buttonSize0.x + buttonSize1.x;
    text1->setPosition(textPos1);
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", updateTrickMenuEntry__17cFEStateUberTrick);
#ifdef SKIP_ASM
// The highlighted trick's price beside the player's money.
void cFEStateUberTrick::updateTrickMenuEntry()
{
    signed char grab = mpMainMenu->mpSelected->getMiscData();
    signed char trick = mpTrickMenu->mpSelected->getMiscData();
    int numTricks[4];
    cBEBAGTInterface* grabs = (cBEBAGTInterface*)cBE::getBE()->getInterface(kInt_BAGT);
    const tBEUber* tricks = grabs->getUberVariants(mUserNum, grab, numTricks);
    cUIScreen* screen = (cUIScreen*)mScreens.first();
    cUIText* cost = (cUIText*)screen->getObjectByHashName(GetHashValue32("cost_num"));
    if (cost != 0) {
        cost->setAsciiString(getDollarString(tricks[trick].cost));
    }
    cUIText* money = (cUIText*)screen->getObjectByHashName(GetHashValue32("have_num"));
    if (money != 0) {
        signed char charID =
                ((cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer))->getPlayerCharID(mUserNum);
        money->setAsciiString(getDollarString(
                ((cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy))->getMoney(mUserNum, charID)));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", costVisible__17cFEStateUberTricki);
#ifdef SKIP_ASM
void cFEStateUberTrick::costVisible(int v)
{
    cUIScreen* screen = (cUIScreen*)mScreens.first();
    cUIThing* costNum = screen->getObjectByHashName(GetHashValue32("cost_num"));
    if (costNum) {
        costNum->setVisible(v);
    }
    cUIThing* costText = screen->getObjectByHashName(GetHashValue32("cost_text"));
    if (costText) {
        costText->setVisible(v);
    }
    cUIThing* haveNum = screen->getObjectByHashName(GetHashValue32("have_num"));
    if (haveNum) {
        haveNum->setVisible(v);
    }
    cUIThing* haveText = screen->getObjectByHashName(GetHashValue32("have_text"));
    if (haveText) {
        haveText->setVisible(v);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", previewVisible__17cFEStateUberTricki);
#ifdef SKIP_ASM
void cFEStateUberTrick::previewVisible(int v)
{
    cUIScreen* screen = (cUIScreen*)mScreens.first();
    cUIThing* widget = screen->getObjectByHashName(GetHashValue32("btext5"));
    if (widget) {
        widget->setVisible(v);
    }
    widget = screen->getObjectByHashName(GetHashValue32("ps2sq"));
    if (widget) {
        widget->setVisible(v);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", trickVisible__17cFEStateUberTricki);
#ifdef SKIP_ASM
void cFEStateUberTrick::trickVisible(int v)
{
    cUIScreen* screen = (cUIScreen*)mScreens.first();
    cUIThing* widget = screen->getObjectByHashName(GetHashValue32("To Execute info"));
    if (widget) {
        widget->setVisible(v);
    }
    widget = screen->getObjectByHashName(GetHashValue32("Checkboxes"));
    if (widget) {
        widget->setVisible(v);
    }
    widget = screen->getObjectByHashName(GetHashValue32("MenuTrick"));
    if (widget) {
        widget->setVisible(v);
    }
    widget = screen->getObjectByHashName(GetHashValue32("InstBtn0"));
    if (widget) {
        widget->setVisible(v);
    }
    widget = screen->getObjectByHashName(GetHashValue32("InstBtn1"));
    if (widget) {
        widget->setVisible(v);
    }
    widget = screen->getObjectByHashName(GetHashValue32("InstBtn2"));
    if (widget) {
        widget->setVisible(v);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", onCreateScreen__17cFEStateUberTrick);
#ifdef SKIP_ASM
void cFEStateUberTrick::onCreateScreen()
{
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("66ut_btnmap"), 0);
    if (mpScreen != 0)
        mpScreen->playFrame(0, 0);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    signed char charID = player->getPlayerCharID(mUserNum);
    player->discard();
    SSXApp->RealFE->mRiderManager.setHumanCharacter(mUserNum, charID, 0);
    SSXApp->RealFE->mRiderManager.setHumanVisible(mUserNum, 0);
    cFE* frontEnd = SSXApp->RealFE;
    t4Vector cameraPos;
    t4Vector target;
    cameraPos.x = 0.0f;
    cameraPos.y = 660.0f;
    cameraPos.z = 80.0f;
    cameraPos.w = 1.0f;
    target.x = 0.0f;
    target.y = 0.0f;
    target.z = 80.0f;
    target.w = 1.0f;
    frontEnd->mCamera.setupCamWithPosAndTarget(cameraPos, target);
    frontEnd->mCamera.View = deg2rad(25.0f);
    mpCheckbox = getEngine()->getElement(GetHashValue32("empty box"));
    mpCheckmark = getEngine()->getElement(GetHashValue32("checkbox"));
    mpDollarSign = getEngine()->getElement(GetHashValue32("yell_dollar sign"));
    cAudioInterface::bxAudio()->SetFrontEndMusicMode(5);
    costVisible(0);
    previewVisible(0);
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", onDestroyScreen__17cFEStateUberTrick);
#ifdef SKIP_ASM
void cFEStateUberTrick::onDestroyScreen()
{
    cFE* frontEnd = SSXApp->RealFE;
    if (frontEnd != 0) {
        frontEnd->mRiderManager.setHumanVisible(mUserNum, 0);
    }
    cUIState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", onGainTransition__17cFEStateUberTrickb);
#ifdef SKIP_ASM
bool cFEStateUberTrick::onGainTransition(bool bFirstTime)
{
    if (bFirstTime) {
        updateTrickMenu();
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", onGainFocus__17cFEStateUberTrickP8cUIState);
#ifdef SKIP_ASM
void cFEStateUberTrick::onGainFocus(cUIState* pPrevState)
{
    activateMainMenu();
    if (mpMainMenu != 0) {
        mpMainMenu->setFocus(1);
    }
    if (mpTrickMenu != 0) {
        mpTrickMenu->setFocus(0);
    }
    cUIState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", onUpdate__17cFEStateUberTrick);
#ifdef SKIP_ASM
// The rider comes up as soon as they have loaded, turned to the player.
void cFEStateUberTrick::onUpdate()
{
    if (mbModelVisible == 0) {
        cFERider* rider = SSXApp->RealFE->mRiderManager.getHuman1(mUserNum);
        if (rider->isLoaded()) {
            rider->mAnimateBoard = 1;
            cRiderAnim* anim = rider->mpRiderAnim;
            if (anim != 0) {
                anim->reset();
                anim->play(436, false, -1.0f);
            }
            t4Vector unused;    // (never read; it and the block below keep retail's stack frame)
            tPose pose;
            {
                t4Vector position;
                position.x = -228.0f;
                position.y = -205.0f;
                position.z = 63.0f;
                position.w = 1.0f;
                unused = position;
                pose.P = position;
                mbModelVisible = 1;
                pose.Q.x = 0.0f;
                pose.Q.y = 0.0f;
                pose.Q.z = 0.0f;
                pose.Q.w = 1.0f;
                pose.Q = pose.Q * AxisAngle(t4vect_XAxis, 0.0f);
            }
            pose.Q = pose.Q * AxisAngle(t4vect_YAxis, 0.0f);
            pose.Q = pose.Q * AxisAngle(t4vect_ZAxis, deg2rad(62.0f));
            rider->setPose(pose);
            SSXApp->RealFE->mRiderManager.setHumanVisible(mUserNum, 1);
        }
    }
    cUIState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", onPopupEvent__17cFEStateUberTrickP8cUIStateUi);
#ifdef SKIP_ASM
// The answer to "buy this trick?".
void cFEStateUberTrick::onPopupEvent(cUIState* pPopup, unsigned int event)
{
    cUIStateBuyPopup* popup = (cUIStateBuyPopup*)pPopup;
    switch (event) {
    case kONPOPUPCREATE:
        break;
    case kONPOPUPDESTROY:
        if (popup->mbAccept != 0) {
            int charID =
                    ((cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer))->getPlayerCharID(mUserNum);
            ((cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy))
                    ->reduceMoney(mUserNum, charID, popup->mInfo.mCost);
            int grab = (signed char)mpMainMenu->mpSelected->getMiscData();
            int trick = (signed char)mpTrickMenu->mpSelected->getMiscData();
            cBEBAGTInterface* grabs = (cBEBAGTInterface*)cBE::getBE()->getInterface(kInt_BAGT);
            grabs->clearUberForSale(mUserNum, grab, trick);
            grabs->submit();
            cUIText* help = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("helptext_custom"));
            if (help != 0) {
                help->setUnicodeStringByID(GetHashValue32("kT_66HELPCustomUber"));
            }
            updateTrickMenuEntry();
        }
        updateTrickMenu();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", onWidgetCreate__17cFEStateUberTrickP8cUIThing);
#ifdef SKIP_ASM
// Names the grabs and gives each its buttons.
void cFEStateUberTrick::onWidgetCreate(cUIThing* pWidget)
{
    for (int i = 0; i < 6; i++) {       // (retail goes over the six grabs six times: i is never used)
        if (pWidget->getHashName() == GetHashValue32("mute")) {
            ((cUIText*)pWidget)->setAsciiString("Mute");
            pWidget->setMiscData(kGrabButtons_L1);
            return;
        }
        if (pWidget->getHashName() == GetHashValue32("indy")) {
            ((cUIText*)pWidget)->setAsciiString("Indy");
            pWidget->setMiscData(kGrabButtons_R2);
            return;
        }
        if (pWidget->getHashName() == GetHashValue32("stalefish")) {
            ((cUIText*)pWidget)->setAsciiString("Stalefish");
            pWidget->setMiscData(kGrabButtons_R1);
            return;
        }
        if (pWidget->getHashName() == GetHashValue32("method")) {
            ((cUIText*)pWidget)->setAsciiString("Method");
            pWidget->setMiscData(kGrabButtons_L2);
            return;
        }
        if (pWidget->getHashName() == GetHashValue32("nose")) {
            ((cUIText*)pWidget)->setAsciiString(str_Nose_Grab);
            pWidget->setMiscData(kGrabButtons_L2L1);
            return;
        }
        if (pWidget->getHashName() == GetHashValue32("tail")) {
            ((cUIText*)pWidget)->setAsciiString(str_Tail_Grab);
            pWidget->setMiscData(kGrabButtons_R1R2);
            return;
        }
    }
    if (pWidget->getHashName() == GetHashValue32("done")) {
        pWidget->setMiscData(-1);
    } else if (pWidget->getHashName() == GetHashValue32("MenuMain")) {
        mpMainMenu = (cUIMenu*)pWidget;
    } else if (pWidget->getHashName() == GetHashValue32("MenuTrick")) {
        mpTrickMenu = (cUIMenu*)pWidget;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", onWidgetEvent__17cFEStateUberTrickP8cUIThingUi);
#ifdef SKIP_ASM
static inline void playSound(cUIEngine* engine, int sound)
{
    cUISoundInterface* soundInterface = engine->mpSound;
    if (soundInterface == 0)
        soundInterface = &gUISoundNull;
    if (soundInterface != 0)
        soundInterface->playSound(sound);
}

// The grabs on the left, the grab's uber tricks on the right: a trick the player owns is chosen, one for sale opens
// the buy popup. Only in the career can they be bought.
void cFEStateUberTrick::onWidgetEvent(cUIThing* pWidget, unsigned int event)
{
    switch (event) {
    case kONNEXT:
        if (pWidget->getParent() == mpMainMenu) {
            if (pWidget->getHashName() == GetHashValue32("done")) {
                cUIState* prevState = getEngine()->mpCustom->getPrevState(this, 0);
                if (prevState != 0)
                    getEngine()->mStateStack.push(prevState);
            } else {
                mpMainMenu->setFocus(0);
                mpTrickMenu->setSelectedByIndex(0);
                mpTrickMenu->setFocus(1);
                activateTrickMenu();
                costVisible(1);
                previewVisible(1);
            }
        } else if (pWidget->getParent() == mpTrickMenu) {
            cUIThing* grabItem = mpMainMenu->mpSelected;
            cUIThing* trickItem = mpTrickMenu->mpSelected;
            if (grabItem != 0 && trickItem != 0) {
                int grab = (signed char)grabItem->getMiscData();
                int trick = (signed char)trickItem->getMiscData();
                cBEBAGTInterface* grabs = (cBEBAGTInterface*)cBE::getBE()->getInterface(kInt_BAGT);
                cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
                if (grabs->isUberOffered(mUserNum, grab, trick) && !grabs->isUberForSale(mUserNum, grab, trick)) {
                    grabs->setSuperUberVar(mUserNum, grab, trick);
                    grabs->submit();
                    updateTrickMenu();
                } else if (newRace->getGamePath() != kGAMEPATH_WORLDCIRCUIT) {
                    playSound(getEngine(), cUISoundInterface::kMenuError);
                } else if (grabs->isUberForSale(mUserNum, grab, trick)) {
                    cBENewPlayerInterface* player =
                            (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
                    signed char charID = player->getPlayerCharID(mUserNum);
                    player->discard();
                    int money = ((cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy))
                                        ->getMoney(mUserNum, charID);
                    int numTricks;
                    const tBEUber* tricks = grabs->getUberVariants(mUserNum, grab, &numTricks);
                    const char* trickName = gGetGrabName(tricks[trick].id);
                    if (money >= tricks[trick].cost) {
                        cUIStateBuyPopup* popup =
                                new ("UITRICKBUY", 0x100, 0) cUIStateBuyPopup(getEngine(), this, mUserNum);
                        popup->initBuyTrick(trickName, tricks[trick].cost, money);
                        getEngine()->mStateStack.pushPopup(popup);
                    } else {
                        playSound(getEngine(), cUISoundInterface::kMenuError);
                    }
                }
            }
        }
        break;
    case kONPREV:
        if (pWidget->getParent() == mpTrickMenu) {
            mpMainMenu->setFocus(1);
            mpTrickMenu->setFocus(0);
            cUIThing* trickItem = mpTrickMenu->mpSelected;
            if (trickItem != 0) {
                trickItem->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
            }
            mpTrickMenu->setSelectedByIndex(cUIMenu::kNoItem);
            activateMainMenu();
            costVisible(0);
            previewVisible(0);
        } else {
            cUIState* prevState = getEngine()->mpCustom->getPrevState(this, 0);
            if (prevState != 0)
                getEngine()->mStateStack.push(prevState);
        }
        break;
    case kONOPTION:     // the rider shows the trick
        if (pWidget->getParent() == mpTrickMenu) {
            cUIThing* grabItem = mpMainMenu->mpSelected;
            cUIThing* trickItem = mpTrickMenu->mpSelected;
            if (grabItem != 0 && trickItem != 0) {
                cBEBAGTInterface* grabs = (cBEBAGTInterface*)cBE::getBE()->getInterface(kInt_BAGT);
                int trick = (signed char)trickItem->getMiscData();
                int grab = (signed char)grabItem->getMiscData();
                int numTricks = 0;
                const tBEUber* tricks = grabs->getUberVariants(mUserNum, grab, &numTricks);
                if (mbModelVisible != 0) {
                    cFERider* rider = SSXApp->RealFE->mRiderManager.getHuman1(mUserNum);
                    rider->mpRiderAnim->play(tricks[trick].anim, false, -1.0f);
                }
            }
        }
        break;
    case kONGAINFOCUS:
        SSXApp->RealFE->mRiderManager.getHuman1(mUserNum)->mUberIrradiance = 1;
        if (pWidget->getParent() == mpMainMenu) {
            if (mpTrickMenu != 0 && pWidget->getMiscData() != -1) {
                trickVisible(1);
                updateTrickMenu();
                cUIText* help = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("helptext_choose"));
                if (help != 0)
                    help->setUnicodeStringByID(GetHashValue32("kT_66HELPChooseCat"));
            } else {
                trickVisible(0);
                cUIText* help = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("helptext_choose"));
                if (help != 0)
                    help->setUnicodeStringByID(GetHashValue32("kT_FEHELPAcceptTrick"));
            }
        } else if (mpTrickMenu != 0 && pWidget->getParent() == mpTrickMenu) {
            cUIText* help = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("helptext_custom"));
            cUIThing* grabItem = mpMainMenu->mpSelected;
            cUIThing* trickItem = mpTrickMenu->mpSelected;
            if (grabItem != 0 && trickItem != 0 && help != 0) {
                int grab = (signed char)grabItem->getMiscData();
                int trick = (signed char)trickItem->getMiscData();
                cBEBAGTInterface* grabs = (cBEBAGTInterface*)cBE::getBE()->getInterface(kInt_BAGT);
                cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
                if (grabs->isUberOffered(mUserNum, grab, trick) && !grabs->isUberForSale(mUserNum, grab, trick)) {
                    help->setUnicodeStringByID(GetHashValue32("kT_66HELPCustomUber"));
                } else if (newRace->getGamePath() == kGAMEPATH_WORLDCIRCUIT) {
                    if (grabs->isUberForSale(mUserNum, grab, trick)) {
                        cBENewPlayerInterface* player =
                                (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
                        signed char charID = player->getPlayerCharID(mUserNum);
                        player->discard();
                        int money = ((cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy))
                                            ->getMoney(mUserNum, charID);
                        int numTricks;
                        const tBEUber* tricks = grabs->getUberVariants(mUserNum, grab, &numTricks);
                        if (money >= tricks[trick].cost)
                            help->setUnicodeStringByID(GetHashValue32("kT_FEHELPTrickAvailBuy"));
                        else
                            help->setUnicodeStringByID(GetHashValue32("kT_OVRCMNSaveCashUber"));
                    }
                } else {
                    help->setUnicodeStringByID(GetHashValue32("kT_FEHELPTrickBuyCTM"));
                }
                updateTrickMenuEntry();
            }
        }
        break;
    case kONLOSEFOCUS:
        SSXApp->RealFE->mRiderManager.getHuman1(mUserNum)->mUberIrradiance = 0;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateubertrick", onWidgetMenu__17cFEStateUberTrickP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cFEStateUberTrick::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    if (menu == mpTrickMenu) {
        switch (event) {
        case cUIMenu::kONMISC:
            return cUIMenu::kREPLY_PLAYEVENT;
        }
    } else {
        switch (event) {
        case cUIMenu::kONOPTION:
        case cUIMenu::kONMISC:
            return cUIMenu::kREPLY_PLAYEVENT;
        }
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif
