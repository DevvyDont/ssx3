#include "common.h"
#include "scripter/nislist.h"

#include "be/be.h"
#include "be/beintoption.h"
#include "bx/bxutil.h"
#include "inseq/scriptplayermain.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "scripter/scriptdbobject.h"
#include "scripter/scriptobjtransition.h"
#include "scripter/ssxscriptengine.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "visualfx/cutscenetransitionman.h"
#include "visualfx/renderstateman.h"
#include "visualfx/transitionman.h"

//100%
INCLUDE_ASM("scripter/nislist", __8tNISList);
#ifdef SKIP_ASM
tNISList::tNISList()
{
    mList.Reset();
    mNextPendingScriptIndex = -1;
    mIsCutSceneHandler = true;
    mState = keNISListState_Idle;
    mPausedOnNextScriptLoading = false;
    mDoSkip = 0;
    mInScriptTransition = false;
    mIsStartTransition = false;
    mTransitionWaitFrames = 0;
    mNumScriptsToSkipInProgress = 0;
    mNumPause = 0;
    mpNISEngine = 0;
    mPlayOnReady = kePlayOnReady_No;
    mViewIndex = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", _$_8tNISList);
#ifdef SKIP_ASM
tNISList::~tNISList()
{
    Reset(true);
    mpNISEngine = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", AddByVideoCategory__8tNISList17eNISVideoCategoryi);
#ifdef SKIP_ASM
// Asks for the head's script player without a look whether the head is a video, unlike the two functions below.
bool tNISList::AddByVideoCategory(eNISVideoCategory category, int scriptControlBits)
{
    if (mList.IsFull()) return false;
    tNISListEntry entry;
    entry.category = category;
    entry.scriptIndex = -1;
    entry.controlBits = scriptControlBits;
    entry.scriptHandle = -1;
    entry.aiCharIndexMain = -1;
    entry.aiCharIndexSupport0 = -1;
    entry.aiCharIndexSupport1 = -1;
    mList.AddToTail(entry);
    if (mState != keNISListState_Idle && mNextPendingScriptIndex < 0) {
        mNextPendingScriptIndex = SetupNextScript(mList.GetNumEntries() - 1, false);
        if (mState == keNISListState_Playing) {
            bool isEnding = mpNISEngine->GetRequestPlayerByReqHandle(mList[0].scriptHandle)->mPlayState
                == keScriptPlayState_PlayEnding;
            if (isEnding) WaitOnPendingNextScript();
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", AddByScriptCategory__8tNISList18eSSXScriptCategoryibiii);
#ifdef SKIP_ASM
// The script is chosen now with selectScriptNow, else when it is due.
bool tNISList::AddByScriptCategory(eSSXScriptCategory scriptCategory, int scriptControlBits, bool selectScriptNow,
                                   int aiCharIndexMain, int aiCharIndexSupport0, int aiCharIndexSupport1)
{
    if (mList.IsFull()) return false;
    tNISListEntry entry;
    entry.category = scriptCategory;
    entry.scriptIndex = -1;
    entry.controlBits = scriptControlBits;
    entry.scriptHandle = -1;
    entry.aiCharIndexMain = aiCharIndexMain;
    entry.aiCharIndexSupport0 = aiCharIndexSupport0;
    entry.aiCharIndexSupport1 = aiCharIndexSupport1;
    if (selectScriptNow) {
        int scriptIndex = mpNISEngine->SelectScriptFromCategory(scriptCategory, aiCharIndexMain, aiCharIndexSupport0,
                                                                aiCharIndexSupport1);
        if (scriptIndex < 0) return false;
        entry.scriptIndex = scriptIndex;
    }
    mList.AddToTail(entry);
    if (mState != keNISListState_Idle && mNextPendingScriptIndex < 0) {
        mNextPendingScriptIndex = SetupNextScript(mList.GetNumEntries() - 1, false);
        if (mState == keNISListState_Playing) {
            bool isEnding;
            if (!IsVideo(&mList[0])) {
                isEnding = mpNISEngine->GetRequestPlayerByReqHandle(mList[0].scriptHandle)->mPlayState
                    == keScriptPlayState_PlayEnding;
            } else {
                isEnding = mpNISEngine->IsVideoOnLastFrame();
            }
            if (isEnding) WaitOnPendingNextScript();
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", AddByScriptIndex__8tNISListiiiii);
#ifdef SKIP_ASM
bool tNISList::AddByScriptIndex(int scriptIndex, int scriptControlBits, int aiCharIndexMain, int aiCharIndexSupport0,
                                int aiCharIndexSupport1)
{
    if (mList.IsFull()) return false;
    tNISListEntry entry;
    entry.category = keSSXScriptCategory_Num;
    entry.scriptHandle = -1;
    entry.controlBits = scriptControlBits;
    entry.scriptIndex = scriptIndex;
    entry.aiCharIndexMain = aiCharIndexMain;
    entry.aiCharIndexSupport0 = aiCharIndexSupport0;
    entry.aiCharIndexSupport1 = aiCharIndexSupport1;
    mList.AddToTail(entry);
    if (mState != keNISListState_Idle && mNextPendingScriptIndex < 0) {
        mNextPendingScriptIndex = SetupNextScript(mList.GetNumEntries() - 1, false);
        if (mState == keNISListState_Playing) {
            bool isEnding;
            if (!IsVideo(&mList[0])) {
                isEnding = mpNISEngine->GetRequestPlayerByReqHandle(mList[0].scriptHandle)->mPlayState
                    == keScriptPlayState_PlayEnding;
            } else {
                isEnding = mpNISEngine->IsVideoOnLastFrame();
            }
            if (isEnding) WaitOnPendingNextScript();
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", TransferFromNISList__8tNISListP8tNISList);
#ifdef SKIP_ASM
bool tNISList::TransferFromNISList(tNISList* pSourceList)
{
    tNISListEntry entry;
    int numEntries = mList.GetNumEntries();
    if (pSourceList->mState == keNISListState_Playing) return false;
    if (pSourceList->mList.GetNumEntries() != 0) {
        while (pSourceList->mList.RemoveFromHead(&entry)) mList.AddToTail(entry);
        pSourceList->Reset(true);
        if (mState != keNISListState_Idle && mNextPendingScriptIndex < 0) {
            mNextPendingScriptIndex = SetupNextScript(numEntries, false);
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", ReadyList__8tNISListQ28tNISList12ePlayOnReady);
#ifdef SKIP_ASM
// Requests the first entry that can play and drops those before it. Then it looks for the next one from the old index
// on, although the list has just moved up: it misses entries when the first was not at the head.
eNISListState tNISList::ReadyList(ePlayOnReady playOnReady)
{
    if (mState == keNISListState_Loading) CheckOnLoading();
    if (mState != keNISListState_Idle) return mState;
    mPlayOnReady = playOnReady;
    if (mList.GetNumEntries() == 0) return keNISListState_Idle;
    int first = SetupNextScript(0, false);
    if (first < 0) {
        Reset(true);
        return mState;
    }
    RemoveFromHead(first);
    tNISListEntry& head = mList[0];
    if (!IsVideo(&head)) {
        if (mpNISEngine->GetRequestState(head.scriptHandle) == keScriptRequestState_DataPending) {
            mState = keNISListState_Loading;
        } else {
            mState = keNISListState_Ready;
        }
    } else {
        if (head.scriptHandle < 0) {
            mState = keNISListState_Loading;
        } else {
            mState = keNISListState_Ready;
        }
    }
    mNextPendingScriptIndex = SetupNextScript(first + 1, false);
    return mState;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", Play__8tNISListbT1);
#ifdef SKIP_ASM
// Plays the head, if it is loaded. The script's transition covers the screen first (with startWithTransitionIn), holds,
// and opens on the script, which stays paused until then. forceUpdate shows its first frame at once.
eNISListState tNISList::Play(bool startWithTransitionIn, bool forceUpdate)
{
    if (mState == keNISListState_Loading) CheckOnLoading();
    if (mState != keNISListState_Ready) return mState;
    tNISListEntry& head = mList[0];
    mState = keNISListState_Playing;
    cUIState* hudState = SSXApp->Game->UI->mStateStack.findState(GetHashValue32("hud"));
    if (hudState != 0) hudState->handleEvent(0, 0);
    if (!IsVideo(&head)) {
        mpNISEngine->PlayRequestScript(mViewIndex, head.scriptHandle, false,
                                       (head.controlBits & kNISControl_Loop) != 0);
        if (mIsCutSceneHandler) {
            cTransitionMan* transitionMan = SSXApp->Game->getTransitionMan(0);
            if (transitionMan->mbPlayingTransition) transitionMan->EndTransition();
            int fadeToFrames = 0;
            int holdFrames = 0;
            float cutSceneTime = 0.0f;
            tSSXScriptHeader* header = GetSSXScriptHeader(mpNISEngine->GetRequestPlayerByReqHandle(head.scriptHandle));
            if (startWithTransitionIn) {
                fadeToFrames = header->startFadeToTransitionFrames;
                holdFrames = header->startHoldTransitionFrames;
            }
            mTransitionWaitFrames = 0;
            if (fadeToFrames + holdFrames + header->startFadeFromTransitionFrames > 0) {
                if (header->startTransitionType != keScriptTransition_CrossFade) {
                    cTransitionObj* transitionIn = mpNISEngine->MakeTransitionObject(header->startTransitionType,
                                                                                     header->startTransitionColour);
                    if (transitionIn != 0) {
                        cTransitionObj* transitionOut = mpNISEngine->MakeTransitionObject(
                            header->startTransitionType, header->startTransitionColour);
                        float inTime = fadeToFrames * (1.0f / 60.0f);
                        transitionMan->StartTransition(eTransitionInitiator_NIS, transitionIn, transitionOut, inTime,
                                                       holdFrames * (1.0f / 60.0f),
                                                       header->startFadeFromTransitionFrames * (1.0f / 60.0f), false,
                                                       0);
                        cutSceneTime = inTime;
                        mTransitionWaitFrames = fadeToFrames + holdFrames;
                    }
                } else if (fadeToFrames != 0) {
                    cTransitionObj* transition = ScriptEngine->MakeTransitionObject(keScriptTransition_CrossFade,
                                                                                    header->startTransitionColour);
                    float time = fadeToFrames * (1.0f / 60.0f);
                    transitionMan->StartTransitionScreenGrab(eTransitionInitiator_NIS, transition, time, 0);
                    cutSceneTime = time;
                }
                if (mTransitionWaitFrames > 0) {
                    forceUpdate = false;
                    mpNISEngine->PauseScript(head.scriptHandle);
                    mIsStartTransition = true;
                    mInScriptTransition = true;
                }
            }
            if (cutSceneTime <= 0.0f) cutSceneTime = 0.5f;
            SSXApp->Game->CutSceneTransitionMan->StartCutScene(cutSceneTime);
        }
        if (forceUpdate) mpNISEngine->ForcePlayUpdate(head.scriptHandle);
    } else {
        if (mIsCutSceneHandler) SSXApp->Game->CutSceneTransitionMan->ForceToCutSceneMode();
        mpNISEngine->PlayVideo();
        if (forceUpdate) mpNISEngine->UpdateVideo();
    }
    return mState;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", Pause__8tNISListb);
#ifdef SKIP_ASM
void tNISList::Pause(bool pauseList)
{
    DoPause(pauseList, false);
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", SkipForward__8tNISListib);
#ifdef SKIP_ASM
// A list that plays goes on to the entry when that is loaded; with doTransition through the transition between the two.
// A loaded video has handle 0, so one that is skipped here keeps running; DoSkip and RemoveFromHead test for >= 0.
eNISListState tNISList::SkipForward(int numScriptsToSkip, bool doTransition)
{
    int target = numScriptsToSkip + mNumScriptsToSkipInProgress;
    if (target == mNumScriptsToSkipInProgress) return mState;
    if (target < mNextPendingScriptIndex) target = mNextPendingScriptIndex;
    int numEntries = mList.GetNumEntries();
    if (mState != keNISListState_Playing) {
        mNumScriptsToSkipInProgress = 0;
        if (target < numEntries) {
            RemoveFromHead(target);
            eNISListState oldState = mState;
            mNextPendingScriptIndex = -1;
            mState = keNISListState_Idle;
            if (oldState != keNISListState_Idle) ReadyList((ePlayOnReady)mPlayOnReady);
            return mState;
        }
        goto reset;
    }
    mNumScriptsToSkipInProgress = target;
    if (mNextPendingScriptIndex > 0 && mNextPendingScriptIndex < target) {
        tNISListEntry& pending = mList[mNextPendingScriptIndex];
        if (!IsVideo(&pending)) {
            mpNISEngine->ReleaseRequest(pending.scriptHandle);
        } else if (pending.scriptHandle != 0) {
            mpNISEngine->ResetVideoEngine();
        }
        pending.scriptHandle = -1;
        mNextPendingScriptIndex = -1;
        if (mPausedOnNextScriptLoading) DoPause(false, true);
        mNextPendingScriptIndex = SetupNextScript(target, false);
    }
    if (!mPausedOnNextScriptLoading) {
        if (!doTransition || !DoTransitionToNext()) {
            if (mNextPendingScriptIndex < 0) goto reset;
            PlayNextScriptOnAvailable();
        }
    }
    return mState;
reset:
    Reset(true);
    return mState;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", Reset__8tNISListb);
#ifdef SKIP_ASM
// Empties the list. If it was playing, the HUD comes back; with resetTransition the letterbox and the transition go at
// once.
void tNISList::Reset(bool resetTransition)
{
    if (mPausedOnNextScriptLoading) DoPause(false, true);
    if (mNumPause != 0) {
        mNumPause = 1;
        DoPause(false, false);
    }
    if (mIsCutSceneHandler && mState == keNISListState_Playing) {
        cCutSceneTransitionMan* cutSceneMan = SSXApp->Game->CutSceneTransitionMan;
        if (resetTransition) {
            cutSceneMan->ForceToRegularMode();
            if (mInScriptTransition) SSXApp->Game->getTransitionMan(0)->EndTransition();
        }
        cUIState* hudState = SSXApp->Game->UI->mStateStack.findState(GetHashValue32("hud"));
        if (hudState != 0) hudState->handleEvent(1, 0);
    }
    RemoveFromHead(cCircularBuffer::kNumEntries);
    mNextPendingScriptIndex = -1;
    mState = keNISListState_Idle;
    mDoSkip = 0;
    mInScriptTransition = false;
    mTransitionWaitFrames = 0;
    mIsStartTransition = false;
    mNumScriptsToSkipInProgress = 0;
    mNumPause = 0;
    mPlayOnReady = kePlayOnReady_No;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", GetScriptCategory__8tNISListi);
#ifdef SKIP_ASM
eSSXScriptCategory tNISList::GetScriptCategory(int listIndex)
{
    if (listIndex < mList.GetNumEntries() && mList[listIndex].category < keSSXScriptCategory_Num) {
        return (eSSXScriptCategory)mList[listIndex].category;
    }
    return keSSXScriptCategory_Num;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", GetVideoCategory__8tNISListi);
#ifdef SKIP_ASM
eNISVideoCategory tNISList::GetVideoCategory(int listIndex)
{
    if (listIndex < mList.GetNumEntries() && mList[listIndex].category >= keNISVideoCategory_WCStart) {
        return (eNISVideoCategory)mList[listIndex].category;
    }
    return keNISVideoCategory_Num;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", GetScriptIndex__8tNISListi);
#ifdef SKIP_ASM
int tNISList::GetScriptIndex(int listIndex)
{
    if (listIndex >= mList.GetNumEntries()) return -1;
    tNISListEntry& entry = mList[listIndex];
    if (IsVideo(&entry)) return -1;
    if (entry.scriptIndex >= 0) return entry.scriptIndex;
    if (entry.scriptHandle >= 0) return mpNISEngine->GetRequestScriptIndex(entry.scriptHandle);
    return -1;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", GetScriptPlayer__8tNISListi);
#ifdef SKIP_ASM
cScriptPlayerMain* tNISList::GetScriptPlayer(int listIndex)
{
    if (listIndex < mList.GetNumEntries()) {
        tNISListEntry& entry = mList[listIndex];
        if (!IsVideo(&entry) && entry.scriptHandle >= 0) {
            return mpNISEngine->GetRequestPlayerByReqHandle(entry.scriptHandle);
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", GetState__8tNISList);
#ifdef SKIP_ASM
eNISListState tNISList::GetState()
{
    if (mState == keNISListState_Loading) CheckOnLoading();
    return mState;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", GetPlayState__8tNISList);
#ifdef SKIP_ASM
eNISListStatePlay tNISList::GetPlayState()
{
    if (mState != keNISListState_Playing) return keNISListStatePlay_Stopped;
    if (mNumPause != 0) return keNISListStatePlay_Paused;
    if (mDoSkip == 0) {
        if (mList[0].controlBits & kNISControl_Loop) {
            if (!mInScriptTransition || mTransitionWaitFrames - 1 > 0) return keNISListStatePlay_PlayLoop;
        } else if (!mpNISEngine->IsRequestPlaybackEnding(mList[0].scriptHandle)) {
            return keNISListStatePlay_PlayOnce;
        }
    }
    return mNextPendingScriptIndex < 0 ? keNISListStatePlay_GoingToStop : keNISListStatePlay_GoingToNext;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", GetLength__8tNISList);
#ifdef SKIP_ASM
int tNISList::GetLength()
{
    return mList.GetNumEntries();
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", Update__8tNISList);
#ifdef SKIP_ASM
void tNISList::Update()
{
    if (mState == keNISListState_Loading) {
        CheckOnLoading();
        return;
    }
    if (mState == keNISListState_Ready && mPlayOnReady != kePlayOnReady_No) {
        Play(mPlayOnReady == kePlayOnReady_YesWithTransitionIn, false);
        mPlayOnReady = kePlayOnReady_No;
    }
    if (mState != keNISListState_Playing) return;
    if (mNumPause != 0) return;
    if (mInScriptTransition) {
        tNISListEntry& head = mList[0];
        cTransitionMan* transitionMan = SSXApp->Game->getTransitionMan(0);
        if (mTransitionWaitFrames != 0 && --mTransitionWaitFrames == 0) {
            if (!mIsStartTransition) {
                PlayNextScriptOnAvailable();
                return;
            }
            if (!IsVideo(&head)) {
                mpNISEngine->ResumeScript(head.scriptHandle);
            } else {
                mpNISEngine->PlayVideo();
            }
        }
        if (!transitionMan->mbPlayingTransition && mTransitionWaitFrames == 0) {
            mIsStartTransition = false;
            mInScriptTransition = false;
        }
    }
    if (mPausedOnNextScriptLoading) {
        tNISListEntry& pending = mList[mNextPendingScriptIndex];
        bool isReady;
        if (!IsVideo(&pending)) {
            isReady = mpNISEngine->GetRequestState(mList[mNextPendingScriptIndex].scriptHandle)
                == keScriptRequestState_Ready;
        } else {
            isReady = pending.scriptHandle >= 0;
        }
        if (isReady) {
            DoPause(false, true);
            PlayNextScript();
        }
        return;
    }
    if (mDoSkip != 0 && --mDoSkip == 0) {
        if (mInScriptTransition) {
            SSXApp->Game->getTransitionMan(0)->EndTransition();
            mIsStartTransition = false;
            mInScriptTransition = false;
            mTransitionWaitFrames = 0;
        }
        PlayNextScriptOnAvailable();
        return;
    }
    tNISListEntry& head = mList[0];
    bool isDone = false;
    if (!IsVideo(&head)) {
        if (mpNISEngine->GetRequestState(head.scriptHandle) == keScriptRequestState_Ready
            || mpNISEngine->IsRequestPlaybackEnding(head.scriptHandle)) {
            isDone = true;
        }
    } else if (mpNISEngine->IsVideoOnLastFrame()) {
        DoTransitionToNext();
        isDone = true;
    }
    if (isDone) PlayNextScriptOnAvailable();
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", DoSkip__8tNISList);
#ifdef SKIP_ASM
// The player's skip: on to the next entry that is not skipped along with this one. When nothing was pending, what it
// finds is not kept.
void tNISList::DoSkip()
{
    if (mState != keNISListState_Playing) return;
    if (mDoSkip != 0) return;
    if (!(mList[0].controlBits & kNISControl_Skippable)) return;
    mDoSkip = 1;
    if (mNextPendingScriptIndex < 0) {
        SetupNextScript(1, true);
        return;
    }
    int next = SetupNextScript(mNextPendingScriptIndex, true);
    if (next != mNextPendingScriptIndex) {
        tNISListEntry& pending = mList[mNextPendingScriptIndex];
        if (!IsVideo(&pending)) {
            mpNISEngine->ReleaseRequest(pending.scriptHandle);
            pending.scriptHandle = -1;
        } else if (pending.scriptHandle >= 0) {
            mpNISEngine->ResetVideoEngine();
        }
        mNextPendingScriptIndex = next;
    }
    if (next >= 0) PlayNextScriptOnAvailable();
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", IsSkipAllowed__8tNISList);
#ifdef SKIP_ASM
bool tNISList::IsSkipAllowed()
{
    if (mState != keNISListState_Playing) return false;
    return (mList[0].controlBits & kNISControl_Skippable) && !mPausedOnNextScriptLoading;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", IsPauseMenuAllowed__8tNISList);
#ifdef SKIP_ASM
bool tNISList::IsPauseMenuAllowed()
{
    if (mState != keNISListState_Playing) return true;
    return (mList[0].controlBits & kNISControl_PauseMenu) != 0;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", IsPendingScriptReady__8tNISList);
#ifdef SKIP_ASM
bool tNISList::IsPendingScriptReady()
{
    if (mState == keNISListState_Loading) return false;
    if (mNextPendingScriptIndex < 0) return true;
    tNISListEntry& pending = mList[mNextPendingScriptIndex];
    if (IsVideo(&pending)) return pending.scriptHandle >= 0;
    return mpNISEngine->GetRequestState(mList[mNextPendingScriptIndex].scriptHandle) == keScriptRequestState_Ready;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", IsListFull__8tNISList);
#ifdef SKIP_ASM
bool tNISList::IsListFull()
{
    return mList.IsFull();
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", IsPlayingScriptOwner__8tNISListP17cScriptPlayerMain);
#ifdef SKIP_ASM
bool tNISList::IsPlayingScriptOwner(cScriptPlayerMain* pPlayer)
{
    if (mState != keNISListState_Playing) return false;
    tNISListEntry& head = mList[0];
    if (IsVideo(&head)) return false;
    return pPlayer == ScriptEngine->GetRequestPlayerByReqHandle(head.scriptHandle);
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", IsPlayingVideo__8tNISList);
#ifdef SKIP_ASM
bool tNISList::IsPlayingVideo()
{
    if (mState != keNISListState_Playing) return false;
    return IsVideo(&mList[0]);
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", IsPausedPendingNextScript__8tNISList);
#ifdef SKIP_ASM
bool tNISList::IsPausedPendingNextScript()
{
    return mState == keNISListState_Playing && mPausedOnNextScriptLoading;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", IsInTransition__8tNISList);
#ifdef SKIP_ASM
bool tNISList::IsInTransition()
{
    return mInScriptTransition;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", OnScriptPlay__8tNISListiP17cScriptPlayerMain);
#ifdef SKIP_ASM
// The helicopter and the gondola have a light of their own.
void tNISList::OnScriptPlay(int requestHandle, cScriptPlayerMain* pPlayer)
{
    if (!IsPlayingScriptOwner(pPlayer)) return;
    tSSXScriptHeader* header = GetSSXScriptHeader(pPlayer);
    const char* irradianceName = "TRANSP";
    if (header->isTransport) cRenderStateMan::setCustomIrradiance(irradianceName);
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", OnScriptUpdate__8tNISListiP17cScriptPlayerMainff);
#ifdef SKIP_ASM
void tNISList::OnScriptUpdate(int requestHandle, cScriptPlayerMain* pPlayer, float currFrame, float frameDelta)
{
    if (IsPlayingScriptOwner(pPlayer) && mIsCutSceneHandler && !pPlayer->mLoopScript) {
        tSSXScriptHeader* header = GetSSXScriptHeader(pPlayer);
        if (pPlayer->GetNumUpdatesToEndLeft() + 1 <= header->endFadeToTransitionFrames) DoTransitionToNext();
    }
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", OnScriptStopping__8tNISListiP17cScriptPlayerMain);
#ifdef SKIP_ASM
// Holds the script's last frame until the transition covers it.
void tNISList::OnScriptStopping(int requestHandle, cScriptPlayerMain* pPlayer)
{
    if (!IsPlayingScriptOwner(pPlayer)) return;
    if (mTransitionWaitFrames != 0) mpNISEngine->PauseScript(requestHandle);
    WaitOnPendingNextScript();
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", OnScriptStop__8tNISListiP17cScriptPlayerMain);
#ifdef SKIP_ASM
void tNISList::OnScriptStop(int requestHandle, cScriptPlayerMain* pPlayer)
{
    if (!IsPlayingScriptOwner(pPlayer)) return;
    if (GetSSXScriptHeader(pPlayer)->isTransport) cRenderStateMan::setCustomIrradiance(0);
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", SetupNextScript__8tNISListib);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Requests the first entry from startSearchIndex on that can play, if that is not done, and returns its index, or -1.
int tNISList::SetupNextScript(int startSearchIndex, bool ignoreSkipInheritScripts)
{
    int numEntries = mList.GetNumEntries();
    for (int i = startSearchIndex; i < numEntries; i++) {
        tNISListEntry& entry = mList[i];
        if (ignoreSkipInheritScripts && (entry.controlBits & kNISControl_SkipInherit)) continue;
        if (entry.scriptHandle >= 0) return i;
        if (!IsVideo(&entry)) {
            cSSXScriptEngine* engine = mpNISEngine;
            if (entry.scriptIndex >= 0) {
                entry.scriptHandle = engine->RequestScriptByIndex(
                    entry.scriptIndex, entry.aiCharIndexMain, entry.aiCharIndexSupport0, entry.aiCharIndexSupport1);
            } else {
                entry.scriptHandle = engine->RequestScriptByCategory(
                    (eSSXScriptCategory)entry.category, entry.aiCharIndexMain, entry.aiCharIndexSupport0,
                    entry.aiCharIndexSupport1);
            }
            if (entry.scriptHandle >= 0) return i;
        } else {
            if (!mpNISEngine->mpPlayer) {
                const tVideoDB* video = GetVideoDBRecord(&entry);
                if (mpNISEngine->ReadyVideo(video->pFileName)) entry.scriptHandle = 0;
            }
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", RemoveFromHead__8tNISListi);
#ifdef SKIP_ASM
void tNISList::RemoveFromHead(int numToRemove)
{
    while (numToRemove != 0) {
        if (mList.IsEmpty()) return;
        tNISListEntry entry = mList[0];
        if (entry.scriptHandle >= 0) {
            if (!IsVideo(&entry)) {
                mpNISEngine->ReleaseRequest(entry.scriptHandle);
            } else {
                if (mpNISEngine->mIsPlaying) {
                    const tVideoDB* video = GetVideoDBRecord(&entry);
                    int musicEvent;
                    if (mpNISEngine->IsVideoOnLastFrame()) {
                        musicEvent = video->musicEventEnd;
                    } else {
                        musicEvent = video->musicEventSkip;
                    }
                    if (musicEvent >= 0) cAudioInterface::bxAudio()->SetMusicState(musicEvent);
                }
                mpNISEngine->ResetVideoEngine();
            }
        }
        mList.RemoveFromHead(0);
        numToRemove--;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", WaitOnPendingNextScript__8tNISList);
#ifdef SKIP_ASM
void tNISList::WaitOnPendingNextScript()
{
    if (mNextPendingScriptIndex < 0) return;
    tNISListEntry& pending = mList[mNextPendingScriptIndex];
    bool isLoading;
    if (!IsVideo(&pending)) {
        isLoading = mpNISEngine->GetRequestState(mList[mNextPendingScriptIndex].scriptHandle)
            == keScriptRequestState_DataPending;
    } else {
        isLoading = pending.scriptHandle < 0;
    }
    if (isLoading) DoPause(true, true);
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", CheckOnLoading__8tNISList);
#ifdef SKIP_ASM
void tNISList::CheckOnLoading()
{
    if (mState != keNISListState_Loading) return;
    tNISListEntry& head = mList[0];
    if (!IsVideo(&head)) {
        if (mpNISEngine->GetRequestState(head.scriptHandle) == keScriptRequestState_Ready) {
            mState = keNISListState_Ready;
        }
    } else {
        mState = keNISListState_Ready;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", PlayNextScriptOnAvailable__8tNISList);
#ifdef SKIP_ASM
void tNISList::PlayNextScriptOnAvailable()
{
    WaitOnPendingNextScript();
    if (!mPausedOnNextScriptLoading) PlayNextScript();
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", PlayNextScript__8tNISList);
#ifdef SKIP_ASM
// The next entry becomes the head and plays, inside the transition if there is one. Without a next entry the list ends,
// and the letterbox opens in what is left of the transition.
void tNISList::PlayNextScript()
{
    if (mNextPendingScriptIndex > 0) {
        mDoSkip = 0;
        RemoveFromHead(mNextPendingScriptIndex);
        mNumScriptsToSkipInProgress = 0;
        mNextPendingScriptIndex = -1;
        tNISListEntry& head = mList[0];
        if (!IsVideo(&head)) {
            mpNISEngine->PlayRequestScript(mViewIndex, head.scriptHandle, false,
                                           (head.controlBits & kNISControl_Loop) != 0);
            mpNISEngine->ForcePlayUpdate(head.scriptHandle);
        } else {
            mpNISEngine->PlayVideo();
        }
        if (mInScriptTransition) mIsStartTransition = true;
        mNextPendingScriptIndex = SetupNextScript(1, false);
    } else {
        bool wasInTransition = mInScriptTransition;
        Reset(false);
        if (mIsCutSceneHandler) {
            cCutSceneTransitionMan* cutSceneMan = SSXApp->Game->CutSceneTransitionMan;
            cTransitionMan* transitionMan = SSXApp->Game->getTransitionMan(0);
            if (wasInTransition && transitionMan->mbPlayingTransition) {
                cutSceneMan->EndCutScene(transitionMan->GetTransitionTimeLeft());
            } else {
                cutSceneMan->EndCutScene(0.5f);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", DoTransitionToNext__8tNISList);
#ifdef SKIP_ASM
// Starts the head's transition out. Returns true while the next entry must wait for it (mTransitionWaitFrames).
bool tNISList::DoTransitionToNext()
{
    if (mInScriptTransition) {
        if (mIsStartTransition) {
            SSXApp->Game->getTransitionMan(0)->EndTransition();
            return false;
        }
        return true;
    }
    tNISListEntry& head = mList[0];
    if (!IsVideo(&head)) {
        tSSXScriptHeader* header = GetSSXScriptHeader(ScriptEngine->GetRequestPlayerByReqHandle(head.scriptHandle));
        cTransitionMan* transitionMan = SSXApp->Game->getTransitionMan(0);
        if (transitionMan->mbPlayingTransition) transitionMan->EndTransition();
        if (header->endFadeToTransitionFrames + header->endHoldTransitionFrames
            + header->endFadeFromTransitionFrames > 0) {
            if (header->endTransitionType != keScriptTransition_CrossFade) {
                cTransitionObj* transitionIn = mpNISEngine->MakeTransitionObject(header->endTransitionType,
                                                                                 header->endTransitionColour);
                if (transitionIn == 0) return false;
                cTransitionObj* transitionOut = mpNISEngine->MakeTransitionObject(header->endTransitionType,
                                                                                  header->endTransitionColour);
                transitionMan->StartTransition(eTransitionInitiator_NIS, transitionIn, transitionOut,
                                               header->endFadeToTransitionFrames * (1.0f / 60.0f),
                                               header->endHoldTransitionFrames * (1.0f / 60.0f),
                                               header->endFadeFromTransitionFrames * (1.0f / 60.0f), false, 0);
                mTransitionWaitFrames = header->endFadeToTransitionFrames + header->endHoldTransitionFrames;
            } else {
                cTransitionObj* transition = ScriptEngine->MakeTransitionObject(keScriptTransition_CrossFade,
                                                                                header->endTransitionColour);
                transitionMan->StartTransitionScreenGrab(eTransitionInitiator_NIS, transition,
                                                         header->endFadeToTransitionFrames * (1.0f / 60.0f), 0);
                mTransitionWaitFrames = 0;
            }
            if (mTransitionWaitFrames > 0) {
                mIsStartTransition = false;
                mInScriptTransition = true;
            }
        }
    } else {
        const tVideoDB* video = GetVideoDBRecord(&head);
        cTransitionMan* transitionMan = SSXApp->Game->getTransitionMan(0);
        if (transitionMan->mbPlayingTransition) transitionMan->EndTransition();
        if (video->transitionOutTime > 0.0f) {
            if (video->transitionOut != keScriptTransition_CrossFade) {
                cTransitionObj* transition = mpNISEngine->MakeTransitionObject(video->transitionOut,
                                                                               video->transitionColour);
                transitionMan->StartTransitionOut(eTransitionInitiator_NIS, transition, video->transitionOutTime);
                mTransitionWaitFrames = 0;
            } else {
                cTransitionObj* transition = ScriptEngine->MakeTransitionObject(keScriptTransition_CrossFade,
                                                                                video->transitionColour);
                transitionMan->StartTransitionScreenGrab(eTransitionInitiator_NIS, transition,
                                                         video->transitionOutTime, 0);
                mTransitionWaitFrames = 0;
            }
        }
    }
    return mInScriptTransition;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", DoPause__8tNISListbT1);
#ifdef SKIP_ASM
// There are two reasons to pause: the game's (counted), and the next script that is not loaded yet. The head stops when
// the first comes and goes on when the last is gone.
void tNISList::DoPause(bool pauseList, bool isPauseOnLoading)
{
    if (mState != keNISListState_Playing) return;
    if (!isPauseOnLoading) {
        int numPause = mNumPause;
        if (pauseList) {
            mNumPause = numPause + 1;
            if (numPause != 0) return;
        } else {
            if (numPause <= 0) return;
            if ((mNumPause = numPause - 1) != 0) return;
        }
        if (mPausedOnNextScriptLoading) return;
    } else {
        if (mPausedOnNextScriptLoading == pauseList) return;
        mPausedOnNextScriptLoading = pauseList;
        if (mNumPause != 0) return;
    }
    if (pauseList) {
        tNISListEntry& head = mList[0];
        if (!IsVideo(&head)) {
            eScriptRequestState state = mpNISEngine->GetRequestState(head.scriptHandle);
            if (state >= keScriptRequestState_PlayPending && state <= keScriptRequestState_Paused) {
                mpNISEngine->PauseScript(head.scriptHandle);
            }
        } else {
            mpNISEngine->PauseVideo(true);
        }
        if (mIsCutSceneHandler) {
            SSXApp->Game->CutSceneTransitionMan->Pause(true);
            cTransitionMan* transitionMan = SSXApp->Game->getTransitionMan(0);
            if (transitionMan->mbPlayingTransition) transitionMan->PauseTransition(true);
        }
    } else {
        tNISListEntry& head = mList[0];
        if (!IsVideo(&head)) {
            if (mpNISEngine->GetRequestState(head.scriptHandle) == keScriptRequestState_Paused) {
                mpNISEngine->ResumeScript(head.scriptHandle);
            }
        } else {
            mpNISEngine->PauseVideo(false);
        }
        if (mIsCutSceneHandler) {
            SSXApp->Game->CutSceneTransitionMan->Pause(false);
            cTransitionMan* transitionMan = SSXApp->Game->getTransitionMan(0);
            if (transitionMan->mbPlayingTransition) transitionMan->PauseTransition(false);
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", IsVideo__8tNISListP13tNISListEntry);
#ifdef SKIP_ASM
bool tNISList::IsVideo(tNISListEntry* pEntry)
{
    return pEntry->category >= keNISVideoCategory_WCStart;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", GetVideoDBRecord__8tNISListP13tNISListEntry);
#ifdef SKIP_ASM
// The videos' records less keNISVideoCategory_WCStart, so that a category is the index: the ones for an anamorphic
// picture and the normal ones.
extern tVideoDB D_004823DC[];
extern tVideoDB D_0048247C[];

const tVideoDB* tNISList::GetVideoDBRecord(tNISListEntry* pEntry)
{
    cBE::getBE()->getInterface(kInt_Option);
    tBEOptionDB options = cBEOptionInterface::mOption;
    if (options.iUseWidescreen != kWidescreen_Anamorphic) return &D_0048247C[pEntry->category];
    return &D_004823DC[pEntry->category];
}
#endif
