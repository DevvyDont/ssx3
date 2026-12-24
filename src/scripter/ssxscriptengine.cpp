#include "vtable.h"
#include "common.h"
#include "be/beintoption.h"
#include "scripter/scriptobjcammgr.h"
#include "visualfx/transitionman.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "scripter/datamanager.h"
#include "scripter/nislist.h"
#include "scripter/bxscriptengine.h"
#include "inseq/scriptplayermain.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "be/be.h"
#include "visualfx/cutscenetransitionman.h"
#include "bx/bxutil.h"
#include "bx/memory.h"
#include "ealib/filesys.h"
#include "ealib/mem.h"
#include "scripter/scriptdbobject.h"
#include "scripter/scriptobjevent.h"
#include "scripter/scriptobjgs.h"
#include "sound/audiointerface.h"
#include "visualfx/renderstateman.h"
#include "eefpu.h"
#include "vu0.h"
#include "scripter/scriptobjtransition.h"
#include "camera/camera.h"
#include "camera/cameracontroller.h"
#include "camera/script/scriptcontroller.h"
#include "world/instancerecord.h"
#include "visualfx/transitionobj.h"
#include "path/pathsys.h"
#include "bx/math3d.h"
#include "main/gameviewman.h"
#include "ai/player.h"
#include "input/input.h"
#include "input/inputpad.h"
#include "inseq/scriptplayerentity.h"
#include "ai/rider.h"
#include "scripter/scriptobjcamera.h"
#include "scripter/scriptobj.h"
#include "scripter/scsndmgr.h"
#include "scripter/scriptdatabaseobject.h"
#include "bx/bxstring.h"
#include "render/ps2graphicsman.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "world/world.h"
#include "ai/ai.h"
#include "ai/computer.h"
#include "main/gamemode.h"
#include "placementnew.h"
#include "pc_hook.h"
#include "be/beintplayer.h"
#include "be/belibrary.h"
#include "camera/race/racecontroller.h"
#include "fe/bxloadindicator.h"
#include "main/sectionman.h"
#include "wscript/wscriptman.h"
#include "bx/bx.h"
#include "bx/cubicspline.h"
#include "libc.h"

extern "C" int* FILE_loadz(const char* name, int flags);

//100%
INCLUDE_ASM("scripter/ssxscriptengine", tSSXScriptBankInfo_Clear__FPv);
#ifdef SKIP_ASM
/**
 * Resets a script bank info record: zeroes its words at +0x0, +0x8 and +0xC and sets +0x4 to -1.
 */
void tSSXScriptBankInfo_Clear(void* vvself)
{
    tSSXScriptBankInfo* vself = (tSSXScriptBankInfo*)vvself;
    tSSXScriptBankInfo* self = (tSSXScriptBankInfo*)vself;
    *(int*)self = 0;
    self->dataIdentifier = -1;
    self->asyncHandle = 0;
    self->dynamicMem = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_cSSXScriptEngine);
#ifdef SKIP_ASM
extern "C" void cBXScriptEngine_cBXScriptEngine(void* self);
extern "C" void cVidEngine_cVidEngine(void* self);
// cDataManager::cDataManager(memFlags, maxDataInstances), called on the base in place
extern "C" cDataManager* cDataManager_construct(void* self, int memFlags, int maxDataInstances)
    __asm__("cDataManager_cDataManager");
extern "C" void cScriptObjGS_cScriptObjGS(void* self);
extern "C" void cScriptObjEvent_cScriptObjEvent(void* self);
extern "C" void cScriptAnimBankManager_cScriptAnimBankManager(void* self, int flags, int a2, int a3);
extern "C" void cScriptSoundBankManager_cScriptSoundBankManager(void* self, int flags, int a2, int a3);

// The engine's two camera managers (cSSXScriptEngine::mObjectCameraManager) as one object, built in place by the
// engine's ctor and destroyed by its dtor: g++ runs its member-array loops over them, as retail does (a placement new[]
// of the managers themselves would add an array cookie).
struct sScriptObjCameraManagerPair {
    cScriptObjCameraManager mManagers[2];
    static void* operator new(unsigned int, void* p) { return p; }
};


#if RETAIL_VTABLES
/**
 * Constructs the script engine: its bases and member objects, then empty state.
 *
 * Builds the script, video and data-manager bases (256 data instances), the two object camera managers, the
 * game-state and event objects and the animation and sound bank managers; registers itself as the engine
 * instance (cSSXScriptEngine::mpScriptEngine); no NIS list playing (2), no bank attaching (10), no anchor tables and
 * empty banks.
 *
 * @return @p self
 */
extern "C" cSSXScriptEngine* cSSXScriptEngine_cSSXScriptEngine(cSSXScriptEngine* self)
{
    cBXScriptEngine_cBXScriptEngine(self);
    cVidEngine_cVidEngine(&self->mpPlayer);
    cDataManager_construct((cDataManager*)(&self->mMaxDataInstances), 0, 0x100);
    VPTR_AT(self, SSXSCRIPTENGINE_INSEQCOMM_VPTR) = cSSXScriptEngine_cInSeqComm_vtbl;
    VPTR_AT(self, SSXSCRIPTENGINE_VIDENGINE_VPTR) = cSSXScriptEngine_cVidEngine_vtbl;
    VPTR_AT(self, SSXSCRIPTENGINE_DATAMANAGER_VPTR) = cSSXScriptEngine_cDataManager_vtbl;
    VPTR_AT(self, SSXSCRIPTENGINE_VPTR) = cSSXScriptEngine_vtbl;
    new (self->mObjectCameraManager) sScriptObjCameraManagerPair;
    cScriptObjGS_cScriptObjGS(&self->mObjectGameState);
    cScriptObjEvent_cScriptObjEvent(&self->mObjectEvent);
    cScriptAnimBankManager_cScriptAnimBankManager(&self->mAnimationBankManager, 0, 10, 0xF0);
    cScriptSoundBankManager_cScriptSoundBankManager(&self->mSoundBankManager, 0, 10, 17);
    self->mpMasterTableHeader = 0;
    self->mpMasterTable = 0;
    self->mpMasterTableDebug = 0;
    self->mFilterTableAsyncHandle = 0;
    self->mpFilterTableHeader = 0;
    self->mpCategoryFilterTable = 0;
    self->mpSetupInfoHeap = 0;
    self->mpSetupInfoUnused = 0;
    cSSXScriptEngine::mpScriptEngine = self;
    self->mCurrAttachingBankNum = 10;
    self->mPlayingNISList = 2;
    self->mpNISLists = 0;
    self->mNumFramesNoSkip = 0;
    self->mNumAsyncs = 0;
    self->mpIdleLists = 0;
    int i;
    for (i = 49; i >= 0; i--) {
        self->mpAnchorTableDB[i] = 0;
    }
    for (i = 0; i < 10; i++) {
        tSSXScriptBankInfo_Clear(&self->mScriptDataBanks[i]);
    }
    for (i = 0; i < 2; i++) {
        self->mObjectCameraManager[i].SetViewIndex(i);
    }
    return self;
}
#else
/**
 * Constructs the script engine: its bases and member objects, then empty state.
 *
 * The bases are the script engine, the video engine and a data manager for 256 data instances; the members the two
 * object camera managers (each then told its view index), the game-state and event objects and the animation (10
 * banks from 240) and sound (10 banks from 17) bank managers. Registers itself as the engine instance
 * (cSSXScriptEngine::mpScriptEngine); no NIS list playing, no bank attaching (10), no anchor tables and empty banks.
 */
cSSXScriptEngine::cSSXScriptEngine()
    : cDataManager(0, 256), mAnimationBankManager(0, 10, 240), mSoundBankManager(0, 10, 17)
{
    mpMasterTableHeader = 0;
    mpMasterTable = 0;
    mpMasterTableDebug = 0;
    mFilterTableAsyncHandle = 0;
    mpFilterTableHeader = 0;
    mpCategoryFilterTable = 0;
    mpSetupInfoHeap = 0;
    mpSetupInfoUnused = 0;
    cSSXScriptEngine::mpScriptEngine = this;
    mCurrAttachingBankNum = 10;
    mPlayingNISList = keNISList_Num;
    mpNISLists = 0;
    mNumFramesNoSkip = 0;
    mNumAsyncs = 0;
    mpIdleLists = 0;
    for (int section = 49; section >= 0; section--) {
        mpAnchorTableDB[section] = 0;
    }
    for (int bank = 0; bank < 10; bank++) {
        tSSXScriptBankInfo_Clear(&mScriptDataBanks[bank]);
    }
    for (int view = 0; view < 2; view++) {
        mObjectCameraManager[view].SetViewIndex(view);
    }
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine__cSSXScriptEngine);
#ifdef SKIP_ASM
extern "C" void cSSXScriptEngine_DeInitOnce(cSSXScriptEngine* self);
extern "C" void cScriptObject__cScriptObject(void* self, int flags) __asm__("_$_13cScriptObject");
extern "C" void cDataManager_destroy(void* self, int flags) __asm__("_$_12cDataManager");   // ~cDataManager()
extern "C" void cVidEngine_destroy(void* self, int flags) __asm__("_$_10cVidEngine");   // ~cVidEngine()
extern "C" void cBXScriptEngine_destroy(void* self, int flags) __asm__("_$_15cBXScriptEngine");   // ~cBXScriptEngine()


#if RETAIL_VTABLES
/**
 * Destroys the script engine: runs DeInitOnce() if needed, then destroys the members and bases in reverse
 * order.
 *
 * @param flags  g++ destructor flags, passed to the base destructor; bit 0 set frees the object's memory
 */
// Script manager destructor: members in reverse order, then the base.
extern "C" void cSSXScriptEngine__cSSXScriptEngine(cSSXScriptEngine* self, int flags)
{
    VPTR_AT(self, SSXSCRIPTENGINE_INSEQCOMM_VPTR) = cSSXScriptEngine_cInSeqComm_vtbl;
    VPTR_AT(self, SSXSCRIPTENGINE_VIDENGINE_VPTR) = cSSXScriptEngine_cVidEngine_vtbl;
    VPTR_AT(self, SSXSCRIPTENGINE_DATAMANAGER_VPTR) = cSSXScriptEngine_cDataManager_vtbl;
    VPTR_AT(self, SSXSCRIPTENGINE_VPTR) = cSSXScriptEngine_vtbl;
    if (self->mpMasterTableHeader != 0) {
        self->DeInitOnce();
    }
    cSSXScriptEngine::mpScriptEngine = 0;
    self->mSoundBankManager.cScriptSoundBankManager::~cScriptSoundBankManager();   // qualified: not a virtual call
    self->mAnimationBankManager.cScriptAnimBankManager::~cScriptAnimBankManager();
    VPTR_AT(&self->mObjectEvent, SCRIPTOBJEVENT_SCRIPTOBJECT_VPTR) = cScriptObjEvent_cScriptObject_vtbl;
    VPTR_OF(cInSeqCommEntity, &self->mObjectEvent) = cScriptObjEvent_vtbl;
    cScriptObject& eventObject = self->mObjectEvent;
    cScriptObject__cScriptObject(&eventObject, 0);
    VPTR_AT(&self->mObjectGameState, SCRIPTOBJGS_SCRIPTOBJECT_VPTR) = cScriptObjGS_cScriptObject_vtbl;
    VPTR_OF(cInSeqCommEntity, &self->mObjectGameState) = cScriptObjGS_vtbl;
    cScriptObject& gameStateObject = self->mObjectGameState;
    cScriptObject__cScriptObject(&gameStateObject, 0);
    ((sScriptObjCameraManagerPair*)self->mObjectCameraManager)->~sScriptObjCameraManagerPair();  // last to first
    cDataManager_destroy((cDataManager*)(&self->mMaxDataInstances), 0);
    cVidEngine_destroy(&self->mpPlayer, 0);
    cBXScriptEngine_destroy(((char*)self), flags);
}
#else
/**
 * Destroys the script engine: runs DeInitOnce() if the master table is still loaded and clears the engine instance
 * (cSSXScriptEngine::mpScriptEngine); the members (bank managers, event and game-state objects, the camera managers
 * last to first) and then the bases go in reverse order.
 */
cSSXScriptEngine::~cSSXScriptEngine()
{
    if (mpMasterTableHeader != 0) {
        DeInitOnce();
    }
    cSSXScriptEngine::mpScriptEngine = 0;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_InitOnce);
#ifdef SKIP_ASM
/**
 * Loads the script master table (and its debug name table) and sets up the base script engine for it.
 *
 * With the debug table, each script's name offset becomes a pointer into it; without it, the names are 0.
 * Then
 * SetupBXEngine() is called with the script count, 10 and 0x4000.
 */
// PORT: the file's 32-bit name offsets are rebased in place into pointers (tSSXHiveScriptNameDebug).
void cSSXScriptEngine::InitOnce()
{
    tSSXHiveScriptMasterTableHeader* hdr =
        (tSSXHiveScriptMasterTableHeader*)((void*)FILE_loadz(kpScriptMasterTableFilename, 0));
    mpMasterTableHeader = hdr;
    mpMasterTable = &hdr->masterTableStart;
    char* base = (char*)((void*)FILE_loadz(kpScriptMasterTableDebugFilename, 0));
    mpMasterTableDebug = base;
    if (base != 0) {
        for (int i = 0; i < mpMasterTableHeader->numScripts; i++) {
            mpMasterTable[i].debugNamePtr.pScriptName =
                mpMasterTableDebug + mpMasterTable[i].debugNamePtr.scriptNameOffset;
        }
    } else {
        for (int i = 0; i < mpMasterTableHeader->numScripts; i++) {
            mpMasterTable[i].debugNamePtr.pScriptName = 0;
        }
    }
    mNumFramesNoSkip = 0;
    mNumAsyncs = 0;
    SetupBXEngine(mpMasterTableHeader->numScripts, 10, 0x4000);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_DeInitOnce);
#ifdef SKIP_ASM
/**
 * Releases what the script engine's InitOnce set up: the BX script engine and the script master tables.
 *
 * Purges the BX engine, frees the master table header and, when loaded, the debug table, then clears
 * mpMasterTableHeader, mpMasterTable, mpMasterTableDebug and mNumFramesNoSkip.
 */
void cSSXScriptEngine::DeInitOnce()
{
    PurgeBXEngine();
    MEM_free(mpMasterTableHeader);
    if (mpMasterTableDebug != 0) {
        MEM_free(mpMasterTableDebug);
    }
    mpMasterTableHeader = 0;
    mpMasterTable = 0;
    mpMasterTableDebug = 0;
    mNumFramesNoSkip = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_Load);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
// PORT: cSSXScriptEngine_SyncLoadScriptBank is defined with six params; this caller passes a seventh (0) in $t2.
extern "C" void cSSXScriptEngine_SyncLoadScriptBank_7(void* self, int i, const char* name, int flags, int key, int* buf, int x)
    __asm__("cSSXScriptEngine_SyncLoadScriptBank");




/**
 * Sets up the script engine for a game: setup-info pool, main script bank, script objects and the NIS/idle
 * lists.
 *
 * Allocates the 10-entry setup-info free list ("SetupInfoHeap"), loads bank 0 synchronously from
 * data/scripts/scdat.big|data/scripts/scdat_main.big, initialises the four built-in script objects
 * (cScriptObject::InitScriptObject) and creates two NIS lists ("NISLists") and two idle lists ("IdleLists", one per
 * viewport).
 */
