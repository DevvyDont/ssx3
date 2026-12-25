#include "vtable.h"
#include "common.h"
#include "ui/uiinput.h"
#include "util/locale.h"
#include "render/2drender.h"
#include "fe/festateload.h"
#include "fe/festateoptions.h"
#include "render/font.h"
#include "online/dnasman.h"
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
#include "online/commsystem.h"
#include "online/gamecomm.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "fe/festatenetnews.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festatenetssxworld.h"
#include "fe/feblankpopup.h"
#include "util/bxmemcard.h"
#include "be/be.h"
#include "be/beintmission.h"
#include "be/beintstat.h"
#include "online/connman.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "dirtysock/sortlist.h"
#include "ealib/ustr.h"
#include "fe/festatecharselect.h"
#include "fe/festaterewards.h"
#include "fe/messagecenter.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "main/all_in_one_main.h"
#include "online/sharedloginman.h"
#include "sound/audiointerface.h"
#include "ui/uistatestack.h"
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void sprintf1(void* str, const unsigned short* fmt, char* buf);
extern "C" void strcpy1(void* str, const unsigned short* src);
struct cUIScreen;
extern "C" int* lobbyman_getConnMan();
extern "C" void* __17cFEStateNetConfigP9cUIEngine(cFEStateNetConfig* mem, cUIEngine* a1);
extern "C" void* __21cFEStateNetAccountMemP9cUIEngineP8cUIStateiPCcT4(cFEStateNetAccountMem* mem, cUIEngine* a1, void* owner,
        int a3, const char* a4, const char* a5);
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", __17cFEStateNetConfigP9cUIEngine);
#ifdef SKIP_ASM
/**
 * Constructs the network-configuration screen state ("200net_config") and creates the network configuration object.
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet, no parent state), zeroes the selection, setting count, list
 * boxes, menu, widgets, popup text, auth-error texts and state, clears mNeedsLobby, stores cFEStateNetConfig_vtbl and
 * mHashName 0x31, then stores cMemCard::CreateInstance()'s card in cFEStateNetConfig::memCard (the card the connect
 * state machine drives; cMemCard::DeleteInstance deletes it) and initialises it (Init). miWaitFrames starts at -1.
 *
 * @param pEngine  the UI engine (On Tour cUIState ctor pEngine), passed to the cFEStateNet constructor
 */
