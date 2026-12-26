#include "common.h"
#include "vtable.h"
#include "be/beinterface.h"
#include "ui/uiengine.h"
#include "fe/festatelegal.h"
#include "fe/festateoptions.h"
#include "ui/uiscreen.h"
#include "be/be.h"
#include "be/bedbbolt.h"
#include "be/bedbprofile.h"
#include "be/beintbolt.h"
#include "be/beintecon.h"
#include "be/beintreward.h"
#include "bx/bxutil.h"
#include "fe/festatecharequip.h"
#include "fe/ovstate.h"
#include "util/bxps2memcard.h"
#include "minmax.h"
#include "be/beintoption.h"
#include "fe/fepopupoptionreset.h"
#include "fe/fepopupscreenpos.h"
#include "input/padcache.h"
#include "input/ps2pad.h"
#include "fe/fepopupconfirm.h"
#include "pc_hook.h"
#include "ui/uitext.h"
#include "fe/fepopupvideocalibration.h"
#include "ui/uilistbox.h"
#include "ui/uislider.h"
#include "movie/mcoverlaymanager.h"
#include "fe/ferider.h"
#include "sound/ssxaudio.h"
#include "fe/fereal.h"
#include "fe/fecustom.h"
#include "fe/festateprofile.h"
#include "ui/uimenu.h"
#include "ui/uiinput.h"
#include "ui/uistate.h"
#include "ui/uithing.h"
#include "fe/festateoptionssound.h"
#include "fe/festateoptionshud.h"
#include "fe/festateoptionsgame.h"
#include "render/ps2graphicsman.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "util/locale.h"
#include "fe/festatenet.h"
#include "sound/soundsys.h"
#include "units.h"
#include "be/beintplayer.h"
#include "fe/keyboardpopup.h"
#include "bx/memnew.h"
#include "fe/festaterewards.h"
#include "libc.h"
#include "main/all_in_one_main.h"
#include "main/game.h"
#include "sound/audiointerface.h"
#include "placementnew.h"

//100%
INCLUDE_ASM("fe/festateoptions", applyCheatCode);
#ifdef SKIP_ASM
// Buys a cheat character for all ten characters of the first profile.
static inline void buyCheatCharForAll(cBERewardInterface* rewards, int cheatChar)
{
    for (int i = 0; i < kCHAR_NUM; i++)
        rewards->buyCheatChar(0, i, cheatChar, 0);
}

