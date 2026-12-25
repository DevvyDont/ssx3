#include "common.h"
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
#include "bx/appman.h"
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
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "fe/festatenetnews.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festatenetssxworld.h"
#include "util/bxmemcard.h"
#include "be/beintmission.h"
#include "be/beintstat.h"
#include "online/connman.h"
#include "bx/bxutil.h"
#include "bx/memory.h"
#include "fe/festatecharselect.h"
#include "fe/festaterewards.h"
#include "fe/messagecenter.h"
#include "libc.h"
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" int addEntryByStringID__10cUIListBoxUiPv(void* box, int id, int a2);
struct cUIScreen;
#endif

//100%
INCLUDE_ASM("fe/festatenetcreateroompopup", __26cFEStateNetCreateRoomPopupP9cUIEngineP11cFEStateNet);
#ifdef SKIP_ASM
// PORT: cFEStateNet::cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the create-room popup state.
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet) with the engine and parent, stores the vtable, starts mszRoomName,
 * mszChannelName and mszPassword as the empty string (cBXString_EmptyString) and sets mHashName 0x47.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 * @param pParentState  the parent state, the lobby (On Tour pParentState)
 */
cFEStateNetCreateRoomPopup::cFEStateNetCreateRoomPopup(cUIEngine* pEngine, cFEStateNet* pParentState)
    : cFEStateNet(pEngine, pParentState)
{
    mHashName = 71;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreateroompopup", onCreateScreen__26cFEStateNetCreateRoomPopup);
#ifdef SKIP_ASM
/**
 * Creates and plays the "232CreateRoomPopup" screen.
 */
void cFEStateNetCreateRoomPopup::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("232CreateRoomPopup"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen = (cUIScreen*)screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreateroompopup", onUpdate__26cFEStateNetCreateRoomPopup);
#ifdef SKIP_ASM
/**
 * Updates the create-room popup: just the cFEStateNet update (cFEStateNet::onUpdate).
 */
void cFEStateNetCreateRoomPopup::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreateroompopup", onWidgetCreate__26cFEStateNetCreateRoomPopupP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Sets up the create-room widgets as the screen creates them.
 *
 * "LBChannelName" gets the channel entries Beginner (id 2), Advanced (1), Elite (0) and Voice (3), mszChannelName
 * starts as "Beginner" and the box is kept in mpLBChannelName. "EnterRoomName" and "EnterPassword" start empty and
 * become mpTextRoomName / mpTextPassword. Ids: "PairChannelName" 0, "PairRoomName" 1, "PairPassword" 2, "TextDone" 3.
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateNetCreateRoomPopup::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    int id = text->mHashName;
    if (id == GetHashValue32("LBChannelName")) {
        addEntryByStringID__10cUIListBoxUiPv(text, GetHashValue32("kT_POPUP232Beginner"), 2);
        addEntryByStringID__10cUIListBoxUiPv(text, GetHashValue32("kT_POPUP232Advanced"), 1);
        addEntryByStringID__10cUIListBoxUiPv(text, GetHashValue32("kT_POPUP232Elite"), 0);
        addEntryByStringID__10cUIListBoxUiPv(text, GetHashValue32("kT_POPUP232Voice"), 3);
        cBXString_operatorE1(&mszChannelName, cFEStateLobbyMenu::beginnerChannelName);
        mpLBChannelName = static_cast<cUIListBox*>(pWidget);
    } else if (id == GetHashValue32("EnterRoomName")) {
        text->setAsciiString("");
        mpTextRoomName = text;
    } else if (id == GetHashValue32("EnterPassword")) {
        text->setAsciiString("");
        mpTextPassword = text;
    } else if (id == GetHashValue32("PairChannelName")) {
        text->mMiscData = 0;
    } else if (id == GetHashValue32("PairRoomName")) {
        text->mMiscData = 1;
    } else if (id == GetHashValue32("PairPassword")) {
        text->mMiscData = 2;
    } else if (id == GetHashValue32("TextDone")) {
        text->mMiscData = 3;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreateroompopup", onWidgetPair__26cFEStateNetCreateRoomPopupP7cUIPairUi);
#ifdef SKIP_ASM
/**
 * Pair-widget events on the create-room popup: none are handled.
 *
 * @return always 0x101
 */
int cFEStateNetCreateRoomPopup::onWidgetPair(cUIPair*, unsigned int)
{
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreateroompopup", onWidgetEvent__26cFEStateNetCreateRoomPopupP8cUIThingUi);
#ifdef SKIP_ASM
extern "C" bool checkRoomName__26cFEStateNetCreateRoomPopup(cFEStateNetCreateRoomPopup* self);

/**
 * Handles the create-room widgets: name and password entry, channel choice, done and back.
 *
 * kONNEXT by id: 1 opens the keyboard on the room name ("kT_POPUP231NewRoom", keyboard id 1, 8 characters), 2 on the
 * password ("kT_POPUP231AddPassword", id 2, 8 characters), 3 (done) tells the parent 0xF (slot 17) once cFEStateNetCreateRoomPopup::checkRoomName
 * accepts the form. kONPREV tells the parent kONSCREENPOPUPPREV. kONCHANGE on mpLBChannelName sets mszChannelName from
 * the entry id: 0 "Elite", 1 "Advanced", 2 "Beginner", 3 "Intermediate" (the entry labelled Voice). kONKEYBOARDEND
 * (keyboard done) stores the typed text in mszRoomName or mszPassword by the keyboard's id and shows it, then falls
 * through to the cFEStateNet handler like the other events.
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateNetCreateRoomPopup::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    cUIThing* obj = pWidget;
    switch (msg) {
    case cUIState::kONNEXT:
        switch (obj->mMiscData) {
        case 1:
            this->openKeyboardWithLabelID(mpTextRoomName, GetHashValue32("kT_POPUP231NewRoom"),
                    mszRoomName.Str, 0, 1, 8);
            mpKeyboard->setIncludeKey(53, 0, eKeyStateType_Both);
            break;
        case 2:
            this->openKeyboardWithLabelID(mpTextPassword, GetHashValue32("kT_POPUP231AddPassword"),
                    mszPassword.Str, 0, 2, 8);
            mpKeyboard->setIncludeKey(53, 0, eKeyStateType_Both);
            break;
        case 3:
            if (this->checkRoomName()) {
                mpParentState->onPopupEvent(this, 0xF);
            }
            break;
        }
        break;
    case cUIState::kONPREV:
        mpParentState->onPopupEvent(this, 20);
        break;
    case cUIState::kONCHANGE:
        if (obj == mpLBChannelName) {
            switch (((cUIListBox*)obj)->getCurrentEntryData()) {
            case 0:
                cBXString_operatorE1(&mszChannelName, cFEStateLobbyMenu::eliteChannelName);
                break;
            case 1:
                cBXString_operatorE1(&mszChannelName, cFEStateLobbyMenu::advancedChannelName);
                break;
            case 2:
                cBXString_operatorE1(&mszChannelName, cFEStateLobbyMenu::beginnerChannelName);
                break;
            case 3:
                cBXString_operatorE1(&mszChannelName, cFEStateLobbyMenu::intermediateChannelName);
                break;
            }
        }
        break;
    case cUIState::kONKEYBOARDEND: {
        cKeyboardPopup* keyboard = mpKeyboard;
        switch (keyboard->miMiscData) {
        case 1:
            cBXString_operatorE1(&mszRoomName, keyboard->mszEditString);
            mpTextRoomName->setAsciiString(mszRoomName.Str);
            break;
        case 2:
            cBXString_operatorE1(&mszPassword, keyboard->mszEditString);
            mpTextPassword->setAsciiString(mszPassword.Str);
            break;
        }
    }
    default:
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreateroompopup", checkRoomName__26cFEStateNetCreateRoomPopup);
#ifdef SKIP_ASM
/**
 * Checks that the create-room popup has a room name, showing an error popup when it is empty.
 *
 * An empty mszRoomName shows "kT_POPUP231UniqueRoom" with one "kT_BTNOK" option, miLayerOffset 3 and miMiscData 0x847.
 *
 * @return true when a name was entered, false after showing the popup
 */
bool cFEStateNetCreateRoomPopup::checkRoomName()
{
    if (strlen(mszRoomName.Str) == 0) {
        int three = 3;
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP231UniqueRoom");
        popup->info.mtMessage.eType = three;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miLayerOffset = three;
        popup->info.miMiscData = 2119;
        this->showPopup(popup);
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreateroompopup", onNetEvent__26cFEStateNetCreateRoomPopupiPv);
#ifdef SKIP_ASM
/**
 * Forwards a net event to the parent state: its handleEvent (slot 24) with both arguments.
 *
 * cFEStateNetCreateRoomPopup's vtable slot 31, so the lobby menu that owns the popup handles its net events.
 *
 * @param netEvent  the net event id
 * @param eventData  the event's data
 * @return the parent's result
 */
int cFEStateNetCreateRoomPopup::onNetEvent(int netEvent, void* eventData)
{
    return mpParentState->handleEvent(netEvent, eventData);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreateroompopup", fillHelpPopup__26cFEStateNetCreateRoomPopupP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the help popup for the create-room popup (cFEStateNetCreateRoomPopup's vtable slot 25).
 *
 * Sets 4 help options (cFEStateNetHelpPopup::setNumHelpOptions), the title "kT_HELP232CreateRoom" (popup + 0x54), the description
 * "kT_HELP232CreateRoomMessage" and the options "Change", "Toggle", "Select highlight" and "Previous" with icons 3, 4,
 * 0, 1 (cFEStateNetHelpPopup::setOption).
 *
 * @param popup  the help popup to fill
 */
void cFEStateNetCreateRoomPopup::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(4);
    popup->muiScreenName = GetHashValue32("kT_HELP232CreateRoom");
    popup->setDescription(0, GetHashValue32("kT_HELP232CreateRoomMessage"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), 3);
    popup->setOption(1, GetHashValue32("kT_HELPCmnToggleHighlight"), 4);
    popup->setOption(2, GetHashValue32("kT_HELPCmnSelectHighlight"), 0);
    popup->setOption(3, GetHashValue32("kT_HELPCmnPrevious"), 1);
}
#endif
