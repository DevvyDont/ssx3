#ifndef SCRIPTER_SSXSCRIPTENGINE_H
#define SCRIPTER_SSXSCRIPTENGINE_H
#pragma interface

// cSSXScriptEngine: plays the game's NISs ("non-interactive sequences"): the cut scenes, the podium, the ride in the
// helicopter or the gondola, and what the riders do in the menus. There is one, ScriptEngine.
//
//   the lists      what plays next (tNISList): two with the screen to themselves, and an idle one for each view
//   the scripts    the master table names them all; a course's filter table has them by category and by who is in them
//   the banks      files with scripts, their animations and their sounds: 0 for every course, 1 for this one,
//                  the others for what a script asks for when it is not loaded
//   the bases      cBXScriptEngine plays the scripts, cVidEngine the videos, cDataManager keeps the banks' data
//
// The names are EA's, from SSX On Tour's debug data. Where the layout comes from: docs/classes/ssxscriptengine.md.

#include "layout.h"
#include "vtable.h"
#include "main/sectionman.h"             // eBESectionID
#include "scripter/scriptdatabaseobject.h"
#include "scripter/bxscriptengine.h"
#include "scripter/videngine.h"
#include "scripter/datamanager.h"
#include "scripter/scriptobjgs.h"
#include "scripter/scanimmgr.h"
#include "scripter/scsndmgr.h"
#include "scripter/scriptobjevent.h"
#include "scripter/scriptobjcammgr.h"
#include "scripter/nislist.h"
#include "scripter/ssxscriptcategory.h"
#include "scripter/ssxscriptdata.h"

struct cRider;
struct cScriptObject;
struct cScriptPlayerMain;
struct cTransitionObj;
struct t4Vector;
struct tDataInstanceInfo;
struct tResourceID;

// Who is in a script, and which view it plays in: the user data of its request.
struct tSSXScriptSetupInfo {
    int mainCharAIIndex;            // 0x0 indexes into cAI::Riders, -1 none
    int supportChar0AIIndex;        // 0x4
    int supportChar1AIIndex;        // 0x8
    int viewIndex;                  // 0xC
};

CHECK_OFFSET(tSSXScriptSetupInfo, mainCharAIIndex, 0x0);
CHECK_OFFSET(tSSXScriptSetupInfo, supportChar0AIIndex, 0x4);
CHECK_OFFSET(tSSXScriptSetupInfo, supportChar1AIIndex, 0x8);
CHECK_OFFSET(tSSXScriptSetupInfo, viewIndex, 0xC);
CHECK_SIZE(tSSXScriptSetupInfo, 0x10);

struct tSSXScriptSetupInfoLinked : tSSXScriptSetupInfo {
    tSSXScriptSetupInfoLinked* pNext; // 0x10 the next free one
};

CHECK_SIZE(tSSXScriptSetupInfoLinked, 0x14);

struct tSSXScriptBankInfo {
    tDataInstanceInfo* dataBankHandle; // 0x0 cDataManager's, once it is loaded
    int dataIdentifier;             // 0x4 the script index that asked for it, -1 none
    int asyncHandle;                // 0x8 while it loads
    bool32 dynamicMem;              // 0xC the engine allocated the data and frees it

    void Clear();
};

CHECK_OFFSET(tSSXScriptBankInfo, dataBankHandle, 0x0);
CHECK_OFFSET(tSSXScriptBankInfo, dataIdentifier, 0x4);
CHECK_OFFSET(tSSXScriptBankInfo, asyncHandle, 0x8);
CHECK_OFFSET(tSSXScriptBankInfo, dynamicMem, 0xC);
CHECK_SIZE(tSSXScriptBankInfo, 0x10);

// What kind of data a bank's file is, by the start of its name (names ours).
enum eScriptBankDataKind {
    keScriptBankData_Script = 0,        // "scr"
    keScriptBankData_Animation = 1,     // "anm"
    keScriptBankData_Sound = 2          // "snd"
};

enum eNISStartSituation {
    keNISStartSituation_InitEvent = 0,
    keNISStartSituation_RestartEvent = 1,
    keNISStartSituation_NextHeat = 2,
    keNISStartSituation_LastHeat = 3
};

struct cSSXScriptEngine : cBXScriptEngine, cVidEngine, cDataManager {
    enum {                              // (names ours)
        kNumIdleLists = 2,              // one a view
        kNumSetupInfos = 10,
        kNumScriptBanks = 10,           // mCurrAttachingBankNum: none
        kScriptBank_Main = 0,
        kScriptBank_Track = 1,
        kScriptBank_FirstAsync = 2
    };

