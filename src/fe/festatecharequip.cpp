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
#include "animation/rideranimbase.h"
#include "be/beintbolt.h"
#include "be/beintecon.h"
#include "be/beintplayer.h"
#include "fe/fecustom.h"
#include "ui/uiscreen.h"
#include "be/belibrary.h"
#include "ealib/mem.h"
#include "fe/ovstate.h"
#include "main/all_in_one_main.h"

//100%
INCLUDE_ASM("fe/festatecharequip", getDollarString);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern char getDollarString_FinalString[];

struct sOptions_8AF0 {
    unsigned int pad0 : 22;
    unsigned int moneyFormat : 3;   // 0 = "$ 1,000", 2 = "$ 1.000", 1/3 = "1 000 $"
    unsigned int pad1 : 7;
    int data[0x288 / 4 - 1];
};
extern sOptions_8AF0 cBEOptionInterface_mOption_8AF0 __asm__("cBEOptionInterface_mOption");

// The option block as the options interface's inline getOptions returns it (a copy of the static mOption).
static inline sOptions_8AF0 Options_8AF0()
{
    return cBEOptionInterface_mOption_8AF0;
}

/**
 * Formats a money amount with the currency sign and thousands separator chosen in the options.
 *
 * Money format 0 gives "$ 1,234", 2 gives "$ 1.234", and 1 and 3 give "1 234 $". Negative amounts get a '-'.
 * The text is built in the static buffer getDollarString_FinalString, which the next call overwrites.
 *
 * @param amount  the amount ([O] char* getDollarString(int value))
 * @return the formatted string
 */
// Formats a money amount with the currency sign and thousands separator chosen in the options.
extern "C" const char* getDollarString(int amount)
{
    int prefix = 1;
    char sep = ' ';
    char n;
    cBE::getBE()->getInterface(4);    // the options interface (its getOptions reads the static block)
    switch (Options_8AF0().moneyFormat) {
    case 0:
        sep = ',';
        break;
    case 1:
        prefix = 0;
        break;
    case 2:
        sep = '.';
        break;
    case 3:
        prefix = 0;
        break;
    }
    n = 0;
    if (prefix) {
        getDollarString_FinalString[0] = '$';
        getDollarString_FinalString[1] = ' ';
        n = 2;
    }
    if (amount < 0) {
        getDollarString_FinalString[n++] = '-';
        amount = -amount;
    }
    char valueStr[32];
    sprintf(valueStr, "%d", amount);
    char len = strlen(valueStr);
    char i;
    for (i = 0; i != len; i++) {
        getDollarString_FinalString[n++] = valueStr[i];
        char left = len - i - 1;
        if (left != 0 && left % 3 == 0)
            getDollarString_FinalString[n++] = sep;
    }
    if (!prefix) {
        getDollarString_FinalString[n++] = ' ';
        getDollarString_FinalString[n++] = '$';
    }
    getDollarString_FinalString[n] = 0;
    return getDollarString_FinalString;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", compareEquipItems);
#ifdef SKIP_ASM
/**
 * Compares two item pointers for qsort, ordering them by the signed short at +0xA of the items they point to,
 * ascending.
 *
 * Both arguments (@p self, @p other) point at array elements, each a pointer to an item. cFEStateCharEquip_buildItemList passes it to
 * qsort to sort its list of equipment item pointers.
 *
 * @param other  the second element
 * @return the first item's key minus the second's
 */
extern "C" int compareEquipItems(void* self, void* other)
{
    void* lhs = *(void**)self;
    void* rhs = *(void**)other;
    return *(short*)((char*)lhs + 0xa) - *(short*)((char*)rhs + 0xa);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_cFEStateCharEquip);
#ifdef SKIP_ASM
extern "C" void* cUIState_cUIState(void* self);
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void MEM_fill(void* dst, unsigned int value, int size);
extern "C" int cUITextureBank_getElementByHashname(void* list, int hash);

static inline cTextureElement* Find_8DB8(cUIEngine* mgr, int hash)
{
    return (cTextureElement*)cUITextureBank_getElementByHashname(&mgr->mTextureBank, hash);
}

#if RETAIL_VTABLES
/**
 * Constructs the equip-gear state for a user in store (buy) or inventory (equip) mode.
 *
 * Sets state id 0xE, the two preview positions (mCharPos, mBoardPos), the user's controller bits, the character
 * (mCharID), the mode (mEquipMode), money (mMoneyAvailable) and equip points (mCurrentPolyCount,
 * cBEBoltInterface_getUsedEquipPoints); clears the widget pointers and the category stack (root -1), finds the dollar
 * and checkbox texture elements and sets the user's FE rider to the character (cFERiderManager_setHumanCharacter).
 *
 * With a store or a mode switch, mStoreNum is the last hub's peak (2 for kLOCATION_HUB_C / _D, 3 for
 * kLOCATION_HUB_E, else 1), otherwise -1. Builds the root item list (cFEStateCharEquip_buildItemList) and loads the
 * character's icon file into the FE file cache (slot kept in mIconsFileIndex).
 *
 * @param mem  the state being constructed (this)
 * @param owner  the UI engine (On Tour pEngine)
 * @param team  the user number (On Tour userNum)
 * @param inStore  nonzero to open in store mode (buying), zero for the inventory (equipping)
 * @param canSwitchMode  nonzero when the option button may switch between the two modes (kept in mCanSwitchMode)
 * @return the constructed state
 */
extern "C" void* cFEStateCharEquip_cFEStateCharEquip(cFEStateCharEquip* mem, cUIEngine* owner, signed char team, int inStore, int canSwitchMode)
{
    cFEStateCharEquip* self = mem;
    cUIState_cUIState(self);
    VPTR_OF(cListNode, self) = cFEStateCharEquip_vtbl;
    self->mCharPos.x = -105.0f;
    self->mCharPos.y = -100.0f;
    self->mCharPos.z = -80.0f;
    self->mCharPos.w = 1.0f;
    self->mBoardPos.x = 265.75f;
    self->mBoardPos.y = -1073.5f;
    self->mBoardPos.z = -232.0f;
    self->mBoardPos.w = 1.0f;
    self->mHashName = 0xE;
    self->mUserNum = team;
    self->mCtrlBits = ((cFECustom*)self->mpEngine->mpCustom)->getPlayerCtrlMask(team);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    self->mCharID = player->getPlayerCharID(self->mUserNum);
    if (inStore != 0) {
        self->mEquipMode = cFEStateCharEquip::kEquipModeStore;
    } else {
        self->mEquipMode = cFEStateCharEquip::kEquipModeInventory;
    }
    self->mNumItems = 0;
    self->mLargePreviewFileName[0] = 0;
    self->mIconsLoaded = 0;
    self->mpTitleText = 0;
    self->mpHelpText = 0;
    self->mpButtonHelpText = 0;
    self->mpButtonHelpIcon = 0;
    self->mpHeading = 0;
    self->mpMenu = 0;
    self->mpMoneyGroup = 0;
    self->mpBank = 0;
    self->mpCost = 0;
    self->mpPointsGroup = 0;
    self->mpPointsBar = 0;
    self->mpPointsBarValue = 0;
    self->mpPointsCost = 0;
    self->mBoardRotation = 0;
    self->mLargePreviewDelay = -1;
    self->mIconsFileIndex = -1;
    self->mIconTextureID = -1;
    self->mPreviewTextureFileIndex = -1;
    self->mPreviewTextureID = -1;
    self->mOldPreviewTextureID = -1;
    self->mCameraState = 1;
    MEM_fill(self->mCategoryStack, kBolt_None, 80);
    self->mCurrentStackPos = 0;
    for (int i = 0; i < 6; i++) {
        self->mpBoltNameWidgets[i] = 0;
        self->mpBoltCheckWidgets[i] = 0;
        self->mRowPoints[i] = -99999;
    }
    self->mpSmallIconPreviewGroup = 0;
    self->mpSmallBoltIcon = 0;
    self->mpLargePreview = 0;
    {
        cUIEngine* mgr = self->mpEngine;
        self->mpGreenDollarSignElem = Find_8DB8(mgr, GetHashValue32("dollargreen"));
    }
    {
        cUIEngine* mgr = self->mpEngine;
        self->mpRedDollarSignElem = Find_8DB8(mgr, GetHashValue32("dollarred"));
    }
    {
        cUIEngine* mgr = self->mpEngine;
        self->mpCheckMarkElem = Find_8DB8(mgr, GetHashValue32("checkbox"));
    }
    {
        cUIEngine* mgr = self->mpEngine;
        self->mpEmptyBoxElem = Find_8DB8(mgr, GetHashValue32("empty box"));
    }
    self->mpPlusElem = 0;
    SSXApp->RealFE->mRiderManager.setHumanCharacter(self->mUserNum, self->mCharID, 1);
    self->mMoneyAvailable = ((cBEEconInterface*)cBE::getBE()->getInterface(11))->getMoney(
            self->mUserNum, self->mCharID);
    cBEBoltInterface* shop = (cBEBoltInterface*)cBE::getBE()->getInterface(9);
    shop->storeVisibleFlags(self->mUserNum, self->mCharID);
    self->mCurrentPolyCount = shop->getUsedEquipPoints(self->mUserNum, self->mCharID);
    self->mCanSwitchMode = canSwitchMode;
    if (inStore != 0 || canSwitchMode != 0) {
        switch (player->getLastHub(cBELibrary_getRiderIndex(self->mUserNum))) {
        case kLOCATION_HUB_A:
            self->mStoreNum = 1;
            break;
        case kLOCATION_HUB_B:
            self->mStoreNum = 1;
            break;
        case kLOCATION_HUB_C:
            self->mStoreNum = 2;
            break;
        case kLOCATION_HUB_D:
            self->mStoreNum = 2;
            break;
        case kLOCATION_HUB_E:
            self->mStoreNum = 3;
            break;
        default:
            self->mStoreNum = 1;
            break;
        }
    } else {
        self->mStoreNum = -1;
    }
    cFEStateCharEquip_buildItemList(self, kBolt_None);
    char* name = shop->getBigIconFileName(self->mCharID);
    self->mIconsFileIndex =
        cFEBoltFileManager_requestFile(SSXApp->RealFE->mBoltFileManager, self->mCharID, name, 9, 1, 0);
    return self;
}
#else
/**
 * Constructs the equip-gear state for a user in store (buy) or inventory (equip) mode.
 *
 * Sets the two preview positions (mCharPos, mBoardPos), state id 0xE, the user's controller bits, the character
 * (mCharID), the mode (mEquipMode), money (mMoneyAvailable) and equip points (mCurrentPolyCount,
 * cBEBoltInterface_getUsedEquipPoints); clears the widget pointers and the category stack (root -1), finds the dollar
 * and checkbox texture elements and sets the user's FE rider to the character (cFERiderManager_setHumanCharacter).
 *
 * With a store or a mode switch, mStoreNum is the last hub's peak (2 for kLOCATION_HUB_C / _D, 3 for
 * kLOCATION_HUB_E, else 1), otherwise -1. Builds the root item list (cFEStateCharEquip_buildItemList) and loads the
 * character's icon file into the FE file cache (slot kept in mIconsFileIndex).
 *
 * @param owner  the UI engine (On Tour pEngine)
 * @param team  the user number (On Tour userNum)
 * @param inStore  nonzero to open in store mode (buying), zero for the inventory (equipping)
 * @param canSwitchMode  nonzero when the option button may switch between the two modes (kept in mCanSwitchMode)
 */
cFEStateCharEquip::cFEStateCharEquip(cUIEngine* owner, signed char team, int inStore, int canSwitchMode)
    : cFEState(owner)
{
    mCharPos.x = -105.0f;
    mCharPos.y = -100.0f;
    mCharPos.z = -80.0f;
    mCharPos.w = 1.0f;
    mBoardPos.x = 265.75f;
    mBoardPos.y = -1073.5f;
    mBoardPos.z = -232.0f;
    mBoardPos.w = 1.0f;
    mHashName = 0xE;
    mUserNum = team;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(team);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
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
    mIconTextureID = -1;
    mPreviewTextureFileIndex = -1;
    mPreviewTextureID = -1;
    mOldPreviewTextureID = -1;
    mCameraState = 1;
    MEM_fill(mCategoryStack, kBolt_None, 80);
    mCurrentStackPos = 0;
    for (int i = 0; i < 6; i++) {
        mpBoltNameWidgets[i] = 0;
        mpBoltCheckWidgets[i] = 0;
        mRowPoints[i] = -99999;
    }
    mpSmallIconPreviewGroup = 0;
    mpSmallBoltIcon = 0;
    mpLargePreview = 0;
    mpGreenDollarSignElem = Find_8DB8(mpEngine, GetHashValue32("dollargreen"));
    mpRedDollarSignElem = Find_8DB8(mpEngine, GetHashValue32("dollarred"));
    mpCheckMarkElem = Find_8DB8(mpEngine, GetHashValue32("checkbox"));
    mpEmptyBoxElem = Find_8DB8(mpEngine, GetHashValue32("empty box"));
    mpPlusElem = 0;
    SSXApp->RealFE->mRiderManager.setHumanCharacter(mUserNum, mCharID, 1);
    mMoneyAvailable = ((cBEEconInterface*)cBE::getBE()->getInterface(11))->getMoney(mUserNum, mCharID);
    cBEBoltInterface* shop = (cBEBoltInterface*)cBE::getBE()->getInterface(9);
    shop->storeVisibleFlags(mUserNum, mCharID);
    mCurrentPolyCount = shop->getUsedEquipPoints(mUserNum, mCharID);
    mCanSwitchMode = canSwitchMode;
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
        mStoreNum = -1;
    }
    cFEStateCharEquip_buildItemList(this, kBolt_None);
    char* name = shop->getBigIconFileName(mCharID);
    mIconsFileIndex =
        cFEBoltFileManager_requestFile(SSXApp->RealFE->mBoltFileManager, mCharID, name, 9, 1, 0);
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's constructor under its C name, for the C callers (the front end's state factories).
 *
 * @param mem            the state's memory
 * @param owner          the UI engine
 * @param team           the user number
 * @param inStore        nonzero to open in store mode
 * @param canSwitchMode  nonzero when the option button may switch modes
 * @return the state (@p mem)
 */
