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
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
struct cUIScreen;
extern "C" void* cFEStateNetSSXWorld_cFEStateNetSSXWorld(cFEStateNet* self, cUIEngine* a1);
#endif

//100%
INCLUDE_ASM("fe/festatenetssxworld", cFEStateNetSSXWorld_cFEStateNetSSXWorld);
#ifdef SKIP_ASM
/**
 * Constructs the "SSX World" online hub state: cFEStateNet constructor with no parent, mHashName 0x4A, its vtable.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateNetSSXWorld::cFEStateNetSSXWorld(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 74;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetssxworld", cFEStateNetSSXWorld_onCreateScreen);
#ifdef SKIP_ASM
/**
 * Creates and plays the "234SSXWorld" screen; opens the disconnected popup (cFEStateNet_showDisconnectPopup) when LobbyMan's mState is
 * 0.
 */
void cFEStateNetSSXWorld::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("234SSXWorld"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    if (LobbyMan_mLobbyMan->mState == 0) {
        showDisconnectPopup();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetssxworld", cFEStateNetSSXWorld_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Updates the state: just the cFEStateNet update.
 */
void cFEStateNetSSXWorld::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetssxworld", cFEStateNetSSXWorld_fillHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the help popup for the SSX World screen (a cFEStateNet vtable's slot 25).
 *
 * Sets 4 help options (cFEStateNetHelpPopup_setNumHelpOptions__FPvi), the title "kT_HELP234SSXWorld" (popup + 0x54), the description
 * "kT_HELP234SSXWorldMessage" and the options "Change highlight" (icon 3), "Select highlight" (0), "kT_BTNEAMessenger"
 * (2) and "kT_HELPCmnPrevious" (1) via cFEStateNetHelpPopup_setOption__FPviii.
 *
 * @param popup  the help popup to fill
 */
void cFEStateNetSSXWorld::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(4);
    popup->muiScreenName = GetHashValue32("kT_HELP234SSXWorld");
    popup->setDescription(0, GetHashValue32("kT_HELP234SSXWorldMessage"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), 3);
    popup->setOption(1, GetHashValue32("kT_HELPCmnSelectHighlight"), 0);
    popup->setOption(2, GetHashValue32("kT_BTNEAMessenger"), 2);
    popup->setOption(3, GetHashValue32("kT_HELPCmnPrevious"), 1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetssxworld", cFEStateNetSSXWorld_onWidgetCreate);
#ifdef SKIP_ASM
static inline int IsHash1C1E08(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Numbers the SSX World items as the screen creates them.
 *
 * Ids (+0x18): "TextServerNews" 0, "TextQuickMessages" 1, "TextOnline Agreement" 2, "TextOptions" 3.
 *
 * @param obj  the widget being created (On Tour pWidget)
 */
void cFEStateNetSSXWorld::onWidgetCreate(cUIThing* obj)
{
    if (IsHash1C1E08(obj->mHashName, "TextServerNews")) {
        obj->mMiscData = 0;
    } else if (IsHash1C1E08(obj->mHashName, "TextQuickMessages")) {
        obj->mMiscData = 1;
    } else if (IsHash1C1E08(obj->mHashName, "TextOnline Agreement")) {
        obj->mMiscData = 2;
    } else if (IsHash1C1E08(obj->mHashName, "TextOptions")) {
        obj->mMiscData = 3;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetssxworld", cFEStateNetSSXWorld_onWidgetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cFEStateNetNews_cFEStateNetNews(cFEStateNet* self, cUIEngine* a1);
extern "C" void* cFEStateNetQuickMessages_cFEStateNetQuickMessages(cFEStateNetQuickMessages* self, cUIEngine* a1);



/**
 * Handles the SSX World hub: opens news, quick messages, the agreement or options, and goes back.
 *
 * A null widget is ignored. kONNEXT by id switches (cFEStateNet_pushState) to a new cFEStateNetNews (0),
 * cFEStateNetQuickMessages (1) or cFEStateOnlineAgreement with miMiscData 0x13 (2, so it returns here), or (3, unless
 * mAttrState bits 1-2 are set) pushes the "FEOptions" state (cFEStateOptions_cFEStateOptions1). kONPREV switches back to a new
 * cFEStateOnlineMainMenu. kONGAINFOCUS / 2 recolour the widget white / (1, 0, 0, 0) through its slot 11 (setColour).
 * kONMISC calls cFEStateNet_openMessenger unless mAttrState bits 1-2 are set; the rest go to the cFEStateNet handler. The
 * parameter names are off: @p msg is the widget and @p ev the event.
 *
 * @param msg  the widget (On Tour pWidget); null is ignored
 * @param ev  the widget event (On Tour Event)
 */
void cFEStateNetSSXWorld::onWidgetEvent(cUIThing* msg, unsigned int ev)
{
    if (((char*)msg) == 0) {
        return;
    }
    switch (ev) {
    case cUIState::kONNEXT:
        switch (msg->mMiscData) {
        case 0:
            pushState(new ("cFEStateNetNews", 0, 0) cFEStateNetNews(mpEngine));
            break;
        case 1:
            pushState(new ("cFEStateNetQuickMessages", 0, 0) cFEStateNetQuickMessages(mpEngine));
            break;
        case 2: {
            cUIState* agreement = new ("cFEStateOnlineAgreement", 0x100, 0) cFEStateOnlineAgreement(mpEngine);
            agreement->miMiscData = 19;
            pushState(agreement);
            break;
        }
        case 3:
            if ((mAttrState & 6) == 0) {
                cFEStateOptions* optionsState = new ("FEOptions", 0x100, 0) cFEStateOptions(mpEngine, 0);
                optionsState->mAttrState = (optionsState->mAttrState & ~0x3F00) | 0x100;
                mpEngine->mStateStack.pushSpecial(optionsState, false, false);
            }
            break;
        }
        break;
    case cUIState::kONPREV:
        pushState(new ("cFEStateOnlineMainMenu", 0, 0) cFEStateOnlineMainMenu(mpEngine));
        break;
    case cUIState::kONGAINFOCUS: {
        msg->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        break;
    }
    case cUIState::kONLOSEFOCUS: {
        msg->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
        break;
    }
    case cUIState::kONMISC:
        if ((mAttrState & 6) == 0) {
            openMessenger();
        }
        break;
    default:
        cFEStateNet::onWidgetEvent(msg, ev);
        break;
    }
}
#endif
