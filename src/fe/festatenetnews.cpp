#include "common.h"
#include "ui/uiinput.h"
#include "util/locale.h"
#include "bx/bxstring.h"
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
#include "ui/uitextscroll.h"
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
#include "be/beintmission.h"
#include "be/beintstat.h"
#include "online/connman.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/festatecharselect.h"
#include "fe/festaterewards.h"
#include "fe/messagecenter.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
extern "C" int BuddyMan_isLoggedIn(void* self);
struct cUIScreen;
extern char str_top_arrow[];
extern char str_bot_arrow[];
extern "C" void* __15cFEStateNetNewsP9cUIEngine(cFEStateNet* self, cUIEngine* a1);
#endif

//100%
INCLUDE_ASM("fe/festatenetnews", __15cFEStateNetNewsP9cUIEngine);
#ifdef SKIP_ASM
/**
 * Constructs the server-news state: cFEStateNet constructor with no parent, mHashName 0x43 and its vtable.
 *
 * 0x43 is also cFEStateOnlineAgreement's mHashName.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateNetNews::cFEStateNetNews(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 67;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetnews", __15cFEStateNetNews);
#ifdef SKIP_ASM
/**
 * Constructs a cFEStateNetNews without an engine or owner: the cFEStateNet constructor with (0, 0), then its vtable.
 */
