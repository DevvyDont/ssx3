#include "common.h"
#include "be/beinterface.h"
#include "ui/uiinput.h"
#include "util/locale.h"
#include "fe/festateload.h"
#include "fe/festateoptions.h"
#include "ui/uilistbox.h"
#include "online/onlineevent.h"
#include "ui/uistate.h"
#include "be/beintoption.h"
#include "online/privatemessage.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "ui/uiscreen.h"
#include "ui/uiprogress.h"
#include "ui/uiscrollbar.h"
#include "util/menu.h"
#include "ui/uithing.h"
#include "fe/festatenethelppopup.h"
#include "ui/uimenu.h"
#include "fe/screenpopup.h"
#include "fe/keyboardpopup.h"
#include "be/beintnewrace.h"
#include "ui/uitext.h"
#include "fe/festatelogin.h"
#include "fe/festatenetcreateroompopup.h"
#include "fe/festateauthdnas.h"
#include "fe/festatenetquickmessages.h"
#include "fe/festateonlineagreement.h"
#include "fe/festatereadmessagepopup.h"
#include "fe/festatenetquickplaypopup.h"
#include "fe/festateonlinecharacterselect.h"
#include "fe/festatecreateduplicate.h"
#include "fe/festatechatroom.h"
#include "fe/festatenetchallenge.h"
#include "fe/festatenetaccount.h"
#include "fe/popupinfo.h"
#include "fe/festatestats.h"
#include "fe/festatenetlobby.h"
#include "fe/festatenetcreate.h"
#include "fe/festatenetconfig.h"
#include "fe/festatenetmessenger.h"
#include "fe/festatenet.h"
#include "online/buddyman.h"
#include "online/lobbyman.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "fe/festatenetnews.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festatenetssxworld.h"
#include "util/bxmemcard.h"
#include "be/be.h"
#include "be/beintmission.h"
#include "be/beintstat.h"
#include "online/connman.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/festatecharselect.h"
#include "fe/festaterewards.h"
#include "fe/messagecenter.h"
#include "ui/uistatestack.h"
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int c, int n);
struct cUIScreen;
struct cUIText;
#endif

//100%
INCLUDE_ASM("fe/festatenetquickplaypopup", __25cFEStateNetQuickPlayPopupP9cUIEngineP11cFEStateNet);
#ifdef SKIP_ASM
// PORT: cFEStateNet::cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the quick-match popup state.
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet) with the engine and parent, stores the vtable and mHashName 0x48,
 * and clears mbSearching and the pair, static and list-box widget pointers.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 * @param pParentState  the parent state, the online main menu (On Tour pParentState)
 */
