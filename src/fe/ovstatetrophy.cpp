#include "common.h"
#include "ui/uithing.h"
#include "be/beintoption.h"
#include "ui/uiengine.h"
#include "ui/uiscrollbar.h"
#include "ui/uitext.h"
#include "ui/uiscreen.h"
#include "fe/keyboardpopup.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "fe/hudradar.h"
#include "fe/ovstatetrophy.h"
#include "be/beintnetwork.h"
#include "fe/ovstateprofile.h"
#include "render/ps2graphicsman.h"
#include "be/beintnewrace.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "bx/bxutil.h"
#include "fe/messagecenter.h"

//100%
INCLUDE_ASM("fe/ovstatetrophy", onCreateScreen__14cOVStateTrophy);
#ifdef SKIP_ASM
/**
 * Builds the trophy screen ("34trophy") and plays its first frame.
 */
void cOVStateTrophy::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("34trophy"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetrophy", onWidgetEvent__14cOVStateTrophyP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Handles the trophy screen's buttons: Cross recolours the item and pushes the next state, Triangle goes
 * back.
 *
 * Cross sets the item's colour (slot 11) to (1, 1, 0, 0), opaque red in tARGB's A, R, G, B order, then pushes
 * getNextState(this, 1) for choice 1, or a null state otherwise. Triangle pushes getPrevState(this, miscData)
 * when it is not null.
 *
 * @param pWidget  the item; ignored when null
 * @param msg  the widget event: kONNEXT Cross, kONPREV Triangle
 */
void cOVStateTrophy::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    cUIThing* item = pWidget;
    if (item == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT: {
        item->setColour(tARGB(1.0f, 1.0f, 0.0f, 0.0f));
        void* nextState = 0;
        if (item->mMiscData == 1) {
            cUICustomInterface* obj = mpEngine->mpCustom;
            nextState = obj->getNextState((cUIState*)this, 1);
        }
        mpEngine->mStateStack.push((cUIState*)nextState);
        break;
    }
    case cUIState::kONPREV: {
        cUICustomInterface* obj = mpEngine->mpCustom;
        void* nextState = obj->getPrevState((cUIState*)this, item->mMiscData);
        if (nextState != 0) {
            mpEngine->mStateStack.push((cUIState*)nextState);
        }
        break;
    }
    }
}
#endif
