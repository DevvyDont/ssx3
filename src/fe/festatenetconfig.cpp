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
#include "util/string16.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
#endif

static inline unsigned short* getText(char* name)
{
    cFELocale* locale = SSXApp->FELocale;
    return locale->getStringByHash(GetHashValue32(name));
}

static inline int isNamed(int id, char* name)
{
    return id == GetHashValue32(name);
}

static inline bool isLoginState(int state)
{
    return SharedLoginMan->mState == state;
}

//100%
INCLUDE_ASM("fe/festatenetconfig", __17cFEStateNetConfigP9cUIEngine);
#ifdef SKIP_ASM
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
    miState = kState_Idle;
    mpustrAuthError[0] = 0;
    mpustrAuthError[1] = 0;
    mpustrAuthError[2] = 0;
    mNeedsLobby = 0;
    mHashName = kFESTATE_NETCONFIG;
    cMemCard* card = cMemCard::CreateInstance();
    memCard = card;
    card->Init();
    miWaitFrames = -1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", _$_17cFEStateNetConfig);
#ifdef SKIP_ASM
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
    if (memCard != 0) {
        cMemCard::DeleteInstance(memCard);
        memCard = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onCreateScreen__17cFEStateNetConfig);
#ifdef SKIP_ASM
void cFEStateNetConfig::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("200net_config"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    if (cGameComm_mGameComm != 0) {
        cGameComm::destroy();
    }
    rescanConfigs(0);
    cAudioInterface::bxAudio()->StopSong();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onDestroyScreen__17cFEStateNetConfig);
#ifdef SKIP_ASM
void cFEStateNetConfig::onDestroyScreen()
{
    cUIState::onDestroyScreen();
    cAudioInterface::bxAudio()->PlayCharSelSong();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", startConnect__17cFEStateNetConfig);
#ifdef SKIP_ASM
void cFEStateNetConfig::startConnect()
{
    miState = kState_ConnectRequested;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onUpdate__17cFEStateNetConfig);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).