extern "C" void* cFEStateCharEquip_cFEStateCharEquip(cFEStateCharEquip* mem, cUIEngine* owner, signed char team,
        int inStore, int canSwitchMode)
{
    return new (mem) cFEStateCharEquip(owner, team, inStore, canSwitchMode);
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("fe/festatecharequip", _$_17cFEStateCharEquip);
#ifdef SKIP_ASM
extern "C" void cFEBoltFileManager_releaseFile(cFEBoltFileManager* self, int bank, int i);
extern "C" void cFEStateCharEquip_cancelLargePreviewLoad(cFEStateCharEquip* self);


static inline void releaseK199148(int id)
{
    if (id >= 0) {
        GrMan->RemoveTexture(id);
    }
}

/**
 * Destroys the equip-gear state: frees its icon file and preview textures; its cFEState and cUIState parts do the rest
 * and free it when asked.
 *
 * Releases the icon file (mIconsFileIndex) from the FE file cache and the textures mIconTextureID, mPreviewTextureID
 * and mOldPreviewTextureID through the graphics manager (vtable slot 50, RemoveTexture), and cancels a pending
 * large-preview load (cancelLargePreviewLoad).
 */
cFEStateCharEquip::~cFEStateCharEquip()
{
    if (mIconsFileIndex >= 0) {
        ((cFEBoltFileManager*)SSXApp->RealFE->mBoltFileManager)->releaseFile(mCharID, mIconsFileIndex);
        mIconsFileIndex = -1;
    }
    releaseK199148(mIconTextureID);
    mIconTextureID = -1;
    cancelLargePreviewLoad();
    releaseK199148(mPreviewTextureID);
    releaseK199148(mOldPreviewTextureID);
    mPreviewTextureID = -1;
    mOldPreviewTextureID = -1;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_onCreateScreen);
#ifdef SKIP_ASM
extern "C" void cFEStateCharEquip_update3DPositions(cFEStateCharEquip* self);

/**
 * Opens the equip-gear screen ("12equ_char") and poses the user's FE rider for it.
 *
 * Puts the rider's draw layer (+0xC2C) at 0x11 and clears its +0xCCC; when its character id is below 10 and
 * its model is ready (+0xCB4, +0xCB8), restarts its animation with animation 0x1B2. Resets the zoom (0xAA4)
 * and turn (0xAAC) to 0 and the pan (0xAA8) to -1, places the camera and models (cFEStateCharEquip_update3DPositions) and switches
 * the front-end sound-bank mode to 2.
 */
void cFEStateCharEquip::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("12equ_char"), 0);
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cFERider* feRider = SSXApp->RealFE->mRiderManager.getHuman1(mUserNum);
    feRider->mDrawLayer = 17;
    feRider->mAnimateBoard = 0;
    int ok = *(unsigned int*)feRider < 10 && feRider->mDoneLoadingTextures != 0 && feRider->mCompiledModel != 0;
    if (ok) {
        void* anim = feRider->mpRiderAnim;
        if (anim != 0) {
            ((cRiderAnimBase*)anim)->reset();
            ((cRiderAnimBase*)anim)->play(434, false, -1.0f);
        }
    }
    mZoom = 0.0f;
    mPlayerRotation = 0.0f;
    mPan = -1.0f;
    update3DPositions();
    cAudioInterface_bxAudio()->SetFrontEndMusicMode(2);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_onDestroyScreen);
#ifdef SKIP_ASM
/**
 * Takes the user's FE rider off the draw layers (mDrawLayer = -1), then destroys the screens like the base state.
 *
 * The rider is left alone when SSXApp->RealFE is null; cUIState_onDestroyScreen() does the rest.
 */
void cFEStateCharEquip::onDestroyScreen()
{
    cFE* mgr = SSXApp->RealFE;
    if (((char*)mgr) != 0) {
        cFERider* feRider = mgr->mRiderManager.getHuman1(mUserNum);
        *(unsigned int*)&feRider->mDrawLayer = 0xFFFFFFFF;
    }
    // retail calls cUIState::onDestroyScreen directly (not virtually)
    cUIState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_onGainFocus);
#ifdef SKIP_ASM
extern "C" void cFEStateCharEquip_initStorePreview(cFEStateCharEquip* self);
extern "C" void cFEStateCharEquip_initInventoryPreview(cFEStateCharEquip* self);
extern "C" void cFEStateCharEquip_updatePolyBar(cFEStateCharEquip* self);
extern "C" void cFEStateCharEquip_updatePolyEquipPreviewBar(cFEStateCharEquip* self, int a1);
extern "C" void cFEStateCharEquip_redrawRows(cFEStateCharEquip* self, int a1, int a2);

/**
 * Gives the equip-gear state focus: sets up its mode's widgets, the points bars and the item rows.
 *
 * Runs cFEStateCharEquip_initStorePreview() in store mode (0xC8 set; probably On Tour initStorePreview) or cFEStateCharEquip_initInventoryPreview()
 * otherwise (initInventoryPreview), then the points bar (cFEStateCharEquip_updatePolyBar) and the equip preview bar with no
 * extra cost (cFEStateCharEquip_updatePolyEquipPreviewBar), redraws the rows with a scroll reset (cFEStateCharEquip_redrawRows) and runs
 * cFEState_onGainFocus().
 *
 * @param pPrevState  the state that had focus before, passed on to cFEState_onGainFocus()
 */