    tSSXHiveScriptMasterTableHeader* mpMasterTableHeader; // 0x52C
    tSSXHiveScriptMaster* mpMasterTable;                  // 0x530
    char* mpMasterTableDebug;                             // 0x534 the scripts' names, if the file is there
    int mFilterTableAsyncHandle;                          // 0x538 while the course's table loads
    tSSXHiveScriptFilterTableHeader* mpFilterTableHeader; // 0x53C
    tSSXHiveScriptFilterCategory* mpCategoryFilterTable;  // 0x540
    tSSXScriptSetupInfoLinked* mpSetupInfoHeap;           // 0x544
    tSSXScriptSetupInfoLinked* mpSetupInfoUnused;         // 0x548
    tNISList* mpNISLists;                                 // 0x54C [keNISList_Num]
    int mPlayingNISList;                                  // 0x550 eNISList; keNISList_Num none
    int mNumFramesNoSkip;                                 // 0x554 the skip button does nothing until it is 0
    tResourceID* mpAnchorTableDB[kMAX_SECTIONS];          // 0x558 each section's objects that scripts are placed by
    int mNumAsyncs;                                       // 0x620
    tNISList* mpIdleLists;                                // 0x624 [kNumIdleLists]
    tSSXScriptBankInfo mScriptDataBanks[kNumScriptBanks]; // 0x628
    char unk_6C8[0x8];
    cScriptObjCameraManager mObjectCameraManager[2];      // 0x6D0 one a view
    cScriptObjGS mObjectGameState;                        // 0x910
    cScriptObjEvent mObjectEvent;                         // 0x92C
    cScriptAnimBankManager mAnimationBankManager;         // 0xA28
    cScriptSoundBankManager mSoundBankManager;            // 0xA38
    int mCurrAttachingBankNum;                            // 0xA48 for OnAttachData
    char unk_A4C[0x4];

    cSSXScriptEngine();
    virtual ~cSSXScriptEngine();
    void InitOnce();
    void DeInitOnce();
    void Load();
    void Purge();
    void Init();
    void DeInit();
    virtual void Update();
    void UpdateLoad();
    void Render();
    void Restart();
    void AttachAnchorDataTable(int worldSectionID, const char* pData);
    void DetachAnchorDataTable(int worldSectionID);
    void ForceEndScriptsAll();
    virtual bool ForcePlayUpdate(int requestHandle);
    void AsyncLoadTrack();
    void PurgeTrack();
    bool IsLoadTrackComplete();
    bool IsPauseMenuAllowed();
    void DisallowNISListSkip(int numFrames);

    // The lists. The scripts' riders are indexes into cAI::Riders, -1 none; the control bits are eNISControlBits.
    void SetNISListViewIndex(int viewIndex);
    void AddToNISListByVideoCategory(eNISList nisList, eNISVideoCategory category, int scriptControlBits);
    void AddToNISListByScriptCategory(eNISList nisList, eSSXScriptCategory scriptCategory, int scriptControlBits,
                                      bool selectScriptNow, int mainCharAIIndex, int supportChar0AIIndex,
                                      int supportChar1AIIndex);
    void AddToNISListByScriptIndex(eNISList nisList, int scriptIndex, int scriptControlBits, int mainCharAIIndex,
                                   int supportChar0AIIndex, int supportChar1AIIndex);
    void AddToNISListByScriptHashID(eNISList nisList, unsigned int scriptHashID, int scriptControlBits,
                                    int mainCharAIIndex, int supportChar0AIIndex, int supportChar1AIIndex);
    eNISListState ReadyNISList(eNISList nisList);
    eNISListState PlayNISList(eNISList nisList, bool startWithTransitionIn, bool forceUpdate);
    bool TransferNISList(eNISList destNISList, eNISList sourceNISList);
    void PauseNISList(eNISList nisList, bool isPaused);
    eNISListState SkipNISListScripts(eNISList nisList, int numScriptsToSkip, bool doTransition);
    void ResetNISList(eNISList nisList);
    void ResetNISListAll();
    eSSXScriptCategory GetNISListScriptCategory(eNISList nisList, int listIndex);
    eNISVideoCategory GetNISListVideoCategory(eNISList nisList, int listIndex);
    int GetNISListScriptIndex(eNISList nisList, int listIndex);
    eNISListState GetNISListState(eNISList nisList);
    eNISListStatePlay GetNISListPlayState(eNISList nisList);
    int GetNISListLength(eNISList nisList);
    bool IsNISListNextScriptReady(eNISList nisList);
    bool IsActiveNISInTransition();
    bool IsActiveNISSkippable();
    bool IsNISActive();
    int GetActiveNIS();
    bool IsPlayingNISListPlayer(cScriptPlayerMain* pScriptPlayerMain);
    void AddToIdleListByScriptCategory(int viewportIndex, eSSXScriptCategory scriptCategory, bool playInLoop,
                                       int mainCharAIIndex, int supportChar0AIIndex, int supportChar1AIIndex);
    eNISListState ReadyIdleList(int viewportIndex, bool playOnReady);
    eNISListState PlayIdleList(int viewportIndex);
    void ResetIdleList(int viewportIndex);
    void ResetIdleListAll();
    eNISListState GetIdleListState(int viewportIndex);

