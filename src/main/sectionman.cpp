#include "common.h"
#include "be/beinterface.h"
#include "object/skybox.h"
#include "pc_hook.h"
#include "render/ps2bezierman.h"
#include "camera/camera.h"
#include "visualfx/lensfx.h"
#include "world/worldcache.h"
#include "visualfx/fog.h"
#include "sound/ssxaudio.h"
#include "be/beintnewrace.h"
#include "main/sectionman.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/gamestate.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "be/be.h"
#include "main/gamemode.h"
#include "ui/uiengine.h"
#include "bx/memory.h"
#include "libc.h"
#include "render/irradiance.h"

//100%
INCLUDE_ASM("main/sectionman", __11cSectionManP5cGame);
#ifdef SKIP_ASM
extern "C" void init__11cSectionMan(cSectionMan* self);

/**
 * Constructs the section manager for a game and initializes it.
 *
 * @param Game  the game (cGame*) that owns it
 */
cSectionMan::cSectionMan(cGame* Game)
{
    mpGame = Game;
    init();
}
#endif

//100%
INCLUDE_ASM("main/sectionman", _$_11cSectionMan);
#ifdef SKIP_ASM
/**
 * Destroys the section manager; it owns nothing, so this only frees the object when asked to.
 */
cSectionMan::~cSectionMan()
{
}
#endif

//100%
INCLUDE_ASM("main/sectionman", init__11cSectionMan);
#ifdef SKIP_ASM
struct cWorldView;

static inline cWorldView* gameWorldView_22CD40(void* self)
{
    return (cWorldView*)(*(char**)*(char**)(*(char**)((char*)self + 0x1B0) + 0x10) + 0x10);
}

/**
 * Resets the section manager: maps each back-end section to its world section by name and clears all state.
 *
 * All 50 sections start empty; section 49 maps to world section 0 unless a name matches. The location starts
 * at
 * 0x16, streaming is ready and the event pool is rebuilt.
 */
void cSectionMan::init()
{
    cBENewRaceInterface* iface = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    int i;
    unsigned int j;

    for (int k = 0; k < 50; k++) {
        cSectionMan::mSectionMap[k].iWorldSectionID = -1;
        cSectionMan::mSectionMap[k].State = 0;
    }
    cSectionMan::mSectionMap[49].iWorldSectionID = 0;
    for (i = 0; i < 50; i++) {
        for (j = 0; j < (unsigned int)gameWorldView_22CD40(this)->getNumSections(); j++) {
            void* name = iface->getSectionFile(i);
            if (strcmp((const char*)name, (const char*)(gameWorldView_22CD40(this)->getSectionName(j))) == 0) {
                cSectionMan::mSectionMap[i].iWorldSectionID = j;
            }
        }
    }
    mMode = 0;
    mModeState = 0;
    mbLocationIsActivated = 0;
    mWaitTransport = 0;
    mModeReset = 0;
    mBELocationID = 22;
    m_bStreamReady = 1;
    initEventPool();
    m_iNextSkySectionID = -1;
    m_bTriggerSkySwap = 0;
    m_bSkySwapPending = 0;
    mStreamRate = 0;
}
#endif

//100%
INCLUDE_ASM("main/sectionman", cSectionMan_load);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// A location's sections (cSectionMan_mLocationMap; On Tour tLocationMap, field names from it).
struct sGroup_CEA8 {
    int LocationID;           // 0x0
    int iNumSection;          // 0x4
    int iBESkySectionID;      // 0x8 (-1: the default sky, 0x31)
    int iBETransportSectionID; // 0xC (-1: none)
    int iBESectionID[6];      // 0x10
};
struct sMode_CEA8 {
    int f0;
    int mode;       // 0x4
};
extern sGroup_CEA8 cSectionMan_mLocationMap_CEA8[] __asm__("cSectionMan_mLocationMap");
extern sMode_CEA8 cSectionMan_mLocationModeMap[] __asm__("cSectionMan_mLocationModeMap");
extern "C" void cSectionMan_unloadSection(cSectionMan* self, int idx);
extern "C" void cSectionMan_loadSection(cSectionMan* self, int idx);
extern "C" void cSectionMan_loadMode(cSectionMan* self, int a1);

// PORT: the unit's other callers declare (void*, int, char*); the body reads three ints, bound by asm label

// Shared with cSectionMan_activate: true for a real section id (0x31 = no section).
static inline bool IsSection(const int& id)
{
    return id != 0x31;
}

/**
 * Loads a location: unloads the world sections it does not use and loads the ones it does.
 *
 * Unloads each of the 0x32 sections that is not in the location's list (cSectionMan_mLocationMap) and not one of the kept
 * sections 0x2B-0x30, stores the location at +0x1BC (clearing +0x1C0), loads the location's sections, its sky
 * section (default 0x31; +0x1A4 cleared first) and its transport section, then the mode with cSectionMan_loadMode.
 * kSMMode_Default means the location's default mode from cSectionMan_mLocationModeMap.
 *
 * @param idx   the location (On Tour eBELocationID)
 * @param mode  the section manager mode, or kSMMode_Default for the location's default
 */
