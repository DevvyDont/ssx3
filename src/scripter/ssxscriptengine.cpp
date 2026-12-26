#include "common.h"
#include "scripter/ssxscriptengine.h"

#include "ai/ai.h"
#include "ai/computer.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "be/be.h"
#include "be/beintnetwork.h"
#include "be/beintnewrace.h"
#include "be/beintplayer.h"
#include "be/belibrary.h"
#include "bx/bx.h"
#include "bx/bxstring.h"
#include "bx/bxutil.h"
#include "bx/mathconst.h"
#include "bx/matrixvu.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/asyncfile.h"
#include "ealib/file.h"
#include "ealib/hlafile.h"
#include "ealib/mem.h"
#include "eefpu.h"
#include "fe/bxloadindicator.h"
#include "input/input.h"
#include "input/inputpad.h"
#include "inseq/scriptplayerentity.h"
#include "inseq/scriptplayermain.h"
#include "intersect/bxnash.h"
#include "libc.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "path/pathsys.h"
#include "pc_hook.h"
#include "render/ps2graphicsman.h"
#include "scripter/scriptdbobject.h"
#include "scripter/scriptobjcamera.h"
#include "scripter/scriptobjtransition.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "visualfx/renderstateman.h"
#include "visualfx/transitionobj.h"
#include "world/instancerecord.h"
#include "world/world.h"

extern const char* kpScriptMasterTableFilename;
extern const char* kpScriptMasterTableDebugFilename;
extern const char* kScriptMainDataBankFilename;
extern int kRoleToFilterEnumMappingTable[];     // an actor's part in a script: an eSSXScriptSubject, or -1 for anybody