cFEStateNetNews::cFEStateNetNews() : cFEStateNet(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/festatenetnews", onCreateScreen__15cFEStateNetNews);
#ifdef SKIP_ASM
/**
 * Creates the "252News" screen; when it exists, plays it and asks LobbyMan for the news (LobbyMan::requestNews(.., 1)).
 */
void cFEStateNetNews::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("252News"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
        LobbyMan_mLobbyMan->requestNews(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetnews", publishPresence__15cFEStateNetNews);
#ifdef SKIP_ASM
/**
 * Makes sure BuddyMan exists and is started, then sets the player's buddy presence for this screen.
 *
 * Same as cFEStateLobbyMenu::publishPresence but with LOCID 4: BuddyMan::setPresence(BuddyMan, 1, 4, 0, 0, 0). Referenced only from a vtable.
 */
void cFEStateNetNews::publishPresence()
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
    BuddyMan_mBuddyMan->setPresence(1, 4, 0, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetnews", onUpdate__15cFEStateNetNews);
#ifdef SKIP_ASM
/**
 * Updates the state: just the cFEStateNet update.
 */
void cFEStateNetNews::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetnews", onGainTransition__15cFEStateNetNewsb);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Wires the news scroll bar to its text the first time the screen opens.
 *
 * "NewsSlider" gets the arrows "ChatUpArrow" / "ChatDownArrow", the highlight names "top arrow" / "bot arrow" (+0x8C
 * / +0xA5, copied when at most 24 characters) and the outline "slideroutline2"; "TextScroll_News" gets the slider
 * (+0xB8) and focus. The slider is made visible only when found, although it was already written to before that
 * check.
 *
 * @param on  nonzero the first time the state opens (On Tour bFirstTime)
 * @return 0
 */
bool cFEStateNetNews::onGainTransition(bool on)
{
    if (on) {
        cUIScrollBar* scrollBar = static_cast<cUIScrollBar*>(mpScreen->getObjectByHashName(
                GetHashValue32("NewsSlider")));
        cUIText* uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("ChatUpArrow"));
        cUIText* downArrow = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("ChatDownArrow"));
        cUIText* hideOnEmpty = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("slideroutline2"));
        scrollBar->mpUpArrow = (cUIThing*)uiText;
        scrollBar->mpDownArrow = (cUIThing*)downArrow;
        if ((unsigned int)strlen(str_top_arrow) > 24) {
            scrollBar->mszUpAnimation[0] = 0;
        } else {
            strcpy(scrollBar->mszUpAnimation, str_top_arrow);
        }
        if ((unsigned int)strlen(str_bot_arrow) > 24) {
            scrollBar->mszDownAnimation[0] = 0;
        } else {
            strcpy(scrollBar->mszDownAnimation, str_bot_arrow);
        }
        scrollBar->mpHideOnEmpty = (cUIThing*)hideOnEmpty;
        cUITextScroll* textScroll =
                static_cast<cUITextScroll*>(mpScreen->getObjectByHashName(GetHashValue32("TextScroll_News")));
        textScroll->mpScrollBar = scrollBar;
        textScroll->setFocus(1);
        if (scrollBar) {
            scrollBar->setVisible(1);
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetnews", onWidgetCreate__15cFEStateNetNewsP8cUIThing);
#ifdef SKIP_ASM
/**
 * Gives "NewsMenu" the focus (slot 7, setFocus(1)) as the screen creates it.
 *
 * @param item  the widget being created (On Tour pWidget)
 */
void cFEStateNetNews::onWidgetCreate(cUIThing* item)
{
    int hash = item->mHashName;
    if (hash == GetHashValue32("NewsMenu")) {
        item->setFocus(1);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenetnews", onWidgetEvent__15cFEStateNetNewsP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Handles the news screen: back returns to a new cFEStateNetSSXWorld; select (kONNEXT) is ignored.
 *
 * A null widget is ignored. kONMISC calls cFEStateNet::openMessenger unless mAttrState bits 1-2 are set; the rest go to the
 * cFEStateNet handler.
 *
 * @param pWidget  the widget (On Tour pWidget); null is ignored
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateNetNews::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    if (pWidget != 0) {
        switch (msg) {
        case cUIState::kONMISC:
            if ((mAttrState & 6) == 0) {
                openMessenger();
            }
            break;
        case cUIState::kONPREV:
            pushState(new ("cFEStateNetSSXWorld", 0, 0) cFEStateNetSSXWorld(mpEngine));
            break;
        case cUIState::kONNEXT:
            break;
        default:
            cFEStateNet::onWidgetEvent(pWidget, msg);
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetnews", onWidgetMenu__15cFEStateNetNewsP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Menu events on the news screen: kSCROLLUPDATE (scrolled) returns 0, any other 0x101.
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param Event  the menu event (On Tour Event)
 * @return 0 for kSCROLLUPDATE, else 0x101
 */
int cFEStateNetNews::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
{
    return Event == cUIMenu::kSCROLLUPDATE ? 0 : 257;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetnews", onNetEvent__15cFEStateNetNewsiPv);
#ifdef SKIP_ASM
struct cBXString;
// PORT: unit declares cFEStateNet::onNetEvent with one arg; the handler passes (self, a1, a2) through


/**
 * Handles net events for the server-news screen: kNetEvent_News (news text arrived) adds the text to "TextScroll_News".
 *
 * For kNetEvent_News, when the "TextScroll_News" widget exists, copies the message text (online_NewsEvent mText) into a
 * cBXString and, working from the last newline back, turns each "\n\n" pair into "\r\r" and every other single '\n'
 * into a space, then appends it to the scroller (cUITextScroll::addAsciiString). Other ids go to
 * cFEStateNet::onNetEvent.
 *
 * @param msg  the net event id
 * @param data  the event's message (an online_NewsEvent for kNetEvent_News)
 * @return 0 for kNetEvent_News, else cFEStateNet::onNetEvent's result
 */
int cFEStateNetNews::onNetEvent(int msg, void* data)
{
    if (msg == kNetEvent_News) {
        cUITextScroll* text = static_cast<cUITextScroll*>(mpScreen->getObjectByHashName(
                GetHashValue32("TextScroll_News")));
        if (text != 0) {
            cBXString newsStr(((online_NewsEvent*)data)->mText);
            int pos;
            while ((pos = newsStr.find('\n', 0)) != -1) {
                int next = pos + 1;
                if (newsStr.Str[next] == '\n') {
                    newsStr.setAt(pos, '\r');
                    newsStr.setAt(next, '\r');
                } else {
                    newsStr.setAt(pos, ' ');
                }
            }
            text->addAsciiString(newsStr.Str);
            return 0;
        }
    } else {
        return cFEStateNet::onNetEvent(msg, data);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetnews", fillHelpPopup__15cFEStateNetNewsP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the help popup for the server-news screen (a cFEStateNet vtable's slot 25).
 *
 * Sets 3 help options (cFEStateNetHelpPopup::setNumHelpOptions), the title "kT_HELP252ServerNews" (popup + 0x54), the description
 * "kT_HELP252ServerNewsMessage" and the options "kT_HELP252ScrollNews" (icon 3), "kT_HELPCmnPrevious" (1) and
 * "kT_BTNEAMessenger" (2) via cFEStateNetHelpPopup::setOption.
 *
 * @param popup  the help popup to fill
 */
void cFEStateNetNews::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(3);
    popup->muiScreenName = GetHashValue32("kT_HELP252ServerNews");
    popup->setDescription(0, GetHashValue32("kT_HELP252ServerNewsMessage"));
    popup->setOption(0, GetHashValue32("kT_HELP252ScrollNews"), 3);
    popup->setOption(1, GetHashValue32("kT_HELPCmnPrevious"), 1);
    popup->setOption(2, GetHashValue32("kT_BTNEAMessenger"), 2);
}
#endif