void cSectionMan::load(int idx, eSectionManMode mode)
{
    int resolvedMode;
    if (mode == kSMMode_Default) {
        resolvedMode = cSectionMan_mLocationModeMap[idx].mode;
    } else {
        resolvedMode = mode;
    }
    int skySection = 49;
    if (cSectionMan_mLocationMap_CEA8[idx].iBESkySectionID >= 0) {
        skySection = cSectionMan_mLocationMap_CEA8[idx].iBESkySectionID;
    }
    for (int i = 0; i < 50; i++) {
        int found = 1;
        for (int j = 0; j < cSectionMan_mLocationMap_CEA8[idx].iNumSection; j++) {
            if (i == cSectionMan_mLocationMap_CEA8[idx].iBESectionID[j]) {
                found = 0;
                break;
            }
        }
        if ((unsigned)(i - 44) <= 4) {
            found = 0;
        }
        if (i == 43) {
            found = 0;
        }
        if (found) {
            unloadSection(i);
        }
    }
    mBELocationID = idx;
    mbLocationIsActivated = 0;
    for (int k = 0; k < cSectionMan_mLocationMap_CEA8[idx].iNumSection; k++) {
        loadSection(cSectionMan_mLocationMap_CEA8[idx].iBESectionID[k]);
    }
    if (IsSection(skySection)) {
        m_bTriggerSkySwap = 0;
        loadSection(skySection);
    }
    int transportSection = cSectionMan_mLocationMap_CEA8[idx].iBETransportSectionID;
    if (transportSection >= 0) {
        loadSection(transportSection);
    }
    loadMode(resolvedMode);
}
#endif

//100%
INCLUDE_ASM("main/sectionman", cSectionMan_activate);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Shared with cSectionMan_activate: true for a real section id (0x31 = no section).
// A location's sections (cSectionMan_mLocationMap; On Tour tLocationMap, field names from it).
struct sGroup_D088 {
    int LocationID;           // 0x0
    int iNumSection;          // 0x4
    int iBESkySectionID;      // 0x8 (-1: the default sky, 0x31)
    int iBETransportSectionID; // 0xC (-1: none)
    int iBESectionID[6];      // 0x10
};
// One cSectionMan::mLocationModeMap entry (On Tour struct tLocationModeMap, 0x8).
struct sPair_D088 {
    int LocationID;     // 0x0 [O] eBELocationID
    int Mode;           // 0x4 [O] eSectionManMode
};
extern sGroup_D088 cSectionMan_mLocationMap_D088[] __asm__("cSectionMan_mLocationMap");
extern sPair_D088 cSectionMan_mLocationModeMap_D088[] __asm__("cSectionMan_mLocationModeMap");

/**
 * Activates a location: unloads every section it does not use, activates its sections and sky, then its event
 * mode.
 *
 * Sky sections 0x2B-0x30 are never unloaded here. kSMMode_Default uses the location's own mode.
 *
 * @param idx  the location (On Tour eBELocationID LocationID)
 * @param mode  the event mode (On Tour eSectionManMode Mode)
 */
void cSectionMan::activate(int idx, eSectionManMode mode)
{
    int sectionMode;
    if (mode == kSMMode_Default) {
        sectionMode = cSectionMan_mLocationModeMap_D088[idx].Mode;
    } else {
        sectionMode = mode;
    }
    int skySection = 49;
    if (cSectionMan_mLocationMap_D088[idx].iBESkySectionID >= 0) {
        skySection = cSectionMan_mLocationMap_D088[idx].iBESkySectionID;
    }
    for (int i = 0; i < 50; i++) {
        int found = 1;
        for (int j = 0; j < cSectionMan_mLocationMap_D088[idx].iNumSection; j++) {
            if (i == cSectionMan_mLocationMap_D088[idx].iBESectionID[j]) {
                found = 0;
                break;
            }
        }
        if ((unsigned)(i - 44) <= 4) {
            found = 0;
        }
        if (i == 43) {
            found = 0;
        }
        if (found) {
            unloadSection(i);
        }
    }
    mbLocationIsActivated = 1;
    mBELocationID = idx;
    for (int k = 0; k < cSectionMan_mLocationMap_D088[idx].iNumSection; k++) {
        activateSection(cSectionMan_mLocationMap_D088[idx].iBESectionID[k]);
    }
    setSky(idx);
    if (IsSection(skySection)) {
        activateSection(skySection);
    }
    int transportSection = cSectionMan_mLocationMap_D088[idx].iBETransportSectionID;
    if (transportSection >= 0) {
        activateSection(transportSection);
    }
    activateMode(sectionMode);
}
#endif

//100%
INCLUDE_ASM("main/sectionman", cSectionMan_isLoaded);
#ifdef SKIP_ASM
struct sGroup_D278 {
    int LocationID;           // 0x0
    int iNumSection;          // 0x4
    int iBESkySectionID;      // 0x8
    int iBETransportSectionID; // 0xC
    int iBESectionID[6];      // 0x10
};
extern sGroup_D278 cSectionMan_mLocationMap_D278[] __asm__("cSectionMan_mLocationMap");
extern "C" int cSectionMan_isSectionLoaded(cSectionMan* self, int id);

/**
 * Tells whether all of a location's world sections are loaded.
 *
 * Checks each section in the location's list (cSectionMan_mLocationMap) and its optional sky and transport sections (when they exist in
 * cSectionMan::mSectionMap) with cSectionMan_isSectionLoaded.
 *
 * @param idx  the location (On Tour eBELocationID)
 * @return 1 when everything is loaded, else 0
 */
