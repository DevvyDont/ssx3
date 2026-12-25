#include "common.h"
#include "fe/fepopupconfirm.h"
#include "util/locale.h"
#include "ui/uitext.h"
#include "movie/mcoverlaymanager.h"
#include "util/bxmemcard.h"
#include "fe/festatelegal.h"
#include "fe/festatememcard.h"
#include "ui/uistate.h"
#include "ui/uiengine.h"
#include "main/ssxapp.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "util/bxps2memcard.h"
#include "fe/festateoptions.h"
#include "fe/festatecharequip.h"

//100%
INCLUDE_ASM("fe/festatelegal", __13cFEStateLegalP9cUIEngineP8cUIState);
#ifdef SKIP_ASM
/**
 * Constructs a legal-screen state: runs the cUIState constructor, clears +0x48 and stores cFEStateLegal_vtbl at +0x8.
 *
 * The cUIState(engine, parent) constructor is cUIState_cUIState1; +0x48 is On Tour's cFEStateLegal mDisplayTicks.
 *
 * @param engine  the UI engine
 * @param parent  the parent state
 */
cFEStateLegal::cFEStateLegal(cUIEngine* engine, cUIState* parent) : cUIState(engine, parent)
{
    mDisplayTicks = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatelegal", onCreateScreen__13cFEStateLegal);
#ifdef SKIP_ASM
/**
 * Creates the autosave notice screen ("122bAutosave") and resets its frame counter.
 */
void cFEStateLegal::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("122bAutosave"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    mDisplayTicks = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatelegal", onUpdate__13cFEStateLegal);
#ifdef SKIP_ASM
struct cUIScreen;

/**
 * Shows the autosave notice for 240 frames, then plays "TransitionOut" and closes it.
 */
void cFEStateLegal::onUpdate()
{
    cUIState::onUpdate();
    if (++mDisplayTicks == cFEStateLegal::kDisplayTicks) {
        int frame = mpScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
        if (frame != cUIScreen::kNoFrame) {
            mpScreen->playFrame(frame, 1);
        }
        mpEngine->mStateStack.pop(1);
    }
}
#endif