cFEStateNetConfig::cFEStateNetConfig(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    miSelectedSetting = 0;
    miNumSettings = 0;
    mbCancelled = 0;
    mpLBAdapters = 0;
    mpLBSettings = 0;
    mpMenuConfig = 0;
    mpConfigRectangle = 0;
    mpNoConfiguration = 0;
    mbAuthFailed = 0;
    mpustrPopupText = 0;
    miState = 0;
    mpustrAuthError[0] = 0;
    mpustrAuthError[1] = 0;
    mpustrAuthError[2] = 0;
    mNeedsLobby = 0;
    mHashName = 49;
    cMemCard* memCard = cMemCard::CreateInstance();
    cFEStateNetConfig::memCard = memCard;
    memCard->Init();
    miWaitFrames = -1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", _$_17cFEStateNetConfig);
#ifdef SKIP_ASM
// cFEStateNetConfig::memCard is declared earlier in the unit (a cMemCard*, see cFEStateNetConfig::cFEStateNetConfig)

/**
 * Destroys the network configuration state: frees its three authentication error texts and its popup text, and deletes
 * the shared memory-card instance (cFEStateNetConfig::memCard); the cFEStateNet part does the rest and frees it when
 * asked.
 */
cFEStateNetConfig::~cFEStateNetConfig()
{
    if (mpustrAuthError[0] != 0) {
        cMemMan_free(mpustrAuthError[0]);
        mpustrAuthError[0] = 0;
    }
    if (mpustrAuthError[1] != 0) {
        cMemMan_free(mpustrAuthError[1]);
        mpustrAuthError[1] = 0;
    }
    if (mpustrAuthError[2] != 0) {
        cMemMan_free(mpustrAuthError[2]);
        mpustrAuthError[2] = 0;
    }
    if (mpustrPopupText != 0) {
        cMemMan_free(mpustrPopupText);
        mpustrPopupText = 0;
    }
    if (cFEStateNetConfig::memCard != 0) {
        cMemCard::DeleteInstance(cFEStateNetConfig::memCard);
        cFEStateNetConfig::memCard = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onCreateScreen__17cFEStateNetConfig);
#ifdef SKIP_ASM
extern "C" void rescanConfigs__17cFEStateNetConfigi(cFEStateNetConfig* self, int a1);

/**
 * Opens the "200net_config" screen, shuts down any game comm session and resets the configuration menu.
 *
 * Adds the screen by hash (cUIEngine_addScreenByHashName) into mpScreen and plays its frame 0; calls cGameComm::destroy
 * (cGameComm destroy) when cGameComm_mGameComm is set; cFEStateNetConfig::rescanConfigs selects menu row 0, clears
 * cFEStateNetConfig::cardDevice and calls cSSXAudio::PlayCharSelSong(gSSXAudio); finally
 * cSSXAudio::StopSong(gSSXAudio).
 */
void cFEStateNetConfig::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("200net_config"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    if (cGameComm_mGameComm != 0) {
        cGameComm::destroy();
    }
    this->rescanConfigs(0);
    cAudioInterface::bxAudio()->StopSong();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onDestroyScreen__17cFEStateNetConfig);
#ifdef SKIP_ASM
/**
 * Closes the network-configuration screen: the cUIState handler, then cSSXAudio::PlayCharSelSong(gSSXAudio) (an audio bank
 * call).
 */
void cFEStateNetConfig::onDestroyScreen()
{
    // retail calls cUIState::onDestroyScreen directly (not virtually)
    cUIState::onDestroyScreen();
    cAudioInterface::bxAudio()->PlayCharSelSong();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", startConnect__17cFEStateNetConfig);
#ifdef SKIP_ASM
/**
 * Starts the connect sequence of the network-configuration screen: sets miState to 6.
 *
 * cFEStateNetConfig::onUpdate then re-checks the memory card (states 6-8) and connects in cFEStateNetConfig::connectWithSelectedConfig.
 */
void cFEStateNetConfig::startConnect()
{
    miState = 6;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onUpdate__17cFEStateNetConfig);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void showCardErrorPopup__17cFEStateNetConfigiii(cFEStateNetConfig* self, int a1, int a2, int a3);
extern "C" void showConfigLists__17cFEStateNetConfigi(cFEStateNetConfig* self, int a1);
extern "C" void checkCardAndLoadConfigs__17cFEStateNetConfig(cFEStateNetConfig* self);
extern "C" void checkCardSlot__17cFEStateNetConfig(cFEStateNetConfig* self);
extern "C" void connectWithSelectedConfig__17cFEStateNetConfig(cFEStateNetConfig* self);
void cPS2MemCard_selectDevice(void* self, int a1) __asm__("selectDevice__11cPS2MemCardi");



/**
 * Runs one frame of the network-configuration state: updates the network object and steps the connect state
 * machine.
 *
 * Updates the memory card cFEStateNetConfig::memCard (cMemCard::Update) each frame, then by miState: 1 -> 2; 2 (card
 * not busy, cMemCard::IsBusy) cPS2MemCard::selectDevice(card, cFEStateNetConfig::cardDevice), -> 3; 3 (idle)
 * cFEStateNetConfig::checkCardSlot; 4 cFEStateNetConfig::checkCardAndLoadConfigs; 5 counts miWaitFrames down and, when
 * it runs out, either reports error popup 0x842 (no card, IsAvailable1: cFEStateNetConfig::showConfigLists(self, -1),
 * cFEStateNetConfig::showCardErrorPopup(self, 0x842, 0x18, cFEStateNetConfig::cardDevice)) or
 * pops the state stack (cUIStateStack_popToState on mpEngine + 0x18), then returns to 0; while still waiting it falls through
 * to state 0, which (idle) checks the device cFEStateNetConfig::cardDevice (CheckDevice). States 6 -> 7, 7 (idle)
 * cPS2MemCard::selectDevice, -> 8,
 * 8 (idle) cFEStateNetConfig::connectWithSelectedConfig (connect with the chosen setting). Ends with the cFEStateNet update (cFEStateNet::onUpdate).
 */
void cFEStateNetConfig::onUpdate()
{
    if (cFEStateNetConfig::memCard != 0) {
        cFEStateNetConfig::memCard->Update();
    }
    switch (miState) {
    case 1:
        miState = 2;
        break;
    case 2:
        if (cFEStateNetConfig::memCard->IsBusy() == 0) {
            cPS2MemCard_selectDevice(cFEStateNetConfig::memCard, cFEStateNetConfig::cardDevice);
            miState = 3;
        }
        break;
    case 3:
        if (cFEStateNetConfig::memCard->IsBusy() == 0) {
            this->checkCardSlot();
        }
        break;
    case 4:
        this->checkCardAndLoadConfigs();
        break;
    case 5:
        if ((miWaitFrames)-- < 0) {
            if (cFEStateNetConfig::memCard->IsAvailable1() == 0) {
                this->showConfigLists(-1);
                this->showCardErrorPopup(2114, 0x18, cFEStateNetConfig::cardDevice);
            } else {
                cUIStateStack_popToState(&mpEngine->mStateStack);
            }
            miState = 0;
            break;
        }
    case 0:
        if (cFEStateNetConfig::memCard->IsBusy() == 0) {
            cFEStateNetConfig::memCard->CheckDevice(cFEStateNetConfig::cardDevice);
        }
        break;
    case 6:
        miState = 7;
        break;
    case 7:
        if (cFEStateNetConfig::memCard->IsBusy() == 0) {
            cPS2MemCard_selectDevice(cFEStateNetConfig::memCard, cFEStateNetConfig::cardDevice);
            miState = 8;
        }
        break;
    case 8:
        if (cFEStateNetConfig::memCard->IsBusy() == 0) {
            this->connectWithSelectedConfig();
        }
        break;
    }
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", checkCardAndLoadConfigs__17cFEStateNetConfig);
#ifdef SKIP_ASM
// cFEStateNetConfig::memCard is declared earlier in the unit (a cMemCard*, see cFEStateNetConfig::cFEStateNetConfig)
extern "C" void loadConfigs__17cFEStateNetConfig(cFEStateNetConfig* self);


/**
 * Runs miState 4 of the network-configuration screen: loads the configurations once the card is ready.
 *
 * Asks the memory card cFEStateNetConfig::memCard (cMemCard::CreateInstance) whether the card is formatted
 * (IsFormatted) and available (IsAvailable1). Unformatted: miState 0, the no-configuration view
 * (cFEStateNetConfig::showConfigLists(.., -1))
 * and popup 2112 "not formatted" (cFEStateNetConfig::showCardErrorPopup with error 20 and slot -1, so the text shows slot "0"; likely bug).
 * Available: loads the configurations (cFEStateNetConfig::loadConfigs). Otherwise miState 0, the no-configuration view and popup 2112
 * "not detected" (error 2).
 */
void cFEStateNetConfig::checkCardAndLoadConfigs()
{
    int cardAvailable = cFEStateNetConfig::memCard->IsAvailable1();
    if (cFEStateNetConfig::memCard->IsFormatted() == 0) {
        miState = 0;
        showConfigLists(-1);
        showCardErrorPopup(2112, 20, -1);
    } else if (cardAvailable != 0) {
        loadConfigs();
    } else {
        miState = 0;
        showConfigLists(-1);
        showCardErrorPopup(2112, 2, -1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", checkCardSlot__17cFEStateNetConfig);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).




/**
 * Runs miState 3 of the network-configuration screen: checks the card in the current slot, trying slot 2 next.
 *
 * cFEStateNetConfig::cardDevice is the memory-card slot (0 or 1). When the card (the memory card object
 * cFEStateNetConfig::memCard (cMemCard::CreateInstance, cMemCard::CreateInstance)) is not available or not formatted on
 * slot 1 the check moves to slot 2 (cFEStateNetConfig::cardDevice = 1, the
 * "checking" popup cFEStateNetConfig::showCheckingCardPopup(.., 2), miState 2; an unformatted card also sets miResult to -200). When slot 2 fails
 * as well miState becomes 0 and, unless miResult is 1, the slot goes back to 0 and cFEStateNetConfig::reportLoadResult reports miResult; with
 * miResult 1 it shows popup 2112 "not detected" (missing card) or 2113 "not formatted" for slot 2. A usable card sets
 * miState 4.
 *
 */
void cFEStateNetConfig::checkCardSlot()
{
    int k;
    int result;
    if (cFEStateNetConfig::memCard->IsAvailable1() == 0) {
        k = cFEStateNetConfig::cardDevice;
        if (k == 0) {
            cFEStateNetConfig::cardDevice = 1;
            showCheckingCardPopup(2);
            miState = 2;
        } else {
            result = miResult;
            miState = 0;
            if (result != 1) {
                cFEStateNetConfig::cardDevice = (k + 1) % 2;
                reportLoadResult(result);
            } else {
                showConfigLists(-1);
                showCardErrorPopup(2112, 2, -1);
            }
        }
    } else {
        if (cFEStateNetConfig::memCard->IsFormatted() == 0) {
            k = cFEStateNetConfig::cardDevice;
                if (k == 0) {
                miResult = -200;
                cFEStateNetConfig::cardDevice = 1;
                showCheckingCardPopup(2);
                miState = 2;
            } else {
                result = miResult;
                miState = 0;
                if (result != 1) {
                    cFEStateNetConfig::cardDevice = (k + 1) % 2;
                    reportLoadResult(result);
                } else {
                    showCardErrorPopup(2113, 20, 1);
                }
                showConfigLists(-1);
            }
        } else {
            miState = 4;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", connectWithSelectedConfig__17cFEStateNetConfig);
#ifdef SKIP_ASM
// PORT: sprintf1 is a varargs formatter (dst, fmt, ...); the unit declares a 3-arg view
extern "C" void sprintf1_1B45E8(void* str, const unsigned short* fmt, ...) __asm__("sprintf1");

static inline unsigned short* Loc1B45E8(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}


/**
 * Runs miState 8 of the network-configuration screen: connects with the chosen configuration, or reports a missing
 * card.
 *
 * No card available (the memory card cFEStateNetConfig::memCard's IsAvailable1, cMemCard::CreateInstance's card):
 * miState 0, the no-configuration view (cFEStateNetConfig::showConfigLists(.., -1)) and a one-option popup ("kT_CMNContinue", id 2115, no
 * back) with "kT_MEMFENotDetectedFile" for slot cFEStateNetConfig::cardDevice + 1. Otherwise shows
 * "kT_POPUP200ConnectingISP" with Cancel (id 2062), starts the connection with configuration miSelectedSetting
 * (cConnMan::connect on lobbyman_getConnMan()) and sets miState 0.
 */
void cFEStateNetConfig::connectWithSelectedConfig()
{
    if (cFEStateNetConfig::memCard->IsAvailable1() == 0) {
        miState = 0;
        showConfigLists(-1);
        char* buf = (char*)&mustrPopupText[0];
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        unsigned short* name = Loc1B45E8("kT_POPUPCMNYourNetwork");
        sprintf1_1B45E8(buf, Loc1B45E8("kT_MEMFENotDetectedFile"), cFEStateNetConfig::cardDevice + 1, name);
        popup->info.mtMessage.pustr = (const unsigned short*)buf;
        popup->info.mtMessage.eType = 1;
        popup->info.meType = 1;
        popup->info.setPopupOptionNames2(0, GetHashValue32("kT_CMNContinue"));
        popup->info.mbReceivePrev = 0;
        popup->info.miMiscData = 2115;
        this->showPopup(popup);
    } else {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP200ConnectingISP");
        popup->info.mtMessage.eType = 3;
        popup->info.miMiscData = 2062;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNCancel"));
        this->showPopup(popup);
        ((cConnMan*)lobbyman_getConnMan())->connect(miSelectedSetting);
        miState = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", showCheckingCardPopup__17cFEStateNetConfigi);
#ifdef SKIP_ASM
extern "C" void usprintf(char* buf, const char* fmt, int a2);


/**
 * Shows the button-less "kT_MEMFECheckingCardPS2" popup for a memory-card slot (id 2111).
 *
 * Formats the localised text with the slot number into mustrPopupText; the popup has mbPassUpdate set, no back and
 * default option 0.
 *
 * @param cardSlot  slot number shown (1 or 2)
 */
void cFEStateNetConfig::showCheckingCardPopup(int cardSlot)
{
    char buf[32];
    char* str = (char*)&mustrPopupText;
    usprintf(buf, "%d", cardSlot);
    cFELocale* locale = SSXApp->FELocale;
    sprintf1(str, locale->getStringByHash(GetHashValue32("kT_MEMFECheckingCardPS2")), buf);
    cScreenPopup* popup = (cScreenPopup*)createPopup();
    // stores
    popup->info.meType = 0;
    popup->info.mtMessage.pustr = (const unsigned short*)str;
    popup->info.mtMessage.eType = 1;
    popup->info.mbPassUpdate = 1;
    popup->info.miMiscData = 2111;
    popup->info.mbReceivePrev = 0;
    popup->info.miDefaultOption = 0;
    // end
    showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", showCardErrorPopup__17cFEStateNetConfigiii);
#ifdef SKIP_ASM
// PORT: sprintf1 / usprintf are varargs formatters (dst, fmt, ...); the unit declares 3-arg views
extern "C" void sprintf1_1B4888(void* str, const unsigned short* fmt, ...) __asm__("sprintf1");
extern "C" void usprintf_1B4888(char* buf, const char* fmt, ...) __asm__("usprintf");

static inline unsigned short* Loc1B4888(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}

/**
 * Shows a two-option memory-card error popup on the network-configuration screen: Retry, then Continue or Cancel.
 *
 * The text goes to mustrPopupText. @p cardError 2: "kT_MEMFENotDetectedFile" ("kT_POPUPCMNYourNetwork", slot @p
 * cardSlot + 1, or 1 when it is -1; a given slot makes the second option Cancel); 20 "kT_MEMOVNotFormattedPS2" (slot +
 * 1); 24 "kT_MEMFECorruptPS2"; 6 "kT_POPUP200DifferentPS2". Other codes leave the message unset. No back; the events go
 * to cFEStateNetConfig::onCardErrorPopupEvent (ids 2112-2114).
 *
 * @param popupId  popup id (2112-2114)
 * @param cardError  error kind (2, 6, 20 or 24)
 * @param cardSlot  0-based slot, or -1
 */
void cFEStateNetConfig::showCardErrorPopup(int popupId, int cardError, int cardSlot)
{
    char buf[0x20];
    int flag = 0;
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    cPopupInfo* sub = &popup->info;
    switch (cardError) {
    case 2:
        if (cardSlot == -1) {
            char* dst = (char*)&mustrPopupText;
            cardSlot = 1;
            unsigned short* name = Loc1B4888("kT_POPUPCMNYourNetwork");
            sprintf1_1B4888(dst, Loc1B4888("kT_MEMFENotDetectedFile"), cardSlot, name);
            popup->info.mtMessage.pustr = (const unsigned short*)dst;
            popup->info.mtMessage.eType = cardSlot;
        } else {
            char* dst = (char*)&mustrPopupText;
            unsigned short* name = Loc1B4888("kT_POPUPCMNYourNetwork");
            sprintf1_1B4888(dst, Loc1B4888("kT_MEMFENotDetectedFile"), cardSlot + 1, name);
            popup->info.mtMessage.pustr = (const unsigned short*)dst;
            popup->info.mtMessage.eType = 1;
            flag = 1;
        }
        break;
    case 20: {
        usprintf_1B4888(buf, "%d", cardSlot + 1);
        char* dst = (char*)&mustrPopupText;
        sprintf1_1B4888(dst, Loc1B4888("kT_MEMOVNotFormattedPS2"), buf);
        popup->info.mtMessage.pustr = (const unsigned short*)dst;
        popup->info.mtMessage.eType = 1;
        break;
    }
    case 0x18: {
        usprintf_1B4888(buf, "%d", cardSlot + 1);
        char* dst = (char*)&mustrPopupText;
        unsigned short* name = Loc1B4888("kT_POPUPCMNYourNetwork");
        sprintf1_1B4888(dst, Loc1B4888("kT_MEMFECorruptPS2"), name, buf);
        popup->info.mtMessage.pustr = (const unsigned short*)dst;
        popup->info.mtMessage.eType = 1;
        break;
    }
    case 6:
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP200DifferentPS2");
        popup->info.mtMessage.eType = 3;
        break;
    }
    sub->meType = ePopupType_2Option;
    sub->setPopupOptionNames2(0, GetHashValue32("kT_MEMOVRetry"));
    if (flag == 0) {
        sub->setPopupOptionNames2(1, GetHashValue32("kT_CMNContinue"));
    } else {
        sub->setPopupOptionNames2(1, GetHashValue32("kT_BTNCancel"));
    }
    sub->miMiscData = popupId;
    sub->mbReceivePrev = 0;
    this->showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onNoConfigPopupEvent__17cFEStateNetConfigP8cUIStatei);
#ifdef SKIP_ASM
/**
 * Handles the "no network configuration" popup (id 2115): passes every event to cFEStateNet::onPopupEvent.
 *
 * Its OK/back test leads to the same call as the other branch.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateNetConfig::onNoConfigPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        cFEStateNet::onPopupEvent(popup, event);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onCardErrorPopupEvent__17cFEStateNetConfigP8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Handles the memory-card error popups (ids 2112-2114): Retry restarts the card check from slot 1.
 *
 * On kONSCREENPOPUPOPTION0 sets cFEStateNetConfig::cardDevice to 0 and miResult to 1, shows the "checking" popup for
 * slot 1 (cFEStateNetConfig::showCheckingCardPopup) and sets miState 1. Other events, including Continue / Cancel
 * (kONSCREENPOPUPOPTION1) and back, go to cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateNetConfig::onCardErrorPopupEvent(cUIState* popup, unsigned int event)
{
    switch (event) {
    case cUIState::kONSCREENPOPUPOPTION0:
        cFEStateNetConfig::cardDevice = 0;
        miResult = 1;
        this->showCheckingCardPopup(1);
        miState = 1;
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
    case cUIState::kONSCREENPOPUPPREV:
        cFEStateNet::onPopupEvent(popup, event);
        break;
    default:
        cFEStateNet::onPopupEvent(popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", loadConfigs__17cFEStateNetConfig);
#ifdef SKIP_ASM
extern "C" void reportLoadResult__17cFEStateNetConfigi(cFEStateNetConfig* self, int err);
extern "C" void* getFont__10cUIListBox(void* box);
// the 'netw'/'list' reply buffer filled by cCommSystem_netConnQuery (10 entries of 0x100 bytes, count in cCommSystem_mNumNetConn)
struct sNetEntry_4CD8 { int f0; char name4[0x3E]; char name42[0xBE]; };
extern sNetEntry_4CD8 cCommSystem_mNetConns[10];



/**
 * Loads the network configurations from the memory card in the current slot and lists them.
 *
 * Reads "mc0:" or "mc1:" (cFEStateNetConfig::cardDeviceNames[cFEStateNetConfig::cardDevice]) with
 * cCommSystem_netConnQuery into cCommSystem_mNetConns; miNumSettings is the
 * count, at most 4. None or an error on slot 1: tries slot 2 ("checking" popup, miState 1, miResult = the count). On
 * slot 2 an error goes to cFEStateNetConfig::reportLoadResult (miState 0), or, when slot 1 found none (miResult 0), the slot is reset to 0.
 * With configurations each one gets a row in mpLBSettings ("%d: " plus its name fitted to the box width when there are
 * 2 or more; data 20 + i) and its device name in mpLBAdapters (data 30 + i; both branches of the "SCE/Ethernet (Network
 * Adaptor)" test add it the same way), then cFEStateNetConfig::showConfigLists shows the lists. Ends in miState 5 with miWaitFrames 15.
 */
void cFEStateNetConfig::loadConfigs()
{
    char buf[64];
    unsigned short name[64];
    unsigned short line[64];
    tRect size;
    t3Vector scale;
    tRect pos;
    cCommSystem_netConnQuery(cCommSystem_mCommSystem,
                             cFEStateNetConfig::cardDeviceNames[cFEStateNetConfig::cardDevice]);
    miNumSettings = cCommSystem_mNumNetConn;
    if (miNumSettings > 4) {
        miNumSettings = 4;
    }
    if (miNumSettings <= 0) {
        if (cFEStateNetConfig::cardDevice == 0) {
            cFEStateNetConfig::cardDevice = 1;
            this->showCheckingCardPopup(2);
            miState = 1;
            miResult = miNumSettings;
            return;
        }
        if (miNumSettings != 0) {
            if (miResult == 0) {
                cFEStateNetConfig::cardDevice = 0;
                miState = 5;
                miWaitFrames = 15;
                return;
            }
            reportLoadResult(miNumSettings);
            miState = 0;
            return;
        }
    } else {
        mpScreen->getObjectByHashName(GetHashValue32("LBSettings"))->getSize((t3Vector*)&pos);
        scale = *(&mpLBSettings->mScale);
        if (miNumSettings > 4) {
            miNumSettings = 4;
        }
        for (int i = 0; i < miNumSettings; i++) {
            char* nm = cCommSystem_mNetConns[i].name42;
            float w;
            int len;
            if (miNumSettings >= 2) {
                len = sprintf(buf, "%d: ", i + 1);
                w = pos.X - ((cFont*)getFont__10cUIListBox(mpLBSettings))->textExtent(buf, &size, 1, scale.x, scale.y);
            } else {
                w = pos.X;
                len = 0;
                buf[0] = 0;
            }
            char* rec = cCommSystem_mNetConns[i].name4;
            _Utf8DecodeStringToUCS2(name, 0x40, nm);
            UIAsciiToUnicode(line, buf);
            ((cFont*)getFont__10cUIListBox(mpLBSettings))->textSmartLimit1(scale.x, w, name, line + len, 0x40 - len);
            mpLBSettings->addEntryByUnicodeString(line, i + 20);
            if (strcmp(cFEStateNetConfig::ethernetDeviceName, rec) == 0) {
                mpLBAdapters->addEntryByAsciiString(rec, i + 0x1E);
            } else {
                mpLBAdapters->addEntryByAsciiString(rec, i + 0x1E);
            }
        }
        showConfigLists(miNumSettings);
    }
    miState = 5;
    miWaitFrames = 15;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", reportLoadResult__17cFEStateNetConfigi);
#ifdef SKIP_ASM
/**
 * Reports the result of loading the network configurations, then shows the no-configuration view.
 *
 * 0 closes the popups on the state stack (cUIStateStack_popToState); -21..-16 and -14..-1 show popup 2114 "corrupt" (error 24) for
 * slot cFEStateNetConfig::cardDevice; -15 popup 2113 "different PS2" (error 6); -200 popup 2113 "not formatted" (error
 * 20, slot 1). Always ends with cFEStateNetConfig::showConfigLists(.., -1).
 *
 * @param err  the load result
 */
void cFEStateNetConfig::reportLoadResult(int err)
{
    switch (err) {
    case 0:
        cUIStateStack_popToState(&mpEngine->mStateStack);
        break;
    // PORT: GNU case ranges
    case -21 ... -16:
    case -14 ... -1:
        showCardErrorPopup(2114, 0x18, cFEStateNetConfig::cardDevice);
        break;
    case -15:
        showCardErrorPopup(2113, 6, -1);
        break;
    case -200:
        showCardErrorPopup(2113, 20, 0);
        break;
    }
    showConfigLists(-1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", showConfigLists__17cFEStateNetConfigi);
#ifdef SKIP_ASM
/**
 * Switches the network-configuration screen between the configuration lists and "NoConfiguration".
 *
 * @p configCount <= 0: clears both list boxes (cUIListBox::deleteAllEntries), makes mpLBSettings, mpLBAdapters and mpPairSettings static, hides
 * the lists and mpConfigRectangle, shows mpNoConfiguration (colour gStaticColour) and selects row 0 of mpMenuConfig.
 * Otherwise the reverse, selecting row 1.
 *
 * @param configCount  number of configurations
 */
void cFEStateNetConfig::showConfigLists(int configCount)
{
    if (configCount <= 0) {
        mpLBAdapters->deleteAllEntries();
        mpLBSettings->deleteAllEntries();
        mpLBSettings->setStatic(1);
        mpLBAdapters->setStatic(1);
        mpPairSettings->setStatic(1);
        mpLBSettings->setVisible(0);
        mpLBAdapters->setVisible(0);
        mpConfigRectangle->setVisible(0);
        mpNoConfiguration->setVisible(1);
        mpNoConfiguration->setColour(gStaticColour);
        mpMenuConfig->setSelectedByIndex(0);
    } else {
        mpPairSettings->setStatic(0);
        mpLBSettings->setStatic(0);
        mpLBAdapters->setStatic(0);
        mpLBSettings->setVisible(1);
        mpLBAdapters->setVisible(1);
        mpConfigRectangle->setVisible(1);
        mpNoConfiguration->setVisible(0);
        mpMenuConfig->setSelectedByIndex(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", rescanConfigs__17cFEStateNetConfigi);
#ifdef SKIP_ASM
/**
 * Restarts the network-configuration scan: clears the lists and checks the card in slot 1 again.
 *
 * Selects row 0 of mpMenuConfig, sets cFEStateNetConfig::cardDevice to 0 and miResult to 1, clears mpLBAdapters and
 * mpLBSettings (cUIListBox::deleteAllEntries), shows the "checking" popup for slot 1
 * (cFEStateNetConfig::showCheckingCardPopup) and sets miState 1.
 *
 * @param ignored  unused
 */
void cFEStateNetConfig::rescanConfigs(int ignored)
{
    cFEStateNetConfig* self = this;
    self->mpMenuConfig->setSelectedByIndex(0);
    cFEStateNetConfig::cardDevice = 0;
    self->miResult = 1;
    self->mpLBAdapters->deleteAllEntries();
    self->mpLBSettings->deleteAllEntries();
    this->showCheckingCardPopup(1);
    self->miState = 1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onWidgetCreate__17cFEStateNetConfigP8cUIThing);
#ifdef SKIP_ASM
static inline int IsHash1B52C8(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Binds the network-configuration screen's widgets as the screen creates them.
 *
 * By hash name: "TextCreateConfig" gets id 1 (setVisible and setEnabled with 1), "TextTitle", "TextSettings" and
 * "TextInstructions" id -1; "LBSettings" (id 100) is mpLBSettings and "LBAdapters" (id 101) mpLBAdapters, both with
 * setUseStaticColour(1); "configrectangle1" is mpConfigRectangle, "NoConfiguration" mpNoConfiguration, "MenuConfig"
 * mpMenuConfig (id -1, attribute bit 0x80) and "PairSettings" mpPairSettings. The id is the widget's mMiscData
 * (+0x18).
 *
 * @param item  the widget being created (On Tour pWidget)
 */
void cFEStateNetConfig::onWidgetCreate(cUIThing* item)
{
    if (IsHash1B52C8(item->mHashName, "TextCreateConfig")) {
        item->mMiscData = 1;
        item->setVisible(1);
        item->setEnabled(true);
    } else if (IsHash1B52C8(item->mHashName, "TextTitle")) {
        item->mMiscData = -1;
        item->setVisible(1);
        item->setEnabled(false);
    } else if (IsHash1B52C8(item->mHashName, "TextSettings")) {
        item->mMiscData = -1;
        item->setVisible(0);
        item->setEnabled(false);
    } else if (IsHash1B52C8(item->mHashName, "TextInstructions")) {
        item->mMiscData = -1;
        item->setVisible(1);
        item->setEnabled(false);
    } else if (IsHash1B52C8(item->mHashName, "LBSettings")) {
        item->mMiscData = 100;
        cUIListBox* list = (cUIListBox*)item;
        mpLBSettings = list;
        list->setUseStaticColour(true);
    } else if (IsHash1B52C8(item->mHashName, "configrectangle1")) {
        mpConfigRectangle = item;
    } else if (IsHash1B52C8(item->mHashName, "NoConfiguration")) {
        mpNoConfiguration = item;
    } else if (IsHash1B52C8(item->mHashName, "LBAdapters")) {
        item->mMiscData = 101;
        cUIListBox* list = (cUIListBox*)item;
        mpLBAdapters = list;
        list->setUseStaticColour(true);
    } else if (IsHash1B52C8(item->mHashName, "MenuConfig")) {
        mpMenuConfig = (cUIMenu*)item;
        item->mMiscData = -1;
        item->mAttr.mWrap = true;
    } else if (IsHash1B52C8(item->mHashName, "PairSettings")) {
        mpPairSettings = item;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", fillHelpPopup__17cFEStateNetConfigP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the network-configuration screen's help popup (cFEStateNetConfig's vtable entry 25).
 *
 * 5 options; title "kT_HELP200NetworkConfig", one description line, options ChangeHighlight (3), ToggleHighlight (4),
 * SelectHighlight (0), "kT_HELP200Refresh" (2) and Previous (1).
 *
 * @param popup  the cFEStateNetHelpPopup to fill
 */
void cFEStateNetConfig::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(5);
    popup->muiScreenName = GetHashValue32("kT_HELP200NetworkConfig");
    popup->setDescription(0, GetHashValue32("kT_HELP200NetworkConfigMessage"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), 3);
    popup->setOption(1, GetHashValue32("kT_HELPCmnToggleHighlight"), 4);
    popup->setOption(2, GetHashValue32("kT_HELPCmnSelectHighlight"), 0);
    popup->setOption(3, GetHashValue32("kT_HELP200Refresh"), 2);
    popup->setOption(4, GetHashValue32("kT_HELPCmnPrevious"), 1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onConnectingPopupEvent__17cFEStateNetConfigP8cUIStateUi);
#ifdef SKIP_ASM
extern "C" cFEStateAuthDNAS* __16cFEStateAuthDNASP9cUIEngineP11cFEStateNet(cFEStateAuthDNAS* self, cUIEngine* a1, cFEStateNet* a2);

static inline void* GetSession_001B55B0()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan::createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_mBuddyMan->reconnect();
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_mLobbyMan->disconnect();
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Handles the "connecting to ISP" popup (id 2062): Cancel disconnects; otherwise starts DNAS authentication.
 *
 * kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV: sets mbCancelled, clears mpPairSettings' static flag, disconnects
 * BuddyMan (BuddyMan::disconnect), the lobby (LobbyMan::disconnect) and the whole online session (cConnMan::disconnect(lobbyman_getConnMan(), 0))
 * and closes the popup. kONPOPUPDESTROY: unless it was cancelled (mbCancelled), pushes a cFEStateAuthDNAS popup (tag
 * "NetConfigAuthPopup", id 2074) on the screen's state stack; then clears mbCancelled. Every other event goes to
 * cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup state
 * @param kind  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateNetConfig::onConnectingPopupEvent(cUIState* popup, unsigned int kind)
{
    switch (kind) {
    case cUIState::kONSCREENPOPUPOPTION0:
    case cUIState::kONSCREENPOPUPPREV: {
        cUIThing* pairSettings = mpPairSettings;
        mbCancelled = 1;
        pairSettings->setStatic(0);
        ((BuddyMan*)GetSession_001B55B0())->disconnect();
        LobbyMan_mLobbyMan->disconnect();
        ((cConnMan*)lobbyman_getConnMan())->disconnect(0);
        cFEStateNet::onPopupEvent(popup, kind);
        break;
    }
    case cUIState::kONPOPUPDESTROY:
        if (mbCancelled == 0) {
            cFEStateAuthDNAS* authPopup = new ("NetConfigAuthPopup", 0, 0) cFEStateAuthDNAS(mpEngine, this);
            authPopup->miMiscData = 2074;
            mpScreen->mpState->mpEngine->mStateStack.pushPopup(authPopup);
        }
        mbCancelled = 0;
        cFEStateNet::onPopupEvent(popup, cUIState::kONPOPUPDESTROY);
        break;
    default:
        cFEStateNet::onPopupEvent(popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onDNASErrorPopupEvent__17cFEStateNetConfigP8cUIStatei);
#ifdef SKIP_ASM
static inline void* GetSession_001B5740()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan::createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_mBuddyMan->reconnect();
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_mLobbyMan->disconnect();
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Handles the DNAS error popup (id 2075): OK or back disconnects everything.
 *
 * On kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV disconnects BuddyMan (BuddyMan::disconnect), the lobby (LobbyMan::disconnect) and
 * the whole online session (cConnMan::disconnect(lobbyman_getConnMan(), 0)) and clears mpPairSettings' static flag; every event goes
 * to cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateNetConfig::onDNASErrorPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        ((BuddyMan*)GetSession_001B5740())->disconnect();
        LobbyMan_mLobbyMan->disconnect();
        ((cConnMan*)lobbyman_getConnMan())->disconnect(0);
        mpPairSettings->setStatic(0);
        cFEStateNet::onPopupEvent(popup, event);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onDNASAuthPopupEvent__17cFEStateNetConfigP8cUIStateUi);
#ifdef SKIP_ASM
// PORT: cFEStateAuthDNASError::cFEStateAuthDNASError is declared later in the unit with an int owner parameter
extern "C" void* __21cFEStateAuthDNASErrorP9cUIEngineP11cFEStateNetPUsN23(cFEStateAuthDNASError* mem, cUIEngine* a1,
        cFEStateNet* a2, unsigned short* a3, unsigned short* a4, unsigned short* a5);

static inline void* GetSession_001B5830()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan::createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_mBuddyMan->reconnect();
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_mLobbyMan->disconnect();
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Handles the DNAS authentication popup (id 2074): on success opens the account memory-card popup, on failure the DNAS
 * error popup.
 *
 * kONSCREENPOPUPOPTION0 clears mbAuthFailed and OPTION1 sets it (authentication failed). kONSCREENPOPUPPREV disconnects
 * BuddyMan (BuddyMan::disconnect), the lobby (LobbyMan::disconnect) and the whole online session (cConnMan::disconnect(lobbyman_getConnMan(), 0)),
 * sets mbCancelled and clears mpPairSettings' static flag. On kONPOPUPDESTROY it pushes a cFEStateAuthDNASError
 * (mpustrAuthError [1], [2], [0]; id 2075) when mbAuthFailed is set, else, unless cancelled, a cFEStateNetAccountMem
 * popup (mode 0, id 2092); both flags are then cleared. Every event also goes to cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup state
 * @param kind  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateNetConfig::onDNASAuthPopupEvent(cUIState* popup, unsigned int kind)
{
    switch (kind) {
    case cUIState::kONSCREENPOPUPOPTION0:
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION0);
        mbAuthFailed = 0;
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
        mbAuthFailed = 1;
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION1);
        break;
    case cUIState::kONSCREENPOPUPPREV:
        ((BuddyMan*)GetSession_001B5830())->disconnect();
        LobbyMan_mLobbyMan->disconnect();
        ((cConnMan*)lobbyman_getConnMan())->disconnect(0);
        mbCancelled = 1;
        mpPairSettings->setStatic(0);
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPPREV);
        break;
    case cUIState::kONPOPUPDESTROY:
        cFEStateNet::onPopupEvent(popup, cUIState::kONPOPUPDESTROY);
        if (mbAuthFailed != 0) {
            cUIState* nextPopup = new ("cFEStateAuthDNASError", 0, 0)
                cFEStateAuthDNASError(mpEngine, this, mpustrAuthError[1], mpustrAuthError[2], mpustrAuthError[0]);
            nextPopup->miMiscData = 2075;
            mpScreen->mpState->mpEngine->mStateStack.pushPopup(nextPopup);
        } else if (mbCancelled == 0) {
            cUIState* nextPopup = new ("cFEStateNetAccountMem", 0, 0) cFEStateNetAccountMem(mpEngine, this, 0, 0, 0);
            nextPopup->miMiscData = 2092;
            mpScreen->mpState->mpEngine->mStateStack.pushPopup(nextPopup);
        }
        mbAuthFailed = 0;
        mbCancelled = 0;
        break;
    default:
        cFEStateNet::onPopupEvent(popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onAccountMemPopupEvent__17cFEStateNetConfigP8cUIStatei);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


/**
 * Handles the account memory-card popup (id 2092) on the network-configuration screen: continue to login, or
 * disconnect.
 *
 * kONSCREENPOPUPOPTION0 sets mbPushLogin and kONPOPUPCREATE clears it. OPTION1 or kONSCREENPOPUPPREV disconnect
 * BuddyMan (BuddyMan::disconnect), the lobby (LobbyMan::disconnect) and the whole online session (cConnMan::disconnect(lobbyman_getConnMan(), 0))
 * and clear mpPairSettings' static flag. On kONPOPUPDESTROY, when mbPushLogin is set, pushes a new cFEStateLogin. Every
 * event also goes to cFEStateNet::onPopupEvent. The existing comment ("restarts the memory-card task") does not match
 * the body.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateNetConfig::onAccountMemPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case cUIState::kONPOPUPCREATE:
        mbPushLogin = 0;
        cFEStateNet::onPopupEvent(popup, event);
        break;
    case cUIState::kONSCREENPOPUPOPTION0:
        cFEStateNet::onPopupEvent(popup, event);
        mbPushLogin = 1;
        break;
    case cUIState::kONSCREENPOPUPOPTION1: case cUIState::kONSCREENPOPUPPREV: {
        cFEStateNet::onPopupEvent(popup, event);
        if (BuddyMan_mBuddyMan == 0) {
            BuddyMan::createInstance();
        }
        if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
            BuddyMan_mBuddyMan->reconnect();
        }
        if (BuddyMan_mBuddyMan == 0) {
            LobbyMan_mLobbyMan->disconnect();
        }
        BuddyMan_mBuddyMan->disconnect();
        LobbyMan_mLobbyMan->disconnect();
        ((cConnMan*)lobbyman_getConnMan())->disconnect(0);
        cUIThing* obj = mpPairSettings;
        obj->setStatic(0);
        break;
    }
    case cUIState::kONPOPUPDESTROY:
        if (mbPushLogin != 0) {
            pushState(new ("cFEStateLogin", 0, 0) cFEStateLogin(mpEngine));
        }
        cFEStateNet::onPopupEvent(popup, event);
        break;
    default:
        cFEStateNet::onPopupEvent(popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onCreateConfigPopupEvent__17cFEStateNetConfigP8cUIStateUi);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Handles the "create configuration" popup (id 2116): Yes launches the network configuration program.
 *
 * On kONSCREENPOPUPOPTION0 closes the popup, purges the front end's audio (cSSXAudio::FrontEndPurge), runs netConfig_launchGui
 * (cdrom0:\NETGUI\NTGUI.ELF), disables "TextCreateConfig" (vtable entry 6) and greys it, and sets its own state-stack
 * mode (bits 8-13 of mAttrState) to 7, as cUIStateStack_popToState does to the popups it closes. Other events go to cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup state
 * @param kind  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateNetConfig::onCreateConfigPopupEvent(cUIState* popup, unsigned int kind)
{
    switch (kind) {
    case cUIState::kONSCREENPOPUPOPTION0: {
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION0);
        cAudioInterface::bxAudio()->FrontEndPurge();
        netConfig_launchGui();
        cUIText* createConfigText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextCreateConfig"));
        if (createConfigText != 0) {
            createConfigText->setEnabled(false);
            createConfigText->setColour(tARGB(1.0f, 0.5f, 0.5f, 0.5f));
        }
        mAttrState = (mAttrState & ~0x3F00) | (kLOSEFOCUS << 8); // tAttrState::mMode (bits 8-13)
        break;
    }
    case cUIState::kONSCREENPOPUPOPTION1:
    case cUIState::kONSCREENPOPUPPREV:
        cFEStateNet::onPopupEvent(popup, kind);
        break;
    default:
        cFEStateNet::onPopupEvent(popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onConnectionWarningPopupEvent__17cFEStateNetConfigP8cUIStatei);
#ifdef SKIP_ASM
/**
 * Handles the connection-warning popup (id 2076): once it is gone, re-enables "PairSettings".
 *
 * Every event goes to cFEStateNet::onPopupEvent; on kONPOPUPDESTROY it then clears mpPairSettings' static flag (vtable
 * entry 8).
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateNetConfig::onConnectionWarningPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONPOPUPDESTROY) {
        cFEStateNet::onPopupEvent(popup, event);
        mpPairSettings->setStatic(0);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenetconfig", onPopupEvent__17cFEStateNetConfigP8cUIStateUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Hands a popup's event to the handler for that popup's message id, else to the cFEStateNet handler.
 *
 * The id is the popup's miMiscData (+0x18): 0x81C cFEStateNetConfig::onConnectionWarningPopupEvent, 0x80E cFEStateNetConfig::onConnectingPopupEvent, 0x81B cFEStateNetConfig::onDNASErrorPopupEvent, 0x81A
 * cFEStateNetConfig::onDNASAuthPopupEvent, 0x82C cFEStateNetConfig::onAccountMemPopupEvent, 0x840-0x842 (the connect error popups) cFEStateNetConfig::onCardErrorPopupEvent, 0x843 cFEStateNetConfig::onNoConfigPopupEvent,
 * 0x844 (the create/edit question) cFEStateNetConfig::onCreateConfigPopupEvent; any other cFEStateNet::onPopupEvent.
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event; 0xF + i option i chosen, 0x14 back, 0x16 closed)
 */
void cFEStateNetConfig::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case 2076:
        this->onConnectionWarningPopupEvent(pPopup, Event);
        break;
    case 2062:
        this->onConnectingPopupEvent(pPopup, Event);
        break;
    case 2075:
        this->onDNASErrorPopupEvent(pPopup, Event);
        break;
    case 2074:
        this->onDNASAuthPopupEvent(pPopup, Event);
        break;
    case 2092:
        this->onAccountMemPopupEvent(pPopup, Event);
        break;
    case 2112: case 2113: case 2114:
        this->onCardErrorPopupEvent(pPopup, Event);
        break;
    case 2115:
        this->onNoConfigPopupEvent(pPopup, Event);
        break;
    case 2116:
        this->onCreateConfigPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet::onPopupEvent(pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onNetEvent__17cFEStateNetConfigiPv);
#ifdef SKIP_ASM
extern "C" void USTR_copy(void* dst, const void* src);
// PORT: operator_new__FUi really takes (size, tag, flags, d)

static inline unsigned short* Loc1B5E28(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}

/**
 * Handles online events on the network-configuration screen (cFEStateNetConfig's vtable entry 31).
 *
 * 261 pops the top state (cUIStateStack::pop(mpEngine + 0x18, 1)) when bit 1 or 2 of mAttrState is set. 277 and 278
 * (connection errors) with a non-zero code (+0x8) show an OK popup (id 2076) whose text is a new heap copy in
 * mpustrPopupText (the old one is freed): cFEStateNet::getNetErrorText's text for the code, or, when it has none,
 * "kT_POPUP200WarningProblemISP". The "kT_POPUP200WarningCommProblem" chosen for '-dev', '-ath', '-cfg', '-ini', '-dif'
 * and '-ton' is never shown, since cFEStateNet::getNetErrorText knows all of those codes. Other events go to cFEStateNet::onNetEvent.
 *
 * @param id  event type
 * @param msgPtr  the event
 * @return 0, or cFEStateNet::onNetEvent's result
 */
int cFEStateNetConfig::onNetEvent(int id, void* msgPtr)
{
    online_NetErrorEvent* msg = (online_NetErrorEvent*)((char*)msgPtr);
    if (id == 261) {
        if (mAttrState & 6) {
            mpEngine->mStateStack.pop(1);
        }
    } else {
        if (id >= 261) {
            if (id < 279) {
                if (id >= 277) {
                    int type = msg->mError;
                    if (type != 0) {
                        unsigned short* str;
                        switch (type) {
                        case kNetErr_dev:
                        case kNetErr_ath:
                        case kNetErr_cfg:
                        case kNetErr_ini:
                        case kNetErr_dif:
                        case kNetErr_ton:
                            str = Loc1B5E28("kT_POPUP200WarningCommProblem");
                            break;
                        default:
                            str = Loc1B5E28("kT_POPUP200WarningProblemISP");
                            break;
                        }
                        if (mpustrPopupText != 0) {
                            cMemMan_free(mpustrPopupText);
                            mpustrPopupText = 0;
                        }
                        unsigned short* errText = this->getNetErrorText(msg);
                        if (errText != 0) {
                            mpustrPopupText = (unsigned short*)operator_new((USTR_length(errText) + 1) * 2,
                                    "disconnected_from_serverErrorString", 0x100, 0);
                            USTR_copy(mpustrPopupText, errText);
                        } else {
                            mpustrPopupText = (unsigned short*)operator_new(
                                    (USTR_length((const unsigned short*)((void*)str)) + 1) * 2,
                                    "disconnected_from_serverErrorString", 0x100, 0);
                            strcpy1(mpustrPopupText, str);
                        }
                        int one = 1;
                        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
                        popup->info.meType = one;
                        cPopupInfo* sub = &popup->info;
                        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
                        popup->info.mtMessage.pustr = (const unsigned short*)((void*)mpustrPopupText);
                        popup->info.miMiscData = 2076;
                        popup->info.mtMessage.eType = one;
                        this->showPopup(popup);
                    }
                    return 0;
                }
            }
        }
        return cFEStateNet::onNetEvent(id, msgPtr);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onWidgetPair__17cFEStateNetConfigP7cUIPairUi);
#ifdef SKIP_ASM
/**
 * Answers a pair widget's event on the network-configuration screen: always 0x101 (the default result).
 *
 * @return always 0x101
 */
int cFEStateNetConfig::onWidgetPair(cUIPair*, unsigned int)
{
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onWidgetListBox__17cFEStateNetConfigP10cUIListBoxUi);
#ifdef SKIP_ASM
/**
 * Answers a list box event on the network-configuration screen: blocks scrolling with fewer than 2 settings.
 *
 * @param pListBox  the list box (On Tour pListBox); not used
 * @param key  the list box event; 0 and 1 (scrolling) are refused when miNumSettings <= 1
 * @return 0 for a refused scroll, otherwise 0x101
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int cFEStateNetConfig::onWidgetListBox(cUIListBox* pListBox, unsigned int key)
{
    int result = 257;
    if (key < 2) {
        if (miNumSettings > 1) {
            result = 257;
        } else {
            return 0;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onWidgetEvent__17cFEStateNetConfigP8cUIThingUi);
#ifdef SKIP_ASM
static inline int IsHash1B60A8(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Handles a widget event on the network-configuration screen: connect, create/edit, pick a setting, refresh or
 * back.
 *
 * kONNEXT (pressed) by widget id (+0x18): 0 enables mpPairSettings (slot 8) and starts the connect (cFEStateNetConfig::startConnect,
 * miState 6); 1 ("TextCreateConfig") opens a Yes/No popup "kT_POPUP200CreateEdit" (id 0x844, default option 1).
 * kONCHANGE on "LBSettings" stores its row (mCurrentEntry) in miSelectedSetting and selects it in mpLBAdapters; kONMISC
 * calls cFEStateNetConfig::rescanConfigs (menu row 0); kONPREV sets the FE path offline (cFEStateNet::setFEPath(0)) and switches to a new
 * cFEStateMainMenu (cFEStateMainMenu::cFEStateMainMenu). Others go to the cFEStateNet handler (cFEStateNet::onWidgetEvent). A null widget is ignored.
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateNetConfig::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    cUIThing* obj = pWidget;
    if (((char*)obj) == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT: {
        int miscData = obj->mMiscData;
        switch (miscData) {
        case 0:
            mpPairSettings->setStatic(1);
            this->startConnect();
            break;
        case 1: {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 2;
            cPopupInfo* sub = &popup->info;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
            sub->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
            popup->info.mtMessage.ui = GetHashValue32("kT_POPUP200CreateEdit");
            popup->info.mtMessage.eType = 3;
            popup->info.miMiscData = 2116;
            popup->info.miDefaultOption = 1;
            this->showPopup(popup);
            break;
        }
        }
        break;
    }
    case cUIState::kONCHANGE:
        if (IsHash1B60A8(obj->mHashName, "LBSettings")) {
            miSelectedSetting = ((cUIListBox*)obj)->mCurrentEntry;
            mpLBAdapters->setCurrentEntryByIndex((unsigned char)miSelectedSetting);
        }
        break;
    case cUIState::kONMISC:
        this->rescanConfigs(0);
        break;
    case cUIState::kONPREV:
        cFEStateNet::setFEPath(0);
        pushState(new ("cFEStateMainMenu", 0, 0) cFEStateMainMenu(mpEngine));
        break;
    default:
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", __16cFEStateAuthDNASP9cUIEngineP11cFEStateNet);
#ifdef SKIP_ASM
// PORT: cFEStateNet::cFEStateNet takes (self, a1, a2); the unit declares it with one arg



/**
 * Constructs the DNAS authentication state.
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet) with the engine and parent, sets unk_6F4 2, unk_6F8 0x1E,
 * cFEStateAuthDNAS_vtbl and mHashName 0x44, clears mpAuth, mpTextAuth, miState and mpustrText, then allocates
 * mpustrText (tag "cFEStateAuthDNAS") with room for the localised "kT_205Authenticating" text plus 5 characters, and
 * clears mNeedsLobby (net messages are not filtered here).
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 * @param pParentState  the parent state that receives the result (On Tour pParentState)
 */
cFEStateAuthDNAS::cFEStateAuthDNAS(cUIEngine* pEngine, cFEStateNet* pParentState) : cFEStateNet(pEngine, pParentState)
{
    unk_6F4 = 2;
    unk_6F8 = 0x1E;
    mHashName = 68;
    mpAuth = 0;
    mpTextAuth = 0;
    miState = 0;
    mpustrText = 0;
    cFELocale* locale = SSXApp->FELocale;
    int n = USTR_length(locale->getStringByHash(GetHashValue32("kT_205Authenticating")));
    if (mpustrText != 0) {
        cMemMan_free(mpustrText);
        mpustrText = 0;
    }
    mpustrText = (unsigned short*)operator_new((n + 5) * 2, "cFEStateAuthDNAS", 0x100, 0);
    mNeedsLobby = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", _$_16cFEStateAuthDNAS);
#ifdef SKIP_ASM
/**
 * Destroys the DNAS authentication state: frees its DNAS buffers and deletes the DNAS manager (mpAuth) when it has one,
 * and frees its text (mpustrText); the cFEStateNet part does the rest and frees it when asked.
 */
cFEStateAuthDNAS::~cFEStateAuthDNAS()
{
    if (mpAuth != 0) {
        mpAuth->freeBuffers();
        if (mpAuth != 0) {
            DNASMan__DNASMan((int*)mpAuth, 3);
        }
    }
    if (mpustrText != 0) {
        cMemMan_free(mpustrText);
        mpustrText = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onCreateScreen__16cFEStateAuthDNAS);
#ifdef SKIP_ASM
extern "C" void* DNASMan_DNASMan(void* mem);


// The option block by value, as cBEOptionInterface's getOptions copies it (be/beintoption.h: its accessors work on the
// static mOption, not on the interface object).
static inline tBEOptionDB GetOptions() { return cBEOptionInterface::mOption; }

/**
 * Creates the "205AuthenticatingDNAS" screen and starts the DNAS authentication object.
 *
 * Hides "dnasGroup", creates mpAuth (DNASMan_DNASMan on a 0xA50-byte "cFEStateAuthDNASCreate" block), sets miState 1
 * and starts it (DNASMan::start) in the mode given by the options' iLanguage (bits 22-24 of
 * cBEOptionInterface::mOption, read from a copy of the block; 0-3, other values use 0).
 */
void cFEStateAuthDNAS::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("205AuthenticatingDNAS"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
        cUIThing* widget = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("dnasGroup"));
        if (widget != 0) {
            widget->setVisible(0);
        }
    }
    mpAuth = (DNASMan*)DNASMan_DNASMan(cMemMan_alloc(2640, "cFEStateAuthDNASCreate", 0x100, 0));
    miState = 1;
    cBE::getBE()->getInterface(4);
    int mode = 0;
    switch (GetOptions().iLanguage) {
    case kOPTLANG_English:
        mode = 0;
        break;
    case kOPTLANG_French:
        mode = 1;
        break;
    case kOPTLANG_German:
        mode = 2;
        break;
    case kOPTLANG_Spanish:
        mode = 3;
        break;
    }
    mpAuth->start(mode);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onWidgetCreate__16cFEStateAuthDNASP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;

static inline int IsHash1B65C0(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Binds the DNAS screen's widgets: "TextCancel", "XButton" and "submitrect" are kept and hidden.
 *
 * "TextAuth" becomes mpTextAuth and shows "kT_ovrcmnloading" until authentication starts.
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateAuthDNAS::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    if (IsHash1B65C0(text->mHashName, "TextCancel")) {
        mpTextCancel = text;
        text->setVisible(0);
    } else if (IsHash1B65C0(text->mHashName, "TextAuth")) {
        mpTextAuth = text;
        mpTextAuth->setUnicodeStringByID(GetHashValue32("kT_ovrcmnloading"));
    } else if (IsHash1B65C0(text->mHashName, "XButton")) {
        mpXButton = (cUIThing*)text;
        text->setVisible(0);
    } else if (IsHash1B65C0(text->mHashName, "submitrect")) {
        mpSubmitRect = (cUIThing*)text;
        text->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onInputBegin__16cFEStateAuthDNASP8cUIInput);
#ifdef SKIP_ASM
/**
 * Swallows all input on the DNAS screen; while authenticating (miState 2), "next" or "previous" cancels.
 *
 * A cancel sets the DNAS object's CancelRequest and miState 4.
 *
 * @param obj  the input (On Tour cUIInput* pInput); slots 5 (isNext) and 6 (isPrevious) are read
 * @return always 1
 */
bool cFEStateAuthDNAS::onInputBegin(cUIInput* obj)
{
    if (miState == 2) {
        if (obj->isNext() || obj->isPrevious()) {
            mpAuth->CancelRequest = 1;
            miState = 4;
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", handleEvent__16cFEStateAuthDNASiPv);
#ifdef SKIP_ASM
/**
 * Passes an event on to the DNAS popup's parent state instead of handling it.
 *
 * Calls handleEvent (vtable slot 24) on mpParentState, the cFEStateNetConfig that pushed the popup (cFEStateNetConfig::onConnectingPopupEvent),
 * with both arguments unchanged, the same body as cScreenPopup::handleEvent. The cFEStateNet handler cFEStateNet::handleEvent,
 * which the other online states keep in this slot, never runs for the popup.
 *
 * @param msg  event message (On Tour: msg)
 * @param pParam  event parameter (On Tour: pParam)
 * @return the parent state's handleEvent result
 */
int cFEStateAuthDNAS::handleEvent(int msg, void* pParam)
{
    // mpParentState is the cFEStateNet given to the constructor (cFEStateNetConfig::onConnectingPopupEvent pushes it).
    return static_cast<cFEStateNet*>(mpParentState)->handleEvent(msg, pParam);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onWidgetEvent__16cFEStateAuthDNASP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Passes the DNAS screen's widget events to the cFEStateNet handler, except kONKEYBOARDEND, which is ignored.
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateAuthDNAS::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    if (msg != cUIState::kONKEYBOARDEND) {
        cFEStateNet::onWidgetEvent(pWidget, msg);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onUpdate__16cFEStateAuthDNAS);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d)

static inline int IsReady_001B6798(DNASMan* d) { return d->State >= 3; }
static inline int IsDone_001B6798(DNASMan* d) { return d->State == 5; }

/**
 * Steps the DNAS authentication and reports the result to the parent state.
 *
 * miState 1: once the DNAS object is ready, shows the cancel text, X button, submit rect and "dnasGroup", changes the
 * text to "kT_205Authenticating", starts the check (DNASMan::startCheck) and moves to 2. 2: once done, moves to 3. 3: on an
 * error (AuthError) copies the object's three error texts (ErrorText1, ErrorText2, ErrorText3) into fresh buffers in
 * the parent cFEStateNetConfig's mpustrAuthError[0..2] and sends the parent event 0x10 (slot 17), else 0xF; the state
 * is not advanced, so this repeats each frame until the parent removes the popup. 4 (cancelled): once done, sends 0x14.
 * Every frame then updates the DNAS object (DNASMan::update) and runs the cFEStateNet update.
 */
void cFEStateAuthDNAS::onUpdate()
{
    switch (miState) {
    case 1:
        if (IsReady_001B6798(mpAuth)) {
            mpTextCancel->setVisible(1);
            mpXButton->setVisible(1);
            mpSubmitRect->setVisible(1);
            mpTextAuth->setVisible(1);
            mpTextAuth->setUnicodeStringByID(GetHashValue32("kT_205Authenticating"));
            cUIThing* widget = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("dnasGroup"));
            if (widget != 0) {
                widget->setVisible(1);
            }
            miState = 2;
            mpAuth->startCheck();
        }
        break;
    case 2:
        if (IsDone_001B6798(mpAuth)) {
            miState = 3;
        }
        break;
    case 3: {
        DNASMan* auth = mpAuth;
        if (auth->AuthError != 0) {
            cFEStateNetConfig* parentState = (cFEStateNetConfig*)mpParentState;
            char* errorText1 = (char*)&auth->ErrorText1[0];
            char* errorText2 = (char*)&auth->ErrorText2[0];
            char* errorText3 = (char*)&auth->ErrorText3[0];
            if (parentState->mpustrAuthError[0] != 0) {
                cMemMan_free(parentState->mpustrAuthError[0]);
                parentState->mpustrAuthError[0] = 0;
            }
            parentState->mpustrAuthError[0] = (unsigned short*)operator_new(
                    (USTR_length((const unsigned short*)errorText1) + 1) * 2,
                    "cFEStateAuthDNAS", 0x100, 0);
            if (parentState->mpustrAuthError[1] != 0) {
                cMemMan_free(parentState->mpustrAuthError[1]);
                parentState->mpustrAuthError[1] = 0;
            }
            parentState->mpustrAuthError[1] = (unsigned short*)operator_new(
                    (USTR_length((const unsigned short*)errorText2) + 1) * 2,
                    "cFEStateAuthDNAS", 0x100, 0);
            if (parentState->mpustrAuthError[2] != 0) {
                cMemMan_free(parentState->mpustrAuthError[2]);
                parentState->mpustrAuthError[2] = 0;
            }
            parentState->mpustrAuthError[2] = (unsigned short*)operator_new(
                    (USTR_length((const unsigned short*)errorText3) + 1) * 2,
                    "cFEStateAuthDNAS", 0x100, 0);
            USTR_copy(parentState->mpustrAuthError[0], errorText1);
            USTR_copy(parentState->mpustrAuthError[1], errorText2);
            USTR_copy(parentState->mpustrAuthError[2], errorText3);
            mpParentState->onPopupEvent(this, 0x10);
        } else {
            mpParentState->onPopupEvent(this, 0xF);
        }
        break;
    }
    case 4:
        if (IsDone_001B6798(mpAuth)) {
            mpParentState->onPopupEvent(this, 20);
        }
        break;
    }
    mpAuth->update();
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onWidgetMenu__16cFEStateAuthDNASP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Menu events on the DNAS screen: reports kONOPTION and kONMISC as handled (0x100), every other as not (0x101).
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param key  the menu event (On Tour Event)
 * @return 0x100 for kONOPTION and kONMISC, else 0x101
 */
int cFEStateAuthDNAS::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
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
INCLUDE_ASM("fe/festatenetconfig", __21cFEStateAuthDNASErrorP9cUIEngineP11cFEStateNetPUsN23);
#ifdef SKIP_ASM
// PORT: cFEStateNet::cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the DNAS error popup with its three texts.
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet) with the engine and parent, keeps the body, footer and title
 * strings, and stores cFEStateAuthDNASError_vtbl and mHashName 0x45.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 * @param pParentState  the parent state (On Tour pParentState)
 * @param pustrBody  the body text (unicode), stored in mpustrBody
 * @param pustrFooter  the footer text (unicode), stored in mpustrFooter
 * @param pustrTitle  the title text (unicode), stored in mpustrTitle
 */
cFEStateAuthDNASError::cFEStateAuthDNASError(cUIEngine* pEngine, cFEStateNet* pParentState, unsigned short* pustrBody,
    unsigned short* pustrFooter, unsigned short* pustrTitle)
    : cFEStateNet(pEngine, pParentState)
{
    mpustrBody = pustrBody;
    mpustrFooter = pustrFooter;
    mpustrTitle = pustrTitle;
    mHashName = 69;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", _$_21cFEStateAuthDNASError);
#ifdef SKIP_ASM
/**
 * Destroys the DNAS authentication error state; it owns nothing of its own, so its cFEStateNet part does the work and
 * frees it when asked.
 */
cFEStateAuthDNASError::~cFEStateAuthDNASError()
{
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onCreateScreen__21cFEStateAuthDNASError);
#ifdef SKIP_ASM
/**
 * Creates and plays the "207DNASerror" screen.
 */
void cFEStateAuthDNASError::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("207DNASerror"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen = (cUIScreen*)screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onWidgetCreate__21cFEStateAuthDNASErrorP8cUIThing);
#ifdef SKIP_ASM
static inline int IsHash1B6BB8(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Binds the DNAS error popup's widgets: "Footer", "Body" and "Title" are kept in mpFooter / mpBody / mpTitle.
 *
 * "dnasGroup" is made visible and "MenuDNAS" gets mAttrMenu.mDisableDirSound (bit 3).
 *
 * @param obj  the widget being created (On Tour pWidget)
 */
void cFEStateAuthDNASError::onWidgetCreate(cUIThing* obj)
{
    if (IsHash1B6BB8(obj->mHashName, "Footer")) {
        mpFooter = (cUIText*)obj;
    } else if (IsHash1B6BB8(obj->mHashName, "Body")) {
        mpBody = (cUIText*)obj;
    } else if (IsHash1B6BB8(obj->mHashName, "Title")) {
        mpTitle = (cUIText*)obj;
    } else if (IsHash1B6BB8(obj->mHashName, "dnasGroup")) {
        obj->setVisible(1);
    } else if (IsHash1B6BB8(obj->mHashName, "MenuDNAS")) {
        ((cUIMenu*)obj)->mAttrMenu.mDisableDirSound = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onGainTransition__21cFEStateAuthDNASErrorb);
#ifdef SKIP_ASM
struct cUIScreen;

static inline void PlayLabel_001B6C98(void* vvself, char* label)
{
    cUIState* vself = (cUIState*)vvself;
    cUIState* self = (cUIState*)vself;
    int frame = self->mpScreen->getFrameByLabel(GetHashValue32(label));
    if (frame != cUIScreen::kNoFrame) {
        self->mpScreen->playFrame(frame, 1);
    }
}

/**
 * Fills the DNAS error popup the first time it opens.
 *
 * An empty footer plays the "short" layout and hides mpFooter; otherwise plays "full" and wraps the footer text in.
 * The body and title are wrapped into their widgets, or hidden when empty. Finally plays "Animation Start".
 *
 * @param on  nonzero the first time the state opens (On Tour bFirstTime)
 * @return 1 (the transition is done)
 */
bool cFEStateAuthDNASError::onGainTransition(bool on)
{
    if (on) {
        if (strlen1(mpustrFooter) == 0) {
            PlayLabel_001B6C98(this, "short");
            mpFooter->setVisible(0);
        } else {
            PlayLabel_001B6C98(this, "full");
            mpFooter->setUnicodeStringWrap(mpustrFooter);
        }
        if (strlen1(mpustrBody) == 0) {
            mpBody->setVisible(0);
        } else {
            mpBody->setUnicodeStringWrap(mpustrBody);
        }
        if (strlen1(mpustrTitle) == 0) {
            mpTitle->setVisible(0);
        } else {
            mpTitle->setUnicodeStringWrap(mpustrTitle);
        }
        PlayLabel_001B6C98(this, "Animation Start");
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", handleEvent__21cFEStateAuthDNASErroriPv);
#ifdef SKIP_ASM
/**
 * Passes an event on to the DNAS error popup's parent state instead of handling it.
 *
 * Calls handleEvent (vtable slot 24) on mpParentState, the cFEStateNetConfig that pushed the popup when
 * authentication failed (cFEStateNetConfig::onDNASAuthPopupEvent), with both arguments unchanged, the same body as cScreenPopup::handleEvent and
 * cFEStateAuthDNAS::handleEvent; the cFEStateNet handler cFEStateNet::handleEvent never runs for the popup.
 *
 * @param msg  event message (On Tour: msg)
 * @param pParam  event parameter (On Tour: pParam)
 * @return the parent state's handleEvent result
 */
int cFEStateAuthDNASError::handleEvent(int msg, void* pParam)
{
    // mpParentState is the cFEStateNet given to the constructor (cFEStateNetConfig::onDNASAuthPopupEvent pushes it).
    return static_cast<cFEStateNet*>(mpParentState)->handleEvent(msg, pParam);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onWidgetEvent__21cFEStateAuthDNASErrorP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Closes the DNAS error popup on select or back: tells the parent state (slot 17, onPopupEvent) kONSCREENPOPUPOPTION0.
 *
 * kONOPTION and kONMISC are ignored; the rest go to the cFEStateNet handler (cFEStateNet::onWidgetEvent).
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateAuthDNASError::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONNEXT:
    case cUIState::kONPREV:
        mpParentState->onPopupEvent(this, 0xF);
        break;
    case cUIState::kONOPTION:
    case cUIState::kONMISC:
        break;
    default:
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onWidgetMenu__21cFEStateAuthDNASErrorP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Menu events on the DNAS error popup: reports kONOPTION and kONMISC as handled (0x100), every other as not (0x101).
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param key  the menu event (On Tour Event)
 * @return 0x100 for kONOPTION and kONMISC, else 0x101
 */
int cFEStateAuthDNASError::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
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
INCLUDE_ASM("fe/festatenetconfig", __21cFEStateNetAccountMemP9cUIEngineP8cUIStateiPCcT4);
#ifdef SKIP_ASM
extern char AccountData_view[] __asm__("AccountData");

static inline void SetNames_001B6ED0(char* buf1, char* buf2, const char* a, const char* b)
{
    if (a) {
        strcpy(buf1, a);
    }
    if (b) {
        strcpy(buf2, b);
    }
}

/**
 * Constructs the online-account memory-card popup state and picks its first card step from the mode.
 *
 * Runs the cFEBlankPopup constructor, stores cFEStateNetAccountMem_vtbl, clears the name, password, errors and flags,
 * copies @p name and @p name2 into mszUserName / mszPassword, and starts cFEStateNetAccountMem::setStep at the
 * mode's step: 0 -> 0, 1 -> 5, 2 -> 0xB, 3 -> 0x13 (mode 3 copies the names from AccountData instead), stored in
 * miStartState. Finally creates the card object SharedLoginMan (cSharedLoginMan::createInstance).
 *
 * @param pEngine  the UI engine (On Tour cUIState ctor pEngine), for the base constructor
 * @param owner  the parent state told of the result (mpParentState), for the base constructor
 * @param mode  which card operation to run (0, 1, 2 or 3; see above)
 * @param name  the account name (LobbyMan mUserName / tLobbyAccount mName at the call sites)
 * @param name2  the account password
 */
cFEStateNetAccountMem::cFEStateNetAccountMem(cUIEngine* pEngine, cUIState* owner, int mode, const char* name,
        const char* name2) : cFEBlankPopup(pEngine, owner)
{
    char* buf1 = mszUserName;
    char* buf2 = mszPassword;
    mszUserName[0] = 0;
    mszPassword[0] = 0;
    miError = 0;
    mbCardError = 0;
    mbCardBusy = 0;
    mbAccountMismatch = 0;
    SetNames_001B6ED0(buf1, buf2, name, name2);
    switch (mode) {
    case 0:
        setStep(0);
        miStartState = 0;
        break;
    case 1:
        setStep(5);
        miStartState = 5;
        break;
    case 2:
        setStep(11);
        miStartState = 11;
        break;
    case 3:
        SetNames_001B6ED0(buf1, buf2, AccountData_view, AccountData_view + 0x11);
        setStep(19);
        miStartState = 19;
        break;
    }
    cSharedLoginMan::createInstance();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", cFEStateNetAccountMem__cFEStateNetAccountMem);
#ifdef SKIP_ASM
// PORT: unit declares cFEStateNet__cFEStateNet with one arg; the body takes (self, flags)
extern "C" void cFEStateNet__cFEStateNet_dtor(void* self, int flags) __asm__("_$_11cFEStateNet");

/**
 * Destroys the online-account memory-card popup: deletes the card object, then runs the base destructors.
 *
 * Restores cFEStateNetAccountMem_vtbl, deletes SharedLoginMan (cSharedLoginMan::destroyInstance), stores cFEBlankPopup's vtable cFEBlankPopup_vtbl
 * and runs the cFEStateNet destructor (cFEStateNet__cFEStateNet) with @p flags.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory (handled by the base destructor)
 */
#if RETAIL_VTABLES
extern "C" void cFEStateNetAccountMem__cFEStateNetAccountMem(cFEStateNetAccountMem* self, int flags)
{
    VPTR_OF(cListNode, self) = cFEStateNetAccountMem_vtbl;
    cSharedLoginMan::destroyInstance();
    VPTR_OF(cListNode, self) = cFEBlankPopup_vtbl;
    cFEStateNet__cFEStateNet_dtor(((cFEStateNet*)self), flags);
}
#else
/**
 * Destroys the online-account memory-card popup: deletes SharedLoginMan (cSharedLoginMan::destroyInstance); the
 * cFEBlankPopup and cFEStateNet bases are then destroyed by their own destructors.
 */
cFEStateNetAccountMem::~cFEStateNetAccountMem()
{
    cSharedLoginMan::destroyInstance();
}
#endif /* RETAIL_VTABLES */
#endif

//99.29%
INCLUDE_ASM("fe/festatenetconfig", onCreateScreen__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
/**
 * Creates the account popup's screen: the cFEBlankPopup handler (cFEBlankPopup::onCreateScreen) adds and plays its blank screen.
 */
void cFEStateNetAccountMem::onCreateScreen()
{
    cFEBlankPopup::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", clearAccount__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
/**
 * Clears mszUserName and mszPassword and copies the empty names into the saved-account buffer.
 *
 * Runs after the account was deleted from the card (cFEStateNetAccountMem::updateDeleteStep); the copy is cFEStateNetAccountMem::copyToAccountData.
 */
void cFEStateNetAccountMem::clearAccount()
{
    int zero = 0;
    mszUserName[0] = (signed char)zero;
    mszPassword[0] = (signed char)zero;
    copyToAccountData();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", setStep__21cFEStateNetAccountMemi);
#ifdef SKIP_ASM
extern "C" void showErrorPopup__21cFEStateNetAccountMemUi(char* self, unsigned int msg);
void func_00265E20(void* p) __asm__("func_00265E20__FPv");
// PORT: sprintf1 is a varargs formatter (dst, fmt, ...); the unit declares a 3-arg view
extern "C" void sprintf1_1B70D0(void* str, const unsigned short* fmt, ...) __asm__("sprintf1");

static inline unsigned short* Loc1B70D0(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}


/**
 * Moves the account memory-card popup to a new step (miState) and starts that step's card request and popup.
 *
 * Card requests go to the shared-login manager SharedLoginMan (its state word, driven by cSharedLoginMan_update); texts are
 * formatted into mustrText and shown with cFEStateNetAccountMem::showPopup (slot "1"). 1, 6, 12, 20: "kT_MEMFECheckingCardPS2" and a read
 * (cSharedLoginMan::requestReadAccount). 7: "kT_MEMOVOverWriteFile" Yes/No (popup id 8). 8: copies the names (cFEStateNetAccountMem::copyToAccountData) and saves
 * (cSharedLoginMan::requestSaveAccount, "kT_MEMOVSaveSavingPS2NGC"). 13: "kT_MEMFormatCardPS2" Yes/No (id 14). 14: formats (cSharedLoginMan::requestFormat).
 * 16: below 17 KB free (cSharedLoginMan::getCardFreeSpace) sets miError 3 and goes to 17, else creates the save (cSharedLoginMan::requestCreateAccount). 21:
 * "kT_POPUPTITLEDeleteAccount" Yes/No (id 22). 22: deletes (func_00265E20, "kT_MEMDeletingPS2"). 25:
 * "kT_MEMOVDamagedDataPS2" Yes/No (id 26). 26: func_00265E20 with the saving text. 27: like 16 without the space check.
 * 3, 9, 15, 17, 23 (after copying the names) and 28 show the result popup cFEStateNetAccountMem::showErrorPopup for miError. 4, 10, 18, 24, 29
 * pop this popup (cUIStateStack::pop). 8, 22 and 26 jump to 9, 23 and 28 when mbCardError is set; mbCardBusy is 1 while
 * a request runs. 0, 5, 11 and 19 clear mbCardError and mbCardBusy, 2 only mbCardBusy. The Yes/No popups' ids are the
 * next step (default option 1).
 *
 * @param state  the new step
 */
void cFEStateNetAccountMem::setStep(int state)
{
    char buf[0x20];
    miState = state;
    unsigned short* str = Loc1B70D0("kT_POPUPCMNEABigLogin");
    usprintf(buf, "%d", 1);
    switch ((unsigned int)state) {
    case 1: {
        unsigned short* text = mustrText;
        ((cSharedLoginMan*)SharedLoginMan)->clearCardChanged();
        ((cSharedLoginMan*)SharedLoginMan)->requestReadAccount();
        sprintf1_1B70D0(text, Loc1B70D0("kT_MEMFECheckingCardPS2"), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 6: {
        unsigned short* text = mustrText;
        ((cSharedLoginMan*)SharedLoginMan)->clearCardChanged();
        ((cSharedLoginMan*)SharedLoginMan)->requestReadAccount();
        sprintf1_1B70D0(text, Loc1B70D0("kT_MEMFECheckingCardPS2"), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 7: {
        unsigned short* text = mustrText;
        mbCardError = 0;
        mbCardBusy = 0;
        ((cSharedLoginMan*)SharedLoginMan)->clearCardChanged();
        sprintf1_1B70D0(text, Loc1B70D0("kT_MEMOVOverWriteFile"), str);
        int yesId = GetHashValue32("kT_CMNYes");
        int noId = GetHashValue32("kT_CMNNo");
        showPopup(8, 1, yesId, noId, 0, text);
        break;
    }
    case 8: {
        copyToAccountData();
        mbCardBusy = 1;
        if (mbCardError != 0) {
            setStep(9);
            break;
        }
        unsigned short* text = mustrText;
        ((cSharedLoginMan*)SharedLoginMan)->requestSaveAccount();
        sprintf1_1B70D0(text, Loc1B70D0("kT_MEMOVSaveSavingPS2NGC"), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 12: {
        unsigned short* text = mustrText;
        ((cSharedLoginMan*)SharedLoginMan)->clearCardChanged();
        ((cSharedLoginMan*)SharedLoginMan)->requestReadAccount();
        sprintf1_1B70D0(text, Loc1B70D0("kT_MEMFECheckingCardPS2"), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 13: {
        unsigned short* text = mustrText;
        mbCardBusy = 0;
        mbCardError = 0;
        ((cSharedLoginMan*)SharedLoginMan)->clearCardChanged();
        sprintf1_1B70D0(text, Loc1B70D0("kT_MEMFormatCardPS2"), buf);
        int yesId = GetHashValue32("kT_CMNYes");
        int noId = GetHashValue32("kT_CMNNo");
        showPopup(0xE, 1, yesId, noId, 0, text);
        break;
    }
    case 14: {
        mbCardBusy = 1;
        unsigned short* text = mustrText;
        ((cSharedLoginMan*)SharedLoginMan)->requestFormat();
        sprintf1_1B70D0(text, Loc1B70D0("kT_MEMFormattingPS2"), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 16: {
        mbCardBusy = 0;
        if (((cSharedLoginMan*)SharedLoginMan)->getCardFreeSpace() < 17) {
            miError = 3;
            setStep(17);
            break;
        }
        mbCardBusy = 1;
        unsigned short* text = mustrText;
        copyToAccountData();
        ((cSharedLoginMan*)SharedLoginMan)->requestCreateAccount();
        sprintf1_1B70D0(text, Loc1B70D0("kT_MEMOVSaveSavingPS2NGC"), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 0:
    case 5:
    case 11:
    case 19:
        mbCardError = 0;
    case 2:
        mbCardBusy = 0;
        break;
    case 20: {
        unsigned short* text = mustrText;
        ((cSharedLoginMan*)SharedLoginMan)->clearCardChanged();
        ((cSharedLoginMan*)SharedLoginMan)->requestReadAccount();
        sprintf1_1B70D0(text, Loc1B70D0("kT_MEMFECheckingCardPS2"), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 21: {
        unsigned short* text = mustrText;
        mbCardBusy = 0;
        mbCardError = 0;
        ((cSharedLoginMan*)SharedLoginMan)->clearCardChanged();
        strcpy1(text, Loc1B70D0("kT_POPUPTITLEDeleteAccount"));
        int yesId = GetHashValue32("kT_CMNYes");
        int noId = GetHashValue32("kT_CMNNo");
        showPopup(22, 1, yesId, noId, 0, text);
        break;
    }
    case 22: {
        mbCardBusy = 1;
        if (mbCardError != 0) {
            setStep(23);
            break;
        }
        unsigned short* text = mustrText;
        ((cSharedLoginMan*)SharedLoginMan)->func_00265E20();
        strcpy1(text, Loc1B70D0("kT_MEMDeletingPS2"));
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 23:
        copyToAccountData();
    case 3:
    case 9:
    case 15:
    case 17:
        showErrorPopup(miError);
        break;
    case 25: {
        unsigned short* text = mustrText;
        mbCardBusy = 0;
        mbCardError = 0;
        ((cSharedLoginMan*)SharedLoginMan)->clearCardChanged();
        sprintf1_1B70D0(text, Loc1B70D0("kT_MEMOVDamagedDataPS2"), buf);
        int yesId = GetHashValue32("kT_CMNYes");
        int noId = GetHashValue32("kT_CMNNo");
        showPopup(26, 1, yesId, noId, 0, text);
        break;
    }
    case 26: {
        mbCardBusy = 1;
        if (mbCardError != 0) {
            setStep(0x1C);
            break;
        }
        unsigned short* text = mustrText;
        ((cSharedLoginMan*)SharedLoginMan)->func_00265E20();
        sprintf1_1B70D0(text, Loc1B70D0("kT_MEMOVSaveSavingPS2NGC"), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 27: {
        mbCardBusy = 1;
        unsigned short* text = mustrText;
        copyToAccountData();
        ((cSharedLoginMan*)SharedLoginMan)->requestCreateAccount();
        sprintf1_1B70D0(text, Loc1B70D0("kT_MEMOVSaveSavingPS2NGC"), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 4:
    case 10:
    case 18:
    case 24:
    case 29:
        mpEngine->mStateStack.pop(1);
        break;
    case 28:
        showErrorPopup(miError);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", showPopup__21cFEStateNetAccountMemiiiiPCUsT5);
#ifdef SKIP_ASM
/**
 * Shows a popup for the account memory-card popup: 0, 1 or 2 buttons, optional title and unicode body text.
 *
 * Two buttons get @p defaultSel as miDefaultOption, one button option 0; with none it is button-less. The title and
 * body are stored as unicode string pointers (type 1). Sets miMiscData to @p popupId, mbPassUpdate, and clears
 * mbReceivePrev (no back) in every case.
 *
 * @param popupId  popup id (the step to go to on Yes)
 * @param defaultSel  default option with two buttons
 * @param firstButton  hash of the first option text, or 0 for none
 * @param secondButton  hash of the second option text, or 0
 * @param titleText  unicode title, or 0
 * @param bodyText  unicode message, or 0
 */
void cFEStateNetAccountMem::showPopup(int popupId, int defaultSel, int firstButton, int secondButton,
        const unsigned short* titleText, const unsigned short* bodyText)
{
    cScreenPopup* popup = (cScreenPopup*)createPopup();
    cPopupInfo* sub = &popup->info;
    if (firstButton != 0) {
        if (secondButton != 0) {
            popup->info.meType = 2;
            sub->setPopupOptionNames2(0, firstButton);
            sub->setPopupOptionNames2(1, secondButton);
            popup->info.miDefaultOption = defaultSel;
        } else {
            popup->info.meType = 1;
            sub->setPopupOptionNames2(0, firstButton);
            popup->info.miDefaultOption = 0;
        }
    } else {
        popup->info.meType = 0;
        popup->info.mbReceivePrev = 0;
        popup->info.miDefaultOption = 0;
    }
    if (titleText != 0) {
        sub->mtTitle.pustr = titleText;
        sub->mtTitle.eType = 1;
    }
    if (bodyText != 0) {
        sub->mtMessage.pustr = bodyText;
        sub->mtMessage.eType = 1;
    }
    sub->miMiscData = popupId;
    sub->mbReceivePrev = 0;
    sub->mbPassUpdate = 1;
    cFEStateNet::showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", copyToAccountData__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
/**
 * Copies mszUserName and mszPassword into the saved-account buffer AccountData (sharedlogin_setAccountName, sharedlogin_setAccountPassword).
 */
void cFEStateNetAccountMem::copyToAccountData()
{
    sharedlogin_setAccountName((char*)&mszUserName);
    sharedlogin_setAccountPassword((char*)&mszPassword);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateCheckCardStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
/**
 * Moves the account memory-card popup to step 2 (wait for the card read): cFEStateNetAccountMem::setStep(self, 2).
 */
void cFEStateNetAccountMem::updateCheckCardStep()
{
    setStep(2);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateLoadReadStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
static inline bool IsMode_001B77C8(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 2 of the account memory-card popup (load): finishes when the read is done.
 *
 * Read succeeded (manager state 4): step 4 (close). Read failed (state 5): step 4 for miError 1, else step 3 (the error
 * popup).
 */
void cFEStateNetAccountMem::updateLoadReadStep()
{
    if (IsMode_001B77C8(4)) {
        setStep(4);
    } else if (IsMode_001B77C8(5)) {
        if (miError == 1) {
            setStep(4);
        } else {
            setStep(3);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateSaveReadStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM

static inline bool IsMode_001B7820(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 6 of the account memory-card popup (save): picks the next step from the card read.
 *
 * Read succeeded (manager state 4): step 7 (ask to overwrite). Failed (5): miError 2 on an available, unformatted card
 * (cSharedLoginMan::isCardUnformatted) goes to 13 (ask to format), 1 to 16 (create the save), 5 or 6 to 25 (damaged data), anything else to
 * 9 (error popup).
 */
void cFEStateNetAccountMem::updateSaveReadStep()
{
    if (IsMode_001B7820(4)) {
        setStep(7);
    } else if (IsMode_001B7820(5)) {
        if (miError == 2 && ((cSharedLoginMan*)SharedLoginMan)->isCardUnformatted() != 0) {
            setStep(13);
        } else if (miError == 1) {
            setStep(0x10);
        } else if (miError == 5) {
            setStep(25);
        } else if (miError == 6) {
            setStep(25);
        } else {
            setStep(9);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateSaveStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
static inline bool IsMode_001B78F0(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 8 of the account memory-card popup: the save finished (manager state 8, step 10) or failed (9, step 9).
 */
void cFEStateNetAccountMem::updateSaveStep()
{
    if (IsMode_001B78F0(8)) {
        setStep(10);
    } else if (IsMode_001B78F0(9)) {
        setStep(9);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateMode2ReadStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
static inline bool IsMode_001B7938(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 12 of the account memory-card popup: picks the next step from the card read, like cFEStateNetAccountMem::updateSaveReadStep.
 *
 * Read succeeded: step 7. Failed: miError 2 on an available, unformatted card goes to 13, 1 to 16, 5 or 6 to 25,
 * anything else to 17 (where cFEStateNetAccountMem::updateSaveReadStep uses 9).
 */
void cFEStateNetAccountMem::updateMode2ReadStep()
{
    if (IsMode_001B7938(4)) {
        setStep(7);
    } else if (IsMode_001B7938(5)) {
        if (miError == 2 && ((cSharedLoginMan*)SharedLoginMan)->isCardUnformatted() != 0) {
            setStep(13);
        } else if (miError == 1) {
            setStep(0x10);
        } else if (miError == 5) {
            setStep(25);
        } else if (miError == 6) {
            setStep(25);
        } else {
            setStep(17);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateFormatStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
static inline bool IsMode_001B7A08(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 14 of the account memory-card popup: format done (manager state 21, step 16: create the save) or failed
 * (22, step 15).
 */
void cFEStateNetAccountMem::updateFormatStep()
{
    if (IsMode_001B7A08(21)) {
        setStep(0x10);
    } else if (IsMode_001B7A08(22)) {
        setStep(0xF);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateCreateSaveStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
static inline bool IsMode_001B7A50(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 16 of the account memory-card popup: the save was created (manager state 12, step 18) or not (13, step 17).
 */
void cFEStateNetAccountMem::updateCreateSaveStep()
{
    if (IsMode_001B7A50(0xC)) {
        setStep(18);
    } else if (IsMode_001B7A50(13)) {
        setStep(17);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateDeleteReadStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
static inline bool IsMode_001B7A98(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 20 of the account memory-card popup (delete): checks the saved account before asking to delete it.
 *
 * Read succeeded: when the card's account (AccountData name / AccountData + 0x11 password) differs from mszUserName /
 * mszPassword it sets miError 24, mbAccountMismatch and mbCardError and goes to 23 (error popup), else to 21 (ask to
 * delete). Read failed: miError 1 is treated like a mismatch; 5 or 6 go to 21; 2 sets miError 24 and mbAccountMismatch
 * when the card is available but unformatted, then calls cFEStateNetAccountMem::setStep(self, 23) twice (the branch falls into the
 * default one; likely bug); anything else goes to 23.
 */
void cFEStateNetAccountMem::updateDeleteReadStep()
{
    if (IsMode_001B7A98(4)) {
        if (strcmp(AccountData_view, (char*)&mszUserName) != 0
            || strcmp(AccountData_view + 0x11, (char*)&mszPassword) != 0) {
            miError = 0x18;
            mbAccountMismatch = 1;
            mbCardError = 1;
            setStep(23);
        } else {
            setStep(21);
        }
    } else if (IsMode_001B7A98(5)) {
        int error = miError;
        if (error == 1) {
            mbAccountMismatch = 1;
            mbCardError = 1;
            miError = 0x18;
            setStep(23);
        } else if (error == 5) {
            setStep(21);
        } else if (error == 6) {
            setStep(21);
        } else if (error == 2) {
            if (((cSharedLoginMan*)SharedLoginMan)->isCardUnformatted() != 0) {
                mbAccountMismatch = 1;
                miError = 0x18;
            }
            setStep(23);
            goto dflt;
        } else {
        dflt:
            setStep(23);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateDeleteStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
static inline bool IsMode_001B7BC0(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 22 of the account memory-card popup: after the delete clears the names (cFEStateNetAccountMem::clearAccount) and goes to 24, or
 * to 23 on failure.
 *
 * Manager state 16 is success, 17 failure.
 */
void cFEStateNetAccountMem::updateDeleteStep()
{
    if (IsMode_001B7BC0(0x10)) {
        clearAccount();
        setStep(0x18);
    } else if (IsMode_001B7BC0(17)) {
        setStep(23);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateRemoveDamagedStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
static inline bool IsMode_001B7C28(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 26 of the account memory-card popup: after removing damaged data goes to 27 (create the save), or to 28 on
 * failure.
 *
 * Manager state 16 is success, 17 failure.
 */
void cFEStateNetAccountMem::updateRemoveDamagedStep()
{
    if (IsMode_001B7C28(0x10)) {
        setStep(27);
    } else if (IsMode_001B7C28(17)) {
        setStep(0x1C);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateRecreateSaveStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
static inline bool IsMode_001B7C70(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 27 of the account memory-card popup: the save was created (manager state 12, step 29) or not (13, step 28).
 */
void cFEStateNetAccountMem::updateRecreateSaveStep()
{
    if (IsMode_001B7C70(0xC)) {
        setStep(29);
    } else if (IsMode_001B7C70(13)) {
        setStep(0x1C);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onUpdate__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Runs one frame of the account memory-card popup: polls the card and steps the current card state.
 *
 * Updates the card object SharedLoginMan (cSharedLoginMan_update) and copies its status word into miError; when cSharedLoginMan::hasCardChanged
 * reports a card change it sets mbCardError (and error 2 if none). Then by miState: the start steps 0, 5, 11 and 19
 * advance to 1, 6, 12 and 20 with cFEStateNetAccountMem::setStep; 1, 2, 6, 8, 12, 14, 16, 20, 22, 26 and 27 run their step helpers
 * (cFEStateNetAccountMem::updateCheckCardStep .. cFEStateNetAccountMem::updateRecreateSaveStep); the popup-wait states 7, 13, 21 and 25 call cSharedLoginMan::recheckCard on the card; 28 and
 * 29 do nothing.
 */
void cFEStateNetAccountMem::onUpdate()
{
    cSharedLoginMan_update(SharedLoginMan);
    int* mc = SharedLoginMan;
    miError = mc[1];
    if (((cSharedLoginMan*)mc)->hasCardChanged() != 0) {
        mbCardError = 1;
        if (miError == 0) {
            miError = 2;
        }
    }
    switch (miState) {
    case 0: setStep(1); break;
    case 1: this->updateCheckCardStep(); break;
    case 2: this->updateLoadReadStep(); break;
    case 5: setStep(6); break;
    case 6: this->updateSaveReadStep(); break;
    case 8: this->updateSaveStep(); break;
    case 11: setStep(0xC); break;
    case 12: this->updateMode2ReadStep(); break;
    case 14: this->updateFormatStep(); break;
    case 16: this->updateCreateSaveStep(); break;
    case 19: setStep(20); break;
    case 20: this->updateDeleteReadStep(); break;
    case 22: this->updateDeleteStep(); break;
    case 7: case 13: case 21: case 25: ((cSharedLoginMan*)SharedLoginMan)->recheckCard(); break;
    case 26: this->updateRemoveDamagedStep(); break;
    case 27: this->updateRecreateSaveStep(); break;
    case 28: case 29: break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", showErrorPopup__21cFEStateNetAccountMemUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).






// sprintf1 is a varargs formatter (dst, fmt, ...); the plain declaration above is a 3-arg view.
extern "C" void sprintf1_v(void* dst, const unsigned short* fmt, ...) __asm__("sprintf1");

// usprintf is a varargs formatter (buf, fmt, ...); the plain declaration above is a 3-arg view.
extern "C" void usprintf_v(char* buf, const char* fmt, ...) __asm__("usprintf");


static inline unsigned short* Loc_B7E40(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}

static inline bool IsMode_001B7E40(int m)
{
    return *SharedLoginMan == m;
}


/**
 * Shows the result popup of a failed account memory-card step, chosen by the card error.
 *
 * Default: one OK option and no text. 2: when no card request ran (mbCardBusy 0) "kT_MEMOVNotFormattedPS2" for an
 * available, unformatted card (cSharedLoginMan::isCardUnformatted), else cFEStateNetAccountMem::formatNotDetectedText's not-detected text; when one ran, cFEStateNetAccountMem::formatFailedText's
 * failure text. 3: "kT_MEMOnlineTooBigPS2" (17 KB needed). 5: in step 3 "kT_MEMOnlineCorruptPS2", else cFEStateNetAccountMem::formatFailedText.
 * 1, 4 and 6-24: cFEStateNetAccountMem::formatFailedText. 0: only when the format failed (manager state 22): "kT_MEMOVNotDetectedPS2" with no
 * card (cSharedLoginMan::isCardMissing), else "kT_MEMFEFormatFailed". Those get Retry / Continue. Except for 2, 3 and 5-in-step-3,
 * mbCardError replaces the text with "kT_POPUPCMNCardRemoved" (Retry / Continue). In step 23 the options
 * become a single Continue. Shown with cFEStateNetAccountMem::showPopup (id -1 with two options, 0 with one; slot "1").
 *
 * @param mode  the card error (miError)
 */
void cFEStateNetAccountMem::showErrorPopup(unsigned int mode)
{
    char buf[0x20];
    unsigned short* cur = 0;
    int secondOption = 0;
    int flag = 1;
    int firstOption = GetHashValue32("kT_BTNOK");
    usprintf_v(buf, "%d", 1);
    switch (mode) {
    case 2:
        if (mbCardBusy == 0) {
            if (((cSharedLoginMan*)SharedLoginMan)->isCardUnformatted()) {
                sprintf1_v(mustrText, Loc_B7E40("kT_MEMOVNotFormattedPS2"), buf);
            } else {
                formatNotDetectedText();
            }
        } else {
            formatFailedText();
        }
        flag = 0;
        firstOption = GetHashValue32("kT_MEMOVRetry");
        secondOption = GetHashValue32("kT_CMNContinue");
        cur = mustrText;
        break;
    case 3:
        sprintf1_v(mustrText, Loc_B7E40("kT_MEMOnlineTooBigPS2"), buf, 17);
        flag = 0;
        firstOption = GetHashValue32("kT_MEMOVRetry");
        secondOption = GetHashValue32("kT_CMNContinue");
        cur = mustrText;
        break;
    case 5:
        if (miState == 3) {
            flag = 0;
            unsigned short* loginText = Loc_B7E40("kT_POPUPCMNEABigLogin");
            unsigned short* corruptFormat = Loc_B7E40("kT_MEMOnlineCorruptPS2");
            sprintf1_v(mustrText, corruptFormat, loginText, buf);
        } else {
            formatFailedText();
        }
        firstOption = GetHashValue32("kT_MEMOVRetry");
        secondOption = GetHashValue32("kT_CMNContinue");
        cur = mustrText;
        break;
    case 1:
    case 4:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
        formatFailedText();
        firstOption = GetHashValue32("kT_MEMOVRetry");
        secondOption = GetHashValue32("kT_CMNContinue");
        cur = mustrText;
        break;
    case 0:
        if (IsMode_001B7E40(22)) {
            if (((cSharedLoginMan*)SharedLoginMan)->isCardMissing()) {
                sprintf1_v(mustrText, Loc_B7E40("kT_MEMOVNotDetectedPS2"), buf);
            } else {
                sprintf1_v(mustrText, Loc_B7E40("kT_MEMFEFormatFailed"), buf);
            }
            firstOption = GetHashValue32("kT_MEMOVRetry");
            secondOption = GetHashValue32("kT_CMNContinue");
            cur = mustrText;
        }
        break;
    }
    if (flag && mbCardError != 0) {
        sprintf1_v(mustrText, Loc_B7E40("kT_POPUPCMNCardRemoved"), buf);
        firstOption = GetHashValue32("kT_MEMOVRetry");
        secondOption = GetHashValue32("kT_CMNContinue");
        cur = mustrText;
    }
    int popupId = -1;
    if (secondOption == 0)
        popupId = 0;
    if (miState == 23) {
        secondOption = 0;
        firstOption = GetHashValue32("kT_CMNContinue");
    }
    showPopup(popupId, 0, firstOption, secondOption, 0, cur);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", formatNotDetectedText__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: usprintf/sprintf1 are varargs formatters; the unit declares fixed-arg views
extern "C" void usprintf_1B8238(char* buf, const char* fmt, ...) __asm__("usprintf");
extern "C" void sprintf1_1B8238(void* dst, const unsigned short* fmt, ...) __asm__("sprintf1");
static inline unsigned short* Loc_001B8238(char* key)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(key));
}

/**
 * Writes the "not detected" text for the current account memory-card step into mustrText.
 *
 * Steps 3 and 23: "kT_MEMFENotDetectedFile" (slot 1, "kT_POPUPCMNEABigLogin"); 9, 15 and 17: "kT_MEMFENotDetectedSize"
 * (slot 1, 17 KB); 28: "kT_MEMOVNotDetectedPS2". Other steps leave it unchanged.
 */
void cFEStateNetAccountMem::formatNotDetectedText()
{
    char buf[32];
    usprintf_1B8238(buf, "%d", 1);
    switch (miState) {
    case 3:
    case 23: {
        unsigned short* name = Loc_001B8238("kT_POPUPCMNEABigLogin");
        unsigned short* str = Loc_001B8238("kT_MEMFENotDetectedFile");
        sprintf1_1B8238(&mustrText[0], str, 1, name);
        break;
    }
    case 9:
    case 15:
    case 17: {
        unsigned short* str = Loc_001B8238("kT_MEMFENotDetectedSize");
        sprintf1_1B8238(&mustrText[0], str, 1, 17);
        break;
    }
    case 28: {
        unsigned short* str = Loc_001B8238("kT_MEMOVNotDetectedPS2");
        sprintf1_1B8238(&mustrText[0], str, buf);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", formatFailedText__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void usprintf_1B83C0(char* buf, const char* fmt, ...) __asm__("usprintf");
extern "C" void sprintf1_1B83C0(void* dst, const unsigned short* fmt, ...) __asm__("sprintf1");

static inline unsigned short* Loc_001B83C0(char* key)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(key));
}

// Formats the localized string for key into the dialog's text buffer (mustrText).
static inline void SetText_001B83C0(cFEStateNetAccountMem* self, char* key, char* buf)
{
    unsigned short* str = Loc_001B83C0(key);
    sprintf1_1B83C0(self->mustrText, str, buf);
}

/**
 * Writes the "failed" text for the current account memory-card step into mustrText.
 *
 * Step 3: "kT_MEMOVLoadFailedPS2NGC"; 9, 17 and 28: "kT_MEMOVSaveFailed"; 23: "kT_MEMOVDeleteFailedError"; 15:
 * "kT_MEMFEFormatFailed" (slot "1"). Other steps leave it unchanged.
 */
void cFEStateNetAccountMem::formatFailedText()
{
    char buf[32];
    usprintf_1B83C0(buf, "%d", 1);
    switch (miState) {
    case 3:
        SetText_001B83C0(this, "kT_MEMOVLoadFailedPS2NGC", buf);
        break;
    case 9:
    case 17:
    case 28:
        SetText_001B83C0(this, "kT_MEMOVSaveFailed", buf);
        break;
    case 23:
        SetText_001B83C0(this, "kT_MEMOVDeleteFailedError", buf);
        break;
    case 15:
        SetText_001B83C0(this, "kT_MEMFEFormatFailed", buf);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onPopupEvent__21cFEStateNetAccountMemP8cUIStateUi);
#ifdef SKIP_ASM
extern "C" int getErrorStep__21cFEStateNetAccountMemi(cFEStateNetAccountMem* self, int state);


/**
 * Handles the account popup's events per card state and tells the parent state the result when it closes.
 *
 * Results are reported to mpParentState's slot 17 on kONPOPUPDESTROY (closed); a result is itself a popup event (0xF
 * option 0, 0x10 option 1, 0x11 option 2). States 7/13/21/25 (card prompts): kONSCREENPOPUPOPTION0 goes to
 * cFEStateNetAccountMem::getErrorStep's follow-up step for the state when the card changed (cSharedLoginMan::isCardMissing; error 2) or mbCardError is set
 * (error 6), else to the popup's next state (+0x18) when nonzero; kONSCREENPOPUPOPTION1 / kONSCREENPOPUPPREV set
 * miResult 0x11 (in 7/13/25) or 0x10; kONPOPUPDESTROY reports miResult. State 3: OPTION0 restarts from miStartState
 * when miMiscData is set (else result 0x10), OPTION1 / PREV result 0xF. States 9/15/17/28: OPTION0 result 0x11,
 * OPTION1 / PREV result 0xF. State 23: OPTION0 restarts from step 0 when mbAccountMismatch is set, else result 0x10.
 * States 4/10/18/24/29 report 0xF on close. Every event also goes to the cFEStateNet handler
 * (cFEStateNet::onPopupEvent).
 *
 * @param w  the popup state that sent the event (On Tour pPopup); its miMiscData names the next state
 * @param msg  the popup event (On Tour Event; kONSCREENPOPUPOPTION0 + i option i, kONSCREENPOPUPPREV back,
 *             kONPOPUPDESTROY closed)
 */
void cFEStateNetAccountMem::onPopupEvent(cUIState* w, unsigned int msg)
{
    int result;
    switch (miState) {
    case 7:
    case 13:
    case 21:
    case 25:
        switch (msg) {
        case cUIState::kONSCREENPOPUPOPTION0:
            cFEStateNet::onPopupEvent(w, cUIState::kONSCREENPOPUPOPTION0);
            if (((cSharedLoginMan*)SharedLoginMan)->isCardMissing() != 0) {
                miError = 2;
                setStep(this->getErrorStep(miState));
            } else if (mbCardError != 0) {
                miError = 6;
                setStep(this->getErrorStep(miState));
            } else {
                int x = w->miMiscData;
                if (x != 0) {
                    setStep(x);
                }
            }
            break;
        case cUIState::kONSCREENPOPUPOPTION1:
        case cUIState::kONSCREENPOPUPPREV: {
            cFEStateNet::onPopupEvent(w, msg);
            int st = miState;
            if (st == 25 || st == 13 || st == 7) {
                miResult = cUIState::kONSCREENPOPUPOPTION2;
            } else {
                miResult = cUIState::kONSCREENPOPUPOPTION1;
            }
            break;
        }
        case cUIState::kONPOPUPDESTROY:
            cFEStateNet::onPopupEvent(w, cUIState::kONPOPUPDESTROY);
            mpParentState->onPopupEvent(this, miResult);
            break;
        default:
            cFEStateNet::onPopupEvent(w, msg);
            break;
        }
        break;
    case 3:
        switch (msg) {
        case cUIState::kONSCREENPOPUPOPTION0:
            cFEStateNet::onPopupEvent(w, cUIState::kONSCREENPOPUPOPTION0);
            if (miMiscData != 0) {
                miResult = 0;
                miError = 0;
                mbCardError = 0;
                setStep(miStartState);
            } else {
                miResult = cUIState::kONSCREENPOPUPOPTION1;
            }
            break;
        case cUIState::kONSCREENPOPUPOPTION1:
        case cUIState::kONSCREENPOPUPPREV:
            cFEStateNet::onPopupEvent(w, msg);
            miResult = cUIState::kONSCREENPOPUPOPTION0;
            break;
        case cUIState::kONPOPUPDESTROY:
            cFEStateNet::onPopupEvent(w, cUIState::kONPOPUPDESTROY);
            result = miResult;
            if (result != 0) {
                mpParentState->onPopupEvent(this, result);
            }
            break;
        default:
            cFEStateNet::onPopupEvent(w, msg);
            break;
        }
        break;
    case 9:
    case 15:
    case 17:
    case 28:
        switch (msg) {
        case cUIState::kONSCREENPOPUPOPTION0:
            cFEStateNet::onPopupEvent(w, cUIState::kONSCREENPOPUPOPTION0);
            miResult = cUIState::kONSCREENPOPUPOPTION2;
            break;
        case cUIState::kONSCREENPOPUPOPTION1:
        case cUIState::kONSCREENPOPUPPREV:
            cFEStateNet::onPopupEvent(w, msg);
            miResult = cUIState::kONSCREENPOPUPOPTION0;
            break;
        case cUIState::kONPOPUPDESTROY:
            cFEStateNet::onPopupEvent(w, cUIState::kONPOPUPDESTROY);
            result = miResult;
            if (result != 0) {
                mpParentState->onPopupEvent(this, result);
            }
            break;
        default:
            cFEStateNet::onPopupEvent(w, msg);
            break;
        }
        break;
    case 23:
        switch (msg) {
        case cUIState::kONSCREENPOPUPOPTION0:
            cFEStateNet::onPopupEvent(w, cUIState::kONSCREENPOPUPOPTION0);
            if (mbAccountMismatch == 0) {
                miResult = cUIState::kONSCREENPOPUPOPTION1;
            } else {
                miResult = 0;
                miError = 0;
                mbCardError = 0;
                mbAccountMismatch = 0;
                miStartState = 0;
                setStep(0);
            }
            break;
        case cUIState::kONPOPUPDESTROY:
            cFEStateNet::onPopupEvent(w, cUIState::kONPOPUPDESTROY);
            result = miResult;
            if (result != 0) {
                mpParentState->onPopupEvent(this, result);
            }
            break;
        default:
            cFEStateNet::onPopupEvent(w, msg);
            break;
        }
        break;
    case 4:
    case 10:
    case 18:
    case 24:
    case 29:
        if (msg == cUIState::kONPOPUPDESTROY) {
            cFEStateNet::onPopupEvent(w, cUIState::kONPOPUPDESTROY);
            mpParentState->onPopupEvent(this, cUIState::kONSCREENPOPUPOPTION0);
        } else {
            cFEStateNet::onPopupEvent(w, msg);
        }
        break;
    default:
        cFEStateNet::onPopupEvent(w, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", handleEvent__21cFEStateNetAccountMemiPv);
#ifdef SKIP_ASM
/**
 * Passes an event on to the account memory-card popup's parent state instead of handling it.
 *
 * Calls handleEvent (vtable slot 24) on mpParentState, the state that pushed the popup (cFEStateLogin,
 * cFEStateNetConfig, cFEStateCreateStep1 ...), with both arguments unchanged, the same body as
 * cScreenPopup::handleEvent; the cFEStateNet handler cFEStateNet::handleEvent never runs for the popup.
 *
 * @param msg  event message (On Tour: msg)
 * @param pParam  event parameter (On Tour: pParam)
 * @return the parent state's handleEvent result
 */
int cFEStateNetAccountMem::handleEvent(int msg, void* pParam)
{
    // mpParentState is the state that pushed this popup: every creator (cFEStateLogin, cFEStateCreateStep1, ...)
    // is a cFEStateNet and passes this.
    return static_cast<cFEStateNet*>(mpParentState)->handleEvent(msg, pParam);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", getErrorStep__21cFEStateNetAccountMemi);
#ifdef SKIP_ASM
/**
 * Returns the error step for a question step of the account memory-card popup.
 *
 * Used by cFEStateNetAccountMem::onPopupEvent when Yes is chosen but the card is gone or reported an error: 7
 * (overwrite) -> 9, 13 (format) -> 15, 21 (delete) -> 23, 25 (damaged data) and anything else -> 28.
 *
 * @param id  the question step (miState)
 * @return the step to go to
 */
int cFEStateNetAccountMem::getErrorStep(int id)
{
    switch (id) {
    case 25:
        return 28;
    case 13:
        return 15;
    case 21:
        return 23;
    case 7:
        return 9;
    }
    return 28;
}
#endif