int cSectionMan::isLoaded(int idx)
{
    int ok = 1;
    for (int i = 0; i < cSectionMan_mLocationMap_D278[idx].iNumSection; i++) {
        if (this->isSectionLoaded(cSectionMan_mLocationMap_D278[idx].iBESectionID[i]) == 0) {
            ok = 0;
            break;
        }
    }
    int skySection = cSectionMan_mLocationMap_D278[idx].iBESkySectionID;
    if (skySection >= 0 && cSectionMan::mSectionMap[skySection].iWorldSectionID >= 0) {
        if (this->isSectionLoaded(skySection) == 0) {
            ok = 0;
        }
    }
    int transportSection = cSectionMan_mLocationMap_D278[idx].iBETransportSectionID;
    if (transportSection >= 0 && cSectionMan::mSectionMap[transportSection].iWorldSectionID >= 0) {
        if (this->isSectionLoaded(transportSection) == 0) {
            ok = 0;
        }
    }
    return ok;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/sectionman", isActive__11cSectionMani);
#ifdef SKIP_ASM
/**
 * Says whether a location is loaded and activated: cSectionMan_isLoaded (all its sections loaded) and mbLocationIsActivated.
 *
 * @param location  the location (On Tour eBELocationID LocationID)
 * @return 1 when the location's sections are loaded and mbLocationIsActivated is set, else 0
 */
int cSectionMan::isActive(int location)
{
    int active = 0;
    if (isLoaded(location) != 0) {
        active = mbLocationIsActivated != 0;
    }
    return active;
}
#endif

//100%
INCLUDE_ASM("main/sectionman", cSectionMan_loadSection);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Queues a section for loading unless it is already loaded or on its way.
 *
 * An empty or unloading section (kSectionMap_Empty, kSectionMap_UnLoading) becomes kSectionMap_LoadQueue; one queued
 * for unload (kSectionMap_UnLoadQueue) goes back to kSectionMap_Loaded.
 *
 * @param idx  the back-end section (On Tour eBESectionID SectionID)
 */
void cSectionMan::loadSection(int idx)
{
    if (cSectionMan::mSectionMap[idx].iWorldSectionID >= 0) {
        int changed = 0;
        switch (cSectionMan::mSectionMap[idx].State) {
        case kSectionMap_UnLoadQueue:
            cSectionMan::mSectionMap[idx].State = kSectionMap_Loaded;
            changed = 1;
            break;
        case kSectionMap_Empty: case kSectionMap_UnLoading:
            cSectionMan::mSectionMap[idx].State = kSectionMap_LoadQueue;
            changed = 1;
            break;
        case kSectionMap_Loaded:
        case kSectionMap_Active:
        case kSectionMap_LoadQueue:
        case kSectionMap_LoadActivateQueue:
        case kSectionMap_Loading:
        case kSectionMap_LoadingActivate:
            break;
        }
        if (changed) {
            addActiveEvent(idx);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/sectionman", cSectionMan_activateSection);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
void cWorldView_activateSection_478(void* mgr, int handle) __asm__("activateSection__10cWorldViewUi");

/**
 * Makes a section active: at once when it is loaded, otherwise once its load finishes.
 *
 * A loaded section (kSectionMap_Loaded, or kSectionMap_UnLoadQueue) is activated in the world view
 * (kSectionMap_Active); empty, unloading or load-queued sections become kSectionMap_LoadActivateQueue, and one
 * kSectionMap_Loading is marked to activate when loaded (kSectionMap_LoadingActivate).
 *
 * @param i  the back-end section (On Tour eBESectionID SectionID)
 */
void cSectionMan::activateSection(int i)
{
    int changed;
    if (cSectionMan::mSectionMap[i].iWorldSectionID < 0)
        return;
    changed = 0;
    switch (cSectionMan::mSectionMap[i].State) {
    case kSectionMap_Empty:
        cSectionMan::mSectionMap[i].State = kSectionMap_LoadActivateQueue;
        changed = 1;
        break;
    case kSectionMap_UnLoading:
        cSectionMan::mSectionMap[i].State = kSectionMap_LoadActivateQueue;
        changed = 1;
        break;
    case kSectionMap_LoadQueue:
        cSectionMan::mSectionMap[i].State = kSectionMap_LoadActivateQueue;
        changed = 1;
        break;
    case kSectionMap_Loading:
        cSectionMan::mSectionMap[i].State = kSectionMap_LoadingActivate;
        changed = 1;
        break;
    case kSectionMap_Loaded:
    case kSectionMap_UnLoadQueue:
        cSectionMan::mSectionMap[i].State = kSectionMap_Active;
        cWorldView_activateSection_478(*(char**)(char*)mpGame->World + 0x10,
                cSectionMan::mSectionMap[i].iWorldSectionID);
        changed = 1;
        break;
    case kSectionMap_LoadingActivate:
        break;
    }
    if (changed)
        addActiveEvent(i);
}
#endif

//100%
INCLUDE_ASM("main/sectionman", cSectionMan_unloadSection);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Queues a section for unloading: a load-queued one goes back to kSectionMap_Empty, a loaded, active or loading one
 * to kSectionMap_UnLoadQueue.
 *
 * @param idx  the back-end section (On Tour eBESectionID SectionID)
 */
void cSectionMan::unloadSection(int idx)
{
    if (cSectionMan::mSectionMap[idx].iWorldSectionID >= 0) {
        int changed = 0;
        switch (cSectionMan::mSectionMap[idx].State) {
        case kSectionMap_LoadQueue:
            cSectionMan::mSectionMap[idx].State = kSectionMap_Empty;
            changed = 1;
            break;
        case kSectionMap_Loaded: case kSectionMap_Active: case kSectionMap_Loading:
            cSectionMan::mSectionMap[idx].State = kSectionMap_UnLoadQueue;
            changed = 1;
            break;
        case kSectionMap_Empty:
        case kSectionMap_LoadActivateQueue:
        case kSectionMap_UnLoadQueue:
        case kSectionMap_UnLoading:
        case kSectionMap_LoadingActivate:
            break;
        }
        if (changed) {
            addActiveEvent(idx);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/sectionman", cSectionMan_loadMode);
#ifdef SKIP_ASM
/**
 * Starts preloading an event mode when no mode change is in progress.
 *
 * @param Mode  the event mode (On Tour eSectionManMode Mode); 0 does nothing
 */
void cSectionMan::loadMode(int Mode)
{
    if (Mode != 0 && mModeState == 0) {
        mModeState = 1;
        mMode = Mode;
    }
}
#endif

//100%
INCLUDE_ASM("main/sectionman", cSectionMan_activateMode);
#ifdef SKIP_ASM
/**
 * Requests a switch to an event mode, after its preload finishes when one is running.
 *
 * Idle, it stores the mode and goes to kSectionM_PreLoadQueueWait; a queued preload (kSectionM_PreLoadQueue) also
 * goes to kSectionM_PreLoadQueueWait and a running one (kSectionM_PreLoading) to kSectionM_PreLoadingWait.
 *
 * @param flag  the event mode (On Tour eSectionManMode Mode); kSMMode_None does nothing
 */
// From peak3project's fork (github.com/peak3project/ssx3).
void cSectionMan::activateMode(int flag)
{
    if (flag == 0) {
        return;
    }
    switch (mModeState) {
    case kSectionM_Idle:
        mMode = flag;
        mModeState = kSectionM_PreLoadQueueWait;
        break;
    case kSectionM_PreLoadQueue:
        mModeState = kSectionM_PreLoadQueueWait;
        break;
    case kSectionM_PreLoading:
        mModeState = kSectionM_PreLoadingWait;
        break;
    case kSectionM_PreLoadQueueWait:
    case kSectionM_PreLoadingWait:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/sectionman", cSectionMan_eventbegin);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


static inline bool Is_22D6C8(int m, int v)
{
    return m == v;
}

/**
 * Switches the race setup to the event the rider has entered while riding freely, and starts it.
 *
 * Only offline in kGAMEMODE_FREERIDE, outside locations 14-16, not for kSMMode_Freeride and only while riding
 * (kGFSM_Riding). Maps the section mode to the back end's game mode and event (race, slopestyle, big air, pipe, time
 * challenge), resets the riders' stat totals, initializes the game mode and enters kGFSM_EventStart.
 *
 * @param mode  the event mode (On Tour eSectionManMode Mode)
 */
void cSectionMan::eventbegin(int mode)
{
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    int skip = cBENewRaceInterface_newRace.cGamePath != 0
               || !Is_22D6C8(cBENewRaceInterface_newRace.cGameMode, kGAMEMODE_FREERIDE)
               || (unsigned int)(mBELocationID - 14) < 3 || mode == kSMMode_Freeride;
    if (skip) {
        return;
    }
    cBE::setState(0);
    if (SSXApp->Game->mCurrentStateID != kGFSM_Riding) {
        return;
    }
    SSXApp->Game->AI->resetRidersStatTotals();
    cSSXApp* app = SSXApp;
    app->Game->AI->EventTimerTick = 0;
    if ((unsigned int)(app->Game->SectionMan->mBELocationID - 14) < 3) {
        race->setGameMode(kGAMEMODE_FREERIDE);
        race->setGameEvent(kGAMEEVENT_FREERIDE);
    } else {
        switch (mode) {
        case kSMMode_Race:
            race->setGameMode(kGAMEMODE_RACE);
            race->setGameEvent(kGAMEEVENT_RACE);
            break;
        case kSMMode_SlopeStype:
            race->setGameMode(kGAMEMODE_SLOPESTYLE);
            race->setGameEvent(kGAMEEVENT_SLOPESTYLE);
            break;
        case kSMMode_BigAir:
            race->setGameMode(kGAMEMODE_BIGAIR);
            race->setGameEvent(kGAMEEVENT_BIGAIR);
            break;
        case kSMMode_HalfPipe:
            race->setGameMode(kGAMEMODE_HALFPIPE);
            race->setGameEvent(kGAMEEVENT_SUPERPIPE);
            break;
        case kSMMode_TimeChallenge:
            race->setGameMode(kGAMEMODE_TIMECHALLENGE);
            race->setGameEvent(kGAMEEVENT_RIVALTIME);
            break;
        case kSMMode_None:
        case kSMMode_Freeride:
            break;
        }
    }
    race->submit();
    SSXApp->GameModeMan->initGameMode(cBENewRaceInterface_newRace.cGameEvent);
    mpGame->setState(kGFSM_EventStart, 1, 0);
}
#endif

//100%
INCLUDE_ASM("main/sectionman", update__11cSectionMan);
#ifdef SKIP_ASM
struct cWorldView;
extern "C" void cSectionMan_skyLoadComplete(cSectionMan* self, int v);
extern "C" void skySwap__11cSectionMan(cSectionMan* self);
extern "C" void preLoadMode__11cSectionMan(cSectionMan* self);
extern "C" void changeMode__11cSectionMan(cSectionMan* self);
extern "C" int* getNextActiveEvent__11cSectionManP16tSectionManEvent(void* self, int* node);
extern "C" void sectionLoaded__5cGameUi(void* game, int section);
extern "C" void setBandWidthLimit__10cStreamMani(void* p, int v);
extern char str_data_worlds_b[];
extern char str_data_worlds_c[];

static inline cWorldView* gameWorldView_22D8D8(void* self)
{
    return (cWorldView*)(*(char**)*(char**)(*(char**)((char*)self + 0x1B0) + 0x10) + 0x10);
}

/**
 * Runs the section streaming each frame: advances queued loads and unloads, the sky swap and the event-mode
 * switch.
 *
 * Finished sections leave the active list (a finished kSECTIONTYPE_SKY section goes to skyLoadComplete); queued
 * loads start only when no unload is pending. It then picks the stream bandwidth (eStreamRate: kStreamRate_NormalLoad1
 * while loading, kStreamRate_WaitLoad while a mode switch holds the stream) and sets m_bStreamReady.
 */
void cSectionMan::update()
{
    char buf[0x100];
    if (m_bSkySwapPending != 0) {
        skySwap();
    }
    int* node = getNextActiveEvent__11cSectionManP16tSectionManEvent(this, 0);
    int* prev = 0;
    if (node == 0 && mModeState == kSectionM_Idle) {
        return;
    }
    int busy = 0;
    cBENewRaceInterface* iface = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    int changed = 0;
    int forceOff = 0;
    int pending = 0;
    while (node != 0) {
        int idx = *node;
        int remove = 0;
        int section = cSectionMan::mSectionMap[idx].iWorldSectionID;
        switch (cSectionMan::mSectionMap[idx].State) {
        case kSectionMap_UnLoading:
            if (gameWorldView_22D8D8(this)->isSectionUnLoaded(section)) {
                cSectionMan::mSectionMap[idx].State = kSectionMap_Empty;
            } else {
                busy = 1;
            }
            break;
        case kSectionMap_UnLoadQueue:
            if (gameWorldView_22D8D8(this)->unloadSection(section)) {
                cSectionMan::mSectionMap[idx].State = kSectionMap_UnLoading;
                mpGame->sectionUnloading(section);
            }
            busy = 1;
            break;
        case kSectionMap_Loading:
            if (gameWorldView_22D8D8(this)->isSectionLoaded(section)) {
                cSectionMan::mSectionMap[idx].State = kSectionMap_Loaded;
                sectionLoaded__5cGameUi(mpGame, section);
            } else {
                changed = 1;
            }
            break;
        case kSectionMap_LoadingActivate:
            if (gameWorldView_22D8D8(this)->isSectionLoaded(section)) {
                cSectionMan::mSectionMap[idx].State = kSectionMap_Active;
                sectionLoaded__5cGameUi(mpGame, section);
                gameWorldView_22D8D8(this)->activateSection(section);
            } else {
                changed = 1;
                forceOff = 1;
            }
            break;
        case kSectionMap_LoadQueue:
            pending = 1;
            break;
        case kSectionMap_LoadActivateQueue:
            pending = 1;
            forceOff = 1;
            break;
        case kSectionMap_Loaded:
            if (iface->getSectionType(idx) == kSECTIONTYPE_SKY) {
                skyLoadComplete(idx);
            }
            remove = 1;
            break;
        case kSectionMap_Active:
            if (iface->getSectionType(idx) == kSECTIONTYPE_SKY) {
                skyLoadComplete(idx);
            }
            if (m_bSkySwapPending != 0) {
                skySwap();
            }
            remove = 1;
            break;
        case kSectionMap_Empty:
            remove = 1;
            break;
        }
        if (remove) {
            removeActiveEvent((tSectionManEvent*)prev, (tSectionManEvent*)node);
            node = prev;
        }
        prev = node;
        node = getNextActiveEvent__11cSectionManP16tSectionManEvent(this, prev);
    }
    if (!busy && pending) {
        int* n = getNextActiveEvent__11cSectionManP16tSectionManEvent(this, 0);
        char* fmt = (unsigned int)gameWorldView_22D8D8(
                this)->getNumSections() >= 2 ? str_data_worlds_b : str_data_worlds_c;
        for (; n != 0; n = getNextActiveEvent__11cSectionManP16tSectionManEvent(this, n)) {
            int idx = *n;
            int section = cSectionMan::mSectionMap[idx].iWorldSectionID;
            sprintf(buf, "%s%s", fmt, iface->getSectionFile(idx));
            int* state = &cSectionMan::mSectionMap[idx].State;
            if (*state == kSectionMap_LoadQueue) {
                if (gameWorldView_22D8D8(
                        this)->loadSection(section,
                                          cWorldCache::m_SectionLoadPriority[cSectionMan::mSectionMap[idx].Priority])) {
                    changed = 1;
                    *state = kSectionMap_Loading;
                }
            } else if (*state == kSectionMap_LoadActivateQueue) {
                if (gameWorldView_22D8D8(
                        this)->loadSection(section,
                                          cWorldCache::m_SectionLoadPriority[cSectionMan::mSectionMap[idx].Priority])) {
                    *state = kSectionMap_LoadingActivate;
                    changed = 1;
                    forceOff = 1;
                }
            }
        }
    }
    if (changed) {
        mStreamRate = kStreamRate_NormalLoad1;
    } else if (mbLocationIsActivated == 0) {
        mStreamRate = kStreamRate_NormalLoad2;
    } else {
        cWorldCache* w = (cWorldCache*)(*(char**)(char*)mpGame->World);
        if (w->m_WorldView.m_StreamFocus[0].m_bActive != 0 && w->m_WorldView.m_StreamFocus[1].m_bActive != 0) {
            mStreamRate = kStreamRate_Default2Player;
        } else {
            mStreamRate = kStreamRate_Default1Player;
        }
    }
    int hold = 0;
    switch ((unsigned int)mModeState) {
    case kSectionM_Idle:
        break;
    case kSectionM_PreLoadQueue:
        preLoadMode();
        mModeState = kSectionM_PreLoading;
        break;
    case kSectionM_PreLoading:
        break;
    case kSectionM_PreLoadQueueWait:
        hold = 1;
        preLoadMode();
        mModeState = kSectionM_PreLoadingWait;
        break;
    case kSectionM_PreLoadingWait:
        if (forceOff) {
            hold = 1;
        } else if (isPreLoadModeDone() != 0) {
            changeMode();
            mModeState = kSectionM_Idle;
            mMode = kSMMode_None;
        } else {
            hold = 1;
        }
        break;
    }
    if (forceOff || hold) {
        m_bStreamReady = 0;
        mStreamRate = kStreamRate_WaitLoad;
    } else {
        m_bStreamReady = 1;
    }
    setBandWidthLimit__10cStreamMani(*(char**)(char*)mpGame->World + 0x300,
                                 cSectionMan::mStreamBandWidthRates[mStreamRate]);
}
#endif

//100%
INCLUDE_ASM("main/sectionman", cSectionMan_skyLoadComplete);
#ifdef SKIP_ASM
/**
 * Records a newly loaded sky section, activates it and marks the sky swap pending.
 *
 * @param SectionID  the sky's back-end section
 */
void cSectionMan::skyLoadComplete(int SectionID)
{
    if (m_iNextSkySectionID != SectionID) {
        m_iNextSkySectionID = SectionID;
        activateSection(SectionID);
        m_bSkySwapPending = 1;
    }
}
#endif

//100%
INCLUDE_ASM("main/sectionman", skySwap__11cSectionMan);
#ifdef SKIP_ASM
void cSkyBox_reset(void* self) __asm__("reset__7cSkyBox");

/**
 * Swaps to the pending sky once triggered: unloads the other sky sections and switches the sky object's
 * section.
 */
void cSectionMan::skySwap()
{
    if (m_bSkySwapPending == 0) {
        return;
    }
    if (m_bTriggerSkySwap == 0) {
        return;
    }
    if (PC_HOOK_HANDLED(sky_swap, this)) // PC: a multi-rider world keeps every sky; each view draws its own
        return;                         // rider's (pc/net/freeride.cpp)
    int i;
    for (i = 44; i < 49; i++) {
        if (i != m_iNextSkySectionID) {
            unloadSection(i);
        }
    }
    int id = cSectionMan::mSectionMap[m_iNextSkySectionID].iWorldSectionID;
    cSkyBox* skyBox = mpGame->SkyBox;
    if (skyBox->m_iSectionID != id) {
        cSkyBox_reset(skyBox);
        mpGame->SkyBox->setSection(id);
    }
    m_bTriggerSkySwap = 0;
    m_bSkySwapPending = 0;
    m_iNextSkySectionID = -1;
}
#endif

//100%
INCLUDE_ASM("main/sectionman", preLoadMode__11cSectionMan);
#ifdef SKIP_ASM
/**
 * Starts preloading the next event: stores the location in the race setup and notifies the game flow (0xB,
 * then 0xA).
 */
void cSectionMan::preLoadMode()
{
    mpGame->setState(11, 0, 1);
    cBEInterface* iface = cBE::getBE()->getInterface(0);
    cBENewRaceInterface_newRace.iLocationIdx = mBELocationID;
    cBENewRaceInterface::bIsBamLocation = 1;
    iface->submit();
    mpGame->setPreloadState(10);
}
#endif

extern "C" void* isPreloadedStateReady__5cGame(int);

//100%
INCLUDE_ASM("main/sectionman", isPreLoadModeDone__11cSectionMan);
#ifdef SKIP_ASM
/**
 * Tells whether the preloaded game state is ready: asks cGame::isPreloadedStateReady on mpGame (+0x1B0).
 *
 * @return cGame::isPreloadedStateReady's answer (nonzero when ready)
 */
void* cSectionMan::isPreLoadModeDone()
{
    return isPreloadedStateReady__5cGame((int)mpGame);
}
#endif

//100%
INCLUDE_ASM("main/sectionman", changeMode__11cSectionMan);
#ifdef SKIP_ASM
extern "C" int* getLocation__C19cBENewRaceInterface(void* iface);

/**
 * Finishes an event-mode switch: sets the location's sky, resets the AI if requested (mModeReset), notifies
 * the game flow.
 */
void cSectionMan::changeMode()
{
    setSky(*getLocation__C19cBENewRaceInterface(cBE::getBE()->getInterface(0)));
    if (mModeReset != 0) {
        mModeReset = 0;
        SSXApp->Game->AI->restart(AIS_PreRace);
    }
    mpGame->setState(10, 0, 0);
}
#endif

//100%
INCLUDE_ASM("main/sectionman", cSectionMan_isSectionLoaded);
#ifdef SKIP_ASM
/**
 * Tells whether a back-end section is loaded or active.
 *
 * @param SectionID  the back-end section (On Tour eBESectionID SectionID)
 * @return true when the section's state is kSectionMap_Loaded or kSectionMap_Active
 */
bool cSectionMan::isSectionLoaded(int SectionID)
{
    int loadState = cSectionMan::mSectionMap[SectionID].State;
    return (unsigned int)(loadState - 1) < 2;
}
#endif

//100%
INCLUDE_ASM("main/sectionman", cSectionMan_getWorldSectionIDFromBELocationID);
#ifdef SKIP_ASM
/**
 * Returns the world section of a location's main section.
 *
 * @param LocationID  the location (On Tour eBELocationID LocationID)
 * @return the world section ID, or -1 when it is not in the world
 */
int cSectionMan::getWorldSectionIDFromBELocationID(int LocationID)
{
    return cSectionMan::mSectionMap[cSectionMan_mLocationMap_D088[LocationID].iBESectionID[0]].iWorldSectionID;
}
#endif

//100%
INCLUDE_ASM("main/sectionman", cSectionMan_getWorldSectionIDFromBESectionID);
#ifdef SKIP_ASM
/**
 * Returns the world section a back-end section maps to.
 *
 * @param SectionID  the back-end section (On Tour eBESectionID SectionID)
 * @return the world section ID, or -1 when it is not in the world
 */
int cSectionMan::getWorldSectionIDFromBESectionID(int SectionID)
{
    return cSectionMan::mSectionMap[SectionID].iWorldSectionID;
}
#endif

//100%
INCLUDE_ASM("main/sectionman", getBESectionIDFromWorldSectionID__11cSectionMani);
#ifdef SKIP_ASM
/**
 * Finds the back-end section that maps to a world section.
 *
 * @param WorldSectionID  the world section (On Tour WorldSectionID)
 * @return the back-end section, or 50 when none maps to it
 */
int cSectionMan::getBESectionIDFromWorldSectionID(int WorldSectionID)
{
    int i;
    for (i = 0; i < 50; i++) {
        if (WorldSectionID == cSectionMan::mSectionMap[i].iWorldSectionID) {
            return i;
        }
    }
    return 50;
}
#endif


//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/sectionman", gotoLocation__11cSectionMani);
#ifdef SKIP_ASM
/**
 * Activates a location (cSectionMan_activate(.., 1)) and sets mModeReset, but only off the career path.
 *
 * Does nothing unless the new-race game path (newRace.cGamePath) is 0. The new-race interface
 * is fetched but not used.
 *
 * @param location  the location id (On Tour eBELocationID location)
 */
void cSectionMan::gotoLocation(int location)
{
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGamePath == 0) {
        activate(location, kSMMode_Freeride);
        mModeReset = 1;
    }
}
#endif

//100%
INCLUDE_ASM("main/sectionman", cSectionMan_setSky);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern char cIrradianceDataBase_TheDataBase[];

/**
 * Selects the particle-library lighting entry for a location.
 *
 * Maps @p sky to one of the entries "APBR1" to "EPBR1" by the location's peak, the first letter of its kLOCATION_ name
 * (A: kLOCATION_ARA1, ASS1, ABA1, ABC1, HUB_A and any other value; B: BRA2, BHP1, HUB_B; C: CRA3, CBA2, CHP2, HUB_C; D:
 * DRA4, DSS2, DBC2, HUB_D; E: ERA5, ESS3, EBA3, EHP3, EBC3, HUB_E) and stores its index in
 * cIrradianceDataBase_TheDataBase (0 if absent) in cIrradianceDataBase::mDefaultId, which cIrradiance_buildDefault()
 * applies. The source's note calls it the default rider irradiance bank.
 *
 * @param sky  BE location ID (callers pass the section manager's or the new race's location)
 */
// Picks the default rider irradiance bank for the given course.
void cSectionMan::setSky(int sky)
{
    switch (sky) {
    case kLOCATION_BRA2:
    case kLOCATION_BHP1:
    case kLOCATION_HUB_B:
        cIrradianceDataBase::mDefaultId = ((cIrradianceDataBase*)cIrradianceDataBase_TheDataBase)->GetIDByName("BPBR1");
        break;
    case kLOCATION_CRA3:
    case kLOCATION_CBA2:
    case kLOCATION_CHP2:
    case kLOCATION_HUB_C:
        cIrradianceDataBase::mDefaultId = ((cIrradianceDataBase*)cIrradianceDataBase_TheDataBase)->GetIDByName("CPBR1");
        break;
    case kLOCATION_DRA4:
    case kLOCATION_DSS2:
    case kLOCATION_DBC2:
    case kLOCATION_HUB_D:
        cIrradianceDataBase::mDefaultId = ((cIrradianceDataBase*)cIrradianceDataBase_TheDataBase)->GetIDByName("DPBR1");
        break;
    case kLOCATION_ERA5:
    case kLOCATION_ESS3:
    case kLOCATION_EBA3:
    case kLOCATION_EHP3:
    case kLOCATION_EBC3:
    case kLOCATION_HUB_E:
        cIrradianceDataBase::mDefaultId = ((cIrradianceDataBase*)cIrradianceDataBase_TheDataBase)->GetIDByName("EPBR1");
        break;
    case kLOCATION_ARA1:
    case kLOCATION_ASS1:
    case kLOCATION_ABA1:
    case kLOCATION_ABC1:
    case kLOCATION_HUB_A:
    default:
        cIrradianceDataBase::mDefaultId = ((cIrradianceDataBase*)cIrradianceDataBase_TheDataBase)->GetIDByName("APBR1");
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/sectionman", initEventPool__11cSectionMan);
#ifdef SKIP_ASM
struct sSectionNode {
    int SectionID;
    sSectionNode* pNext; // 0x4
};

/**
 * Resets the section manager's event pool: links all entries into the free list and empties the active list.
 *
 * Every pooled entry gets section ID 49 (probably "none"); the last of the 51 entries ends the free list.
 */
void cSectionMan::initEventPool()
{
    int i;
    m_pFreeEventList = (tSectionManEvent*)((sSectionNode*)&m_EventPool[0]);
    for (i = 0; i < 50; i++) {
        ((sSectionNode*)&m_EventPool[0])[i].SectionID = 49;
        ((sSectionNode*)&m_EventPool[0])[i].pNext = &((sSectionNode*)&m_EventPool[0])[i + 1];
    }
    m_EventPool[50].SectionID = 49;
    m_EventPool[50].pNext = 0;
    m_pActiveEventList = 0;
    m_iNumActiveEvent = 0;
}
#endif

//100%
INCLUDE_ASM("main/sectionman", allocEvent__11cSectionMan);
#ifdef SKIP_ASM
struct sSectionLink {
    int pad0;
    sSectionLink* next; // 0x4
};

/**
 * Takes an event from the section manager's free list: pops the head of m_pFreeEventList (+0x198), whose next link is
 * at +0x4.
 *
 * There is no check for an empty list. cSectionMan_addActiveEvent calls it.
 *
 * @return the event
 */
void* cSectionMan::allocEvent()
{
    sSectionLink* node = (sSectionLink*)m_pFreeEventList;
    m_pFreeEventList = (tSectionManEvent*)node->next;
    return node;
}
#endif

//100%
INCLUDE_ASM("main/sectionman", freeEvent__11cSectionManP16tSectionManEvent);
#ifdef SKIP_ASM
/**
 * Returns an event to the section manager's free list: links @p node in front of m_pFreeEventList (+0x198).
 *
 * cSectionMan::removeActiveEvent calls it.
 *
 * @param node  the event to free
 * @return the previous head of the free list
 */
int cSectionMan::freeEvent(tSectionManEvent* node)
{
    int prevHead = (int)m_pFreeEventList;
    *(int*)((char*)node + 0x4) = prevHead;
    m_pFreeEventList = (tSectionManEvent*)((int)node);
    return prevHead;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/sectionman", cSectionMan_addActiveEvent);
#ifdef SKIP_ASM
extern "C" void removeActiveEvent__11cSectionManP16tSectionManEventT1(cSectionMan* self, tSectionManEvent* prev, tSectionManEvent* node);

/**
 * Makes a section event active, moving it to the end of the active list if it was already there.
 *
 * Removes any active entries with the same ID, takes a node from the free list and appends it.
 *
 * @param id  section ID to activate (On Tour eBESectionID)
 */
void cSectionMan::addActiveEvent(int id)
{
    tSectionManEvent* n = m_pActiveEventList;
    tSectionManEvent* prev = 0;
    while (n != 0) {
        if (n->SectionID == id) {
            tSectionManEvent* cur = n;
            n = n->pNext;
            removeActiveEvent((tSectionManEvent*)prev, (tSectionManEvent*)cur);
        } else {
            prev = n;
            n = n->pNext;
        }
    }
    n = (tSectionManEvent*)allocEvent();
    n->SectionID = id;
    n->pNext = 0;
    if (prev != 0) {
        prev->pNext = n;
    } else {
        m_pActiveEventList = (tSectionManEvent*)n;
    }
    m_iNumActiveEvent += 1;
}
#endif

//100%
INCLUDE_ASM("main/sectionman", getNextActiveEvent__11cSectionManP16tSectionManEvent);
#ifdef SKIP_ASM
/**
 * Steps through the active section events.
 *
 * @param pPrevEvent  the previous event, or 0 to start at the head of the list
 * @return the event after @p pPrevEvent, the first event when it is 0, or 0 at the end of the list
 */
int cSectionMan::getNextActiveEvent(tSectionManEvent* pPrevEvent)
{
    if (((void*)pPrevEvent) != 0) {
        return (int)pPrevEvent->pNext;
    }
    return (int)m_pActiveEventList;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/sectionman", removeActiveEvent__11cSectionManP16tSectionManEventT1);
#ifdef SKIP_ASM
// PORT: the unit defines cSectionMan::freeEvent as returning int; this caller treats it as void.
void cSectionMan_freeEvent_v(void* self, void* node) __asm__("freeEvent__11cSectionManP16tSectionManEvent");

/**
 * Unlinks an event from the active list and returns its node to the free list.
 *
 * @param prev  the event before @p node in the active list, or 0 when @p node is the head
 * @param node  the event to remove
 */
void cSectionMan::removeActiveEvent(tSectionManEvent* prev, tSectionManEvent* node)
{
    if (((void*)prev) == 0) {
        m_pActiveEventList = (tSectionManEvent*)((int)node->pNext);
    } else {
        prev->pNext = (tSectionManEvent*)((int)node->pNext);
    }
    cSectionMan_freeEvent_v(this, node);
    m_iNumActiveEvent = m_iNumActiveEvent - 1;
}
#endif