void cSSXScriptEngine::Load()
{
    mpSetupInfoHeap = (tSSXScriptSetupInfoLinked*)operator_new(200, "SetupInfoHeap", 0, 0);
    for (int i = 0; i < 10; i++)
    {
        mpSetupInfoHeap[i].mainCharAIIndex = -1;
        mpSetupInfoHeap[i].supportChar0AIIndex = -1;
        mpSetupInfoHeap[i].supportChar1AIIndex = -1;
        mpSetupInfoHeap[i].viewIndex = -1;
        mpSetupInfoHeap[i].pNext = &mpSetupInfoHeap[i + 1];
    }
    mpSetupInfoHeap[9].pNext = 0;
    mpSetupInfoUnused = mpSetupInfoHeap;
    cSSXScriptEngine_SyncLoadScriptBank_7(this, 0, kScriptMainDataBankFilename, 0, -1, 0, 0);
    for (int i = 0; i < 2; i++)
        mObjectCameraManager[i].InitScriptObject();
    mObjectGameState.InitScriptObject();
    mObjectEvent.InitScriptObject();
    tNISList** pa = &mpNISLists;
    *pa = new ("NISLists", 0, 0) tNISList[2];
    int i;
    for (i = 0; i < 2; i++)
        mpNISLists[i].mpNISEngine = this;
    tNISList** pb = &mpIdleLists;
    *pb = new ("IdleLists", 0, 0) tNISList[2];
    for (i = 0; i < 2; i++)
    {
        mpIdleLists[i].mpNISEngine = this;
        mpIdleLists[i].mIsCutSceneHandler = 0;
        mpIdleLists[i].mViewIndex = i;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_Purge);
#ifdef SKIP_ASM
extern "C" void cSSXScriptEngine_ForceEndScriptsAll(cSSXScriptEngine* self);
extern "C" void cSSXScriptEngine_PurgeTrack(cSSXScriptEngine* self);
extern "C" void cSSXScriptEngine_PurgeScriptBank(cSSXScriptEngine* self, int idx);
extern "C" void cSSXScriptEngine_ClearNISPlayListState(cSSXScriptEngine* self);




/**
 * Tears down what Load() and the track loads set up: ends all scripts and frees banks, lists and objects.
 *
 * Force-ends every script, releases all requests, de-initialises the built-in script objects, purges the
 * track
 * data and all 10 banks, detaches all data, resets the video engine, destroys the NIS and idle lists, frees
 * the
 * setup-info pool and clears the NIS play state.
 */
void cSSXScriptEngine::Purge()
{
    ForceEndScriptsAll();
    ReleaseRequestAll();
    for (int i = 0; i < 2; i++) {
        mObjectCameraManager[i].DeInitScriptObject();
    }
    mObjectGameState.DeInitScriptObject();
    mObjectEvent.DeInitScriptObject();
    PurgeTrack();
    for (int i = 0; i < 10; i++) {
        PurgeScriptBank(i);
    }
    DetachAll();
    ResetVideoEngine();
    delete[] mpNISLists;
    if (mpSetupInfoHeap != 0) {
        cMemMan_free(mpSetupInfoHeap);
    }
    delete[] mpIdleLists;
    cRenderStateMan::setInNIS(false);
    ClearNISPlayListState();
    mpNISLists = 0;
    mpSetupInfoHeap = 0;
    mpSetupInfoUnused = 0;
    mpIdleLists = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_Init__FPv);
#ifdef SKIP_ASM
/**
 * Clears the engine's NIS skip lockout, mNumFramesNoSkip (+0x554). cGame_gainFocus calls it.
 */
void cSSXScriptEngine::Init()
{
    mNumFramesNoSkip = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_DeInit__FPv);
#ifdef SKIP_ASM
/**
 * Leaves the script engine's per-game state: clears the NIS no-skip countdown.
 *
 * Stores 0 in mNumFramesNoSkip (+0x554), exactly what cSSXScriptEngine_Init (On Tour Init, called from cGame_gainFocus)
 * does too. cGame_loseFocus calls it on ScriptEngine.
 */
void cSSXScriptEngine::DeInit()
{
    mNumFramesNoSkip = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_Update);
#ifdef SKIP_ASM
extern "C" void cScriptObjCameraManager_Update(cScriptObjCameraManager* slot);
extern "C" void cScriptObjEvent_Update(cScriptObjEvent* self);




/**
 * Runs one frame of the script engine: updates the lists, requests, video, cameras and the playing NIS.
 *
 * While a NIS list plays, a human rider pressing the skip input (0x6F) skips it when skipping is allowed and
 * the
 * no-skip countdown (mNumFramesNoSkip) is 0; the play state is cleared once the list stops playing, and with
 * the
 * "hud" UI state up the load indicator shows while the list is probably loading. Counts mNumFramesNoSkip
 * down.
 */
void cSSXScriptEngine::Update()
{
    for (int i = 0; i < 2; i++)
        mpNISLists[i].Update();
    for (int i = 0; i < 2; i++)
        mpIdleLists[i].Update();
    cBXScriptEngine::Update();
    UpdateVideo();
    for (int i = 0; i < 2; i++)
        mObjectCameraManager[i].Update();
    mObjectEvent.Update();
    if (mPlayingNISList != keNISList_Num)
    {
        tNISList* nisList = &mpNISLists[mPlayingNISList];
        if (nisList->IsSkipAllowed())
        {
            cAI* lvl = SSXApp->Game->AI;
            int n = lvl->NumberOfPlayersAllocated;
            for (int j = 0; j < n; j++)
            {
                cInput* input = lvl->Players[j]->Input;
                if (input->Pad->NumButtons != 0 && mNumFramesNoSkip == 0 && input->getState(111))
                {
                    nisList->DoSkip();
                    goto done;
                }
            }
        }
    done:
        if (nisList->GetState() != keNISListState_Playing)
            ClearNISPlayListState();
        if (SSXApp->Game->UI->mStateStack.findState(GetHashValue32("hud")))
        {
            if (nisList->IsPausedPendingNextScript())
                SSXApp->Game->LoadIndicator->Show(1);
            else
                SSXApp->Game->LoadIndicator->Hide(1);
        }
    }
    if (mNumFramesNoSkip > 0)
        mNumFramesNoSkip--;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_UpdateLoad);
#ifdef SKIP_ASM
extern "C" int ASYNCFILE_getstatus_2(void*) __asm__("ASYNCFILE_getstatus");
extern "C" void cSSXScriptEngine_ProcessAsyncLoadTrackTableComplete(cSSXScriptEngine* self, void* file);
extern "C" void cSSXScriptEngine_ProcessAsyncLoadScriptBankComplete(cSSXScriptEngine* self, void* file);


/**
 * Polls the pending asynchronous loads and processes any that have finished.
 *
 * Checks the track filter table first, then each of the 10 script banks; returns at once when mNumAsyncs is
 * 0.
 */
void cSSXScriptEngine::UpdateLoad()
{
    if (mNumAsyncs == 0) return;
    void* tableHandle = mFilterTableAsyncHandle;
    if (tableHandle != 0 && ASYNCFILE_getstatus_2(tableHandle) != 0) {
        ProcessAsyncLoadTrackTableComplete(mFilterTableAsyncHandle);
    }
    tSSXScriptBankInfo* slots = (tSSXScriptBankInfo*)(&mScriptDataBanks[0].asyncHandle);
    for (int i = 0; i < 10; i++) {
        void* bankFile = slots[i].dataBankHandle;
        if (bankFile != 0 && ASYNCFILE_getstatus_2(bankFile) != 0) {
            ProcessAsyncLoadScriptBankComplete(bankFile);
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_Render__FPv);
#ifdef SKIP_ASM
/**
 * Draws the script engine's video: calls cVidEngine::RenderVideo() on its cVidEngine part (+0x500). cGame_render calls
 * it each frame.
 */
void cSSXScriptEngine::Render()
{
    RenderVideo();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_Restart);
#ifdef SKIP_ASM
extern "C" void cSSXScriptEngine_ResetNISListAll(cSSXScriptEngine* self);
extern "C" void cSSXScriptEngine_ResetIdleListAll(cSSXScriptEngine* self);

/**
 * Restarts the script engine by resetting all NIS lists and all idle lists.
 */
void cSSXScriptEngine::Restart()
{
    ResetNISListAll();
    ResetIdleListAll();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_AttachAnchorDataTable);
#ifdef SKIP_ASM
/**
 * Registers a world section's anchor data table, stored by the section's BE section ID.
 *
 * @param key  world section ID (On Tour worldSectionID)
 * @param val  the anchor table (On Tour pData)
 */
void cSSXScriptEngine::AttachAnchorDataTable(int key, unsigned int* val)
{
    mpAnchorTableDB[SSXApp->Game->SectionMan->getBESectionIDFromWorldSectionID(key)] = val;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_DetachAnchorDataTable);
#ifdef SKIP_ASM
/**
 * Forgets a world section's anchor data table.
 *
 * @param key  world section ID (On Tour worldSectionID)
 */
void cSSXScriptEngine::DetachAnchorDataTable(int key)
{
    mpAnchorTableDB[SSXApp->Game->SectionMan->getBESectionIDFromWorldSectionID(key)] = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_ForceEndScriptsAll);
#ifdef SKIP_ASM
/**
 * Ends every script: resets all NIS and idle lists, then stops all running scripts.
 *
 * Same as cSSXScriptEngine_Restart() followed by cBXScriptEngine_StopScriptAll().
 */
void cSSXScriptEngine::ForceEndScriptsAll()
{
    ResetNISListAll();
    ResetIdleListAll();
    StopScriptAll();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_ForcePlayUpdate);
#ifdef SKIP_ASM
struct sSsxVEntry8AD0 {
    short delta;
    short index;
    int (*fn)(void*, int, int);
};

/**
 * Forces a script request to play now and refreshes the camera managers it uses.
 *
 * After cBXScriptEngine_ForcePlayUpdate() succeeds, each of the two object camera managers that the request's player
 * uses (engine vtable slot 4) is updated with cScriptObjCameraManager_Update().
 *
 * @param key  request handle (On Tour requestHandle)
 * @return cBXScriptEngine_ForcePlayUpdate()'s result: true when the request was played
 */
bool cSSXScriptEngine::ForcePlayUpdate(int key)
{
    bool result = cBXScriptEngine::ForcePlayUpdate(key);
    if (result != 0) {
        cScriptObjCameraManager* cameraManager = mObjectCameraManager;
        for (int i = 0; i < 2; i++, cameraManager++) {
#if RETAIL_VTABLES
            sSsxVEntry8AD0* vt = (sSsxVEntry8AD0*)VPTR_OF(cScriptDatabaseObject, this);
            int id = cameraManager->mObjID;
            void* obj = vthis(this, vt[4]);
            if (vt[4].fn(obj, id, GetRequestPlayerByReqHandle(key)->mID)) {
                cameraManager->Update();
            }
#else
            if (IsObjInUseByPlayer(cameraManager->mObjID, GetRequestPlayerByReqHandle(key)->mID)) {
                cameraManager->Update();
            }
#endif /* RETAIL_VTABLES */
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_AsyncLoadTrack);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
extern "C" tBELocationDB* cBENewRaceInterface_getLocation(void* iface);

extern "C" void* ASYNCFILE_load_8B98(const char* name, int flags) __asm__("ASYNCFILE_load");
extern "C" void cSSXScriptEngine_AsyncLoadScriptBank(cSSXScriptEngine* self, int slot, const char* name, int flags, int key, int a, int b);

/**
 * Starts loading the current track's script data: its filter table and its script bank (bank 1).
 *
 * The files are data/scripts/scdat.big|data/scripts/scfilter<location>.dat and
 * data/scripts/scdat.big|data/scripts/scdat_<location>.big, named after the new race's location.
 */
// Loads the current profile's script file (counting it if found), then queues the profile's second script.
void cSSXScriptEngine::AsyncLoadTrack()
{
    cBXString name(cBENewRaceInterface_getLocation(cBE::getBE()->getInterface(0))->fileName);
    cBXString path = "data/scripts/scdat.big|data/scripts/scfilter" + name + ".dat";
    void* handle = ASYNCFILE_load_8B98(path.Str, 0);
    mFilterTableAsyncHandle = handle;
    if (handle != 0) {
        mNumAsyncs += 1;
    }
    path = "data/scripts/scdat.big|data/scripts/scdat_" + name + ".big";
    AsyncLoadScriptBank(1, path.Str, 0, -1, 0, 0);
    PC_HOOK(net_podium_load, this); // PC: online, a Marathon run's finish course's scripts too (pc/net/podium.cpp)
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_PurgeTrack);
#ifdef SKIP_ASM
extern "C" void ASYNCFILE_cancel_2(void* file) __asm__("ASYNCFILE_cancel");
extern "C" int ASYNCFILE_release_2(void* file, int a, int b) __asm__("ASYNCFILE_release");

/**
 * Unloads the current track's scripts: script bank 1 and the category filter table.
 *
 * Cancels and releases a pending filter-table load (decrementing mNumAsyncs), purges script bank 1 (the bank
 * cSSXScriptEngine_AsyncLoadTrack loads into), frees mpFilterTableHeader and clears mFilterTableAsyncHandle,
 * mpFilterTableHeader and mpCategoryFilterTable.
 */
void cSSXScriptEngine::PurgeTrack()
{
    if (mFilterTableAsyncHandle != 0) {
        ASYNCFILE_cancel_2(mFilterTableAsyncHandle);
        ASYNCFILE_release_2(mFilterTableAsyncHandle, 0, 0);
        mNumAsyncs -= 1;
    }
    PurgeScriptBank(1);
    if (mpFilterTableHeader != 0) {
        MEM_free(mpFilterTableHeader);
    }
    mFilterTableAsyncHandle = 0;
    mpFilterTableHeader = 0;
    mpCategoryFilterTable = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_IsLoadTrackComplete);
#ifdef SKIP_ASM
extern "C" int cSSXScriptEngine_IsBankLoading(cSSXScriptEngine*, int);

/**
 * Tells whether the track's script data has finished loading, polling the loads first.
 *
 * @return 1 when the filter table has arrived and bank 1 is no longer loading, otherwise 0
 */
int cSSXScriptEngine::IsLoadTrackComplete()
{
    int complete;
    UpdateLoad();
    complete = 0;
    if (mFilterTableAsyncHandle == 0) {
        complete = IsBankLoading(1) == 0;
    }
    return complete;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_IsPauseMenuAllowed);
#ifdef SKIP_ASM
/**
 * Tells whether the pause menu may open: always when no NIS list is playing, else as the playing list allows.
 *
 * @return nonzero when the pause menu is allowed
 */
int cSSXScriptEngine::IsPauseMenuAllowed()
{
    int i = mPlayingNISList;
    if (i == keNISList_Num) {
        return 1;
    }
    return mpNISLists[i].IsPauseMenuAllowed();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_DisallowNISListSkip__FPvi);
#ifdef SKIP_ASM
/**
 * Blocks NIS skipping for @p val frames: stores mNumFramesNoSkip (+0x554), which cSSXScriptEngine_Update counts down
 * while ignoring the skip button.
 *
 * @param val  the number of frames
 */
void cSSXScriptEngine::DisallowNISListSkip(int val)
{
    mNumFramesNoSkip = val;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_SetNISListViewIndex);
#ifdef SKIP_ASM
/**
 * Sets the view index of both NIS lists (mpNISLists).
 *
 * @param viewIndex  the view index
 */
void cSSXScriptEngine::SetNISListViewIndex(int viewIndex)
{
    for (int i = 0; i < 2; i++) {
        mpNISLists[i].mViewIndex = viewIndex;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_AddToNISListByVideoCategory);
#ifdef SKIP_ASM
/**
 * Adds a video of the given category to a NIS list (the list's AddByVideoCategory, tNISList_AddByVideoCategory).
 *
 * @param i  NIS list (eNISList)
 * @param category  video category (On Tour eNISVideoCategory)
 * @param scriptControlBits  script control bits
 */
void cSSXScriptEngine::AddToNISListByVideoCategory(int i, int category, int scriptControlBits)
{
    mpNISLists[i].AddByVideoCategory(category, scriptControlBits);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_AddToNISListByScriptCategory);
#ifdef SKIP_ASM
/**
 * Adds a script chosen from a category to a NIS list (the list's AddByScriptCategory, tNISList_AddByScriptCategory).
 *
 * @param i  NIS list (eNISList)
 * @param scriptCategory  script category to choose from
 * @param scriptControlBits  script control bits
 * @param selectScriptNow  nonzero to pick the script now rather than when it is reached
 * @param mainCharAIIndex  AI index of the main character, or -1
 * @param supportChar0AIIndex  AI index of the first supporting character, or -1
 * @param supportChar1AIIndex  AI index of the second supporting character, or -1
 */
void cSSXScriptEngine::AddToNISListByScriptCategory(eNISList i, int scriptCategory, int scriptControlBits,
                                                    int selectScriptNow, int mainCharAIIndex, int supportChar0AIIndex,
                                                    int supportChar1AIIndex)
{
    mpNISLists[i].AddByScriptCategory(scriptCategory, scriptControlBits, selectScriptNow, mainCharAIIndex,
                                      supportChar0AIIndex, supportChar1AIIndex);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_AddToNISListByScriptIndex);
#ifdef SKIP_ASM
/**
 * Adds a script, given by its master-table index, to a NIS list (the list's AddByScriptIndex,
 * tNISList_AddByScriptIndex).
 *
 * @param i  NIS list (eNISList)
 * @param scriptIndex  script index in the master table
 * @param scriptControlBits  script control bits
 * @param mainCharAIIndex  AI index of the main character, or -1
 * @param supportChar0AIIndex  AI index of the first supporting character, or -1
 * @param supportChar1AIIndex  AI index of the second supporting character, or -1
 */
void cSSXScriptEngine::AddToNISListByScriptIndex(eNISList i, int scriptIndex, int scriptControlBits,
                                                 int mainCharAIIndex, int supportChar0AIIndex, int supportChar1AIIndex)
{
    mpNISLists[i].AddByScriptIndex(scriptIndex, scriptControlBits, mainCharAIIndex, supportChar0AIIndex,
                                   supportChar1AIIndex);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_AddToNISListByScriptHashID);
#ifdef SKIP_ASM
/**
 * Adds a script, given by its hash ID, to a NIS list; does nothing if no master-table script has that ID.
 *
 * @param nisList  NIS list (eNISList)
 * @param key  script hash ID
 * @param scriptControlBits  script control bits
 * @param mainCharAIIndex  AI index of the main character, or -1
 * @param supportChar0AIIndex  AI index of the first supporting character, or -1
 * @param supportChar1AIIndex  AI index of the second supporting character, or -1
 */
void cSSXScriptEngine::AddToNISListByScriptHashID(eNISList nisList, unsigned int key, int scriptControlBits,
                                                  int mainCharAIIndex, int supportChar0AIIndex, int supportChar1AIIndex)
{
    for (int i = 0; i < mpMasterTableHeader->numScripts; i++) {
        if (mpMasterTable[i].hashID == key) {
            AddToNISListByScriptIndex(nisList, i, scriptControlBits, mainCharAIIndex, supportChar0AIIndex,
                    supportChar1AIIndex);
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_ReadyNISList);
#ifdef SKIP_ASM
/**
 * Prepares a NIS list for playing (tNISList_ReadyList(list, 0)).
 *
 * On Tour's ReadyNISList returns the list state; this declaration is void.
 *
 * @param i  NIS list (eNISList)
 */
void cSSXScriptEngine::ReadyNISList(eNISList i)
{
    mpNISLists[i].ReadyList(0);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_PlayNISList);
#ifdef SKIP_ASM
/**
 * Starts playing a NIS list and makes it the engine's playing list.
 *
 * If the list does not end up in state 3 (probably playing), the engine goes back to no playing list (2);
 * cRenderStateMan_setInNIS() is told 1 when play starts and 0 when it does not.
 *
 * @param i  NIS list (eNISList)
 * @param startWithTransitionIn  nonzero to start with the transition in
 * @param forceUpdate  nonzero to force an immediate update
 * @return the list's state after the play call
 */
int cSSXScriptEngine::PlayNISList(eNISList i, bool startWithTransitionIn, bool forceUpdate)
{
    mPlayingNISList = i;
    cRenderStateMan::setInNIS(true);
    int state = mpNISLists[i].Play(startWithTransitionIn, forceUpdate);
    if (state != keNISListState_Playing) {
        mPlayingNISList = keNISList_Num;
        cRenderStateMan::setInNIS(false);
    }
    return state;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_TransferNISList);
#ifdef SKIP_ASM
/**
 * Moves the contents of one NIS list into another (tNISList_TransferFromNISList).
 *
 * @param destNISList  destination NIS list
 * @param sourceNISList  source NIS list
 * @return 1 when the lists are the same, otherwise tNISList_TransferFromNISList()'s result
 */
int cSSXScriptEngine::TransferNISList(int destNISList, int sourceNISList)
{
    if (destNISList == sourceNISList) {
        return 1;
    }
    tNISList* base = mpNISLists;
    return base[destNISList].TransferFromNISList(&base[sourceNISList]);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_PauseNISList);
#ifdef SKIP_ASM
/**
 * Pauses or resumes a NIS list (tNISList_Pause).
 *
 * @param i  NIS list (eNISList)
 * @param isPaused  nonzero to pause, 0 to resume
 */
void cSSXScriptEngine::PauseNISList(eNISList i, bool isPaused)
{
    mpNISLists[i].Pause(isPaused);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_SkipNISListScripts);
#ifdef SKIP_ASM
/**
 * Skips scripts in a NIS list (tNISList_SkipForward).
 *
 * On Tour's version returns the list state; this declaration is void.
 *
 * @param i  NIS list (eNISList)
 * @param numScriptsToSkip  number of scripts to skip
 * @param doTransition  nonzero to transition into the next script
 */
void cSSXScriptEngine::SkipNISListScripts(int i, int numScriptsToSkip, bool doTransition)
{
    mpNISLists[i].SkipForward(numScriptsToSkip, doTransition);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_ResetNISList);
#ifdef SKIP_ASM
/**
 * Resets one of the engine's two NIS lists, clearing the NIS play state if that list is playing.
 *
 * Calls the NIS list reset routine tNISList_Reset(list, 1) on mpNISLists[@p i]; when @p i equals mPlayingNISList
 * it then calls cSSXScriptEngine_ClearNISPlayListState().
 *
 * @param i  which NIS list to reset (On Tour's eNISList: 0 or 1)
 */
void cSSXScriptEngine::ResetNISList(int i)
{
    mpNISLists[i].Reset(true);
    if (mPlayingNISList == i) {
        ClearNISPlayListState();
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_ResetNISListAll);
#ifdef SKIP_ASM
/**
 * Resets both NIS lists (indices 0 and 1) with cSSXScriptEngine_ResetNISList().
 */
void cSSXScriptEngine::ResetNISListAll()
{
    int i;
    for (i = 0; i < 2; i++) {
        ResetNISList(i);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_GetNISListScriptCategory);
#ifdef SKIP_ASM
/**
 * Looks up the script category of one entry of a NIS list (tNISList_GetScriptCategory).
 *
 * @param i  NIS list (eNISList)
 * @param listIndex  entry in the list
 * @return the entry's script category
 */
int cSSXScriptEngine::GetNISListScriptCategory(eNISList i, int listIndex)
{
    return mpNISLists[i].GetScriptCategory(listIndex);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_GetNISListVideoCategory);
#ifdef SKIP_ASM
/**
 * Looks up the video category of entry @p listIndex of NIS list @p nisList: tNISList_GetVideoCategory on mpNISLists[@p
 * nisList].
 *
 * @param nisList  the NIS list (0 main, 1 auxiliary transition)
 * @param listIndex  the entry index
 * @return the entry's video category
 */
int cSSXScriptEngine::GetNISListVideoCategory(eNISList nisList, int listIndex)
{
    return mpNISLists[nisList].GetVideoCategory(listIndex);
}
#endif
//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_GetNISListScriptIndex);
#ifdef SKIP_ASM
/**
 * Looks up the script index of entry @p listIndex of NIS list @p nisList: tNISList_GetScriptIndex on mpNISLists[@p
 * nisList].
 *
 * @param nisList  the NIS list (0 main, 1 auxiliary transition)
 * @param listIndex  the entry index
 * @return the entry's script index
 */
int cSSXScriptEngine::GetNISListScriptIndex(eNISList nisList, int listIndex)
{
    return mpNISLists[nisList].GetScriptIndex(listIndex);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_GetNISListState);
#ifdef SKIP_ASM
/**
 * Polls the pending loads, then queries a NIS list's state (tNISList_GetState).
 *
 * @param i  NIS list (eNISList)
 * @return the list's state (eNISListState)
 */
int cSSXScriptEngine::GetNISListState(eNISList i)
{
    UpdateLoad();
    return mpNISLists[i].GetState();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_GetNISListPlayState);
#ifdef SKIP_ASM
/**
 * Queries a NIS list's play state (tNISList_GetPlayState).
 *
 * @param i  NIS list (eNISList)
 * @return the list's play state (eNISListStatePlay)
 */
int cSSXScriptEngine::GetNISListPlayState(eNISList i)
{
    return mpNISLists[i].GetPlayState();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_GetNISListLength);
#ifdef SKIP_ASM
/**
 * Returns the number of entries in a NIS list (tNISList_GetLength).
 *
 * @param i  NIS list (eNISList)
 * @return the entry count
 */
int cSSXScriptEngine::GetNISListLength(eNISList i)
{
    return tNISList_GetLength(&mpNISLists[i]);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_IsNISListNextScriptReady);
#ifdef SKIP_ASM
extern "C" void tNISList_IsPendingScriptReady(tNISList* list, int unused);

/**
 * Asks whether the pending script of NIS list @p nisList is ready: tNISList_IsPendingScriptReady on mpNISLists[@p
 * nisList].
 *
 * The list's byte offset is passed as an extra argument the callee ignores. The C declares no return value; the answer
 * is left in the return register.
 *
 * @param nisList  the NIS list (0 main, 1 auxiliary transition)
 */
void cSSXScriptEngine::IsNISListNextScriptReady(int nisList)
{
    int offset = nisList * sizeof(tNISList);
    tNISList_IsPendingScriptReady(&mpNISLists[nisList], offset);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_IsActiveNISInTransition);
#ifdef SKIP_ASM
/**
 * Tells whether the NIS list that is playing is in a transition.
 *
 * @return 0 when no list is playing (mPlayingNISList is 2), otherwise tNISList_IsInTransition() of the playing
 *     list
 */
int cSSXScriptEngine::IsActiveNISInTransition()
{
    int i = mPlayingNISList;
    if (i == keNISList_Num) {
        return 0;
    }
    return tNISList_IsInTransition(&mpNISLists[i]);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_IsActiveNISSkippable);
#ifdef SKIP_ASM
// PORT: the unit declares tNISList_GetPlayState as returning void, but this caller uses
// its int result; bind an int-returning alias by asm label.

/**
 * Tells whether the player may skip the NIS that is playing.
 *
 * @return 1 when no NIS list plays; otherwise 1 only when the no-skip countdown is 0, the list allows
 *         skipping and
 *         its play state is not 3
 */
int cSSXScriptEngine::IsActiveNISSkippable()
{
    int idx = mPlayingNISList;
    if (idx == keNISList_Num) {
        return 1;
    }
    int skippable = 0;
    if (mNumFramesNoSkip == 0) {
        if (mpNISLists[idx].IsSkipAllowed() != 0) {
            skippable = mpNISLists[mPlayingNISList].GetPlayState() != keNISListStatePlay_Paused;
        }
    }
    return skippable;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_IsPlayingNISListPlayer);
#ifdef SKIP_ASM
/**
 * Tells whether a script player belongs to the NIS list that is playing.
 *
 * @param pScriptPlayerMain  the script player
 * @return 0 when no NIS list plays, otherwise tNISList_IsPlayingScriptOwner()'s answer
 */
int cSSXScriptEngine::IsPlayingNISListPlayer(cScriptPlayerMain* pScriptPlayerMain)
{
    int i = mPlayingNISList;
    if (i == keNISList_Num) {
        return 0;
    }
    return mpNISLists[i].IsPlayingScriptOwner(pScriptPlayerMain);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_AddToIdleListByScriptCategory);
#ifdef SKIP_ASM
/**
 * Adds a script chosen from a category to a viewport's idle list.
 *
 * @param i  viewport index
 * @param scriptCategory  script category
 * @param flag  nonzero to play the script in a loop (control bits 8)
 * @param mainCharAIIndex  AI index of the main character, or -1
 * @param supportChar0AIIndex  AI index of the first supporting character, or -1
 * @param supportChar1AIIndex  AI index of the second supporting character, or -1
 */
void cSSXScriptEngine::AddToIdleListByScriptCategory(int i, int scriptCategory, int flag, int mainCharAIIndex,
                                                     int supportChar0AIIndex, int supportChar1AIIndex)
{
    mpIdleLists[i].AddByScriptCategory(scriptCategory, flag ? 8 : 0, 0, mainCharAIIndex, supportChar0AIIndex,
                                       supportChar1AIIndex);
}
#endif
//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_ReadyIdleList);
#ifdef SKIP_ASM
/**
 * Prepares a viewport's idle list for playing.
 *
 * @param i  viewport index
 * @param flag  nonzero to play the list as soon as it is ready (On Tour playOnReady)
 */
void cSSXScriptEngine::ReadyIdleList(int i, int flag)
{
    mpIdleLists[i].ReadyList(flag ? 2 : 0);
}
#endif
//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_PlayIdleList);
#ifdef SKIP_ASM
/**
 * Starts playing a viewport's idle list, without a transition in.
 *
 * @param i  viewport index
 */
void cSSXScriptEngine::PlayIdleList(int i)
{
    mpIdleLists[i].Play(false, false);
}
#endif
//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_ResetIdleList);
#ifdef SKIP_ASM
/**
 * Resets a viewport's idle list (tNISList_Reset(list, 1)).
 *
 * @param i  viewport index
 */
void cSSXScriptEngine::ResetIdleList(int i)
{
    mpIdleLists[i].Reset(true);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_ResetIdleListAll);
#ifdef SKIP_ASM
/**
 * Resets both of the engine's idle lists with the NIS list reset routine tNISList_Reset(list, 1).
 *
 * Unlike cSSXScriptEngine_ResetNISList(), it leaves the NIS play state alone.
 */
void cSSXScriptEngine::ResetIdleListAll()
{
    for (int i = 0; i < 2; i++) {
        mpIdleLists[i].Reset(true);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_GetIdleListState);
#ifdef SKIP_ASM
/**
 * Polls the pending loads, then queries a viewport's idle-list state; On Tour returns it, this is void.
 *
 * @param i  viewport index
 */
void cSSXScriptEngine::GetIdleListState(int i)
{
    UpdateLoad();
    mpIdleLists[i].GetState();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_RequestScriptByCategory);
#ifdef SKIP_ASM
/**
 * Requests a script chosen from a category, with up to three characters cast in it.
 *
 * The AI indices go into a setup-info node from the pool, which becomes the request's user data and returns
 * to
 * the pool if the request fails.
 *
 * @param category  script category
 * @param mainCharAIIndex  AI index of the main character, or -1
 * @param supportChar0AIIndex  AI index of the first supporting character, or -1
 * @param supportChar1AIIndex  AI index of the second supporting character, or -1
 * @return the request handle, or a negative value when no script qualifies or the request fails
 */
int cSSXScriptEngine::RequestScriptByCategory(eSSXScriptCategory category, int mainCharAIIndex, int supportChar0AIIndex,
                                              int supportChar1AIIndex)
{
    // PORT: one variable holds the script pointer and then the result
    int outcome = (int)GetScriptFromCategory(category, mainCharAIIndex, supportChar0AIIndex, supportChar1AIIndex);
    if (outcome == 0) return -1;
    int* node = (int*)AllocScriptSetupInfo();
    node[0] = mainCharAIIndex;
    node[1] = supportChar0AIIndex;
    node[2] = supportChar1AIIndex;
    outcome = RequestAnimationScript(*(int*)outcome, node);
    if (outcome < 0) {
        ReleaseScriptSetupInfo(node);
    }
    return outcome;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_RequestScriptByIndex);
#ifdef SKIP_ASM
/**
 * Requests a script by its master-table index, with up to three characters cast in it.
 *
 * AI indices outside the allocated riders become -1.
 *
 * @param key  script index in the master table
 * @param mainCharAIIndex  AI index of the main character, or -1
 * @param supportChar0AIIndex  AI index of the first supporting character, or -1
 * @param supportChar1AIIndex  AI index of the second supporting character, or -1
 * @return the request handle, or a negative value when the request fails
 */
int cSSXScriptEngine::RequestScriptByIndex(int key, int mainCharAIIndex, int supportChar0AIIndex,
                                           int supportChar1AIIndex)
{
    int n = SSXApp->Game->AI->NumberOfRidersAllocated;
    if (mainCharAIIndex < 0 || mainCharAIIndex >= n) {
        mainCharAIIndex = -1;
    }
    if (supportChar0AIIndex < 0 || supportChar0AIIndex >= n) {
        supportChar0AIIndex = -1;
    }
    if (supportChar1AIIndex < 0 || supportChar1AIIndex >= n) {
        supportChar1AIIndex = -1;
    }
    int* node = (int*)AllocScriptSetupInfo();
    node[0] = mainCharAIIndex;
    node[1] = supportChar0AIIndex;
    node[2] = supportChar1AIIndex;
    int requestId = RequestAnimationScript(key, node);
    if (requestId < 0) {
        ReleaseScriptSetupInfo(node);
    }
    return requestId;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_RequestScriptByHashID);
#ifdef SKIP_ASM
/**
 * Requests the master-table script with the given hash ID, with up to three characters cast in it.
 *
 * @param id  script hash ID
 * @param mainCharAIIndex  AI index of the main character, or -1
 * @param supportChar0AIIndex  AI index of the first supporting character, or -1
 * @param supportChar1AIIndex  AI index of the second supporting character, or -1
 * @return the request handle, or -1 when no script has that ID or the request fails
 */
int cSSXScriptEngine::RequestScriptByHashID(int id, int mainCharAIIndex, int supportChar0AIIndex,
                                            int supportChar1AIIndex)
{
    int i = 0;
    if (*(int*)mpMasterTableHeader > 0) {
        do {
            if (((int)(mpMasterTable)[i].hashID) == id)
                return RequestScriptByIndex(i, mainCharAIIndex, supportChar0AIIndex, supportChar1AIIndex);
            i++;
        } while (i < *(int*)mpMasterTableHeader);
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_PlayRequestScript);
#ifdef SKIP_ASM
/**
 * Plays a requested script in a given view: stores the view in the request's setup info, then plays it.
 *
 * @param val  view index (On Tour viewIndex)
 * @param key  request handle
 * @param autoRecycle  passed to cBXScriptEngine_PlayScript(); On Tour calls it autoRecycle
 * @param loop  passed to cBXScriptEngine_PlayScript(); On Tour calls it loop
 */
void cSSXScriptEngine::PlayRequestScript(int val, int key, bool autoRecycle, bool loop)
{
    tSSXScriptSetupInfo* setupInfo = GetScriptSetupInfo(GetRequestPlayerByReqHandle(key));
    setupInfo->viewIndex = val;
    PlayScript(key, autoRecycle, loop);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_SelectScriptFromCategory);
#ifdef SKIP_ASM
/**
 * Picks a script from a category with GetScriptFromCategory() and returns its index.
 *
 * @param category  script category
 * @param mainCharAIIndex  AI index of the main character, or -1
 * @param supportChar0AIIndex  AI index of the first supporting character, or -1
 * @param supportChar1AIIndex  AI index of the second supporting character, or -1
 * @return the chosen script's master-table index, or -1 when none qualifies
 */
int cSSXScriptEngine::SelectScriptFromCategory(eSSXScriptCategory category, int mainCharAIIndex,
                                               int supportChar0AIIndex, int supportChar1AIIndex)
{
    int* script = GetScriptFromCategory(category, mainCharAIIndex, supportChar0AIIndex, supportChar1AIIndex);
    if (script == 0)
        return -1;
    return *script;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_OnDataUnavailable);
#ifdef SKIP_ASM
extern "C" int cSSXScriptEngine_GetNextAvailableAsyncBankID(cSSXScriptEngine* self);

/**
 * Starts an asynchronous load of the script data bank file that holds a missing data identifier.
 *
 * The file name is "data/scripts/scdat.big|data/scripts/" followed by @p key as eight digits and ".big".
 * cSSXScriptEngine_AsyncLoadScriptBank() loads it with memory flags 0x100 and @p key as the data identifier into
 * the first free bank from 2 up (cSSXScriptEngine_GetNextAvailableAsyncBankID, which gives -1 when all are in use).
 *
 * @param key  the script data identifier that is not available (On Tour: scriptDataIndex)
 * @return always true
 */
bool cSSXScriptEngine::OnDataUnavailable(int key)
{
    char buf[128];
    sprintf(buf, "%s%08d.big", "data/scripts/scdat.big|data/scripts/", key);
    AsyncLoadScriptBank(GetNextAvailableAsyncBankID(), buf, 0x100, key, 0, 0);
    return true;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_OnPendingDataCancelled);
#ifdef SKIP_ASM
extern "C" int cSSXScriptEngine_GetBankNumberByDataIdentifier(cSSXScriptEngine* self, int a1, int a2);
extern "C" void cSSXScriptEngine_CancelAsyncLoadScriptBank(cSSXScriptEngine* self, int idx, int a);

/**
 * Cancels the pending asynchronous load of the script bank that holds a data identifier.
 *
 * Finds the bank with cSSXScriptEngine_GetBankNumberByDataIdentifier(), searching from bank 2, and passes it to
 * cSSXScriptEngine_CancelAsyncLoadScriptBank(), which acts only if that bank has an async handle. A -1 (not
 * found) result is not checked.
 *
 * @param scriptDataIndex  the script data identifier whose load was cancelled (On Tour: scriptDataIndex)
 */
void cSSXScriptEngine::OnPendingDataCancelled(int scriptDataIndex)
{
    CancelAsyncLoadScriptBank(GetBankNumberByDataIdentifier(scriptDataIndex, 2), scriptDataIndex);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_OnScriptDataReleased);
#ifdef SKIP_ASM
/**
 * Purges the script bank that holds a data identifier once that data has been released.
 *
 * Finds the bank with cSSXScriptEngine_GetBankNumberByDataIdentifier(), searching from bank 2, and calls
 * cSSXScriptEngine_PurgeScriptBank() only when one was found.
 *
 * @param scriptDataIndex  the released script data identifier (On Tour: scriptDataIndex)
 */
void cSSXScriptEngine::OnScriptDataReleased(int scriptDataIndex)
{
    int idx = GetBankNumberByDataIdentifier(scriptDataIndex, 2);
    if (idx >= 0) {
        PurgeScriptBank(idx);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_OnAttachData);
#ifdef SKIP_ASM
/**
 * Handles data attached from a script bank, by file extension: scripts, animation banks or sound banks.
 *
 * "scr" data is registered as a script and tagged with the bank being attached (mCurrAttachingBankNum);
 * "anm" and "snd" data is linked into the animation or sound bank manager under that bank number. Overrides
 * cDataManager's hook (slot 2 of cSSXScriptEngine_cDataManager_vtbl); the data record's two user words keep the data
 * kind and the bank number for OnDetachData().
 *
 * @param pName  the data's name, compared by its first three characters
 * @param pData  the attached data
 * @param dataSize  size of the data in bytes
 * @param pUserData1  receives the data kind (eScriptBankDataKind)
 * @param pUserData2  receives the bank number for animation and sound data
 */
void cSSXScriptEngine::OnAttachData(const char* pName, void* pData, int dataSize, void*& pUserData1, void*& pUserData2)
{
    // ORIGINAL-PTR: the hook's user data are void*& (the preview's OnAttachData__12cDataManagerPCcPviRPvT4, which this
    // override shares); retail stores the data kind and the bank number in them as plain words
    if (strncmp("scr", pName, 3) == 0) {
        tSSXScriptHeader* bankHeader = (tSSXScriptHeader*)GetSSXScriptHeader1(pData);
        bankHeader->bankNum = mCurrAttachingBankNum;
        pUserData1 = (void*)keScriptBankData_Script;
        AttachScript(pData, bankHeader->scriptIndex);
    } else if (strncmp("anm", pName, 3) == 0) {
        pUserData1 = (void*)keScriptBankData_Animation;
        pUserData2 = (void*)mCurrAttachingBankNum;
        mAnimationBankManager.LinkBank(mCurrAttachingBankNum, pData);
    } else if (strncmp("snd", pName, 3) == 0) {
        pUserData1 = (void*)keScriptBankData_Sound;
        pUserData2 = (void*)mCurrAttachingBankNum;
        mSoundBankManager.LinkBank(mCurrAttachingBankNum, pData, dataSize);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_OnDetachData);
#ifdef SKIP_ASM
/**
 * Handles data detached from a script bank: unregisters the script or unlinks the animation or sound bank. Overrides
 * cDataManager's hook (slot 3 of cSSXScriptEngine_cDataManager_vtbl).
 *
 * @param pData  the detached data
 * @param dataSize  size of the data (unused)
 * @param pUserData1  data kind stored by OnAttachData() (eScriptBankDataKind)
 * @param pUserData2  bank number stored by OnAttachData()
 */
void cSSXScriptEngine::OnDetachData(void* pData, int dataSize, void* pUserData1, void* pUserData2)
{
    // ORIGINAL-PTR: the hook's user data are void* (the preview's cDataManager hooks, which this override shares);
    // OnAttachData stored the data kind and the bank number in them as plain words
    switch ((int)pUserData1) {
    case keScriptBankData_Script:
        DetachScript(GetSSXScriptHeader1(pData)->scriptIndex);
        break;
    case keScriptBankData_Animation:
        mAnimationBankManager.UnlinkBank((int)pUserData2);
        break;
    case keScriptBankData_Sound:
        mSoundBankManager.UnlinkBank1((int)pUserData2);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_OnStartScript);
#ifdef SKIP_ASM
// PORT: callers elsewhere declare cSSXScriptEngine_BuildCharacterBitRoleArray with two args; it takes the three player
// slots too.





/**
 * Picks a random variation for each entity of a script that is starting, then counts the play.
 *
 * Choice entities (keSSXEntityType_Actor) only pick options whose character mask matches the cast (flags built from the
 * three AI
 * indices), and a picked option tied to a cast slot uses that slot up; other entities pick any variation. The
 * script's play count in the master table is incremented.
 *
 * @param script  the script player starting the script
 * @param idx  the script's master-table index
 * @param pUserData  the request's setup info: the three AI indices of the cast
 */
// Picks a random option for every choice event of a script, honouring the per-slot team flags.
void cSSXScriptEngine::OnStartScript(cScriptPlayerMain* script, int idx, void* pUserData)
{
    int* players = (int*)pUserData;
    int flags[21];
    int cands[32];
    unsigned int all = 0;
    int i;
    BuildCharacterBitRoleArray(flags, players[0], players[1], players[2]);
    {
        int j;
        for (j = 0; j < 21; j++)
            all |= flags[j];
    }
    PC_HOOK(script_cast, 1); // PC: online, the variations draw from the race's own stream (pc/net/race.cpp)
    for (i = 0; i < (script->mpSystemHeader)->numEntities; i++) {
        cScriptPlayerEntity* ev = (cScriptPlayerEntity*)script->GetEntity(i);
        if (ev->GetType() == keSSXEntityType_Actor) {
            int cnt = ev->GetNumVariations();
            if (cnt >= 2) {
                int numCands = 0;
                int k;
                for (k = 0; k < cnt; k++) {
                    tSSXHeaderActor* opt = (tSSXHeaderActor*)GetSSXActorHeader1(ev, k);
                    int slot = kRoleToFilterEnumMappingTable[opt->role];
                    if (slot >= 0) {
                        if (opt->character == 0 || (opt->character & flags[slot]) != 0)
                            cands[numCands++] = k;
                    } else {
                        if (opt->character == 0 || (opt->character & all) != 0)
                            cands[numCands++] = k;
                    }
                }
                if (numCands > 0) {
                    ev->SetEntityVariation(cands[BXrand() % numCands]);
                    tSSXHeaderActor* opt = (tSSXHeaderActor*)GetSSXActorHeader(ev);
                    int slot = kRoleToFilterEnumMappingTable[opt->role];
                    if (slot >= 0) {
                        all &= ~flags[slot];
                        flags[slot] = 0;
                    }
                }
            }
        } else {
            int cnt = ev->GetNumVariations();
            if (cnt >= 2)
                ev->SetEntityVariation(BXrand() % cnt);
        }
    }
    PC_HOOK(script_cast, 0);
    mpMasterTable[idx].numTimesPlayed++;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_OnReleaseRequest);
#ifdef SKIP_ASM
/**
 * Returns a released request's setup-info node to the engine's pool.
 *
 * @param requestHandle  request handle (unused)
 * @param pUserData  the request's user data: its setup-info node
 */
void cSSXScriptEngine::OnReleaseRequest(int requestHandle, void* pUserData)
{
    ReleaseScriptSetupInfo(pUserData);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_AddObject);
#ifdef SKIP_ASM
extern "C" int cScriptDatabaseObject_AddObject(cScriptDatabaseObject* self, void* obj);
extern "C" int cScriptObjCameraManager_AddCameraObject(cScriptObjCameraManager* self, cScriptObjCamera* obj);
extern "C" int cScriptObjCameraManager_SetTransitionObject(cScriptObjCameraManager* self, void* obj);

/**
 * Adds a script object to the database and hooks cameras and transitions up to their camera manager.
 *
 * A camera (keScriptObjectType_Camera) joins the camera manager its word at +0x7C selects; a transition
 * (keScriptObjectType_Transition) is set on the
 * camera manager of the view its GetViewIndex names.
 *
 * @param obj  the script object
 * @return the object's database ID
 */
int cSSXScriptEngine::AddObject(cScriptObject* obj)
{
    int result = ((cScriptDatabaseObject*)(this))->cScriptDatabaseObject::AddObject(obj);
    if (obj->mObjType == keScriptObjectType_Camera) {
        cScriptObjCamera* camera = (cScriptObjCamera*)obj;
        mObjectCameraManager[camera->mViewIndex].AddCameraObject(camera);
    } else if (obj->mObjType == keScriptObjectType_Transition) {
        cScriptObjTransition* transition = (cScriptObjTransition*)obj;
        mObjectCameraManager[transition->GetViewIndex()].SetTransitionObject(obj);
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_RemoveObject);
#ifdef SKIP_ASM
extern "C" void cScriptObjCameraManager_RemoveCameraObject(void* slot, void* obj);
extern "C" int cScriptDatabaseObject_RemoveObject(cScriptDatabaseObject* self, int idx);

/**
 * Removes a script object from the database, first unhooking a camera or transition from its camera manager.
 *
 * @param idx  the object's database ID
 * @return cScriptDatabaseObject::RemoveObject's result
 */
bool cSSXScriptEngine::RemoveObject(int idx)
{
    cScriptObject* obj = GetObject(idx);
    if (obj->mObjType == keScriptObjectType_Camera) {
        cScriptObjCamera* camera = (cScriptObjCamera*)obj;
        mObjectCameraManager[camera->mViewIndex].RemoveCameraObject((cScriptObjCamera*)obj);
    } else if (obj->mObjType == keScriptObjectType_Transition) {
        cScriptObjTransition* transition = (cScriptObjTransition*)obj;
        mObjectCameraManager[transition->GetViewIndex()].SetTransitionObject(0);
    }
    return ((cScriptDatabaseObject*)(this))->cScriptDatabaseObject::RemoveObject(idx);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_IsObjInUseByPlayer);
#ifdef SKIP_ASM
extern "C" int cScriptObjCamera_IsInUseByPlayer(cScriptObjCamera* self, int val);

/**
 * Asks whether a script object is in use by a player, through the check for the object's type.
 *
 * Cameras (keScriptObjectType_Camera) and transitions (keScriptObjectType_Transition) have their own checks, others use
 * the database's. Overrides slot 4 of cScriptDatabaseObject's table.
 *
 * @param i  the object's database ID
 * @param val  player ID
 * @return whether the player uses the object
 */
bool cSSXScriptEngine::IsObjInUseByPlayer(int i, int val)
{
    cScriptObject* obj = GetObject(i);
    int type = obj->mObjType;
    bool inUse;
    if (type == keScriptObjectType_Camera) {
        inUse = ((cScriptObjCamera*)obj)->IsInUseByPlayer(val);
    } else if (type != keScriptObjectType_Transition) {
        inUse = cScriptDatabaseObject::IsObjInUseByPlayer(i, val);
    } else {
        inUse = ((cScriptObjTransition*)obj)->IsInUseByPlayer(val);
    }
    return inUse;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_GetAnimationBankInfo__FPv);
#ifdef SKIP_ASM
/**
 * Returns the animation bank info of a script data bank.
 *
 * Forwards to cScriptAnimBankManager_GetBankInfo (On Tour cScriptAnimBankManager::GetBankInfo) on mAnimationBankManager
 * (+0xA28). On Tour asserts the bank number is in range; retail does not.
 *
 * @param bank  the bank number
 * @return the bank's tScriptAnimBankInfo record, or 0 if none is linked
 */
void* cSSXScriptEngine::GetAnimationBankInfo(int bank)
{
    return mAnimationBankManager.GetBankInfo(bank);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_GetSoundBankInfo__FPv);
#ifdef SKIP_ASM
/**
 * Returns the sound bank info of a script data bank.
 *
 * Forwards to cScriptSoundBankManager_GetBankInfo (On Tour cScriptSoundBankManager::GetBankInfo) on mSoundBankManager
 * (+0xA38).
 *
 * @param bank  the bank number
 * @return the bank's tScriptSoundBankInfo record
 */
void* cSSXScriptEngine::GetSoundBankInfo(int bank)
{
    return mSoundBankManager.GetBankInfo(bank);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_GetSubjectRider);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The race's AI manager (an inline call: retail reloads SSXApp->Game->AI for each use).
static inline cAI* subjectAI()
{
    return SSXApp->Game->AI;
}

// A player's rider, or 0 for no player.
static inline cRider* playerRider(cPlayer* player)
{
    return player;
}

// A computer rider's rider, or 0 for none.
static inline cRider* computerRider(cComputer* computer)
{
    return computer;
}

/**
 * Returns the rider a script subject refers to.
 *
 * Subjects 0-2 are the request's main and supporting characters (by AI index), 3-4 the human players, 5-9 the
 * computer riders then the actors, 10-14 the actors then the computer riders, and 15-20 the riders by index.
 *
 * @param slot  subject type (eSSXScriptSubject)
 * @param pPlayer  the script player whose request supplies the cast
 * @return the rider, or 0 when the subject has no rider
 */
void* cSSXScriptEngine::GetSubjectRider(int slot, cScriptPlayerMain* pPlayer)
{
    int riderIndex;
    switch (slot) {
    case keSSXSubject_MainChar: {
        tSSXScriptSetupInfo* setupInfo = GetScriptSetupInfo(pPlayer);
        if (setupInfo->mainCharAIIndex < 0) break;
        return subjectAI()->Riders[setupInfo->mainCharAIIndex];
    }
    case keSSXSubject_SupportChar0:
        riderIndex = GetScriptSetupInfo(pPlayer)->supportChar0AIIndex;
        if (riderIndex < 0) break;
        return subjectAI()->Riders[riderIndex];
    case keSSXSubject_SupportChar1:
        riderIndex = GetScriptSetupInfo(pPlayer)->supportChar1AIIndex;
        if (riderIndex < 0) break;
        return subjectAI()->Riders[riderIndex];
    case keSSXSubject_Player0: case keSSXSubject_Player1: {
        cAI* ai = subjectAI();
        int j = slot - keSSXSubject_Player0;
        if (j >= ai->NumberOfPlayersAllocated) break;
        return playerRider(ai->Players[j]);
    }
    case keSSXSubject_Computer0: case keSSXSubject_Computer1: case keSSXSubject_Computer2: case keSSXSubject_Computer3:
    case keSSXSubject_Computer4: {
        cAI* ai = subjectAI();
        int j = slot - keSSXSubject_Computer0;
        if (j >= ai->NumberOfComputersAllocated + ai->NumberOfActorsAllocated) break;
        if (j < ai->NumberOfComputersAllocated) return computerRider(ai->Computers[j]);
        return computerRider(ai->Actors[j - ai->NumberOfComputersAllocated]);
    }
    case keSSXSubject_Actor0: case keSSXSubject_Actor1: case keSSXSubject_Actor2: case keSSXSubject_Actor3:
    case keSSXSubject_Actor4: {
        cAI* ai = subjectAI();
        int j = slot - keSSXSubject_Actor0;
        if (j >= ai->NumberOfActorsAllocated + ai->NumberOfComputersAllocated) break;
        if (j < ai->NumberOfActorsAllocated) return computerRider(ai->Actors[j]);
        return computerRider(ai->Computers[j - ai->NumberOfActorsAllocated]);
    }
    case keSSXSubject_Rider0: case keSSXSubject_Rider1: case keSSXSubject_Rider2: case keSSXSubject_Rider3:
    case keSSXSubject_Rider4: case keSSXSubject_Rider5: {
        cAI* ai = subjectAI();
        int j = slot - keSSXSubject_Rider0;
        if (j >= ai->NumberOfRidersAllocated) break;
        return ai->Riders[j];
    }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_GetAnchorOrientation);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct sVec_27A0D8 {
    float x, y, z, w;
    sVec_27A0D8() {}
    sVec_27A0D8(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {}
} __attribute__((aligned(16)));
extern int cSSXScriptEngine_GetAnchorOrientation_initFlag;
extern t3Vector cSSXScriptEngine_GetAnchorOrientation_kPodiumOffsetTable[3];
// kPodiumOffsetTable is reached from 20 vectors before its start, as the lookup indexes by the raw id (20 .. 22).
// Another object stands at that address, one of the unit's colours, and gives it its name.
extern t3Vector cfm_sav_FE_HUD_PtChallenge_kPtChallengeSuccessColour_replay[];
extern "C" void cSSXScriptEngine_FillOrientationFromObjectOrientationInfo_v(char* self, int slot, sVec_27A0D8* pos, int* flag, float* pitch, float* yaw, int cat,
                                const sVec_27A0D8* off) __asm__("cSSXScriptEngine_FillOrientationFromObjectOrientationInfo");
// PORT: a byte view of GetSSXScriptHeader's result (its first byte, read signed), bound by asm label.
signed char* GetSSXScriptHeader_p(void* self) __asm__("GetSSXScriptHeader__FPv");

extern "C" void cSSXScriptEngine_GetAnchorOrientation_impl(char* self, int id, void* obj, sVec_27A0D8* pos, int* baseRotX, float* baseRotY, float* baseRotZ) __asm__("cSSXScriptEngine_GetAnchorOrientation");
/**
 * Fills the base position and rotations of a script anchor.
 *
 * Clears the three angles and sets @p pos to (0, 0, 0, 1), then by @p id: - 1-18: the start point of subject rider @p
 * id + 2 (cSSXScriptEngine_GetSubjectRider, cSSXScriptEngine_FillOrientationFromStartPointInfo); 40-60: the orientation
 * of subject rider @p id - 40 (cSSXScriptEngine_FillOrientationFromRiderOrientationInfo). - Everything else uses
 * cSSXScriptEngine_FillOrientationFromObjectOrientationInfo with object type 0 (20-23), 1-4 (25-28), 5-6 (29-30), 7
 * (19), 8 (24), 9-11 (31-33) or 12-17 (34-39), category 50, or 43 for 29-30 when the player's script header
 * (GetSSXScriptHeader) starts with a nonzero byte. - 20-22 add a fixed offset from cSSXScriptEngine_GetAnchorOrientation_kPodiumOffsetTable, filled once (guard
 * cSSXScriptEngine_GetAnchorOrientation_initFlag): (-20, 0, 340), (-20, -275, 280), (-20, 275, 280). - 19, 23, 25-28, 31 and 34-36 drop the position onto
 * the ground: z becomes the hit point's z from cBXNash_getGroundHeight on the game's BXNash; 25 first lowers z by 1000.
 * Other ids leave the cleared values.
 *
 * @param id  the anchor type
 * @param obj  the script player (cScriptPlayerMain)
 * @param pos  receives the base position
 * @param baseRotX  receives the base X rotation
 * @param baseRotY  receives the base Y rotation
 * @param baseRotZ  receives the base Z rotation
 */
extern "C" void cSSXScriptEngine_GetAnchorOrientation_impl(char* self, int id, void* obj, sVec_27A0D8* pos, int* baseRotX, float* baseRotY, float* baseRotZ)
{
    *baseRotX = 0;
    *baseRotY = 0;
    *baseRotZ = 0;
    *pos = sVec_27A0D8(0.0f, 0.0f, 0.0f, 1.0f);
    switch (id) {
    case 40: case 41: case 42: case 43: case 44: case 45: case 46: case 47: case 48: case 49: case 50:
    case 51: case 52: case 53: case 54: case 55: case 56: case 57: case 58: case 59: case 60: {
        void* subjectRider = ((cSSXScriptEngine*)self)->GetSubjectRider(id - 40, (cScriptPlayerMain*)obj);
        if (subjectRider != 0)
            ((cSSXScriptEngine*)self)->FillOrientationFromRiderOrientationInfo((cRider*)subjectRider, (t4Vector*)pos,
                                                                               baseRotX, baseRotY, baseRotZ);
        break;
    }
    case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12:
    case 13: case 14: case 15: case 16: case 17: case 18: {
        void* subjectRider = ((cSSXScriptEngine*)self)->GetSubjectRider(id + 2, (cScriptPlayerMain*)obj);
        if (subjectRider != 0)
            ((cSSXScriptEngine*)self)->FillOrientationFromStartPointInfo((cRider*)subjectRider, (t4Vector*)pos,
                                                                         baseRotX, baseRotY, baseRotZ);
        break;
    }
    case 25:
        cSSXScriptEngine_FillOrientationFromObjectOrientationInfo_v(self, 1, pos, baseRotX, baseRotY, baseRotZ, 50, 0);
        ((float*)pos)[2] -= 1000.0f;
        {
            sVec_27A0D8 n;
            sVec_27A0D8 groundHit;
            if (SSXApp->Game->BXNash->getGroundHeight((float*)pos, *(t4Vector*)&groundHit, *(t4Vector*)&n))
                pos->z = groundHit.z;
        }
        break;
    case 26:
        cSSXScriptEngine_FillOrientationFromObjectOrientationInfo_v(self, 2, pos, baseRotX, baseRotY, baseRotZ, 50, 0);
        {
            sVec_27A0D8 n;
            sVec_27A0D8 groundHit;
            if (SSXApp->Game->BXNash->getGroundHeight((float*)pos, *(t4Vector*)&groundHit, *(t4Vector*)&n))
                pos->z = groundHit.z;
        }
        break;
    case 27:
        cSSXScriptEngine_FillOrientationFromObjectOrientationInfo_v(self, 3, pos, baseRotX, baseRotY, baseRotZ, 50, 0);
        {
            sVec_27A0D8 n;
            sVec_27A0D8 groundHit;
            if (SSXApp->Game->BXNash->getGroundHeight((float*)pos, *(t4Vector*)&groundHit, *(t4Vector*)&n))
                pos->z = groundHit.z;
        }
        break;
    case 28:
        cSSXScriptEngine_FillOrientationFromObjectOrientationInfo_v(self, 4, pos, baseRotX, baseRotY, baseRotZ, 50, 0);
        {
            sVec_27A0D8 n;
            sVec_27A0D8 groundHit;
            if (SSXApp->Game->BXNash->getGroundHeight((float*)pos, *(t4Vector*)&groundHit, *(t4Vector*)&n))
                pos->z = groundHit.z;
        }
        break;
    case 29:
    {
        int cat = 50;
        if (*GetSSXScriptHeader_p(obj) != 0)
            cat = 43;
        cSSXScriptEngine_FillOrientationFromObjectOrientationInfo_v(self, 5, pos, baseRotX, baseRotY, baseRotZ, cat, 0);
    }
        break;
    case 30:
    {
        int cat = 50;
        if (*GetSSXScriptHeader_p(obj) != 0)
            cat = 43;
        cSSXScriptEngine_FillOrientationFromObjectOrientationInfo_v(self, 6, pos, baseRotX, baseRotY, baseRotZ, cat, 0);
    }
        break;
    case 31:
        cSSXScriptEngine_FillOrientationFromObjectOrientationInfo_v(self, 9, pos, baseRotX, baseRotY, baseRotZ, 50, 0);
        {
            sVec_27A0D8 n;
            sVec_27A0D8 groundHit;
            if (SSXApp->Game->BXNash->getGroundHeight((float*)pos, *(t4Vector*)&groundHit, *(t4Vector*)&n))
                pos->z = groundHit.z;
        }
        break;
    case 32:
        cSSXScriptEngine_FillOrientationFromObjectOrientationInfo_v(self, 10, pos, baseRotX, baseRotY, baseRotZ, 50, 0);
        break;
    case 33:
        cSSXScriptEngine_FillOrientationFromObjectOrientationInfo_v(self, 11, pos, baseRotX, baseRotY, baseRotZ, 50, 0);
        break;
    case 34: case 35: case 36:
        cSSXScriptEngine_FillOrientationFromObjectOrientationInfo_v(self, id - 22, pos, baseRotX, baseRotY, baseRotZ, 50, 0);
        {
            sVec_27A0D8 n;
            sVec_27A0D8 groundHit;
            if (SSXApp->Game->BXNash->getGroundHeight((float*)pos, *(t4Vector*)&groundHit, *(t4Vector*)&n))
                pos->z = groundHit.z;
        }
        break;
    case 37: case 38: case 39:
        cSSXScriptEngine_FillOrientationFromObjectOrientationInfo_v(self, id - 22, pos, baseRotX, baseRotY, baseRotZ, 50, 0);
        break;
    case 19:
        cSSXScriptEngine_FillOrientationFromObjectOrientationInfo_v(self, 7, pos, baseRotX, baseRotY, baseRotZ, 50, 0);
        {
            sVec_27A0D8 n;
            sVec_27A0D8 groundHit;
            if (SSXApp->Game->BXNash->getGroundHeight((float*)pos, *(t4Vector*)&groundHit, *(t4Vector*)&n))
                pos->z = groundHit.z;
        }
        break;
    case 20: case 21: case 22: {
        if (cSSXScriptEngine_GetAnchorOrientation_initFlag == 0) {
            cSSXScriptEngine_GetAnchorOrientation_kPodiumOffsetTable[0].x = -20.0f;
            cSSXScriptEngine_GetAnchorOrientation_kPodiumOffsetTable[0].y = 0.0f;
            cSSXScriptEngine_GetAnchorOrientation_kPodiumOffsetTable[0].z = 340.0f;
            cSSXScriptEngine_GetAnchorOrientation_kPodiumOffsetTable[1].x = -20.0f;
            cSSXScriptEngine_GetAnchorOrientation_kPodiumOffsetTable[1].y = -275.0f;
            cSSXScriptEngine_GetAnchorOrientation_kPodiumOffsetTable[1].z = 280.0f;
            cSSXScriptEngine_GetAnchorOrientation_kPodiumOffsetTable[2].x = -20.0f;
            cSSXScriptEngine_GetAnchorOrientation_kPodiumOffsetTable[2].y = 275.0f;
            cSSXScriptEngine_GetAnchorOrientation_kPodiumOffsetTable[2].z = 280.0f;
            cSSXScriptEngine_GetAnchorOrientation_initFlag = 1;
        }
        t3Vector* anchorOffset = &cfm_sav_FE_HUD_PtChallenge_kPtChallengeSuccessColour_replay[id];
        sVec_27A0D8 off(anchorOffset->x, anchorOffset->y, anchorOffset->z, 0.0f);
        cSSXScriptEngine_FillOrientationFromObjectOrientationInfo_v(self, 0, pos, baseRotX, baseRotY, baseRotZ, 50, &off);
        break;
    }
    case 23:
        cSSXScriptEngine_FillOrientationFromObjectOrientationInfo_v(self, 0, pos, baseRotX, baseRotY, baseRotZ, 50, 0);
        {
            sVec_27A0D8 n;
            sVec_27A0D8 groundHit;
            if (SSXApp->Game->BXNash->getGroundHeight((float*)pos, *(t4Vector*)&groundHit, *(t4Vector*)&n))
                pos->z = groundHit.z;
        }
        break;
    case 24:
        cSSXScriptEngine_FillOrientationFromObjectOrientationInfo_v(self, 8, pos, baseRotX, baseRotY, baseRotZ, 50, 0);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_MakeTransitionObject);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// cTransitionObj's constructor, called on a fade's buffer. Retail fills the white fade's colour after the
// allocation, straight into the constructor's argument (EA's inline tARGB(a, r, g, b), which our tARGB lacks), and
// shares that code with the coloured fade, so both fades are built by hand.
void* cTransitionObj_cTransitionObj(void* self) __asm__("cTransitionObj_cTransitionObj__FPv");

static inline cFade_TObj* initFx_27A4A0(cFade_TObj* p, const tARGB& col)
{
#if RETAIL_VTABLES
    cTransitionObj_cTransitionObj(p);
    VPTR_AT(p, 0) = cFade_TObj_vtbl;
    p->mColour = col;
    return p;
#else
    return ::new (p) cFade_TObj(col);
#endif /* RETAIL_VTABLES */
}

/**
 * Creates a screen-transition effect object of the given type and colour.
 *
 * keScriptTransition_Fade and keScriptTransition_CrossFade are fades (CrossFade always uses white), WipeLeft,
 * WipeRight, WipeUp and WipeDown directional wipes and WipeCircle a circle; CameraBlend and Cut make nothing. Colour
 * keScriptTransitionColour_Black is (1, 0, 0, 0) and White all ones (tARGB's A, R, G, B).
 *
 * @param type  transition type (eScriptTransition)
 * @param mode  transition colour (eScriptTransitionColour)
 * @return the new transition object, or 0
 */
void* cSSXScriptEngine::MakeTransitionObject(int type, int mode)
{
    tARGB color;
    switch (mode) {
    case keScriptTransitionColour_Black:
        color.A = 1.0f;
        color.R = 0.0f;
        color.G = 0.0f;
        color.B = 0.0f;
        break;
    case keScriptTransitionColour_White:
        color.A = 1.0f;
        color.R = 1.0f;
        color.G = 1.0f;
        color.B = 1.0f;
        break;
    }
    switch (type) {
    case keScriptTransition_Fade: {
        cFade_TObj* fxObj = (cFade_TObj*)cTransitionObj::operator new(sizeof(cFade_TObj));
        tARGB fxColor = color;
        return initFx_27A4A0(fxObj, fxColor);
    }
    case keScriptTransition_WipeLeft:
        return new cWipe_TObj(color, -1, 0);
    case keScriptTransition_WipeRight:
        return new cWipe_TObj(color, 1, 0);
    case keScriptTransition_WipeUp:
        return new cWipe_TObj(color, 0, -1);
    case keScriptTransition_WipeDown:
        return new cWipe_TObj(color, 0, 1);
    case keScriptTransition_WipeCircle:
        return new cCircle_TObj(color);
    case keScriptTransition_CrossFade: {
        cFade_TObj* fxObj = (cFade_TObj*)cTransitionObj::operator new(sizeof(cFade_TObj));
        tARGB fxColor;
        fxColor.A = 1.0f;
        fxColor.R = 1.0f;
        fxColor.G = 1.0f;
        fxColor.B = 1.0f;
        return initFx_27A4A0(fxObj, fxColor);
    }
    case keScriptTransition_CameraBlend:
    case keScriptTransition_Cut:
        break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_GetScriptSetupInfo__FPv);
#ifdef SKIP_ASM
/**
 * Returns the script setup info of a script player: the user data of its request (cBXScriptEngine::GetRequestUserData).
 *
 * @param pPlayer  the script player
 * @return the setup info
 */
tSSXScriptSetupInfo* cSSXScriptEngine::GetScriptSetupInfo(cScriptPlayerMain* pPlayer)
{
    return (tSSXScriptSetupInfo*)((cBXScriptEngine*)this)->GetRequestUserData(pPlayer);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_GetTransportWorldSectionID);
#ifdef SKIP_ASM
/**
 * Returns the world section ID of BE section 43: cSectionMan_getWorldSectionIDFromBESectionID on the game's SectionMan.
 *
 * @return the world section ID
 */
int cSSXScriptEngine::GetTransportWorldSectionID()
{
    return SSXApp->Game->SectionMan->getWorldSectionIDFromBESectionID(43);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_OnInSeqPlay);
#ifdef SKIP_ASM
/**
 * Handles a script player starting: runs cBXScriptEngine_OnInSeqPlay() and tells the playing NIS list.
 *
 * @param pPlayer  the script player
 */
void cSSXScriptEngine::OnInSeqPlay(cScriptPlayerMain* pPlayer)
{
    cBXScriptEngine::OnInSeqPlay(pPlayer);
    int listIndex = mPlayingNISList;
    if (listIndex != keNISList_Num) {
        mpNISLists[listIndex].OnScriptPlay(GetRequestHandleFromPlayer(pPlayer), pPlayer);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_OnInSeqUpdate);
#ifdef SKIP_ASM
extern "C" void tNISList_OnScriptUpdate(void* self, int a1, void* obj, float x, float y);

/**
 * Passes a script player's frame update on to the playing NIS list, if any.
 *
 * @param pPlayer  the script player
 * @param x  current frame (On Tour currFrame)
 * @param y  frame delta (On Tour frameDelta)
 */
void cSSXScriptEngine::OnInSeqUpdate(cScriptPlayerMain* pPlayer, float x, float y)
{
    int listIndex = mPlayingNISList;
    if (listIndex != keNISList_Num) {
        tNISList_OnScriptUpdate(&mpNISLists[listIndex], GetRequestHandleFromPlayer(pPlayer),
                pPlayer, x, y);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_OnInSeqPlayStopping);
#ifdef SKIP_ASM
/**
 * Tells the playing NIS list, if any, that a script player is stopping.
 *
 * @param pPlayer  the script player
 */
void cSSXScriptEngine::OnInSeqPlayStopping(cScriptPlayerMain* pPlayer)
{
    int listIndex = mPlayingNISList;
    if (listIndex != keNISList_Num) {
        mpNISLists[listIndex].OnScriptStopping(GetRequestHandleFromPlayer(pPlayer), pPlayer);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_OnInSeqStop);
#ifdef SKIP_ASM
/**
 * Handles a script player stopping: tells the playing NIS list, then runs cBXScriptEngine_OnInSeqStop().
 *
 * @param pPlayer  the script player
 */
void cSSXScriptEngine::OnInSeqStop(cScriptPlayerMain* pPlayer)
{
    int listIndex = mPlayingNISList;
    if (listIndex != keNISList_Num) {
        mpNISLists[listIndex].OnScriptStop(GetRequestHandleFromPlayer(pPlayer), pPlayer);
    }
    cBXScriptEngine::OnInSeqStop(pPlayer);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_PlayTransportSequence);
#ifdef SKIP_ASM
static inline int sseWorldMode_A860()
{
    return SSXApp->Game->AI->NumberOfPlayersAllocated;
}

/**
 * Queues and plays the transport cut-scene sequence in NIS list keNISList_AuxTransition.
 *
 * Uses the gondola categories (keSSXScriptCategory_wctransportgondola*) when @p online is set and the heli ones
 * otherwise: leave, in-transit start, then the in-transit loop, or its mp variant when more than one player is
 * allocated. On Tour names the parameters isGondolaSequence and doLeave, so @p online selects the gondola, not online
 * play.
 *
 * @param online  selects the gondola sequence (On Tour isGondolaSequence)
 * @param intro  nonzero to start with the leave script (On Tour doLeave)
 */
void cSSXScriptEngine::PlayTransportSequence(bool online, bool intro)
{
    if (online) {
        if (intro) {
            AddToNISListByScriptCategory(keNISList_AuxTransition, keSSXScriptCategory_wctransportgondolaleave, 1, 1,
                -1, -1, -1);
        }
        AddToNISListByScriptCategory(keNISList_AuxTransition, keSSXScriptCategory_wctransportgondolaintransitstart, 0,
            0, -1, -1, -1);
        if (sseWorldMode_A860() == 1) {
            AddToNISListByScriptCategory(keNISList_AuxTransition, keSSXScriptCategory_wctransportgondolaintransitloop,
                8, 0, -1, -1, -1);
        } else {
            AddToNISListByScriptCategory(keNISList_AuxTransition,
                keSSXScriptCategory_wctransportgondolaintransitloopmp, 8, 0, -1, -1, -1);
        }
    } else {
        if (intro) {
            AddToNISListByScriptCategory(keNISList_AuxTransition, keSSXScriptCategory_wctransporthelileave, 1, 1, -1,
                -1, -1);
        }
        AddToNISListByScriptCategory(keNISList_AuxTransition, keSSXScriptCategory_wctransportheliintransitstart, 0, 1,
            -1, -1, -1);
        GrMan->mSkipNextPageFlip = 1;
        if (sseWorldMode_A860() == 1) {
            AddToNISListByScriptCategory(keNISList_AuxTransition, keSSXScriptCategory_wctransportheliintransitloop, 8,
                1, -1, -1, -1);
        } else {
            AddToNISListByScriptCategory(keNISList_AuxTransition, keSSXScriptCategory_wctransportheliintransitloopmp,
                8, 0, -1, -1, -1);
        }
    }
    ReadyNISList(keNISList_AuxTransition);
    PlayNISList(keNISList_AuxTransition, false, true);
    cAudioInterface_bxAudio()->HandleMusicEvent(20, 1);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_EndTransportSequence);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Skips the rest of the transport sequence playing in NIS list keNISList_AuxTransition.
 *
 * The number of scripts skipped depends on the category of the list's first entry: 3 for the heli or gondola leave, 2
 * for the in-transit start, 1 for the in-transit loop, none otherwise.
 *
 * @return true when scripts were skipped
 */
bool cSSXScriptEngine::EndTransportSequence()
{
    int skipMode = 0;
    switch (GetNISListScriptCategory(keNISList_AuxTransition, 0)) {
    case keSSXScriptCategory_wctransporthelileave: case keSSXScriptCategory_wctransportgondolaleave:
        skipMode = 3;
        break;
    case keSSXScriptCategory_wctransportheliintransitstart: case keSSXScriptCategory_wctransportgondolaintransitstart:
        skipMode = 2;
        break;
    case keSSXScriptCategory_wctransportheliintransitloop: case keSSXScriptCategory_wctransportgondolaintransitloop:
        skipMode = 1;
        break;
    case keSSXScriptCategory_wctransportheliintransitloopmp: case keSSXScriptCategory_wctransporthelibcarrive:
    case keSSXScriptCategory_wctransporthelibcunload:
        break;
    }
    SkipNISListScripts(keNISList_AuxTransition, skipMode, true);
    return skipMode != 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_IsInTransportSequence);
#ifdef SKIP_ASM
// PORT: the unit defines cSSXScriptEngine_GetNISListScriptCategory as void, but it returns tNISList_GetScriptCategory's
// int result (a tail call); bind an int-returning form to the symbol.

/**
 * Tells whether NIS list keNISList_AuxTransition is playing one of the transport sequence's first three scripts.
 *
 * @return true when that list is playing and its first entry is a heli or gondola leave, in-transit start or
 *         in-transit loop
 */
bool cSSXScriptEngine::IsInTransportSequence()
{
    if (mPlayingNISList != keNISList_AuxTransition) {
        return false;
    }
    int category = GetNISListScriptCategory(keNISList_AuxTransition, 0);
    bool inTransport = false;
    if (category == keSSXScriptCategory_wctransportgondolaleave || category == keSSXScriptCategory_wctransporthelileave
        || category == keSSXScriptCategory_wctransportgondolaintransitstart
        || category == keSSXScriptCategory_wctransportheliintransitstart
        || category == keSSXScriptCategory_wctransportgondolaintransitloop
        || category == keSSXScriptCategory_wctransportheliintransitloop) {
        inTransport = true;
    }
    return inTransport;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_AppendStartSequence);
#ifdef SKIP_ASM
/**
 * Queues the race-start cut-scenes for a start situation in NIS list keNISList_Main.
 *
 * keNISStartSituation_InitEvent adds the intro scripts listed for the game path (or the online list); RestartEvent and
 * NextHeat add keSSXScriptCategory_wcracestartframe; LastHeat adds keSSXScriptCategory_wcracestartgate and then the
 * frame.
 *
 * @param state  start situation (On Tour eNISStartSituation)
 */
void cSSXScriptEngine::AppendStartSequence(int state)
{
    switch (state) {
    case keNISStartSituation_InitEvent: {
        cBE::getBE()->getInterface(0);
        int* tbl = kpFlyInScriptSequenceTable[cBENewRaceInterface_newRace.cGamePath];
        SSXApp->BE->getInterface(7);
        if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0) {
            tbl = kTrackStartSequenceMPNet;
        }
        PC_HOOK(start_sequence, &tbl); // PC: online, a trick course opens as the career's (pc/net/intro.cpp)
        if (tbl != 0 && tbl[0] >= 0) {
            do {
                ScriptEngine->AddToNISListByScriptCategory(keNISList_Main, tbl[0], tbl[1], 0, -1, -1, -1);
                tbl += 2;
            } while (tbl[0] >= 0);
        }
        break;
    }
    case keNISStartSituation_RestartEvent:
    case keNISStartSituation_NextHeat:
        ScriptEngine->AddToNISListByScriptCategory(keNISList_Main, keSSXScriptCategory_wcracestartframe, 0, 0, -1, -1,
            -1);
        break;
    case keNISStartSituation_LastHeat:
        ScriptEngine->AddToNISListByScriptCategory(keNISList_Main, keSSXScriptCategory_wcracestartgate, 3, 0, -1, -1,
            -1);
        ScriptEngine->AddToNISListByScriptCategory(keNISList_Main, keSSXScriptCategory_wcracestartframe, 0, 0, -1, -1,
            -1);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_AppendEndEventSequence);
#ifdef SKIP_ASM
struct sScTbl_AC60 {
    int v[4];
};


extern sScTbl_AC60 D_00481E90;

/**
 * Queues the end-of-event cut-scenes in NIS list 0 when an event finishes.
 *
 * In the career path, a human in the top three queues a podium script cast with the top three riders
 * (category
 * by the best place; some cheat characters get category 10). Then, for race modes below 4, it probably queues
 * an
 * unlock scene (categories 24 and 25) depending on cBENewPlayerInterface_isRivalChallengePlayed() and
 * cBENewPlayerInterface_isRivalEventLocked(). Mode 4 and unfinished events queue nothing.
 */
void cSSXScriptEngine::AppendEndEventSequence()
{
    if (PC_HOOK_HANDLED(net_podium, this)) // PC: online, the podium from the race's standings (pc/net/podium.cpp)
        return;
    void* econ = cBE::getBE()->getInterface(0);
    cBERaceDB* beRaceDB = &(*(&cBENewRaceInterface_newRace));
    int mode = beRaceDB->cGameMode;
    if (mode == kGAMEMODE_FREERIDE) {
        return;
    }
    if (SSXApp->GameModeMan->bIsLastHeat == 0) {
        return;
    }
    cGame* x = SSXApp->Game;
    if ((int)x->ViewMan->m_uiNumView != 1) {
        return;
    }
    int found = 0;
    cAI* ai = x->AI;
    if (beRaceDB->cGamePath == 0) {
        for (int i = 0; i < ai->NumberOfPlayersAllocated; i++) {
            if (cGameModeMan::iRanking[ai->Players[i]->getAIIndex()] < 3) {
                found = 1;
                goto done;
            }
        }
    }
done:
    if (found) {
        int ids[3];
        int best = 3;
        for (int j = 0; j < 3; j++) {
            int aiIndex = cGameModeMan::iCharRank[j];
            ids[j] = aiIndex;
            if (aiIndex >= ai->NumberOfRidersAllocated) {
                ids[j] = -1;
            } else if (ai->Riders[aiIndex]->isHuman()) {
                best = j;
            }
        }
        sScTbl_AC60 tbl = D_00481E90;
        int k = tbl.v[best];
        if (best == 0) {
            k = keSSXScriptCategory_wcraceendpodiumchampion;
            int cheatCharID = cBELibrary::getCheatCharacterID(ai->Riders[ids[0]]->getAIIndex());
            if ((unsigned)(cheatCharID - 10) < 11 || cheatCharID == 0x1C) {
                k = keSSXScriptCategory_wcraceendpodiumchampioncheat;
            }
        }
        ScriptEngine->AddToNISListByScriptCategory(keNISList_Main, k, 1, 0, ids[0], ids[1], ids[2]);
    }
    if (cBENewRaceInterface_newRace.cGamePath != 0) {
        return;
    }
    if ((unsigned)mode >= 4) {
        return;
    }
    cBENewPlayerInterface* players = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    tBELocationDB blk = *cBENewRaceInterface_getLocation(econ);
    int first = mode == 0;
    int idx = players->getHumanRider(false);
    int result = players->isRivalChallengePlayed(idx, blk.segmentID, first);
    if ((unsigned)(cBELibrary::getCheatCharacterID(idx) - 10) < 11) {
        return;
    }
    int rc = players->getRiderCharID(idx);
    if (players->isRivalEventLocked(idx, rc, blk.segmentID, first)) {
        return;
    }
    if (result != 0) {
        return;
    }
    int aiIndex = -1;
    if (ai->NumberOfComputersAllocated > 0) {
        aiIndex = ai->Computers[0]->getAIIndex();
    } else if (ai->NumberOfActorsAllocated > 0) {
        aiIndex = ai->Actors[0]->getAIIndex();
    }
    ScriptEngine->AddToNISListByScriptCategory(keNISList_Main, 0x18, 1, 0, aiIndex, -1, -1);
    ScriptEngine->AddToNISListByScriptCategory(keNISList_Main, 25, 3, 0, aiIndex, -1, -1);
    players->setRivalChallengePlayed(idx, blk.segmentID, first, true);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_GetScriptFromCategory);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label as the tagged operator new[].
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");





/**
 * Picks a random script from a category among the least-played ones whose cast requirements are met.
 *
 * A script qualifies when each of its 21 requirement masks matches the current cast flags; among those only
 * the
 * ones with the lowest master-table play count are kept. Uses a temporary 100-entry list ("ScriptChoice").
 *
 * @param cat  script category
 * @param mainCharAIIndex  AI index of the main character, or -1
 * @param supportChar0AIIndex  AI index of the first supporting character, or -1
 * @param supportChar1AIIndex  AI index of the second supporting character, or -1
 * @return the chosen script's filter record (its first word is the script index), or 0
 */
int* cSSXScriptEngine::GetScriptFromCategory(eSSXScriptCategory cat, int mainCharAIIndex, int supportChar0AIIndex,
                                             int supportChar1AIIndex)
{
    cSSXScriptEngine* self = this;
    if (self->mpFilterTableHeader == 0 || (self->mpCategoryFilterTable)[cat].numScripts == 0)
        return 0;
    int flags[21];
    self->BuildCharacterBitRoleArray(flags, mainCharAIIndex, supportChar0AIIndex, supportChar1AIIndex);
    int best = 0xFFFF;
    int n = 0;
    tSSXHiveScriptFilter** list = new ("ScriptChoice", 0x100, 0) tSSXHiveScriptFilter*[100];
    int count = (self->mpCategoryFilterTable)[cat].numScripts;
    tSSXHiveScriptFilter* scripts = (self->mpCategoryFilterTable)[cat].scriptFilterPtr.pScriptFilter;
    for (int i = 0; i < count; i++)
    {
        tSSXHiveScriptFilter* script = &scripts[i];
        int pri = (self->mpMasterTable)[script->scriptIndex].numTimesPlayed;
        if (pri <= best)
        {
            int fail = 0;
            for (int j = 0; j < 21; j++)
            {
                if (script->charFilters[j] != 0 && (flags[j] & script->charFilters[j]) == 0)
                {
                    fail = 1;
                    break;
                }
            }
            if (!fail)
            {
                if (pri < best)
                {
                    best = pri;
                    n = 0;
                }
                list[n++] = script;
            }
        }
    }
    PC_HOOK(script_cast, 1); // PC: online, the cast draws from the race's own stream (pc/net/race.cpp)
    tSSXHiveScriptFilter* chosen = n ? list[BXrand() % n] : 0;
    PC_HOOK(script_cast, 0);
    if (list)
        cMemMan_free(list);
    return (int*)chosen;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_SyncLoadScriptBank);
#ifdef SKIP_ASM
extern "C" int* FILE_loadz(const char* name, int flags);
extern "C" int FILE_loadatz(const char* name, int* buf, int a2);


/**
 * Loads a script bank file now and attaches its contents, unless the bank is already loaded.
 *
 * With @p buf the file is read into that buffer, otherwise it is loaded with FILE_loadz() and owned by the
 * bank.
 * mCurrAttachingBankNum is set to @p i during the attach so OnAttachData() can tag the data.
 *
 * @param i  bank number
 * @param name  file name
 * @param flags  memory flags for FILE_loadz()
 * @param key  data identifier stored in the bank
 * @param buf  caller buffer to load into, or 0
 */
void cSSXScriptEngine::SyncLoadScriptBank(int i, const char* name, int flags, int key, int* buf)
{
    tSSXScriptBankInfo* bankInfo = (&mScriptDataBanks[i]);
    if (bankInfo->dataBankHandle != 0) {
        return;
    }
    bankInfo->dataIdentifier = key;
    int size = 0;
    int* data;
    if (buf != 0) {
        data = 0;
        if (FILE_loadatz(name, buf, 0) != 0) {
            data = buf;
        }
    } else {
        data = FILE_loadz(name, flags);
        if (data == 0) {
            tSSXScriptBankInfo_Clear(bankInfo);
            return;
        }
        size = BXFILE_size(name);
    }
    if (data == 0) {
        tSSXScriptBankInfo_Clear(bankInfo);
        return;
    }
    mCurrAttachingBankNum = i;
    bankInfo->dataBankHandle = AttachData(name, data, size);
    mCurrAttachingBankNum = 10;
    bankInfo->dynamicMem = 1;
    if (buf != 0) {
        bankInfo->dynamicMem = 0;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_AsyncLoadScriptBank);
#ifdef SKIP_ASM
extern "C" void* ASYNCFILE_loadat(const char* name, int a, int b);
extern "C" void* ASYNCFILE_load(const char* name, int flags, int b);

/**
 * Starts an asynchronous load of a script bank file; the bank is cleared if the file cannot be opened.
 *
 * @param i  bank number
 * @param name  file name
 * @param flags  memory flags used when the engine allocates the buffer
 * @param key  data identifier stored in the bank
 * @param pMem  caller buffer to load into, or 0 to allocate
 * @param memSize  size of the buffer
 */
void cSSXScriptEngine::AsyncLoadScriptBank(int i, const char* name, int flags, int key, int pMem, int memSize)
{
    tSSXScriptBankInfo* slot = &mScriptDataBanks[i];
    slot->dataIdentifier = key;
    if (pMem != 0) {
        slot->asyncHandle = ASYNCFILE_loadat(name, pMem, memSize);
        slot->dynamicMem = 0;
    } else {
        slot->asyncHandle = ASYNCFILE_load(name, flags, memSize);
        slot->dynamicMem = 1;
    }
    if (slot->asyncHandle != 0) {
        mNumAsyncs += 1;
    }
    if (slot->asyncHandle == 0) {
        tSSXScriptBankInfo_Clear(slot);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_PurgeScriptBank);
#ifdef SKIP_ASM
/**
 * Empties a script bank: detaches its data (freeing it if the engine owns it) or cancels its pending load.
 *
 * @param i  bank number
 */
void cSSXScriptEngine::PurgeScriptBank(int i)
{
    tSSXScriptBankInfo* slot = &mScriptDataBanks[i];
    tDataInstanceInfo* handle = slot->dataBankHandle;
    if (handle != 0) {
        void* bankData = DetachData(handle);
        if (slot->dynamicMem != 0 && bankData != 0) {
            cMemMan_free(bankData);
        }
    } else if (slot->asyncHandle != 0) {
        ASYNCFILE_cancel_2(slot->asyncHandle);
        ASYNCFILE_release_2(slot->asyncHandle, 0, 0);
        mNumAsyncs -= 1;
    }
    tSSXScriptBankInfo_Clear(slot);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_CancelAsyncLoadScriptBank);
#ifdef SKIP_ASM
/**
 * Cancels a bank's pending asynchronous load and clears the bank; does nothing if no load is pending.
 *
 * @param i  bank number
 * @param dataIdentifier  unused
 */
void cSSXScriptEngine::CancelAsyncLoadScriptBank(int i, int dataIdentifier)
{
    tSSXScriptBankInfo* slot = &mScriptDataBanks[i];
    if (slot->asyncHandle != 0) {
        ASYNCFILE_cancel_2(slot->asyncHandle);
        ASYNCFILE_release_2(slot->asyncHandle, 0, 0);
        mNumAsyncs -= 1;
        tSSXScriptBankInfo_Clear(slot);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_GetNextAvailableAsyncBankID);
#ifdef SKIP_ASM
static inline int isSlotFree(tSSXScriptBankInfo* ssxScriptBankInfo)
{
    if (ssxScriptBankInfo->asyncHandle == 0) {
        if (ssxScriptBankInfo->dataBankHandle == 0) return 1;
    }
    return 0;
}

/**
 * Finds a free script bank for an asynchronous load; banks 0 and 1 are never handed out.
 *
 * @return the first free bank number from 2 to 9, or -1 when all are in use
 */
int cSSXScriptEngine::GetNextAvailableAsyncBankID()
{
    for (int i = 2; i < 10; i++) {
        if (isSlotFree(&((&mScriptDataBanks[0]))[i])) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_GetBankNumberByDataIdentifier);
#ifdef SKIP_ASM
// Whether a bank slot is empty: no async load (asyncHandle, the word after dataIdentifier) and no attached data
// (dataBankHandle, the word before it).
static inline int bankIsEmpty(int* dataIdentifier)
{
    return dataIdentifier[1] == 0 && dataIdentifier[-1] == 0;
}

/**
 * Finds the in-use script data bank that holds a given data identifier.
 *
 * Scans mScriptDataBanks from @p start to bank 9. A bank counts as in use when it has a data bank handle or a
 * pending async load.
 *
 * @param key    data identifier to look for
 * @param start  first bank number to check
 * @return the bank number, or -1 if no bank in use holds @p key
 */
// Finds the next used entry (from `start`) whose key matches; returns its index or -1.
int cSSXScriptEngine::GetBankNumberByDataIdentifier(int key, int start)
{
    for (int i = start; i < 10; i++) {
        int* k = &mScriptDataBanks[0].dataIdentifier + i * 4;  // bank i's (4 words per bank)
        if (!bankIsEmpty(k) && *k == key) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_ProcessAsyncLoadScriptBankComplete);
#ifdef SKIP_ASM
// PORT: the unit declares ASYNCFILE_release(void*, int, int); this caller passes
// out-pointers, so bind a pointer-typed alias by asm label.
extern "C" int ASYNCFILE_release_out(void* file, int** data, int* size) __asm__("ASYNCFILE_release");

/**
 * Attaches the data of a finished bank load, under the name "async<data identifier>".
 *
 * The bank whose async handle matches @p file is used; a load that returned no data clears the bank.
 *
 * @param file  the finished async file
 */
void cSSXScriptEngine::ProcessAsyncLoadScriptBankComplete(void* file)
{
    char buf[128];
    struct {
        int* data;
        int size;
    } loaded;
    for (int i = 0; i < 10; i++) {
        tSSXScriptBankInfo* ssxScriptBankInfo = &((&mScriptDataBanks[0]))[i];
        if (ssxScriptBankInfo->asyncHandle == file) {
            ASYNCFILE_release_out(file, &loaded.data, &loaded.size);
            mNumAsyncs -= 1;
            if (loaded.size == 0) {
                tSSXScriptBankInfo_Clear(ssxScriptBankInfo);
                return;
            }
            sprintf(buf, "async%08d", ssxScriptBankInfo->dataIdentifier);
            ssxScriptBankInfo->asyncHandle = 0;
            mCurrAttachingBankNum = i;
            ssxScriptBankInfo->dataBankHandle = AttachData(buf, loaded.data, loaded.size);
            mCurrAttachingBankNum = 10;
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_ProcessAsyncLoadTrackTableComplete);
#ifdef SKIP_ASM
/**
 * Takes the loaded track filter table and turns its category offsets into pointers.
 *
 * @param file  the finished async file
 */
void cSSXScriptEngine::ProcessAsyncLoadTrackTableComplete(void* file)
{
    struct {
        int* data;
        int size;
    } loaded;
    mFilterTableAsyncHandle = 0;
    ASYNCFILE_release_out(file, &loaded.data, &loaded.size);
    mNumAsyncs -= 1;
    if (loaded.size != 0) {
        tSSXHiveScriptFilterTableHeader* header = (tSSXHiveScriptFilterTableHeader*)loaded.data;
        mpFilterTableHeader = header;
        mpCategoryFilterTable = &header->scriptFilterCategoryStart;
        for (int i = 0; i < mpFilterTableHeader->numScriptCategories; i++) {
            if (mpCategoryFilterTable[i].numScripts != 0) {
                // the file stores offsets from its start: relocate them into pointers in place
                mpCategoryFilterTable[i].scriptFilterPtr.scriptFilterOffset =
                    (int)loaded.data + mpCategoryFilterTable[i].scriptFilterPtr.scriptFilterOffset;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_FillOrientationFromStartPointInfo);
#ifdef SKIP_ASM
extern "C" void* cPathSys_getStartpoint(void*, int, int);

// A t4Vector built from its four components (t4Vector itself has no constructor; On Tour's has this one).
struct t4VectorXYZW : t4Vector {
    t4VectorXYZW(float x_, float y_, float z_, float w_) { x = x_; y = y_; z = z_; w = w_; }
};

static inline float Length_27B750(const t2Vector& v)
{
    return SqrtF(v.x * v.x + v.y * v.y);
}

static inline float Atan2_27B750(float y, float x)
{
    if (x == 0.0f)
    {
        if (y == 0.0f)
            return y;
        if (y >= 0.0f)
            return 1.5707964f;
        return -1.5707964f;
    }
    float a = func_0031C228(y / x);
    if (x < 0.0f)
    {
        if (y > 0.0f)
            a += 3.1415927f;
        else
            a -= 3.1415927f;
    }
    return a;
}

/**
 * Gives the base position and rotation of a rider's start point.
 *
 * The start point comes from the path system (cPathSys_getStartpoint) for the rider's start index; yaw and pitch come
 * from its direction, and roll is 0.
 *
 * @param obj  the rider
 * @param pos  receives the start position
 * @param roll  receives 0 (On Tour baseRotX)
 * @param pitch  receives the pitch of the start direction
 * @param yaw  receives the heading of the start direction
 */
void cSSXScriptEngine::FillOrientationFromStartPointInfo(cRider* obj, t4Vector* pos, int* roll, float* pitch,
                                                         float* yaw)
{
    tPathStartpoint* startPoint = (tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, obj->getAIIndex());
    *pos = t4VectorXYZW(startPoint->Pos.x, startPoint->Pos.y, startPoint->Pos.z, 1.0f);
    *yaw = Atan2_27B750(startPoint->Dir.y, startPoint->Dir.x);
    float z = startPoint->Dir.z;
    t2Vector horiz;
    horiz.x = startPoint->Dir.x;
    horiz.y = startPoint->Dir.y;
    *pitch = Atan2_27B750(z, Length_27B750(horiz));
    *roll = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_FillOrientationFromRiderOrientationInfo);
#ifdef SKIP_ASM
static inline float Length_27B948(const t2Vector& v)
{
    return SqrtF(v.x * v.x + v.y * v.y);
}

static inline float Atan2_27B948(float y, float x)
{
    if (x == 0.0f)
    {
        if (y == 0.0f)
            return y;
        if (y >= 0.0f)
            return 1.5707964f;
        return -1.5707964f;
    }
    float a = func_0031C228(y / x);
    if (x < 0.0f)
    {
        if (y > 0.0f)
            a += 3.1415927f;
        else
            a -= 3.1415927f;
    }
    return a;
}

/**
 * Gives the base position and rotation of a rider: its position and the heading and pitch of its direction.
 *
 * @param obj  the rider
 * @param pos  receives the rider's position
 * @param roll  receives 0 (On Tour baseRotX)
 * @param pitch  receives the pitch of the rider's direction (mMatrix.row[1])
 * @param yaw  receives the heading of the rider's direction
 */
void cSSXScriptEngine::FillOrientationFromRiderOrientationInfo(cRider* obj, t4Vector* pos, int* roll, float* pitch,
                                                               float* yaw)
{
    *pos = *obj->getPosition();
    t4Vector dir = *(&obj->mMatrix.row[1]);
    *yaw = Atan2_27B948(dir.y, dir.x);
    t2Vector horiz(dir.x, dir.y);
    *pitch = Atan2_27B948(dir.z, Length_27B948(horiz));
    *roll = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_FillOrientationFromObjectOrientationInfo);
#ifdef SKIP_ASM
struct sVec_27BB08 {
    float x, y, z, w;
    sVec_27BB08() {}
    sVec_27BB08(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {}
} __attribute__((aligned(16)));

struct sMat_27BB08 {
    float m[16];
    sMat_27BB08& operator=(const sMat_27BB08& o)
    {
        Mat4CopyVolatile(this, &o);
        return *this;
    }
} __attribute__((aligned(16)));

// PORT: PS2-only VU0 inline asm (4x4 matrix * vector); the PC port needs a C fallback.
static inline sVec_27BB08 MulMat_27BB08(const sMat_27BB08* m, const sVec_27BB08& v)
{
#if EE_INLINE_ASM
    sVec_27BB08 r;
    __asm__(
        "lqc2      $vf8, %2\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, %0\n"
        : "=m"(r)
        : "r"(m), "m"(v)
        : "memory");
    return r;
#else
    sVec_27BB08 r;
    r.x = m->m[0] * v.x + m->m[4] * v.y + m->m[8] * v.z + m->m[12] * v.w;
    r.y = m->m[1] * v.x + m->m[5] * v.y + m->m[9] * v.z + m->m[13] * v.w;
    r.z = m->m[2] * v.x + m->m[6] * v.y + m->m[10] * v.z + m->m[14] * v.w;
    r.w = m->m[3] * v.x + m->m[7] * v.y + m->m[11] * v.z + m->m[15] * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (in-place a += b).
static inline void AddEq_27BB08(sVec_27BB08& a, const sVec_27BB08& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "+m"(a)
        : "m"(b)
        : "memory");
#else
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    a.w += b.w;
#endif /* EE_INLINE_ASM */
}

static inline float Atan2_27BB08(float y, float x)
{
    if (x == 0.0f) {
        if (y == 0.0f)
            return y;
        if (y >= 0.0f)
            return 1.5707964f;
        return -1.5707964f;
    }
    float r = func_0031C228(y / x);
    if (x < 0.0f) {
        if (y > 0.0f)
            r += 3.1415927f;
        else
            r -= 3.1415927f;
    }
    return r;
}

static inline char* IdxToPtr_27BB08(unsigned int i)
{
    return (char*)(i << 2);
}

static inline char* RefToPtr_27BB08(WC_TAG_ARG v)
{
    unsigned int i = WC_TAG_LOC(v);
    if (i == 0)
        return 0;
    return IdxToPtr_27BB08(i);
}

static inline char* Bone_27BB08(char* model, unsigned int code)
{
    if (model == 0)
        return 0;
    return RefToPtr_27BB08(((unsigned int*)*(char**)(model + 0x1C))[code >> 8]);
}

/**
 * Gives the base position and rotation of a world object named in a section's anchor table.
 *
 * Section kAnchorSection_CurrentLocation means the current location's section. Leaves the outputs alone when the
 * section has no anchor table
 * or the entry is -1. An optional offset is rotated by the object's matrix and added to the position.
 *
 * @param slot  object type, the index into the anchor table
 * @param pos  receives the object's position
 * @param flag  receives 0 (On Tour baseRotX)
 * @param pitch  receives the object's pitch
 * @param yaw  receives the object's heading
 * @param cat  section ID, or kAnchorSection_CurrentLocation (On Tour overrideSectionID)
 * @param off  offset in the object's frame, or 0
 */
extern "C" void cSSXScriptEngine_FillOrientationFromObjectOrientationInfo(cSSXScriptEngine* self, int slot, sVec_27BB08* pos, int* flag, float* pitch, float* yaw, int cat,
                              const sVec_27BB08* off)
{
    if (cat == cSSXScriptEngine::kAnchorSection_CurrentLocation) {
        int k = cBENewRaceInterface_getLocation(cBE::getBE()->getInterface(0))->locationID;
        cat = cSSXScriptEngine::locationSectionTable[k];
        PC_HOOK(track_anchor, k, &cat); // PC: an imported track's anchor section (pc/tracks/location.cpp)
        PC_HOOK(net_podium_anchor, &cat); // PC: a Marathon run's podium on its finish course (pc/net/podium.cpp)
    }
    int* tbl = (int*)self->mpAnchorTableDB[cat];
    if (tbl == 0)
        return;
    unsigned int code = tbl[slot];
    if (~code == 0)
        return;
    char* model = ((char**)(char*)cWorld_m_pTheWorld->m_pWorldCache->m_pSectionCacheTable)[code & 0xFF];
    tInstanceRecord* bone = (tInstanceRecord*)Bone_27BB08(model, code);
    *pos = sVec_27BB08(bone->m_fmTransform.m[3][0], bone->m_fmTransform.m[3][1], bone->m_fmTransform.m[3][2], 1.0f);
    *yaw = Atan2_27BB08(bone->m_fmTransform.m[0][1], bone->m_fmTransform.m[0][0]);
    *pitch = func_0031C128(bone->m_fmTransform.m[0][2]);
    *flag = 0;
    if (off) {
        sMat_27BB08 rot;
        rot = *(sMat_27BB08*)&bone->m_fmTransform;
        sVec_27BB08 rotatedOff = *off;
        rotatedOff.w = 0.0f;
        rotatedOff = MulMat_27BB08(&rot, rotatedOff);
        AddEq_27BB08(*pos, rotatedOff);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_AllocScriptSetupInfo__FPv);
#ifdef SKIP_ASM
/**
 * Takes a script setup info record off the free list mpSetupInfoUnused (+0x548; next link at +0x10) and returns it with
 * its link cleared.
 *
 * Quirk: the list is not checked for being empty.
 *
 * @return the record
 */
void* cSSXScriptEngine::AllocScriptSetupInfo()
{
    tSSXScriptSetupInfoLinked* head = mpSetupInfoUnused;
    mpSetupInfoUnused = (tSSXScriptSetupInfoLinked*)(head->pNext);
    head->pNext = 0;
    return ((void*)head);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_ReleaseScriptSetupInfo__FPvT0);
#ifdef SKIP_ASM
/**
 * Puts a script setup info record back on the free list mpSetupInfoUnused (+0x548), setting its first four words to -1.
 *
 * @param vsetupInfo  the record
 */
void cSSXScriptEngine::ReleaseScriptSetupInfo(void* vsetupInfo)
{
    tSSXScriptSetupInfoLinked* setupInfo = (tSSXScriptSetupInfoLinked*)vsetupInfo;
    setupInfo->pNext = (tSSXScriptSetupInfoLinked*)((void*)mpSetupInfoUnused);
    *(int*)setupInfo = -1;
    setupInfo->supportChar0AIIndex = -1;
    setupInfo->supportChar1AIIndex = -1;
    setupInfo->viewIndex = -1;
    mpSetupInfoUnused = (tSSXScriptSetupInfoLinked*)setupInfo;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_BuildCharacterBitRoleArray);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// The rider a player or computer drives: its cRider virtual base (a reference conversion, so no null test).
static inline cRider* handlerRider(cRiderHandler& handler)
{
    return &static_cast<cRider&>(handler);
}

// PORT: callers pass only (self, flags); the three player slots arrive in a2..a4.

/**
 * Fills @p flags[0..20] with the character bit of the rider in each script role slot, 0 for an empty slot.
 *
 * Riders come from the game's AI rider set (SSXApp->Game->AI); a rider's bit is
 * kCharacterMappingTable[cRider_getIdentity(rider)]. Slots 0-2 take the riders at @p mainCharAIIndex, @p
 * supportChar0AIIndex and @p supportChar1AIIndex of Riders (skipped when negative); slots 3-4 the first two Players
 * (NumberOfPlayersAllocated); 5-9 the Computers (NumberOfComputersAllocated); 10-14 the Actors
 * (NumberOfActorsAllocated); 15-20 Riders in order (NumberOfRidersAllocated). Players, computers and actors are rider
 * handlers: their rider is the cRider virtual base.
 *
 * @param flags  receives 21 character bits
 * @param mainCharAIIndex  the main character's AI index
 * @param supportChar0AIIndex  the first supporting character's AI index
 * @param supportChar1AIIndex  the second supporting character's AI index
 */
// Fills the 21 per-slot team flags of the script engine from the current rider set.
void cSSXScriptEngine::BuildCharacterBitRoleArray(int* flags, int mainCharAIIndex, int supportChar0AIIndex,
                                                  int supportChar1AIIndex)
{
    cAI* ai = SSXApp->Game->AI;
    int numPlayers = ai->NumberOfPlayersAllocated;
    int numComputers = ai->NumberOfComputersAllocated;
    int i;
    for (i = 0; i < keSSXSubject_Num; i++) {
        flags[i] = 0;
        switch (i) {
        case keSSXSubject_MainChar:
            if (mainCharAIIndex >= 0)
                flags[i] = kCharacterMappingTable[ai->Riders[mainCharAIIndex]->getIdentity()];
            break;
        case keSSXSubject_SupportChar0:
            if (supportChar0AIIndex >= 0)
                flags[i] = kCharacterMappingTable[ai->Riders[supportChar0AIIndex]->getIdentity()];
            break;
        case keSSXSubject_SupportChar1:
            if (supportChar1AIIndex >= 0)
                flags[i] = kCharacterMappingTable[ai->Riders[supportChar1AIIndex]->getIdentity()];
            break;
        case keSSXSubject_Player0:
        case keSSXSubject_Player1:
            if (i - keSSXSubject_Player0 < numPlayers)
                flags[i] = kCharacterMappingTable[handlerRider(*ai->Players[i - keSSXSubject_Player0])->getIdentity()];
            break;
        case keSSXSubject_Computer0:
        case keSSXSubject_Computer1:
        case keSSXSubject_Computer2:
        case keSSXSubject_Computer3:
        case keSSXSubject_Computer4:
            if (i - keSSXSubject_Computer0 < numComputers)
                flags[i] = kCharacterMappingTable[handlerRider(
                        *ai->Computers[i - keSSXSubject_Computer0])->getIdentity()];
            break;
        case keSSXSubject_Actor0:
        case keSSXSubject_Actor1:
        case keSSXSubject_Actor2:
        case keSSXSubject_Actor3:
        case keSSXSubject_Actor4:
            if (i - keSSXSubject_Actor0 < ai->NumberOfActorsAllocated)
                flags[i] = kCharacterMappingTable[handlerRider(*ai->Actors[i - keSSXSubject_Actor0])->getIdentity()];
            break;
        case keSSXSubject_Rider0:
        case keSSXSubject_Rider1:
        case keSSXSubject_Rider2:
        case keSSXSubject_Rider3:
        case keSSXSubject_Rider4:
        case keSSXSubject_Rider5:
            if (i - keSSXSubject_Rider0 < ai->NumberOfRidersAllocated)
                flags[i] = kCharacterMappingTable[ai->Riders[i - keSSXSubject_Rider0]->getIdentity()];
            break;
        default:
            break;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_IsBankLoading);
#ifdef SKIP_ASM
/**
 * Tells whether a script bank still has a load pending, polling the loads first.
 *
 * @param i  bank number
 * @return true while the bank's async load is pending
 */
bool cSSXScriptEngine::IsBankLoading(int i)
{
    UpdateLoad();
    return mScriptDataBanks[i].asyncHandle != 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", cSSXScriptEngine_ClearNISPlayListState);
#ifdef SKIP_ASM
/**
 * Marks no NIS list as playing, if one was.
 *
 * When mPlayingNISList is not 2 (none): sets it to 2, clears mNumFramesNoSkip, calls cSSXAudio_EndTransportMusic() on the game
 * audio object and cRenderStateMan_setInNIS(0), which clears a render-state pointer and its enabled flag. Does nothing
 * otherwise.
 */
void cSSXScriptEngine::ClearNISPlayListState()
{
    if (mPlayingNISList != keNISList_Num) {
        mPlayingNISList = keNISList_Num;
        mNumFramesNoSkip = 0;
        cAudioInterface_bxAudio()->EndTransportMusic();
        cRenderStateMan::setInNIS(false);
    }
}
#endif