    // Requests: a script that is wanted, loaded or not. Each returns the request's handle, -1 for none.
    int RequestScriptByCategory(eSSXScriptCategory category, int mainCharAIIndex, int supportChar0AIIndex,
                                int supportChar1AIIndex);
    int RequestScriptByIndex(int scriptIndex, int mainCharAIIndex, int supportChar0AIIndex, int supportChar1AIIndex);
    int RequestScriptByHashID(unsigned int hashID, int mainCharAIIndex, int supportChar0AIIndex,
                              int supportChar1AIIndex);
    eScriptRequestState PlayRequestScript(int viewIndex, int requestHandle, bool autoRecycle, bool loop);
    int SelectScriptFromCategory(eSSXScriptCategory category, int mainCharAIIndex, int supportChar0AIIndex,
                                 int supportChar1AIIndex);

    virtual int AddObject(cScriptObject* pObject);
    virtual bool RemoveObject(int objID);
    virtual bool IsObjInUseByPlayer(int objID, int playerID);

    void* GetAnimationBankInfo(int scriptBankNum);
    void* GetSoundBankInfo(int scriptBankNum);
    cRider* GetSubjectRider(int subjectType, cScriptPlayerMain* pPlayer);     // an eSSXScriptSubject
    void GetAnchorOrientation(int anchorType, cScriptPlayerMain* pPlayer, t4Vector& basePos, float& baseRotX,
                              float& baseRotY, float& baseRotZ);
    cTransitionObj* MakeTransitionObject(int transitionType, int transitionColour);
    tSSXScriptSetupInfo* GetScriptSetupInfo(cScriptPlayerMain* pPlayer);
    int GetTransportWorldSectionID();

    virtual void OnInSeqPlay(cScriptPlayerMain* pPlayer);
    virtual void OnInSeqUpdate(cScriptPlayerMain* pPlayer, float currFrame, float frameDelta);
    virtual void OnInSeqPlayStopping(cScriptPlayerMain* pPlayer);
    virtual void OnInSeqStop(cScriptPlayerMain* pPlayer);

    void PlayTransportSequence(bool isGondolaSequence, bool doLeave);
    bool EndTransportSequence();
    bool IsInTransportSequence();
    void AppendStartSequence(eNISStartSituation situation);
    void AppendEndEventSequence();

    virtual bool OnDataUnavailable(int scriptDataIndex);
    virtual void OnPendingDataCancelled(int scriptDataIndex);
    virtual void OnScriptDataReleased(int scriptDataIndex);
    virtual void OnAttachData(const char* pName, void* pData, int dataSize, void*& pUserData1, void*& pUserData2);
    virtual void OnDetachData(void* pData, int dataSize, void* pUserData1, void* pUserData2);
    virtual void OnStartScript(cScriptPlayerMain* pPlayer, int scriptIndex, void* pUserData);
    virtual void OnReleaseRequest(int requestHandle, void* pUserData);

    const tSSXHiveScriptFilter* GetScriptFromCategory(eSSXScriptCategory category, int mainCharAIIndex,
                                                      int supportChar0AIIndex, int supportChar1AIIndex);

    // The banks. With pMem the file goes there; without, the engine allocates it.
    void SyncLoadScriptBank(int bankNum, const char* pFilename, int memFlags, int dataIdentifier, char* pMem,
                            int memSize);
    void AsyncLoadScriptBank(int bankNum, const char* pFilename, int memFlags, int dataIdentifier, char* pMem,
                             int memSize);
    void PurgeScriptBank(int bankNum);
    void CancelAsyncLoadScriptBank(int bankNum, int dataIdentifier);
    int GetNextAvailableAsyncBankID();
    int GetBankNumberByDataIdentifier(int dataIdentifier, int startBankNum);
    void ProcessAsyncLoadScriptBankComplete(int asyncHandle);
    void ProcessAsyncLoadTrackTableComplete(int asyncHandle);
    bool IsBankLoading(int bankNum);
    bool IsBankAvailable(int bankNum);

