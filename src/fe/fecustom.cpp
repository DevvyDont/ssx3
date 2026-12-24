#include "common.h"
#include "fe/festatetransition.h"
#include "fe/feinput.h"
#include "vtable.h"
#include "be/beintoption.h"
#include "sound/ssxaudio.h"
#include "fe/fesound.h"
#include "fe/festateselectmp.h"
#include "fe/fereal.h"
#include "fe/fecustom.h"
#include "ui/uistate.h"
#include "ui/uiengine.h"
#include "be/beintnewrace.h"
#include "main/ssxapp.h"
#include "main/loadscreens.h"
#include "fe/festatebigradio.h"     // cFEStateRequestLine (its size: the host's holds 128 songs)
#include "be/be.h"
#include "be/beintnetwork.h"
#include "be/beintplayer.h"
#include "fe/festatenet.h"
#include "fe/festatetitle.h"
#include "util/locale.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "fe/fepopupselectmultiplayermode.h"
#include "fe/uitemplatemap.h"
#include "fe/festateaudiooptions.h"
#include "fe/festatebonusmaterial.h"
#include "fe/festatebuyattrib.h"
#include "fe/festatecareerstats.h"
#include "fe/festatecharselect.h"
#include "fe/festatecharsetup.h"
#include "fe/festatecredits.h"
#include "fe/festateload.h"
#include "fe/festatelodge.h"
#include "fe/festatelodgeriderdetail.h"
#include "fe/festatemainmenu.h"
#include "fe/festatemountainroom.h"
#include "fe/festatempcircuit.h"
#include "fe/festatenetconfig.h"
#include "fe/festatenetssxworld.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festateoptions.h"
#include "fe/festateoptionsgame.h"
#include "fe/festateoptionshud.h"
#include "fe/festateoptionssound.h"
#include "fe/festatepeakroom.h"
#include "fe/festateprofile.h"
#include "fe/festaterelogin.h"
#include "fe/festaterewards.h"
#include "fe/festaterewardsroom.h"
#include "fe/festateriderbio.h"
#include "fe/festateruleselect.h"
#include "fe/festatetrophyroom.h"
#include "fe/festateubertrick.h"

//100%
INCLUDE_ASM("fe/fecustom", cFECustom_cFECustom);
#ifdef SKIP_ASM
struct sVE0720 {
    short delta;
    short index;
    int (*fn)(void*);
};
extern "C" void* cUIState_cUIState(void* self, void* owner);
extern sVE0720 cFEStateTransition_vtbl[];

/**
 * Constructs the front end's custom interface and pushes its transition state on the UI engine's stack.
 *
 * Stores the engine at +0x0 and the vtable cFECustom_vtbl, allocates a "cFEStateTransition" state (cUIState on
 * the same engine, +0x48 and +0x4C zeroed), keeps it at +0x10, runs its slot 4 (onCreateScreen) and pushes it
 * with cUIStateStack_pushExplicit().
 *
 * @param owner  the UI engine
 */