//100%
INCLUDE_ASM("scripter/ssxscriptengine", Clear__18tSSXScriptBankInfo);
#ifdef SKIP_ASM
void tSSXScriptBankInfo::Clear()
{
    dataBankHandle = 0;
    dataIdentifier = -1;
    asyncHandle = 0;
    dynamicMem = false;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", __16cSSXScriptEngine);
#ifdef SKIP_ASM
cSSXScriptEngine::cSSXScriptEngine()
    : cDataManager(0, 256), mAnimationBankManager(0, kNumScriptBanks, 240), mSoundBankManager(0, kNumScriptBanks, 17)
{
    mpMasterTableHeader = 0;
    mpMasterTable = 0;
    mpMasterTableDebug = 0;
    mFilterTableAsyncHandle = 0;
    mpFilterTableHeader = 0;
    mpCategoryFilterTable = 0;
    mpSetupInfoHeap = 0;
    mpSetupInfoUnused = 0;
    mpScriptEngine = this;
    mCurrAttachingBankNum = kNumScriptBanks;
    mPlayingNISList = keNISList_Num;
    mpNISLists = 0;
    mNumFramesNoSkip = 0;
    mNumAsyncs = 0;
    mpIdleLists = 0;
    int i;
    for (i = 0; i < kMAX_SECTIONS; i++) mpAnchorTableDB[i] = 0;
    for (i = 0; i < kNumScriptBanks; i++) mScriptDataBanks[i].Clear();
    for (i = 0; i < 2; i++) mObjectCameraManager[i].SetViewIndex(i);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", _$_16cSSXScriptEngine);
#ifdef SKIP_ASM
cSSXScriptEngine::~cSSXScriptEngine()
{
    if (mpMasterTableHeader != 0) DeInitOnce();
    mpScriptEngine = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", InitOnce__16cSSXScriptEngine);
#ifdef SKIP_ASM
// Loads the master table, which is the same for every course.
void cSSXScriptEngine::InitOnce()
{
    mpMasterTableHeader = (tSSXHiveScriptMasterTableHeader*)FILE_loadz(kpScriptMasterTableFilename, 0);
    mpMasterTable = &mpMasterTableHeader->masterTableStart;
    mpMasterTableDebug = (char*)FILE_loadz(kpScriptMasterTableDebugFilename, 0);
    if (mpMasterTableDebug != 0) {
        for (int i = 0; i < mpMasterTableHeader->numScripts; i++) {
            mpMasterTable[i].debugNamePtr.pScriptName =
                mpMasterTableDebug + mpMasterTable[i].debugNamePtr.scriptNameOffset;
        }
    } else {
        for (int i = 0; i < mpMasterTableHeader->numScripts; i++) mpMasterTable[i].debugNamePtr.pScriptName = 0;
    }
    mNumFramesNoSkip = 0;
    mNumAsyncs = 0;
    SetupBXEngine(mpMasterTableHeader->numScripts, 10, 0x4000);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", DeInitOnce__16cSSXScriptEngine);
#ifdef SKIP_ASM
void cSSXScriptEngine::DeInitOnce()
{
    PurgeBXEngine();
    MEM_free(mpMasterTableHeader);
    if (mpMasterTableDebug != 0) MEM_free(mpMasterTableDebug);
    mpMasterTableHeader = 0;
    mpMasterTable = 0;
    mpMasterTableDebug = 0;
    mNumFramesNoSkip = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", Load__16cSSXScriptEngine);
#ifdef SKIP_ASM
void cSSXScriptEngine::Load()
{
    mpSetupInfoHeap = new ("SetupInfoHeap", 0, 0) tSSXScriptSetupInfoLinked[kNumSetupInfos];
    for (int i = 0; i < kNumSetupInfos; i++) {
        mpSetupInfoHeap[i].mainCharAIIndex = -1;
        mpSetupInfoHeap[i].supportChar0AIIndex = -1;
        mpSetupInfoHeap[i].supportChar1AIIndex = -1;
        mpSetupInfoHeap[i].viewIndex = -1;
        mpSetupInfoHeap[i].pNext = &mpSetupInfoHeap[i + 1];
    }
    mpSetupInfoHeap[kNumSetupInfos - 1].pNext = 0;
    mpSetupInfoUnused = mpSetupInfoHeap;
    SyncLoadScriptBank(kScriptBank_Main, kScriptMainDataBankFilename, 0, -1, 0, 0);
    for (int i = 0; i < 2; i++) mObjectCameraManager[i].InitScriptObject();
    mObjectGameState.InitScriptObject();
    mObjectEvent.InitScriptObject();
    int i;
    mpNISLists = new ("NISLists", 0, 0) tNISList[keNISList_Num];
    for (i = 0; i < keNISList_Num; i++) mpNISLists[i].mpNISEngine = this;
    mpIdleLists = new ("IdleLists", 0, 0) tNISList[kNumIdleLists];
    for (i = 0; i < kNumIdleLists; i++) {
        mpIdleLists[i].mpNISEngine = this;
        mpIdleLists[i].mIsCutSceneHandler = false;
        mpIdleLists[i].mViewIndex = i;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", Purge__16cSSXScriptEngine);
#ifdef SKIP_ASM
void cSSXScriptEngine::Purge()
{
    ForceEndScriptsAll();
    ReleaseRequestAll();
    for (int i = 0; i < 2; i++) mObjectCameraManager[i].DeInitScriptObject();
    mObjectGameState.DeInitScriptObject();
    mObjectEvent.DeInitScriptObject();
    PurgeTrack();
    for (int i = 0; i < kNumScriptBanks; i++) PurgeScriptBank(i);
    DetachAll();
    ResetVideoEngine();
    delete[] mpNISLists;
    if (mpSetupInfoHeap != 0) cMemMan_free(mpSetupInfoHeap);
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
INCLUDE_ASM("scripter/ssxscriptengine", Init__16cSSXScriptEngine);
#ifdef SKIP_ASM
void cSSXScriptEngine::Init()
{
    mNumFramesNoSkip = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", DeInit__16cSSXScriptEngine);
#ifdef SKIP_ASM
void cSSXScriptEngine::DeInit()
{
    mNumFramesNoSkip = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", Update__16cSSXScriptEngine);
#ifdef SKIP_ASM
void cSSXScriptEngine::Update()
{
    for (int i = 0; i < keNISList_Num; i++) mpNISLists[i].Update();
    for (int i = 0; i < kNumIdleLists; i++) mpIdleLists[i].Update();
    cBXScriptEngine::Update();
    UpdateVideo();
    for (int i = 0; i < 2; i++) mObjectCameraManager[i].Update();
    mObjectEvent.Update();
    if (mPlayingNISList != keNISList_Num) {
        tNISList* nisList = &mpNISLists[mPlayingNISList];
        if (nisList->IsSkipAllowed()) {
            cAI* ai = SSXApp->Game->AI;
            int numPlayers = ai->NumberOfPlayersAllocated;
            for (int i = 0; i < numPlayers; i++) {
                cInput* input = ai->Players[i]->Input;
                if (input->Pad->NumButtons != 0 && mNumFramesNoSkip == 0 && input->getState(kIS_NISSkip)) {
                    nisList->DoSkip();
                    goto skipped;
                }
            }
        }
    skipped:
        if (nisList->GetState() != keNISListState_Playing) ClearNISPlayListState();
        if (SSXApp->Game->UI->mStateStack.findState(GetHashValue32("hud"))) {
            if (nisList->IsPausedPendingNextScript()) {
                SSXApp->Game->LoadIndicator->Show(1);
            } else {
                SSXApp->Game->LoadIndicator->Hide(1);
            }
        }
    }
    if (mNumFramesNoSkip > 0) mNumFramesNoSkip--;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", UpdateLoad__16cSSXScriptEngine);
#ifdef SKIP_ASM
void cSSXScriptEngine::UpdateLoad()
{
    if (mNumAsyncs == 0) return;
    if (mFilterTableAsyncHandle != 0 && ASYNCFILE_getstatus(mFilterTableAsyncHandle) != kASYNCFILE_Pending) {
        ProcessAsyncLoadTrackTableComplete(mFilterTableAsyncHandle);
    }
    for (int i = 0; i < kNumScriptBanks; i++) {
        int handle = mScriptDataBanks[i].asyncHandle;
        if (handle != 0 && ASYNCFILE_getstatus(handle) != kASYNCFILE_Pending) {
            ProcessAsyncLoadScriptBankComplete(handle);
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", Render__16cSSXScriptEngine);
#ifdef SKIP_ASM
void cSSXScriptEngine::Render()
{
    RenderVideo();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", Restart__16cSSXScriptEngine);
#ifdef SKIP_ASM
void cSSXScriptEngine::Restart()
{
    ResetNISListAll();
    ResetIdleListAll();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", AttachAnchorDataTable__16cSSXScriptEngineiPCc);
#ifdef SKIP_ASM
void cSSXScriptEngine::AttachAnchorDataTable(int worldSectionID, const char* pData)
{
    mpAnchorTableDB[SSXApp->Game->SectionMan->getBESectionIDFromWorldSectionID(worldSectionID)] = (tResourceID*)pData;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", DetachAnchorDataTable__16cSSXScriptEnginei);
#ifdef SKIP_ASM
void cSSXScriptEngine::DetachAnchorDataTable(int worldSectionID)
{
    mpAnchorTableDB[SSXApp->Game->SectionMan->getBESectionIDFromWorldSectionID(worldSectionID)] = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", ForceEndScriptsAll__16cSSXScriptEngine);
#ifdef SKIP_ASM
void cSSXScriptEngine::ForceEndScriptsAll()
{
    ResetNISListAll();
    ResetIdleListAll();
    StopScriptAll();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", ForcePlayUpdate__16cSSXScriptEnginei);
#ifdef SKIP_ASM
bool cSSXScriptEngine::ForcePlayUpdate(int requestHandle)
{
    bool isUpdated = cBXScriptEngine::ForcePlayUpdate(requestHandle);
    if (isUpdated) {
        for (int i = 0; i < 2; i++) {
            if (IsObjInUseByPlayer(mObjectCameraManager[i].GetObjectID(),
                                   GetRequestPlayerByReqHandle(requestHandle)->mID)) {
                mObjectCameraManager[i].Update();
            }
        }
    }
    return isUpdated;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", AsyncLoadTrack__16cSSXScriptEngine);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void cSSXScriptEngine::AsyncLoadTrack()
{
    cBXString name(((cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace))->getLocation()->fileName);
    cBXString path = "data/scripts/scdat.big|data/scripts/scfilter" + name + ".dat";
    mFilterTableAsyncHandle = ASYNCFILE_load(path.Str, 0);
    if (mFilterTableAsyncHandle != 0) mNumAsyncs++;
    path = "data/scripts/scdat.big|data/scripts/scdat_" + name + ".big";
    AsyncLoadScriptBank(kScriptBank_Track, path.Str, 0, -1, 0, 0);
    PC_HOOK(net_podium_load, this); // PC: online, a Marathon run's finish course's scripts too (pc/net/podium.cpp)
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", PurgeTrack__16cSSXScriptEngine);
#ifdef SKIP_ASM
void cSSXScriptEngine::PurgeTrack()
{
    if (mFilterTableAsyncHandle != 0) {
        ASYNCFILE_cancel(mFilterTableAsyncHandle);
        ASYNCFILE_release(mFilterTableAsyncHandle, 0, 0);
        mNumAsyncs--;
    }
    PurgeScriptBank(kScriptBank_Track);
    if (mpFilterTableHeader != 0) MEM_free(mpFilterTableHeader);
    mFilterTableAsyncHandle = 0;
    mpFilterTableHeader = 0;
    mpCategoryFilterTable = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", IsLoadTrackComplete__16cSSXScriptEngine);
#ifdef SKIP_ASM
bool cSSXScriptEngine::IsLoadTrackComplete()
{
    UpdateLoad();
    return mFilterTableAsyncHandle == 0 && !IsBankLoading(kScriptBank_Track);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", IsPauseMenuAllowed__16cSSXScriptEngine);
#ifdef SKIP_ASM
bool cSSXScriptEngine::IsPauseMenuAllowed()
{
    if (mPlayingNISList == keNISList_Num) return true;
    return mpNISLists[mPlayingNISList].IsPauseMenuAllowed();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", DisallowNISListSkip__16cSSXScriptEnginei);
#ifdef SKIP_ASM
void cSSXScriptEngine::DisallowNISListSkip(int numFrames)
{
    mNumFramesNoSkip = numFrames;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", SetNISListViewIndex__16cSSXScriptEnginei);
#ifdef SKIP_ASM
void cSSXScriptEngine::SetNISListViewIndex(int viewIndex)
{
    for (int i = 0; i < keNISList_Num; i++) mpNISLists[i].mViewIndex = viewIndex;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", AddToNISListByVideoCategory__16cSSXScriptEngine8eNISList17eNISVideoCategoryi);
#ifdef SKIP_ASM
void cSSXScriptEngine::AddToNISListByVideoCategory(eNISList nisList, eNISVideoCategory category, int scriptControlBits)
{
    mpNISLists[nisList].AddByVideoCategory(category, scriptControlBits);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", AddToNISListByScriptCategory__16cSSXScriptEngine8eNISList18eSSXScriptCategoryibiii);
#ifdef SKIP_ASM
void cSSXScriptEngine::AddToNISListByScriptCategory(eNISList nisList, eSSXScriptCategory scriptCategory,
                                                    int scriptControlBits, bool selectScriptNow, int mainCharAIIndex,
                                                    int supportChar0AIIndex, int supportChar1AIIndex)
{
    mpNISLists[nisList].AddByScriptCategory(scriptCategory, scriptControlBits, selectScriptNow, mainCharAIIndex,
                                            supportChar0AIIndex, supportChar1AIIndex);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", AddToNISListByScriptIndex__16cSSXScriptEngine8eNISListiiiii);
#ifdef SKIP_ASM
void cSSXScriptEngine::AddToNISListByScriptIndex(eNISList nisList, int scriptIndex, int scriptControlBits,
                                                 int mainCharAIIndex, int supportChar0AIIndex, int supportChar1AIIndex)
{
    mpNISLists[nisList].AddByScriptIndex(scriptIndex, scriptControlBits, mainCharAIIndex, supportChar0AIIndex,
                                         supportChar1AIIndex);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", AddToNISListByScriptHashID__16cSSXScriptEngine8eNISListUiiiii);
#ifdef SKIP_ASM
void cSSXScriptEngine::AddToNISListByScriptHashID(eNISList nisList, unsigned int scriptHashID, int scriptControlBits,
                                                  int mainCharAIIndex, int supportChar0AIIndex,
                                                  int supportChar1AIIndex)
{
    for (int i = 0; i < mpMasterTableHeader->numScripts; i++) {
        if (mpMasterTable[i].hashID == scriptHashID) {
            AddToNISListByScriptIndex(nisList, i, scriptControlBits, mainCharAIIndex, supportChar0AIIndex,
                                      supportChar1AIIndex);
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", ReadyNISList__16cSSXScriptEngine8eNISList);
#ifdef SKIP_ASM
eNISListState cSSXScriptEngine::ReadyNISList(eNISList nisList)
{
    return mpNISLists[nisList].ReadyList(tNISList::kePlayOnReady_No);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", PlayNISList__16cSSXScriptEngine8eNISListbT2);
#ifdef SKIP_ASM
eNISListState cSSXScriptEngine::PlayNISList(eNISList nisList, bool startWithTransitionIn, bool forceUpdate)
{
    mPlayingNISList = nisList;
    cRenderStateMan::setInNIS(true);
    eNISListState state = mpNISLists[nisList].Play(startWithTransitionIn, forceUpdate);
    if (state != keNISListState_Playing) {
        mPlayingNISList = keNISList_Num;
        cRenderStateMan::setInNIS(false);
    }
    return state;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", TransferNISList__16cSSXScriptEngine8eNISListT1);
#ifdef SKIP_ASM
bool cSSXScriptEngine::TransferNISList(eNISList destNISList, eNISList sourceNISList)
{
    if (destNISList == sourceNISList) return true;
    return mpNISLists[destNISList].TransferFromNISList(&mpNISLists[sourceNISList]);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", PauseNISList__16cSSXScriptEngine8eNISListb);
#ifdef SKIP_ASM
void cSSXScriptEngine::PauseNISList(eNISList nisList, bool isPaused)
{
    mpNISLists[nisList].Pause(isPaused);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", SkipNISListScripts__16cSSXScriptEngine8eNISListib);
#ifdef SKIP_ASM
eNISListState cSSXScriptEngine::SkipNISListScripts(eNISList nisList, int numScriptsToSkip, bool doTransition)
{
    return mpNISLists[nisList].SkipForward(numScriptsToSkip, doTransition);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", ResetNISList__16cSSXScriptEngine8eNISList);
#ifdef SKIP_ASM
void cSSXScriptEngine::ResetNISList(eNISList nisList)
{
    mpNISLists[nisList].Reset(true);
    if (mPlayingNISList == nisList) ClearNISPlayListState();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", ResetNISListAll__16cSSXScriptEngine);
#ifdef SKIP_ASM
void cSSXScriptEngine::ResetNISListAll()
{
    for (int i = 0; i < keNISList_Num; i++) ResetNISList((eNISList)i);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", GetNISListScriptCategory__16cSSXScriptEngine8eNISListi);
#ifdef SKIP_ASM
eSSXScriptCategory cSSXScriptEngine::GetNISListScriptCategory(eNISList nisList, int listIndex)
{
    return mpNISLists[nisList].GetScriptCategory(listIndex);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", GetNISListVideoCategory__16cSSXScriptEngine8eNISListi);
#ifdef SKIP_ASM
eNISVideoCategory cSSXScriptEngine::GetNISListVideoCategory(eNISList nisList, int listIndex)
{
    return mpNISLists[nisList].GetVideoCategory(listIndex);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", GetNISListScriptIndex__16cSSXScriptEngine8eNISListi);
#ifdef SKIP_ASM
int cSSXScriptEngine::GetNISListScriptIndex(eNISList nisList, int listIndex)
{
    return mpNISLists[nisList].GetScriptIndex(listIndex);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", GetNISListState__16cSSXScriptEngine8eNISList);
#ifdef SKIP_ASM
eNISListState cSSXScriptEngine::GetNISListState(eNISList nisList)
{
    UpdateLoad();
    return mpNISLists[nisList].GetState();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", GetNISListPlayState__16cSSXScriptEngine8eNISList);
#ifdef SKIP_ASM
eNISListStatePlay cSSXScriptEngine::GetNISListPlayState(eNISList nisList)
{
    return mpNISLists[nisList].GetPlayState();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", GetNISListLength__16cSSXScriptEngine8eNISList);
#ifdef SKIP_ASM
int cSSXScriptEngine::GetNISListLength(eNISList nisList)
{
    return mpNISLists[nisList].GetLength();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", IsNISListNextScriptReady__16cSSXScriptEngine8eNISList);
#ifdef SKIP_ASM
bool cSSXScriptEngine::IsNISListNextScriptReady(eNISList nisList)
{
    return mpNISLists[nisList].IsPendingScriptReady();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", IsActiveNISInTransition__16cSSXScriptEngine);
#ifdef SKIP_ASM
bool cSSXScriptEngine::IsActiveNISInTransition()
{
    if (mPlayingNISList == keNISList_Num) return false;
    return mpNISLists[mPlayingNISList].IsInTransition();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", IsActiveNISSkippable__16cSSXScriptEngine);
#ifdef SKIP_ASM
bool cSSXScriptEngine::IsActiveNISSkippable()
{
    if (mPlayingNISList == keNISList_Num) return true;
    return mNumFramesNoSkip == 0 && mpNISLists[mPlayingNISList].IsSkipAllowed()
        && mpNISLists[mPlayingNISList].GetPlayState() != keNISListStatePlay_Paused;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", IsPlayingNISListPlayer__16cSSXScriptEngineP17cScriptPlayerMain);
#ifdef SKIP_ASM
bool cSSXScriptEngine::IsPlayingNISListPlayer(cScriptPlayerMain* pScriptPlayerMain)
{
    if (mPlayingNISList == keNISList_Num) return false;
    return mpNISLists[mPlayingNISList].IsPlayingScriptOwner(pScriptPlayerMain);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", AddToIdleListByScriptCategory__16cSSXScriptEnginei18eSSXScriptCategorybiii);
#ifdef SKIP_ASM
void cSSXScriptEngine::AddToIdleListByScriptCategory(int viewportIndex, eSSXScriptCategory scriptCategory,
                                                     bool playInLoop, int mainCharAIIndex, int supportChar0AIIndex,
                                                     int supportChar1AIIndex)
{
    mpIdleLists[viewportIndex].AddByScriptCategory(scriptCategory, playInLoop ? kNISControl_Loop : 0, false,
                                                   mainCharAIIndex, supportChar0AIIndex, supportChar1AIIndex);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", ReadyIdleList__16cSSXScriptEngineib);
#ifdef SKIP_ASM
eNISListState cSSXScriptEngine::ReadyIdleList(int viewportIndex, bool playOnReady)
{
    return mpIdleLists[viewportIndex].ReadyList(playOnReady ? tNISList::kePlayOnReady_YesWithNoTransition
                                                            : tNISList::kePlayOnReady_No);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", PlayIdleList__16cSSXScriptEnginei);
#ifdef SKIP_ASM
eNISListState cSSXScriptEngine::PlayIdleList(int viewportIndex)
{
    return mpIdleLists[viewportIndex].Play(false, false);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", ResetIdleList__16cSSXScriptEnginei);
#ifdef SKIP_ASM
void cSSXScriptEngine::ResetIdleList(int viewportIndex)
{
    mpIdleLists[viewportIndex].Reset(true);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", ResetIdleListAll__16cSSXScriptEngine);
#ifdef SKIP_ASM
void cSSXScriptEngine::ResetIdleListAll()
{
    for (int i = 0; i < kNumIdleLists; i++) mpIdleLists[i].Reset(true);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", GetIdleListState__16cSSXScriptEnginei);
#ifdef SKIP_ASM
eNISListState cSSXScriptEngine::GetIdleListState(int viewportIndex)
{
    UpdateLoad();
    return mpIdleLists[viewportIndex].GetState();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", RequestScriptByCategory__16cSSXScriptEngine18eSSXScriptCategoryiii);
#ifdef SKIP_ASM
int cSSXScriptEngine::RequestScriptByCategory(eSSXScriptCategory category, int mainCharAIIndex,
                                              int supportChar0AIIndex, int supportChar1AIIndex)
{
    const tSSXHiveScriptFilter* script = GetScriptFromCategory(category, mainCharAIIndex, supportChar0AIIndex,
                                                               supportChar1AIIndex);
    if (script == 0) return -1;
    tSSXScriptSetupInfo* setupInfo = AllocScriptSetupInfo();
    setupInfo->mainCharAIIndex = mainCharAIIndex;
    setupInfo->supportChar0AIIndex = supportChar0AIIndex;
    setupInfo->supportChar1AIIndex = supportChar1AIIndex;
    int requestHandle = RequestAnimationScript(script->scriptIndex, setupInfo);
    if (requestHandle < 0) ReleaseScriptSetupInfo(setupInfo);
    return requestHandle;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", RequestScriptByIndex__16cSSXScriptEngineiiii);
#ifdef SKIP_ASM
int cSSXScriptEngine::RequestScriptByIndex(int scriptIndex, int mainCharAIIndex, int supportChar0AIIndex,
                                           int supportChar1AIIndex)
{
    int numRiders = SSXApp->Game->AI->NumberOfRidersAllocated;
    if (mainCharAIIndex < 0 || mainCharAIIndex >= numRiders) mainCharAIIndex = -1;
    if (supportChar0AIIndex < 0 || supportChar0AIIndex >= numRiders) supportChar0AIIndex = -1;
    if (supportChar1AIIndex < 0 || supportChar1AIIndex >= numRiders) supportChar1AIIndex = -1;
    tSSXScriptSetupInfo* setupInfo = AllocScriptSetupInfo();
    setupInfo->mainCharAIIndex = mainCharAIIndex;
    setupInfo->supportChar0AIIndex = supportChar0AIIndex;
    setupInfo->supportChar1AIIndex = supportChar1AIIndex;
    int requestHandle = RequestAnimationScript(scriptIndex, setupInfo);
    if (requestHandle < 0) ReleaseScriptSetupInfo(setupInfo);
    return requestHandle;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", RequestScriptByHashID__16cSSXScriptEngineUiiii);
#ifdef SKIP_ASM
int cSSXScriptEngine::RequestScriptByHashID(unsigned int hashID, int mainCharAIIndex, int supportChar0AIIndex,
                                            int supportChar1AIIndex)
{
    for (int i = 0; i < mpMasterTableHeader->numScripts; i++) {
        if (mpMasterTable[i].hashID == hashID) {
            return RequestScriptByIndex(i, mainCharAIIndex, supportChar0AIIndex, supportChar1AIIndex);
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", PlayRequestScript__16cSSXScriptEngineiibT3);
#ifdef SKIP_ASM
eScriptRequestState cSSXScriptEngine::PlayRequestScript(int viewIndex, int requestHandle, bool autoRecycle,
                                                        bool loop)
{
    GetScriptSetupInfo(GetRequestPlayerByReqHandle(requestHandle))->viewIndex = viewIndex;
    return PlayScript(requestHandle, autoRecycle, loop);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", SelectScriptFromCategory__16cSSXScriptEngine18eSSXScriptCategoryiii);
#ifdef SKIP_ASM
int cSSXScriptEngine::SelectScriptFromCategory(eSSXScriptCategory category, int mainCharAIIndex,
                                               int supportChar0AIIndex, int supportChar1AIIndex)
{
    const tSSXHiveScriptFilter* script = GetScriptFromCategory(category, mainCharAIIndex, supportChar0AIIndex,
                                                               supportChar1AIIndex);
    if (script == 0) return -1;
    return script->scriptIndex;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", OnDataUnavailable__16cSSXScriptEnginei);
#ifdef SKIP_ASM
// A script that is not in the course's bank has a file of its own.
bool cSSXScriptEngine::OnDataUnavailable(int scriptDataIndex)
{
    char filename[128];
    sprintf(filename, "%s%08d.big", "data/scripts/scdat.big|data/scripts/", scriptDataIndex);
    AsyncLoadScriptBank(GetNextAvailableAsyncBankID(), filename, 0x100, scriptDataIndex, 0, 0);
    return true;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", OnPendingDataCancelled__16cSSXScriptEnginei);
#ifdef SKIP_ASM
void cSSXScriptEngine::OnPendingDataCancelled(int scriptDataIndex)
{
    CancelAsyncLoadScriptBank(GetBankNumberByDataIdentifier(scriptDataIndex, kScriptBank_FirstAsync), scriptDataIndex);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", OnScriptDataReleased__16cSSXScriptEnginei);
#ifdef SKIP_ASM
void cSSXScriptEngine::OnScriptDataReleased(int scriptDataIndex)
{
    int bankNum = GetBankNumberByDataIdentifier(scriptDataIndex, kScriptBank_FirstAsync);
    if (bankNum >= 0) PurgeScriptBank(bankNum);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", OnAttachData__16cSSXScriptEnginePCcPviRPvT4);
#ifdef SKIP_ASM
// A file of a bank has arrived. The two user data are numbers here: what kind it is, and which bank.
void cSSXScriptEngine::OnAttachData(const char* pName, void* pData, int dataSize, void*& pUserData1,
                                    void*& pUserData2)
{
    if (strncmp("scr", pName, 3) == 0) {
        tSSXScriptHeader* header = GetSSXScriptHeader((const char*)pData);
        header->bankNum = mCurrAttachingBankNum;
        pUserData1 = (void*)keScriptBankData_Script;
        AttachScript(pData, header->scriptIndex);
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
INCLUDE_ASM("scripter/ssxscriptengine", OnDetachData__16cSSXScriptEnginePviT1T1);
#ifdef SKIP_ASM
void cSSXScriptEngine::OnDetachData(void* pData, int dataSize, void* pUserData1, void* pUserData2)
{
    switch ((int)pUserData1) {
    case keScriptBankData_Script:
        DetachScript(GetSSXScriptHeader((const char*)pData)->scriptIndex);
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
INCLUDE_ASM("scripter/ssxscriptengine", OnStartScript__16cSSXScriptEngineP17cScriptPlayerMainiPv);
#ifdef SKIP_ASM
// Draws a variation for each entity that has several. An actor's must suit the rider in that part, or, where the part
// is open, a rider who is not taken yet.
void cSSXScriptEngine::OnStartScript(cScriptPlayerMain* pPlayer, int scriptIndex, void* pUserData)
{
    tSSXScriptSetupInfo* setupInfo = (tSSXScriptSetupInfo*)pUserData;
    int charBits[keSSXSubject_Num];
    int candidates[32];
    unsigned int freeCharBits = 0;
    int i;
    BuildCharacterBitRoleArray(charBits, setupInfo->mainCharAIIndex, setupInfo->supportChar0AIIndex,
                               setupInfo->supportChar1AIIndex);
    for (int role = 0; role < keSSXSubject_Num; role++) freeCharBits |= charBits[role];
    PC_HOOK(script_cast, 1); // PC: online, the variations draw from the race's own stream (pc/net/race.cpp)
    for (i = 0; i < pPlayer->mpSystemHeader->numEntities; i++) {
        cScriptPlayerEntity* entity = (cScriptPlayerEntity*)pPlayer->GetEntity(i);
        if (entity->GetType() == keSSXEntityType_Actor) {
            int numVariations = entity->GetNumVariations();
            if (numVariations >= 2) {
                int numCandidates = 0;
                for (int k = 0; k < numVariations; k++) {
                    tSSXHeaderActor* header = GetSSXActorHeader(entity, k);
                    int role = kRoleToFilterEnumMappingTable[header->role];
                    if (role >= 0) {
                        if (header->character == 0 || (header->character & charBits[role]) != 0) {
                            candidates[numCandidates++] = k;
                        }
                    } else {
                        if (header->character == 0 || (header->character & freeCharBits) != 0) {
                            candidates[numCandidates++] = k;
                        }
                    }
                }
                if (numCandidates > 0) {
                    entity->SetEntityVariation(candidates[BXrand() % numCandidates]);
                    int role = kRoleToFilterEnumMappingTable[GetSSXActorHeader(entity)->role];
                    if (role >= 0) {
                        freeCharBits &= ~charBits[role];
                        charBits[role] = 0;
                    }
                }
            }
        } else {
            int numVariations = entity->GetNumVariations();
            if (numVariations >= 2) entity->SetEntityVariation(BXrand() % numVariations);
        }
    }
    PC_HOOK(script_cast, 0);
    mpMasterTable[scriptIndex].numTimesPlayed++;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", OnReleaseRequest__16cSSXScriptEngineiPv);
#ifdef SKIP_ASM
void cSSXScriptEngine::OnReleaseRequest(int requestHandle, void* pUserData)
{
    ReleaseScriptSetupInfo((tSSXScriptSetupInfo*)pUserData);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", AddObject__16cSSXScriptEngineP13cScriptObject);
#ifdef SKIP_ASM
int cSSXScriptEngine::AddObject(cScriptObject* pObject)
{
    int objID = cScriptDatabaseObject::AddObject(pObject);
    if (pObject->mObjType == keScriptObjectType_Camera) {
        cScriptObjCamera* camera = (cScriptObjCamera*)pObject;
        mObjectCameraManager[camera->mViewIndex].AddCameraObject(camera);
    } else if (pObject->mObjType == keScriptObjectType_Transition) {
        cScriptObjTransition* transition = (cScriptObjTransition*)pObject;
        mObjectCameraManager[transition->GetViewIndex()].SetTransitionObject(transition);
    }
    return objID;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", RemoveObject__16cSSXScriptEnginei);
#ifdef SKIP_ASM
bool cSSXScriptEngine::RemoveObject(int objID)
{
    cScriptObject* object = GetObject(objID);
    if (object->mObjType == keScriptObjectType_Camera) {
        cScriptObjCamera* camera = (cScriptObjCamera*)object;
        mObjectCameraManager[camera->mViewIndex].RemoveCameraObject(camera);
    } else if (object->mObjType == keScriptObjectType_Transition) {
        mObjectCameraManager[((cScriptObjTransition*)object)->GetViewIndex()].SetTransitionObject(0);
    }
    return cScriptDatabaseObject::RemoveObject(objID);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", IsObjInUseByPlayer__16cSSXScriptEngineii);
#ifdef SKIP_ASM
bool cSSXScriptEngine::IsObjInUseByPlayer(int objID, int playerID)
{
    cScriptObject* object = GetObject(objID);
    bool isInUse;
    if (object->mObjType == keScriptObjectType_Camera) {
        isInUse = ((cScriptObjCamera*)object)->IsInUseByPlayer(playerID);
    } else if (object->mObjType != keScriptObjectType_Transition) {
        isInUse = cScriptDatabaseObject::IsObjInUseByPlayer(objID, playerID);
    } else {
        isInUse = ((cScriptObjTransition*)object)->IsInUseByPlayer(playerID);
    }
    return isInUse;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", GetAnimationBankInfo__16cSSXScriptEnginei);
#ifdef SKIP_ASM
void* cSSXScriptEngine::GetAnimationBankInfo(int scriptBankNum)
{
    return mAnimationBankManager.GetBankInfo(scriptBankNum);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", GetSoundBankInfo__16cSSXScriptEnginei);
#ifdef SKIP_ASM
void* cSSXScriptEngine::GetSoundBankInfo(int scriptBankNum)
{
    return mSoundBankManager.GetBankInfo(scriptBankNum);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", GetSubjectRider__16cSSXScriptEngineiP17cScriptPlayerMain);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The computer riders and the actors stand in for each other when a script wants more of one kind than there are.
cRider* cSSXScriptEngine::GetSubjectRider(int subjectType, cScriptPlayerMain* pPlayer)
{
    int index;
    switch (subjectType) {
    case keSSXSubject_MainChar: {
        tSSXScriptSetupInfo* setupInfo = GetScriptSetupInfo(pPlayer);
        if (setupInfo->mainCharAIIndex < 0) break;
        return SSXApp->getGame()->getAI()->getRider(setupInfo->mainCharAIIndex);
    }
    case keSSXSubject_SupportChar0:
        index = GetScriptSetupInfo(pPlayer)->supportChar0AIIndex;
        if (index < 0) break;
        return SSXApp->getGame()->getAI()->getRider(index);
    case keSSXSubject_SupportChar1:
        index = GetScriptSetupInfo(pPlayer)->supportChar1AIIndex;
        if (index < 0) break;
        return SSXApp->getGame()->getAI()->getRider(index);
    case keSSXSubject_Player0: case keSSXSubject_Player1: {
        cAI* ai = SSXApp->getGame()->getAI();
        index = subjectType - keSSXSubject_Player0;
        if (index >= ai->NumberOfPlayersAllocated) break;
        return ai->getPlayer(index);
    }
    case keSSXSubject_Computer0: case keSSXSubject_Computer1: case keSSXSubject_Computer2: case keSSXSubject_Computer3:
    case keSSXSubject_Computer4: {
        cAI* ai = SSXApp->getGame()->getAI();
        index = subjectType - keSSXSubject_Computer0;
        if (index >= ai->NumberOfComputersAllocated + ai->NumberOfActorsAllocated) break;
        if (index < ai->NumberOfComputersAllocated) return ai->getComputer(index);
        return ai->getActor(index - ai->NumberOfComputersAllocated);
    }
    case keSSXSubject_Actor0: case keSSXSubject_Actor1: case keSSXSubject_Actor2: case keSSXSubject_Actor3:
    case keSSXSubject_Actor4: {
        cAI* ai = SSXApp->getGame()->getAI();
        index = subjectType - keSSXSubject_Actor0;
        if (index >= ai->NumberOfActorsAllocated + ai->NumberOfComputersAllocated) break;
        if (index < ai->NumberOfActorsAllocated) return ai->getActor(index);
        return ai->getComputer(index - ai->NumberOfActorsAllocated);
    }
    case keSSXSubject_Rider0: case keSSXSubject_Rider1: case keSSXSubject_Rider2: case keSSXSubject_Rider3:
    case keSSXSubject_Rider4: case keSSXSubject_Rider5: {
        cAI* ai = SSXApp->getGame()->getAI();
        index = subjectType - keSSXSubject_Rider0;
        if (index >= ai->NumberOfRidersAllocated) break;
        return ai->getRider(index);
    }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", GetAnchorOrientation__16cSSXScriptEngineiP17cScriptPlayerMainR8t4VectorRfN24);
#ifdef SKIP_ASM
// Where an eSSXScriptAnchor is, and how it is turned (radians).
void cSSXScriptEngine::GetAnchorOrientation(int anchorType, cScriptPlayerMain* pPlayer, t4Vector& basePos,
                                            float& baseRotX, float& baseRotY, float& baseRotZ)
{
    baseRotX = 0.0f;
    baseRotY = 0.0f;
    baseRotZ = 0.0f;
    basePos = t4Vector(0.0f, 0.0f, 0.0f, 1.0f);
    switch (anchorType) {
    case 40: case 41: case 42: case 43: case 44: case 45: case 46: case 47: case 48: case 49: case 50:
    case 51: case 52: case 53: case 54: case 55: case 56: case 57: case 58: case 59: case kAnchor_RiderLast: {
        cRider* rider = GetSubjectRider(anchorType - kAnchor_Rider, pPlayer);
        if (rider != 0) FillOrientationFromRiderOrientationInfo(rider, basePos, baseRotX, baseRotY, baseRotZ);
        break;
    }
    case kAnchor_StartPoint: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12:
    case 13: case 14: case 15: case 16: case 17: case kAnchor_StartPointLast: {
        cRider* rider = GetSubjectRider(anchorType - kAnchor_StartPoint + keSSXSubject_Player0, pPlayer);
        if (rider != 0) FillOrientationFromStartPointInfo(rider, basePos, baseRotX, baseRotY, baseRotZ);
        break;
    }
    case 25:
        FillOrientationFromObjectOrientationInfo(1, basePos, baseRotX, baseRotY, baseRotZ, kMAX_SECTIONS, 0);
        basePos.Z() -= 1000.0f;
        {
            t4Vector normal;
            t4Vector ground;
            if (SSXApp->Game->BXNash->getGroundHeight(basePos, ground, normal)) basePos.z = ground.z;
        }
        break;
    case 26:
        FillOrientationFromObjectOrientationInfo(2, basePos, baseRotX, baseRotY, baseRotZ, kMAX_SECTIONS, 0);
        {
            t4Vector normal;
            t4Vector ground;
            if (SSXApp->Game->BXNash->getGroundHeight(basePos, ground, normal)) basePos.z = ground.z;
        }
        break;
    case 27:
        FillOrientationFromObjectOrientationInfo(3, basePos, baseRotX, baseRotY, baseRotZ, kMAX_SECTIONS, 0);
        {
            t4Vector normal;
            t4Vector ground;
            if (SSXApp->Game->BXNash->getGroundHeight(basePos, ground, normal)) basePos.z = ground.z;
        }
        break;
    case 28:
        FillOrientationFromObjectOrientationInfo(4, basePos, baseRotX, baseRotY, baseRotZ, kMAX_SECTIONS, 0);
        {
            t4Vector normal;
            t4Vector ground;
            if (SSXApp->Game->BXNash->getGroundHeight(basePos, ground, normal)) basePos.z = ground.z;
        }
        break;
    case 29: {
        eBESectionID sectionID = kMAX_SECTIONS;
        if (GetSSXScriptHeader(pPlayer)->isTransport) sectionID = kSECTION_TRANSPORT;
        FillOrientationFromObjectOrientationInfo(5, basePos, baseRotX, baseRotY, baseRotZ, sectionID, 0);
        break;
    }
    case 30: {
        eBESectionID sectionID = kMAX_SECTIONS;
        if (GetSSXScriptHeader(pPlayer)->isTransport) sectionID = kSECTION_TRANSPORT;
        FillOrientationFromObjectOrientationInfo(6, basePos, baseRotX, baseRotY, baseRotZ, sectionID, 0);
        break;
    }
    case 31:
        FillOrientationFromObjectOrientationInfo(9, basePos, baseRotX, baseRotY, baseRotZ, kMAX_SECTIONS, 0);
        {
            t4Vector normal;
            t4Vector ground;
            if (SSXApp->Game->BXNash->getGroundHeight(basePos, ground, normal)) basePos.z = ground.z;
        }
        break;
    case 32:
        FillOrientationFromObjectOrientationInfo(10, basePos, baseRotX, baseRotY, baseRotZ, kMAX_SECTIONS, 0);
        break;
    case 33:
        FillOrientationFromObjectOrientationInfo(11, basePos, baseRotX, baseRotY, baseRotZ, kMAX_SECTIONS, 0);
        break;
    case 34: case 35: case 36:
        FillOrientationFromObjectOrientationInfo(anchorType - 34 + 12, basePos, baseRotX, baseRotY, baseRotZ,
                                                 kMAX_SECTIONS, 0);
        {
            t4Vector normal;
            t4Vector ground;
            if (SSXApp->Game->BXNash->getGroundHeight(basePos, ground, normal)) basePos.z = ground.z;
        }
        break;
    case 37: case 38: case 39:
        FillOrientationFromObjectOrientationInfo(anchorType - 37 + 15, basePos, baseRotX, baseRotY, baseRotZ,
                                                 kMAX_SECTIONS, 0);
        break;
    case 19:
        FillOrientationFromObjectOrientationInfo(7, basePos, baseRotX, baseRotY, baseRotZ, kMAX_SECTIONS, 0);
        {
            t4Vector normal;
            t4Vector ground;
            if (SSXApp->Game->BXNash->getGroundHeight(basePos, ground, normal)) basePos.z = ground.z;
        }
        break;
    case kAnchor_PodiumFirst: case 21: case kAnchor_PodiumLast: {
        static const t3Vector kPodiumOffsetTable[3] = {
            t3Vector(-20.0f, 0.0f, 340.0f), t3Vector(-20.0f, -275.0f, 280.0f), t3Vector(-20.0f, 275.0f, 280.0f)};
        const t3Vector& step = kPodiumOffsetTable[anchorType - kAnchor_PodiumFirst];
        t4Vector offset(step.x, step.y, step.z, 0.0f);
        FillOrientationFromObjectOrientationInfo(0, basePos, baseRotX, baseRotY, baseRotZ, kMAX_SECTIONS, &offset);
        break;
    }
    case kAnchor_Podium:
        FillOrientationFromObjectOrientationInfo(0, basePos, baseRotX, baseRotY, baseRotZ, kMAX_SECTIONS, 0);
        {
            t4Vector normal;
            t4Vector ground;
            if (SSXApp->Game->BXNash->getGroundHeight(basePos, ground, normal)) basePos.z = ground.z;
        }
        break;
    case 24:
        FillOrientationFromObjectOrientationInfo(8, basePos, baseRotX, baseRotY, baseRotZ, kMAX_SECTIONS, 0);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", MakeTransitionObject__16cSSXScriptEngineii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
cTransitionObj* cSSXScriptEngine::MakeTransitionObject(int transitionType, int transitionColour)
{
    tARGB colour;
    switch (transitionColour) {
    case keScriptTransitionColour_Black:
        colour.A = 1.0f;
        colour.R = 0.0f;
        colour.G = 0.0f;
        colour.B = 0.0f;
        break;
    case keScriptTransitionColour_White:
        colour.A = 1.0f;
        colour.R = 1.0f;
        colour.G = 1.0f;
        colour.B = 1.0f;
        break;
    }
    switch (transitionType) {
    case keScriptTransition_Fade:
        return new cFade_TObj(colour);
    case keScriptTransition_WipeLeft:
        return new cWipe_TObj(colour, kHTransitionLeft, kVTransitionNone);
    case keScriptTransition_WipeRight:
        return new cWipe_TObj(colour, kHTransitionRight, kVTransitionNone);
    case keScriptTransition_WipeUp:
        return new cWipe_TObj(colour, kHTransitionNone, kVTransitionUp);
    case keScriptTransition_WipeDown:
        return new cWipe_TObj(colour, kHTransitionNone, kVTransitionDown);
    case keScriptTransition_WipeCircle:
        return new cCircle_TObj(colour);
    case keScriptTransition_CrossFade:
        return new cFade_TObj(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
    case keScriptTransition_CameraBlend:
    case keScriptTransition_Cut:
        break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", GetScriptSetupInfo__16cSSXScriptEngineP17cScriptPlayerMain);
#ifdef SKIP_ASM
tSSXScriptSetupInfo* cSSXScriptEngine::GetScriptSetupInfo(cScriptPlayerMain* pPlayer)
{
    return (tSSXScriptSetupInfo*)GetRequestUserData(pPlayer);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", GetTransportWorldSectionID__16cSSXScriptEngine);
#ifdef SKIP_ASM
int cSSXScriptEngine::GetTransportWorldSectionID()
{
    return SSXApp->Game->SectionMan->getWorldSectionIDFromBESectionID(kSECTION_TRANSPORT);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", OnInSeqPlay__16cSSXScriptEngineP17cScriptPlayerMain);
#ifdef SKIP_ASM
void cSSXScriptEngine::OnInSeqPlay(cScriptPlayerMain* pPlayer)
{
    cBXScriptEngine::OnInSeqPlay(pPlayer);
    if (mPlayingNISList != keNISList_Num) {
        mpNISLists[mPlayingNISList].OnScriptPlay(GetRequestHandleFromPlayer(pPlayer), pPlayer);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", OnInSeqUpdate__16cSSXScriptEngineP17cScriptPlayerMainff);
#ifdef SKIP_ASM
void cSSXScriptEngine::OnInSeqUpdate(cScriptPlayerMain* pPlayer, float currFrame, float frameDelta)
{
    if (mPlayingNISList != keNISList_Num) {
        mpNISLists[mPlayingNISList].OnScriptUpdate(GetRequestHandleFromPlayer(pPlayer), pPlayer, currFrame, frameDelta);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", OnInSeqPlayStopping__16cSSXScriptEngineP17cScriptPlayerMain);
#ifdef SKIP_ASM
void cSSXScriptEngine::OnInSeqPlayStopping(cScriptPlayerMain* pPlayer)
{
    if (mPlayingNISList != keNISList_Num) {
        mpNISLists[mPlayingNISList].OnScriptStopping(GetRequestHandleFromPlayer(pPlayer), pPlayer);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", OnInSeqStop__16cSSXScriptEngineP17cScriptPlayerMain);
#ifdef SKIP_ASM
void cSSXScriptEngine::OnInSeqStop(cScriptPlayerMain* pPlayer)
{
    if (mPlayingNISList != keNISList_Num) {
        mpNISLists[mPlayingNISList].OnScriptStop(GetRequestHandleFromPlayer(pPlayer), pPlayer);
    }
    cBXScriptEngine::OnInSeqStop(pPlayer);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", PlayTransportSequence__16cSSXScriptEnginebT1);
#ifdef SKIP_ASM
// The ride between two courses while the next one loads: up and away (doLeave), then a loop that EndTransportSequence
// ends.
void cSSXScriptEngine::PlayTransportSequence(bool isGondolaSequence, bool doLeave)
{
    if (isGondolaSequence) {
        if (doLeave) {
            AddToNISListByScriptCategory(keNISList_AuxTransition, keSSXScriptCategory_wctransportgondolaleave,
                                         kNISControl_Skippable, true, -1, -1, -1);
        }
        AddToNISListByScriptCategory(keNISList_AuxTransition, keSSXScriptCategory_wctransportgondolaintransitstart, 0,
                                     false, -1, -1, -1);
        if (SSXApp->getGame()->getAI()->getNumPlayers() == 1) {
            AddToNISListByScriptCategory(keNISList_AuxTransition, keSSXScriptCategory_wctransportgondolaintransitloop,
                                         kNISControl_Loop, false, -1, -1, -1);
        } else {
            AddToNISListByScriptCategory(keNISList_AuxTransition, keSSXScriptCategory_wctransportgondolaintransitloopmp,
                                         kNISControl_Loop, false, -1, -1, -1);
        }
    } else {
        if (doLeave) {
            AddToNISListByScriptCategory(keNISList_AuxTransition, keSSXScriptCategory_wctransporthelileave,
                                         kNISControl_Skippable, true, -1, -1, -1);
        }
        AddToNISListByScriptCategory(keNISList_AuxTransition, keSSXScriptCategory_wctransportheliintransitstart, 0,
                                     true, -1, -1, -1);
        GrMan->mSkipNextPageFlip = true;
        if (SSXApp->getGame()->getAI()->getNumPlayers() == 1) {
            AddToNISListByScriptCategory(keNISList_AuxTransition, keSSXScriptCategory_wctransportheliintransitloop,
                                         kNISControl_Loop, true, -1, -1, -1);
        } else {
            AddToNISListByScriptCategory(keNISList_AuxTransition, keSSXScriptCategory_wctransportheliintransitloopmp,
                                         kNISControl_Loop, false, -1, -1, -1);
        }
    }
    ReadyNISList(keNISList_AuxTransition);
    PlayNISList(keNISList_AuxTransition, false, true);
    cAudioInterface::bxAudio()->HandleMusicEvent(kMusicEvent_TransportStart, 1);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", EndTransportSequence__16cSSXScriptEngine);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Skips what is left of the ride; true if there was any.
bool cSSXScriptEngine::EndTransportSequence()
{
    int numScriptsToSkip = 0;
    switch (GetNISListScriptCategory(keNISList_AuxTransition, 0)) {
    case keSSXScriptCategory_wctransporthelileave: case keSSXScriptCategory_wctransportgondolaleave:
        numScriptsToSkip = 3;
        break;
    case keSSXScriptCategory_wctransportheliintransitstart: case keSSXScriptCategory_wctransportgondolaintransitstart:
        numScriptsToSkip = 2;
        break;
    case keSSXScriptCategory_wctransportheliintransitloop: case keSSXScriptCategory_wctransportgondolaintransitloop:
        numScriptsToSkip = 1;
        break;
    case keSSXScriptCategory_wctransportheliintransitloopmp: case keSSXScriptCategory_wctransporthelibcarrive:
    case keSSXScriptCategory_wctransporthelibcunload:
        break;
    }
    SkipNISListScripts(keNISList_AuxTransition, numScriptsToSkip, true);
    return numScriptsToSkip != 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", IsInTransportSequence__16cSSXScriptEngine);
#ifdef SKIP_ASM
bool cSSXScriptEngine::IsInTransportSequence()
{
    if (mPlayingNISList != keNISList_AuxTransition) return false;
    eSSXScriptCategory category = GetNISListScriptCategory(keNISList_AuxTransition, 0);
    return category == keSSXScriptCategory_wctransportgondolaleave
        || category == keSSXScriptCategory_wctransporthelileave
        || category == keSSXScriptCategory_wctransportgondolaintransitstart
        || category == keSSXScriptCategory_wctransportheliintransitstart
        || category == keSSXScriptCategory_wctransportgondolaintransitloop
        || category == keSSXScriptCategory_wctransportheliintransitloop;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", AppendStartSequence__16cSSXScriptEngine18eNISStartSituation);
#ifdef SKIP_ASM
// What an event opens with, by the game path (cBERaceDB::cGamePath) and online: pairs of a category and its control
// bits, up to a -1.
extern int* kpFlyInScriptSequenceTable[];
extern int kTrackStartSequenceMPNet[];

void cSSXScriptEngine::AppendStartSequence(eNISStartSituation situation)
{
    switch (situation) {
    case keNISStartSituation_InitEvent: {
        cBE::getBE()->getInterface(kInt_Newrace);
        int* sequence = kpFlyInScriptSequenceTable[cBENewRaceInterface_newRace.cGamePath];
        SSXApp->BE->getInterface(kInt_Network);
        if (cBENetworkInterface_networkOpt.bIsNetworkGame) sequence = kTrackStartSequenceMPNet;
        PC_HOOK(start_sequence, &sequence); // PC: online, a trick course opens as the career's (pc/net/intro.cpp)
        if (sequence != 0) {
            for (int i = 0; sequence[i] >= 0; i += 2) {
                ScriptEngine->AddToNISListByScriptCategory(keNISList_Main, (eSSXScriptCategory)sequence[i],
                                                           sequence[i + 1], false, -1, -1, -1);
            }
        }
        break;
    }
    case keNISStartSituation_RestartEvent:
    case keNISStartSituation_NextHeat:
        ScriptEngine->AddToNISListByScriptCategory(keNISList_Main, keSSXScriptCategory_wcracestartframe, 0, false, -1,
                                                   -1, -1);
        break;
    case keNISStartSituation_LastHeat:
        ScriptEngine->AddToNISListByScriptCategory(keNISList_Main, keSSXScriptCategory_wcracestartgate,
                                                   kNISControl_Skippable | kNISControl_SkipInherit, false, -1, -1, -1);
        ScriptEngine->AddToNISListByScriptCategory(keNISList_Main, keSSXScriptCategory_wcracestartframe, 0, false, -1,
                                                   -1, -1);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", AppendEndEventSequence__16cSSXScriptEngine);
#ifdef SKIP_ASM
struct tPodiumCategories {
    eSSXScriptCategory byPlace[4];          // the player's: first, second, third, none
};
extern tPodiumCategories kPodiumCategories;

// After the last heat, for one player: the podium, if they are on it, and once for each peak and kind of event, the
// rival's challenge.
void cSSXScriptEngine::AppendEndEventSequence()
{
    if (PC_HOOK_HANDLED(net_podium, this)) // PC: online, the podium from the race's standings (pc/net/podium.cpp)
        return;
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    int gameMode = cBENewRaceInterface_newRace.cGameMode;
    if (gameMode == kGAMEMODE_FREERIDE) return;
    if (!SSXApp->GameModeMan->bIsLastHeat) return;
    cGame* game = SSXApp->Game;
    if ((int)game->ViewMan->m_uiNumView != 1) return;
    bool playerWon = false;
    cAI* ai = game->AI;
    if (cBENewRaceInterface_newRace.cGamePath == 0) {
        for (int i = 0; i < ai->NumberOfPlayersAllocated; i++) {
            if (cGameModeMan::iRanking[ai->Players[i]->getAIIndex()] < 3) {
                playerWon = true;
                break;
            }
        }
    }
    if (playerWon) {
        int winnersAIIndex[3];
        int place = 3;
        for (int rank = 0; rank < 3; rank++) {
            int aiIndex = cGameModeMan::iCharRank[rank];
            winnersAIIndex[rank] = aiIndex;
            if (aiIndex >= ai->NumberOfRidersAllocated) {
                winnersAIIndex[rank] = -1;
            } else if (ai->Riders[aiIndex]->isHuman()) {
                place = rank;
            }
        }
        tPodiumCategories categories = kPodiumCategories;
        eSSXScriptCategory category = categories.byPlace[place];
        if (place == 0) {
            category = keSSXScriptCategory_wcraceendpodiumchampion;
            int cheatCharID = cBELibrary::getCheatCharacterID(ai->Riders[winnersAIIndex[0]]->getAIIndex());
            if ((unsigned)(cheatCharID - 10) < 11 || cheatCharID == 28) {
                category = keSSXScriptCategory_wcraceendpodiumchampioncheat;
            }
        }
        ScriptEngine->AddToNISListByScriptCategory(keNISList_Main, category, kNISControl_Skippable, false,
                                                   winnersAIIndex[0], winnersAIIndex[1], winnersAIIndex[2]);
    }
    if (cBENewRaceInterface_newRace.cGamePath != 0) return;
    if ((unsigned)gameMode >= kGAMEMODE_FREERIDE) return;
    cBENewPlayerInterface* players = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    tBELocationDB location = *newRace->getLocation();
    int isRace = gameMode == kGAMEMODE_RACE;
    int player = players->getHumanRider(false);
    int isPlayed = players->isRivalChallengePlayed(player, location.segmentID, isRace);
    if ((unsigned)(cBELibrary::getCheatCharacterID(player) - 10) < 11) return;
    int charID = players->getRiderCharID(player);
    if (players->isRivalEventLocked(player, charID, location.segmentID, isRace)) return;
    if (isPlayed) return;
    int rivalAIIndex = -1;
    if (ai->NumberOfComputersAllocated > 0) {
        rivalAIIndex = ai->Computers[0]->getAIIndex();
    } else if (ai->NumberOfActorsAllocated > 0) {
        rivalAIIndex = ai->Actors[0]->getAIIndex();
    }
    ScriptEngine->AddToNISListByScriptCategory(keNISList_Main, keSSXScriptCategory_wcriderchallengeoneventendintro,
                                               kNISControl_Skippable, false, rivalAIIndex, -1, -1);
    ScriptEngine->AddToNISListByScriptCategory(keNISList_Main, keSSXScriptCategory_wcriderchallengeoneventendmain,
                                               kNISControl_Skippable | kNISControl_SkipInherit, false, rivalAIIndex, -1,
                                               -1);
    players->setRivalChallengePlayed(player, location.segmentID, isRace, true);
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", GetScriptFromCategory__16cSSXScriptEngine18eSSXScriptCategoryiii);
#ifdef SKIP_ASM
// Draws one of the scripts that suit the riders and were played least. There is room for 100 of them, which nothing
// checks.
const tSSXHiveScriptFilter* cSSXScriptEngine::GetScriptFromCategory(eSSXScriptCategory category, int mainCharAIIndex,
                                                                    int supportChar0AIIndex, int supportChar1AIIndex)
{
    if (mpFilterTableHeader == 0 || mpCategoryFilterTable[category].numScripts == 0) return 0;
    int charBits[keSSXSubject_Num];
    BuildCharacterBitRoleArray(charBits, mainCharAIIndex, supportChar0AIIndex, supportChar1AIIndex);
    int leastPlayed = 0xFFFF;
    int numChoices = 0;
    tSSXHiveScriptFilter** choices = new ("ScriptChoice", 0x100, 0) tSSXHiveScriptFilter*[100];
    int numScripts = mpCategoryFilterTable[category].numScripts;
    tSSXHiveScriptFilter* scripts = mpCategoryFilterTable[category].scriptFilterPtr.pScriptFilter;
    for (int i = 0; i < numScripts; i++) {
        tSSXHiveScriptFilter* script = &scripts[i];
        int numTimesPlayed = mpMasterTable[script->scriptIndex].numTimesPlayed;
        if (numTimesPlayed <= leastPlayed) {
            bool isUnsuitable = false;
            for (int role = 0; role < keSSXSubject_Num; role++) {
                if (script->charFilters[role] != 0 && (charBits[role] & script->charFilters[role]) == 0) {
                    isUnsuitable = true;
                    break;
                }
            }
            if (!isUnsuitable) {
                if (numTimesPlayed < leastPlayed) {
                    leastPlayed = numTimesPlayed;
                    numChoices = 0;
                }
                choices[numChoices++] = script;
            }
        }
    }
    PC_HOOK(script_cast, 1); // PC: online, the cast draws from the race's own stream (pc/net/race.cpp)
    tSSXHiveScriptFilter* chosen = numChoices ? choices[BXrand() % numChoices] : 0;
    PC_HOOK(script_cast, 0);
    if (choices) cMemMan_free(choices);
    return chosen;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", SyncLoadScriptBank__16cSSXScriptEngineiPCciiPci);
#ifdef SKIP_ASM
void cSSXScriptEngine::SyncLoadScriptBank(int bankNum, const char* pFilename, int memFlags, int dataIdentifier,
                                          char* pMem, int memSize)
{
    tSSXScriptBankInfo* bank = &mScriptDataBanks[bankNum];
    if (bank->dataBankHandle != 0) return;
    bank->dataIdentifier = dataIdentifier;
    int size = 0;
    void* data;
    if (pMem != 0) {
        data = 0;
        if (FILE_loadatz(pFilename, pMem, 0) != 0) data = pMem;
    } else {
        data = FILE_loadz(pFilename, memFlags);
        if (data == 0) {
            bank->Clear();
            return;
        }
        size = BXFILE_size(pFilename);
    }
    if (data == 0) {
        bank->Clear();
        return;
    }
    mCurrAttachingBankNum = bankNum;
    bank->dataBankHandle = AttachData(pFilename, data, size);
    mCurrAttachingBankNum = kNumScriptBanks;
    bank->dynamicMem = true;
    if (pMem != 0) bank->dynamicMem = false;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", AsyncLoadScriptBank__16cSSXScriptEngineiPCciiPci);
#ifdef SKIP_ASM
void cSSXScriptEngine::AsyncLoadScriptBank(int bankNum, const char* pFilename, int memFlags, int dataIdentifier,
                                           char* pMem, int memSize)
{
    tSSXScriptBankInfo* bank = &mScriptDataBanks[bankNum];
    bank->dataIdentifier = dataIdentifier;
    if (pMem != 0) {
        bank->asyncHandle = ASYNCFILE_loadat(pFilename, pMem, memSize);
        bank->dynamicMem = false;
    } else {
        bank->asyncHandle = ASYNCFILE_load(pFilename, memFlags);
        bank->dynamicMem = true;
    }
    if (bank->asyncHandle != 0) mNumAsyncs++;
    if (bank->asyncHandle == 0) bank->Clear();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", PurgeScriptBank__16cSSXScriptEnginei);
#ifdef SKIP_ASM
void cSSXScriptEngine::PurgeScriptBank(int bankNum)
{
    tSSXScriptBankInfo* bank = &mScriptDataBanks[bankNum];
    if (bank->dataBankHandle != 0) {
        void* data = DetachData(bank->dataBankHandle);
        if (bank->dynamicMem && data != 0) cMemMan_free(data);
    } else if (bank->asyncHandle != 0) {
        ASYNCFILE_cancel(bank->asyncHandle);
        ASYNCFILE_release(bank->asyncHandle, 0, 0);
        mNumAsyncs--;
    }
    bank->Clear();
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", CancelAsyncLoadScriptBank__16cSSXScriptEngineii);
#ifdef SKIP_ASM
void cSSXScriptEngine::CancelAsyncLoadScriptBank(int bankNum, int dataIdentifier)
{
    tSSXScriptBankInfo* bank = &mScriptDataBanks[bankNum];
    if (bank->asyncHandle != 0) {
        ASYNCFILE_cancel(bank->asyncHandle);
        ASYNCFILE_release(bank->asyncHandle, 0, 0);
        mNumAsyncs--;
        bank->Clear();
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", GetNextAvailableAsyncBankID__16cSSXScriptEngine);
#ifdef SKIP_ASM
int cSSXScriptEngine::GetNextAvailableAsyncBankID()
{
    for (int i = kScriptBank_FirstAsync; i < kNumScriptBanks; i++) {
        if (IsBankAvailable(i)) return i;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", GetBankNumberByDataIdentifier__16cSSXScriptEngineii);
#ifdef SKIP_ASM
int cSSXScriptEngine::GetBankNumberByDataIdentifier(int dataIdentifier, int startBankNum)
{
    for (int i = startBankNum; i < kNumScriptBanks; i++) {
        if (!IsBankAvailable(i) && mScriptDataBanks[i].dataIdentifier == dataIdentifier) return i;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", ProcessAsyncLoadScriptBankComplete__16cSSXScriptEnginei);
#ifdef SKIP_ASM
void cSSXScriptEngine::ProcessAsyncLoadScriptBankComplete(int asyncHandle)
{
    char name[128];
    void* data;
    int size;
    for (int i = 0; i < kNumScriptBanks; i++) {
        tSSXScriptBankInfo* bank = &mScriptDataBanks[i];
        if (bank->asyncHandle == asyncHandle) {
            ASYNCFILE_release(asyncHandle, &data, &size);
            mNumAsyncs--;
            if (size == 0) {
                bank->Clear();
                return;
            }
            sprintf(name, "async%08d", bank->dataIdentifier);
            bank->asyncHandle = 0;
            mCurrAttachingBankNum = i;
            bank->dataBankHandle = AttachData(name, data, size);
            mCurrAttachingBankNum = kNumScriptBanks;
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", ProcessAsyncLoadTrackTableComplete__16cSSXScriptEnginei);
#ifdef SKIP_ASM
void cSSXScriptEngine::ProcessAsyncLoadTrackTableComplete(int asyncHandle)
{
    void* data;
    int size;
    mFilterTableAsyncHandle = 0;
    ASYNCFILE_release(asyncHandle, &data, &size);
    mNumAsyncs--;
    if (size != 0) {
        mpFilterTableHeader = (tSSXHiveScriptFilterTableHeader*)data;
        mpCategoryFilterTable = &mpFilterTableHeader->scriptFilterCategoryStart;
        for (int i = 0; i < mpFilterTableHeader->numScriptCategories; i++) {
            if (mpCategoryFilterTable[i].numScripts != 0) {
                mpCategoryFilterTable[i].scriptFilterPtr.pScriptFilter =
                    (tSSXHiveScriptFilter*)((char*)data + mpCategoryFilterTable[i].scriptFilterPtr.scriptFilterOffset);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", FillOrientationFromStartPointInfo__16cSSXScriptEngineP6cRiderR8t4VectorRfN23);
#ifdef SKIP_ASM
void cSSXScriptEngine::FillOrientationFromStartPointInfo(cRider* pRider, t4Vector& basePos, float& baseRotX,
                                                         float& baseRotY, float& baseRotZ)
{
    tPathStartpoint* startPoint = ((cPathSys*)gPaths)->getStartpoint(kPATH_START_Default, pRider->getAIIndex());
    basePos = t4Vector(startPoint->Pos.x, startPoint->Pos.y, startPoint->Pos.z, 1.0f);
    baseRotZ = ATan2F(startPoint->Dir.y, startPoint->Dir.x);
    float z = startPoint->Dir.z;
    t2Vector horizontal;
    horizontal.x = startPoint->Dir.x;
    horizontal.y = startPoint->Dir.y;
    baseRotY = ATan2F(z, ~horizontal);
    baseRotX = 0.0f;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", FillOrientationFromRiderOrientationInfo__16cSSXScriptEngineP6cRiderR8t4VectorRfN23);
#ifdef SKIP_ASM
void cSSXScriptEngine::FillOrientationFromRiderOrientationInfo(cRider* pRider, t4Vector& basePos,
                                                               float& baseRotX, float& baseRotY, float& baseRotZ)
{
    basePos = *pRider->getPosition();
    t4Vector front = pRider->mMatrix.getYAxis();
    baseRotZ = ATan2F(front.y, front.x);
    baseRotY = ATan2F(front.z, ~t2Vector(front.x, front.y));
    baseRotX = 0.0f;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", FillOrientationFromObjectOrientationInfo__16cSSXScriptEngineiR8t4VectorRfN2312eBESectionIDP8t4Vector);
#ifdef SKIP_ASM
// Leaves the results as they are when the section has no such object.
void cSSXScriptEngine::FillOrientationFromObjectOrientationInfo(int objectType, t4Vector& basePos,
                                                                float& baseRotX, float& baseRotY, float& baseRotZ,
                                                                eBESectionID overrideSectionID, t4Vector* pBaseOffset)
{
    int sectionID = overrideSectionID;
    if (sectionID == kMAX_SECTIONS) {
        int locationID = ((cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace))->getLocation()->locationID;
        sectionID = locationSectionTable[locationID];
        PC_HOOK(track_anchor, locationID, &sectionID); // PC: an imported track's anchor section (pc/tracks)
        PC_HOOK(net_podium_anchor, &sectionID); // PC: a Marathon run's podium on its finish course (pc/net/podium.cpp)
    }
    tResourceID* anchorTable = mpAnchorTableDB[sectionID];
    if (anchorTable == 0) return;
    tResourceID instID = anchorTable[objectType];
    if (instID == tResourceID::Invalid()) return;
    tInstanceRecord* inst = cWorld_m_pTheWorld->getInstanceResource(instID);
    basePos = t4Vector(inst->m_fmTransform.m[3][0], inst->m_fmTransform.m[3][1], inst->m_fmTransform.m[3][2], 1.0f);
    baseRotZ = ATan2F(inst->m_fmTransform.m[0][1], inst->m_fmTransform.m[0][0]);
    baseRotY = func_0031C128(inst->m_fmTransform.m[0][2]);          // the arcsine
    baseRotX = 0.0f;
    if (pBaseOffset) {
        t4MatrixVU rotation = as4Matrix(inst->m_fmTransform);
        t4Vector offset = *pBaseOffset;
        offset.w = 0.0f;
        offset = rotation * offset;
        basePos += offset;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", AllocScriptSetupInfo__16cSSXScriptEngine);
#ifdef SKIP_ASM
tSSXScriptSetupInfo* cSSXScriptEngine::AllocScriptSetupInfo()
{
    tSSXScriptSetupInfoLinked* setupInfo = mpSetupInfoUnused;
    mpSetupInfoUnused = setupInfo->pNext;
    setupInfo->pNext = 0;
    return setupInfo;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", ReleaseScriptSetupInfo__16cSSXScriptEngineP19tSSXScriptSetupInfo);
#ifdef SKIP_ASM
void cSSXScriptEngine::ReleaseScriptSetupInfo(tSSXScriptSetupInfo* pSetupInfo)
{
    tSSXScriptSetupInfoLinked* setupInfo = (tSSXScriptSetupInfoLinked*)pSetupInfo;
    setupInfo->pNext = mpSetupInfoUnused;
    setupInfo->mainCharAIIndex = -1;
    setupInfo->supportChar0AIIndex = -1;
    setupInfo->supportChar1AIIndex = -1;
    setupInfo->viewIndex = -1;
    mpSetupInfoUnused = setupInfo;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", BuildCharacterBitRoleArray__16cSSXScriptEnginePiiii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The bit of the character in each part (eSSXScriptSubject), 0 for a part that nobody has.
void cSSXScriptEngine::BuildCharacterBitRoleArray(int* pCharBitRoleArray, int mainCharAIIndex,
                                                  int supportChar0AIIndex, int supportChar1AIIndex)
{
    cAI* ai = SSXApp->Game->AI;
    int numPlayers = ai->NumberOfPlayersAllocated;
    int numComputers = ai->NumberOfComputersAllocated;
    for (int i = 0; i < keSSXSubject_Num; i++) {
        pCharBitRoleArray[i] = 0;
        switch (i) {
        case keSSXSubject_MainChar:
            if (mainCharAIIndex >= 0) {
                pCharBitRoleArray[i] = kCharacterMappingTable[ai->Riders[mainCharAIIndex]->getIdentity()];
            }
            break;
        case keSSXSubject_SupportChar0:
            if (supportChar0AIIndex >= 0) {
                pCharBitRoleArray[i] = kCharacterMappingTable[ai->Riders[supportChar0AIIndex]->getIdentity()];
            }
            break;
        case keSSXSubject_SupportChar1:
            if (supportChar1AIIndex >= 0) {
                pCharBitRoleArray[i] = kCharacterMappingTable[ai->Riders[supportChar1AIIndex]->getIdentity()];
            }
            break;
        case keSSXSubject_Player0: case keSSXSubject_Player1:
            if (i - keSSXSubject_Player0 < numPlayers) {
                pCharBitRoleArray[i] = kCharacterMappingTable[ai->Players[i - keSSXSubject_Player0]->getIdentity()];
            }
            break;
        case keSSXSubject_Computer0: case keSSXSubject_Computer1: case keSSXSubject_Computer2:
        case keSSXSubject_Computer3: case keSSXSubject_Computer4:
            if (i - keSSXSubject_Computer0 < numComputers) {
                pCharBitRoleArray[i] = kCharacterMappingTable[ai->Computers[i - keSSXSubject_Computer0]->getIdentity()];
            }
            break;
        case keSSXSubject_Actor0: case keSSXSubject_Actor1: case keSSXSubject_Actor2: case keSSXSubject_Actor3:
        case keSSXSubject_Actor4:
            if (i - keSSXSubject_Actor0 < ai->NumberOfActorsAllocated) {
                pCharBitRoleArray[i] = kCharacterMappingTable[ai->Actors[i - keSSXSubject_Actor0]->getIdentity()];
            }
            break;
        case keSSXSubject_Rider0: case keSSXSubject_Rider1: case keSSXSubject_Rider2: case keSSXSubject_Rider3:
        case keSSXSubject_Rider4: case keSSXSubject_Rider5:
            if (i - keSSXSubject_Rider0 < ai->NumberOfRidersAllocated) {
                pCharBitRoleArray[i] = kCharacterMappingTable[ai->Riders[i - keSSXSubject_Rider0]->getIdentity()];
            }
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", IsBankLoading__16cSSXScriptEnginei);
#ifdef SKIP_ASM
bool cSSXScriptEngine::IsBankLoading(int bankNum)
{
    UpdateLoad();
    return mScriptDataBanks[bankNum].asyncHandle != 0;
}
#endif

//100%
INCLUDE_ASM("scripter/ssxscriptengine", ClearNISPlayListState__16cSSXScriptEngine);
#ifdef SKIP_ASM
void cSSXScriptEngine::ClearNISPlayListState()
{
    if (mPlayingNISList != keNISList_Num) {
        mPlayingNISList = keNISList_Num;
        mNumFramesNoSkip = 0;
        cAudioInterface::bxAudio()->EndTransportMusic();
        cRenderStateMan::setInNIS(false);
    }
}
#endif
