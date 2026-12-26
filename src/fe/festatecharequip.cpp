#include "vtable.h"
#include "common.h"
#include "be/beinterface.h"
#include "util/locale.h"
#include "sound/ssxaudio.h"
#include "fe/uistatebuypopup.h"
#include "fe/festatebigradio.h"
#include "ui/uimenu.h"
#include "ui/uistate.h"
#include "ui/uithing.h"
#include "ui/uiengine.h"
#include "ui/uitext.h"
#include "ui/uiicon.h"
#include "main/ssxapp.h"
#include "be/be.h"
#include "be/beintoption.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/festatecharequip.h"
#include "libc.h"
#include "sound/audiointerface.h"
#include "fe/festateaudiooptions.h"
#include "eeasm.h"
#include "minmax.h"
#include "be/bedbprofile.h"
#include "be/bedbbolt.h"
#include "fe/feboltfilemanager.h"
#include "placementnew.h"
#include "ealib/shape.h"
#include "fe/fereal.h"
#include "fe/ferider.h"
#include "render/ps2graphicsman.h"
#include "ui/uiinput.h"
#include "ai/rideranim.h"
#include "be/beintbolt.h"
#include "be/beintecon.h"
#include "be/beintplayer.h"
#include "fe/fecustom.h"
#include "ui/uiscreen.h"
#include "be/belibrary.h"
#include "ealib/mem.h"
#include "mem/memfill.h"
#include "units.h"
#include "fe/ovstate.h"
#include "main/all_in_one_main.h"

//100%
INCLUDE_ASM("fe/festatecharequip", getDollarString);
#ifdef SKIP_ASM
extern char getDollarString_FinalString[];     // (EA's static FinalString of the function below)