cFECustom::cFECustom(cUIEngine* owner)
{
    mpEngine = owner;
    mpTransitionState = 0;
#if RETAIL_VTABLES
    cFEStateTransition* transition = (cFEStateTransition*)cMemMan_alloc(80, "cFEStateTransition", 0, 0);
    cUIState_cUIState(transition, mpEngine);
    transition->mpSnow = 0;
    transition->mpWhite = 0;
    VPTR_OF(cListNode, transition) = (void**)cFEStateTransition_vtbl;
    mpTransitionState = (cFEStateTransition*)transition;
    if (((char*)transition) != 0) {
        cFEStateTransition_vtbl[4].fn(vthis(transition, cFEStateTransition_vtbl[4]));
        mpEngine->mStateStack.pushExplicit(mpTransitionState);
    }
#else
    cFEStateTransition* transition = new ("cFEStateTransition", 0, 0) cFEStateTransition(mpEngine);
    mpTransitionState = transition;
    if (transition != 0) {
        transition->onCreateScreen();
        mpEngine->mStateStack.pushExplicit(mpTransitionState);
    }
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("fe/fecustom", cFECustom_onScreenEvent);
#ifdef SKIP_ASM
/**
 * Handles the front end's screen events: answers the "whitefade" event (cFECustom_vtbl entry 3, onScreenEvent).
 *
 * For the event whose hash is "whitefade" sends handleEvent (vtable entry 24) with (1, 0) to the state at +0x10 when
 * there is one and reports the event handled.
 *
 * @param screen    the screen that sent the event
 * @param hash  the event (a name hash)
 * @return true for "whitefade"
 */
bool cFECustom::onScreenEvent(cUIScreen* screen, unsigned int hash)
{
    if (hash == GetHashValue32("whitefade")) {
        cUIState* obj = mpTransitionState;
        if (obj != 0) {
            obj->handleEvent(1, 0);
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/fecustom", cFECustom_getNextState);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern "C" cUIState* cFEStateEventSelect_cFEStateEventSelect1(void* self, void* owner, int a);
extern "C" cUIState* cFEStateRiderDetail_cFEStateRiderDetail(void* self, void* owner, int a);
extern "C" void cFEFlowState_setValue(void* flow, char a, char b);
extern "C" cUIState* cFEStateBonusMaterial_cFEStateBonusMaterial1(void* self, void* owner);
extern "C" cUIState* cFEStateNetConfig_cFEStateNetConfig(void* self, void* owner);
extern "C" cUIState* cFEStateCharEquip_cFEStateCharEquip(void* self, void* owner, int a, int b, int c);

static inline int isOneGNS(int x) { return x == 1; }

/**
 * Creates the front-end state to go to from a state, given the state's id and the choice made in it.
 *
 * The current state's id (mHashName) and @p pData select the next state, allocated under its class
 * name and built on the same engine, usually with the current state's user number (mUserNum): the main menu,
 * character select and setup, event select, the options screens, rider bio and details, the rooms and reward
 * galleries, the lodge states and the online states. Some choices switch the app module instead
 * (cPreFELoadScreen, cPreGameLoadScreen, or a game at the player's last hub with game mode 4, event 12) and
 * return 0.
 *
 * Several cases let unlisted @p pData values fall through into the next case's code (for example id 12 into
 * 13 and on to 16, the request line).
 *
 * @param pCurrentState  the current state (On Tour: cUIState *pCurrentState)
 * @param pData  the choice, usually the selected option's id (On Tour: void *pData)
 * @return the new state to push, or 0 when there is none or the app module was switched
 */
// Cross-jumping keeps the later copy of identical case bodies, so the cases
// whose code the original shares with a later case come first.
cUIState* cFECustom::getNextState(cUIState* pCurrentState, int pData)
{
    switch (pCurrentState->mHashName) {
    case 0:
        switch (pData) {
        case 0: {
            cFEStateTransition* transition = mpTransitionState;
            if (transition != 0) {
                transition->handleEvent(0, 0);
            }
            break;
        }
        case 1:
            SSXApp->UseRealFE = 0;
            SSXApp->setNextModule(new ("cPreFELoadScreen", 0x100, 0) cPreFELoadScreen);
            return 0;
        }
    case 1:
        cFEFlowState_setValue(&gFlowState, 2, 0);
        return new ("cFEStateMainMenu", 0, 0) cFEStateMainMenu(mpEngine);
    case 59:
        cFEStateNet::setFEPath(1);
        return new ("cFEStateCharSelect", 0, 0) cFEStateCharSelect(mpEngine, pCurrentState->mUserNum);
    case 2:
        switch (pData) {
        case 11:
            cFEStateNet::setFEPath(0);
            return new ("cFEStateCharSelect", 0, 0) cFEStateCharSelect(mpEngine, 0);
        case 9:
            cFEStateNet::setFEPath(0);
            return new ("cFEStateCharSelect", 0, 0) cFEStateCharSelect(mpEngine, 0);
        case 22:
            cFEStateNet::setFEPath(0);
            return new ("cFEStateCharSelect", 0, 0) cFEStateCharSelect(mpEngine, 0);
        case 5:
#if RETAIL_VTABLES
            return cFEStateBonusMaterial_cFEStateBonusMaterial1(cMemMan_alloc(72, "cFEStateBonusMaterial", 0, 0),
                                                                mpEngine);
#else
            return new ("cFEStateBonusMaterial", 0, 0) cFEStateBonusMaterial(mpEngine);
#endif /* RETAIL_VTABLES */
        case 49:
            cFEStateNet::setFEPath(1);
#if RETAIL_VTABLES
            return cFEStateNetConfig_cFEStateNetConfig(cMemMan_alloc(2332, "cFEStateNetConfig", 0, 0), mpEngine);
#else
            return new ("cFEStateNetConfig", 0, 0) cFEStateNetConfig(mpEngine);
#endif /* RETAIL_VTABLES */
        }
    case 22:
        cFEPopupSelectMultiplayerMode::selectedMode = pData != 0;
        return new ("cFEStateCharSelect", 0, 0) cFEStateCharSelect(mpEngine, 0);
    case 23:
        SSXApp->setNextModule(new ("cPreGameLoadScreen", 0x100, 0) cPreGameLoadScreen);
        return 0;
    case 9:
    case 11:
        if (isOneGNS(cFEStateNet::fePath))
            return new ("cFEStateCharSetup", 0, 0) cFEStateCharSetup(mpEngine, 0);
        {
            int one = 1;
            cBENewRaceInterface* nr = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
            cBENewPlayerInterface* pl = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
            cBERaceDB* beRaceDB = &(*(&cBENewRaceInterface_newRace));
            switch (beRaceDB->cGamePath) {
            case 1:
                return new ("cFEStateCharSetup", 0, 0) cFEStateCharSetup(mpEngine, 0);
            case 0: {
                nr->setGameMode(4);
                nr->setGameEvent(12);
                if (pl->isFirstTimeWC(0)) {
                    cBENewRaceInterface::bIsBamLocation = one;
                    beRaceDB->iLocationIdx = 14;
                } else {
                    beRaceDB->iLocationIdx = pl->getLastHub(0);
                    cBENewRaceInterface::bIsBamLocation = one;
                }
                nr->submit();
                cFECustom::careerStartFlag = 1;
                SSXApp->setNextModule(new ("cPreGameLoadScreen", 0x100, 0) cPreGameLoadScreen);
                break;
            }
            case 2:
                return new ("cFEStateCharSetup", 0, 0) cFEStateCharSetup(mpEngine, pCurrentState->mUserNum);
            default:
                return 0;
            }
        }
        break;
    case 12:
        switch (pData) {
        case 0:
            if (isOneGNS(cFEStateNet::fePath))
                return new ("cFEStateOnlineMainMenu", 0, 0) cFEStateOnlineMainMenu(mpEngine);
            if (cFEPopupSelectMultiplayerMode::selectedMode != 0 && pCurrentState->mUserNum == 1)
                return new ("cFEStateMPCircuit", 0, 0) cFEStateMPCircuit(mpEngine);
            cBE::getBE()->getInterface(0);
            switch (cBENewRaceInterface_newRace.cGamePath) {
            case 0:
            case 1: {
                cUITemplate_MAP::mPeak = 1;
                cUITemplate_MAP::mMapStyle = 0;
                cUITemplate_MAP::mMapFEStart = 0;
#if RETAIL_VTABLES
                cUIState* eventSelect = cFEStateEventSelect_cFEStateEventSelect1(
                        cMemMan_alloc(828, "cFEStateEventSelect", 0, 0), mpEngine, 0);
#else
                cUIState* eventSelect = new ("cFEStateEventSelect", 0, 0) cFEStateEventSelect(mpEngine);
#endif /* RETAIL_VTABLES */
                eventSelect->mUserNum = 0;
                return eventSelect;
            }
            case 2:
                if (pCurrentState->mUserNum == 0)
                    return new ("cFEStateCharSelect", 0, 0) cFEStateCharSelect(mpEngine, 1);
                if (cFEPopupSelectMultiplayerMode::selectedMode != 0)
                    return new ("cFEStateMPCircuit", 0, 0) cFEStateMPCircuit(mpEngine);
                cUITemplate_MAP::mPeak = 1;
                cUITemplate_MAP::mMapStyle = 0;
                cUITemplate_MAP::mMapFEStart = 0;
#if RETAIL_VTABLES
                return cFEStateEventSelect_cFEStateEventSelect1(cMemMan_alloc(828, "cFEStateEventSelect", 0, 0),
                                                                mpEngine, 0);
#else
                return new ("cFEStateEventSelect", 0, 0) cFEStateEventSelect(mpEngine);
#endif /* RETAIL_VTABLES */
            }
            break;
        case 1:
            return cFEStateCharEquip_cFEStateCharEquip(cMemMan_alloc(2800, "cFEStateCharEquip", 0, 0), mpEngine,
                                                       pCurrentState->mUserNum, 0, 0);
        case 2:
            return cFEStateRiderDetail_cFEStateRiderDetail(cMemMan_alloc(84, "cFEStateRiderDetail", 0, 0), mpEngine,
                                                           pCurrentState->mUserNum);
        case 3:
            return new ("cFEStateAudioOptions", 0, 0) cFEStateAudioOptions(mpEngine, pCurrentState->mUserNum, 0);
        case 4:
            break;
        }
    case 13:
        switch (pData) {
        case 5:
            return new ("cFEStateRewardsRoom", 0, 0) cFEStateRewardsRoom(mpEngine, pCurrentState->mUserNum, 1);
        case 7:
            return new ("cFEStateUberTrick", 0, 0) cFEStateUberTrick(mpEngine, pCurrentState->mUserNum);
        case 9:
            return new ("cFEStateRiderBio", 0, 0) cFEStateRiderBio(mpEngine, pCurrentState->mUserNum);
        }
    case 16:
        return (cUIState*)(cFEStateRequestLine_cFEStateRequestLine(
            (cFEStateRequestLine*)(cMemMan_alloc(sizeof(cFEStateRequestLine), "cFEStateRequestLine", 0, 0)), mpEngine,
            pCurrentState->mUserNum, gInLodge));
    case 19:
        cBE::getBE()->getInterface(0);
        switch (cBENewRaceInterface_newRace.cGamePath) {
        case 0:
        case 1:
            return new ("cFEStateRuleSelect", 0, 0) cFEStateRuleSelect(mpEngine);
        case 2:
            return new ("cFEStateBraggingRights", 0, 0) cFEStateBraggingRights(mpEngine);
        }
        return new ("cFEStateRuleSelect", 0, 0) cFEStateRuleSelect(mpEngine);
    case 24:
        switch (pData) {
        case 28:
            return new ("cFEStateOptionsGame", 0, 0) cFEStateOptionsGame(mpEngine);
        case 29:
            return new ("cFEStateOptionsSound", 0, 0) cFEStateOptionsSound(mpEngine);
        case 30:
            return new ("cFEStateOptionsHUD", 0, 0) cFEStateOptionsHUD(mpEngine);
        case 31:
            return new ("cFEStateOptionsController", 0, 0) cFEStateOptionsController(mpEngine);
        case 32:
            mProfileLaunchScreen = 0x18;
            return new ("cFEStateOptionsSaveLoad", 0, 0) cFEStateOptionsSaveLoad(mpEngine);
        case 36:
            return new ("cFEOptionsCredits", 0, 0) cFEStateCredits(mpEngine);
        case 34:
            mProfileLaunchScreen = 34;
            return new ("cFEStateOptionsDeviceSelect", 0, 0) cFEStateOptionsDeviceSelect(mpEngine, 2, 1, 0);
        }
        break;
    case 32:
    case 37:
    case 38:
        switch (pData) {
        case 0:
            return new ("cFEStateOptionsDeviceSelect", 0, 0) cFEStateOptionsDeviceSelect(mpEngine, 2, 1, 0);
        case 1:
            return new ("cFEStateOptionsDeviceSelect", 0, 0) cFEStateOptionsDeviceSelect(mpEngine, 1, 0, 0);
        case 2:
            return new ("cFEStateOptionsDeviceSelect", 0, 0) cFEStateOptionsDeviceSelect(mpEngine, 2, 0, 0);
        }
        {
            int hi = pData >> 8;
            int lo = pData & 0xFF;
            return new ("cFEStateProfileLoad", 0, 0) cFEStateProfileLoad(mpEngine, hi, lo);
        }
    case 8:
        cBE::getBE()->getInterface(0);
        switch (cBENewRaceInterface_newRace.cGamePath) {
        case 0:
            return new ("cFEStateCharSelect", 0, 0) cFEStateCharSelect(mpEngine, 0);
        case 1:
        case 2:
            return new ("cFEStateCharSelect", 0, 0) cFEStateCharSelect(mpEngine, 0);
        }
        break;
    case 20:
    case 21:
        SSXApp->setNextModule(new ("cPreGameLoadScreen", 0x100, 0) cPreGameLoadScreen);
        break;
    case 39:
        switch (pData) {
        case 0: {
            cBE::getBE()->getInterface(4);
            cBENewRaceInterface* nr = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
            cBENewPlayerInterface* pl = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
            nr->setGameMode(4);
            nr->setGameEvent(12);
            cBENewRaceInterface_newRace.iLocationIdx = pl->getLastHub(0);
            cBENewRaceInterface::bIsBamLocation = 1;
            nr->submit();
            SSXApp->setNextModule(new ("cPreGameLoadScreen", 0x100, 0) cPreGameLoadScreen);
            break;
        }
        case 1:
            return cFEStateCharEquip_cFEStateCharEquip(cMemMan_alloc(2800, "cFEStateCharEquip", 0, 0), mpEngine, 0, 0,
                                                       1);
        case 2:
            return cFEStateCharEquip_cFEStateCharEquip(cMemMan_alloc(2800, "cFEStateCharEquip", 0, 0), mpEngine, 0, 1,
                                                       1);
        case 3:
            return new ("cFEStateBuyAttrib", 0, 0) cFEStateBuyAttrib(mpEngine);
        case 4:
            return new ("cFEStateLodgeRiderDetail", 0, 0) cFEStateLodgeRiderDetail(mpEngine);
        case 5:
            return new ("cFEStateAudioOptions", 0, 0) cFEStateAudioOptions(mpEngine, 0, 1);
        case 7:
            break;
        case 6:
            gInLodge = 0;
            cBE::getBE()->getInterface(4);
            return (cUIState*)((cFEStateTitle*)cMemMan_alloc(76, "cFEStateTitle", 0, 0))->cFEStateTitle1(mpEngine);
        }
        break;
    case 40:
        switch (pData) {
        case 9:
            return new ("cFEStateRewardsRoom", 0, 0) cFEStateRewardsRoom(mpEngine, pCurrentState->mUserNum, 1);
        case 10:
            return new ("cFEStateMountainRoom", 0, 0) cFEStateMountainRoom(mpEngine, pCurrentState->mUserNum);
        case 12:
            return new ("cFEStateUberTrick", 0, 0) cFEStateUberTrick(mpEngine, pCurrentState->mUserNum);
        case 13:
            return new ("cFEStateCareerStats", 0, 0) cFEStateCareerStats(mpEngine);
        case 15:
            return new ("cFEStateRiderBio", 0, 0) cFEStateRiderBio(mpEngine, pCurrentState->mUserNum);
        }
        break;
    case 43:
        return new ("cFEStatePeakRoom", 0, 0) cFEStatePeakRoom(mpEngine, pCurrentState->mUserNum, pData);
    case 44:
        return new ("cFEStateTrophyRoom", 0, 0)
            cFEStateTrophyRoom(mpEngine, pCurrentState->mUserNum, pData >> 16, pData & 0xFFFF);
    case 46:
        switch (pData) {
        case 3:
            return new ("cFEStateRewardGalleryPosters", 0, 0)
                cFEStateRewardGalleryPosters(mpEngine, pCurrentState->mUserNum, gInLodge);
        case 4:
            return new ("cFEStateRewardGalleryTradingCards", 0, 0)
                cFEStateRewardGalleryTradingCards(mpEngine, pCurrentState->mUserNum, gInLodge);
        case 5:
            return new ("cFEStateRewardGalleryConceptArts", 0, 0)
                cFEStateRewardGalleryConceptArts(mpEngine, pCurrentState->mUserNum, gInLodge);
        case 7:
            return new ("cFEStateRewardGalleryToys", 0, 0)
                cFEStateRewardGalleryToys(mpEngine, pCurrentState->mUserNum, gInLodge);
        case 6:
            return new ("cFEStateRewardGalleryVideos", 0, 0)
                cFEStateRewardGalleryVideos(mpEngine, pCurrentState->mUserNum, gInLodge);
        case 8:
            return new ("cFEStateRewardGalleryCheatChars", 0, 0)
                cFEStateRewardGalleryCheatChars(mpEngine, pCurrentState->mUserNum, gInLodge);
        }
        break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/fecustom", cFECustom_getPrevState);
#ifdef SKIP_ASM
extern "C" cUIState* cFEStateNetSSXWorld_cFEStateNetSSXWorld(void* mem, void* owner);
extern "C" cUIState* cFEStateLodge_cFEStateLodge(void* self, void* owner);

static inline bool IsMode1_1A16C0()
{
    return cFEStateNet::fePath == 1;
}

/**
 * Builds the state to go back to from the current front-end state (cFECustom_vtbl entry 5, getPrevState).
 *
 * Switches on the current state's id (+0xC) and returns a newly allocated (cMemMan_alloc) and constructed state: the
 * main menu, character select or character setup by the new race's cGamePath (newRace.cGamePath) and the user number (+0x44);
 * the lodge or lodge rider detail instead of character setup / rider detail while gInLodge is set; audio options;
 * event select (clearing cUITemplate_MAP::mMapStyle, setting cUITemplate_MAP::mMapFEStart); options; options
 * save/load; title; mountain, peak and rewards rooms; the online main menu or SSX world when cFEStateNet::fePath is 1.
 * For state 35 and out-of-range paths it goes by the custom interface's +0xC (24 options save/load, 9 character
 * select, 39 lodge). State 33 with @p stateData 1 sets the next app module to a new cPreGameLoadScreen and returns 0.
 *
 * @param desc  the current state
 * @param stateData   the state data passed along (picks the branch for state 33; the peak and rewards rooms get it)
 * @return the new state, or 0 when there is none
 */
cUIState* cFECustom::getPrevState(cUIState* desc, int stateData)
{
    switch (desc->mHashName) {
    case 9:
        if (IsMode1_1A16C0()) {
            return new ("cFEStateOnlineMainMenu", 0, 0) cFEStateOnlineMainMenu(mpEngine);
        }
        cBE::getBE()->getInterface(0);
        switch (cBENewRaceInterface_newRace.cGamePath) {
        case 1:
            return new ("cFEStateMainMenu", 0, 0) cFEStateMainMenu(mpEngine);
        case 0:
            return new ("cFEStateMainMenu", 0, 0) cFEStateMainMenu(mpEngine);
        case 2:
            if (desc->mUserNum == 1) {
                return new ("cFEStateCharSetup", 0, 0) cFEStateCharSetup(mpEngine, 0);
            }
            return new ("cFEStateMainMenu", 0, 0) cFEStateMainMenu(mpEngine);
        }
        break;
    case 23:
        return new ("cFEStateCharSelect", 0, 0) cFEStateCharSelect(mpEngine, 1);
    case 13:
    case 14:
    case 16:
        if (gInLodge != 0) {
            return new ("cFEStateLodge", 0, 0) cFEStateLodge(mpEngine);
        }
        return new ("cFEStateCharSetup", 0, 0) cFEStateCharSetup(mpEngine, desc->mUserNum);
    case 15:
    case 18:
        if (gInLodge != 0) {
            return new ("cFEStateLodgeRiderDetail", 0, 0) cFEStateLodgeRiderDetail(mpEngine);
        }
        return cFEStateRiderDetail_cFEStateRiderDetail(cMemMan_alloc(84, "cFEStateRiderDetail", 0, 0),
                                                       mpEngine, desc->mUserNum);
    case 17:
        return new ("cFEStateAudioOptions", 0, 0) cFEStateAudioOptions(mpEngine, desc->mUserNum, gInLodge);
    case 19:
        cBE::getBE()->getInterface(0);
        switch (cBENewRaceInterface_newRace.cGamePath) {
        case 0:
        case 1:
            return new ("cFEStateCharSetup", 0, 0) cFEStateCharSetup(mpEngine, 0);
        case 2:
            return new ("cFEStateCharSetup", 0, 0) cFEStateCharSetup(mpEngine, 1);
        }
        break;
    case 20: {
        cUITemplate_MAP::mMapFEStart = 1;
        cUITemplate_MAP::mMapStyle = 0;
#if RETAIL_VTABLES
        char* eventSelect = (char*)cFEStateEventSelect_cFEStateEventSelect1(
            cMemMan_alloc(828, "cFEStateEventSelect", 0, 0), mpEngine, 0);
#else
        char* eventSelect = (char*)new ("cFEStateEventSelect", 0, 0) cFEStateEventSelect(mpEngine);
#endif /* RETAIL_VTABLES */
        eventSelect[68] = 0;
        return (cUIState*)eventSelect;
    }
    case 21:
        cUITemplate_MAP::mMapFEStart = 1;
        cUITemplate_MAP::mMapStyle = 0;
#if RETAIL_VTABLES
        return cFEStateEventSelect_cFEStateEventSelect1(cMemMan_alloc(828, "cFEStateEventSelect", 0, 0), mpEngine, 0);
#else
        return new ("cFEStateEventSelect", 0, 0) cFEStateEventSelect(mpEngine);
#endif /* RETAIL_VTABLES */
    case 12:
        return new ("cFEStateCharSelect", 0, 0) cFEStateCharSelect(mpEngine, desc->mUserNum);
    case 8: {
        cBE::getBE()->getInterface(0);
        int gamePath = cBENewRaceInterface_newRace.cGamePath;
        if (gamePath >= 3) {
            goto other;
        }
        if (gamePath < 0) {
            goto other;
        }
    }
    case 5:
    case 11:
    case 22:
        return new ("cFEStateMainMenu", 0, 0) cFEStateMainMenu(mpEngine);
    case 35:
    other: {
        int sc = mProfileLaunchScreen;
        if (sc == 24) {
            return new ("cFEStateOptionsSaveLoad", 0, 0) cFEStateOptionsSaveLoad(mpEngine);
        } else if (sc == 9) {
            return new ("cFEStateCharSelect", 0, 0) cFEStateCharSelect(mpEngine, desc->mUserNum);
        } else if (sc == 39) {
            return new ("cFEStateLodge", 0, 0) cFEStateLodge(mpEngine);
        }
        break;
    }
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 36:
    case 37:
    case 38:
        return new ("cFEStateOptions", 0, 0) cFEStateOptions(mpEngine, 0);
    case 33:
        switch (stateData) {
        case 0:
            if (mProfileLaunchScreen == 34) {
                return new ("cFEStateOptions", 0, 0) cFEStateOptions(mpEngine, 0);
            }
            return new ("cFEStateOptionsSaveLoad", 0, 0) cFEStateOptionsSaveLoad(mpEngine);
        case 1:
            SSXApp->setNextModule(new ("cPreGameLoadScreen", 0x100, 0) cPreGameLoadScreen);
            break;
        case 2:
            if (IsMode1_1A16C0()) {
#if RETAIL_VTABLES
                return cFEStateNetSSXWorld_cFEStateNetSSXWorld(cMemMan_alloc(1744, "cFEStateNetSSXWorld", 0, 0),
                                                               mpEngine);
#else
                return new ("cFEStateNetSSXWorld", 0, 0) cFEStateNetSSXWorld(mpEngine);
#endif /* RETAIL_VTABLES */
            }
            break;
        }
        break;
    case 2:
    case 39:
        return (cUIState*)((cFEStateTitle*)cMemMan_alloc(76, "cFEStateTitle", 0, 0))->cFEStateTitle1(mpEngine);
    case 40:
    case 41:
        return new ("cFEStateLodge", 0, 0) cFEStateLodge(mpEngine);
    case 43:
        if (gInLodge != 0) {
            return new ("cFEStateLodgeRiderDetail", 0, 0) cFEStateLodgeRiderDetail(mpEngine);
        }
        return new ("cFEStateCharSetup", 0, 0) cFEStateCharSetup(mpEngine, desc->mUserNum);
    case 42:
        return new ("cFEStateLodgeRiderDetail", 0, 0) cFEStateLodgeRiderDetail(mpEngine);
    case 46:
        if (gInLodge != 0) {
            return new ("cFEStateLodgeRiderDetail", 0, 0) cFEStateLodgeRiderDetail(mpEngine);
        }
        return cFEStateRiderDetail_cFEStateRiderDetail(cMemMan_alloc(84, "cFEStateRiderDetail", 0, 0),
                                                       mpEngine, desc->mUserNum);
    case 44:
        return new ("cFEStateMountainRoom", 0, 0) cFEStateMountainRoom(mpEngine, desc->mUserNum);
    case 45:
        return new ("cFEStatePeakRoom", 0, 0) cFEStatePeakRoom(mpEngine, desc->mUserNum, stateData);
    case 47:
        return new ("cFEStateRewardsRoom", 0, 0) cFEStateRewardsRoom(mpEngine, desc->mUserNum, stateData != 0);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/fecustom", cFECustom_setPlayerCtrlMask);
#ifdef SKIP_ASM
/**
 * Stores the control mask byte of player @p index (+0x8 + index of the front end's custom interface).
 *
 * @param index  the player (a signed char)
 * @param val    the mask
 */
void cFECustom::setPlayerCtrlMask(char index, unsigned char val)
{
    mCtrlMask[(signed char)index] = val;
}
#endif

//100%
INCLUDE_ASM("fe/fecustom", cFECustom_getPlayerCtrlMask);
#ifdef SKIP_ASM
/**
 * Returns the control mask byte of player @p index (+0x8 + index of the front end's custom interface).
 *
 * State constructors copy it into the new state's mCtrlBits (+0x15).
 *
 * @param index  the player (a signed char)
 * @return the mask
 */
unsigned char cFECustom::getPlayerCtrlMask(char index) const
{
    return mCtrlMask[(signed char)index];
}
#endif
