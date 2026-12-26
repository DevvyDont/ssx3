#ifndef SCRIPTER_NISLIST_H
#define SCRIPTER_NISLIST_H

// tNISList: a queue of NISs ("non-interactive sequences", the cut scenes): scripts and videos that play one after the
// other, with a transition between them. The script engine has four (cSSXScriptEngine::mpNISLists, mpIdleLists).
//
// The head of mList is the one that plays. The next one that can play is requested ahead of time
// (mNextPendingScriptIndex); if it is not loaded when the head ends, the list pauses until it is.
//
// The names are EA's, from SSX On Tour's debug data. Where the layout comes from: docs/classes/ssxscriptengine.md.

#include "layout.h"
#include "scripter/circularbuffer.h"
#include "scripter/nislistid.h"
#include "scripter/ssxscriptcategory.h"
#include "bx/memory.h"

struct cSSXScriptEngine;
struct cScriptPlayerMain;

// tNISListEntry::controlBits (names ours, after what tNISList does with each).
enum eNISControlBits {
    kNISControl_Skippable = 1,      // the skip button ends it
    kNISControl_SkipInherit = 2,    // it is skipped with the one before
    kNISControl_PauseMenu = 4,      // the pause menu may open
    kNISControl_Loop = 8
};

// The videos a list can play; their file names and transitions are in nislist.cpp's tables.
struct tVideoDB {
    const char* pFileName;          // 0x00
    int transitionOut;              // 0x04 eScriptTransition
    int transitionColour;           // 0x08 eScriptTransitionColour
    float transitionOutTime;        // 0x0C seconds
    int musicEventStart;            // 0x10
    int musicEventSkip;             // 0x14 when it is cut short (-1 none)
    int musicEventEnd;              // 0x18 when it plays to its end (-1 none)
};

CHECK_OFFSET(tVideoDB, pFileName, 0x00);
CHECK_OFFSET(tVideoDB, transitionOut, 0x04);
CHECK_OFFSET(tVideoDB, transitionColour, 0x08);
CHECK_OFFSET(tVideoDB, transitionOutTime, 0x0C);
CHECK_OFFSET(tVideoDB, musicEventStart, 0x10);
CHECK_OFFSET(tVideoDB, musicEventSkip, 0x14);
CHECK_OFFSET(tVideoDB, musicEventEnd, 0x18);
CHECK_SIZE(tVideoDB, 0x1C);

enum eNISListState {
    keNISListState_Idle = 0,
    keNISListState_Loading = 1,
    keNISListState_Ready = 2,
    keNISListState_Playing = 3
};

enum eNISListStatePlay {
    keNISListStatePlay_Stopped = 0,
    keNISListStatePlay_PlayOnce = 1,
    keNISListStatePlay_PlayLoop = 2,
    keNISListStatePlay_Paused = 3,
    keNISListStatePlay_GoingToNext = 4,
    keNISListStatePlay_GoingToStop = 5
};

struct tNISList {
    enum ePlayOnReady {
        kePlayOnReady_No = 0,
        kePlayOnReady_YesWithTransitionIn = 1,
        kePlayOnReady_YesWithNoTransition = 2
    };

    cSSXScriptEngine* mpNISEngine;      // 0x000
    bool32 mIsCutSceneHandler;          // 0x004 it has the screen: letterbox, transitions, no HUD (not the idle lists)
    int mViewIndex;                     // 0x008
    cCircularBuffer mList;              // 0x00C
    eNISListState mState;               // 0x0A4
    bool32 mPausedOnNextScriptLoading;  // 0x0A8
    bool32 mIsStartTransition;          // 0x0AC the transition runs into the head, not out of it
    bool32 mInScriptTransition;         // 0x0B0
    int mPlayOnReady;                   // 0x0B4 ePlayOnReady
    int mTransitionWaitFrames;          // 0x0B8 until the transition covers the screen and the next one may start
    int mNextPendingScriptIndex;        // 0x0BC the requested next one's place in mList, -1 none
    int mNumScriptsToSkipInProgress;    // 0x0C0
    int mNumPause;                      // 0x0C4
    int mDoSkip;                        // 0x0C8 frames until the skip is done