void cFEStateNetConfig::onUpdate()
{
    if (memCard != 0) {
        memCard->Update();
    }
    switch (miState) {
    case kState_LoadRequested:
        miState = kState_SelectCard;
        break;
    case kState_SelectCard:
        if (memCard->IsBusy() == 0) {
            static_cast<cPS2MemCard*>(memCard)->selectDevice(cardDevice);
            miState = kState_CheckCard;
        }
        break;
    case kState_CheckCard:
        if (memCard->IsBusy() == 0) {
            checkCardSlot();
        }
        break;
    case kState_LoadConfigs:
        checkCardAndLoadConfigs();
        break;
    case kState_LoadDone:
        if (miWaitFrames-- < 0) {
            if (memCard->IsAvailable1() == 0) {
                showConfigLists(-1);
                showCardErrorPopup(kNetPopup_CardCorrupt, 0x18, cardDevice);
            } else {
                cUIStateStack_popToState(&mpEngine->mStateStack);
            }
            miState = kState_Idle;
            break;
        }
        // fall through: the card is still being watched
    case kState_Idle:
        if (memCard->IsBusy() == 0) {
            memCard->CheckDevice(cardDevice);
        }
        break;
    case kState_ConnectRequested:
        miState = kState_ConnectSelectCard;
        break;
    case kState_ConnectSelectCard:
        if (memCard->IsBusy() == 0) {
            static_cast<cPS2MemCard*>(memCard)->selectDevice(cardDevice);
            miState = kState_ConnectCheckCard;
        }
        break;
    case kState_ConnectCheckCard:
        if (memCard->IsBusy() == 0) {
            connectWithSelectedConfig();
        }
        break;
    }
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", checkCardAndLoadConfigs__17cFEStateNetConfig);
#ifdef SKIP_ASM
void cFEStateNetConfig::checkCardAndLoadConfigs()
{
    int cardAvailable = memCard->IsAvailable1();
    if (memCard->IsFormatted() == 0) {
        miState = kState_Idle;
        showConfigLists(-1);
        showCardErrorPopup(kNetPopup_NoConfig, 20, -1);
    } else if (cardAvailable != 0) {
        loadConfigs();
    } else {
        miState = kState_Idle;
        showConfigLists(-1);
        showCardErrorPopup(kNetPopup_NoConfig, 2, -1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", checkCardSlot__17cFEStateNetConfig);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
// Tries the second card slot when the first has no usable card, then reports the last result.
void cFEStateNetConfig::checkCardSlot()
{
    int device;
    int result;
    if (memCard->IsAvailable1() == 0) {
        device = cardDevice;
        if (device == 0) {
            cardDevice = 1;
            showCheckingCardPopup(2);
            miState = kState_SelectCard;
        } else {
            result = miResult;
            miState = kState_Idle;
            if (result != 1) {
                cardDevice = (device + 1) % 2;
                reportLoadResult(result);
            } else {
                showConfigLists(-1);
                showCardErrorPopup(kNetPopup_NoConfig, kCardError_NotDetected, -1);
            }
        }
    } else {
        if (memCard->IsFormatted() == 0) {
            device = cardDevice;
            if (device == 0) {
                miResult = kResult_Unformatted;
                cardDevice = 1;
                showCheckingCardPopup(2);
                miState = kState_SelectCard;
            } else {
                result = miResult;
                miState = kState_Idle;
                if (result != 1) {
                    cardDevice = (device + 1) % 2;
                    reportLoadResult(result);
                } else {
                    showCardErrorPopup(kNetPopup_CardUnformatted, kCardError_Unformatted, 1);
                }
                showConfigLists(-1);
            }
        } else {
            miState = kState_LoadConfigs;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", connectWithSelectedConfig__17cFEStateNetConfig);
#ifdef SKIP_ASM
void cFEStateNetConfig::connectWithSelectedConfig()
{
    if (memCard->IsAvailable1() == 0) {
        miState = kState_Idle;
        showConfigLists(-1);
        unsigned short* message = mustrPopupText;
        cScreenPopup* popup = createPopup();
        unsigned short* fileName = getText("kT_POPUPCMNYourNetwork");
        sprintf1(message, getText("kT_MEMFENotDetectedFile"), cardDevice + 1, fileName);
        popup->info.mtMessage.pustr = message;
        popup->info.mtMessage.eType = ePopupStringType_Unicode;
        popup->info.meType = ePopupType_1Option;
        popup->info.setPopupOptionNames2(0, GetHashValue32("kT_CMNContinue"));
        popup->info.mbReceivePrev = 0;
        popup->info.miMiscData = kNetPopup_NoConfigOnConnect;
        showPopup(popup);
    } else {
        cScreenPopup* popup = createPopup();
        popup->info.meType = ePopupType_1Option;
        cPopupInfo* info = &popup->info;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP200ConnectingISP"));
        popup->info.miMiscData = kNetPopup_Connecting;
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNCancel"));
        showPopup(popup);
        lobbyman_getConnMan()->connect(miSelectedSetting);
        miState = kState_Idle;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", showCheckingCardPopup__17cFEStateNetConfigi);
#ifdef SKIP_ASM
void cFEStateNetConfig::showCheckingCardPopup(int cardSlot)
{
    unsigned short slot[16];
    unsigned short* message = mustrPopupText;
    usprintf(slot, "%d", cardSlot);
    cFELocale* locale = SSXApp->FELocale;
    sprintf1(message, locale->getStringByHash(GetHashValue32("kT_MEMFECheckingCardPS2")), slot);
    cScreenPopup* popup = createPopup();
    popup->info.meType = ePopupType_NoButton;
    popup->info.mtMessage.pustr = message;
    popup->info.mtMessage.eType = ePopupStringType_Unicode;
    popup->info.mbPassUpdate = 1;
    popup->info.miMiscData = kNetPopup_CheckingCard;
    popup->info.mbReceivePrev = 0;
    popup->info.miDefaultOption = 0;
    showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", showCardErrorPopup__17cFEStateNetConfigiii);
#ifdef SKIP_ASM
// Retry looks for the card again; the other option goes on without settings.
void cFEStateNetConfig::showCardErrorPopup(int popupId, int cardError, int cardSlot)
{
    unsigned short slot[16];
    int isCancel = 0;
    cScreenPopup* popup = createPopup();
    cPopupInfo* info = &popup->info;
    switch (cardError) {
    case kCardError_NotDetected:
        if (cardSlot == -1) {
            unsigned short* message = mustrPopupText;
            cardSlot = 1;                   // (also the message's type)
            unsigned short* fileName = getText("kT_POPUPCMNYourNetwork");
            sprintf1(message, getText("kT_MEMFENotDetectedFile"), cardSlot, fileName);
            popup->info.mtMessage.pustr = message;
            popup->info.mtMessage.eType = cardSlot;
        } else {
            unsigned short* message = mustrPopupText;
            unsigned short* fileName = getText("kT_POPUPCMNYourNetwork");
            sprintf1(message, getText("kT_MEMFENotDetectedFile"), cardSlot + 1, fileName);
            popup->info.mtMessage.pustr = message;
            popup->info.mtMessage.eType = ePopupStringType_Unicode;
            isCancel = 1;
        }
        break;
    case kCardError_Unformatted: {
        usprintf(slot, "%d", cardSlot + 1);
        unsigned short* message = mustrPopupText;
        sprintf1(message, getText("kT_MEMOVNotFormattedPS2"), slot);
        popup->info.mtMessage.pustr = message;
        popup->info.mtMessage.eType = ePopupStringType_Unicode;
        break;
    }
    case kCardError_Corrupt: {
        usprintf(slot, "%d", cardSlot + 1);
        unsigned short* message = mustrPopupText;
        unsigned short* fileName = getText("kT_POPUPCMNYourNetwork");
        sprintf1(message, getText("kT_MEMFECorruptPS2"), fileName, slot);
        popup->info.mtMessage.pustr = message;
        popup->info.mtMessage.eType = ePopupStringType_Unicode;
        break;
    }
    case kCardError_OtherConsole:
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP200DifferentPS2"));
        break;
    }
    info->meType = ePopupType_2Option;
    info->setPopupOptionNames2(0, GetHashValue32("kT_MEMOVRetry"));
    if (isCancel == 0) {
        info->setPopupOptionNames2(1, GetHashValue32("kT_CMNContinue"));
    } else {
        info->setPopupOptionNames2(1, GetHashValue32("kT_BTNCancel"));
    }
    info->miMiscData = popupId;
    info->mbReceivePrev = 0;
    showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onNoConfigPopupEvent__17cFEStateNetConfigP8cUIStatei);
#ifdef SKIP_ASM
void cFEStateNetConfig::onNoConfigPopupEvent(cUIState* popup, int event)
{
    if (event == kONSCREENPOPUPOPTION0 || event == kONSCREENPOPUPPREV) {
        cFEStateNet::onPopupEvent(popup, event);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onCardErrorPopupEvent__17cFEStateNetConfigP8cUIStateUi);
#ifdef SKIP_ASM
void cFEStateNetConfig::onCardErrorPopupEvent(cUIState* popup, unsigned int event)
{
    switch (event) {
    case kONSCREENPOPUPOPTION0:
        cardDevice = 0;
        miResult = 1;
        showCheckingCardPopup(1);
        miState = kState_LoadRequested;
        break;
    case kONSCREENPOPUPOPTION1:
    case kONSCREENPOPUPPREV:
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
// Lists the settings of the current card ("1: name" when there are several), or goes on to the second card.
void cFEStateNetConfig::loadConfigs()
{
    char number[64];
    unsigned short name[64];
    unsigned short line[64];
    tRect size;
    t3Vector scale;
    tRect listSize;
    cCommSystem_netConnQuery(cCommSystem_mCommSystem, cardDeviceNames[cardDevice]);
    miNumSettings = cCommSystem_mNumNetConn;
    if (miNumSettings > kMaxSettings) {
        miNumSettings = kMaxSettings;
    }
    if (miNumSettings <= 0) {
        if (cardDevice == 0) {
            cardDevice = 1;
            showCheckingCardPopup(2);
            miState = kState_LoadRequested;
            miResult = miNumSettings;
            return;
        }
        if (miNumSettings != 0) {
            if (miResult == 0) {
                cardDevice = 0;
                miState = kState_LoadDone;
                miWaitFrames = 15;
                return;
            }
            reportLoadResult(miNumSettings);
            miState = kState_Idle;
            return;
        }
    } else {
        mpScreen->getObjectByHashName(GetHashValue32("LBSettings"))->getSize((t3Vector*)&listSize);
        scale = *(&mpLBSettings->mScale);
        if (miNumSettings > kMaxSettings) {
            miNumSettings = kMaxSettings;
        }
        for (int i = 0; i < miNumSettings; i++) {
            char* setting = cCommSystem::mNetConns[i].mName;
            float width;
            int length;
            if (miNumSettings >= 2) {
                length = sprintf(number, "%d: ", i + 1);
                width = listSize.X - ((cFont*)mpLBSettings->getFont())->textExtent(number, &size, 1, scale.x, scale.y);
            } else {
                width = listSize.X;
                length = 0;
                number[0] = 0;
            }
            char* device = cCommSystem::mNetConns[i].mDevice;
            _Utf8DecodeStringToUCS2(name, 0x40, setting);
            UIAsciiToUnicode(line, number);
            ((cFont*)mpLBSettings->getFont())->textSmartLimit1(scale.x, width, name, line + length, 0x40 - length);
            mpLBSettings->addEntryByUnicodeString(line, i + 20);
            if (strcmp(ethernetDeviceName, device) == 0) {
                mpLBAdapters->addEntryByAsciiString(device, i + 30);
            } else {
                mpLBAdapters->addEntryByAsciiString(device, i + 30);
            }
        }
        showConfigLists(miNumSettings);
    }
    miState = kState_LoadDone;
    miWaitFrames = 15;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", reportLoadResult__17cFEStateNetConfigi);
#ifdef SKIP_ASM
void cFEStateNetConfig::reportLoadResult(int result)
{
    switch (result) {
    case 0:
        cUIStateStack_popToState(&mpEngine->mStateStack);
        break;
    case -21 ... -16:                       // (g++'s case ranges)
    case -14 ... -1:
        showCardErrorPopup(kNetPopup_CardCorrupt, kCardError_Corrupt, cardDevice);
        break;
    case -15:
        showCardErrorPopup(kNetPopup_CardUnformatted, kCardError_OtherConsole, -1);
        break;
    case kResult_Unformatted:
        showCardErrorPopup(kNetPopup_CardUnformatted, kCardError_Unformatted, 0);
        break;
    }
    showConfigLists(-1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", showConfigLists__17cFEStateNetConfigi);
#ifdef SKIP_ASM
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
void cFEStateNetConfig::rescanConfigs(int)
{
    mpMenuConfig->setSelectedByIndex(0);
    cardDevice = 0;
    miResult = 1;
    mpLBAdapters->deleteAllEntries();
    mpLBSettings->deleteAllEntries();
    showCheckingCardPopup(1);
    miState = kState_LoadRequested;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onWidgetCreate__17cFEStateNetConfigP8cUIThing);
#ifdef SKIP_ASM
void cFEStateNetConfig::onWidgetCreate(cUIThing* item)
{
    if (isNamed(item->mHashName, "TextCreateConfig")) {
        item->mMiscData = 1;
        item->setVisible(1);
        item->setEnabled(true);
    } else if (isNamed(item->mHashName, "TextTitle")) {
        item->mMiscData = -1;
        item->setVisible(1);
        item->setEnabled(false);
    } else if (isNamed(item->mHashName, "TextSettings")) {
        item->mMiscData = -1;
        item->setVisible(0);
        item->setEnabled(false);
    } else if (isNamed(item->mHashName, "TextInstructions")) {
        item->mMiscData = -1;
        item->setVisible(1);
        item->setEnabled(false);
    } else if (isNamed(item->mHashName, "LBSettings")) {
        item->mMiscData = 100;
        cUIListBox* list = (cUIListBox*)item;
        mpLBSettings = list;
        list->setUseStaticColour(true);
    } else if (isNamed(item->mHashName, "configrectangle1")) {
        mpConfigRectangle = item;
    } else if (isNamed(item->mHashName, "NoConfiguration")) {
        mpNoConfiguration = item;
    } else if (isNamed(item->mHashName, "LBAdapters")) {
        item->mMiscData = 101;
        cUIListBox* list = (cUIListBox*)item;
        mpLBAdapters = list;
        list->setUseStaticColour(true);
    } else if (isNamed(item->mHashName, "MenuConfig")) {
        mpMenuConfig = (cUIMenu*)item;
        item->mMiscData = -1;
        item->mAttr.mWrap = true;
    } else if (isNamed(item->mHashName, "PairSettings")) {
        mpPairSettings = item;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", fillHelpPopup__17cFEStateNetConfigP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
void cFEStateNetConfig::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(5);
    popup->muiScreenName = GetHashValue32("kT_HELP200NetworkConfig");
    popup->setDescription(0, GetHashValue32("kT_HELP200NetworkConfigMessage"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), kHelpObject_UpDown);
    popup->setOption(1, GetHashValue32("kT_HELPCmnToggleHighlight"), kHelpObject_LeftRight);
    popup->setOption(2, GetHashValue32("kT_HELPCmnSelectHighlight"), kHelpObject_Cross);
    popup->setOption(3, GetHashValue32("kT_HELP200Refresh"), kHelpObject_Circle);
    popup->setOption(4, GetHashValue32("kT_HELPCmnPrevious"), kHelpObject_Triangle);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onConnectingPopupEvent__17cFEStateNetConfigP8cUIStateUi);
#ifdef SKIP_ASM
void cFEStateNetConfig::onConnectingPopupEvent(cUIState* popup, unsigned int kind)
{
    switch (kind) {
    case kONSCREENPOPUPOPTION0:
    case kONSCREENPOPUPPREV: {
        cUIThing* pairSettings = mpPairSettings;
        mbCancelled = 1;
        pairSettings->setStatic(0);
        BuddyMan::getBuddyMan()->disconnect();
        LobbyMan_mLobbyMan->disconnect();
        lobbyman_getConnMan()->disconnect(0);
        cFEStateNet::onPopupEvent(popup, kind);
        break;
    }
    case kONPOPUPDESTROY:
        if (mbCancelled == 0) {
            cFEStateAuthDNAS* authPopup = new ("NetConfigAuthPopup", 0, 0) cFEStateAuthDNAS(mpEngine, this);
            authPopup->miMiscData = kNetPopup_AuthDNAS;
            mpScreen->mpState->mpEngine->mStateStack.pushPopup(authPopup);
        }
        mbCancelled = 0;
        cFEStateNet::onPopupEvent(popup, kONPOPUPDESTROY);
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
void cFEStateNetConfig::onDNASErrorPopupEvent(cUIState* popup, int event)
{
    if (event == kONSCREENPOPUPOPTION0 || event == kONSCREENPOPUPPREV) {
        BuddyMan::getBuddyMan()->disconnect();
        LobbyMan_mLobbyMan->disconnect();
        lobbyman_getConnMan()->disconnect(0);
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
void cFEStateNetConfig::onDNASAuthPopupEvent(cUIState* popup, unsigned int kind)
{
    switch (kind) {
    case kONSCREENPOPUPOPTION0:
        cFEStateNet::onPopupEvent(popup, kONSCREENPOPUPOPTION0);
        mbAuthFailed = 0;
        break;
    case kONSCREENPOPUPOPTION1:
        mbAuthFailed = 1;
        cFEStateNet::onPopupEvent(popup, kONSCREENPOPUPOPTION1);
        break;
    case kONSCREENPOPUPPREV:
        BuddyMan::getBuddyMan()->disconnect();
        LobbyMan_mLobbyMan->disconnect();
        lobbyman_getConnMan()->disconnect(0);
        mbCancelled = 1;
        mpPairSettings->setStatic(0);
        cFEStateNet::onPopupEvent(popup, kONSCREENPOPUPPREV);
        break;
    case kONPOPUPDESTROY:
        cFEStateNet::onPopupEvent(popup, kONPOPUPDESTROY);
        if (mbAuthFailed != 0) {
            cUIState* nextPopup = new ("cFEStateAuthDNASError", 0, 0)
                cFEStateAuthDNASError(mpEngine, this, mpustrAuthError[1], mpustrAuthError[2], mpustrAuthError[0]);
            nextPopup->miMiscData = kNetPopup_AuthDNASError;
            mpScreen->mpState->mpEngine->mStateStack.pushPopup(nextPopup);
        } else if (mbCancelled == 0) {
            cUIState* nextPopup = new ("cFEStateNetAccountMem", 0, 0) cFEStateNetAccountMem(mpEngine, this, 0, 0, 0);
            nextPopup->miMiscData = kNetPopup_SaveAccount;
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
// Found by peak3project (github.com/peak3project/ssx3).

void cFEStateNetConfig::onAccountMemPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case kONPOPUPCREATE:
        mbPushLogin = 0;
        cFEStateNet::onPopupEvent(popup, event);
        break;
    case kONSCREENPOPUPOPTION0:
        cFEStateNet::onPopupEvent(popup, event);
        mbPushLogin = 1;
        break;
    case kONSCREENPOPUPOPTION1: case kONSCREENPOPUPPREV: {
        cFEStateNet::onPopupEvent(popup, event);
        BuddyMan::getBuddyMan()->disconnect();
        LobbyMan_mLobbyMan->disconnect();
        lobbyman_getConnMan()->disconnect(0);
        cUIThing* obj = mpPairSettings;
        obj->setStatic(0);
        break;
    }
    case kONPOPUPDESTROY:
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
void cFEStateNetConfig::onCreateConfigPopupEvent(cUIState* popup, unsigned int kind)
{
    switch (kind) {
    case kONSCREENPOPUPOPTION0: {
        cFEStateNet::onPopupEvent(popup, kONSCREENPOPUPOPTION0);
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
    case kONSCREENPOPUPOPTION1:
    case kONSCREENPOPUPPREV:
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
void cFEStateNetConfig::onConnectionWarningPopupEvent(cUIState* popup, int event)
{
    if (event == kONPOPUPDESTROY) {
        cFEStateNet::onPopupEvent(popup, event);
        mpPairSettings->setStatic(0);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onPopupEvent__17cFEStateNetConfigP8cUIStateUi);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
void cFEStateNetConfig::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case kNetPopup_ConnectionWarning:
        onConnectionWarningPopupEvent(pPopup, Event);
        break;
    case kNetPopup_Connecting:
        onConnectingPopupEvent(pPopup, Event);
        break;
    case kNetPopup_AuthDNASError:
        onDNASErrorPopupEvent(pPopup, Event);
        break;
    case kNetPopup_AuthDNAS:
        onDNASAuthPopupEvent(pPopup, Event);
        break;
    case kNetPopup_SaveAccount:
        onAccountMemPopupEvent(pPopup, Event);
        break;
    case kNetPopup_NoConfig: case kNetPopup_CardUnformatted: case kNetPopup_CardCorrupt:
        onCardErrorPopupEvent(pPopup, Event);
        break;
    case kNetPopup_NoConfigOnConnect:
        onNoConfigPopupEvent(pPopup, Event);
        break;
    case kNetPopup_CreateConfig:
        onCreateConfigPopupEvent(pPopup, Event);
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
int cFEStateNetConfig::onNetEvent(int eventType, void* eventData)
{
    online_NetErrorEvent* event = (online_NetErrorEvent*)eventData;
    switch (eventType) {
    case kNetEvent_NetConnected:
        if (mAttrState & 6) {
            mpEngine->mStateStack.pop(1);
        }
        break;
    case kNetEvent_ConnectionMsg:
    case kNetEvent_NetError: {
        int error = event->mError;
        if (error != 0) {
            unsigned short* defaultText;
            switch (error) {
            case kNetErr_dev:
            case kNetErr_ath:
            case kNetErr_cfg:
            case kNetErr_ini:
            case kNetErr_dif:
            case kNetErr_ton:
                defaultText = getText("kT_POPUP200WarningCommProblem");
                break;
            default:
                defaultText = getText("kT_POPUP200WarningProblemISP");
                break;
            }
            if (mpustrPopupText != 0) {
                cMemMan_free(mpustrPopupText);
                mpustrPopupText = 0;
            }
            unsigned short* errorText = getNetErrorText(event);
            if (errorText != 0) {
                mpustrPopupText = new ("disconnected_from_serverErrorString", 0x100, 0)
                        unsigned short[USTR_length(errorText) + 1];
                USTR_copy(mpustrPopupText, errorText);
            } else {
                mpustrPopupText = new ("disconnected_from_serverErrorString", 0x100, 0)
                        unsigned short[USTR_length(defaultText) + 1];
                strcpy1(mpustrPopupText, defaultText);
            }
            int one = 1;
            cScreenPopup* popup = createPopup();
            popup->info.meType = one;
            cPopupInfo* info = &popup->info;
            info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
            popup->info.mtMessage.pustr = mpustrPopupText;
            popup->info.miMiscData = kNetPopup_ConnectionWarning;
            popup->info.mtMessage.eType = one;
            showPopup(popup);
        }
        break;
    }
    default:
        return cFEStateNet::onNetEvent(eventType, eventData);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onWidgetPair__17cFEStateNetConfigP7cUIPairUi);
#ifdef SKIP_ASM
int cFEStateNetConfig::onWidgetPair(cUIPair*, unsigned int)
{
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onWidgetListBox__17cFEStateNetConfigP10cUIListBoxUi);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
int cFEStateNetConfig::onWidgetListBox(cUIListBox* pListBox, unsigned int key)
{
    int reply = cUIMenu::kREPLY_DEFAULT;
    if (key < 2) {
        if (miNumSettings > 1) {
            reply = cUIMenu::kREPLY_DEFAULT;
        } else {
            return 0;
        }
    }
    return reply;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onWidgetEvent__17cFEStateNetConfigP8cUIThingUi);
#ifdef SKIP_ASM
void cFEStateNetConfig::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    cUIThing* widget = pWidget;
    if (widget == 0) {
        return;
    }
    switch (msg) {
    case kONNEXT: {
        int item = widget->mMiscData;
        switch (item) {
        case kItemConnect:
            mpPairSettings->setStatic(1);
            startConnect();
            break;
        case kItemCreateConfig: {
            cScreenPopup* popup = createPopup();
            popup->info.meType = ePopupType_2Option;
            cPopupInfo* info = &popup->info;
            info->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
            info->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
            popup->info.mtMessage.setID(GetHashValue32("kT_POPUP200CreateEdit"));
            popup->info.miMiscData = kNetPopup_CreateConfig;
            popup->info.miDefaultOption = 1;
            showPopup(popup);
            break;
        }
        }
        break;
    }
    case kONCHANGE:
        if (isNamed(widget->mHashName, "LBSettings")) {
            miSelectedSetting = ((cUIListBox*)widget)->mCurrentEntry;
            mpLBAdapters->setCurrentEntryByIndex((unsigned char)miSelectedSetting);
        }
        break;
    case kONMISC:
        rescanConfigs(0);
        break;
    case kONPREV:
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
cFEStateAuthDNAS::cFEStateAuthDNAS(cUIEngine* pEngine, cFEStateNet* pParentState) : cFEStateNet(pEngine, pParentState)
{
    unk_6F4 = 2;
    unk_6F8 = 30;
    mHashName = kFESTATE_AUTHENTICATION;
    mpAuth = 0;
    mpTextAuth = 0;
    miState = 0;
    mpustrText = 0;
    cFELocale* locale = SSXApp->FELocale;
    int length = USTR_length(locale->getStringByHash(GetHashValue32("kT_205Authenticating")));
    if (mpustrText != 0) {
        cMemMan_free(mpustrText);
        mpustrText = 0;
    }
    mpustrText = new ("cFEStateAuthDNAS", 0x100, 0) unsigned short[length + 5];
    mNeedsLobby = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", _$_16cFEStateAuthDNAS);
#ifdef SKIP_ASM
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

void cFEStateAuthDNAS::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("205AuthenticatingDNAS"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
        cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("dnasGroup"));
        if (widget != 0) {
            widget->setVisible(0);
        }
    }
    mpAuth = (DNASMan*)DNASMan_DNASMan(cMemMan_alloc(2640, "cFEStateAuthDNASCreate", 0x100, 0));
    miState = kState_Loading;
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
void cFEStateAuthDNAS::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    if (isNamed(text->mHashName, "TextCancel")) {
        mpTextCancel = text;
        text->setVisible(0);
    } else if (isNamed(text->mHashName, "TextAuth")) {
        mpTextAuth = text;
        mpTextAuth->setUnicodeStringByID(GetHashValue32("kT_ovrcmnloading"));
    } else if (isNamed(text->mHashName, "XButton")) {
        mpXButton = (cUIThing*)text;
        text->setVisible(0);
    } else if (isNamed(text->mHashName, "submitrect")) {
        mpSubmitRect = (cUIThing*)text;
        text->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onInputBegin__16cFEStateAuthDNASP8cUIInput);
#ifdef SKIP_ASM
bool cFEStateAuthDNAS::onInputBegin(cUIInput* input)
{
    if (miState == kState_Checking) {
        if (input->isNext() || input->isPrevious()) {
            mpAuth->CancelRequest = 1;
            miState = kState_Cancelling;
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", handleEvent__16cFEStateAuthDNASiPv);
#ifdef SKIP_ASM
int cFEStateAuthDNAS::handleEvent(int msg, void* pParam)
{
    // mpParentState is the cFEStateNet given to the constructor (cFEStateNetConfig::onConnectingPopupEvent pushes it).
    return static_cast<cFEStateNet*>(mpParentState)->handleEvent(msg, pParam);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onWidgetEvent__16cFEStateAuthDNASP8cUIThingUi);
#ifdef SKIP_ASM
void cFEStateAuthDNAS::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    if (msg != kONKEYBOARDEND) {
        cFEStateNet::onWidgetEvent(pWidget, msg);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onUpdate__16cFEStateAuthDNAS);
#ifdef SKIP_ASM
static inline int isLoaded(DNASMan* auth)
{
    return auth->State >= DNASMan::kDNAS_Loaded;
}
static inline int isDone(DNASMan* auth)
{
    return auth->State == DNASMan::kDNAS_Done;
}

void cFEStateAuthDNAS::onUpdate()
{
    switch (miState) {
    case kState_Loading:
        if (isLoaded(mpAuth)) {
            mpTextCancel->setVisible(1);
            mpXButton->setVisible(1);
            mpSubmitRect->setVisible(1);
            mpTextAuth->setVisible(1);
            mpTextAuth->setUnicodeStringByID(GetHashValue32("kT_205Authenticating"));
            cUIThing* group = mpScreen->getObjectByHashName(GetHashValue32("dnasGroup"));
            if (group != 0) {
                group->setVisible(1);
            }
            miState = kState_Checking;
            mpAuth->startCheck();
        }
        break;
    case kState_Checking:
        if (isDone(mpAuth)) {
            miState = kState_Done;
        }
        break;
    case kState_Done: {
        DNASMan* auth = mpAuth;
        if (auth->AuthError != 0) {
            // The parent keeps the texts and shows them (cFEStateNetConfig::onDNASAuthPopupEvent).
            cFEStateNetConfig* config = (cFEStateNetConfig*)mpParentState;
            unsigned short* text1 = auth->ErrorText1;
            unsigned short* text2 = auth->ErrorText2;
            unsigned short* text3 = auth->ErrorText3;
            if (config->mpustrAuthError[0] != 0) {
                cMemMan_free(config->mpustrAuthError[0]);
                config->mpustrAuthError[0] = 0;
            }
            config->mpustrAuthError[0] = new ("cFEStateAuthDNAS", 0x100, 0) unsigned short[USTR_length(text1) + 1];
            if (config->mpustrAuthError[1] != 0) {
                cMemMan_free(config->mpustrAuthError[1]);
                config->mpustrAuthError[1] = 0;
            }
            config->mpustrAuthError[1] = new ("cFEStateAuthDNAS", 0x100, 0) unsigned short[USTR_length(text2) + 1];
            if (config->mpustrAuthError[2] != 0) {
                cMemMan_free(config->mpustrAuthError[2]);
                config->mpustrAuthError[2] = 0;
            }
            config->mpustrAuthError[2] = new ("cFEStateAuthDNAS", 0x100, 0) unsigned short[USTR_length(text3) + 1];
            USTR_copy(config->mpustrAuthError[0], text1);
            USTR_copy(config->mpustrAuthError[1], text2);
            USTR_copy(config->mpustrAuthError[2], text3);
            mpParentState->onPopupEvent(this, kONSCREENPOPUPOPTION1);
        } else {
            mpParentState->onPopupEvent(this, kONSCREENPOPUPOPTION0);
        }
        break;
    }
    case kState_Cancelling:
        if (isDone(mpAuth)) {
            mpParentState->onPopupEvent(this, kONSCREENPOPUPPREV);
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
int cFEStateAuthDNAS::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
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
INCLUDE_ASM("fe/festatenetconfig", __21cFEStateAuthDNASErrorP9cUIEngineP11cFEStateNetPUsN23);
#ifdef SKIP_ASM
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
cFEStateAuthDNASError::~cFEStateAuthDNASError()
{
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onCreateScreen__21cFEStateAuthDNASError);
#ifdef SKIP_ASM
void cFEStateAuthDNASError::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("207DNASerror"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen = (cUIScreen*)screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onWidgetCreate__21cFEStateAuthDNASErrorP8cUIThing);
#ifdef SKIP_ASM
void cFEStateAuthDNASError::onWidgetCreate(cUIThing* obj)
{
    if (isNamed(obj->mHashName, "Footer")) {
        mpFooter = (cUIText*)obj;
    } else if (isNamed(obj->mHashName, "Body")) {
        mpBody = (cUIText*)obj;
    } else if (isNamed(obj->mHashName, "Title")) {
        mpTitle = (cUIText*)obj;
    } else if (isNamed(obj->mHashName, "dnasGroup")) {
        obj->setVisible(1);
    } else if (isNamed(obj->mHashName, "MenuDNAS")) {
        ((cUIMenu*)obj)->mAttrMenu.mDisableDirSound = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onGainTransition__21cFEStateAuthDNASErrorb);
#ifdef SKIP_ASM
static inline void playLabel(cUIState* state, char* label)
{
    int frame = state->mpScreen->getFrameByLabel(GetHashValue32(label));
    if (frame != cUIScreen::kNoFrame) {
        state->mpScreen->playFrame(frame, 1);
    }
}

bool cFEStateAuthDNASError::onGainTransition(bool on)
{
    if (on) {
        if (strlen1(mpustrFooter) == 0) {
            playLabel(this, "short");
            mpFooter->setVisible(0);
        } else {
            playLabel(this, "full");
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
        playLabel(this, "Animation Start");
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", handleEvent__21cFEStateAuthDNASErroriPv);
#ifdef SKIP_ASM
int cFEStateAuthDNASError::handleEvent(int msg, void* pParam)
{
    // mpParentState is the cFEStateNet given to the constructor (cFEStateNetConfig::onDNASAuthPopupEvent pushes it).
    return static_cast<cFEStateNet*>(mpParentState)->handleEvent(msg, pParam);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onWidgetEvent__21cFEStateAuthDNASErrorP8cUIThingUi);
#ifdef SKIP_ASM
void cFEStateAuthDNASError::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    switch (msg) {
    case kONNEXT:
    case kONPREV:
        mpParentState->onPopupEvent(this, 0xF);
        break;
    case kONOPTION:
    case kONMISC:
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
int cFEStateAuthDNASError::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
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
INCLUDE_ASM("fe/festatenetconfig", __21cFEStateNetAccountMemP9cUIEngineP8cUIStateiPCcT4);
#ifdef SKIP_ASM
static inline void copyAccount(char* userName, char* password, const char* srcName, const char* srcPassword)
{
    if (srcName) {
        strcpy(userName, srcName);
    }
    if (srcPassword) {
        strcpy(password, srcPassword);
    }
}

cFEStateNetAccountMem::cFEStateNetAccountMem(cUIEngine* pEngine, cUIState* owner, int mode, const char* name,
        const char* password) : cFEBlankPopup(pEngine, owner)
{
    char* ownName = mszUserName;
    char* ownPassword = mszPassword;
    mszUserName[0] = 0;
    mszPassword[0] = 0;
    miError = 0;
    mbCardError = 0;
    mbCardBusy = 0;
    mbAccountMismatch = 0;
    copyAccount(ownName, ownPassword, name, password);
    switch (mode) {
    case kMode_Load:
        setStep(kStep_Load);
        miStartState = kStep_Load;
        break;
    case kMode_Save:
        setStep(kStep_Save);
        miStartState = kStep_Save;
        break;
    case kMode_Create:
        setStep(kStep_Create);
        miStartState = kStep_Create;
        break;
    case kMode_Delete:
        copyAccount(ownName, ownPassword, AccountData.strAccountName, AccountData.strAccountPassword);
        setStep(kStep_Delete);
        miStartState = kStep_Delete;
        break;
    }
    cSharedLoginMan::createInstance();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", _$_21cFEStateNetAccountMem);
#ifdef SKIP_ASM
cFEStateNetAccountMem::~cFEStateNetAccountMem()
{
    cSharedLoginMan::destroyInstance();
}
#endif

//99.29%
INCLUDE_ASM("fe/festatenetconfig", onCreateScreen__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
void cFEStateNetAccountMem::onCreateScreen()
{
    cFEBlankPopup::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", clearAccount__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
void cFEStateNetAccountMem::clearAccount()
{
    int zero = 0;
    mszUserName[0] = (signed char)zero;     // (a plain 0 compiles differently)
    mszPassword[0] = (signed char)zero;
    copyToAccountData();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", setStep__21cFEStateNetAccountMemi);
#ifdef SKIP_ASM
void cFEStateNetAccountMem::setStep(int step)
{
    unsigned short slot[16];
    miState = step;
    unsigned short* fileName = getText("kT_POPUPCMNEABigLogin");
    usprintf(slot, "%d", 1);
    switch ((unsigned int)step) {
    case kStep_LoadCheckCard: {
        unsigned short* message = mustrText;
        SharedLoginMan->clearCardChanged();
        SharedLoginMan->requestReadAccount();
        sprintf1(message, getText("kT_MEMFECheckingCardPS2"), slot);
        showPopup(0, 0, 0, 0, 0, message);
        break;
    }
    case kStep_SaveCheckCard: {
        unsigned short* message = mustrText;
        SharedLoginMan->clearCardChanged();
        SharedLoginMan->requestReadAccount();
        sprintf1(message, getText("kT_MEMFECheckingCardPS2"), slot);
        showPopup(0, 0, 0, 0, 0, message);
        break;
    }
    case kStep_AskOverwrite: {
        unsigned short* message = mustrText;
        mbCardError = 0;
        mbCardBusy = 0;
        SharedLoginMan->clearCardChanged();
        sprintf1(message, getText("kT_MEMOVOverWriteFile"), fileName);
        int yesId = GetHashValue32("kT_CMNYes");
        int noId = GetHashValue32("kT_CMNNo");
        showPopup(kStep_Saving, 1, yesId, noId, 0, message);
        break;
    }
    case kStep_Saving: {
        copyToAccountData();
        mbCardBusy = 1;
        if (mbCardError != 0) {
            setStep(kStep_SaveError);
            break;
        }
        unsigned short* message = mustrText;
        SharedLoginMan->requestSaveAccount();
        sprintf1(message, getText("kT_MEMOVSaveSavingPS2NGC"), slot);
        showPopup(0, 0, 0, 0, 0, message);
        break;
    }
    case kStep_CreateCheckCard: {
        unsigned short* message = mustrText;
        SharedLoginMan->clearCardChanged();
        SharedLoginMan->requestReadAccount();
        sprintf1(message, getText("kT_MEMFECheckingCardPS2"), slot);
        showPopup(0, 0, 0, 0, 0, message);
        break;
    }
    case kStep_AskFormat: {
        unsigned short* message = mustrText;
        mbCardBusy = 0;
        mbCardError = 0;
        SharedLoginMan->clearCardChanged();
        sprintf1(message, getText("kT_MEMFormatCardPS2"), slot);
        int yesId = GetHashValue32("kT_CMNYes");
        int noId = GetHashValue32("kT_CMNNo");
        showPopup(kStep_Formatting, 1, yesId, noId, 0, message);
        break;
    }
    case kStep_Formatting: {
        mbCardBusy = 1;
        unsigned short* message = mustrText;
        SharedLoginMan->requestFormat();
        sprintf1(message, getText("kT_MEMFormattingPS2"), slot);
        showPopup(0, 0, 0, 0, 0, message);
        break;
    }
    case kStep_Creating: {
        mbCardBusy = 0;
        if (SharedLoginMan->getCardFreeSpace() < kAccountBlocks) {
            miError  = kError_NoSpace;
            setStep(kStep_CreateError);
            break;
        }
        mbCardBusy = 1;
        unsigned short* message = mustrText;
        copyToAccountData();
        SharedLoginMan->requestCreateAccount();
        sprintf1(message, getText("kT_MEMOVSaveSavingPS2NGC"), slot);
        showPopup(0, 0, 0, 0, 0, message);
        break;
    }
    case kStep_Load:
    case kStep_Save:
    case kStep_Create:
    case kStep_Delete:
        mbCardError = 0;
        // fall through
    case kStep_LoadReading:
        mbCardBusy = 0;
        break;
    case kStep_DeleteCheckCard: {
        unsigned short* message = mustrText;
        SharedLoginMan->clearCardChanged();
        SharedLoginMan->requestReadAccount();
        sprintf1(message, getText("kT_MEMFECheckingCardPS2"), slot);
        showPopup(0, 0, 0, 0, 0, message);
        break;
    }
    case kStep_AskDelete: {
        unsigned short* message = mustrText;
        mbCardBusy = 0;
        mbCardError = 0;
        SharedLoginMan->clearCardChanged();
        strcpy1(message, getText("kT_POPUPTITLEDeleteAccount"));
        int yesId = GetHashValue32("kT_CMNYes");
        int noId = GetHashValue32("kT_CMNNo");
        showPopup(kStep_Deleting, 1, yesId, noId, 0, message);
        break;
    }
    case kStep_Deleting: {
        mbCardBusy = 1;
        if (mbCardError != 0) {
            setStep(kStep_DeleteError);
            break;
        }
        unsigned short* message = mustrText;
        SharedLoginMan->requestDeleteAccount();
        strcpy1(message, getText("kT_MEMDeletingPS2"));
        showPopup(0, 0, 0, 0, 0, message);
        break;
    }
    case kStep_DeleteError:
        copyToAccountData();
        // fall through
    case kStep_LoadError:
    case kStep_SaveError:
    case kStep_FormatError:
    case kStep_CreateError:
        showErrorPopup(miError );
        break;
    case kStep_AskReplaceDamaged: {
        unsigned short* message = mustrText;
        mbCardBusy = 0;
        mbCardError = 0;
        SharedLoginMan->clearCardChanged();
        sprintf1(message, getText("kT_MEMOVDamagedDataPS2"), slot);
        int yesId = GetHashValue32("kT_CMNYes");
        int noId = GetHashValue32("kT_CMNNo");
        showPopup(kStep_DeletingDamaged, 1, yesId, noId, 0, message);
        break;
    }
    case kStep_DeletingDamaged: {
        mbCardBusy = 1;
        if (mbCardError != 0) {
            setStep(kStep_RecreateError);
            break;
        }
        unsigned short* message = mustrText;
        SharedLoginMan->requestDeleteAccount();
        sprintf1(message, getText("kT_MEMOVSaveSavingPS2NGC"), slot);
        showPopup(0, 0, 0, 0, 0, message);
        break;
    }
    case kStep_Recreating: {
        mbCardBusy = 1;
        unsigned short* message = mustrText;
        copyToAccountData();
        SharedLoginMan->requestCreateAccount();
        sprintf1(message, getText("kT_MEMOVSaveSavingPS2NGC"), slot);
        showPopup(0, 0, 0, 0, 0, message);
        break;
    }
    case kStep_LoadDone:
    case kStep_SaveDone:
    case kStep_CreateDone:
    case kStep_DeleteDone:
    case kStep_RecreateDone:
        mpEngine->mStateStack.pop(1);
        break;
    case kStep_RecreateError:
        showErrorPopup(miError );
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", showPopup__21cFEStateNetAccountMemiiiiPCUsT5);
#ifdef SKIP_ASM
void cFEStateNetAccountMem::showPopup(int popupId, int defaultOption, int firstButton, int secondButton,
        const unsigned short* titleText, const unsigned short* bodyText)
{
    cScreenPopup* popup = createPopup();
    cPopupInfo* info = &popup->info;
    if (firstButton != 0) {
        if (secondButton != 0) {
            popup->info.meType = ePopupType_2Option;
            info->setPopupOptionNames2(0, firstButton);
            info->setPopupOptionNames2(1, secondButton);
            popup->info.miDefaultOption = defaultOption;
        } else {
            popup->info.meType = ePopupType_1Option;
            info->setPopupOptionNames2(0, firstButton);
            popup->info.miDefaultOption = 0;
        }
    } else {
        popup->info.meType = ePopupType_NoButton;
        popup->info.mbReceivePrev = 0;
        popup->info.miDefaultOption = 0;
    }
    if (titleText != 0) {
        info->mtTitle.pustr = titleText;
        info->mtTitle.eType = ePopupStringType_Unicode;
    }
    if (bodyText != 0) {
        info->mtMessage.pustr = bodyText;
        info->mtMessage.eType = ePopupStringType_Unicode;
    }
    info->miMiscData = popupId;
    info->mbReceivePrev = 0;
    info->mbPassUpdate = 1;
    cFEStateNet::showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", copyToAccountData__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
void cFEStateNetAccountMem::copyToAccountData()
{
    sharedlogin_setAccountName(mszUserName);
    sharedlogin_setAccountPassword(mszPassword);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateCheckCardStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
void cFEStateNetAccountMem::updateCheckCardStep()
{
    setStep(kStep_LoadReading);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateLoadReadStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
void cFEStateNetAccountMem::updateLoadReadStep()
{
    if (isLoginState(cSharedLoginMan::kLogin_ReadDone)) {
        setStep(kStep_LoadDone);
    } else if (isLoginState(cSharedLoginMan::kLogin_ReadFailed)) {
        if (miError == kError_NoAccount) {
            setStep(kStep_LoadDone);
        } else {
            setStep(kStep_LoadError);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateSaveReadStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
void cFEStateNetAccountMem::updateSaveReadStep()
{
    if (isLoginState(cSharedLoginMan::kLogin_ReadDone)) {
        setStep(kStep_AskOverwrite);
    } else if (isLoginState(cSharedLoginMan::kLogin_ReadFailed)) {
        if (miError == kError_NoCard && SharedLoginMan->isCardUnformatted() != 0) {
            setStep(kStep_AskFormat);
        } else if (miError == kError_NoAccount) {
            setStep(kStep_Creating);
        } else if (miError == kError_Corrupt) {
            setStep(kStep_AskReplaceDamaged);
        } else if (miError == kError_Damaged) {
            setStep(kStep_AskReplaceDamaged);
        } else {
            setStep(kStep_SaveError);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateSaveStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
void cFEStateNetAccountMem::updateSaveStep()
{
    if (isLoginState(cSharedLoginMan::kLogin_SaveDone)) {
        setStep(kStep_SaveDone);
    } else if (isLoginState(cSharedLoginMan::kLogin_SaveFailed)) {
        setStep(kStep_SaveError);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateMode2ReadStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
void cFEStateNetAccountMem::updateMode2ReadStep()
{
    if (isLoginState(cSharedLoginMan::kLogin_ReadDone)) {
        setStep(kStep_AskOverwrite);
    } else if (isLoginState(cSharedLoginMan::kLogin_ReadFailed)) {
        if (miError == kError_NoCard && SharedLoginMan->isCardUnformatted() != 0) {
            setStep(kStep_AskFormat);
        } else if (miError == kError_NoAccount) {
            setStep(kStep_Creating);
        } else if (miError == kError_Corrupt) {
            setStep(kStep_AskReplaceDamaged);
        } else if (miError == kError_Damaged) {
            setStep(kStep_AskReplaceDamaged);
        } else {
            setStep(kStep_CreateError);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateFormatStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
void cFEStateNetAccountMem::updateFormatStep()
{
    if (isLoginState(cSharedLoginMan::kLogin_FormatDone)) {
        setStep(kStep_Creating);
    } else if (isLoginState(cSharedLoginMan::kLogin_FormatFailed)) {
        setStep(kStep_FormatError);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateCreateSaveStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
void cFEStateNetAccountMem::updateCreateSaveStep()
{
    if (isLoginState(cSharedLoginMan::kLogin_CreateDone)) {
        setStep(kStep_CreateDone);
    } else if (isLoginState(cSharedLoginMan::kLogin_CreateFailed)) {
        setStep(kStep_CreateError);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateDeleteReadStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
void cFEStateNetAccountMem::updateDeleteReadStep()
{
    if (isLoginState(cSharedLoginMan::kLogin_ReadDone)) {
        if (strcmp(AccountData.strAccountName, mszUserName) != 0
            || strcmp(AccountData.strAccountPassword, mszPassword) != 0) {
            miError = kError_WrongAccount;
            mbAccountMismatch = 1;
            mbCardError = 1;
            setStep(kStep_DeleteError);
        } else {
            setStep(kStep_AskDelete);
        }
    } else if (isLoginState(cSharedLoginMan::kLogin_ReadFailed)) {
        int error = miError;
        if (error == kError_NoAccount) {
            mbAccountMismatch = 1;
            mbCardError = 1;
            miError = kError_WrongAccount;
            setStep(kStep_DeleteError);
        } else if (error == kError_Corrupt) {
            setStep(kStep_AskDelete);
        } else if (error == kError_Damaged) {
            setStep(kStep_AskDelete);
        } else if (error == kError_NoCard) {
            if (SharedLoginMan->isCardUnformatted() != 0) {
                mbAccountMismatch = 1;
                miError = kError_WrongAccount;
            }
            setStep(kStep_DeleteError);
            goto other;                     // retail sets the step twice here
        } else {
        other:
            setStep(kStep_DeleteError);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateDeleteStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
void cFEStateNetAccountMem::updateDeleteStep()
{
    if (isLoginState(cSharedLoginMan::kLogin_DeleteDone)) {
        clearAccount();
        setStep(kStep_DeleteDone);
    } else if (isLoginState(cSharedLoginMan::kLogin_DeleteFailed)) {
        setStep(kStep_DeleteError);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateRemoveDamagedStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
void cFEStateNetAccountMem::updateRemoveDamagedStep()
{
    if (isLoginState(cSharedLoginMan::kLogin_DeleteDone)) {
        setStep(kStep_Recreating);
    } else if (isLoginState(cSharedLoginMan::kLogin_DeleteFailed)) {
        setStep(kStep_RecreateError);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", updateRecreateSaveStep__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
void cFEStateNetAccountMem::updateRecreateSaveStep()
{
    if (isLoginState(cSharedLoginMan::kLogin_CreateDone)) {
        setStep(kStep_RecreateDone);
    } else if (isLoginState(cSharedLoginMan::kLogin_CreateFailed)) {
        setStep(kStep_RecreateError);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onUpdate__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
void cFEStateNetAccountMem::onUpdate()
{
    cSharedLoginMan_update(SharedLoginMan);
    cSharedLoginMan* login = SharedLoginMan;
    miError = login->mError;
    if (login->hasCardChanged() != 0) {
        mbCardError = 1;
        if (miError == kError_None) {
            miError = kError_NoCard;
        }
    }
    switch (miState) {
    case kStep_Load:
        setStep(kStep_LoadCheckCard);
        break;
    case kStep_LoadCheckCard:
        updateCheckCardStep();
        break;
    case kStep_LoadReading:
        updateLoadReadStep();
        break;
    case kStep_Save:
        setStep(kStep_SaveCheckCard);
        break;
    case kStep_SaveCheckCard:
        updateSaveReadStep();
        break;
    case kStep_Saving:
        updateSaveStep();
        break;
    case kStep_Create:
        setStep(kStep_CreateCheckCard);
        break;
    case kStep_CreateCheckCard:
        updateMode2ReadStep();
        break;
    case kStep_Formatting:
        updateFormatStep();
        break;
    case kStep_Creating:
        updateCreateSaveStep();
        break;
    case kStep_Delete:
        setStep(kStep_DeleteCheckCard);
        break;
    case kStep_DeleteCheckCard:
        updateDeleteReadStep();
        break;
    case kStep_Deleting:
        updateDeleteStep();
        break;
    case kStep_AskOverwrite:
    case kStep_AskFormat:
    case kStep_AskDelete:
    case kStep_AskReplaceDamaged:
        SharedLoginMan->recheckCard();
        break;
    case kStep_DeletingDamaged:
        updateRemoveDamagedStep();
        break;
    case kStep_Recreating:
        updateRecreateSaveStep();
        break;
    case kStep_RecreateError:
    case kStep_RecreateDone:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", showErrorPopup__21cFEStateNetAccountMemUi);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).

void cFEStateNetAccountMem::showErrorPopup(unsigned int error)
{
    unsigned short slot[16];
    unsigned short* message = 0;
    int secondOption = 0;
    int checkRemoved = 1;
    int firstOption = GetHashValue32("kT_BTNOK");
    usprintf(slot, "%d", 1);
    switch (error) {
    case kError_NoCard:
        if (mbCardBusy == 0) {
            if (SharedLoginMan->isCardUnformatted()) {
                sprintf1(mustrText, getText("kT_MEMOVNotFormattedPS2"), slot);
            } else {
                formatNotDetectedText();
            }
        } else {
            formatFailedText();
        }
        checkRemoved = 0;
        firstOption = GetHashValue32("kT_MEMOVRetry");
        secondOption = GetHashValue32("kT_CMNContinue");
        message = mustrText;
        break;
    case kError_NoSpace:
        sprintf1(mustrText, getText("kT_MEMOnlineTooBigPS2"), slot, kAccountBlocks);
        checkRemoved = 0;
        firstOption = GetHashValue32("kT_MEMOVRetry");
        secondOption = GetHashValue32("kT_CMNContinue");
        message = mustrText;
        break;
    case kError_Corrupt:
        if (miState == kStep_LoadError) {
            checkRemoved = 0;
            unsigned short* loginText = getText("kT_POPUPCMNEABigLogin");
            unsigned short* corruptFormat = getText("kT_MEMOnlineCorruptPS2");
            sprintf1(mustrText, corruptFormat, loginText, slot);
        } else {
            formatFailedText();
        }
        firstOption = GetHashValue32("kT_MEMOVRetry");
        secondOption = GetHashValue32("kT_CMNContinue");
        message = mustrText;
        break;
    case kError_NoAccount:
    case 4:
    case kError_Damaged:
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
        message = mustrText;
        break;
    case kError_None:
        if (isLoginState(cSharedLoginMan::kLogin_FormatFailed)) {
            if (SharedLoginMan->isCardMissing()) {
                sprintf1(mustrText, getText("kT_MEMOVNotDetectedPS2"), slot);
            } else {
                sprintf1(mustrText, getText("kT_MEMFEFormatFailed"), slot);
            }
            firstOption = GetHashValue32("kT_MEMOVRetry");
            secondOption = GetHashValue32("kT_CMNContinue");
            message = mustrText;
        }
        break;
    }
    if (checkRemoved && mbCardError != 0) {
        sprintf1(mustrText, getText("kT_POPUPCMNCardRemoved"), slot);
        firstOption = GetHashValue32("kT_MEMOVRetry");
        secondOption = GetHashValue32("kT_CMNContinue");
        message = mustrText;
    }
    int popupId = -1;
    if (secondOption == 0) {
        popupId = 0;
    }
    if (miState == kStep_DeleteError) {
        secondOption = 0;
        firstOption = GetHashValue32("kT_CMNContinue");
    }
    showPopup(popupId, 0, firstOption, secondOption, 0, message);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", formatNotDetectedText__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
// The card was not detected: what the player loses depends on the step.
void cFEStateNetAccountMem::formatNotDetectedText()
{
    unsigned short slot[16];
    usprintf(slot, "%d", 1);
    switch (miState) {
    case kStep_LoadError:
    case kStep_DeleteError: {
        unsigned short* fileName = getText("kT_POPUPCMNEABigLogin");
        unsigned short* format = getText("kT_MEMFENotDetectedFile");
        sprintf1(mustrText, format, 1, fileName);
        break;
    }
    case kStep_SaveError:
    case kStep_FormatError:
    case kStep_CreateError: {
        unsigned short* format = getText("kT_MEMFENotDetectedSize");
        sprintf1(mustrText, format, 1, kAccountBlocks);
        break;
    }
    case kStep_RecreateError: {
        unsigned short* format = getText("kT_MEMOVNotDetectedPS2");
        sprintf1(mustrText, format, slot);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", formatFailedText__21cFEStateNetAccountMem);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
static inline void setSlotText(cFEStateNetAccountMem* self, char* key, unsigned short* slot)
{
    unsigned short* format = getText(key);
    sprintf1(self->mustrText, format, slot);
}

void cFEStateNetAccountMem::formatFailedText()
{
    unsigned short slot[16];
    usprintf(slot, "%d", 1);
    switch (miState) {
    case kStep_LoadError:
        setSlotText(this, "kT_MEMOVLoadFailedPS2NGC", slot);
        break;
    case kStep_SaveError:
    case kStep_CreateError:
    case kStep_RecreateError:
        setSlotText(this, "kT_MEMOVSaveFailed", slot);
        break;
    case kStep_DeleteError:
        setSlotText(this, "kT_MEMOVDeleteFailedError", slot);
        break;
    case kStep_FormatError:
        setSlotText(this, "kT_MEMFEFormatFailed", slot);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", onPopupEvent__21cFEStateNetAccountMemP8cUIStateUi);
#ifdef SKIP_ASM
void cFEStateNetAccountMem::onPopupEvent(cUIState* pPopup, unsigned int msg)
{
    int result;
    switch (miState) {
    case kStep_AskOverwrite:
    case kStep_AskFormat:
    case kStep_AskDelete:
    case kStep_AskReplaceDamaged:
        switch (msg) {
        case kONSCREENPOPUPOPTION0:
            cFEStateNet::onPopupEvent(pPopup, kONSCREENPOPUPOPTION0);
            if (SharedLoginMan->isCardMissing() != 0) {
                miError = kError_NoCard;
                setStep(getErrorStep(miState));
            } else if (mbCardError != 0) {
                miError = kError_Damaged;
                setStep(getErrorStep(miState));
            } else {
                int nextStep = pPopup->miMiscData;
                if (nextStep != 0) {
                    setStep(nextStep);
                }
            }
            break;
        case kONSCREENPOPUPOPTION1:
        case kONSCREENPOPUPPREV: {
            cFEStateNet::onPopupEvent(pPopup, msg);
            int step = miState;
            if (step == kStep_AskReplaceDamaged || step == kStep_AskFormat || step == kStep_AskOverwrite) {
                miResult = kONSCREENPOPUPOPTION2;
            } else {
                miResult = kONSCREENPOPUPOPTION1;
            }
            break;
        }
        case kONPOPUPDESTROY:
            cFEStateNet::onPopupEvent(pPopup, kONPOPUPDESTROY);
            mpParentState->onPopupEvent(this, miResult);
            break;
        default:
            cFEStateNet::onPopupEvent(pPopup, msg);
            break;
        }
        break;
    case kStep_LoadError:
        switch (msg) {
        case kONSCREENPOPUPOPTION0:
            cFEStateNet::onPopupEvent(pPopup, kONSCREENPOPUPOPTION0);
            if (miMiscData != 0) {
                miResult = 0;
                miError = kError_None;
                mbCardError = 0;
                setStep(miStartState);
            } else {
                miResult = kONSCREENPOPUPOPTION1;
            }
            break;
        case kONSCREENPOPUPOPTION1:
        case kONSCREENPOPUPPREV:
            cFEStateNet::onPopupEvent(pPopup, msg);
            miResult = kONSCREENPOPUPOPTION0;
            break;
        case kONPOPUPDESTROY:
            cFEStateNet::onPopupEvent(pPopup, kONPOPUPDESTROY);
            result = miResult;
            if (result != 0) {
                mpParentState->onPopupEvent(this, result);
            }
            break;
        default:
            cFEStateNet::onPopupEvent(pPopup, msg);
            break;
        }
        break;
    case kStep_SaveError:
    case kStep_FormatError:
    case kStep_CreateError:
    case kStep_RecreateError:
        switch (msg) {
        case kONSCREENPOPUPOPTION0:
            cFEStateNet::onPopupEvent(pPopup, kONSCREENPOPUPOPTION0);
            miResult = kONSCREENPOPUPOPTION2;
            break;
        case kONSCREENPOPUPOPTION1:
        case kONSCREENPOPUPPREV:
            cFEStateNet::onPopupEvent(pPopup, msg);
            miResult = kONSCREENPOPUPOPTION0;
            break;
        case kONPOPUPDESTROY:
            cFEStateNet::onPopupEvent(pPopup, kONPOPUPDESTROY);
            result = miResult;
            if (result != 0) {
                mpParentState->onPopupEvent(this, result);
            }
            break;
        default:
            cFEStateNet::onPopupEvent(pPopup, msg);
            break;
        }
        break;
    case kStep_DeleteError:
        switch (msg) {
        case kONSCREENPOPUPOPTION0:
            cFEStateNet::onPopupEvent(pPopup, kONSCREENPOPUPOPTION0);
            if (mbAccountMismatch == 0) {
                miResult = kONSCREENPOPUPOPTION1;
            } else {
                miResult = 0;
                miError = kError_None;
                mbCardError = 0;
                mbAccountMismatch = 0;
                miStartState = kStep_Load;
                setStep(kStep_Load);
            }
            break;
        case kONPOPUPDESTROY:
            cFEStateNet::onPopupEvent(pPopup, kONPOPUPDESTROY);
            result = miResult;
            if (result != 0) {
                mpParentState->onPopupEvent(this, result);
            }
            break;
        default:
            cFEStateNet::onPopupEvent(pPopup, msg);
            break;
        }
        break;
    case kStep_LoadDone:
    case kStep_SaveDone:
    case kStep_CreateDone:
    case kStep_DeleteDone:
    case kStep_RecreateDone:
        if (msg == kONPOPUPDESTROY) {
            cFEStateNet::onPopupEvent(pPopup, kONPOPUPDESTROY);
            mpParentState->onPopupEvent(this, kONSCREENPOPUPOPTION0);
        } else {
            cFEStateNet::onPopupEvent(pPopup, msg);
        }
        break;
    default:
        cFEStateNet::onPopupEvent(pPopup, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetconfig", handleEvent__21cFEStateNetAccountMemiPv);
#ifdef SKIP_ASM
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
int cFEStateNetAccountMem::getErrorStep(int id)
{
    switch (id) {
    case kStep_AskReplaceDamaged:
        return 28;
    case kStep_AskFormat:
        return 15;
    case kStep_AskDelete:
        return 23;
    case kStep_AskOverwrite:
        return 9;
    }
    return 28;
}
#endif
