#include "common.h"
#include "ui/uiengine.h"
#include "be/beintnewrace.h"
#include "fe/ovstaterewardslist.h"
#include "ui/uithing.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"

//100%
INCLUDE_ASM("fe/ovstaterewardslist", onCreateScreen__19cOVStateRewardsList);
#ifdef SKIP_ASM
/**
 * Creates the overlay rewards-list screen "rewardslist", then runs cOVState::onCreateScreen().
 */
void cOVStateRewardsList::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("rewardslist"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstaterewardslist", onWidgetEvent__19cOVStateRewardsListP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Handles the rewards list's select and back events by pushing the state the custom interface returns.
 *
 * kONNEXT colours the item and asks the custom interface's slot 4 (getNextState) for item id 1 only; the
 * result is pushed even when it is 0. kONPREV pushes the slot-5 result for the item's id when there is one.
 *
 * @param pWidget  the widget (ignored when 0); its miscellaneous data (mMiscData) is the id
 * @param msg  the widget event
 */
void cOVStateRewardsList::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    cUIThing* item = pWidget;
    if (item == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT: {
        item->setColour(tARGB(1.0f, 1.0f, 0.0f, 0.0f));
        cUIState* nextState = 0;
        if (item->mMiscData == 1) {
            cUICustomInterface* obj = mpEngine->mpCustom;
            nextState = obj->getNextState((cUIState*)this, 1);
        }
        mpEngine->mStateStack.push(nextState);
        break;
    }
    case cUIState::kONPREV: {
        cUICustomInterface* obj = mpEngine->mpCustom;
        cUIState* nextState = obj->getPrevState((cUIState*)this, item->mMiscData);
        if (nextState != 0) {
            mpEngine->mStateStack.push(nextState);
        }
        break;
    }
    }
}
#endif