// "$ 1,234", or as the language has it: "$ 1.234" (German), "1 234 $" (French and Spanish). The next call writes over
// it.
extern "C" const char* getDollarString(int value)
{
    int bDollarInFront = 1;
    char separator = ' ';
    char pos;
    cBEOptionInterface* options = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
    switch (options->getOptions().iLanguage) {
    case kOPTLANG_English:
        separator = ',';
        break;
    case kOPTLANG_French:
        bDollarInFront = 0;
        break;
    case kOPTLANG_German:
        separator = '.';
        break;
    case kOPTLANG_Spanish:
        bDollarInFront = 0;
        break;
    }
    pos = 0;
    if (bDollarInFront) {
        getDollarString_FinalString[0] = '$';
        getDollarString_FinalString[1] = ' ';
        pos = 2;
    }
    if (value < 0) {
        getDollarString_FinalString[pos++] = '-';
        value = -value;
    }
    char digits[32];
    sprintf(digits, "%d", value);
    char numDigits = strlen(digits);
    for (char i = 0; i != numDigits; i++) {
        getDollarString_FinalString[pos++] = digits[i];
        char numLeft = numDigits - i - 1;
        if (numLeft != 0 && numLeft % 3 == 0)
            getDollarString_FinalString[pos++] = separator;
    }
    if (!bDollarInFront) {
        getDollarString_FinalString[pos++] = ' ';
        getDollarString_FinalString[pos++] = '$';
    }
    getDollarString_FinalString[pos] = 0;
    return getDollarString_FinalString;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", compareEquipItems);
#ifdef SKIP_ASM
// qsort's order for the item list: the items' own sort key.
extern "C" int compareEquipItems(const void* a, const void* b)
{
    const tBEBoltDef* first = *(const tBEBoltDef* const*)a;
    const tBEBoltDef* second = *(const tBEBoltDef* const*)b;
    return first->sortKey - second->sortKey;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", __17cFEStateCharEquipP9cUIEngineScii);
#ifdef SKIP_ASM
// inStore: buying in a store, else the character's own things. canSwitchMode: the player may go from one to the other.
cFEStateCharEquip::cFEStateCharEquip(cUIEngine* pEngine, signed char userNum, int inStore, int canSwitchMode)
    : cFEState(pEngine)
{
    mCharPos.x = -105.0f;
    mCharPos.y = -100.0f;
    mCharPos.z = -80.0f;
    mCharPos.w = 1.0f;
    mBoardPos.x = 265.75f;
    mBoardPos.y = -1073.5f;
    mBoardPos.z = -232.0f;
    mBoardPos.w = 1.0f;
    mHashName = kFESTATE_CHAREQUIP;
    mUserNum = userNum;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(userNum);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    mCharID = player->getPlayerCharID(mUserNum);
    if (inStore != 0) {
        mEquipMode = kEquipModeStore;
    } else {
        mEquipMode = kEquipModeInventory;
    }
    mNumItems = 0;
    mLargePreviewFileName[0] = 0;
    mIconsLoaded = 0;
    mpTitleText = 0;
    mpHelpText = 0;
    mpButtonHelpText = 0;
    mpButtonHelpIcon = 0;
    mpHeading = 0;
    mpMenu = 0;
    mpMoneyGroup = 0;
    mpBank = 0;
    mpCost = 0;
    mpPointsGroup = 0;
    mpPointsBar = 0;
    mpPointsBarValue = 0;
    mpPointsCost = 0;
    mBoardRotation = 0;
    mLargePreviewDelay = -1;
    mIconsFileIndex = -1;
    mIconTextureID = kNoTextureID;
    mPreviewTextureFileIndex = -1;
    mPreviewTextureID = kNoTextureID;
    mOldPreviewTextureID = kNoTextureID;
    mCameraState = kCameraRider;
    MEM_fill(mCategoryStack, kBolt_None, sizeof(mCategoryStack));
    mCurrentStackPos = 0;
    for (int i = 0; i < kNumRows; i++) {
        mpBoltNameWidgets[i] = 0;
        mpBoltCheckWidgets[i] = 0;
        mRowPoints[i] = kNoRowPoints;
    }
    mpSmallIconPreviewGroup = 0;
    mpSmallBoltIcon = 0;
    mpLargePreview = 0;
    mpGreenDollarSignElem = getEngine()->getElement(GetHashValue32("dollargreen"));
    mpRedDollarSignElem = getEngine()->getElement(GetHashValue32("dollarred"));
    mpCheckMarkElem = getEngine()->getElement(GetHashValue32("checkbox"));
    mpEmptyBoxElem = getEngine()->getElement(GetHashValue32("empty box"));
    mpPlusElem = 0;
    SSXApp->RealFE->mRiderManager.setHumanCharacter(mUserNum, mCharID, 1);
    mMoneyAvailable = ((cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy))->getMoney(mUserNum, mCharID);
    cBEBoltInterface* bolts = (cBEBoltInterface*)cBE::getBE()->getInterface(kInt_Bolt);
    bolts->storeVisibleFlags(mUserNum, mCharID);
    mCurrentPolyCount = bolts->getUsedEquipPoints(mUserNum, mCharID);
    mCanSwitchMode = canSwitchMode;
    // Each peak has its store: the one the player was at last.
    if (inStore != 0 || canSwitchMode != 0) {
        switch (player->getLastHub(cBELibrary_getRiderIndex(mUserNum))) {
        case kLOCATION_HUB_A:
            mStoreNum = 1;
            break;
        case kLOCATION_HUB_B:
            mStoreNum = 1;
            break;
        case kLOCATION_HUB_C:
            mStoreNum = 2;
            break;
        case kLOCATION_HUB_D:
            mStoreNum = 2;
            break;
        case kLOCATION_HUB_E:
            mStoreNum = 3;
            break;
        default:
            mStoreNum = 1;
            break;
        }
    } else {
        mStoreNum = kAnyStore;
    }
    buildItemList(kBolt_None);
    char* iconFileName = bolts->getBigIconFileName(mCharID);
    mIconsFileIndex =
            SSXApp->RealFE->getBoltFileManager()->requestFile(mCharID, iconFileName, kBoltFileType_Picture, 1, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", _$_17cFEStateCharEquip);
#ifdef SKIP_ASM
static inline void removeTexture(int textureID)
{
    if (textureID >= 0) {
        GrMan->RemoveTexture(textureID);
    }
}

cFEStateCharEquip::~cFEStateCharEquip()
{
    if (mIconsFileIndex >= 0) {
        SSXApp->RealFE->getBoltFileManager()->releaseFile(mCharID, mIconsFileIndex);
        mIconsFileIndex = -1;
    }
    removeTexture(mIconTextureID);
    mIconTextureID = kNoTextureID;
    cancelLargePreviewLoad();
    removeTexture(mPreviewTextureID);
    removeTexture(mOldPreviewTextureID);
    mPreviewTextureID = kNoTextureID;
    mOldPreviewTextureID = kNoTextureID;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", onCreateScreen__17cFEStateCharEquip);
#ifdef SKIP_ASM
void cFEStateCharEquip::onCreateScreen()
{
    cUIScreen* screen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("12equ_char"), 0);
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cFERider* rider = SSXApp->RealFE->mRiderManager.getHuman1(mUserNum);
    rider->mDrawLayer = 17;
    rider->mAnimateBoard = 0;
    if (rider->isLoaded()) {
        cRiderAnim* anim = rider->mpRiderAnim;
        if (anim != 0) {
            anim->reset();
            anim->play(434, false, -1.0f);
        }
    }
    mZoom = 0.0f;
    mPlayerRotation = 0.0f;
    mPan = -1.0f;
    update3DPositions();
    cAudioInterface::bxAudio()->SetFrontEndMusicMode(2);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", onDestroyScreen__17cFEStateCharEquip);
#ifdef SKIP_ASM
void cFEStateCharEquip::onDestroyScreen()
{
    cFE* frontEnd = SSXApp->RealFE;
    if (frontEnd != 0) {
        cFERider* rider = frontEnd->mRiderManager.getHuman1(mUserNum);
        // retail writes an unsigned -1 (a plain -1 compiles shorter)
        *(unsigned int*)&rider->mDrawLayer = 0xFFFFFFFF;
    }
    cUIState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", onGainFocus__17cFEStateCharEquipP8cUIState);
#ifdef SKIP_ASM
void cFEStateCharEquip::onGainFocus(cUIState* pPrevState)
{
    if (isInStore()) {
        initStorePreview();
    } else {
        initInventoryPreview();
    }
    updatePolyBar();
    updatePolyEquipPreviewBar(0);
    redrawRows(1, 1);
    cFEState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", onLoseFocus__17cFEStateCharEquipP8cUIState);
#ifdef SKIP_ASM
void cFEStateCharEquip::onLoseFocus(cUIState*)
{
    SSXApp->RealFE->mRiderManager.getHuman1(mUserNum)->setVisible(0);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", onWidgetCreate__17cFEStateCharEquipP8cUIThing);
#ifdef SKIP_ASM
// (Hidden through this inline: called in the loop below directly, g++ keeps the rows' addresses differently.)
static inline void hideRow(cUIThing* row)
{
    row->setVisible(0);
}

// Keeps the screen's widgets as they are made, and gives them their first text. (From peak3project's fork.)
void cFEStateCharEquip::onWidgetCreate(cUIThing* pWidget)
{
    int name = pWidget->getHashName();
    if (name == GetHashValue32("title equip character")) {
        mpTitleText = (cUIText*)pWidget;
        if (isInStore()) {
            mpTitleText->setUnicodeStringByID(GetHashValue32("kT_CMNBuyGear"));
        } else {
            mpTitleText->setUnicodeStringByID(GetHashValue32("kT_CMNEquipGear"));
        }
    } else if (name == GetHashValue32("helptext")) {
        mpHelpText = (cUIText*)pWidget;
        mpHelpText->setVisible(0);
    } else if (name == GetHashValue32("btext5")) {
        mpButtonHelpText = (cUIText*)pWidget;
        if (mCanSwitchMode == 0) {
            mpButtonHelpText->setVisible(0);
        } else {
            if (isInStore()) {
                mpButtonHelpText->setUnicodeStringByID(GetHashValue32("kT_CMNEquipGear"));
            } else {
                mpButtonHelpText->setUnicodeStringByID(GetHashValue32("kT_CMNBuyGear"));
            }
        }
    } else if (name == GetHashValue32("ps2sq") || name == GetHashValue32("xby") || name == GetHashValue32("ngcy")) {
        mpButtonHelpIcon = (cUIIcon*)pWidget;
        if (mCanSwitchMode == 0) {
            mpButtonHelpIcon->setVisible(0);
        }
    } else if (name == GetHashValue32("heading")) {
        mpHeading = (cUIText*)pWidget;
        updateHeading(kBolt_None);
    } else if (name == GetHashValue32("MnuGroups")) {
        mpMenu = (cUIMenu*)pWidget;
        mpMenu->setScrollableMenu(mNumItems);
    } else if (name == GetHashValue32("buytotals")) {
        mpMoneyGroup = pWidget;
        if (!isInStore()) {
            mpMoneyGroup->setVisible(0);
        }
    } else if (name == GetHashValue32("1right")) {
        mpBank = (cUIText*)pWidget;
        updateBankWidget();
    } else if (name == GetHashValue32("2right")) {
        mpCost = (cUIText*)pWidget;
        mpCost->setAsciiString("");
    } else if (name == GetHashValue32("bolt01")) {
        mpSmallBoltIcon = (cUIIcon*)pWidget;
    } else if (name == GetHashValue32("barandpoints")) {
        mpPointsGroup = pWidget;
        mpPointsGroup->setVisible(0);
    } else if (name == GetHashValue32("overbar")) {
        mpPointsBar = pWidget;
        mpPointsBar->setVisible(0);
    } else if (name == GetHashValue32("overbar2")) {
        mpPointsEquipBar = pWidget;
        mpPointsEquipBar->setVisible(0);
    } else if (name == GetHashValue32("equip points")) {
        mpPointsBarValue = (cUIText*)pWidget;
    } else if (name == GetHashValue32("equip btm left")) {
        mpSmallIconPreviewGroup = pWidget;
        mpSmallIconPreviewGroup->setVisible(0);
    } else if (name == GetHashValue32("points")) {
        mpPointsCost = (cUIText*)pWidget;
        mpPointsCost->setAsciiString("");
    } else if (name == GetHashValue32("largeshape")) {
        mpLargePreview = (cUIIcon*)pWidget;
        mpLargePreview->setVisible(0);
    } else {
        for (int i = 0; i < kNumRows; i++) {
            if (name == GetHashValue32(slotWidgetNameTable[i])) {
                mpBoltNameWidgets[i] = (cUIText*)pWidget;
                pWidget->setMiscData(i);
                if (i < mNumItems) {
                    if (isInStore()) {
                        drawStoreRow(i);
                    } else {
                        drawInventoryRow(i);
                    }
                } else {
                    hideRow(mpBoltNameWidgets[i]);
                }
                return;
            }
            if (name == GetHashValue32(checkWidgetNameTable[i])) {
                mpBoltCheckWidgets[i] = (cUIIcon*)pWidget;
                if (i < mNumItems) {
                    if (isInStore()) {
                        drawStoreRow(i);
                    } else {
                        drawInventoryRow(i);
                    }
                } else {
                    hideRow(mpBoltCheckWidgets[i]);
                }
                return;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", onPopupEvent__17cFEStateCharEquipP8cUIStateUi);
#ifdef SKIP_ASM
// This screen hides behind any popup but the buy popup, whose "yes" buys the item.
void cFEStateCharEquip::onPopupEvent(cUIState* popup, unsigned int event)
{
    switch (event) {
    case kONPOPUPCREATE:
        if (popup->getHashName() != cUIStateBuyPopup::kStateID) {
            setVisible(false);
        }
        break;
    case kONPOPUPDESTROY:
        if (!isVisible()) {
            setVisible(true);
        }
        if (popup->getHashName() == cUIStateBuyPopup::kStateID && ((cUIStateBuyPopup*)popup)->mbAccept != 0) {
            buySelectedItem();
            updateBankWidget();
            if (removeItem(mpMenu->mScrollItemCurrent)) {
                redrawRows(0, 1);
            }
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", onUpdate__17cFEStateCharEquip);
#ifdef SKIP_ASM
void cFEStateCharEquip::onUpdate()
{
    cUIState::onUpdate();
    if (mIconsLoaded == 0 && SSXApp->RealFE->getBoltFileManager()->isFileLoaded(mCharID, mIconsFileIndex)) {
        mIconsLoaded = 1;
        updatePreview();
    }
    cUIThing* loadingText = ((cUIScreen*)mScreens.first())->getObjectByHashName(GetHashValue32("loading text"));
    if (loadingText != 0) {
        cFERider* rider = SSXApp->RealFE->mRiderManager.getHuman1(mUserNum);
        int isLoading = 0;
        if (isInStore()) {
            if (mPreviewTextureFileIndex >= 0 || mLargePreviewDelay > 0)
                isLoading = 1;
        } else {
            isLoading = rider->mVisible;
            isLoading ^= 1;
        }
        loadingText->setVisible(isLoading);
    }
    updatePreviewLoad();
    update3DPositions();
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", onInputBegin__17cFEStateCharEquipP8cUIInput);
#ifdef SKIP_ASM
static inline float clamp(float value, float low, float high)
{
    if (value >= low)
        return MinOf(value, high);
    return low;
}

// Outside the store the camera controls turn, zoom and pan the character.
bool cFEStateCharEquip::onInputBegin(cUIInput* pInput)
{
    int handled = 0;
    if (!isInStore()) {
        if (mCameraState == kCameraRider || mCameraState == kCameraToRider) {
            if (pInput->isCamRotate()) {
                mPlayerRotation += pInput->getCamRotate() * 3.0f;
                while (mPlayerRotation >= 360.0f)
                    mPlayerRotation -= 360.0f;
                while (mPlayerRotation < 0.0f)
                    mPlayerRotation += 360.0f;
                handled = 1;
            }
            if (pInput->isCamZoom()) {
                mZoom = clamp(mZoom + pInput->getCamZoom() * -0.1f, 0.0f, 1.0f);
                handled = 1;
            }
            if (pInput->isCamPan()) {
                mPan = clamp(mPan + pInput->getCamPan() * -0.1f, -1.0f, 1.0f);
                handled = 1;
            }
        }
    }
    return handled;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", onWidgetEvent__17cFEStateCharEquipP8cUIThingUi);
#ifdef SKIP_ASM
// Accept opens a category, buys an item (in the store) or puts it on or off. Back goes up a category, then leaves.
void cFEStateCharEquip::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    if (pWidget == 0)
        return;
    switch (Event) {
    case kONNEXT: {
        if (mpMenu == 0)
            return;
        int index = mpMenu->mScrollItemOffset + pWidget->getMiscData();
        if (index >= mNumItems)
            return;
        tBEBoltDef* item = mpItems[index];
        int id = item->id;
        if (item->flags & tBEBoltDef::kFlag_Category) {
            mCurrentStackPos++;
            updateHeading(id);
            mCategoryStack[mCurrentStackPos] = id;
            buildItemList(id);
            redrawRows(1, 1);
            if (id == kBolt_boardGroup)
                mCameraState = kCameraToBoard;
            return;
        }
        if (!(item->flags & tBEBoltDef::kFlag_Item))
            return;
        if (isInStore()) {
            if (mMoneyAvailable < item->getCost())
                return;
            openBuyPopup(item);
            return;
        }
        cBEBoltInterface* bolts = (cBEBoltInterface*)cBE::getBE()->getInterface(kInt_Bolt);
        if (polyLimit < mRowPoints[pWidget->getMiscData()] + mCurrentPolyCount)
            return;
        if (!toggleSelectedItem())
            return;
        mCurrentPolyCount = bolts->getUsedEquipPoints(mUserNum, mCharID);
        redrawRows(0, 1);
        updatePolyBar();
        updatePolyEquipPreviewBar(mRowPoints[pWidget->getMiscData()]);
        updateCharacterModel();
        return;
    }
    case kONPREV:
        if (mCurrentStackPos > 0) {
            if (mCategoryStack[mCurrentStackPos] == kBolt_boardGroup)
                mCameraState = kCameraToRider;
            updateHeading(mCategoryStack[mCurrentStackPos - 1]);
            buildItemList(mCategoryStack[mCurrentStackPos - 1]);
            redrawRows(1, 1);
        } else {
            cFERider* rider = SSXApp->RealFE->mRiderManager.getHuman1(mUserNum);
            rider->mSelected = 0;
            rider->mCustomized = 1;
            cUIState* prevState = mpEngine->mpCustom->getPrevState(this, 0);
            if (prevState != 0)
                mpEngine->mStateStack.push(prevState);
        }
        break;
    case kONGAINFOCUS:
        if (isInStore())
            startLargePreviewLoad(1);
        updatePreview();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", onWidgetMenu__17cFEStateCharEquipP7cUIMenuUiUi);
#ifdef SKIP_ASM
// (From peak3project's fork.)
int cFEStateCharEquip::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
{
    switch (Event) {
    case cUIMenu::kSCROLLUP:
    case cUIMenu::kSCROLLDOWN:
        redrawRows(0, 0);
        return 1;
    case cUIMenu::kISSELECTABLE:
        if ((int)index < mNumItems) {
            return mpItems[index]->hasFlags(tBEBoltDef::kFlag_Item);
        }
        return 0;
    case cUIMenu::kISHIGHLIGHTABLE:
        if (index == 0 || mNumItems == 0 || (int)index < mNumItems)
            return 1;
        return 0;
    case cUIMenu::kONNEXT: {
        int selected = mpMenu->mScrollItemCurrent;
        if (selected < 0)
            return cUIMenu::kREPLY_REFUSE;
        if (selected < mNumItems) {
            tBEBoltDef* item = mpItems[selected];
            if (item->flags & tBEBoltDef::kFlag_Category)
                return cUIMenu::kREPLY_DEFAULT;
            if (isInStore()) {
                // Retail accepts an item the player can't afford just the same.
                if (item->getCost() >= mMoneyAvailable)
                    break;
                return cUIMenu::kREPLY_DEFAULT;
            } else {
                if (polyLimit >= mRowPoints[selected - mpMenu->mScrollItemOffset] + mCurrentPolyCount)
                    break;
            }
        }
        return cUIMenu::kREPLY_REFUSE;
    }
    case cUIMenu::kONPREVIOUS:
        if (mCurrentStackPos > 0) {
            mCurrentStackPos--;
            return cUIMenu::kREPLY_SELECTSOUND;
        }
        break;
    case cUIMenu::kONOPTION:
        if (mCanSwitchMode != 0) {
            switchEquipMode();
            return cUIMenu::kREPLY_DEFAULT;
        }
        return cUIMenu::kREPLY_PLAYEVENT;
    case cUIMenu::kONMISC:
        return cUIMenu::kREPLY_PLAYEVENT;
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", getIconID__17cFEStateCharEquipPCc);
#ifdef SKIP_ASM
// The texture of an item's small picture, from the character's icon file. There is one texture: the next picture
// replaces it.
int cFEStateCharEquip::getIconID(const char* name)
{
    if (mIconsLoaded == 0)
        return kNoTextureID;
    SHAPEFILE* icons = (SHAPEFILE*)SSXApp->RealFE->getBoltFileManager()->getFileDataValue(mCharID, mIconsFileIndex);
    if (icons == 0)
        return kNoTextureID;
    int numIcons = icons->num;
    for (int i = 0; i < numIcons; i++) {
        char shapeName[16];
        SHAPE_name(icons, i, shapeName);
        shapeName[4] = 0;
        if (strcmp(shapeName, name) == 0) {
            const SHAPE* shape = INLINESHAPE_pointer(icons, i);
            if (mIconTextureID == kNoTextureID) {
                mIconTextureID = GrMan->AddTexture(shape, "icon", 0, 1, -1);
            } else {
                GrMan->SetNewTextureData(mIconTextureID, shape, 1);
            }
            return mIconTextureID;
        }
    }
    return kNoTextureID;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", updateIconTexturesLoad__17cFEStateCharEquip);
#ifdef SKIP_ASM
void cFEStateCharEquip::updateIconTexturesLoad()
{
    if (mIconsLoaded == 0 && SSXApp->RealFE->getBoltFileManager()->isFileLoaded(mCharID, mIconsFileIndex)) {
        mIconsLoaded = 1;
        updatePreview();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", initInventoryPreview__17cFEStateCharEquip);
#ifdef SKIP_ASM
void cFEStateCharEquip::initInventoryPreview()
{
    if (mpTitleText != 0) {
        mpTitleText->setUnicodeStringByID(GetHashValue32("kT_CMNEquipGear"));
    }
    if (mpMoneyGroup != 0) {
        mpMoneyGroup->setVisible(0);
    }
    if (mpLargePreview != 0) {
        mpLargePreview->setVisible(0);
    }
    if (mpSmallIconPreviewGroup != 0) {
        mpSmallIconPreviewGroup->setVisible(1);
    }
    SSXApp->RealFE->mRiderManager.getHuman1(mUserNum)->setVisible(1);
    mCameraState = kCameraRider;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", initStorePreview__17cFEStateCharEquip);
#ifdef SKIP_ASM
void cFEStateCharEquip::initStorePreview()
{
    if (mpTitleText != 0) {
        mpTitleText->setUnicodeStringByID(GetHashValue32("kT_CMNBuyGear"));
    }
    if (mpSmallIconPreviewGroup != 0) {
        mpSmallIconPreviewGroup->setVisible(0);
    }
    if (mpPointsGroup != 0) {
        mpPointsGroup->setVisible(0);
    }
    SSXApp->RealFE->mRiderManager.getHuman1(mUserNum)->setVisible(0);
    if (mpMoneyGroup != 0) {
        mpMoneyGroup->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", switchEquipMode__17cFEStateCharEquip);
#ifdef SKIP_ASM
void cFEStateCharEquip::switchEquipMode()
{
    if (isInStore()) {
        mEquipMode = kEquipModeInventory;
        initInventoryPreview();
        if (mpButtonHelpText != 0) {
            mpButtonHelpText->setUnicodeStringByID(GetHashValue32("kT_CMNBuyGear"));
        }
    } else {
        mEquipMode = kEquipModeStore;
        initStorePreview();
        if (mpButtonHelpText != 0) {
            mpButtonHelpText->setUnicodeStringByID(GetHashValue32("kT_CMNEquipGear"));
        }
    }
    mCurrentStackPos = 0;
    MEM_fill(mCategoryStack, kBolt_None, sizeof(mCategoryStack));
    updateHeading(kBolt_None);
    buildItemList(kBolt_None);
    redrawRows(1, 1);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cancelLargePreviewLoad__17cFEStateCharEquip);
#ifdef SKIP_ASM
void cFEStateCharEquip::cancelLargePreviewLoad()
{
    if (mPreviewTextureFileIndex >= 0) {
        SSXApp->RealFE->getBoltFileManager()->releaseFile(mCharID, mPreviewTextureFileIndex);
    }
    mLargePreviewFileName[0] = 0;
    mPreviewTextureFileIndex = -1;
    mLargePreviewDelay = -1;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", startLargePreviewLoad__17cFEStateCharEquipi);
#ifdef SKIP_ASM
// Loads the selected item's large picture, after a third of a second when bDelayed is set: the player may be scrolling.
// Its file is named after the character's icon file: "big_moby_icons.ssh" and picture "x01" give
// "big_moby_icon_01.ssh".
void cFEStateCharEquip::startLargePreviewLoad(int bDelayed)
{
    if (mpMenu == 0)
        return;
    cancelLargePreviewLoad();
    removeTexture(mOldPreviewTextureID);
    mOldPreviewTextureID = mPreviewTextureID;
    mPreviewTextureID = kNoTextureID;
    int selected = mpMenu->mScrollItemCurrent;
    if (selected < 0)
        return;
    if (selected >= mNumItems)
        return;
    const char* number = mpItems[selected]->pictureName;
    if (number == 0)
        return;
    if (bDelayed)
        mLargePreviewDelay = 20;
    else
        mLargePreviewDelay = 1;
    char* fileName = mLargePreviewFileName;
    char* iconFileName = ((cBEBoltInterface*)cBE::getBE()->getInterface(kInt_Bolt))->getBigIconFileName(mCharID);
    char* extension = strrchr(iconFileName, '.');
    int length = extension - iconFileName - 1;
    strncpy(fileName, iconFileName, length);
    fileName[length] = 0;
    while (*number != 0) {
        if (*number >= '0' && *number <= '9')
            break;
        number++;
    }
    sprintf(mLargePreviewFileName, "%s_%s%s", mLargePreviewFileName, number, extension);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", updatePreviewLoad__17cFEStateCharEquip);
#ifdef SKIP_ASM
void cFEStateCharEquip::updatePreviewLoad()
{
    if (!isInStore())
        return;
    if (mLargePreviewDelay > 0) {
        if (--mLargePreviewDelay == 0) {
            mPreviewTextureFileIndex =
                SSXApp->RealFE->getBoltFileManager()
                        ->requestFile(mCharID, mLargePreviewFileName, kBoltFileType_Picture, 1, 0);
            mLargePreviewDelay = -1;
        }
    } else if (mPreviewTextureFileIndex >= 0) {
        cFEBoltFileManager* files = SSXApp->RealFE->getBoltFileManager();
        if (files->isFileLoaded(mCharID, mPreviewTextureFileIndex)) {
            SHAPEFILE* picture = (SHAPEFILE*)files->getFileDataValue(mCharID, mPreviewTextureFileIndex);
            if (picture != 0) {
                mPreviewTextureID = GrMan->AddTexture(INLINESHAPE_pointer(picture, 0), "preview", 0, 1, -1);
            } else {
                mPreviewTextureID = kNoTextureID;
            }
            files->releaseFile(mCharID, mPreviewTextureFileIndex);
            mPreviewTextureFileIndex = -1;
            updatePreview();
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cancelPreviewLoad__17cFEStateCharEquip);
#ifdef SKIP_ASM
void cFEStateCharEquip::cancelPreviewLoad()
{
    cFE* frontEnd = SSXApp->RealFE;
    if (frontEnd != 0) {
        frontEnd->mRiderManager.getHuman1(mUserNum)->releasePartTextures(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", updateHelpText__17cFEStateCharEquip);
#ifdef SKIP_ASM
void cFEStateCharEquip::updateHelpText()
{
    if (mpHelpText == 0)
        return;
    mpHelpText->setVisible(0);
    int selected = mpMenu->mScrollItemCurrent;
    if (selected < 0 || selected >= mNumItems) {
        mpHelpText->setVisible(1);
        if (!isInStore()) {
            if (mCanSwitchMode != 0)
                setHelpText("kT_HELPNoItemsCTM");
            else
                setHelpText("kT_HELPBuyItemInCTM");
        } else {
            setHelpText("kT_HELPBoughtMaxItems");
        }
        return;
    }
    tBEBoltDef* item = mpItems[selected];
    if (item->flags & tBEBoltDef::kFlag_Category) {
        setHelpText("kT_FEHELPChooseCatContinue");
    } else if (isInStore()) {
        if (mMoneyAvailable >= item->getCost())
            setHelpText("kT_FEHELPItemAvailBuy");
        else
            setHelpText("kT_129HELPSaveCashItem");
    } else {
        cBECharProfileDB* profile = ((cBEBoltInterface*)cBE::getBE()->getInterface(kInt_Bolt))->getCharProfile(
            mUserNum, mCharID);
        tBEProfileBolt* bolt = profile->findBolt(item->id);
        int row = selected - mpMenu->mScrollItemOffset;
        if (polyLimit >= mCurrentPolyCount + mRowPoints[row]) {
            if (bolt->flags & tBEProfileBolt::kFlag_Equipped)    // retail says the same either way
                setHelpText("kT_FEYourCurrentOutfit");
            else
                setHelpText("kT_FEYourCurrentOutfit");
        } else {
            setHelpText("kT_FEHELPRemoveItems");
        }
    }
    mpHelpText->setVisible(1);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatecharequip", updatePreview__17cFEStateCharEquip);
#ifdef SKIP_ASM
void cFEStateCharEquip::updatePreview()
{
    if (isInStore()) {
        updateStorePreview();
    } else {
        updateInventoryPreview();
    }
    updateHelpText();
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", updateInventoryPreview__17cFEStateCharEquip);
#ifdef SKIP_ASM
// The selected item's small picture, and on the bar the points it would cost.
void cFEStateCharEquip::updateInventoryPreview()
{
    if (mpMenu == 0)
        return;
    if (mpPointsGroup != 0)
        mpPointsGroup->setVisible(0);
    if (mpSmallBoltIcon != 0)
        mpSmallBoltIcon->setVisible(0);
    if (mpPointsCost != 0)
        mpPointsCost->setVisible(0);
    int selected = mpMenu->mScrollItemCurrent;
    int points = 0;
    if (selected < mNumItems) {
        tBEBoltDef* item = mpItems[selected];
        if (item->flags & tBEBoltDef::kFlag_Item) {
            if (!(item->flags & tBEBoltDef::kFlag_Category)) {
                mpPointsGroup->setVisible(1);
                points = mRowPoints[selected - mpMenu->mScrollItemOffset];
                if (mpSmallBoltIcon != 0 && item->pictureName != 0 && mIconsLoaded != 0) {
                    mpSmallBoltIcon->setVisible(1);
                    mpSmallBoltIcon->setTexture(getIconID(item->pictureName));
                }
            }
        }
    }
    updatePolyEquipPreviewBar(points);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", updateStorePreview__17cFEStateCharEquip);
#ifdef SKIP_ASM
// The selected item's large picture and its price.
void cFEStateCharEquip::updateStorePreview()
{
    if (mpMenu == 0)
        return;
    int selected = mpMenu->mScrollItemCurrent;
    tBEBoltDef* item = 0;
    if (selected >= 0 && selected < mNumItems)
        item = mpItems[selected];
    if (mpLargePreview != 0) {
        mpLargePreview->setVisible(0);
        if (item != 0 && mPreviewTextureID >= 0) {
            mpLargePreview->setTexture(mPreviewTextureID);
            mpLargePreview->setVisible(1);
        }
    }
    if (mpCost != 0) {
        mpCost->setVisible(0);
        if (item != 0 && !(item->flags & tBEBoltDef::kFlag_Category)) {
            mpCost->setAsciiString(getDollarString(item->getCost()));
            mpCost->setVisible(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", updateCharacterModel__17cFEStateCharEquip);
#ifdef SKIP_ASM
void cFEStateCharEquip::updateCharacterModel()
{
    cFERider* rider = SSXApp->RealFE->mRiderManager.getHuman1(mUserNum);
    rider->loadTextures(
        ((cBEBoltInterface*)cBE::getBE()->getInterface(kInt_Bolt))->getCharProfile(mUserNum, mCharID), 0, 1);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", scrollRows__17cFEStateCharEquipi);
#ifdef SKIP_ASM
// Moves the rows by numRows (negative: down) and draws only the ones that come into view. Nothing calls it: the menu
// redraws all rows.
void cFEStateCharEquip::scrollRows(int numRows)
{
    if (mpMenu == 0) {
        return;
    }
    if (numRows < -kNumRows || numRows > kNumRows) {
        if (isInStore()) {
            drawStoreRows();
        } else {
            drawInventoryRows();
        }
        return;
    }
    if (numRows < 0) {
        int i;
        for (i = kNumRows - 1; i >= -numRows; i--) {
            copyRow(i, i + numRows);
        }
        if (isInStore()) {
            for (int row = 0; row < -numRows; row++) {
                drawStoreRow(row);
            }
        } else {
            for (int row = 0; row < -numRows; row++) {
                drawInventoryRow(row);
            }
        }
    } else if (numRows > 0) {
        int i;
        for (i = numRows; i < kNumRows; i++) {
            copyRow(i - numRows, i);
        }
        if (isInStore()) {
            for (int row = kNumRows - numRows; row < kNumRows; row++) {
                drawStoreRow(row);
            }
        } else {
            for (int row = kNumRows - numRows; row < kNumRows; row++) {
                drawInventoryRow(row);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", hasInventoryItemInCategory__17cFEStateCharEquipP9cBEBoltDBP16cBECharProfileDBi);
#ifdef SKIP_ASM
bool cFEStateCharEquip::hasInventoryItemInCategory(cBEBoltDB* boltDB, cBECharProfileDB* profile, int category)
{
    tBEBoltDef* items[528];
    int numItems = boltDB->collectCategoryBolts(mCharID, category, items, -1, 1);
    for (int i = 0; i < numItems; i++) {
        tBEBoltDef* item = items[i];
        if (item->flags & tBEBoltDef::kFlag_Item) {
            if (profile->findBolt(item->id)->flags & tBEProfileBolt::kFlag_Bought) {
                if (!(item->flags & tBEBoltDef::kFlag_Category)) {
                    return true;
                }
            }
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", isStoreCategoryEmpty__17cFEStateCharEquipP9cBEBoltDBP16cBECharProfileDBi);
#ifdef SKIP_ASM
// True when this store has nothing left in the category that the character doesn't own.
bool cFEStateCharEquip::isStoreCategoryEmpty(cBEBoltDB* boltDB, cBECharProfileDB* profile, int category)
{
    tBEBoltDef* items[528];
    int numItems = boltDB->collectCategoryBolts(mCharID, category, items, -1, 1);
    for (int i = 0; i < numItems; i++) {
        tBEBoltDef* item = items[i];
        if (item->flags & tBEBoltDef::kFlag_Item) {
            if (!(profile->findBolt(item->id)->flags & tBEProfileBolt::kFlag_Bought)) {
                if (item->storeNum == mStoreNum) {
                    if (!(item->flags & tBEBoltDef::kFlag_Category)) {
                        return false;
                    }
                }
            }
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", buildItemList__17cFEStateCharEquipi);
#ifdef SKIP_ASM
// Lists a category: in the store what it sells and the character doesn't own, else what the character owns, and the
// categories that hold such items. Returns how many there are.
// FAKEMATCH: identical arms `if (this) { if (item->name == 0) continue; } else { <same> }` in the second
// loop (cross-jumped away after reload; before that they lengthen the live range of the mpItems
// address, so global-alloc gives the loop-1 counter s5 and the address s6 as in retail); plain form 99.01%.
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
int cFEStateCharEquip::buildItemList(int category)
{
    cBEBoltInterface* bolts = (cBEBoltInterface*)cBE::getBE()->getInterface(kInt_Bolt);
    cBEBoltDB* boltDB = cBEBoltInterface::getBoltDB();
    cBECharProfileDB* profile = bolts->getCharProfile(mUserNum, mCharID);
    tBEBoltDef* items[528];
    int numItems = boltDB->collectCategoryBolts(mCharID, category, items, -1, 0);
    mNumItems = 0;
    MEM_fill(mpItems, 0, sizeof(mpItems));
    if (isInStore()) {
        for (int i = 0; i < numItems; i++) {
            tBEBoltDef* item = items[i];
            if (item->name == 0)
                continue;
            if (!(item->flags & tBEBoltDef::kFlag_Item)) {
                if (!(item->flags & tBEBoltDef::kFlag_Category))
                    continue;
            }
            tBEProfileBolt* bolt = profile->findBolt(item->id);
            if ((item->flags & tBEBoltDef::kFlag_Category) && !isStoreCategoryEmpty(boltDB, profile, item->id)) {
                mpItems[mNumItems] = item;
                mNumItems++;
            } else if (!(item->flags & tBEBoltDef::kFlag_Category) && !(bolt->flags & tBEProfileBolt::kFlag_Bought)
                       && (mStoreNum == kAnyStore || mStoreNum == item->storeNum)) {
                mpItems[mNumItems] = item;
                mNumItems++;
            }
        }
    } else {
        for (int i = 0; i < numItems; i++) {
            tBEBoltDef* item = items[i];
#if RETAIL_VTABLES
            if (this) {
                if (item->name == 0)
                    continue;
            } else {
                if (item->name == 0)
                    continue;
            }
#else
            if (item->name == 0)
                continue;
#endif /* RETAIL_VTABLES */
            if (!(item->flags & tBEBoltDef::kFlag_Item)) {
                if (!(item->flags & tBEBoltDef::kFlag_Category))
                    continue;
            }
            tBEProfileBolt* bolt = profile->findBolt(item->id);
            if ((!(item->flags & tBEBoltDef::kFlag_Category) && (bolt->flags & tBEProfileBolt::kFlag_Bought))
                || ((item->flags & tBEBoltDef::kFlag_Category)
                    && hasInventoryItemInCategory(boltDB, profile, item->id))) {
                mpItems[mNumItems] = item;
                mNumItems++;
            }
        }
    }
    qsort(mpItems, mNumItems, sizeof(tBEBoltDef*), compareEquipItems);
    return mNumItems;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", removeItem__17cFEStateCharEquipi);
#ifdef SKIP_ASM
// Takes a bought item off the list and keeps the menu inside it.
bool cFEStateCharEquip::removeItem(int index)
{
    int top, selected, numItems;
    if (index >= mNumItems) {
        return false;
    }
    for (; index < mNumItems - 1; index++) {
        mpItems[index] = mpItems[index + 1];
    }
    mNumItems--;
    mpItems[mNumItems] = 0;
    numItems = mNumItems;
    top = mpMenu->mScrollItemOffset;
    selected = mpMenu->mScrollItemCurrent;
    if (numItems < top + kNumRows) {
        top = numItems - kNumRows;
    }
    if (selected >= numItems) {
        selected = numItems - 1;
    }
    if (top < 0) {
        top = 0;
    }
    mpMenu->mScrollItemOffset = top;
    if (selected < 0) {
        selected = 0;
    }
    mpMenu->mScrollItemCurrent = selected;
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", drawInventoryRows__17cFEStateCharEquip);
#ifdef SKIP_ASM
int cFEStateCharEquip::drawInventoryRows()
{
    int index = mpMenu->mScrollItemOffset;
    int row = 0;
    while (row < kNumRows && index < mNumItems) {
        drawInventoryRow(row);
        row++;
        index++;
    }
    return row;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", drawStoreRows__17cFEStateCharEquip);
#ifdef SKIP_ASM
int cFEStateCharEquip::drawStoreRows()
{
    int index = mpMenu->mScrollItemOffset;
    int row = 0;
    while (row < kNumRows && index < mNumItems) {
        drawStoreRow(row);
        row++;
        index++;
    }
    return row;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", redrawRows__17cFEStateCharEquipii);
#ifdef SKIP_ASM
// bNewList: the list is another one, so start at its top. bSelect: select the row again.
void cFEStateCharEquip::redrawRows(int bNewList, int bSelect)
{
    if (mpMenu == 0)
        return;
    for (int i = 0; i < kNumRows; i++) {
        mpBoltNameWidgets[i]->setVisible(0);
        mpBoltCheckWidgets[i]->setVisible(0);
    }
    if (bNewList) {
        if (mNumItems == 0)
            mpMenu->setScrollableMenu(1);
        else
            mpMenu->setScrollableMenu(mNumItems);
    }
    int numRows;
    if (isInStore())
        numRows = drawStoreRows();
    else
        numRows = drawInventoryRows();
    int row;
    if (numRows == 0) {
        mpBoltNameWidgets[0]->setVisible(1);
        mpBoltNameWidgets[0]->setColour(*(const tARGB*)kColourEnabled);
        mpBoltNameWidgets[0]->setUnicodeStringByID(GetHashValue32("kT_FEEmpty"));
        mpMenu->mScrollItemNum = 1;
        mpMenu->mScrollItemOffset = 0;
        row = 0;
        numRows = 1;
    } else {
        row = mpMenu->mScrollItemCurrent - mpMenu->mScrollItemOffset;
    }
    if (row >= numRows)
        row = numRows - 1;
    if (row < 0)
        row = 0;
    if (bNewList)
        row = 0;
    if (bSelect)
        mpMenu->setSelectedByIndex(mpMenu->mScrollItemOffset + row);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", drawInventoryRow__17cFEStateCharEquipi);
#ifdef SKIP_ASM
// An item's name and whether it is on. To learn the points it costs, it is put on (or taken off) for a moment and the
// character's bolts are put back.
void cFEStateCharEquip::drawInventoryRow(int row)
{
    int top = mpMenu ? mpMenu->mScrollItemOffset : 0;
    tBEBoltDef* item = mpItems[top + row];
    cUIText* text = mpBoltNameWidgets[row];
    cUIIcon* icon = mpBoltCheckWidgets[row];
    mRowPoints[row] = kNoRowPoints;
    const cTextureElement* element = 0;
    if (item->flags & tBEBoltDef::kFlag_Category) {
        element = mpPlusElem;
    } else {
        cBEBoltInterface* bolts = (cBEBoltInterface*)cBE::getBE()->getInterface(kInt_Bolt);
        cBECharProfileDB* profile = bolts->getCharProfile(mUserNum, mCharID);
        tBEProfileBolt* bolt = profile->findBolt(item->id);
        tBEProfileBolt savedBolts[525];
        MEM_copy(savedBolts, profile->mBolts, sizeof(profile->mBolts));
        int pointsBefore = bolts->getUsedEquipPoints(mUserNum, mCharID);
        if (bolts->trySetBoltVisible(mUserNum, mCharID, item->id, !bolt->isEquipped())) {
            mRowPoints[row] = bolts->getUsedEquipPoints(mUserNum, mCharID) - pointsBefore;
            if (bolt->isEquipped())
                element = mpCheckMarkElem;
            else
                element = mpEmptyBoxElem;
        }
        bolts->restoreBolts(mUserNum, mCharID, savedBolts);
    }
    if (text != 0) {
        if (item->flags & tBEBoltDef::kFlag_Category)
            text->setUnicodeStringByID(GetHashValue32(item->name));
        else
            text->setAsciiString(item->name);
        text->setVisible(1);
    }
    if (icon != 0) {
        if (element != 0) {
            icon->setVisible(1);
            icon->setElement(element);
        } else {
            icon->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", drawStoreRow__17cFEStateCharEquipi);
#ifdef SKIP_ASM
// An item's name and a dollar sign, red when the player can't afford it.
void cFEStateCharEquip::drawStoreRow(int row)
{
    int top = mpMenu ? mpMenu->mScrollItemOffset : 0;
    tBEBoltDef* item = mpItems[top + row];
    cUIText* text = mpBoltNameWidgets[row];
    cUIIcon* icon = mpBoltCheckWidgets[row];
    const cTextureElement* element;
    if (item->flags & tBEBoltDef::kFlag_Category) {
        element = mpPlusElem;
    } else {
        if (mMoneyAvailable < item->getCost())
            element = mpRedDollarSignElem;
        else
            element = mpGreenDollarSignElem;
    }
    if (text != 0) {
        if (item->flags & tBEBoltDef::kFlag_Category)
            text->setUnicodeStringByID(GetHashValue32(item->name));
        else
            text->setAsciiString(item->name);
        text->setVisible(1);
    }
    if (icon != 0) {
        if (element != 0) {
            icon->setVisible(1);
            icon->setElement(element);
        } else {
            icon->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", updateBankWidget__17cFEStateCharEquip);
#ifdef SKIP_ASM
void cFEStateCharEquip::updateBankWidget()
{
    if (mpBank != 0) {
        mpBank->setAsciiString(getDollarString(mMoneyAvailable));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", updateHeading__17cFEStateCharEquipi);
#ifdef SKIP_ASM
void cFEStateCharEquip::updateHeading(int category)
{
    if (mpHeading != 0) {
        if (category == kBolt_None) {
            mpHeading->setUnicodeStringByID(GetHashValue32("kT_FECategories"));
        } else {
            tBEBoltDef* def = cBEBoltInterface::getBoltDB()->findBolt(mCharID, category);
            mpHeading->setUnicodeStringByID(GetHashValue32(def->name));
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", updatePolyBar__17cFEStateCharEquip);
#ifdef SKIP_ASM
// The bar grows downwards from kBarStartPoints, which every character has on.
void cFEStateCharEquip::updatePolyBar()
{
    if (mpPointsBar != 0) {
        float fill = (float)(mCurrentPolyCount - kBarStartPoints) / (float)(polyLimit - kBarStartPoints);
        if (fill < 0.0f) {
            fill = 0.0f;
        }
        mpPointsBar->setVisible(1);
        mpPointsBar->setScale(t3Vector(1.0f, -fill, 1.0f));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", updatePolyEquipPreviewBar__17cFEStateCharEquipi);
#ifdef SKIP_ASM
// The second bar: the points with the selected item changed, in another colour when that is too many.
void cFEStateCharEquip::updatePolyEquipPreviewBar(int points)
{
    if (mpPointsEquipBar == 0)
        return;
    float fill = (float)(mCurrentPolyCount + points - kBarStartPoints) / (float)(polyLimit - kBarStartPoints);
    if (fill > 1.0f)
        fill = 1.0f;
    else if (fill < 0.0f)
        fill = 0.0f;
    if (polyLimit < mCurrentPolyCount + points) {
        mpPointsEquipBar->setColour(*(const tARGB*)kInvalidColour);
    } else {
        mpPointsEquipBar->setColour(*(const tARGB*)kOriginalColour);
    }
    mpPointsEquipBar->setVisible(1);
    mpPointsEquipBar->setScale(t3Vector(1.0f, -fill, 1.0f));
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", buySelectedItem__17cFEStateCharEquip);
#ifdef SKIP_ASM
void cFEStateCharEquip::buySelectedItem()
{
    tBEBoltDef* item = mpItems[mpMenu->mScrollItemCurrent];
    mMoneyAvailable = ((cBEBoltInterface*)cBE::getBE()->getInterface(kInt_Bolt))->buyBolt(
        mUserNum, mCharID, item->id, 1);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", toggleSelectedItem__17cFEStateCharEquip);
#ifdef SKIP_ASM
// Puts the selected item on or off. False when the outfit would not be valid.
bool cFEStateCharEquip::toggleSelectedItem()
{
    if (mNumItems <= 0)
        return false;
    tBEBoltDef* item = mpItems[mpMenu->mScrollItemCurrent];
    if (!(item->flags & tBEBoltDef::kFlag_Item))
        return false;
    cBEBoltInterface* bolts = (cBEBoltInterface*)cBE::getBE()->getInterface(kInt_Bolt);
    cBECharProfileDB* profile = bolts->getCharProfile(mUserNum, mCharID);
    tBEProfileBolt* bolt = profile->findBolt(item->id);
    if (bolts->trySetBoltVisible(mUserNum, mCharID, item->id, !bolt->isEquipped())) {
        bolts->storeVisibleFlags(mUserNum, mCharID);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", func_0019BFE0);
#ifdef SKIP_ASM
/**
 * Does nothing: an empty function that returns at once. Nothing in the build references it.
 */
extern "C" void func_0019BFE0(void) {

}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", update3DPositions__17cFEStateCharEquip);
#ifdef SKIP_ASM
// Places the character, the board beside them and the camera. Choosing a board brings it to the front, the character
// behind it; both glide there, a fifth of the way each frame.
// FAKEMATCH: identical arms `if (this) { state = 2; } else { state = 2; }` in the state-3 arrival test (cross-jumping
// merges them after
// reload; before that they lengthen yaw's live range from 166 to 169 insns, so global-alloc ranks the 0.0174533 constant above yaw and
// they take retail's fs3/fs4); plain form 99.95%. Byte-identical and behaves like the plain form; landed marked under
// the 2026-11-14 ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
void cFEStateCharEquip::update3DPositions()
{
    cFERider* rider = SSXApp->RealFE->mRiderManager.getHuman1(mUserNum);
    if (rider->isLoaded()) {
        tPose pose;
        float zoom = mZoom;
        float panOffset = mPan * zoom * 65.0f;
        float zoomOffset = zoom * 320.0f;
        float rotation = mPlayerRotation;
        int cameraState = mCameraState;
        if (cameraState == kCameraRider) {
            t4Vector pos;
            pos.w = 1.0f;
            pos.x = -105.0f;
            pos.y = zoomOffset + -100.0f;
            pos.z = panOffset + -80.0f;
            mCharPos = pos;
            pos.x = 265.75f;
            pos.y = -1073.5f;
            pos.z = -232.0f;
            mBoardPos = pos;
        } else if (cameraState == kCameraBoard) {
            t4Vector pos;
            pos.x = -250.0f;
            pos.y = -650.0f;
            pos.z = -215.0f;
            pos.w = 1.0f;
            mCharPos = pos;
            pos.x = -100.0f;
            pos.y = 45.0f;
            pos.z = 15.0f;
            mBoardPos = pos;
        } else if (cameraState == kCameraToBoard) {
            t4Vector charGoal;
            t4Vector boardGoal;
            charGoal.x = -250.0f;
            charGoal.y = -650.0f;
            charGoal.z = -215.0f;
            charGoal.w = 1.0f;
            boardGoal.x = -100.0f;
            boardGoal.y = 45.0f;
            boardGoal.z = 15.0f;
            boardGoal.w = 1.0f;
            t4Vector charGap = charGoal - mCharPos;
            t4Vector boardGap = boardGoal - mBoardPos;
            mCharPos += charGap * 0.2f;
            mBoardPos += boardGap * 0.2f;
            if (Vec4Dot(boardGap, boardGap) < 0.2f) {
                if (this) { // FAKEMATCH: identical arms, see header
                    mCameraState = kCameraBoard;
                } else {
                    mCameraState = kCameraBoard;
                }
            }
        } else if (cameraState == kCameraToRider) {
            t4Vector charGoal;
            t4Vector boardGoal;
            charGoal.x = -105.0f;
            charGoal.y = zoomOffset + -100.0f;
            charGoal.z = panOffset + -80.0f;
            charGoal.w = 1.0f;
            boardGoal.x = 265.75f;
            boardGoal.y = -1073.5f;
            boardGoal.z = -232.0f;
            boardGoal.w = 1.0f;
            t4Vector charGap = charGoal - mCharPos;
            t4Vector boardGap = boardGoal - mBoardPos;
            mCharPos += charGap * 0.2f;
            mBoardPos += boardGap * 0.2f;
            if (Vec4Dot(charGap, charGap) < 0.2f) {
                mCameraState = kCameraRider;
            }
        }
        pose.Q.x = 0.0f;
        pose.Q.w = 1.0f;
        pose.Q.y = 0.0f;
        pose.Q.z = 0.0f;
        pose.P = mCharPos;
        float zero = 0.0f;
        pose.Q = pose.Q * AxisAngle(t4vect_XAxis, zero);
        pose.Q = pose.Q * AxisAngle(t4vect_YAxis, zero);
        pose.Q = pose.Q * AxisAngle(t4vect_ZAxis, deg2rad(rotation + 80.0f));
        rider->setPose(pose);
        pose.P = mBoardPos;
        pose.Q.w = 1.0f;
        pose.Q.x = zero;
        pose.Q.y = zero;
        pose.Q.z = zero;
        mBoardRotation += 1.0f;
        if (mBoardRotation >= 360.0f) {
            mBoardRotation -= 360.0f;
        }
        pose.Q = pose.Q * AxisAngle(t4vect_ZAxis, deg2rad(245.0f));
        pose.Q = pose.Q * AxisAngle(t4vect_YAxis, deg2rad(320.0f));
        pose.Q = pose.Q * AxisAngle(t4vect_XAxis, deg2rad(mBoardRotation + 90.0f));
        rider->setBoardPose(pose);
    }
    cFE* frontEnd = SSXApp->RealFE;
    t4Vector camPos;
    t4Vector camTarget;
    camPos.x = -110.0f;
    camPos.y = 394.0f;
    camPos.z = 0.0f;
    camPos.w = 1.0f;
    camTarget.x = -35.0f;
    camTarget.y = 0.0f;
    camTarget.z = 0.0f;
    camTarget.w = 1.0f;
    frontEnd->mCamera.setupCamWithPosAndTarget(camPos, camTarget);
    frontEnd->mCamera.View = deg2rad(25.0f);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", openBuyPopup__17cFEStateCharEquipP10tBEBoltDef);
#ifdef SKIP_ASM
void cFEStateCharEquip::openBuyPopup(tBEBoltDef* item)
{
    cUIStateBuyPopup* popup = new ("cUIStateBuyPopup", 0, 0) cUIStateBuyPopup(mpEngine, this, mUserNum);
    const char* name = item->name;
    int cost = item->getCost();
    popup->mInfo.initBuyBolt(name, cost, mMoneyAvailable);
    mpEngine->mStateStack.pushPopup(popup);
}
#endif