    tNISList();
    ~tNISList();
    bool AddByVideoCategory(eNISVideoCategory category, int scriptControlBits);
    bool AddByScriptCategory(eSSXScriptCategory scriptCategory, int scriptControlBits, bool selectScriptNow,
                             int aiCharIndexMain, int aiCharIndexSupport0, int aiCharIndexSupport1);
    bool AddByScriptIndex(int scriptIndex, int scriptControlBits, int aiCharIndexMain, int aiCharIndexSupport0,
                          int aiCharIndexSupport1);
    bool TransferFromNISList(tNISList* pSourceList);
    eNISListState ReadyList(ePlayOnReady playOnReady);
    eNISListState Play(bool startWithTransitionIn, bool forceUpdate);
    void Pause(bool pauseList);
    eNISListState SkipForward(int numScriptsToSkip, bool doTransition);
    void Reset(bool resetTransition);
    eSSXScriptCategory GetScriptCategory(int listIndex);
    eNISVideoCategory GetVideoCategory(int listIndex);
    int GetScriptIndex(int listIndex);
    cScriptPlayerMain* GetScriptPlayer(int listIndex);
    eNISListState GetState();
    eNISListStatePlay GetPlayState();
    int GetLength();
    void Update();
    void DoSkip();
    bool IsSkipAllowed();
    bool IsPauseMenuAllowed();
    bool IsPendingScriptReady();
    bool IsListFull();
    bool IsPlayingScriptOwner(cScriptPlayerMain* pPlayer);
    bool IsPlayingVideo();
    bool IsPausedPendingNextScript();
    bool IsInTransition();
    void OnScriptPlay(int requestHandle, cScriptPlayerMain* pPlayer);
    void OnScriptUpdate(int requestHandle, cScriptPlayerMain* pPlayer, float currFrame, float frameDelta);
    void OnScriptStopping(int requestHandle, cScriptPlayerMain* pPlayer);
    void OnScriptStop(int requestHandle, cScriptPlayerMain* pPlayer);
    int SetupNextScript(int startSearchIndex, bool ignoreSkipInheritScripts);
    void RemoveFromHead(int numToRemove);
    void WaitOnPendingNextScript();
    void CheckOnLoading();
    void PlayNextScriptOnAvailable();
    void PlayNextScript();
    bool DoTransitionToNext();
    void DoPause(bool pauseList, bool isPauseOnLoading);
    bool IsVideo(tNISListEntry* pEntry);
    const tVideoDB* GetVideoDBRecord(tNISListEntry* pEntry);

    static void operator delete(void* p) { operator_delete((int*)p); }
    static void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
    static void operator delete[](void* p) { cMemMan_free(p); }
};

CHECK_OFFSET(tNISList, mpNISEngine, 0x000);
CHECK_OFFSET(tNISList, mIsCutSceneHandler, 0x004);
CHECK_OFFSET(tNISList, mViewIndex, 0x008);
CHECK_OFFSET(tNISList, mList, 0x00C);
CHECK_OFFSET(tNISList, mState, 0x0A4);
CHECK_OFFSET(tNISList, mPausedOnNextScriptLoading, 0x0A8);
CHECK_OFFSET(tNISList, mIsStartTransition, 0x0AC);
CHECK_OFFSET(tNISList, mInScriptTransition, 0x0B0);
CHECK_OFFSET(tNISList, mPlayOnReady, 0x0B4);
CHECK_OFFSET(tNISList, mTransitionWaitFrames, 0x0B8);
CHECK_OFFSET(tNISList, mNextPendingScriptIndex, 0x0BC);
CHECK_OFFSET(tNISList, mNumScriptsToSkipInProgress, 0x0C0);
CHECK_OFFSET(tNISList, mNumPause, 0x0C4);
CHECK_OFFSET(tNISList, mDoSkip, 0x0C8);
CHECK_SIZE(tNISList, 0xCC);

#endif /* SCRIPTER_NISLIST_H */