// Unlocks what a cheat code gives, for every character of the first profile (the bolts for every profile). The codes
// are in the game as hashes of their lower-case text only. Returns true for a known code.
extern "C" bool applyCheatCode(char* code)
{
    cBEEconInterface* econ = (cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy);
    cBERewardInterface* rewards = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    cBEBoltInterface* bolts = (cBEBoltInterface*)cBE::getBE()->getInterface(kInt_Bolt);
    char lowerCode[128];
    strcpy(lowerCode, code);
    lowercaseString(lowerCode);

    // The cheat characters.
    if (GetHashValue32(lowerCode) == 0x7E68D) {
        buyCheatCharForAll(rewards, 11);
        return true;
    } else if (GetHashValue32(lowerCode) == 0x699649F) {
        buyCheatCharForAll(rewards, 13);
        return true;
    } else if (GetHashValue32(lowerCode) == 0x80C4F45) {
        buyCheatCharForAll(rewards, 15);
        return true;
    } else if (GetHashValue32(lowerCode) == 0xFA26044) {
        buyCheatCharForAll(rewards, 17);
        return true;
    } else if (GetHashValue32(lowerCode) == 0x539AB42) {
        buyCheatCharForAll(rewards, 10);
        return true;
    } else if (GetHashValue32(lowerCode) == 0x61C8197) {
        buyCheatCharForAll(rewards, 18);
        return true;
    } else if (GetHashValue32(lowerCode) == 0x64694E5) {
        buyCheatCharForAll(rewards, 19);
        return true;
    } else if (GetHashValue32(lowerCode) == 0x3F22E2B) {
        buyCheatCharForAll(rewards, 20);
        return true;
    } else if (GetHashValue32(lowerCode) == 0xCD28689) {
        buyCheatCharForAll(rewards, 21);
        return true;
    } else if (GetHashValue32(lowerCode) == 0xB582D1C) {
        buyCheatCharForAll(rewards, 22);
        return true;
    } else if (GetHashValue32(lowerCode) == 0x1CB90E5) {
        buyCheatCharForAll(rewards, 23);
        return true;
    } else if (GetHashValue32(lowerCode) == 0x715E0E4) {
        buyCheatCharForAll(rewards, 24);
        return true;
    } else if (GetHashValue32(lowerCode) == 0xF3223E) {
        buyCheatCharForAll(rewards, 25);
        return true;
    } else if (GetHashValue32(lowerCode) == 0xEAFC69E) {
        buyCheatCharForAll(rewards, 27);
        return true;
    } else if (GetHashValue32(lowerCode) == 0xDD36D88) {
        buyCheatCharForAll(rewards, 28);
        return true;
    } else if (GetHashValue32(lowerCode) == 0xDE3475) {
        buyCheatCharForAll(rewards, 26);
        return true;

    // The second peak, then both.
    } else if (GetHashValue32(lowerCode) == 0x82DE683) {
        for (int i = 0; i < kCHAR_NUM; i++)
            econ->getPeakPass(0, i, kPEAK_2, 1);
        return true;
    } else if (GetHashValue32(lowerCode) == 0x4B1FF67) {
        for (int i = 0; i < kCHAR_NUM; i++) {
            econ->getPeakPass(0, i, kPEAK_2, 1);
            econ->getPeakPass(0, i, kPEAK_3, 1);
        }
        return true;

    // Everything of one kind: songs (all put on the playlist too), posters, trading cards, concept art, videos, toys.
    } else if (GetHashValue32(lowerCode) == 0x61F9F02) {
        int numSongs = rewards->getTotalNumSongs();
        for (int i = 0; i < kCHAR_NUM; i++) {
            int64_t playList = 0;
            for (int song = 0; song < numSongs; song++) {
                rewards->buySong(0, i, song, false);
                playList |= (int64_t)1 << song;
            }
            rewards->setPlayList(0, i, playList);
        }
        return true;
    } else if (GetHashValue32(lowerCode) == 0x5B65653) {
        int numPosters = rewards->getTotalNumPosters();
        for (int poster = 0; poster < numPosters; poster++)
            for (int i = 0; i < kCHAR_NUM; i++)
                rewards->buyPoster(0, i, poster, 0);
        return true;
    } else if (GetHashValue32(lowerCode) == 0xA0CF7C4) {
        int numCards = rewards->getTotalNumTradingCards();
        for (int card = 0; card < numCards; card++)
            for (int i = 0; i < kCHAR_NUM; i++)
                rewards->buyTradingCard(0, i, card, 0);
        return true;
    } else if (GetHashValue32(lowerCode) == 0xB5D8914) {
        int numConceptArts = rewards->getTotalNumConceptArts();
        for (int art = 0; art < numConceptArts; art++)
            for (int i = 0; i < kCHAR_NUM; i++)
                rewards->buyConceptArt(0, i, art, 0);
        return true;
    } else if (GetHashValue32(lowerCode) == 0x717257D) {
        int numVideos = rewards->getTotalNumVideos();
        for (int video = 0; video < numVideos; video++)
            for (int i = 0; i < kCHAR_NUM; i++)
                rewards->buyVideo(0, i, video, 0);
        return true;
    } else if (GetHashValue32(lowerCode) == 0x74F6CF4) {
        int numToys = rewards->getTotalNumToys();
        for (int toy = 0; toy < numToys; toy++)
            for (int i = 0; i < kCHAR_NUM; i++)
                rewards->buyToy(0, i, toy, 0);
        return true;

    // The boards that a store sells, then all that the first store sells.
    } else if (GetHashValue32(lowerCode) == 0xBCF3974) {
        for (int profile = 0; profile < 3; profile++) {
            for (int character = 0; character < kCHAR_NUM; character++) {
                cBEBoltDB* boltDB = cBEBoltInterface::getBoltDB();
                tBEBoltDef* bolt = boltDB->getCharBolts(character);
                int numBolts = boltDB->getNumCharBolts(character);
                cBECharProfileDB* charProfile = bolts->getCharProfile(profile, character);
                for (int i = 0; i < numBolts; i++, bolt++) {
                    if (bolt->getStoreNum() == 1 || bolt->getStoreNum() == 2 || bolt->getStoreNum() == 3) {
                        if (boltDB->isBoltAncestor(bolt, kBolt_boardGroup))
                            charProfile->setBoltBought(bolt->id, 1);
                    }
                }
            }
        }
        return true;
    } else if (GetHashValue32(lowerCode) == 0x70694D5) {
        for (int profile = 0; profile < 3; profile++) {
            for (int character = 0; character < kCHAR_NUM; character++) {
                tBEBoltDef* bolt = cBEBoltInterface::getBoltDB()->getCharBolts(character);
                int numBolts = cBEBoltInterface::getBoltDB()->getNumCharBolts(character);
                cBECharProfileDB* charProfile = bolts->getCharProfile(profile, character);
                for (int i = 0; i < numBolts; i++, bolt++) {
                    if (bolt->getStoreNum() == 1)
                        charProfile->setBoltBought(bolt->id, 1);
                }
            }
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", __15cFEStateOptionsP9cUIEnginei);
#ifdef SKIP_ASM
// reset: open the menu at its first row again, not where it was left.
cFEStateOptions::cFEStateOptions(cUIEngine* engine, int reset) : cFEState(engine)
{
    mHashName = kFESTATE_OPTIONS;
    if (reset != 0) {
        gFlowState.setValue(kFESTATE_OPTIONS, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onCreateScreen__15cFEStateOptions);
#ifdef SKIP_ASM
void cFEStateOptions::onCreateScreen()
{
    cUIScreen* screen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("18options"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    mbToSaveOptionScreen = 0;
    mbLetFrameGo = 1;
    PC_HOOK(options_screen, this);          // PC: entry "1" becomes Graphics Options, HUD Options leaves (pc/options.cpp)
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetCreate__15cFEStateOptionsP8cUIThing);
#ifdef SKIP_ASM
// Gives each row the id of the state it opens.
void cFEStateOptions::onWidgetCreate(cUIThing* widget)
{
    if (widget->getHashName() == GetHashValue32("1")) {
        widget->setMiscData(kFESTATE_OPTIONS_GAME);
    } else if (widget->getHashName() == GetHashValue32("2")) {
        widget->setMiscData(kFESTATE_OPTIONS_SOUND);
    } else if (widget->getHashName() == GetHashValue32("3")) {
        widget->setMiscData(kFESTATE_OPTIONS_CONTROLLER);
    } else if (widget->getHashName() == GetHashValue32("4")) {
        widget->setMiscData(kFESTATE_OPTIONS_HUD);
    } else if (widget->getHashName() == GetHashValue32("5")) {
        widget->setMiscData(kFESTATE_OPTIONS_SAVELOAD);
    } else if (widget->getHashName() == GetHashValue32("6")) {
        widget->setMiscData(kFESTATE_CREDITS);
    } else if (widget->getHashName() == GetHashValue32("7")) {
        widget->setMiscData(kFESTATE_CREDITS);
    } else if (widget->getHashName() == GetHashValue32("8")) {
        widget->setMiscData(kFESTATE_OPTIONS_SAVE);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetEvent__15cFEStateOptionsP8cUIThingUi);
#ifdef SKIP_ASM
// Opens the row's screen, or the keyboard for a cheat code (row 6). Leaving, with row 8 or back, first asks once
// whether to save when an option has changed.
void cFEStateOptions::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    switch (event) {
    case kONNEXT:
        if (PC_HOOK_HANDLED(options_select, this, widget))
            break;                          // PC: entry "1" opens Graphics Options (pc/options.cpp)
        if (widget->getHashName() == GetHashValue32("6")) {
            mpKeyboard = new ("cKeyboardPopup", 0x100, 0) cKeyboardPopup(mpEngine, this, 0, mCtrlBits);
            mpKeyboard->setInputText("");
            mpKeyboard->setStatic2("");
            mpKeyboard->setIncludeKey(75, 1, eKeyStateType_Both);
            mpEngine->mStateStack.pushPopup(mpKeyboard);
            break;
        } else if (widget->getHashName() == GetHashValue32("8")) {
            if (savePromptShownFlag == 0
            && (gameChangedFlag != 0 || soundChangedFlag != 0 || controllerChangedFlag != 0 || hudChangedFlag != 0)) {
                saveOptionPrompt();
                break;
            }
            savePromptShownFlag = 0;
            setPendingDelete(true);
            int frame = mpScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
            if (frame != cUIScreen::kNoFrame)
                mpScreen->playFrame(frame, 1);
            if (mbToSaveOptionScreen == 0)
                break;
            cFECustom* custom = (cFECustom*)mpEngine->mpCustom;
            if (custom != 0)
                custom->mProfileLaunchScreen = kFESTATE_OPTIONS;
        }
        {
            cUIState* nextState = mpEngine->mpCustom->getNextState(this, widget->getMiscData());
            if (nextState != 0)
                mpEngine->mStateStack.push(nextState);
        }
        break;
    case kONPREV: {
        if (savePromptShownFlag == 0
            && (gameChangedFlag != 0 || soundChangedFlag != 0 || controllerChangedFlag != 0 || hudChangedFlag != 0)) {
            saveOptionPrompt();
            break;
        }
        savePromptShownFlag = 0;
        setPendingDelete(true);
        int frame = mpScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
        if (frame != cUIScreen::kNoFrame)
            mpScreen->playFrame(frame, 1);
        break;
    }
    case kONKEYBOARDEND: {
        bool known = applyCheatCode(mpKeyboard->mszEditString);
        cUISoundInterface* sound = mpEngine->getSoundInterface();
        if (sound != 0) {
            if (known == true) {
                sound->playSound(cUISoundInterface::kMenuSelect);
            } else {
                sound->playSound(cUISoundInterface::kMenuError);
            }
        }
        mpKeyboard = 0;
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onInputBegin__15cFEStateOptionsP8cUIInput);
#ifdef SKIP_ASM
// Remembers who opened the options: that pad then controls a replay loaded from here.
bool cFEStateOptions::onInputBegin(cUIInput* pInput)
{
    gReplayPadNum = pInput->mPadNum;
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetMenu__15cFEStateOptionsP7cUIMenuUiUi);
#ifdef SKIP_ASM
// Row 8 and back only make their sound, without the leaving animation, while the save question is open.
int cFEStateOptions::onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int index)
{
    switch (key) {
    case cUIMenu::kONOPTION:
    case cUIMenu::kONMISC:
        return cUIMenu::kREPLY_PLAYEVENT;
    }
    if ((key == cUIMenu::kONNEXT
         && ((cUIThing*)menu->mList.getByIndex(index))->getHashName() == GetHashValue32("8"))
        || key == cUIMenu::kONPREVIOUS) {
        return mbLetFrameGo == 0 ? cUIMenu::kREPLY_SELECTSOUND : cUIMenu::kREPLY_DEFAULT;
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onPopupEvent__15cFEStateOptionsP8cUIStateUi);
#ifdef SKIP_ASM
// The save question: puts its text into the reset popup, then leaves through row 8 (save) or back (don't).
void cFEStateOptions::onPopupEvent(cUIState* popup, unsigned int event)
{
    switch (event) {
    case kONPOPUPCREATE: {
        cUIText* text = (cUIText*)popup->getScreen()->getObjectByHashName(GetHashValue32("reset text"));
        if (text != 0) {
            text->setUnicodeStringByID(GetHashValue32("kT_FESaveOptionsQuesPS2"));
        }
        break;
    }
    case kONPOPUPDESTROY:
        if (popup->getHashName() == GetHashValue32("111resetopts")) {
            cUIThing* saveRow = mpScreen->getObjectByHashName(GetHashValue32("8"));
            if (popup->getData(0)) {
                if (saveRow != 0) {
                    mbToSaveOptionScreen = 1;
                    mbLetFrameGo = 1;
                    onWidgetEvent(saveRow, kONNEXT);
                }
            } else {
                if (saveRow != 0) {
                    mbToSaveOptionScreen = 0;
                    mbLetFrameGo = 1;
                    onWidgetEvent(saveRow, kONPREV);
                }
            }
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", saveOptionPrompt__15cFEStateOptions);
#ifdef SKIP_ASM
// Asks whether to save the changed options; onPopupEvent takes the answer.
void cFEStateOptions::saveOptionPrompt()
{
    cFEPopupOptionReset* popup = new ("cFEPopupOptionReset", 0x100, 0) cFEPopupOptionReset(mpEngine, this);
    mpEngine->mStateStack.pushPopup(popup);
    hudChangedFlag = 0;
    savePromptShownFlag = 1;
    controllerChangedFlag = 0;
    soundChangedFlag = 0;
    gameChangedFlag = 0;
    mbLetFrameGo = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", __19cFEStateOptionsGameP9cUIEngine);
#ifdef SKIP_ASM
cFEStateOptionsGame::cFEStateOptionsGame(cUIEngine* engine) : cFEState(engine)
{
    mHashName = kFESTATE_OPTIONS_GAME;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onCreateScreen__19cFEStateOptionsGame);
#ifdef SKIP_ASM
// Fills the rows with their entries, current settings and texts. The language row is switched off (slot
// -1), so row 1 is hidden and the menu starts at row 2.
void cFEStateOptionsGame::onCreateScreen()
{
    cUIScreen* screen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("19game_opt"), 0);
    mpScreen = screen;
    if (screen != 0)
        screen->playFrame(0, 0);
    cBEOptionInterface* options = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
    mLanguageSlot = -1;
    mSpeedSlot = 1;
    mScreenSlot = 2;
    cUIThing* firstRow = mpScreen->getObjectByHashName(GetHashValue32("1"));
    mpScreen->getObjectByHashName(GetHashValue32("2"));
    firstRow->setVisible(0);
    firstRow->setStatic(1);
    cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("Menu"));
    if (menu != 0)
        menu->setSelectedByIndex(1);
    if (mLanguageSlot >= 0) {
        cUIListBox* listBox = (cUIListBox*)getSlotObject(listBoxNameTable, mLanguageSlot);
        if (listBox != 0) {
            listBox->addEntryByStringID(GetHashValue32("kT_LANGAmerican"), (void*)kOPTLANG_English);
            listBox->addEntryByStringID(GetHashValue32("kT_LANGFrench"), (void*)kOPTLANG_French);
            listBox->addEntryByStringID(GetHashValue32("kT_LANGGerman"), (void*)kOPTLANG_German);
            listBox->addEntryByStringID(GetHashValue32("kT_LANGSpanish"), (void*)kOPTLANG_Spanish);
            unsigned char index;
            if (listBox->getEntryByData(options->getOptions().iLanguage, &index))
                listBox->setCurrentEntryByIndex(index);
        }
        setSlotTexts(mLanguageSlot, kOption_Language);
    }
    if (mSpeedSlot >= 0) {
        cUIListBox* listBox = (cUIListBox*)getSlotObject(listBoxNameTable, mSpeedSlot);
        if (listBox != 0) {
            listBox->addEntryByStringID(GetHashValue32("kT_CMNMPH"), 0);
            listBox->addEntryByStringID(GetHashValue32("kT_CMNKPH"), 0);
            listBox->setCurrentEntryByIndex(options->getOptions().iUseMetricUnits);
        }
        setSlotTexts(mSpeedSlot, kOption_Speed);
    }
    if (mScreenSlot >= 0) {
        cUIListBox* listBox = (cUIListBox*)getSlotObject(listBoxNameTable, mScreenSlot);
        if (listBox != 0) {
            listBox->addEntryByStringID(GetHashValue32("kT_CMNOff"), 0);
            listBox->addEntryByStringID(GetHashValue32("kT_19Widescreen169"), 0);
            listBox->addEntryByStringID(GetHashValue32("kT_19WidescreenAnimorphic"), 0);
            listBox->setCurrentEntryByIndex(options->getOptions().iUseWidescreen);
        }
        setSlotTexts(mScreenSlot, kOption_Screen);
    }
    PC_HOOK(options_game_screen, this);     // PC: entry "7" becomes the performance overlay's toggle (pc/options.cpp)
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onGainFocus__19cFEStateOptionsGameP8cUIState);
#ifdef SKIP_ASM
// Not cFEState's, which would put the menu back on the row it was left on.
void cFEStateOptionsGame::onGainFocus(cUIState* pPrevState)
{
    cUIState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onPopupEvent__19cFEStateOptionsGameP8cUIStateUi);
#ifdef SKIP_ASM
// Takes the answers of this screen's popups: the reset, the screen position and the video calibration.
void cFEStateOptionsGame::onPopupEvent(cUIState* popup, unsigned int event)
{
    cBEOptionInterface* options = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
    switch (event) {
    case kONPOPUPCREATE:
        break;
    case kONPOPUPDESTROY:
        if (popup->getHashName() == GetHashValue32("111resetopts")) {
            if (popup->getData(2)) {
                options->defaultGame();
                cFEStateOptions::gameChangedFlag = 1;
                updateWidget();
                cAudioInterface::bxAudio()->OpenSpeechLanguage(1);
            }
        } else if (popup->getHashName() == GetHashValue32("24screen_position")) {
            if (popup->getData(2)) {
                int hzOffset = (int)popup->getData(0);
                int vtOffset = (int)popup->getData(1);
                cFEStateOptions::gameChangedFlag = 1;
                cBEOptionInterface::mOption.iHzDelta = hzOffset;
                cBEOptionInterface::mOption.iVtDelta = vtOffset;
            } else {
                GrMan->SetScreenOffset(options->getOptions().iHzDelta, options->getOptions().iVtDelta);
            }
        } else if (popup->getHashName() == cFEPopupVideoCalibration::kStateID) {
            if (popup->getData(2)) {
                options->defaultGame();
                cFEStateOptions::gameChangedFlag = 1;
                updateWidget();
            }
        }
        options->submit();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetMenu__19cFEStateOptionsGameP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cFEStateOptionsGame::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    return event != cUIMenu::kONMISC ? cUIMenu::kREPLY_DEFAULT : cUIMenu::kREPLY_PLAYEVENT;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetPair__19cFEStateOptionsGameP7cUIPairUi);
#ifdef SKIP_ASM
int cFEStateOptionsGame::onWidgetPair(cUIPair* pair, unsigned int event)
{
    return event ? cUIMenu::kREPLY_PLAYEVENT : cUIMenu::kREPLY_NOTHING;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetEvent__19cFEStateOptionsGameP8cUIThingUi);
#ifdef SKIP_ASM
// Opens the popups, applies a changed row at once, and on the way back commits the options.
void cFEStateOptionsGame::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (widget == 0)
        return;
    cBEOptionInterface* options = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
    switch (event) {
    case kONOPTION: {
        cFEPopupOptionReset* popup = new ("cFEPopupOptionReset", 0x100, 0) cFEPopupOptionReset(mpEngine, this);
        mpEngine->mStateStack.pushPopup(popup);
        break;
    }
    case kONNEXT:
        if (PC_HOOK_HANDLED(options_game_select, this, widget))
            break;                          // PC: entry "7" toggles the performance overlay (pc/options.cpp)
        if (widget->getHashName() == GetHashValue32("6")) {
            cFEPopupScreenPos* popup = new ("cFEPopupScreenPos", 0x100, 0) cFEPopupScreenPos(mpEngine, this);
            mpEngine->mStateStack.pushPopup(popup);
        } else if (widget->getHashName() == GetHashValue32("7")) {
            cFEPopupVideoCalibration* popup = new ("cFEPopupVideoCalibration", 0x100, 0)
                    cFEPopupVideoCalibration(mpEngine, this);
            mpEngine->mStateStack.pushPopup(popup);
        }
        break;
    case kONPREV: {
        options->submit();
        SSXApp->activateBEOptions();
        SSXApp->getFELocale()->setLanguage(cBEOptionInterface::mOption.iLanguage);
        mpScreen->getRootGroup()->updateLocale();
        cUIState* prevState = mpEngine->mpCustom->getPrevState(this, widget->getMiscData());
        if (prevState != 0)
            mpEngine->mStateStack.push(prevState);
        break;
    }
    case kONCHANGE:
        if (mLanguageSlot >= 0
            && widget->getHashName() == GetHashValue32(listBoxNameTable[mLanguageSlot])) {
            options->setLanguage(((cUIListBox*)widget)->getCurrentEntryData());
            SSXApp->getFELocale()->setLanguage(((cUIListBox*)widget)->getCurrentEntryData());
            mpScreen->getRootGroup()->updateLocale();
            cAudioInterface::bxAudio()->OpenSpeechLanguage(1);
        }
        if (mSpeedSlot >= 0
            && widget->getHashName() == GetHashValue32(listBoxNameTable[mSpeedSlot])) {
            options->setUseMetricUnits(((cUIListBox*)widget)->getCurrentEntryIndex());
        }
        if (mScreenSlot >= 0
            && widget->getHashName() == GetHashValue32(listBoxNameTable[mScreenSlot])) {
            options->setUseWidescreen(((cUIListBox*)widget)->getCurrentEntryIndex());
        }
        SSXApp->activateBEOptions();
        cFEStateOptions::gameChangedFlag = 1;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", updateWidget__19cFEStateOptionsGame);
#ifdef SKIP_ASM
// Shows the options in the rows again and applies them, after a reset.
void cFEStateOptionsGame::updateWidget()
{
    cBEOptionInterface* options = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
    if (mLanguageSlot >= 0) {
        cUIListBox* listBox = (cUIListBox*)getSlotObject(listBoxNameTable, mLanguageSlot);
        if (listBox != 0) {
            listBox->setCurrentEntryByIndex(options->getOptions().iLanguage);
            SSXApp->getFELocale()->setLanguage(listBox->getCurrentEntryData());
            mpScreen->getRootGroup()->updateLocale();
        }
    }
    if (mSpeedSlot >= 0) {
        cUIListBox* listBox = (cUIListBox*)getSlotObject(listBoxNameTable, mSpeedSlot);
        if (listBox != 0)
            listBox->setCurrentEntryByIndex(options->getOptions().iUseMetricUnits);
    }
    if (mScreenSlot >= 0) {
        cUIListBox* listBox = (cUIListBox*)getSlotObject(listBoxNameTable, mScreenSlot);
        if (listBox != 0)
            listBox->setCurrentEntryByIndex(options->getOptions().iUseWidescreen);
    }
    GrMan->SetScreenOffset(options->getOptions().iHzDelta, options->getOptions().iVtDelta);
    SSXApp->activateBEOptions();
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", __20cFEStateOptionsSoundP9cUIEngine);
#ifdef SKIP_ASM
cFEStateOptionsSound::cFEStateOptionsSound(cUIEngine* engine) : cFEState(engine)
{
    mHashName = kFESTATE_OPTIONS_SOUND;
    cFEStateOptions::soundChangedFlag = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onCreateScreen__20cFEStateOptionsSound);
#ifdef SKIP_ASM
// The online path has its own background and one more row, 7: voice chat.
void cFEStateOptionsSound::onCreateScreen()
{
    cUIScreen* screen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("141advsettings"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    updateWidget();
    int online = cFEStateNet::fePath == cFEStateNet::kFEPathOnline;
    cUIThing* onlineGroup = mpScreen->getObjectByHashName(GetHashValue32("ongroup"));
    if (onlineGroup != 0) {
        onlineGroup->setVisible(online);
    }
    cUIThing* offlineGroup = mpScreen->getObjectByHashName(GetHashValue32("fegroup"));
    if (offlineGroup != 0) {
        offlineGroup->setVisible(!online);
    }
    cUIThing* voiceChatRow = mpScreen->getObjectByHashName(GetHashValue32("7"));
    if (voiceChatRow != 0) {
        voiceChatRow->setVisible(online);
        voiceChatRow->setStatic(!online);
    }
    PC_HOOK(options_sound_screen, this);    // PC: entry "7" is the music order's row (pc/options.cpp)
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onPopupEvent__20cFEStateOptionsSoundP8cUIStateUi);
#ifdef SKIP_ASM
// The reset popup's answer. Even a "no" marks the options as changed.
void cFEStateOptionsSound::onPopupEvent(cUIState* popup, unsigned int event)
{
    cBEOptionInterface* options = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
    switch (event) {
    case kONPOPUPCREATE:
        break;
    case kONPOPUPDESTROY:
        if (popup->getHashName() == GetHashValue32("111resetopts")) {
            if (popup->getData(2)) {
                options->defaultSound();
                setSoundMode(cBEOptionInterface::mOption.iSoundMode);
                cAudioInterface::bxAudio()->ApplyMusicVolume(options->getOptions().iRadioBigVolume);
                cAudioInterface::bxAudio()->SetSFXVolume(options->getOptions().iSFXVolume);
                cAudioInterface::bxAudio()->ApplySpeechVolume(options->getOptions().iCharVolume);
                cAudioInterface::bxAudio()->SetDJSpeech(options->getOptions().iUseDJSpeech != 0);
                cAudioInterface::bxAudio()->SetArcadeSFX(options->getOptions().iUseArcadeSFX != 0);
                updateWidget();
            }
            cFEStateOptions::soundChangedFlag = 1;
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onGainFocus__20cFEStateOptionsSoundP8cUIState);
#ifdef SKIP_ASM
// Not cFEState's, which would put the menu back on the row it was left on.
void cFEStateOptionsSound::onGainFocus(cUIState* pPrevState)
{
    cUIState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetMenu__20cFEStateOptionsSoundP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cFEStateOptionsSound::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    switch (event) {
    case cUIMenu::kONMISC:
        return cUIMenu::kREPLY_PLAYEVENT;
    case cUIMenu::kONNEXT:
        return cUIMenu::kREPLY_NOTHING;
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetPair__20cFEStateOptionsSoundP7cUIPairUi);
#ifdef SKIP_ASM
int cFEStateOptionsSound::onWidgetPair(cUIPair* pair, unsigned int event)
{
    return event ? cUIMenu::kREPLY_PLAYEVENT : cUIMenu::kREPLY_NOTHING;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetEvent__20cFEStateOptionsSoundP8cUIThingUi);
#ifdef SKIP_ASM
// Applies a changed row at once (rows: speakers, music, effects, speech, DJ, arcade effects, voice chat), and on the
// way back commits the options.
void cFEStateOptionsSound::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (widget == 0)
        return;
    cBEOptionInterface* options = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
    switch (event) {
    case kONNEXT:
        break;
    case kONOPTION: {
        cFEPopupOptionReset* popup = new ("cFEPopupOptionReset", 0x100, 0) cFEPopupOptionReset(mpEngine, this);
        mpEngine->mStateStack.pushPopup(popup);
        break;
    }
    case kONPREV: {
        options->submit();
        cAudioInterface::bxAudio()->ApplyMusicVolume(options->getOptions().iRadioBigVolume);
        cAudioInterface::bxAudio()->SetSFXVolume(options->getOptions().iSFXVolume);
        cAudioInterface::bxAudio()->ApplySpeechVolume(options->getOptions().iCharVolume);
        cAudioInterface::bxAudio()->SetDJSpeech(options->getOptions().iUseDJSpeech != 0);
        cAudioInterface::bxAudio()->SetArcadeSFX(options->getOptions().iUseArcadeSFX != 0);
        cUIState* prevState = mpEngine->mpCustom->getPrevState(this, widget->getMiscData());
        if (prevState != 0)
            mpEngine->mStateStack.push(prevState);
        break;
    }
    case kONCHANGE:
        if (PC_HOOK_HANDLED(options_sound_change, this, widget))
            break;                          // PC: entry "7" sets the music order (pc/options.cpp)
        if (widget->getHashName() == GetHashValue32("1lb")) {
            options->setSoundMode(((cUIListBox*)widget)->getCurrentEntryData());
            setSoundMode(((cUIListBox*)widget)->getCurrentEntryData());
        } else if (widget->getHashName() == GetHashValue32("2sl")) {
            options->setRadioBigVolume(((cUISlider*)widget)->getValue());
            cAudioInterface::bxAudio()->ApplyMusicVolume(options->getOptions().iRadioBigVolume);
        } else if (widget->getHashName() == GetHashValue32("3sl")) {
            options->setSFXVolume(((cUISlider*)widget)->getValue());
            cAudioInterface::bxAudio()->SetSFXVolume(options->getOptions().iSFXVolume);
        } else if (widget->getHashName() == GetHashValue32("4sl")) {
            options->setCharacterVolume(((cUISlider*)widget)->getValue());
            cAudioInterface::bxAudio()->ApplySpeechVolume(options->getOptions().iCharVolume);
        } else if (widget->getHashName() == GetHashValue32("5lb")) {
            options->setUseDJSpeechSFX(((cUIListBox*)widget)->getCurrentEntryData());
            cAudioInterface::bxAudio()->SetDJSpeech(options->getOptions().iUseDJSpeech != 0);
        } else if (widget->getHashName() == GetHashValue32("6lb")) {
            options->setUseArcadeSFX(((cUIListBox*)widget)->getCurrentEntryData());
            cAudioInterface::bxAudio()->SetArcadeSFX(options->getOptions().iUseArcadeSFX != 0);
        }
        bool online = cFEStateNet::fePath == cFEStateNet::kFEPathOnline;
        if (online && widget->getHashName() == GetHashValue32("7lb"))
            options->setUseVOIP(((cUIListBox*)widget)->getCurrentEntryData());
        cFEStateOptions::soundChangedFlag = 1;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", updateWidget__20cFEStateOptionsSound);
#ifdef SKIP_ASM
// Fills the rows from the options and applies them.
void cFEStateOptionsSound::updateWidget()
{
    enum { kNumVolumes = 12 };
    cBEOptionInterface* options = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
    cUIListBox* speakers = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("1lb"));
    if (speakers != 0) {
        speakers->deleteAllEntries();
        speakers->addEntryByStringID(GetHashValue32("kT_20SpeakerStereo"), (void*)kSpeakerStereo);
        speakers->addEntryByStringID(GetHashValue32("kT_20SpeakerSurround"), (void*)kSpeakerSurround);
        speakers->addEntryByStringID(GetHashValue32("kT_20SpeakerMono"), (void*)kSpeakerMono);
        speakers->addEntryByStringID(GetHashValue32("kT_20SpeakerDTS"), (void*)kSpeakerDTS);
        unsigned char index;
        if (speakers->getEntryByData(cAudioInterface::bxAudio()->GetCurrentSoundMode(), &index))
            speakers->setCurrentEntryByIndex(index);
    }
    cUISlider* musicVolume = (cUISlider*)mpScreen->getObjectByHashName(GetHashValue32("2sl"));
    if (musicVolume != 0) {
        musicVolume->setNumValues(kNumVolumes);
        musicVolume->setValue(options->getOptions().iRadioBigVolume);
        cAudioInterface::bxAudio()->ApplyMusicVolume(options->getOptions().iRadioBigVolume);
    }
    cUISlider* sfxVolume = (cUISlider*)mpScreen->getObjectByHashName(GetHashValue32("3sl"));
    if (sfxVolume != 0) {
        sfxVolume->setNumValues(kNumVolumes);
        sfxVolume->setValue(options->getOptions().iSFXVolume);
        cAudioInterface::bxAudio()->SetSFXVolume(options->getOptions().iSFXVolume);
    }
    cUISlider* speechVolume = (cUISlider*)mpScreen->getObjectByHashName(GetHashValue32("4sl"));
    if (speechVolume != 0) {
        speechVolume->setNumValues(kNumVolumes);
        speechVolume->setValue(options->getOptions().iCharVolume);
        cAudioInterface::bxAudio()->ApplySpeechVolume(options->getOptions().iCharVolume);
    }
    cUIListBox* djSpeech = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("5lb"));
    if (djSpeech != 0) {
        djSpeech->deleteAllEntries();
        djSpeech->addEntryByStringID(GetHashValue32("kT_CMNOff"), (void*)0);
        djSpeech->addEntryByStringID(GetHashValue32("kT_CMNOn"), (void*)1);
        unsigned char index;
        if (djSpeech->getEntryByData(options->getOptions().iUseDJSpeech, &index))
            djSpeech->setCurrentEntryByIndex(index);
        cAudioInterface::bxAudio()->SetDJSpeech(options->getOptions().iUseDJSpeech != 0);
    }
    cUIListBox* arcadeSFX = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("6lb"));
    if (arcadeSFX != 0) {
        arcadeSFX->deleteAllEntries();
        arcadeSFX->addEntryByStringID(GetHashValue32("kT_CMNOff"), (void*)0);
        arcadeSFX->addEntryByStringID(GetHashValue32("kT_CMNOn"), (void*)1);
        unsigned char index;
        if (arcadeSFX->getEntryByData(options->getOptions().iUseArcadeSFX, &index))
            arcadeSFX->setCurrentEntryByIndex(index);
        cAudioInterface::bxAudio()->SetArcadeSFX(options->getOptions().iUseArcadeSFX != 0);
    }
    bool online = cFEStateNet::fePath == cFEStateNet::kFEPathOnline;
    if (online) {
        cUIListBox* voiceChat = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("7lb"));
        if (voiceChat != 0) {
            voiceChat->deleteAllEntries();
            voiceChat->addEntryByStringID(GetHashValue32("kT_CMNOff"), (void*)0);
            voiceChat->addEntryByStringID(GetHashValue32("kT_CMNOn"), (void*)1);
            unsigned char index;
            if (voiceChat->getEntryByData(options->getOptions().iUseVOIP, &index))
                voiceChat->setCurrentEntryByIndex(index);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", setSoundMode__20cFEStateOptionsSoundUi);
#ifdef SKIP_ASM
// Switches the speaker mode (kSpeaker...). When the sound manager says it must, the whole audio system starts again
// with the settings and the music state it had.
void cFEStateOptionsSound::setSoundMode(unsigned int mode)
{
    int audioMode;
    switch (mode) {
    case kSpeakerSurround:
        audioMode = keSOUNDDEF_MODE_DOLBYSURROUND;
        break;
    case kSpeakerMono:
        audioMode = keSOUNDDEF_MODE_MONO;
        break;
    case kSpeakerDTS:
        audioMode = 3;
        break;
    case kSpeakerStereo:
    default:
        audioMode = keSOUNDDEF_MODE_STEREO;
        break;
    }
    if (cAudioInterface::bxAudio()->SetMode(audioMode) == keSOUNDMANAGER_SETMODE_RESTART) {
        float musicVolume = cAudioInterface::bxAudio()->GetMusicVolumeSetting();
        float sfxVolume = cAudioInterface::bxAudio()->GetSFXVolume();
        float speechVolume = cAudioInterface::bxAudio()->GetSpeechVolumeSetting();
        int djSpeech = cAudioInterface::bxAudio()->mDJSpeech;
        int arcadeSFX = cAudioInterface::bxAudio()->mArcadeSFX;
        int musicState = cAudioInterface::bxAudio()->mMusicState;
        cAudioInterface::bxAudio()->FrontEndPurge();
        SSXAUDIO_DeInit();
        SSXAUDIO_Init(audioMode);
        cAudioInterface::bxAudio()->ApplyMusicVolume((int)musicVolume);
        cAudioInterface::bxAudio()->SetSFXVolume((int)sfxVolume);
        cAudioInterface::bxAudio()->ApplySpeechVolume((int)speechVolume);
        cAudioInterface::bxAudio()->SetDJSpeech(djSpeech);
        cAudioInterface::bxAudio()->SetArcadeSFX(arcadeSFX);
        cAudioInterface::bxAudio()->FrontEndLoad();
        cAudioInterface::bxAudio()->SetMusicState(musicState);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", __18cFEStateOptionsHUDP9cUIEngine);
#ifdef SKIP_ASM
cFEStateOptionsHUD::cFEStateOptionsHUD(cUIEngine* engine) : cFEState(engine)
{
    mHashName = kFESTATE_OPTIONS_HUD;
    cFEStateOptions::hudChangedFlag = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onCreateScreen__18cFEStateOptionsHUD);
#ifdef SKIP_ASM
void cFEStateOptionsHUD::onCreateScreen()
{
    cUIScreen* screen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("21hud_opt"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    updateWidget();
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onGainFocus__18cFEStateOptionsHUDP8cUIState);
#ifdef SKIP_ASM
// Not cFEState's, which would put the menu back on the row it was left on.
void cFEStateOptionsHUD::onGainFocus(cUIState* pPrevState)
{
    cUIState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onPopupEvent__18cFEStateOptionsHUDP8cUIStateUi);
#ifdef SKIP_ASM
void cFEStateOptionsHUD::onPopupEvent(cUIState* popup, unsigned int event)
{
    cBEOptionInterface* options = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
    switch (event) {
    case kONPOPUPCREATE:
        break;
    case kONPOPUPDESTROY:
        if (popup->getHashName() == GetHashValue32("111resetopts")) {
            if (popup->getData(2)) {
                options->defaultHUD();
                updateWidget();
                cFEStateOptions::hudChangedFlag = 1;
            }
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetMenu__18cFEStateOptionsHUDP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cFEStateOptionsHUD::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    switch (event) {
    case cUIMenu::kONMISC:
        return cUIMenu::kREPLY_PLAYEVENT;
    case cUIMenu::kONNEXT:
        return cUIMenu::kREPLY_NOTHING;
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetEvent__18cFEStateOptionsHUDP8cUIThingUi);
#ifdef SKIP_ASM
// The menu's rows are pictures of the HUD: only the chosen one shows, and choosing sets the option at once.
void cFEStateOptionsHUD::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (widget == 0)
        return;
    cBEOptionInterface* options = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
    switch (event) {
    case kONOPTION: {
        cFEPopupOptionReset* popup = new ("cFEPopupOptionReset", 0x100, 0) cFEPopupOptionReset(mpEngine, this);
        mpEngine->mStateStack.pushPopup(popup);
        break;
    }
    case kONPREV: {
        options->submit();
        cUIState* prevState = mpEngine->mpCustom->getPrevState(this, widget->getMiscData());
        if (prevState != 0)
            mpEngine->mStateStack.push(prevState);
        break;
    }
    case kONGAINFOCUS:
        widget->setVisible(1);
        cFEStateOptions::hudChangedFlag = 1;
        cBEOptionInterface::mOption.iHUDDetail = (unsigned char)widget->getMiscData();
        break;
    case kONLOSEFOCUS:
        if (widget->getHashName() == GetHashValue32("1") || widget->getHashName() == GetHashValue32("2")
            || widget->getHashName() == GetHashValue32("3")) {
            widget->setVisible(0);
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", updateWidget__18cFEStateOptionsHUD);
#ifdef SKIP_ASM
// Numbers the menu's three pictures, and shows and selects the one of the current setting.
void cFEStateOptionsHUD::updateWidget()
{
    cBEOptionInterface* options = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
    char name[] = "1";
    cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("Menu"));
    if (menu != 0) {
        for (int i = 0; i < 3; i++) {
            name[0] = '1' + i;
            cUIThing* picture = menu->getObjectByHashName(GetHashValue32(name));
            if (picture != 0) {
                picture->setMiscData(i);
                if (i == options->getOptions().iHUDDetail) {
                    picture->setVisible(1);
                    menu->setSelectedByIndex(i);
                } else {
                    picture->setVisible(0);
                }
            }
        }
        menu->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", __25cFEStateOptionsControllerP9cUIEngine);
#ifdef SKIP_ASM
cFEStateOptionsController::cFEStateOptionsController(cUIEngine* engine) : cFEState(engine)
{
    mHashName = kFESTATE_OPTIONS_CONTROLLER;
    mVibrateOn = 0;
    cFEStateOptions::controllerChangedFlag = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onCreateScreen__25cFEStateOptionsController);
#ifdef SKIP_ASM
// Rows 1 and 2: vibration of pad 1 and 2; rows 3 and 4: their button layouts.
void cFEStateOptionsController::onCreateScreen()
{
    cUIScreen* screen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("22control"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    mTimer[1] = 0;
    mTimer[0] = 0;
    cUIListBox* listBox = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("1lb"));
    if (listBox != 0) {
        listBox->addEntryByStringID(GetHashValue32("kT_CMNOff"), (void*)0);
        listBox->addEntryByStringID(GetHashValue32("kT_CMNOn"), (void*)1);
    }
    listBox = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("2lb"));
    if (listBox != 0) {
        listBox->addEntryByStringID(GetHashValue32("kT_CMNOff"), (void*)0);
        listBox->addEntryByStringID(GetHashValue32("kT_CMNOn"), (void*)1);
    }
    listBox = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("3lb"));
    if (listBox != 0) {
        listBox->addEntryByStringID(GetHashValue32("kT_20PresetDefault"), (void*)0);
        listBox->addEntryByStringID(GetHashValue32("kT_OVRCMNPro"), (void*)1);
    }
    listBox = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("4lb"));
    if (listBox != 0) {
        listBox->addEntryByStringID(GetHashValue32("kT_20PresetDefault"), (void*)0);
        listBox->addEntryByStringID(GetHashValue32("kT_OVRCMNPro"), (void*)1);
    }
    vibratePad(0, 0.0f, 0.0f);
    vibratePad(1, 0.0f, 0.0f);
    updateWidget();
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onDestroyScreen__25cFEStateOptionsController);
#ifdef SKIP_ASM
void cFEStateOptionsController::onDestroyScreen()
{
    vibratePad(0, 0.0f, 0.0f);
    vibratePad(1, 0.0f, 0.0f);
    cUIState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onPopupEvent__25cFEStateOptionsControllerP8cUIStateUi);
#ifdef SKIP_ASM
// Stops both pads while the reset popup is open, and takes its answer.
void cFEStateOptionsController::onPopupEvent(cUIState* popup, unsigned int event)
{
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    switch (event) {
    case kONPOPUPCREATE:
        vibratePad(0, 0.0f, 0.0f);
        vibratePad(1, 0.0f, 0.0f);
        break;
    case kONPOPUPDESTROY:
        if (popup->getHashName() == GetHashValue32("111resetopts")) {
            if (popup->getData(2)) {
                player->defaultCtrl();
                updateWidget();
                cFEStateOptions::controllerChangedFlag = 1;
            }
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetEvent__25cFEStateOptionsControllerP8cUIThingUi);
#ifdef SKIP_ASM
// Applies a changed row at once: turning vibration on lets the pad shake for a second, a layout row shows its picture.
void cFEStateOptionsController::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (widget == 0)
        return;
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    switch (event) {
    case kONOPTION: {
        cFEPopupOptionReset* popup = new ("cFEPopupOptionReset", 0x100, 0) cFEPopupOptionReset(mpEngine, this);
        mpEngine->mStateStack.pushPopup(popup);
        break;
    }
    case kONPREV: {
        player->submit();
        cUIState* prevState = mpEngine->mpCustom->getPrevState(this, widget->getMiscData());
        if (prevState != 0)
            mpEngine->mStateStack.push(prevState);
        break;
    }
    case kONCHANGE:
        if (widget->getHashName() == GetHashValue32("1lb")) {
            player->setUseDualShock(0, ((cUIListBox*)widget)->getCurrentEntryData() != 0);
            if (player->getUseDualShock(0)) {
                vibratePad(0, 10.0f, 10.0f);
                mTimer[0] = kTestVibrationFrames;
                mVibrateOn |= 1;
            } else {
                vibratePad(0, 0.0f, 0.0f);
            }
        } else if (widget->getHashName() == GetHashValue32("2lb")) {
            player->setUseDualShock(1, ((cUIListBox*)widget)->getCurrentEntryData() != 0);
            if (player->getUseDualShock(1)) {
                vibratePad(1, 10.0f, 10.0f);
                mTimer[1] = kTestVibrationFrames;
                mVibrateOn |= 2;
            } else {
                vibratePad(1, 0.0f, 0.0f);
            }
        } else if (widget->getHashName() == GetHashValue32("3lb")) {
            player->setControllerMapping(0, ((cUIListBox*)widget)->getCurrentEntryData());
            displayPadConfig(((cUIListBox*)widget)->getCurrentEntryData() == 0);
        } else if (widget->getHashName() == GetHashValue32("4lb")) {
            player->setControllerMapping(1, ((cUIListBox*)widget)->getCurrentEntryData());
            displayPadConfig(((cUIListBox*)widget)->getCurrentEntryData() == 0);
        }
        cFEStateOptions::controllerChangedFlag = 1;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetMenu__25cFEStateOptionsControllerP7cUIMenuUiUi);
#ifdef SKIP_ASM
// Moving onto a layout row shows that pad's layout.
int cFEStateOptionsController::onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int)
{
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    switch (key) {
    case cUIMenu::kONMISC:
        return cUIMenu::kREPLY_PLAYEVENT;
    case cUIMenu::kSCROLLCHANGE:
        switch (menu->mScrollItemCurrent) {
        case 2:
            displayPadConfig(player->getControllerMapping(0) == 0);
            break;
        case 3:
            displayPadConfig(player->getControllerMapping(1) == 0);
            break;
        }
        break;
    case cUIMenu::kONNEXT:
        return cUIMenu::kREPLY_NOTHING;
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetPair__25cFEStateOptionsControllerP7cUIPairUi);
#ifdef SKIP_ASM
int cFEStateOptionsController::onWidgetPair(cUIPair* pair, unsigned int event)
{
    return event ? cUIMenu::kREPLY_PLAYEVENT : cUIMenu::kREPLY_NOTHING;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", updateWidget__25cFEStateOptionsController);
#ifdef SKIP_ASM
// Shows the settings in the rows again. Retail does not check that a list has the setting: one without it would select
// a row at random.
void cFEStateOptionsController::updateWidget()
{
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    unsigned char index[4];
    cUIListBox* listBox = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("1lb"));
    if (listBox != 0) {
        listBox->getEntryByData(player->getUseDualShock(0), &index[0]);
        listBox->setCurrentEntryByIndex(index[0]);
    }
    listBox = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("2lb"));
    if (listBox != 0) {
        listBox->getEntryByData(player->getUseDualShock(1), &index[1]);
        listBox->setCurrentEntryByIndex(index[1]);
    }
    listBox = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("3lb"));
    if (listBox != 0) {
        listBox->getEntryByData(player->getControllerMapping(0), &index[2]);
        listBox->setCurrentEntryByIndex(index[2]);
        displayPadConfig(player->getControllerMapping(0) == 0);
    }
    listBox = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("4lb"));
    if (listBox != 0) {
        listBox->getEntryByData(player->getControllerMapping(1), &index[3]);
        listBox->setCurrentEntryByIndex(index[3]);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", displayPadConfig__25cFEStateOptionsControlleri);
#ifdef SKIP_ASM
// Shows the picture and text of the default button layout, or of the pro one.
void cFEStateOptionsController::displayPadConfig(int isDefault)
{
    cUIThing* defaultPicture = mpScreen->getObjectByHashName(GetHashValue32(defaultPadPicName));
    if (defaultPicture != 0) {
        defaultPicture->setVisible(isDefault);
    }
    cUIThing* proPicture = mpScreen->getObjectByHashName(GetHashValue32(proPadPicName));
    if (proPicture != 0) {
        proPicture->setVisible(isDefault ^ 1);
    }
    cUIThing* defaultText = mpScreen->getObjectByHashName(GetHashValue32("default text"));
    if (defaultText != 0) {
        defaultText->setVisible(isDefault);
    }
    cUIThing* proText = mpScreen->getObjectByHashName(GetHashValue32("pro text"));
    if (proText != 0) {
        proText->setVisible(isDefault ^ 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onUpdate__25cFEStateOptionsController);
#ifdef SKIP_ASM
// Ends each pad's test vibration when its time is up.
void cFEStateOptionsController::onUpdate()
{
    cUIState::onUpdate();
    if (mVibrateOn & 1) {
        if (mTimer[0] > 0) {
            mTimer[0]--;
        } else {
            mTimer[0] = 0;
            mVibrateOn &= ~1;
            vibratePad(0, 0.0f, 0.0f);
        }
    }
    if (mVibrateOn & 2) {
        if (mTimer[1] > 0) {
            mTimer[1]--;
        } else {
            mTimer[1] = 0;
            mVibrateOn &= ~2;
            vibratePad(1, 0.0f, 0.0f);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", vibratePad__25cFEStateOptionsControlleriff);
#ifdef SKIP_ASM
// Sets a pad's two motors from two strengths, by the scale the race uses. Pads without two motors are left alone.
// Retail calls through a null device when there is no PadCache.
void cFEStateOptionsController::vibratePad(int idx, float x, float y)
{
    signed char pad = idx;
    float scaledX = x * 0.91333336f - 18.518518f;
    float clampedX = 0.0f;
    if (scaledX >= 0.0f) {
        clampedX = scaledX;
    }
    y = y * 0.9916667f;
    cPadDevice* device = 0;
    if (PadCache != 0) {
        device = PadCache->PadDevices[pad];
    }
    if (device->numActuators() == cPadDevice::kDualShockActuators) {
        device->setActuator(0, MaxOf(MaxOf((y - 0.5f) * 0.01f, (clampedX - 2.0f) / kph2cps(35.0f)), 0.0f));
        device->setActuator(1, MaxOf(MaxOf((y - 70.0f) * 0.00625f, (clampedX - 100.0f) / 5000.0f), 0.0f));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", __23cFEStateOptionsSaveLoadP9cUIEngine);
#ifdef SKIP_ASM
cFEStateOptionsSaveLoad::cFEStateOptionsSaveLoad(cUIEngine* engine) : cFEState(engine)
{
    mHashName = kFESTATE_OPTIONS_SAVELOAD;
    mSaveLoadCurrentCtrl = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onCreateScreen__23cFEStateOptionsSaveLoad);
#ifdef SKIP_ASM
void cFEStateOptionsSaveLoad::onCreateScreen()
{
    cUIScreen* screen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("25saveload"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetCreate__23cFEStateOptionsSaveLoadP8cUIThing);
#ifdef SKIP_ASM
// Gives each row what it does: the custom interface's next state for it, or kNewGame.
void cFEStateOptionsSaveLoad::onWidgetCreate(cUIThing* widget)
{
    if (widget->getHashName() == GetHashValue32("1saveoptions")) {
        widget->setMiscData(kSaveOptions);
    } else if (widget->getHashName() == GetHashValue32("2loadoptions")) {
        widget->setMiscData(kLoadOptions);
    } else if (widget->getHashName() == GetHashValue32("3loadreplay")) {
        widget->setMiscData(kLoadReplay);
    } else if (widget->getHashName() == GetHashValue32("4new game")) {
        widget->setMiscData(kNewGame);
    } else if (widget->getHashName() == GetHashValue32("3")) {
        widget->setMiscData(0x300);
    } else if (widget->getHashName() == GetHashValue32("2")) {
        widget->setMiscData(0x200);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onPreRender2D__23cFEStateOptionsSaveLoad);
#ifdef SKIP_ASM
// In the lodge, a replay or a new game can't be started.
void cFEStateOptionsSaveLoad::onPreRender2D()
{
    if (gInLodge != 0) {
        cUIThing* row = mpScreen->getObjectByHashName(GetHashValue32("3loadreplay"));
        if (row != 0) {
            DisableTextWidget(row);
        }
        row = mpScreen->getObjectByHashName(GetHashValue32("4new game"));
        if (row != 0) {
            DisableTextWidget(row);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetMenu__23cFEStateOptionsSaveLoadP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cFEStateOptionsSaveLoad::onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int)
{
    int reply = cUIMenu::kREPLY_DEFAULT;
    if (key <= cUIMenu::kONMISC) {
        if (key < cUIMenu::kONOPTION) {
            reply = cUIMenu::kREPLY_DEFAULT;    // (a plain test for the two keys compiles differently)
        } else {
            return cUIMenu::kREPLY_PLAYEVENT;
        }
    }
    return reply;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onPopupEvent__23cFEStateOptionsSaveLoadP8cUIStateUi);
#ifdef SKIP_ASM
// "Create a new file?": a yes clears the player's profile, puts both riders back and goes on to the new profile.
void cFEStateOptionsSaveLoad::onPopupEvent(cUIState* popup, unsigned int event)
{
    switch (event) {
    case kONSCREENPOPUPOPTION0:
        popup->setMiscData(1);
        mpEngine->mStateStack.pop(1);
        break;
    case kONSCREENPOPUPOPTION1:
        popup->setMiscData(0);
        mpEngine->mStateStack.pop(1);
        break;
    case kONPOPUPCREATE:
        break;
    case kONPOPUPDESTROY: {
        if (popup->getMiscData() == 0) {
            break;
        }
        int userNum = getUserNum();
        if (userNum < 0) {
            userNum = 0;
        }
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        player->setPlayerName(userNum, "");
        player->submit();
        cBE::getBE()->newProfile(userNum);
        cFERider* rider = SSXApp->RealFE->mRiderManager.getHuman1(0);
        rider->purge();
        rider->init(0, 4, 0);
        rider = SSXApp->RealFE->mRiderManager.getHuman1(1);
        rider->purge();
        rider->init(1, 0, 0);
        cUIState* nextState = mpEngine->mpCustom->getNextState(this, (1 << mSaveLoadCurrentCtrl) | 0x100);
        if (nextState != 0) {
            mpEngine->mStateStack.push(nextState);
        }
        int frame = mpScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
        if (frame != cUIScreen::kNoFrame) {
            mpScreen->playFrame(frame, 1);
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetEvent__23cFEStateOptionsSaveLoadP8cUIThingUi);
#ifdef SKIP_ASM
void cFEStateOptionsSaveLoad::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (widget == 0)
        return;
    switch (event) {
    case kONNEXT: {
        unsigned int action = widget->getMiscData();
        widget->setMiscData(kNewGame);
        if (action == kNewGame) {
            mSaveLoadCurrentCtrl = getCurrentCtrl();
            unsigned short* question =
                SSXApp->getFELocale()->getStringByHash(GetHashValue32("kT_HELPCreateNewFilePrompt"));
            cFEPopupConfirm* popup =
                new ("cFEPopupConfirm", 0x100, 0) cFEPopupConfirm(mpEngine, this, question, 0, 0, 0, 0, 0);
            popup->setDefaultButton(1);
            popup->setMiscData(0);
            mpEngine->mStateStack.pushPopup(popup);
        } else {
            if (action > kNewGame) {
                action |= 1 << getCurrentCtrl();
            }
            cUIState* nextState = mpEngine->mpCustom->getNextState(this, action);
            if (nextState != 0) {
                mpEngine->mStateStack.push(nextState);
            }
        }
        break;
    }
    case kONPREV: {
        cUIState* prevState = mpEngine->mpCustom->getPrevState(this, widget->getMiscData());
        if (prevState != 0) {
            mpEngine->mStateStack.push(prevState);
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", __27cFEStateOptionsDeviceSelectP9cUIEngineiii);
#ifdef SKIP_ASM
// type: a cFEMemCard::kTYPE_...; isOnline: opened from the online menus, which also decides where "done" leads.
cFEStateOptionsDeviceSelect::cFEStateOptionsDeviceSelect(cUIEngine* engine, int type, int isSave, int isOnline)
    : cFEMemCard(engine, type)
{
    mbOnline = isOnline;
    mHashName = kFESTATE_OPTIONS_DEVICESELECT;
    mIsSaveScreen = isSave;
    mIsHidden = 0;
    mbChoseToSave = 0;
    if (isSave == 0) {
        SSXApp->getMCManager()->mPollForFullCard = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onCreateScreen__27cFEStateOptionsDeviceSelect);
#ifdef SKIP_ASM
// One screen for three uses: load a replay (four files on the card), save the options, load them (one file).
void cFEStateOptionsDeviceSelect::onCreateScreen()
{
    cUIScreen* screen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("120MCselect"), 0);
    mpScreen = screen;
    if (screen == 0) {
        return;
    }
    screen->playFrame(0, 0);
    cUIText* text;
    text = getText("btext3");
    text->setVisible(0);
    text = getText("btext3a");
    text->setVisible(0);
    unsigned short* title;
    if (mType == kTYPE_REPLAY) {
        title = getString("kT_TITLELoadReplay");
        text = getText("btext3a");
        text->setVisible(1);
        text = getText("helprelay ps2");
        getText("ps2sq")->setVisible(0);
        text->setVisible(1);
        text = getText("btext5");
        text->setVisible(0);
    } else if (mIsSaveScreen != 0) {
        title = getString("kT_TITLESaveOptions");
        text = getText("btext3");
        text->setVisible(1);
        text = getText("helpsave ps2");
        text->setVisible(1);
    } else {
        title = getString("kT_TITLELoadOptions");
        text = getText("btext3a");
        text->setVisible(1);
        text = getText("helpload ps2");
        getText("ps2sq")->setVisible(0);
        text->setVisible(1);
        text = getText("btext5");
        text->setVisible(0);
    }
    getText("title_Save Load")->setUnicodeString(title);
    getText("1percentage")->setAsciiString("");
    getText("Memory card text")->setAsciiString("");
    unsigned short* emptySlot = getString("kT_MEMEmpty");
    char name[32];
    for (int i = 1; i < 5; i++) {
        sprintf(name, "%dmemory card", i);
        text = getText(name);
        text->setMiscData(i - 1);
        text->setUnicodeString(emptySlot);
        text->mStaticColour = gStaticColour;
        text->setUseStaticColour(1);
        if (mType != kTYPE_REPLAY && i >= 2) {
            text->setStatic(1);
            text->setVisible(0);
            sprintf(name, "%d", i);
            text = getText(name);
            text->setVisible(0);
            text->setAsciiString(name);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetMenu__27cFEStateOptionsDeviceSelectP7cUIMenuUiUi);
#ifdef SKIP_ASM
// Accepting or deleting makes no sound when the chosen card can't be used.
int cFEStateOptionsDeviceSelect::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    cMCOverlayManager* manager = SSXApp->getMCManager();
    switch (event) {
    case cUIMenu::kONOPTION:
        if (mIsSaveScreen != 0 && manager->mpMemCard->IsActionable(manager->mSelectedDevice)) {
            return cUIMenu::kREPLY_DEFAULT;
        }
    case cUIMenu::kONNEXT:
        if (!manager->mpMemCard->IsActionable(manager->mSelectedDevice)) {
            return cUIMenu::kREPLY_PLAYEVENT;
        }
        break;
    case cUIMenu::kONMISC:
        return cUIMenu::kREPLY_PLAYEVENT;
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", onWidgetEvent__27cFEStateOptionsDeviceSelectP8cUIThingUi);
#ifdef SKIP_ASM
// Accept saves or loads the chosen file, option deletes it (on the save screen), back stops what the card is doing.
void cFEStateOptionsDeviceSelect::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    cMCOverlayManager* manager = SSXApp->getMCManager();
    switch (event) {
    case kONNEXT: {
        if (widget == 0)
            return;
        if (mIsProcessing != 0)
            return;
        mbChoseToSave = 1;
        int screenStatus = mScreenStatus;
        if (screenStatus != kDISPLAY_ON)
            return;
        if (mMainButtonActive == 0)
            return;
        int slot = widget->getMiscData();
        mSlot = slot;
        manager->mFileCursor = slot;
        if (mType == kTYPE_GAMEOPTIONS && mIsSaveScreen != 0) {
            manager->writeSetFileType(kMCFileType_Settings, -1);
            mIsSavePressed = 1;
            mIsProcessing = 1;
            mState = screenStatus;          // kSAVING: retail reuses the register that holds kDISPLAY_ON, also 3
            displayStatusPopup();
        } else if (mType == kTYPE_REPLAY) {
            if (manager->mpMemCard->HasFileName(mSlot)) {
                manager->readSetFileType(kMCFileType_Replay);
                confirmLoad();
            } else {
                displayStatusPopup();
            }
        } else {
            if (manager->mpMemCard->HasFileName(mSlot)) {
                manager->readSetFileType(kMCFileType_Settings);
                confirmLoad();
            } else {
                displayStatusPopup();
            }
        }
        break;
    }
    case kONPREV: {
        mbChoseToSave = 0;
        cMCOverlayManager* mcManager = SSXApp->getMCManager();
        if (mIsProcessing == true)
            return;
        if (mState == kDONE)
            return;
        mIsCancelPressed = 1;
        if (mState == kSTART || mState == kSKIP || mState == kCHECKING) {
            mcManager->SetState(kMCOverlay_Idle);
        }
        mState = kDONE;
        break;
    }
    case kONOPTION: {
        if (mIsProcessing == true)
            return;
        if (mState == kDONE)
            return;
        if (mIsSaveScreen == 0)
            return;
        cMCOverlayManager* mcManager = SSXApp->getMCManager();
        if (!mcManager->mpMemCard->IsActionable(mcManager->mSelectedDevice))
            return;
        int slot = widget->getMiscData();
        mSlot = slot;
        mcManager->mFileCursor = slot;
        if (mState != kCHECKING)
            return;
        if (mcManager->mpMemCard->HasFileName(mSlot)) {
            mIsProcessing = 1;
            mState = kDELETING;
            mcManager->SetAction(kMCOVAction_LoadSave);
            mcManager->SetState(kMCOverlay_DeleteConfirm);
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", hideActionButtons__27cFEStateOptionsDeviceSelectb);
#ifdef SKIP_ASM
// Accept, and on the save screen delete too.
void cFEStateOptionsDeviceSelect::hideActionButtons(bool hide)
{
    if (mIsHidden == hide)
        return;
    int show = !hide;
    getText("ps2x")->setVisible(show);
    if (mIsSaveScreen != 0) {
        getText("btext3")->setVisible(show);
        getText("btext5")->setVisible(show);
        getText("ps2sq")->setVisible(show);
    } else {
        getText("btext3a")->setVisible(show);
    }
    mIsHidden = hide;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", hideDeleteButton__27cFEStateOptionsDeviceSelectb);
#ifdef SKIP_ASM
void cFEStateOptionsDeviceSelect::hideDeleteButton(bool hide)
{
    if (mIsSaveScreen != 0) {
        int show = !hide;
        getText("btext5")->setVisible(show);
        getText("ps2sq")->setVisible(show);
    }
    mDeleteButtonActive = !hide;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", hideMainButton__27cFEStateOptionsDeviceSelectbT1);
#ifdef SKIP_ASM
// The accept button: a load screen and a save screen have their own reason to hide it.
void cFEStateOptionsDeviceSelect::hideMainButton(bool hideLoad, bool hideSave)
{
    cUIText* button = getText("ps2x");
    if (mIsSaveScreen != 0) {
        int show = !hideSave;
        getText("btext3")->setVisible(show);
        mMainButtonActive = show;
        button->setVisible(show);
    } else {
        int show = !hideLoad;
        getText("btext3a")->setVisible(show);
        mMainButtonActive = show;
        button->setVisible(show);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", updateDone__27cFEStateOptionsDeviceSelect);
#ifdef SKIP_ASM
// Goes on once: to the loaded replay, back to the online menus, or back.
void cFEStateOptionsDeviceSelect::updateDone()
{
    if (mIsDone == 0) {
        int choice = mType == kTYPE_REPLAY;
        if (mIsCancelPressed == true) {
            choice = 0;
        }
        if (mIsLoadDoneOK == 0) {
            choice = 0;
        }
        if (mbOnline != 0) {
            choice = 2;
        }
        cUIState* prevState = mpEngine->mpCustom->getPrevState(this, choice);
        if (prevState != 0) {
            mpEngine->mStateStack.pushCheck(prevState);
        }
    }
    mIsDone = 1;
}
#endif

//100%
INCLUDE_ASM("fe/festateoptions", displayStatus__27cFEStateOptionsDeviceSelect);
#ifdef SKIP_ASM
// Shows the chosen card and its files. An empty slot can only be chosen to save into, and only the first one.
void cFEStateOptionsDeviceSelect::displayStatus()
{
    cMCOverlayManager* pMC = SSXApp->getMCManager();
    unsigned short ustrDisplay[800];
    if (displayFileOK()) {
        if (!pMC->mpMemCard->IsAvailable1()) {
            callbackDisplayNoCards();
        } else if (mScreenStatus != kDISPLAY_ON) {
            triggerDisplayState(kDISPLAY_ON);
        }
    }
    if (displayFileOK()) {
        unsigned short title[40];
        cUIText* pText;
        int bIsNewSet;
        setMenuHighlight();
        pMC->GetDeviceDisplayString(pMC->mSelectedDevice, ustrDisplay, 800);
        getText("Memory card text")->setUnicodeStringWrap(ustrDisplay);
        mLastSelectedDevice = pMC->mSelectedDevice;
        pText = getText("1percentage");
        pText->setVisible(0);
        bIsNewSet = 0;
        for (int i = 1; i < 5 && (mType == kTYPE_REPLAY || i < 2); i++) {
            char strObj[60];
            sprintf(strObj, "%dmemory card", i);
            pText = getText(strObj);
            pMC->mpMemCard->GetTitleString(i - 1, title);
            pText->setUnicodeString(title);
            if (!pMC->mpMemCard->HasFileName(i - 1) && !pMC->mpMemCard->IsFileSlotDisabled(i - 1)
                && pMC->mpMemCard->IsFormatted()) {
                if (mType == kTYPE_REPLAY) {
                    pText->setUseStaticColour(1);
                    pText->setStatic(1);
                } else if (bIsNewSet == 0 && mIsSaveScreen != 0) {
                    bIsNewSet = 1;
                    pText->setStatic(0);
                    pText->setUseStaticColour(0);
                } else {
                    pText->setUseStaticColour(1);
                    pText->setStatic(1);
                }
            } else if (pMC->mpMemCard->IsActionable(pMC->mSelectedDevice)) {
                if (pMC->mpMemCard->IsFileSlotDisabled(i - 1)) {
                    pText->setStatic(1);
                    pText->setUseStaticColour(1);
                } else {
                    pText->setStatic(0);
                    pText->setUseStaticColour(0);
                }
            } else {
                pText->setUseStaticColour(1);
                pText->setStatic(1);
            }
        }
        if (checkNextAvailableDevice(pMC, pMC->mSelectedDevice, true) == kNoNextDevice) {
            getText("arrow left")->setVisible(0);
        } else {
            getText("arrow left")->setVisible(1);
        }
        if (checkNextAvailableDevice(pMC, pMC->mSelectedDevice, false) == kNoNextDevice) {
            getText("arrow right")->setVisible(0);
        } else {
            getText("arrow right")->setVisible(1);
        }
    }
    if (mScreenStatus != kDISPLAY_ON) {
        for (int i = 1; i < 5 && (mType == kTYPE_REPLAY || i < 2); i++) {
            char strObj[80];
            sprintf(strObj, "%dmemory card", i);
            cUIText* pText = getText(strObj);
            pText->setUseStaticColour(0);
            pText->setStatic(1);
        }
    }
}
#endif