cFEStateNetQuickPlayPopup::cFEStateNetQuickPlayPopup(cUIEngine* pEngine, cFEStateNet* pParentState)
    : cFEStateNet(pEngine, pParentState)
{
    mHashName = 72;
    mbSearching = 0;
    mpRankedPair = 0;
    mpRacePair = 0;
    mpBigAirPair = 0;
    mpSuperpipePair = 0;
    mpSlopestylePair = 0;
    mpStaticRanked = 0;
    mpStaticRace = 0;
    mpStaticBigAir = 0;
    mpStaticSuperpipe = 0;
    mpStaticSlopeStyle = 0;
    mpLBRanked = 0;
    mpLBRace = 0;
    mpLBBigAir = 0;
    mpLBSuperpipe = 0;
    mpLBSlopeStyle = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickplaypopup", onCreateScreen__25cFEStateNetQuickPlayPopup);
#ifdef SKIP_ASM
/**
 * Creates the "233QuickPlayPopup" screen; when it exists, plays it and clears the 32 race-option bytes cBERules_mRules.
 */
void cFEStateNetQuickPlayPopup::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("233QuickPlayPopup"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
        MEM_fill(((char*)&cBERules_mRules), 0, 0x20);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickplaypopup", onUpdate__25cFEStateNetQuickPlayPopup);
#ifdef SKIP_ASM
/**
 * Updates the quick-match popup: while searching, counts miBlinkFrames down, reloading 30 after it reaches 0.
 */
void cFEStateNetQuickPlayPopup::onUpdate()
{
    if (mbSearching != 0) {
        int blinkFrames = (miBlinkFrames)--;
        if (blinkFrames == 0) {
            miBlinkFrames = 30;
        }
    }
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickplaypopup", onWidgetCreate__25cFEStateNetQuickPlayPopupP8cUIThing);
#ifdef SKIP_ASM
/**
 * Binds the quick-match widgets as the screen creates them; every widget is made visible first.
 *
 * "TextOK" becomes mpTextOK; "LBRanked", "LBRace", "LBBigAir", "LBSuperpipe" and "LBSlopeStyle" become yes / no boxes
 * (cFEStateNet::fillOnOffListBox) kept in their mpLB members; the "Static..." labels (setUseStaticColour) and the "...Pair" widgets
 * are kept in their members; "TextSearching" becomes mpTextSearching and is hidden.
 *
 * @param obj  the widget being created (On Tour pWidget)
 */
void cFEStateNetQuickPlayPopup::onWidgetCreate(cUIThing* obj)
{
    int id = obj->mHashName;
    obj->setVisible(1);
    if (id == GetHashValue32("TextOK")) {
        mpTextOK = (cUIText*)obj;
        ((cUIText*)obj)->setUseStaticColour(1);
    } else if (id == GetHashValue32("LBRanked")) {
        this->fillOnOffListBox((cUIListBox*)obj, 1);
        ((cUIListBox*)obj)->setUseStaticColour(true);
        mpLBRanked = (cUIListBox*)obj;
    } else if (id == GetHashValue32("LBRace")) {
        this->fillOnOffListBox((cUIListBox*)obj, 1);
        ((cUIListBox*)obj)->setUseStaticColour(true);
        mpLBRace = (cUIListBox*)obj;
    } else if (id == GetHashValue32("LBBigAir")) {
        this->fillOnOffListBox((cUIListBox*)obj, 1);
        ((cUIListBox*)obj)->setUseStaticColour(true);
        mpLBBigAir = (cUIListBox*)obj;
    } else if (id == GetHashValue32("LBSuperpipe")) {
        this->fillOnOffListBox((cUIListBox*)obj, 1);
        ((cUIListBox*)obj)->setUseStaticColour(true);
        mpLBSuperpipe = (cUIListBox*)obj;
    } else if (id == GetHashValue32("LBSlopeStyle")) {
        this->fillOnOffListBox((cUIListBox*)obj, 1);
        ((cUIListBox*)obj)->setUseStaticColour(true);
        mpLBSlopeStyle = (cUIListBox*)obj;
    } else if (id == GetHashValue32("StaticRanked")) {
        ((cUIText*)obj)->setUseStaticColour(1);
        mpStaticRanked = (cUIThing*)obj;
    } else if (id == GetHashValue32("StaticRace")) {
        ((cUIText*)obj)->setUseStaticColour(1);
        mpStaticRace = (cUIThing*)obj;
    } else if (id == GetHashValue32("StaticBigAir")) {
        ((cUIText*)obj)->setUseStaticColour(1);
        mpStaticBigAir = (cUIThing*)obj;
    } else if (id == GetHashValue32("StaticSuperpipe")) {
        ((cUIText*)obj)->setUseStaticColour(1);
        mpStaticSuperpipe = (cUIThing*)obj;
    } else if (id == GetHashValue32("StaticSlopeStyle")) {
        ((cUIText*)obj)->setUseStaticColour(1);
        mpStaticSlopeStyle = (cUIThing*)obj;
    } else if (id == GetHashValue32("RankedPair")) {
        mpRankedPair = (cUIThing*)obj;
    } else if (id == GetHashValue32("RacePair")) {
        mpRacePair = (cUIThing*)obj;
    } else if (id == GetHashValue32("BigAirPair")) {
        mpBigAirPair = (cUIThing*)obj;
    } else if (id == GetHashValue32("SuperpipePair")) {
        mpSuperpipePair = (cUIThing*)obj;
    } else if (id == GetHashValue32("SlopestylePair")) {
        mpSlopestylePair = (cUIThing*)obj;
    } else if (id == GetHashValue32("TextSearching")) {
        mpTextSearching = (cUIText*)obj;
        obj->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickplaypopup", showOptionsHint__25cFEStateNetQuickPlayPopupi);
#ifdef SKIP_ASM
/**
 * Shows or hides the quick-match popup's "Txt_Options" text and its "ps2Square" button icon.
 *
 * Does nothing until mpScreen exists; each widget found by hash name gets virtual slot 9 with @p show. Callers pass
 * !mbSearching, or 0 while a search runs.
 *
 * @param show  1 to show, 0 to hide
 */
void cFEStateNetQuickPlayPopup::showOptionsHint(int show)
{
    if (mpScreen != 0) {
        cUIThing* text = mpScreen->getObjectByHashName(GetHashValue32("Txt_Options"));
        if (text != 0) {
            text->setVisible(show);
        }
        text = mpScreen->getObjectByHashName(GetHashValue32("ps2Square"));
        if (text != 0) {
            text->setVisible(show);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickplaypopup", fillHelpPopup__25cFEStateNetQuickPlayPopupP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the help popup for the quick-match popup (cFEStateNetQuickPlayPopup's vtable slot 25).
 *
 * Sets 4 help options (cFEStateNetHelpPopup::setNumHelpOptions), the title "kT_HELP233QuickMatchup" (popup + 0x54), the description
 * "kT_HELP233QuickMatchupMessage" and the options "Change", "Toggle" and "Select highlight" and "Previous" with icons
 * 3, 4, 0, 1 (cFEStateNetHelpPopup::setOption).
 *
 * @param popup  the help popup to fill
 */
void cFEStateNetQuickPlayPopup::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(4);
    popup->muiScreenName = GetHashValue32("kT_HELP233QuickMatchup");
    popup->setDescription(0, GetHashValue32("kT_HELP233QuickMatchupMessage"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), 3);
    popup->setOption(1, GetHashValue32("kT_HELPCmnToggleHighlight"), 4);
    popup->setOption(2, GetHashValue32("kT_HELPCmnSelectHighlight"), 0);
    popup->setOption(3, GetHashValue32("kT_HELPCmnPrevious"), 1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickplaypopup", onWidgetEvent__25cFEStateNetQuickPlayPopupP8cUIThingUi);
#ifdef SKIP_ASM
extern "C" void setOptionsLocked__25cFEStateNetQuickPlayPopupi(cFEStateNetQuickPlayPopup* self, int a1);




/**
 * Handles the quick-match popup: OK starts or aborts the search, back aborts or closes.
 *
 * kONNEXT on mpTextOK: while searching, shows "kT_233AbortingQuickmatch", makes OK static and aborts (cFEStateNetQuickPlayPopup::showOptionsHint(..,
 * 0), LobbyMan::cancelQuickMatch); otherwise clears mbQuickMatchTimeout, sets mbSearching, stores the ranked choice in the network
 * options (committed), sets no AI riders, copies the five boxes into miSearchOptions and starts the search
 * (LobbyMan::startQuickMatch with mCurrentCtrl), shows "TextSearching", relabels OK "kT_BTNCancel", sets miBlinkFrames 30 and locks
 * the options (cFEStateNetQuickPlayPopup::setOptionsLocked(.., 1)). kONPREV aborts the same way while searching, else tells the parent 0x14.
 * kONOPTION reaches the cFEStateNet handler only while not searching; the rest always do.
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateNetQuickPlayPopup::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONOPTION:
        if (mbSearching == 0) {
            cFEStateNet::onWidgetEvent(pWidget, 7);
        }
        break;
    case cUIState::kONNEXT:
        if (mpTextOK == pWidget) {
            if (mbSearching != 0) {
                mpTextSearching->setUnicodeStringByID(GetHashValue32("kT_233AbortingQuickmatch"));
                mpTextOK->setStatic(1);
                this->showOptionsHint(mbSearching ^ 1);
                LobbyMan_mLobbyMan->cancelQuickMatch();
            } else {
                mbQuickMatchTimeout = 0;
                mbSearching = 1;
                cFEStateNetQuickPlayPopup* feStateNetQuickPlayPopup = this;
                int* ids = feStateNetQuickPlayPopup->miSearchOptions;
                this->showOptionsHint(0);
                cBEInterface* iface = SSXApp->BE->getInterface(7);
                cBENetworkInterface_networkOpt.bIsRankedGame = mpLBRanked->getCurrentEntryData() != 0;
                iface->submit();
                ((cBENewRaceInterface*)SSXApp->BE->getInterface(0))->setNumberAI(0);
                feStateNetQuickPlayPopup->miSearchOptions[0] = mpLBRanked->getCurrentEntryData();
                feStateNetQuickPlayPopup->miSearchOptions[1] = mpLBRace->getCurrentEntryData();
                feStateNetQuickPlayPopup->miSearchOptions[2] = mpLBBigAir->getCurrentEntryData();
                feStateNetQuickPlayPopup->miSearchOptions[3] = mpLBSuperpipe->getCurrentEntryData();
                feStateNetQuickPlayPopup->miSearchOptions[4] = mpLBSlopeStyle->getCurrentEntryData();
                LobbyMan_mLobbyMan->startQuickMatch(ids, mCurrentCtrl);
                mpTextSearching->setVisible(1);
                mpTextOK->setUnicodeStringByID(GetHashValue32("kT_BTNCancel"));
                miBlinkFrames = 0x1E;
                this->setOptionsLocked(1);
            }
        }
        break;
    case cUIState::kONPREV:
        this->showOptionsHint(mbSearching ^ 1);
        if (mbSearching != 0) {
            mpTextSearching->setUnicodeStringByID(GetHashValue32("kT_233AbortingQuickmatch"));
            mpTextOK->setStatic(1);
            LobbyMan_mLobbyMan->cancelQuickMatch();
        } else {
            mpParentState->onPopupEvent(this, 20);
        }
        break;
    default:
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickplaypopup", onWidgetPair__25cFEStateNetQuickPlayPopupP7cUIPairUi);
#ifdef SKIP_ASM
/**
 * Pair-widget events on the quick-match popup: none are handled.
 *
 * @return always 0x101
 */
int cFEStateNetQuickPlayPopup::onWidgetPair(cUIPair*, unsigned int)
{
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickplaypopup", onWidgetMenu__25cFEStateNetQuickPlayPopupP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Menu events on the quick-match popup: reports kONMISC as handled (0x100), any other as not (0x101).
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param Event  the menu event (On Tour Event)
 * @return 0x100 for kONMISC, else 0x101
 */
int cFEStateNetQuickPlayPopup::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
{
    return Event != cUIMenu::kONMISC ? 257 : 0x100;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickplaypopup", setOptionsLocked__25cFEStateNetQuickPlayPopupi);
#ifdef SKIP_ASM
/**
 * Calls virtual slot 8 with @p on on all fifteen quick-match option widgets.
 *
 * The five labels (mpStaticRanked, mpStaticRace, mpStaticBigAir, mpStaticSuperpipe, mpStaticSlopeStyle), the five list
 * boxes (mpLBRanked .. mpLBSlopeStyle) and the five pairs (mpRankedPair .. mpSlopestylePair). Called with 1 when the
 * search starts (locking the options) and 0 when it ends (cFEStateNetQuickPlayPopup::onTimeoutPopupEvent).
 *
 * @param on  the value passed to slot 8 (1 while searching)
 */
void cFEStateNetQuickPlayPopup::setOptionsLocked(int on)
{
    mpStaticRanked->setStatic(on);
    mpStaticRace->setStatic(on);
    mpStaticBigAir->setStatic(on);
    mpStaticSuperpipe->setStatic(on);
    mpStaticSlopeStyle->setStatic(on);
    ((cUIThing*)mpLBRanked)->setStatic(on);
    ((cUIThing*)mpLBRace)->setStatic(on);
    ((cUIThing*)mpLBBigAir)->setStatic(on);
    ((cUIThing*)mpLBSuperpipe)->setStatic(on);
    ((cUIThing*)mpLBSlopeStyle)->setStatic(on);
    mpRankedPair->setStatic(on);
    mpRacePair->setStatic(on);
    mpBigAirPair->setStatic(on);
    mpSuperpipePair->setStatic(on);
    mpSlopestylePair->setStatic(on);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickplaypopup", onNetEvent__25cFEStateNetQuickPlayPopupiPv);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Handles the lobby events of the quick-match popup (cFEStateNetQuickPlayPopup's vtable slot 31).
 *
 * 0xE6 sets mbQuickMatchTimeout. 268 and 274 close the popups on the engine's state stack (cUIStateStack_popToState)
 * and show the network error popup for that event (cFEStateNet::showChallengeErrorPopup). 0xE7 opens "kT_POPUP233QuickMatchTimeout" (one
 * "kT_BTNOK" option, miLayerOffset 6, miMiscData 0x82F) when mbQuickMatchTimeout is set, otherwise clears mbSearching
 * and reports event 0x14 to mpParentState (virtual slot 17, onPopupEvent). 243 switches to a new
 * cFEStateOnlineCharacterSelect (cMemMan_alloc 0x6E4, cFEStateNet::pushState); 239 is ignored. Anything else returns
 * cFEStateNet::onNetEvent's result.
 *
 * @param netEvent  the net event id
 * @param eventData  the event's data
 * @return 0 for the handled ids, else cFEStateNet::onNetEvent's result
 */
int cFEStateNetQuickPlayPopup::onNetEvent(int netEvent, void* eventData)
{
    switch (netEvent) {
    case 230:
        mbQuickMatchTimeout = 1;
        break;
    case 268: case 274:
        cUIStateStack_popToState(&mpEngine->mStateStack);
        this->showChallengeErrorPopup(netEvent);
        break;
    case 231:
        if (mbQuickMatchTimeout != 0) {
            cScreenPopup* timeoutPopup = (cScreenPopup*)this->createPopup();
            cPopupInfo* sub = &timeoutPopup->info;
            timeoutPopup->info.meType = 1;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
            timeoutPopup->info.mtMessage.ui = GetHashValue32("kT_POPUP233QuickMatchTimeout");
            timeoutPopup->info.mtMessage.eType = 3;
            timeoutPopup->info.miMiscData = 2095;
            timeoutPopup->info.miLayerOffset = 6;
            this->showPopup((cScreenPopup*)timeoutPopup);
        } else {
            mbSearching = 0;
            mpParentState->onPopupEvent(this, 20);
        }
        break;
    case 243:
        pushState(new ("cFEStateOnlineCharacterSelect", 0x100, 0) cFEStateOnlineCharacterSelect(mpEngine));
        break;
    default:
        return cFEStateNet::onNetEvent(netEvent, eventData);
    case 239:
        break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetquickplaypopup", onPopupEvent__25cFEStateNetQuickPlayPopupP8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Hands a popup's event on the quick-match popup to cFEStateNetQuickPlayPopup::onTimeoutPopupEvent for popup id 0x82F, else to the cFEStateNet
 * handler.
 *
 * @param popup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateNetQuickPlayPopup::onPopupEvent(cUIState* popup, unsigned int Event)
{
    cFEStateNetQuickPlayPopup* pPopup = (cFEStateNetQuickPlayPopup*)popup;
    if (pPopup->miMiscData == 2095) {
        onTimeoutPopupEvent(pPopup, Event);
    } else {
        cFEStateNet::onPopupEvent(pPopup, Event);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenetquickplaypopup", onTimeoutPopupEvent__25cFEStateNetQuickPlayPopupP25cFEStateNetQuickPlayPopupi);
#ifdef SKIP_ASM
/**
 * Popup handler for the quick-match popup's 0x82F popup (search timed out): on OK or back resets the popup to its idle
 * state.
 *
 * On kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV it clears mbSearching, hides mpTextSearching (slot 9 with 0), shows
 * the options hint again (cFEStateNetQuickPlayPopup::showOptionsHint with 1), relabels mpTextOK "kT_BTNOK" and unlocks the options (cFEStateNetQuickPlayPopup::setOptionsLocked
 * with 0). Every event is then passed to cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateNetQuickPlayPopup::onTimeoutPopupEvent(cFEStateNetQuickPlayPopup* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        mbSearching = 0;
        ((cUIThing*)mpTextSearching)->setVisible(0);
        showOptionsHint(mbSearching ^ 1);
        mpTextOK->setUnicodeStringByID(GetHashValue32("kT_BTNOK"));
        setOptionsLocked(0);
        cFEStateNet::onPopupEvent(popup, event);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif
