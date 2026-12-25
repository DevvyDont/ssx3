#include "common.h"
#include "ui/uiengine.h"
#include "fe/keyboardpopup.h"
#include "movie/mcoverlaymanager.h"
#include "fe/festateprofile.h"
#include "ui/uithing.h"
#include "ui/uitext.h"
#include "ui/uiscreen.h"
#include "fe/festateriderbio.h"
#include "be/beintnewrace.h"
#include "main/ssxapp.h"
#include "main/loadscreens.h"
#include "util/bxmemcard.h"
#include "util/locale.h"
#include "ui/uimenu.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "fe/fecustom.h"
#include "fe/festatetitle.h"
#include "bx/bxutil.h"
#include "bx/memory.h"
#include "fe/fereal.h"
#include "libc.h"
#include "util/bxps2memcard.h"
#include "ui/uilistbox.h"
#include "fe/festateruleselect.h"
#include "be/beintcharacter.h"
#include "ui/uitextscroll.h"

//100%
INCLUDE_ASM("fe/festateriderbio", __16cFEStateRiderBioP9cUIEngineSc);
#ifdef SKIP_ASM
/**
 * Constructs the rider bio state (state id 0xF) for a user.
 *
 * Runs the cUIState constructor (cUIState_cUIState) on @p engine, installs cFEStateRiderBio_vtbl, stores @p userNum (as a
 * signed char) at +0x44 and the user's controller bits at +0x15 (cFECustom::getPlayerCtrlMask on the engine's owner).
 * cFECustom_getNextState allocates it as "cFEStateRiderBio" (80 bytes) with the current state's user number.
 *
 * @param engine  the UI engine
 * @param userNum  the user number
 */
cFEStateRiderBio::cFEStateRiderBio(cUIEngine* engine, signed char userNum) : cFEState(engine)
{
    signed char idx = userNum;
    mHashName = 0xF;
    mUserNum = idx;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(idx);
}
#endif

//100%
INCLUDE_ASM("fe/festateriderbio", onCreateScreen__16cFEStateRiderBio);
#ifdef SKIP_ASM
extern "C" void setupBioScreen__16cFEStateRiderBio(cFEStateRiderBio* self);
extern "C" void setupCharPics__16cFEStateRiderBio(cFEStateRiderBio* self);


/**
 * Builds the rider bio screen ("14rid_prof"): its four heading tabs, the rider and the first page.
 *
 * Adds "kT_14Heading1" to "kT_14Heading4" to "ListBox0000", stores the character ID of player mUserNum
 * (+0x44) at +0x48 (then discards the player interface, its vtable slot 2), selects page 0 (+0x4C), shows
 * that page (cFEStateRiderBio::setupBioScreen) and shows only this rider's "<name>" and "<name>_s" objects (cFEStateRiderBio::setupCharPics).
 */
void cFEStateRiderBio::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("14rid_prof"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cUIListBox* box = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("ListBox0000"));
    if (box != 0) {
        box->addEntryByStringID(GetHashValue32("kT_14Heading1"), 0);
        box->addEntryByStringID(GetHashValue32("kT_14Heading2"), 0);
        box->addEntryByStringID(GetHashValue32("kT_14Heading3"), 0);
        box->addEntryByStringID(GetHashValue32("kT_14Heading4"), 0);
    }
    cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    mCharID = iface->getPlayerCharID(mUserNum);
    iface->discard();
    mScreen = 0;
    setupBioScreen();
    setupCharPics();
}
#endif

//100%
INCLUDE_ASM("fe/festateriderbio", setupBioScreen__16cFEStateRiderBio);
#ifdef SKIP_ASM
extern "C" void fillDNAInfo__16cFEStateRiderBio(cFEStateRiderBio* self);
extern "C" void fillFavesInfo__16cFEStateRiderBio(cFEStateRiderBio* self);
extern "C" void fillQnAInfo__16cFEStateRiderBio(cFEStateRiderBio* self);
extern "C" void fillBioInfo__16cFEStateRiderBio(cFEStateRiderBio* self);

/**
 * Shows the rider-bio page selected by +0x4C (On Tour mScreen) and fills it.
 *
 * Page 0 is DNA ("DNALabels", "DNAText", cFEStateRiderBio::fillDNAInfo), 1 favourites ("FavesLabels", "FavesText",
 * cFEStateRiderBio::fillFavesInfo), 2 Q&A ("QNALabels", "QNAText", cFEStateRiderBio::fillQnAInfo) and 3 the bio
 * ("BIOAutoScrollText", cFEStateRiderBio::fillBioInfo). The page's objects are shown and the other pages' hidden
 * (cUIState::showObjSafe, cUIState::hideObjSafe); "vertical_dash" and "horizontal_dash" are shown on pages 0-1 and
 * hidden on 2-3. Any other value does nothing.
 */
void cFEStateRiderBio::setupBioScreen()
{
    switch (mScreen) {
    case 0:
        showObjSafe("DNALabels");
        showObjSafe("DNAText");
        hideObjSafe("FavesLabels");
        hideObjSafe("FavesText");
        hideObjSafe("QNALabels");
        hideObjSafe("QNAText");
        hideObjSafe("BIOAutoScrollText");
        showObjSafe("vertical dash");
        showObjSafe("horizontal dash");
        fillDNAInfo();
        break;
    case 1:
        hideObjSafe("DNALabels");
        hideObjSafe("DNAText");
        showObjSafe("FavesLabels");
        showObjSafe("FavesText");
        hideObjSafe("QNALabels");
        hideObjSafe("QNAText");
        hideObjSafe("BIOAutoScrollText");
        showObjSafe("vertical dash");
        showObjSafe("horizontal dash");
        fillFavesInfo();
        break;
    case 2:
        hideObjSafe("DNALabels");
        hideObjSafe("DNAText");
        hideObjSafe("FavesLabels");
        hideObjSafe("FavesText");
        showObjSafe("QNALabels");
        showObjSafe("QNAText");
        hideObjSafe("BIOAutoScrollText");
        hideObjSafe("vertical dash");
        hideObjSafe("horizontal dash");
        fillQnAInfo();
        break;
    case 3:
        hideObjSafe("DNALabels");
        hideObjSafe("DNAText");
        hideObjSafe("FavesLabels");
        hideObjSafe("FavesText");
        hideObjSafe("QNALabels");
        hideObjSafe("QNAText");
        showObjSafe("BIOAutoScrollText");
        hideObjSafe("vertical dash");
        hideObjSafe("horizontal dash");
        fillBioInfo();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateriderbio", setupCharPics__16cFEStateRiderBio);
#ifdef SKIP_ASM
struct sNames_0CD8 {
    char* name[10];
};
extern sNames_0CD8 D_0045E470;

/**
 * Shows the picture objects of the rider in +0x48 (On Tour mCharID) and hides the other riders'.
 *
 * For each of the ten rider names in D_0045E470 ("moby", "kaori", ...) the object of that name and its "<name>_s"
 * companion (str_pct_s_s, "%s_s") are shown when the index equals +0x48 and hidden otherwise (cUIState::showObjSafe,
 * cUIState::hideObjSafe).
 */
void cFEStateRiderBio::setupCharPics()
{
    sNames_0CD8 names = D_0045E470;
    char buf[32];
    for (int i = 0; i < 10; i++) {
        sprintf(buf, "%s_s", names.name[i]);
        if (i == mCharID) {
            showObjSafe(names.name[i]);
            showObjSafe(buf);
        } else {
            hideObjSafe(names.name[i]);
            hideObjSafe(buf);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateriderbio", fillDNAInfo__16cFEStateRiderBio);
#ifdef SKIP_ASM
struct cUIText;

struct sDNANames {
    char* name[10][8];
};
extern sDNANames D_0045E998;

/**
 * Fills the bio screen's DNA page: sets the texts "DNA1" to "DNA8" to this rider's DNA lines.
 *
 * For each text found, the string ID comes from a 10 x 8 table indexed by the character ID (+0x48), e.g.
 * "kT_DNA1Moby" for Moby.
 */
void cFEStateRiderBio::fillDNAInfo()
{
    sDNANames names = D_0045E998;
    char buf[16];
    for (int i = 0; i < 8; i++) {
        sprintf(buf, "DNA%d", i + 1);
        cUIText* obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(buf));
        if (obj != 0) {
            obj->setUnicodeStringByID(GetHashValue32(names.name[mCharID][i]));
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateriderbio", fillFavesInfo__16cFEStateRiderBio);
#ifdef SKIP_ASM
struct cUIText;

struct sFavesNames {
    char* name[10][12];
};
extern sFavesNames D_0045F2D0;

/**
 * Fills the bio screen's favourites page: sets the texts "FAVES1" to "FAVES12" to this rider's favourites.
 *
 * For each text found, the string ID comes from a 10 x 12 table indexed by the character ID (+0x48), e.g.
 * "kT_FAVES1Moby" for Moby.
 */
void cFEStateRiderBio::fillFavesInfo()
{
    sFavesNames names = D_0045F2D0;
    char buf[16];
    for (int i = 0; i < 12; i++) {
        sprintf(buf, "FAVES%d", i + 1);
        cUIText* obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(buf));
        if (obj != 0) {
            obj->setUnicodeStringByID(GetHashValue32(names.name[mCharID][i]));
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateriderbio", fillQnAInfo__16cFEStateRiderBio);
#ifdef SKIP_ASM
struct cUIText;

struct sQnANames {
    char* name[10][4];
};
extern sQnANames D_0045F730;

/**
 * Fills the bio screen's Q&A page: sets the texts "QNA1" to "QNA4" to this rider's answers.
 *
 * For each text found, the string ID comes from a 10 x 4 table indexed by the character ID (+0x48), e.g.
 * "kT_QNA1Moby" for Moby.
 */
void cFEStateRiderBio::fillQnAInfo()
{
    sQnANames names = D_0045F730;
    char buf[16];
    for (int i = 0; i < 4; i++) {
        sprintf(buf, "QNA%d", i + 1);
        cUIText* obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(buf));
        if (obj != 0) {
            obj->setUnicodeStringByID(GetHashValue32(names.name[mCharID][i]));
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateriderbio", fillBioInfo__16cFEStateRiderBio);
#ifdef SKIP_ASM
/**
 * Fills the biography page: puts "kT_FULLBIO1" + the rider's name into the "BIOAutoScrollText" scroller.
 *
 * The name is what cBECharacterInterface::getShortNameByCharacter() returns for the character ID at +0x48 (its character record, which
 * probably starts with the name; character interface, BE interface 2). The scroller's old lines are freed
 * (cUITextScroll::clearBuffer) before cUITextScroll::addUnicodeStringByID() sets the new string ID. Nothing happens when the object is missing.
 */
void cFEStateRiderBio::fillBioInfo()
{
    cUITextScroll* obj = (cUITextScroll*)mpScreen->getObjectByHashName(GetHashValue32("BIOAutoScrollText"));
    if (obj) {
        char buf[64];
        cBECharacterInterface* iface = (cBECharacterInterface*)cBE::getBE()->getInterface(2);
        sprintf(buf, "kT_FULLBIO1%s", iface->getShortNameByCharacter(mCharID, 0));
        obj->clearBuffer();
        obj->addUnicodeStringByID(GetHashValue32(buf));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateriderbio", onWidgetEvent__16cFEStateRiderBioP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Handles the rider bio screen's widget events: probably going back, and switching the page shown.
 *
 * kONPREV asks the engine's custom interface (vtable slot 5, probably getPrevState) for the state to go to,
 * passing the widget's misc data, and pushes it when there is one. kONCHANGE takes the widget's current
 * list-box entry (+0x319) as the page (+0x4C) and shows it (cFEStateRiderBio::setupBioScreen). A null widget is
 * ignored.
 *
 * @param item  the widget (On Tour pWidget)
 * @param msg  the event (On Tour Event)
 */
void cFEStateRiderBio::onWidgetEvent(cUIThing* item, unsigned int msg)
{
    if (((void*)item) == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONPREV: {
        cUICustomInterface* obj = mpEngine->mpCustom;
        void* nextState = obj->getPrevState((cUIState*)this, item->mMiscData);
        if (nextState != 0) {
            mpEngine->mStateStack.push((cUIState*)nextState);
        }
        break;
    }
    case cUIState::kONCHANGE:
        // kONCHANGE comes from the screen's list box
        mScreen = static_cast<cUIListBox*>(item)->mCurrentEntry;
        setupBioScreen();
        break;
    }
}
#endif