void cFEStateCharEquip::onGainFocus(cUIState* pPrevState)
{
    bool inStore = mEquipMode == cFEStateCharEquip::kEquipModeStore;
    if (inStore) {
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
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_onLoseFocus);
#ifdef SKIP_ASM
extern "C" void cFERider_setVisible(cFERider* rider, int a1);

/**
 * Clears two flags of the front-end rider record this equip screen works on when the screen loses focus.
 *
 * The record is entry +0x44 (a signed char rider index) of the 0xCE0-byte records at SSXApp->RealFE +
 * 0xB0 (cFERiderManager_getHuman1); cFERider_setVisible(record, 0) zeroes its words at +0xCC4 and +0xCC8.
 */
void cFEStateCharEquip::onLoseFocus(cUIState*)
{
    SSXApp->RealFE->mRiderManager.getHuman1(mUserNum)->setVisible(0);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_onWidgetCreate);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "vtable.h"

// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align).




// Hides a row widget (cUIThing::setVisible(0), slot 9) by hand: as a real virtual call in the row loop below, g++
// keeps the rows' addresses differently (loop induction variables) from retail.
static inline void hideRow_FE(cUIThing* row)
{
    row->setVisible(0);
}

static inline bool inStore_FE(cFEStateCharEquip* state)
{
    return state->mEquipMode == 1;
}

/**
 * Keeps the equip-gear screen's widgets as they are created and sets their first text and visibility.
 *
 * Each named widget goes to its On Tour member slot (0x48 title to 0x88 large preview). The title says
 * kT_CMNBuyGear in store mode, else kT_CMNEquipGear; the switch-mode button text and icon ("btext5", "ps2sq",
 * "xby", "ngcy") name the other mode, or hide when the mode cannot switch (0xAE4). "heading" shows the root
 * (updateHeading(-1)), "MnuGroups" becomes a scrollable menu of the item count, the store totals show only in
 * store mode, and the points and preview widgets start hidden. Rows "1"-"6" (misc data 0-5) and
 * "check1"-"check6" are filled from the item list or hidden past its end.
 *
 * @param pWidget  the widget just created
 */
void cFEStateCharEquip::onWidgetCreate(cUIThing* pWidget)
{
    int id = pWidget->mHashName;
    if (id == GetHashValue32("title equip character")) {
        mpTitleText = (cUIText*)pWidget;
        if (inStore_FE(this)) {
            mpTitleText->setUnicodeStringByID(GetHashValue32("kT_CMNBuyGear"));
        } else {
            mpTitleText->setUnicodeStringByID(GetHashValue32("kT_CMNEquipGear"));
        }
    } else if (id == GetHashValue32("helptext")) {
        mpHelpText = (cUIText*)pWidget;
        mpHelpText->setVisible(0);
    } else if (id == GetHashValue32("btext5")) {
        mpButtonHelpText = (cUIText*)pWidget;
        if (mCanSwitchMode == 0) {
            mpButtonHelpText->setVisible(0);
        } else {
            if (inStore_FE(this)) {
                mpButtonHelpText->setUnicodeStringByID(GetHashValue32("kT_CMNEquipGear"));
            } else {
                mpButtonHelpText->setUnicodeStringByID(GetHashValue32("kT_CMNBuyGear"));
            }
        }
    } else if (id == GetHashValue32("ps2sq") || id == GetHashValue32("xby") || id == GetHashValue32("ngcy")) {
        mpButtonHelpIcon = (cUIIcon*)pWidget;
        if (mCanSwitchMode == 0) {
            mpButtonHelpIcon->setVisible(0);
        }
    } else if (id == GetHashValue32("heading")) {
        mpHeading = (cUIText*)pWidget;
        updateHeading(kBolt_None);
    } else if (id == GetHashValue32("MnuGroups")) {
        mpMenu = (cUIMenu*)pWidget;
        mpMenu->setScrollableMenu(mNumItems);
    } else if (id == GetHashValue32("buytotals")) {
        mpMoneyGroup = pWidget;
        if (!inStore_FE(this)) {
            mpMoneyGroup->setVisible(0);
        }
    } else if (id == GetHashValue32("1right")) {
        mpBank = (cUIText*)pWidget;
        updateBankWidget();
    } else if (id == GetHashValue32("2right")) {
        mpCost = (cUIText*)pWidget;
        mpCost->setAsciiString("");
    } else if (id == GetHashValue32("bolt01")) {
        mpSmallBoltIcon = (cUIIcon*)pWidget;
    } else if (id == GetHashValue32("barandpoints")) {
        mpPointsGroup = pWidget;
        mpPointsGroup->setVisible(0);
    } else if (id == GetHashValue32("overbar")) {
        mpPointsBar = pWidget;
        mpPointsBar->setVisible(0);
    } else if (id == GetHashValue32("overbar2")) {
        mpPointsEquipBar = pWidget;
        mpPointsEquipBar->setVisible(0);
    } else if (id == GetHashValue32("equip points")) {
        mpPointsBarValue = (cUIText*)pWidget;
    } else if (id == GetHashValue32("equip btm left")) {
        mpSmallIconPreviewGroup = pWidget;
        mpSmallIconPreviewGroup->setVisible(0);
    } else if (id == GetHashValue32("points")) {
        mpPointsCost = (cUIText*)pWidget;
        mpPointsCost->setAsciiString("");
    } else if (id == GetHashValue32("largeshape")) {
        mpLargePreview = (cUIIcon*)pWidget;
        mpLargePreview->setVisible(0);
    } else {
        for (int i = 0; i < 6; i++) {
            if (id == GetHashValue32(cFEStateCharEquip::slotWidgetNameTable[i])) {
                mpBoltNameWidgets[i] = (cUIText*)pWidget;
                pWidget->mMiscData = i;
                if (i < mNumItems) {
                    if (inStore_FE(this)) {
                        drawStoreRow(i);
                    } else {
                        drawInventoryRow(i);
                    }
                } else {
                    hideRow_FE(mpBoltNameWidgets[i]);
                }
                return;
            }
            if (id == GetHashValue32(cFEStateCharEquip::checkWidgetNameTable[i])) {
                mpBoltCheckWidgets[i] = (cUIIcon*)pWidget;
                if (i < mNumItems) {
                    if (inStore_FE(this)) {
                        drawStoreRow(i);
                    } else {
                        drawInventoryRow(i);
                    }
                } else {
                    hideRow_FE(mpBoltCheckWidgets[i]);
                }
                return;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_onPopupEvent);
#ifdef SKIP_ASM
extern "C" void cFEStateCharEquip_buySelectedItem(cFEStateCharEquip* self);
extern "C" void cFEStateCharEquip_updateBankWidget(cFEStateCharEquip* self);

/**
 * Hides the equip-gear state behind popups and buys the selected item when the buy popup closes with a yes.
 *
 * kONPOPUPCREATE (a popup opened) clears this state's visible bit (mAttrState bit 3) unless the popup is the buy
 * popup (state id cUIStateBuyPopup::kStateID). kONPOPUPDESTROY (popped) sets it again and, for the buy popup with
 * its result (+0x6C) set,
 * buys the item (cFEStateCharEquip_buySelectedItem), shows the new bank and redraws the rows when the item leaves the list
 * (cFEStateCharEquip_removeItem).
 *
 * @param widget  the popup state that sent the event
 * @param msg  the popup event (kONPOPUPCREATE opened, kONPOPUPDESTROY closed)
 */
void cFEStateCharEquip::onPopupEvent(cUIState* widget, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONPOPUPCREATE:
        if (widget->mHashName != cUIStateBuyPopup::kStateID) {
            mAttrState &= ~8;
        }
        break;
    case cUIState::kONPOPUPDESTROY:
        if (((mAttrState >> 3) & 1) == 0) {
            mAttrState |= 8;
        }
        if (widget->mHashName == cUIStateBuyPopup::kStateID && ((cUIStateBuyPopup*)widget)->mbAccept != 0) {
            this->buySelectedItem();
            updateBankWidget();
            if (removeItem(mpMenu->mScrollItemCurrent)) {
                this->redrawRows(0, 1);
            }
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_onUpdate);
#ifdef SKIP_ASM
extern "C" bool cFEBoltFileManager_isFileLoaded(cFEBoltFileManager* self, int a1, int a2);
extern "C" void cFEStateCharEquip_updatePreview(cFEStateCharEquip* self);
extern "C" void cFEStateCharEquip_updatePreviewLoad(cFEStateCharEquip* self);


/**
 * Updates the equip-gear state each frame: the icon file's arrival, the "loading text" and the preview loads.
 *
 * Runs the base update cUIState_onUpdate(); once the icon file (0xA64) is ready in the FE file cache, marks it
 * (0xA60) and refreshes the selected item's preview (cFEStateCharEquip_updatePreview). "loading text" shows in store mode while
 * a large preview is pending (0xA6C, 0x95C), otherwise until the FE rider's model is shown (+0xCC8). Then
 * cFEStateCharEquip_updatePreviewLoad() advances the preview load and cFEStateCharEquip_update3DPositions() places the camera and models.
 */
void cFEStateCharEquip::onUpdate()
{
    cUIState::onUpdate();
    if (mIconsLoaded == 0
        && ((cFEBoltFileManager*)SSXApp->RealFE->mBoltFileManager)->isFileLoaded(mCharID,
                         mIconsFileIndex)) {
        mIconsLoaded = 1;
        this->updatePreview();
    }
    cUIScreen* screen = (cUIScreen*)mScreens.first();
    cUIThing* obj = screen->getObjectByHashName(GetHashValue32("loading text"));
    if (obj != 0) {
        cFERider* feRider = SSXApp->RealFE->mRiderManager.getHuman1(mUserNum);
        int on = 0;
        int mode1 = mEquipMode == cFEStateCharEquip::kEquipModeStore;
        if (mode1) {
            if (mPreviewTextureFileIndex >= 0 || mLargePreviewDelay > 0)
                on = 1;
        } else {
            on = feRider->mVisible;
            on ^= 1;
        }
        obj->setVisible(on);
    }
    this->updatePreviewLoad();
    update3DPositions();
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_onInputBegin);
#ifdef SKIP_ASM
static inline int isMode1_9A38(cFEStateCharEquip* self)
{
    return self->mEquipMode == cFEStateCharEquip::kEquipModeStore;
}

static inline float clamp_9A38(float v, float lo, float hi)
{
    if (v >= lo)
        return MinOf(v, hi);
    return lo;
}

/**
 * Turns, zooms and pans the rider preview with the camera controls in inventory mode.
 *
 * Only outside store mode and in camera state kCameraRider or kCameraToRider (0xAE0): camera rotate adds 3 x
 * getCamRotate() degrees to the turn (0xAAC, kept in 0-360), zoom subtracts 0.1 x getCamZoom() from 0xAA4 (clamped to
 * 0..1) and pan 0.1 x getCamPan() from 0xAA8 (clamped to -1..1); these are cUIInput vtable slots 33-38.
 *
 * @param in  the controller input (cUIInput)
 * @return 1 when any camera control was used, otherwise 0
 */
bool cFEStateCharEquip::onInputBegin(cUIInput* in)
{
    int handled = 0;
    if (!isMode1_9A38(this)) {
    int mode = mCameraState;
    if (mode == cFEStateCharEquip::kCameraRider || mode == cFEStateCharEquip::kCameraToRider) {
    if (in->isCamRotate()) {
        mPlayerRotation += in->getCamRotate() * 3.0f;
        while (mPlayerRotation >= 360.0f)
            mPlayerRotation -= 360.0f;
        while (mPlayerRotation < 0.0f)
            mPlayerRotation += 360.0f;
        handled = 1;
    }
    if (in->isCamZoom()) {
        mZoom = clamp_9A38(mZoom + in->getCamZoom() * -0.1f, 0.0f, 1.0f);
        handled = 1;
    }
    if (in->isCamPan()) {
        mPan = clamp_9A38(mPan + in->getCamPan() * -0.1f, -1.0f, 1.0f);
        handled = 1;
    }
    }
    }
    return handled;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_onWidgetEvent);
#ifdef SKIP_ASM
extern "C" void cFEStateCharEquip_updateHeading(cFEStateCharEquip* self, int id);
extern "C" void cFEStateCharEquip_startLargePreviewLoad(cFEStateCharEquip* self, int a1);
extern "C" void cFEStateCharEquip_updateCharacterModel(cFEStateCharEquip* self);
extern "C" bool cFEStateCharEquip_toggleSelectedItem(cFEStateCharEquip* self);
extern "C" void cFEStateCharEquip_openBuyPopup(cFEStateCharEquip* self, tBEBoltDef* item);

static inline int isMode1_9C28(cFEStateCharEquip* self)
{
    return self->mEquipMode == cFEStateCharEquip::kEquipModeStore;
}

/**
 * Handles the item rows: opens a category, buys or equips an item, goes back up a category, or leaves.
 *
 * kONNEXT (accept) on row top + misc data: a category (flag 0x20) is pushed on the stack (0xD0, depth 0x120)
 * and listed, the boards category (3) easing the camera to the board (0xAE0 = kCameraToBoard); an item (flag 4) opens
 * the buy popup in store mode when the money covers its price x 10, or in the inventory is equipped or taken off
 * (cFEStateCharEquip_toggleSelectedItem) when the row's points fit the 3392 budget, then the bars and rider model are refreshed.
 *
 * kONPREV (back) lists the parent category (leaving boards eases back, 0xAE0 = kCameraToRider) or, at the root, sets
 * the FE rider's Customize speech request (mCustomized) and pushes getPrevState's state. kONGAINFOCUS (row focused)
 * starts a delayed large-preview load in store mode and refreshes the item preview.
 *
 * @param w  the row widget that sent the event; nothing happens when null
 * @param ev  the widget event (kONNEXT accept, kONPREV back, kONGAINFOCUS focused)
 */
void cFEStateCharEquip::onWidgetEvent(cUIThing* w, unsigned int ev)
{
    if (w == 0)
        return;
    switch (ev) {
    case cUIState::kONNEXT: {
        if (mpMenu == 0)
            return;
        int idx = mpMenu->mScrollItemOffset + w->mMiscData;
        if (idx >= mNumItems)
            return;
        tBEBoltDef* item = mpItems[idx];
        int id = item->id;
        if (item->flags & 0x20) {
            mCurrentStackPos++;
            updateHeading(id);
            mCategoryStack[mCurrentStackPos] = id;
            cFEStateCharEquip_buildItemList(this, id);
            this->redrawRows(1, 1);
            if (id == kBolt_boardGroup)
                mCameraState = kCameraToBoard;
            return;
        }
        if (!(item->flags & 4))
            return;
        if (isMode1_9C28(this)) {
            int cost = item->price;
            if (cost > 0)
                cost *= 10;
            if (mMoneyAvailable < cost)
                return;
            this->openBuyPopup(item);
            return;
        }
        cBEBoltInterface* iface = (cBEBoltInterface*)cBE::getBE()->getInterface(9);
        if (cFEStateCharEquip::polyLimit < mRowPoints[w->mMiscData] + mCurrentPolyCount)
            return;
        if (!this->toggleSelectedItem())
            return;
        mCurrentPolyCount = iface->getUsedEquipPoints(mUserNum, mCharID);
        this->redrawRows(0, 1);
        updatePolyBar();
        updatePolyEquipPreviewBar(mRowPoints[w->mMiscData]);
        updateCharacterModel();
        return;
    }
    case cUIState::kONPREV: {
        if (mCurrentStackPos > 0) {
            if (mCategoryStack[mCurrentStackPos] == kBolt_boardGroup)
                mCameraState = kCameraToRider;
            updateHeading(mCategoryStack[mCurrentStackPos - 1]);
            cFEStateCharEquip_buildItemList(this, mCategoryStack[mCurrentStackPos - 1]);
            this->redrawRows(1, 1);
        } else {
            cFERider* feRider = SSXApp->RealFE->mRiderManager.getHuman1(mUserNum);
            feRider->mSelected = 0;
            feRider->mCustomized = 1;
            cUIState* prevState = mpEngine->mpCustom->getPrevState(this, 0);
            if (prevState)
                mpEngine->mStateStack.push(prevState);
        }
        break;
    }
    case cUIState::kONGAINFOCUS:
        if (isMode1_9C28(this))
            startLargePreviewLoad(1);
        this->updatePreview();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_onWidgetMenu);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cFEStateCharEquip_switchEquipMode(cFEStateCharEquip* self);

static inline bool isMode_9F20(int m, int v)
{
    return m == v;
}

static inline bool hasFlag_9F20(tBEBoltDef* item, int f)
{
    return (item->flags & f) != 0;
}

/**
 * Answers the item menu's queries and buttons: row checks, scrolling, accept, back and mode switch.
 *
 * kISSELECTABLE is true for an item with flag 4 and kISHIGHLIGHTABLE for an existing row; kSCROLLUP and
 * kSCROLLDOWN redraw the rows and give 1. kONNEXT gives 0x101 for a category, any store item (its price test gives
 * 0x101 either way) or an inventory item whose points fit (row cost at 0xA78 plus 0xC4 at most 3392), else 0x110 (the
 * item's mSound[0]). kONPREVIOUS (back) steps the category depth (0x120) down and gives 1; kONOPTION switches the
 * mode (cFEStateCharEquip_switchEquipMode) when allowed (0xAE4) and gives 0x101, else 0x100; kONMISC gives 0x100.
 *
 * @param pMenu  the menu that sent the event (unused)
 * @param kind  the menu event (tUIMenuEvent)
 * @param idx  the row index for kISSELECTABLE and kISHIGHLIGHTABLE
 * @return a flag for kISSELECTABLE and kISHIGHLIGHTABLE, otherwise feedback bits (0x100 frame, 1 mSound[1], 0x10
 *           mSound[0])
 */
int cFEStateCharEquip::onWidgetMenu(cUIMenu* pMenu, unsigned int kind, unsigned int idx)
{
    switch (kind) {
    case cUIMenu::kSCROLLUP:
    case cUIMenu::kSCROLLDOWN:
        redrawRows(0, 0);
        return 1;
    case cUIMenu::kISSELECTABLE:
        if ((int)idx < mNumItems) {
            return hasFlag_9F20(mpItems[idx], 4);
        }
        return 0;
    case cUIMenu::kISHIGHLIGHTABLE:
        if (idx == 0 || mNumItems == 0 || (int)idx < mNumItems) return 1;
        return 0;
    case cUIMenu::kONNEXT: {
        cUIMenu* selected = mpMenu;
        int selIndex = selected->mScrollItemCurrent;
        if (selIndex < 0) return 272;
        if (selIndex < mNumItems) {
            tBEBoltDef* item = mpItems[selIndex];
            if (item->flags & 0x20) return 257;
            if (isMode_9F20(mEquipMode, cFEStateCharEquip::kEquipModeStore)) {
                int cost = item->price;
                if (cost > 0) cost *= 10;
                if (cost >= mMoneyAvailable) break;
                return 257;
            } else {
                if (cFEStateCharEquip::polyLimit >= mRowPoints[selIndex - selected->mScrollItemOffset]
                        + mCurrentPolyCount)
                    break;
            }
        }
        return 272;
    }
    case cUIMenu::kONPREVIOUS:
        if (mCurrentStackPos > 0) {
            mCurrentStackPos = mCurrentStackPos - 1;
            return 1;
        }
        break;
    case cUIMenu::kONOPTION:
        if (mCanSwitchMode != 0) {
            switchEquipMode();
            return 257;
        }
        return 0x100;
    case cUIMenu::kONMISC:
        return 0x100;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_getIconID);
#ifdef SKIP_ASM
extern "C" void* cFEBoltFileManager_getFileDataValue(cFEBoltFileManager* self, int bank, int slotIndex);
extern "C" void SHAPE_name(void* pkg, int i, char* name);

/**
 * Finds an icon in the character's loaded icon package and returns its texture.
 *
 * Needs the icon package loaded (+0xA60) and present in the file manager (cFEBoltFileManager_getFileDataValue with the character's bank +0xBC
 * and file +0xA64). Compares each image's name, cut to 4 characters, with @p name; on a match creates the icon texture
 * (graphics manager vtable entry 46, kind "icon") into +0xA68 the first time, or reloads that texture with the image
 * (entry 48). All icons share that one texture.
 *
 * @param name  the icon name
 * @return the texture id (+0xA68), or -1 when the package is not loaded or has no such image
 */
int cFEStateCharEquip::getIconID(const char* name)
{
    if (mIconsLoaded == 0)
        return -1;
    SHAPEFILE* pkg = (SHAPEFILE*)((cFEBoltFileManager*)SSXApp->RealFE->mBoltFileManager)->getFileDataValue(
            mCharID, mIconsFileIndex);
    if (pkg == 0)
        return -1;
    int n = pkg->num;
    int i;
    for (i = 0; i < n; i++) {
        char nm[16];
        SHAPE_name(pkg, i, nm);
        nm[4] = 0;
        if (strcmp(nm, name) == 0) {
            // ORIGINAL-PTR: a shape file's table holds each shape's byte offset from the start of the file (a file
            // blob)
            const SHAPE* shape = (const SHAPE*)((char*)pkg + pkg->tbl[i].offset);
            int id = mIconTextureID;
            if (id == kNoTextureID) {
                cPS2GraphicsMan* ps2GraphicsMan = GrMan;
                mIconTextureID = ps2GraphicsMan->AddTexture(shape, "icon", 0, 1, -1);
            } else {
                cPS2GraphicsMan* ps2GraphicsMan = GrMan;
                ps2GraphicsMan->SetNewTextureData(id, shape, 1);
            }
            return mIconTextureID;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_updateIconTexturesLoad);
#ifdef SKIP_ASM
/**
 * Marks the icon package loaded once its file is ready and refreshes the item preview.
 *
 * When +0xA60 is clear and the file manager reports the icon file ready (cFEBoltFileManager_isFileLoaded on +0xBC, +0xA64), sets +0xA60
 * and calls cFEStateCharEquip_updatePreview. No call site was found in the asm.
 */
void cFEStateCharEquip::updateIconTexturesLoad()
{
    if (mIconsLoaded == 0
        && ((cFEBoltFileManager*)SSXApp->RealFE->mBoltFileManager)->isFileLoaded(mCharID,
                         mIconsFileIndex)) {
        mIconsLoaded = 1;
        this->updatePreview();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_initInventoryPreview);
#ifdef SKIP_ASM
/**
 * Sets the equip screen up for the inventory.
 *
 * Titles it kT_CMNEquipGear (+0x48), hides the money group (+0x60) and the large preview (+0x88), shows the small icon
 * preview group (+0x80), shows the user's front-end rider (cFERider_setVisible with 1) and sets the camera state (+0xAE0) to
 * 1.
 */
void cFEStateCharEquip::initInventoryPreview()
{
    if (mpTitleText != 0) {
        mpTitleText->setUnicodeStringByID(GetHashValue32("kT_CMNEquipGear"));
    }
    cUIThing* widget = mpMoneyGroup;
    if (((char*)widget) != 0) {
        widget->setVisible(0);
    }
    widget = (cUIThing*)mpLargePreview;
    if (((char*)widget) != 0) {
        widget->setVisible(0);
    }
    widget = (cUIThing*)mpSmallIconPreviewGroup;
    if (((char*)widget) != 0) {
        widget->setVisible(1);
    }
    SSXApp->RealFE->mRiderManager.getHuman1(mUserNum)->setVisible(1);
    mCameraState = 1;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_initStorePreview);
#ifdef SKIP_ASM
/**
 * Sets the equip screen up for the store.
 *
 * Titles it kT_CMNBuyGear (+0x48), hides the small icon preview group (+0x80) and the points group (+0x6C), hides the
 * user's front-end rider and shows the money group (+0x60).
 */
void cFEStateCharEquip::initStorePreview()
{
    if (mpTitleText != 0) {
        mpTitleText->setUnicodeStringByID(GetHashValue32("kT_CMNBuyGear"));
    }
    cUIThing* widget = mpSmallIconPreviewGroup;
    if (((char*)widget) != 0) {
        widget->setVisible(0);
    }
    widget = (cUIThing*)mpPointsGroup;
    if (((char*)widget) != 0) {
        widget->setVisible(0);
    }
    SSXApp->RealFE->mRiderManager.getHuman1(mUserNum)->setVisible(0);
    widget = (cUIThing*)mpMoneyGroup;
    if (((char*)widget) != 0) {
        widget->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_switchEquipMode);
#ifdef SKIP_ASM
static inline int isDetailK19A3D0(cFEStateCharEquip* self)
{
    return self->mEquipMode == 1;
}

/**
 * Switches the equip screen between the inventory (mode 0) and the store (mode 1) and lists the root category again.
 *
 * Flips +0xC8, sets the screen up for the new mode (cFEStateCharEquip_initInventoryPreview or cFEStateCharEquip_initStorePreview) and labels the button help (+0x50)
 * with the other mode (kT_CMNBuyGear in the inventory, kT_CMNEquipGear in the store). Then empties the category stack
 * (depth +0x120 = 0, the 80 bytes at +0xD0 filled with kBolt_None), updates the heading and rebuilds and redraws the
 * list (cFEStateCharEquip_buildItemList, cFEStateCharEquip_redrawRows with 1, 1).
 */
void cFEStateCharEquip::switchEquipMode()
{
    if (isDetailK19A3D0(this)) {
        mEquipMode = 0;
        initInventoryPreview();
        if (mpButtonHelpText != 0) {
            mpButtonHelpText->setUnicodeStringByID(GetHashValue32("kT_CMNBuyGear"));
        }
    } else {
        mEquipMode = 1;
        initStorePreview();
        if (mpButtonHelpText != 0) {
            mpButtonHelpText->setUnicodeStringByID(GetHashValue32("kT_CMNEquipGear"));
        }
    }
    mCurrentStackPos = 0;
    MEM_fill(&mCategoryStack[0], kBolt_None, 80);
    updateHeading(kBolt_None);
    cFEStateCharEquip_buildItemList(this, kBolt_None);
    this->redrawRows(1, 1);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_cancelLargePreviewLoad);
#ifdef SKIP_ASM
/**
 * Cancels the pending large-preview load.
 *
 * Releases the queued preview file (+0xA6C, cFEBoltFileManager_releaseFile) if any, clears the file name (+0x960) and sets +0xA6C and
 * the delay (+0x95C) to -1.
 */
void cFEStateCharEquip::cancelLargePreviewLoad()
{
    int idx = mPreviewTextureFileIndex;
    if (idx >= 0) {
        ((cFEBoltFileManager*)SSXApp->RealFE->mBoltFileManager)->releaseFile(mCharID, idx);
    }
    mLargePreviewFileName[0] = 0;
    mPreviewTextureFileIndex = -1;
    mLargePreviewDelay = -1;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_startLargePreviewLoad);
#ifdef SKIP_ASM
/**
 * Starts loading the large preview of the selected item after a delay.
 *
 * Cancels the previous load (cFEStateCharEquip_cancelLargePreviewLoad), releases the old preview texture (+0xA74) and moves the current one
 * (+0xA70) there. For a selected row with a name (+0x30) sets the delay (+0x95C: 20 frames when @p flag is set, else 1)
 * and builds the file name at +0x960 as "%s_%s%s": the character's file name (cBEBoltInterface_getBigIconFileName) without the character
 * before its '.', the item name from its first digit, and the extension. The name buffer is both the destination and
 * the first source of that sprintf.
 *
 * @param flag  nonzero for the longer delay
 */
void cFEStateCharEquip::startLargePreviewLoad(int flag)
{
    if (mpMenu == 0)
        return;
    cancelLargePreviewLoad();
    releaseK199148(mOldPreviewTextureID);
    mOldPreviewTextureID = mPreviewTextureID;
    mPreviewTextureID = -1;
    int idx = mpMenu->mScrollItemCurrent;
    if (idx < 0)
        return;
    if (idx >= mNumItems)
        return;
    const char* namePart = mpItems[idx]->pictureName;
    if (namePart == 0)
        return;
    if (flag)
        mLargePreviewDelay = 20;
    else
        mLargePreviewDelay = 1;
    char* buf = mLargePreviewFileName;
    char* fileName = ((cBEBoltInterface*)cBE::getBE()->getInterface(9))->getBigIconFileName(mCharID);
    char* dot = strrchr(fileName, '.');
    int len = dot - fileName - 1;
    strncpy(buf, fileName, len);
    buf[len] = 0;
    while (*namePart != 0) {
        if (*namePart >= '0' && *namePart <= '9')
            break;
        namePart++;
    }
    sprintf(mLargePreviewFileName, "%s_%s%s", mLargePreviewFileName, namePart, dot);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_updatePreviewLoad);
#ifdef SKIP_ASM
/**
 * Advances the store's large-preview load (store mode only).
 *
 * Counts the delay (+0x95C) down and, when it reaches 0, queues the preview file (cFEBoltFileManager_requestFile kind 9 into +0xA6C).
 * Once the queued file is ready, makes its texture (graphics manager vtable entry 46, kind "preview") into +0xA70, or
 * -1 when the file is empty, releases the file and refreshes the item preview (cFEStateCharEquip_updatePreview).
 */
void cFEStateCharEquip::updatePreviewLoad()
{
    int mode1 = mEquipMode == cFEStateCharEquip::kEquipModeStore;
    if (!mode1)
        return;
    if (mLargePreviewDelay > 0) {
        if (--mLargePreviewDelay == 0) {
            mPreviewTextureFileIndex = cFEBoltFileManager_requestFile(SSXApp->RealFE->mBoltFileManager,
                                                         mCharID, mLargePreviewFileName, 9, 1, 0);
            mLargePreviewDelay = -1;
        }
    } else if (mPreviewTextureFileIndex >= 0) {
        cFEBoltFileManager* tbl = (cFEBoltFileManager*)SSXApp->RealFE->mBoltFileManager;
        if (tbl->isFileLoaded(mCharID, mPreviewTextureFileIndex)) {
            SHAPEFILE* file = (SHAPEFILE*)tbl->getFileDataValue(mCharID, mPreviewTextureFileIndex);
            if (file != 0) {
                cPS2GraphicsMan* ps2GraphicsMan = GrMan;
                // ORIGINAL-PTR: a shape file's table holds each shape's byte offset from the start of the file (a file
                // blob)
                const SHAPE* shape = (const SHAPE*)((char*)file + file->tbl[0].offset);
                mPreviewTextureID = ps2GraphicsMan->AddTexture(shape, "preview", 0, 1, -1);
            } else {
                mPreviewTextureID = -1;
            }
            tbl->releaseFile(mCharID, mPreviewTextureFileIndex);
            mPreviewTextureFileIndex = -1;
            this->updatePreview();
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_cancelPreviewLoad);
#ifdef SKIP_ASM
/**
 * Cancels the user's front-end rider's texture loads (cFERider_releasePartTextures with no item list) when the front end exists.
 *
 * No call site was found in the asm.
 */
void cFEStateCharEquip::cancelPreviewLoad()
{
    cFE* mgr = SSXApp->RealFE;
    if (((char*)mgr) != 0) {
        mgr->mRiderManager.getHuman1(mUserNum)->releasePartTextures(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_updateHelpText);
#ifdef SKIP_ASM
extern "C" void* cBEBoltInterface_getCharProfile(void* self, int a1, int a2);

static inline int isMode1_A798(cFEStateCharEquip* self)
{
    return self->mEquipMode == 1;
}

static inline tBEProfileBolt* getEntry_A798(cBECharProfileDB* db, int id)
{
    short idx = db->mpBoltsMap[id];
    if (idx >= 0) {
        return &((&db->mBolts[0]))[idx];
    }
    return 0;
}

static inline void setText_A798(cFEStateCharEquip* self, char* s)
{
    self->mpHelpText->setUnicodeStringByID(GetHashValue32(s));
}

/**
 * Sets the equip screen's help text for the selected row.
 *
 * Hides the help text (mpHelpText), then: with no item selected, kT_HELPBoughtMaxItems in the store, else
 * kT_HELPNoItemsCTM (when +0xAE4 is set) or kT_HELPBuyItemInCTM; on a category (flag 0x20) kT_FEHELPChooseCatContinue;
 * in the store kT_FEHELPItemAvailBuy when the money (+0xC0) covers the price x 10, else kT_129HELPSaveCashItem; in the
 * inventory kT_FEHELPRemoveItems when the row's points would pass the limit cFEStateCharEquip::polyLimit, else
 * kT_FEYourCurrentOutfit. Shows the help text again. Likely bug: both outcomes of the item's equipped test (entry flag
 * 4) choose kT_FEYourCurrentOutfit.
 */
void cFEStateCharEquip::updateHelpText()
{
    if ((cUIThing*)mpHelpText == 0)
        return;
    ((cUIThing*)mpHelpText)->setVisible(0);
    int sel = mpMenu->mScrollItemCurrent;
    if (sel < 0 || sel >= mNumItems) {
        ((cUIThing*)mpHelpText)->setVisible(1);
        if (!isMode1_A798(this)) {
            if (mCanSwitchMode != 0)
                setText_A798(this, "kT_HELPNoItemsCTM");
            else
                setText_A798(this, "kT_HELPBuyItemInCTM");
        } else {
            setText_A798(this, "kT_HELPBoughtMaxItems");
        }
        return;
    }
    tBEBoltDef* item = mpItems[sel];
    if (item->flags & 0x20) {
        setText_A798(this, "kT_FEHELPChooseCatContinue");
    } else if (isMode1_A798(this)) {
        int cost = item->price;
        if (cost > 0)
            cost *= 10;
        if (mMoneyAvailable >= cost)
            setText_A798(this, "kT_FEHELPItemAvailBuy");
        else
            setText_A798(this, "kT_129HELPSaveCashItem");
    } else {
        cBECharProfileDB* db = (cBECharProfileDB*)((cBEBoltInterface*)cBE::getBE()->getInterface(
                9))->getCharProfile(mUserNum, mCharID);
        tBEProfileBolt* equipEntry = getEntry_A798(db, item->id);
        int idx = sel - mpMenu->mScrollItemOffset;
        if (cFEStateCharEquip::polyLimit >= mCurrentPolyCount + mRowPoints[idx]) {
            if (equipEntry->flags & 4)
                setText_A798(this, "kT_FEYourCurrentOutfit");
            else
                setText_A798(this, "kT_FEYourCurrentOutfit");
        } else {
            setText_A798(this, "kT_FEHELPRemoveItems");
        }
    }
    ((cUIThing*)mpHelpText)->setVisible(1);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_updatePreview);
#ifdef SKIP_ASM
extern "C" void cFEStateCharEquip_updateStorePreview(cFEStateCharEquip* self);
extern "C" void cFEStateCharEquip_updateInventoryPreview(cFEStateCharEquip* self);

/**
 * Refreshes the equip screen's item preview for the current mode (cFEStateCharEquip_updateStorePreview in the store, cFEStateCharEquip_updateInventoryPreview in the
 * inventory) and then its help text (cFEStateCharEquip_updateHelpText).
 */
void cFEStateCharEquip::updatePreview()
{
    bool buyMode = mEquipMode == cFEStateCharEquip::kEquipModeStore;
    if (buyMode) {
        updateStorePreview();
    } else {
        updateInventoryPreview();
    }
    updateHelpText();
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_updateInventoryPreview);
#ifdef SKIP_ASM
/**
 * Refreshes the inventory preview for the selected row.
 *
 * Hides the points group (+0x6C), the small bolt icon (+0x84) and the points cost (+0x7C). For an item (flag 4, not a
 * category) shows the points group, takes the row's points (+0xA78) and, when the icons are loaded and the item has a
 * name, shows the icon with its texture (cFEStateCharEquip_getIconID). Finally updates the points preview bar (cFEStateCharEquip_updatePolyEquipPreviewBar) with
 * the row's points, or 0.
 */
void cFEStateCharEquip::updateInventoryPreview()
{
    if (mpMenu == 0)
        return;
    cUIThing* widget = mpPointsGroup;
    if (widget != 0)
        widget->setVisible(0);
    widget = mpSmallBoltIcon;
    if (widget != 0)
        widget->setVisible(0);
    widget = mpPointsCost;
    if (widget != 0)
        widget->setVisible(0);
    int idx = mpMenu->mScrollItemCurrent;
    int rowValue = 0;
    if (idx < mNumItems) {
        tBEBoltDef* item = mpItems[idx];
        unsigned int flags = item->flags;
        if (flags & 4) {
            if (!(flags & 0x20)) {
                mpPointsGroup->setVisible(1);
                int topIndex = mpMenu->mScrollItemOffset;
                cUIThing* iconWidget = mpSmallBoltIcon;
                rowValue = mRowPoints[idx - topIndex];
                if (iconWidget != 0 && item->pictureName != 0 && mIconsLoaded != 0) {
                    iconWidget->setVisible(1);
                    int iconId = getIconID(item->pictureName);
                    cUIIcon* iconWidget2 = mpSmallBoltIcon;
                    iconWidget2->mTextureID = iconId;
                    iconWidget2->mpTextureElem = 0;
                }
            }
        }
    }
    updatePolyEquipPreviewBar(rowValue);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_updateStorePreview);
#ifdef SKIP_ASM
// getDollarString formats a dollar amount (its definition in fe/festatecharequip takes the amount as a void*).

/**
 * Refreshes the store preview for the selected row.
 *
 * Shows the large preview (+0x88) with the loaded preview texture (+0xA70) when an item is selected and the texture is
 * ready, and the cost (+0x68) as the item's price x 10 (getDollarString) for an item that is not a category; otherwise
 * hides them.
 */
void cFEStateCharEquip::updateStorePreview()
{
    cUIMenu* menu = mpMenu;
    if (menu == 0)
        return;
    int sel = menu->mScrollItemCurrent;
    tBEBoltDef* item = 0;
    if (sel >= 0 && sel < mNumItems)
        item = mpItems[sel];
    if (mpLargePreview != 0) {
        mpLargePreview->setVisible(0);
        if (item != 0 && mPreviewTextureID >= 0) {
            cUIIcon* widget = mpLargePreview;
            widget->mTextureID = mPreviewTextureID;
            widget->mpTextureElem = 0;
            mpLargePreview->setVisible(1);
        }
    }
    if (mpCost != 0) {
        mpCost->setVisible(0);
        if (item != 0 && !(item->flags & 0x20)) {
            int price = item->price;
            if (price > 0)
                price *= 10;
            mpCost->setAsciiString(getDollarString(price));
            mpCost->setVisible(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_updateCharacterModel);
#ifdef SKIP_ASM
/**
 * Requeues the user's front-end rider's textures for the character's current items (cFERider_loadTextures with 0, 1).
 *
 * cFEStateCharEquip_onWidgetEvent calls it after equipping or removing an item.
 */
void cFEStateCharEquip::updateCharacterModel()
{
    cFERider* rider = SSXApp->RealFE->mRiderManager.getHuman1(mUserNum);
    rider->loadTextures(
            (cBECharProfileDB*)((cBEBoltInterface*)cBE::getBE()->getInterface(9))->getCharProfile(mUserNum, mCharID),
                        0, 1);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_scrollRows);
#ifdef SKIP_ASM
extern "C" int cFEStateCharEquip_drawInventoryRows(cFEStateCharEquip* self);
extern "C" int cFEStateCharEquip_drawStoreRows(cFEStateCharEquip* self);
extern "C" void cFEStateCharEquip_drawInventoryRow(cFEStateCharEquip* self, int idx);
extern "C" void cFEStateCharEquip_drawStoreRow(cFEStateCharEquip* self, int idx);

static inline int isMode1_19AD18(cFEStateCharEquip* self)
{
    return self->mEquipMode == 1;
}

static inline void copyRow_19AD18(cFEStateCharEquip* self, int dst, int src)
{
    cUIThing* o = self->mpBoltNameWidgets[dst];
    o->setColour(self->mpBoltNameWidgets[src]->mColour);
    self->mpBoltNameWidgets[dst]->setUnicodeString(self->mpBoltNameWidgets[src]->getUnicodeString());
    o = self->mpBoltCheckWidgets[dst];
    o->setVisible(self->mpBoltCheckWidgets[src]->mAttr.isVisible());
}

/**
 * Scrolls the equip screen's six item rows by @p n.
 *
 * Beyond six rows either way redraws all rows (cFEStateCharEquip_drawStoreRows in the store, cFEStateCharEquip_drawInventoryRows in the inventory). Otherwise
 * copies each kept row from the row @p n away (the source text's mColour passed to setColour, its string, and the
 * icon's visibility from bit 6 (mVisible) of the source icon's mAttr) and redraws the rows that came into view. No
 * call site was found in the asm.
 *
 * @param n  rows to scroll (negative moves the rows down)
 */
void cFEStateCharEquip::scrollRows(int n)
{
    if (mpMenu == 0) {
        return;
    }
    if (n < -6 || n > 6) {
        if (isMode1_19AD18(this)) {
            drawStoreRows();
        } else {
            drawInventoryRows();
        }
        return;
    }
    if (n < 0) {
        int i;
        for (i = 5; i >= -n; i--) {
            copyRow_19AD18(this, i, i + n);
        }
        if (isMode1_19AD18(this)) {
            int j;
            for (j = 0; j < -n; j++) {
                drawStoreRow(j);
            }
        } else {
            int j;
            for (j = 0; j < -n; j++) {
                drawInventoryRow(j);
            }
        }
    } else if (n > 0) {
        int i;
        for (i = n; i < 6; i++) {
            copyRow_19AD18(this, i - n, i);
        }
        if (isMode1_19AD18(this)) {
            int j;
            for (j = 6 - n; j < 6; j++) {
                drawStoreRow(j);
            }
        } else {
            int j;
            for (j = 6 - n; j < 6; j++) {
                drawInventoryRow(j);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_hasInventoryItemInCategory);
#ifdef SKIP_ASM
struct sEquipEntry_AFD0 {
    unsigned short f0;
    unsigned short flags;
};
struct sEquipItem_AFD0 {
    int f0;
    short id;       // 0x4
    char pad_0x6[0x34 - 0x6];
    int flags;      // 0x34
};
extern "C" int cBEBoltDB_collectCategoryBolts(int a0, int a1, int a2, void* out, int a4, int a5);

static inline sEquipEntry_AFD0* getEntry_AFD0(cBECharProfileDB* db, int id)
{
    short idx = db->mpBoltsMap[id];
    if (idx >= 0) {
        return &((sEquipEntry_AFD0*)&db->mBolts[0])[idx];
    }
    return 0;
}

extern "C" bool cFEStateCharEquip_hasInventoryItemInCategory(cFEStateCharEquip* self, int library,
                                                             cBECharProfileDB* db, int itemId);

/**
 * Reports whether a category holds an item of the character that is in the inventory.
 *
 * Lists the category's items (cBEBoltDB_collectCategoryBolts with the character +0xBC) and looks for one with flag 4, not a category,
 * whose character entry has flag 2 (the flag the inventory lists by).
 *
 * @param library  the item library
 * @param db       the character's item entries
 * @param itemId   the category
 * @return true when there is one, else false
 */
bool cFEStateCharEquip::hasInventoryItemInCategory(int library, cBECharProfileDB* db, int itemId)
{
    sEquipItem_AFD0* items[528];
    int n = cBEBoltDB_collectCategoryBolts(library, mCharID, itemId, items, -1, 1);
    int i;
    for (i = 0; i < n; i++) {
        sEquipItem_AFD0* it = items[i];
        if (it->flags & 4) {
            if (getEntry_AFD0(db, it->id)->flags & 2) {
                if (!(it->flags & 0x20)) {
                    return true;
                }
            }
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_isStoreCategoryEmpty);
#ifdef SKIP_ASM
static inline tBEProfileBolt* getEntry_B098(cBECharProfileDB* db, int id)
{
    short idx = db->mpBoltsMap[id];
    if (idx >= 0) {
        return &((&db->mBolts[0]))[idx];
    }
    return 0;
}

extern "C" bool cFEStateCharEquip_isStoreCategoryEmpty(
        cFEStateCharEquip* self, int library, cBECharProfileDB* db, int itemId);

/**
 * Reports whether a category has nothing to buy in the current store.
 *
 * Lists the category's items and returns false at the first one with flag 4, not a category, whose character entry
 * lacks flag 2 and whose store number equals +0xCC. Unlike cFEStateCharEquip_buildItemList's item test it does not accept +0xCC == -1.
 *
 * @param library  the item library
 * @param db       the character's item entries
 * @param itemId   the category
 * @return false when the store sells something in it, else true
 */
bool cFEStateCharEquip::isStoreCategoryEmpty(int library, cBECharProfileDB* db, int itemId)
{
    tBEBoltDef* items[528];
    int n = cBEBoltDB_collectCategoryBolts(library, mCharID, itemId, items, -1, 1);
    int i;
    for (i = 0; i < n; i++) {
        tBEBoltDef* it = items[i];
        if (it->flags & 4) {
            if (!(getEntry_B098(db, it->id)->flags & 2)) {
                if (it->storeNum == mStoreNum) {
                    if (!(it->flags & 0x20)) {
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
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_buildItemList);
#ifdef SKIP_ASM
void* cBEBoltInterface_getBoltDB_noarg() __asm__("cBEBoltInterface_getBoltDB__FPv");
extern "C" void qsort_B180(void* base, int n, int size, int (*cmp)(const void*, const void*)) __asm__("qsort");
extern "C" int compareEquipItems_2(const void* a, const void* b) __asm__("compareEquipItems");

struct sEquipItem_B180 {
    short f0;
    signed char slot;   // 0x2
    char f3;
    short id;           // 0x4
    char pad_0x6[0x14 - 0x6];
    char* name;         // 0x14
    char pad_0x18[0x34 - 0x18];
    int flags;          // 0x34
};

static inline tBEProfileBolt* getEntry_B180(cBECharProfileDB* db, int id)
{
    short idx = db->mpBoltsMap[id];
    if (idx >= 0) {
        return &((&db->mBolts[0]))[idx];
    }
    return 0;
}

static inline int isMode1_B180(cFEStateCharEquip* self)
{
    return self->mEquipMode == 1;
}

struct sCharEquip_B180 {
    char pad0[0x44];
    signed char team;               // 0x44
    char pad45[0xBC - 0x45];
    int slot;                       // 0xBC
    char padC0[0x124 - 0xC0];
    sEquipItem_B180* items[(0x958 - 0x124) / 4]; // 0x124
    int count;                      // 0x958
};

// PORT: the unit declares cFEStateCharEquip_buildItemList as void; the body returns the item count.
extern "C" int cFEStateCharEquip_buildItemList_impl(void* selfv, int cat) __asm__("cFEStateCharEquip_buildItemList");
/**
 * Builds the equip screen's item list for a category.
 *
 * Lists the category's items (cBEBoltDB_collectCategoryBolts) into the list at +0x124 (count +0x958, cleared first), keeping only named
 * items and categories. In the store (mode 1): items whose character entry lacks flag 2 and whose store number matches
 * +0xCC (or +0xCC is -1), and categories with something to buy (cFEStateCharEquip_isStoreCategoryEmpty). In the inventory: items whose entry has
 * flag 2 and categories holding one (cFEStateCharEquip_hasInventoryItemInCategory). Sorts the list (qsort with compareEquipItems).
 *
 * @param selfv  the equip state
 * @param cat  the category
 * @return the number of entries
 */
// FAKEMATCH: identical arms `if (self) { if (it->name == 0) continue; } else { <same> }` in the second
// loop (cross-jumped away after reload; before that they lengthen the live range of the self->items
// copy, so global-alloc gives the loop-1 counter s5 and the copy s6 as in retail); plain form 99.01%.
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
extern "C" int cFEStateCharEquip_buildItemList_impl(void* selfv, int cat)
{
#if RETAIL_VTABLES
    sCharEquip_B180* self = (sCharEquip_B180*)selfv;
    void* iface = cBE_getInterface(cBE_getBE(), 9);
    int lib = (int)cBEBoltInterface_getBoltDB_noarg();
    cBECharProfileDB* db = (cBECharProfileDB*)cBEBoltInterface_getCharProfile(iface, self->team, self->slot);
    sEquipItem_B180* list[528];
    int n = cBEBoltDB_collectCategoryBolts(lib, self->slot, cat, list, -1, 0);
    self->count = 0;
    MEM_fill(self->items, 0, 2100);
    if (isMode1_B180((cFEStateCharEquip*)self)) {
        for (int i = 0; i < n; i++) {
            sEquipItem_B180* it = list[i];
            if (it->name == 0)
                continue;
            if (!(it->flags & 4)) {
                if (!(it->flags & 0x20))
                    continue;
            }
            tBEProfileBolt* entry = getEntry_B180(db, it->id);
            if ((it->flags & 0x20) && cFEStateCharEquip_isStoreCategoryEmpty((cFEStateCharEquip*)self, lib, (cBECharProfileDB*)db, it->id) == 0) {
                self->items[self->count] = it;
                self->count++;
            } else if (!(it->flags & 0x20) && !(entry->flags & 2)
                       && (*(int*)((char*)self + 0xCC) == -1 || *(int*)((char*)self + 0xCC) == it->slot)) {
                self->items[self->count] = it;
                self->count++;
            }
        }
    } else {
        for (int i = 0; i < n; i++) {
            sEquipItem_B180* it = list[i];
            if (self) {
                if (it->name == 0)
                    continue;
            } else {
                if (it->name == 0)
                    continue;
            }
            if (!(it->flags & 4)) {
                if (!(it->flags & 0x20))
                    continue;
            }
            tBEProfileBolt* entry = getEntry_B180(db, it->id);
            if ((!(it->flags & 0x20) && (entry->flags & 2))
                || ((it->flags & 0x20) && cFEStateCharEquip_hasInventoryItemInCategory((cFEStateCharEquip*)self, lib, db, it->id) != 0)) {
                self->items[self->count] = it;
                self->count++;
            }
        }
    }
    qsort_B180(self->items, self->count, 4, compareEquipItems_2);
    return self->count;
#else
    // the host reads the state through cFEStateCharEquip: clang puts the vptr at 0, so sCharEquip_B180's retail
    // offsets miss there
    cFEStateCharEquip* self = static_cast<cFEStateCharEquip*>(selfv);
    void* iface = cBE_getInterface(cBE_getBE(), 9);
    int lib = (int)cBEBoltInterface_getBoltDB_noarg();
    cBECharProfileDB* db = (cBECharProfileDB*)cBEBoltInterface_getCharProfile(iface, self->mUserNum, self->mCharID);
    tBEBoltDef* list[528];
    int n = cBEBoltDB_collectCategoryBolts(lib, self->mCharID, cat, list, -1, 0);
    self->mNumItems = 0;
    MEM_fill(self->mpItems, 0, sizeof(self->mpItems));
    if (self->mEquipMode == cFEStateCharEquip::kEquipModeStore) {
        for (int i = 0; i < n; i++) {
            tBEBoltDef* it = list[i];
            if (it->name == 0)
                continue;
            if (!(it->flags & 4)) {
                if (!(it->flags & 0x20))
                    continue;
            }
            tBEProfileBolt* entry = getEntry_B180(db, it->id);
            if ((it->flags & 0x20) && !self->isStoreCategoryEmpty(lib, db, it->id)) {
                self->mpItems[self->mNumItems] = it;
                self->mNumItems++;
            } else if (!(it->flags & 0x20) && !(entry->flags & 2)
                       && (self->mStoreNum == cFEStateCharEquip::kAnyStore || self->mStoreNum == it->storeNum)) {
                self->mpItems[self->mNumItems] = it;
                self->mNumItems++;
            }
        }
    } else {
        for (int i = 0; i < n; i++) {
            tBEBoltDef* it = list[i];
            if (it->name == 0)
                continue;
            if (!(it->flags & 4)) {
                if (!(it->flags & 0x20))
                    continue;
            }
            tBEProfileBolt* entry = getEntry_B180(db, it->id);
            if ((!(it->flags & 0x20) && (entry->flags & 2))
                || ((it->flags & 0x20) && self->hasInventoryItemInCategory(lib, db, it->id))) {
                self->mpItems[self->mNumItems] = it;
                self->mNumItems++;
            }
        }
    }
    qsort_B180(self->mpItems, self->mNumItems, sizeof(tBEBoltDef*), compareEquipItems_2);
    return self->mNumItems;
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_removeItem);
#ifdef SKIP_ASM
/**
 * Removes entry @p idx from the equip screen's item list and keeps the menu's top row and selection in range.
 *
 * onPopupEvent calls it after a purchase.
 *
 * @param idx  the list position
 * @return true, or false when @p idx is past the end
 */
bool cFEStateCharEquip::removeItem(int idx)
{
    int top, sel, n;
    if (idx >= mNumItems) {
        return false;
    }
    for (; idx < mNumItems - 1; idx++) {
        mpItems[idx] = mpItems[idx + 1];
    }
    mNumItems--;
    mpItems[mNumItems] = 0;
    n = mNumItems;
    top = mpMenu->mScrollItemOffset;
    sel = mpMenu->mScrollItemCurrent;
    if (n < top + 6) {
        top = n - 6;
    }
    if (sel >= n) {
        sel = n - 1;
    }
    if (top < 0) {
        top = 0;
    }
    mpMenu->mScrollItemOffset = top;
    if (sel < 0) {
        sel = 0;
    }
    mpMenu->mScrollItemCurrent = sel;
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_drawInventoryRows);
#ifdef SKIP_ASM
/**
 * Draws the inventory rows from the menu's top row (cFEStateCharEquip_drawInventoryRow), up to six or the end of the list.
 *
 * @return the number of rows drawn
 */
int cFEStateCharEquip::drawInventoryRows()
{
    int j = mpMenu->mScrollItemOffset;
    int i = 0;
    while (i < 6 && j < mNumItems) {
        drawInventoryRow(i);
        i++;
        j++;
    }
    return i;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_drawStoreRows);
#ifdef SKIP_ASM
/**
 * Draws the store rows from the menu's top row (cFEStateCharEquip_drawStoreRow), up to six or the end of the list.
 *
 * @return the number of rows drawn
 */
int cFEStateCharEquip::drawStoreRows()
{
    int j = mpMenu->mScrollItemOffset;
    int i = 0;
    while (i < 6 && j < mNumItems) {
        drawStoreRow(i);
        i++;
        j++;
    }
    return i;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_redrawRows);
#ifdef SKIP_ASM
struct cUIText;

static inline int isMode1_B618(cFEStateCharEquip* self)
{
    return self->mEquipMode == 1;
}

/**
 * Redraws the equip screen's item rows.
 *
 * Hides the six name (+0x8C) and check (+0xA4) widgets, sets the menu's item count when @p reset is set (the count, or
 * 1 for an empty list) and draws the rows for the mode. With nothing drawn shows kT_FEEmpty in the first row (colour
 * kColourEnabled) and resets the menu to one row. The visible row is clamped (0 when @p reset is set) and selected when @p
 * select is set.
 *
 * @param reset   nonzero to reset the menu to the top of a new list
 * @param select  nonzero to select the visible row
 */
void cFEStateCharEquip::redrawRows(int reset, int select)
{
    if (mpMenu == 0)
        return;
    cUIText** nameWidgets = mpBoltNameWidgets;
    cUIIcon** checkWidgets = mpBoltCheckWidgets;
    for (int i = 0; i < 6; i++) {
        nameWidgets[i]->setVisible(0);
        checkWidgets[i]->setVisible(0);
    }
    if (reset) {
        if (mNumItems == 0)
            mpMenu->setScrollableMenu(1);
        else
            mpMenu->setScrollableMenu((unsigned char)mNumItems);
    }
    int n;
    if (isMode1_B618(this))
        n = drawStoreRows();
    else
        n = drawInventoryRows();
    int visibleRow;
    if (n == 0) {
        mpBoltNameWidgets[0]->setVisible(1);
        mpBoltNameWidgets[0]->setColour(*(const tARGB*)kColourEnabled);
        mpBoltNameWidgets[0]->setUnicodeStringByID(GetHashValue32("kT_FEEmpty"));
        mpMenu->mScrollItemNum = 1;
        mpMenu->mScrollItemOffset = 0;
        visibleRow = 0;
        n = 1;
    } else {
        cUIMenu* scrollList = mpMenu;
        visibleRow = scrollList->mScrollItemCurrent - scrollList->mScrollItemOffset;
    }
    if (visibleRow >= n)
        visibleRow = n - 1;
    if (visibleRow < 0)
        visibleRow = 0;
    if (reset)
        visibleRow = 0;
    if (select) {
        cUIMenu* scrollList = mpMenu;
        scrollList->setSelectedByIndex(scrollList->mScrollItemOffset + visibleRow);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_drawInventoryRow);
#ifdef SKIP_ASM
static inline tBEProfileBolt* getEntry_19B7E0(cBECharProfileDB* p, int idx)
{
    short k = p->mpBoltsMap[idx];
    if (k >= 0)
        return &p->mBolts[k];
    return 0;
}

static inline int IsSet_19B7E0(tBEProfileBolt* e)
{
    return e->flags & 4;
}

/**
 * Draws inventory row @p i.
 *
 * Writes the item's name (a string id for categories). For an item, tries toggling its equipped flag (cBEBoltInterface_trySetBoltVisible) on
 * a saved copy of the character's entries, stores the change in equip points (cBEBoltInterface_getUsedEquipPoints) in the row's points
 * (+0xA78, else -99999) and shows the checkbox (+0xA98) when the item is equipped or the empty box (+0xA9C) when it is
 * not; a failed toggle shows no box. The entries are restored afterwards (cBEBoltInterface_restoreBolts). A category gets the texture
 * at +0xAA0 (0, so no box).
 *
 * @param i  the row (0-5)
 */
void cFEStateCharEquip::drawInventoryRow(int i)
{
    cUIMenu* scrollList = mpMenu;
    int top = scrollList ? scrollList->mScrollItemOffset : 0;
    tBEBoltDef* item = mpItems[top + i];
    cUIText* text = mpBoltNameWidgets[i];
    cUIIcon* icon = mpBoltCheckWidgets[i];
    mRowPoints[i] = -99999;
    const cTextureElement* col = 0;
    if (item->flags & 0x20) {
        col = mpPlusElem;
    } else {
        cBEBoltInterface* iface = (cBEBoltInterface*)cBE::getBE()->getInterface(9);
        cBECharProfileDB* prof = (cBECharProfileDB*)iface->getCharProfile(mUserNum, mCharID);
        tBEProfileBolt* flagEntry = getEntry_19B7E0(prof, item->id);
        tBEProfileBolt save[525];
        MEM_copy(save, &prof->mBolts[0], 2100);
        int before = iface->getUsedEquipPoints(mUserNum, mCharID);
        if (iface->trySetBoltVisible(mUserNum, mCharID, item->id, !IsSet_19B7E0(flagEntry))) {
            mRowPoints[i] = iface->getUsedEquipPoints(mUserNum, mCharID) - before;
            if (IsSet_19B7E0(flagEntry))
                col = mpCheckMarkElem;
            else
                col = mpEmptyBoxElem;
        }
        iface->restoreBolts(mUserNum, mCharID, save);
    }
    if (text) {
        if (item->flags & 0x20)
            text->setUnicodeStringByID(GetHashValue32(item->name));
        else
            text->setAsciiString(item->name);
        text->setVisible(1);
    }
    if (icon) {
        if (col) {
            icon->setVisible(1);
            icon->mpTextureElem = col;
            icon->mTextureID = -1;
        } else {
            icon->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_drawStoreRow);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Draws store row @p i: the item's name and a green (mpGreenDollarSignElem) or red (mpRedDollarSignElem) dollar sign
 * by whether the money (+0xC0) covers its price x 10.
 *
 * A category shows its name as a string id and mpPlusElem (0, so no icon).
 *
 * @param i  the row (0-5)
 */
void cFEStateCharEquip::drawStoreRow(int i)
{
    cUIMenu* menu = mpMenu;
    int top = 0;
    if (menu != 0)
        top = menu->mScrollItemOffset;
    tBEBoltDef* item = mpItems[top + i];
    cUIText* text = mpBoltNameWidgets[i];
    cUIIcon* icon = mpBoltCheckWidgets[i];
    const cTextureElement* tex;
    if (item->flags & 0x20) {
        tex = mpPlusElem;
    } else {
        int price = item->price;
        if (price > 0)
            price *= 10;
        if (mMoneyAvailable < price)
            tex = mpRedDollarSignElem;
        else
            tex = mpGreenDollarSignElem;
    }
    if (text != 0) {
        if (item->flags & 0x20)
            text->setUnicodeStringByID(GetHashValue32(item->name));
        else
            text->setAsciiString(item->name);
        text->setVisible(1);
    }
    if (icon != 0) {
        if (tex != 0) {
            icon->setVisible(1);
            icon->mpTextureElem = tex;
            icon->mTextureID = -1;
        } else {
            icon->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_updateBankWidget);
#ifdef SKIP_ASM
/**
 * Shows the money (+0xC0) in the bank text (+0x64) through getDollarString.
 */
void cFEStateCharEquip::updateBankWidget()
{
    if (mpBank != 0) {
        mpBank->setAsciiString(getDollarString(mMoneyAvailable));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_updateHeading);
#ifdef SKIP_ASM
static inline tBEBoltDef* findEntryK19BBE0(cBEBoltDB* t, int g, int key)
{
    int idx = t->findBoltIndex(g, key);
    if (idx < 0) {
        return 0;
    }
    return &t->mpCharBolts[idx];
}

/**
 * Shows the current category in the heading text: kT_FECategories at the root, else the category's name.
 *
 * For an @p id other than -1 (kBolt_None), looks the category up for the character (0xBC) with
 * cBEBoltDB_findBoltIndex() in the equip table from cBEBoltInterface_getBoltDB() and shows the string whose ID is the hash of its
 * name (+0x14); a missing entry is not checked. Nothing happens without a heading widget (0x58).
 *
 * @param id  the category id, or -1 for the root
 */
void cFEStateCharEquip::updateHeading(int id)
{
    if (mpHeading != 0) {
        if (id == kBolt_None) {
            mpHeading->setUnicodeStringByID(GetHashValue32("kT_FECategories"));
        } else {
            tBEBoltDef* entry = findEntryK19BBE0((cBEBoltDB*)cBEBoltInterface::getBoltDB(), mCharID, id);
            mpHeading->setUnicodeStringByID(GetHashValue32(entry->name));
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_updatePolyBar);
#ifdef SKIP_ASM
/**
 * Shows the equip points bar (+0x70) scaled to the current points (+0xC4).
 *
 * The bar's scale (+0x50) becomes (1, -t, 1) with t = (points - 1500) / (cFEStateCharEquip::polyLimit - 1500), not
 * below 0 (there is no upper clamp).
 */
void cFEStateCharEquip::updatePolyBar()
{
    cUIThing* pointsBar = mpPointsBar;
    if (((char*)pointsBar) != 0) {
        float fillRatio = (float)(mCurrentPolyCount - 1500) / (float)(cFEStateCharEquip::polyLimit - 1500);
        if (fillRatio < 0.0f) {
            fillRatio = 0.0f;
        }
        pointsBar->setVisible(1);
        t3Vector scale;
        scale.x = 1.0f;
        scale.y = -fillRatio;
        scale.z = 1.0f;
        mpPointsBar->mScale = scale;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_updatePolyEquipPreviewBar);
#ifdef SKIP_ASM
/**
 * Shows the equip points preview bar (+0x74) for the current points plus @p delta.
 *
 * Scales it (+0x50) to (1, -t, 1) with t = (points + delta - 1500) / (cFEStateCharEquip::polyLimit - 1500) clamped to
 * 0-1, and colours it (vtable entry 11) kInvalidColour when the total would pass cFEStateCharEquip::polyLimit, else
 * kOriginalColour.
 *
 * @param delta  the selected item's points
 */
void cFEStateCharEquip::updatePolyEquipPreviewBar(int delta)
{
    if (mpPointsEquipBar == 0)
        return;
    float fillRatio = (float)(mCurrentPolyCount + delta - 1500) / (float)(cFEStateCharEquip::polyLimit - 1500);
    if (fillRatio > 1.0f)
        fillRatio = 1.0f;
    else if (fillRatio < 0.0f)
        fillRatio = 0.0f;
    if (cFEStateCharEquip::polyLimit < mCurrentPolyCount + delta) {
        cUIThing* equipBar = mpPointsEquipBar;
        equipBar->setColour(*(const tARGB*)kInvalidColour);
    } else {
        cUIThing* equipBar = mpPointsEquipBar;
        equipBar->setColour(*(const tARGB*)kOriginalColour);
    }
    {
        cUIThing* equipBar = mpPointsEquipBar;
        equipBar->setVisible(1);
    }
    t3Vector scale;
    scale.x = 1.0f;
    scale.y = -fillRatio;
    scale.z = 1.0f;
    mpPointsEquipBar->mScale = scale;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_buySelectedItem);
#ifdef SKIP_ASM
/**
 * Buys the selected item: stores the result of cBEBoltInterface_buyBolt (BE interface 9, the user, the character, the item's id,
 * 1) as the money (+0xC0).
 *
 * cFEStateCharEquip_onPopupEvent calls it when the buy popup closes with a yes.
 */
void cFEStateCharEquip::buySelectedItem()
{
    int idx = mpMenu->mScrollItemCurrent;
    tBEBoltDef* item = mpItems[idx];
    mMoneyAvailable = ((cBEBoltInterface*)cBE::getBE()->getInterface(9))->buyBolt(mUserNum, mCharID, item->id, 1);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_toggleSelectedItem);
#ifdef SKIP_ASM
static inline tBEProfileBolt* getItemK19BEE8(cBECharProfileDB* l, int id)
{
    int idx = l->mpBoltsMap[id];
    if (idx >= 0)
        return &((&l->mBolts[0]))[idx];
    return 0;
}

/**
 * Equips or takes off the selected inventory item.
 *
 * For a selected item (flag 4) toggles its equipped flag (entry flag 4) with cBEBoltInterface_trySetBoltVisible and, on success, calls
 * cBEBoltInterface_storeVisibleFlags for the character.
 *
 * @return true when the item changed, else false
 */
bool cFEStateCharEquip::toggleSelectedItem()
{
    if (mNumItems <= 0)
        return false;
    tBEBoltDef* item = mpItems[mpMenu->mScrollItemCurrent];
    if (!(item->flags & 4))
        return false;
    cBEBoltInterface* iface = (cBEBoltInterface*)cBE::getBE()->getInterface(9);
    cBECharProfileDB* list = (cBECharProfileDB*)iface->getCharProfile(mUserNum, mCharID);
    tBEProfileBolt* entry = getItemK19BEE8(list, item->id);
    int mask = 4;
    if (iface->trySetBoltVisible(mUserNum, mCharID, item->id, (entry->flags & mask) == 0)) {
        iface->storeVisibleFlags(mUserNum, mCharID);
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
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_update3DPositions);
#ifdef SKIP_ASM
// FAKEMATCH: identical arms `if (self) { state = 2; } else { state = 2; }` in the state-3 arrival test (cross-jumping merges them after
// reload; before that they lengthen yaw's live range from 166 to 169 insns, so global-alloc ranks the 0.0174533 constant above yaw and
// they take retail's fs3/fs4); plain form 99.95%. Byte-identical and behaves like the plain form; landed marked under
// the 2026-11-14 ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
extern "C" cFERider* cFERiderManager_getHuman1(void* self, int a1);
// fSinCos is defined (s, c, angle); the retail code here sets the angle up first, which the angle-first order
// reproduces (on the PS2 the float travels in $f12 either way). The host passes the arguments in the definition's
// order.
#ifdef HOST
extern "C" void fSinCos(float* s, float* c, float angle);
static inline void fSinCos(float angle, float* s, float* c) { fSinCos(s, c, angle); }
#else
extern "C" void fSinCos(float angle, float* s, float* c);
#endif /* HOST */

struct sQuat_BFE8
{
    float x, y, z, w;
    sQuat_BFE8() {}
    sQuat_BFE8(float ax, float ay, float az, float aw) { w = aw; x = ax; y = ay; z = az; }
} __attribute__((aligned(16)));

struct sXform_BFE8
{
    sQuat_BFE8 pos;
    sQuat_BFE8 rot;
};

extern sQuat_BFE8 t4vect_XAxis;
extern sQuat_BFE8 t4vect_YAxis;
extern sQuat_BFE8 t4vect_ZAxis;
extern "C" void cFERider_setPose(void* rider, sXform_BFE8* xf);
extern "C" void cFERider_setBoardPose(void* rider, sXform_BFE8* xf);
extern "C" void cSimpleCamera_setupCamWithPosAndTarget(void* cam, sQuat_BFE8* a, sQuat_BFE8* b);

// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline sQuat_BFE8 QuatMul_BFE8(const sQuat_BFE8& a, const sQuat_BFE8& b)
{
#if EE_INLINE_ASM
    sQuat_BFE8 r;
    __asm__(
        "lqc2       $vf4, %1\n"
        "lqc2       $vf5, %2\n"
        "vmul.xyzw  $vf7, $vf4, $vf5\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vmulaw.xyz ACC, $vf4, $vf5w\n"
        "vmaddaw.xyz ACC, $vf5, $vf4w\n"
        "vsubax.w   ACC, $vf7, $vf7x\n"
        "vmsubay.w  ACC, $vf0, $vf7y\n"
        "vmsubz.w   $vf8, $vf0, $vf7z\n"
        "vmaddw.xyz $vf8, $vf6, $vf0w\n"
        "sqc2       $vf8, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sQuat_BFE8 r;
    r.x = a.x * b.w + b.x * a.w + (a.y * b.z - b.y * a.z);
    r.y = a.y * b.w + b.y * a.w + (a.z * b.x - b.z * a.x);
    r.z = a.z * b.w + b.z * a.w + (a.x * b.y - b.x * a.y);
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline sQuat_BFE8 AxisAngle_BFE8(const sQuat_BFE8& axis, float angle)
{
    float s, c;
    fSinCos(angle * 0.5f, &s, &c);
    return sQuat_BFE8(s * axis.x, s * axis.y, s * axis.z, c);
}

// PORT: PS2-only VU0 macro-mode asm (vector difference a - b).
static inline sQuat_BFE8 VecSub_BFE8(const sQuat_BFE8& a, const sQuat_BFE8& b)
{
#if EE_INLINE_ASM
    sQuat_BFE8 r;
    __asm__ (
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
#else
    sQuat_BFE8 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 macro-mode asm (vector times scalar).
static inline sQuat_BFE8 VecScale_BFE8(const sQuat_BFE8& v, float s)
{
#if EE_INLINE_ASM
    sQuat_BFE8 r;
    int t;
    __asm__ (
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    sQuat_BFE8 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 macro-mode asm (dst = a + b).
static inline void VecAdd_BFE8(sQuat_BFE8& dst, const sQuat_BFE8& a, const sQuat_BFE8& b)
{
#if EE_INLINE_ASM
    __asm__ (
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(dst)
        : "m"(a), "m"(b));
#else
    dst.x = a.x + b.x;
    dst.y = a.y + b.y;
    dst.z = a.z + b.z;
    dst.w = a.w + b.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 macro-mode asm (4-component dot product).
static inline float VecDot_BFE8(const sQuat_BFE8& a, const sQuat_BFE8& b)
{
#if EE_INLINE_ASM
    float r;
    __asm__ (
        "lqc2      $vf3, %1\n"
        "lqc2      $vf5, %2\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf5\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "qmfc2.ni  %0, $vf4\n"
        : "=r"(r)
        : "m"(a), "m"(b));
    return r;
#else
    float r;
    r = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Poses the user's front-end rider and board for the equip screen and sets the front-end camera.
 *
 * Once the rider is loaded (character below 10, +0xCB8 and +0xCB4 set): camera state (+0xAE0) 1 puts the rider at
 * (-105, -100 + zoom x 320, -80 + pan x zoom x 65) (zoom +0xAA4, pan +0xAA8) and the board at (265.75, -1073.5, -232);
 * state 2 puts the rider at (-250, -650, -215) and the board at (-100, 45, 15); states 3 and 4 ease (0.2 of the gap per
 * call) toward the state-2 and state-1 positions and switch to that state when close. The rider (+0xAC0) is turned
 * +0xAAC + 80 degrees about Z (cFERider_setPose); the board (+0xAD0) is turned 245 degrees about Z, 320 about Y and its
 * spin angle (+0xAB0, one degree more per call) + 90 about X (cFERider_setBoardPose). Always places the camera (RealFE + 0x10,
 * cSimpleCamera_setupCamWithPosAndTarget) at (-110, 394, 0) looking at (-35, 0, 0) and stores 0.43633 (25 degrees) in its first word.
 *
 * @param vself  the equip state
 */
extern "C" void cFEStateCharEquip_update3DPositions(cFEStateCharEquip* vself)
{
    cFERider* rider = cFERiderManager_getHuman1(&SSXApp->RealFE->mRiderManager, vself->mUserNum);
    int ok = 0;
    if (*(unsigned int*)rider < 10 && rider->mDoneLoadingTextures != 0) {
        ok = rider->mCompiledModel != 0;
    }
    if (ok) {
        sXform_BFE8 xf;
        float zero;
        float zoom = vself->mZoom;
        float zOff = vself->mPan * zoom * 65.0f;
        float yOff = zoom * 320.0f;
        float yaw = vself->mPlayerRotation;
        int state = vself->mCameraState;
        if (state == 1) {
            sQuat_BFE8 point;
            point.w = 1.0f;
            point.x = -105.0f;
            point.y = yOff + -100.0f;
            point.z = zOff + -80.0f;
            *(sQuat_BFE8*)&vself->mCharPos = point;
            point.x = 265.75f;
            point.y = -1073.5f;
            point.z = -232.0f;
            *(sQuat_BFE8*)&vself->mBoardPos = point;
        } else if (state == 2) {
            sQuat_BFE8 point;
            point.x = -250.0f;
            point.y = -650.0f;
            point.z = -215.0f;
            point.w = 1.0f;
            *(sQuat_BFE8*)&vself->mCharPos = point;
            point.x = -100.0f;
            point.y = 45.0f;
            point.z = 15.0f;
            *(sQuat_BFE8*)&vself->mBoardPos = point;
        } else if (state == 3) {
            sQuat_BFE8 pos;
            sQuat_BFE8 lookAt;
            pos.x = -250.0f;
            pos.y = -650.0f;
            pos.z = -215.0f;
            pos.w = 1.0f;
            lookAt.x = -100.0f;
            lookAt.y = 45.0f;
            lookAt.z = 15.0f;
            lookAt.w = 1.0f;
            sQuat_BFE8 dPos = VecSub_BFE8(pos, *(sQuat_BFE8*)&vself->mCharPos);
            sQuat_BFE8 dAt = VecSub_BFE8(lookAt, *(sQuat_BFE8*)&vself->mBoardPos);
            VecAdd_BFE8(*(sQuat_BFE8*)&vself->mCharPos, *(sQuat_BFE8*)&vself->mCharPos, VecScale_BFE8(dPos, 0.2f));
            VecAdd_BFE8(*(sQuat_BFE8*)&vself->mBoardPos, *(sQuat_BFE8*)&vself->mBoardPos, VecScale_BFE8(dAt, 0.2f));
            if (VecDot_BFE8(dAt, dAt) < 0.2f) {
                if (vself) { // FAKEMATCH: identical arms, see header
                    vself->mCameraState = 2;
                } else {
                    vself->mCameraState = 2;
                }
            }
        } else if (state == 4) {
            sQuat_BFE8 pos;
            sQuat_BFE8 lookAt;
            pos.x = -105.0f;
            pos.y = yOff + -100.0f;
            pos.z = zOff + -80.0f;
            pos.w = 1.0f;
            lookAt.x = 265.75f;
            lookAt.y = -1073.5f;
            lookAt.z = -232.0f;
            lookAt.w = 1.0f;
            sQuat_BFE8 dPos = VecSub_BFE8(pos, *(sQuat_BFE8*)&vself->mCharPos);
            sQuat_BFE8 dAt = VecSub_BFE8(lookAt, *(sQuat_BFE8*)&vself->mBoardPos);
            VecAdd_BFE8(*(sQuat_BFE8*)&vself->mCharPos, *(sQuat_BFE8*)&vself->mCharPos, VecScale_BFE8(dPos, 0.2f));
            VecAdd_BFE8(*(sQuat_BFE8*)&vself->mBoardPos, *(sQuat_BFE8*)&vself->mBoardPos, VecScale_BFE8(dAt, 0.2f));
            if (VecDot_BFE8(dPos, dPos) < 0.2f) {
                vself->mCameraState = 1;
            }
        }
        xf.rot.x = 0.0f;
        xf.rot.w = 1.0f;
        xf.rot.y = 0.0f;
        xf.rot.z = 0.0f;
        xf.pos = *(sQuat_BFE8*)&vself->mCharPos;
        zero = 0.0f;

        xf.rot = QuatMul_BFE8(xf.rot, AxisAngle_BFE8(t4vect_XAxis, zero));
        xf.rot = QuatMul_BFE8(xf.rot, AxisAngle_BFE8(t4vect_YAxis, zero));
        xf.rot = QuatMul_BFE8(xf.rot, AxisAngle_BFE8(t4vect_ZAxis, (yaw + 80.0f) * 0.01745329424738884f));
        cFERider_setPose(rider, &xf);
        xf.pos = *(sQuat_BFE8*)&vself->mBoardPos;
        xf.rot.w = 1.0f;
        xf.rot.x = zero;
        xf.rot.y = zero;
        xf.rot.z = zero;
        vself->mBoardRotation += 1.0f;
        if (vself->mBoardRotation >= 360.0f) {
            vself->mBoardRotation -= 360.0f;
        }
        xf.rot = QuatMul_BFE8(xf.rot, AxisAngle_BFE8(t4vect_ZAxis, 245.0f * 0.01745329424738884f));
        xf.rot = QuatMul_BFE8(xf.rot, AxisAngle_BFE8(t4vect_YAxis, 320.0f * 0.01745329424738884f));
        xf.rot = QuatMul_BFE8(xf.rot, AxisAngle_BFE8(t4vect_XAxis, (vself->mBoardRotation + 90.0f) * 0.01745329424738884f));
        cFERider_setBoardPose(rider, &xf);
    }
    cRealFE* cam = (cRealFE*)SSXApp->RealFE;
    sQuat_BFE8 pos;
    sQuat_BFE8 lookAt;
    pos.x = -110.0f;
    pos.y = 394.0f;
    pos.z = 0.0f;
    pos.w = 1.0f;
    lookAt.x = -35.0f;
    lookAt.y = 0.0f;
    lookAt.z = 0.0f;
    lookAt.w = 1.0f;
    cSimpleCamera_setupCamWithPosAndTarget(&cam->mCamera, &pos, &lookAt);
    cam->mCamera.View = 0.4363323450088501f;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFEStateCharEquip_openBuyPopup);
#ifdef SKIP_ASM
extern "C" void cBuyPopupInfo_initBuyBolt(cBuyPopupInfo* self, const char* boltName, int cost, int money);

/**
 * Opens the buy popup for an item.
 *
 * Constructs a cUIStateBuyPopup (0x70 bytes) for the user, sets it up for the item (cBuyPopupInfo_initBuyBolt with the
 * item's name, its price x 10 and the money mMoneyAvailable) and pushes it on the state stack.
 *
 * @param item  the item
 */
void cFEStateCharEquip::openBuyPopup(tBEBoltDef* item)
{
    cUIStateBuyPopup* popup = new ("cUIStateBuyPopup", 0, 0) cUIStateBuyPopup(mpEngine, this, mUserNum);
    int price = item->price;
    const char* name = item->name;
    if (price > 0) {
        price *= 10;
    }
    cBuyPopupInfo_initBuyBolt(&popup->mInfo, name, price, mMoneyAvailable);
    mpEngine->mStateStack.pushPopup(popup);
}
#endif