    void FillOrientationFromStartPointInfo(cRider* pRider, t4Vector& basePos, float& baseRotX, float& baseRotY,
                                           float& baseRotZ);
    void FillOrientationFromRiderOrientationInfo(cRider* pRider, t4Vector& basePos, float& baseRotX, float& baseRotY,
                                                 float& baseRotZ);
    // overrideSectionID: whose anchor table; kMAX_SECTIONS the current course's.
    void FillOrientationFromObjectOrientationInfo(int objectType, t4Vector& basePos, float& baseRotX, float& baseRotY,
                                                  float& baseRotZ, eBESectionID overrideSectionID,
                                                  t4Vector* pBaseOffset);
    tSSXScriptSetupInfo* AllocScriptSetupInfo();
    void ReleaseScriptSetupInfo(tSSXScriptSetupInfo* pSetupInfo);
    void BuildCharacterBitRoleArray(int* pCharBitRoleArray, int mainCharAIIndex, int supportChar0AIIndex,
                                    int supportChar1AIIndex);
    void ClearNISPlayListState();

    static int locationSectionTable[] __asm__("cSSXScriptEngine_locationSectionTable"); // eBESectionID by course
    static cSSXScriptEngine* mpScriptEngine __asm__("cSSXScriptEngine_mpScriptEngine");
};

#ifndef SCRIPTER_ALL_IN_ONE_SCRIPTER // which has retail's copies of these
inline bool cSSXScriptEngine::IsNISActive() { return mPlayingNISList != keNISList_Num; }
inline int cSSXScriptEngine::GetActiveNIS() { return mPlayingNISList; }

inline bool cSSXScriptEngine::IsBankAvailable(int bankNum)
{
    return mScriptDataBanks[bankNum].asyncHandle == 0 && mScriptDataBanks[bankNum].dataBankHandle == 0;
}
#endif

CHECK_OFFSET(cSSXScriptEngine, mpMasterTableHeader, 0x52C);
CHECK_OFFSET(cSSXScriptEngine, mpMasterTable, 0x530);
CHECK_OFFSET(cSSXScriptEngine, mpMasterTableDebug, 0x534);
CHECK_OFFSET(cSSXScriptEngine, mFilterTableAsyncHandle, 0x538);
CHECK_OFFSET(cSSXScriptEngine, mpFilterTableHeader, 0x53C);
CHECK_OFFSET(cSSXScriptEngine, mpCategoryFilterTable, 0x540);
CHECK_OFFSET(cSSXScriptEngine, mpSetupInfoHeap, 0x544);
CHECK_OFFSET(cSSXScriptEngine, mpSetupInfoUnused, 0x548);
CHECK_OFFSET(cSSXScriptEngine, mpNISLists, 0x54C);
CHECK_OFFSET(cSSXScriptEngine, mPlayingNISList, 0x550);
CHECK_OFFSET(cSSXScriptEngine, mNumFramesNoSkip, 0x554);
CHECK_OFFSET(cSSXScriptEngine, mpAnchorTableDB, 0x558);
CHECK_OFFSET(cSSXScriptEngine, mNumAsyncs, 0x620);
CHECK_OFFSET(cSSXScriptEngine, mpIdleLists, 0x624);
CHECK_OFFSET(cSSXScriptEngine, mScriptDataBanks, 0x628);
CHECK_OFFSET(cSSXScriptEngine, unk_6C8, 0x6C8);
CHECK_OFFSET(cSSXScriptEngine, mObjectCameraManager, 0x6D0);
CHECK_OFFSET(cSSXScriptEngine, mObjectGameState, 0x910);
CHECK_OFFSET(cSSXScriptEngine, mObjectEvent, 0x92C);
CHECK_OFFSET(cSSXScriptEngine, mAnimationBankManager, 0xA28);
CHECK_OFFSET(cSSXScriptEngine, mSoundBankManager, 0xA38);
CHECK_OFFSET(cSSXScriptEngine, mCurrAttachingBankNum, 0xA48);
CHECK_OFFSET(cSSXScriptEngine, unk_A4C, 0xA4C);
CHECK_SIZE(cSSXScriptEngine, 0xA50);

RETAIL_VTABLE_ALIAS("_vt$16cSSXScriptEngine", "cSSXScriptEngine_vtbl")
RETAIL_VTABLE_ALIAS("_vt$16cSSXScriptEngine$10cInSeqComm", "cSSXScriptEngine_cInSeqComm_vtbl")
RETAIL_VTABLE_ALIAS("_vt$16cSSXScriptEngine$10cVidEngine", "cSSXScriptEngine_cVidEngine_vtbl")
RETAIL_VTABLE_ALIAS("_vt$16cSSXScriptEngine$12cDataManager", "cSSXScriptEngine_cDataManager_vtbl")

extern cSSXScriptEngine* ScriptEngine;

extern int kCharacterMappingTable[];            // a character's bit, by eCharacterID

#endif /* SCRIPTER_SSXSCRIPTENGINE_H */
