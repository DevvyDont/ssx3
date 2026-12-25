#include "common.h"
#include "be/beintoption.h"
#include "ui/uistate.h"
#include "visualfx/transitionman.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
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
#include "scripter/scriptdbobject.h"
#include "sound/audiointerface.h"
#include "visualfx/renderstateman.h"

//100%
INCLUDE_ASM("scripter/nislist", tNISList_tNISList);
#ifdef SKIP_ASM
/**
 * Constructs an empty NIS list.
 *
 * Builds the entry buffer mList (cCircularBuffer's constructor) and resets it again, sets the next pending index to -1
 * and the cut-scene flag, and clears the engine pointer, view index, state and the flag and counter words.
 */
tNISList::tNISList()
{
    mList.Reset();
    mNextPendingScriptIndex = -1;
    mIsCutSceneHandler = 1;
    mState = keNISListState_Idle;
    mPausedOnNextScriptLoading = 0;
    mDoSkip = 0;
    mInScriptTransition = 0;
    mIsStartTransition = 0;
    mTransitionWaitFrames = 0;
    mNumScriptsToSkipInProgress = 0;
    mNumPause = 0;
    mpNISEngine = 0;
    mPlayOnReady = 0;
    mViewIndex = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", _$_8tNISList);
#ifdef SKIP_ASM
extern "C" void tNISList_Reset(tNISList* self, bool a1);

/**
 * Destroys a NIS list: resets it (tNISList_Reset with resetTransition 1), clears its engine pointer (+0x0), and frees
 * it with operator_delete when bit 0 of g++'s delete flag is set.
 */
tNISList::~tNISList()
{
    this->Reset(true);
    *((int*)this) = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_AddByVideoCategory);
#ifdef SKIP_ASM
extern "C" int tNISList_SetupNextScript(tNISList* self, int index, bool a2);
extern "C" void tNISList_WaitOnPendingNextScript(tNISList* self);
extern "C" cScriptPlayerMain* cBXScriptEngine_GetRequestPlayerByReqHandle(void* self, int a1);
extern "C" tNISListEntry* cCircularBuffer_operatorIndex(void* list, int i);
/**
 * Appends a video entry of category @p videoCategory to the NIS list, then sets up the next script if the list is
 * running.
 *
 * Returns false when the five-entry buffer is full (cCircularBuffer_IsFull). The entry (category, script index -1,
 * control bits @p controlBits, no handle, AI rider indexes -1) is pushed with cCircularBuffer_AddToTail. When the list
 * is active (state +0xA4 nonzero) and nothing is pending yet (+0xBC < 0), the new entry is set up as the pending one
 * (tNISList_SetupNextScript), and if the list is playing (keNISListState_Playing) while the head's script player
 * (cBXScriptEngine_GetRequestPlayerByReqHandle) is ending (mPlayState 4), tNISList_WaitOnPendingNextScript checks
 * whether to wait for it.
 *
 * Quirk: unlike tNISList_AddByScriptCategory and tNISList_AddByScriptIndex it does not test whether the head entry is a
 * video before asking for its script player.
 *
 * @param videoCategory  the video category
 * @param controlBits  the entry's control bits
 * @return true when queued, false when the list is full
 */
bool tNISList::AddByVideoCategory(int videoCategory, int controlBits)
{
    if (mList.IsFull() != 0) {
        return false;
    }
    tNISListEntry cmd;
    cmd.category = videoCategory;
    cmd.scriptIndex = -1;
    cmd.controlBits = controlBits;
    cmd.scriptHandle = -1;
    cmd.aiCharIndexMain = -1;
    cmd.aiCharIndexSupport0 = -1;
    // 64-bit "none" value compared against the pending index below; needed for the target's branch layout
    int64_t none = 0;
    cmd.aiCharIndexSupport1 = -1;
    cCircularBuffer* list = &mList;
    list->AddToTail(&cmd);
    if (mState == keNISListState_Idle) {
        return true;
    }
    if (mNextPendingScriptIndex >= none) {
        return true;
    }
    mNextPendingScriptIndex = SetupNextScript(list->GetNumEntries() - 1, false);
    if (mState == keNISListState_Playing) {
        int ok = mpNISEngine->GetRequestPlayerByReqHandle(cCircularBuffer_operatorIndex(list,
                0)->scriptHandle)->mPlayState == keScriptPlayState_PlayEnding;
        if (ok)
            WaitOnPendingNextScript();
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_AddByScriptCategory);
#ifdef SKIP_ASM
extern "C" bool tNISList_IsVideo(tNISList* self, void* a1);
extern "C" int cSSXScriptEngine_SelectScriptFromCategory(void* eng, int a1, int a2, int a3, int a4);

/**
 * Appends a script entry of category @p scriptCategory to the NIS list, then sets up the next script if the list is
 * running.
 *
 * Returns false when the buffer is full (cCircularBuffer_IsFull). With @p lookup set, the script is chosen now
 * (cSSXScriptEngine_SelectScriptFromCategory with the three AI rider indexes) and a failed choice returns false;
 * otherwise the entry keeps script index -1 for tNISList_SetupNextScript to resolve. After the push
 * (cCircularBuffer_AddToTail), an active list with nothing pending sets the new entry up as pending; while playing, if
 * the head (a video: cVidEngine_IsVideoOnLastFrame on the video engine; a script: its player in mPlayState 4) is
 * ending, tNISList_WaitOnPendingNextScript checks whether to wait for it.
 *
 * @param scriptCategory  the script category
 * @param controlBits  the entry's control bits
 * @param lookup  nonzero to choose the script now
 * @param aiCharIndexMain  the main AI rider index
 * @param aiCharIndexSupport0  the first supporting AI rider index
 * @param aiCharIndexSupport1  the second supporting AI rider index
 * @return true when queued, false when full or no script was found
 */
bool tNISList::AddByScriptCategory(int scriptCategory, int controlBits, int lookup, int aiCharIndexMain,
                                  int aiCharIndexSupport0, int aiCharIndexSupport1)
{
    if (mList.IsFull() != 0) {
        return false;
    }
    tNISListEntry cmd;
    cmd.category = scriptCategory;
    cmd.scriptIndex = -1;
    cmd.controlBits = controlBits;
    cmd.scriptHandle = -1;
    cmd.aiCharIndexMain = aiCharIndexMain;
    cmd.aiCharIndexSupport0 = aiCharIndexSupport0;
    cmd.aiCharIndexSupport1 = aiCharIndexSupport1;
    if (lookup != 0) {
        int id = cSSXScriptEngine_SelectScriptFromCategory(*(void**)this, scriptCategory, aiCharIndexMain,
                aiCharIndexSupport0, aiCharIndexSupport1);
        if (id < 0) {
            return false;
        }
        cmd.scriptIndex = id;
    }
    cCircularBuffer* list = &mList;
    list->AddToTail(&cmd);
    if (mState == keNISListState_Idle) {
        return true;
    }
    if (mNextPendingScriptIndex >= 0) {
        return true;
    }
    mNextPendingScriptIndex = SetupNextScript(list->GetNumEntries() - 1, false);
    if (mState == keNISListState_Playing) {
        int ok;
        if (IsVideo(cCircularBuffer_operatorIndex(list, 0)) == 0) {
            ok = mpNISEngine->GetRequestPlayerByReqHandle(cCircularBuffer_operatorIndex(list,
                    0)->scriptHandle)->mPlayState == keScriptPlayState_PlayEnding;
        } else {
            ok = mpNISEngine->IsVideoOnLastFrame();
        }
        if (ok) {
            WaitOnPendingNextScript();
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_AddByScriptIndex);
#ifdef SKIP_ASM
/**
 * Appends the script with master-table index @p scriptIndex to the NIS list, then sets up the next script if the list
 * is running.
 *
 * Returns false when the buffer is full (cCircularBuffer_IsFull). The entry has category 0x1C (no category), script
 * index @p scriptIndex, no handle and the given control bits and AI rider indexes. After the push the follow-up matches
 * tNISList_AddByScriptCategory: an active list with nothing pending sets the new entry up, and an ending head while
 * playing triggers tNISList_WaitOnPendingNextScript.
 *
 * @param scriptIndex  the script's master-table index
 * @param controlBits  the entry's control bits
 * @param aiCharIndexMain  the main AI rider index
 * @param aiCharIndexSupport0  the first supporting AI rider index
 * @param aiCharIndexSupport1  the second supporting AI rider index
 * @return true when queued, false when the list is full
 */
bool tNISList::AddByScriptIndex(int scriptIndex, int controlBits, int aiCharIndexMain, int aiCharIndexSupport0,
                               int aiCharIndexSupport1)
{
    if (mList.IsFull() == 0) {
        cCircularBuffer* list = &mList;
        tNISListEntry cmd;
        cmd.category = 0x1C;
        cmd.scriptHandle = -1;
        cmd.controlBits = controlBits;
        cmd.scriptIndex = scriptIndex;
        cmd.aiCharIndexMain = aiCharIndexMain;
        cmd.aiCharIndexSupport0 = aiCharIndexSupport0;
        cmd.aiCharIndexSupport1 = aiCharIndexSupport1;
        list->AddToTail(&cmd);
        if (mState != keNISListState_Idle && mNextPendingScriptIndex < 0) {
        mNextPendingScriptIndex = SetupNextScript(list->GetNumEntries() - 1, false);
        if (mState == keNISListState_Playing) {
            int ok;
            if (IsVideo(cCircularBuffer_operatorIndex(list, 0)) == 0) {
                ok = mpNISEngine->GetRequestPlayerByReqHandle(cCircularBuffer_operatorIndex(list,
                        0)->scriptHandle)->mPlayState == keScriptPlayState_PlayEnding;
            } else {
                ok = mpNISEngine->IsVideoOnLastFrame();
            }
            if (ok) {
                WaitOnPendingNextScript();
            }
        }
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_TransferFromNISList);
#ifdef SKIP_ASM
/**
 * Moves all entries of NIS list @p other to the end of this list and resets @p other.
 *
 * Refuses (returns false) while @p other is playing (keNISListState_Playing). Entries are popped from @p other
 * (cCircularBuffer_RemoveFromHead) and pushed here (cCircularBuffer_AddToTail); @p other is then reset (tNISList_Reset
 * with resetTransition 1). When this list is active with nothing pending, the first moved entry is set up as pending
 * (tNISList_SetupNextScript from the old length).
 *
 * @param other  the source NIS list
 * @return true, or false when @p other is playing
 */
bool tNISList::TransferFromNISList(tNISList* other)
{
    tNISListEntry cmd;
    int n = mList.GetNumEntries();
    if (other->mState == keNISListState_Playing) {
        return false;
    }
    if (other->mList.GetNumEntries() != 0) {
        while (other->mList.RemoveFromHead(&cmd) != 0) {
            mList.AddToTail(&cmd);
        }
        other->Reset(true);
        if (mState != keNISListState_Idle && mNextPendingScriptIndex < 0) {
            mNextPendingScriptIndex = SetupNextScript(n, false);
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_ReadyList);
#ifdef SKIP_ASM
extern "C" void tNISList_RemoveFromHead(tNISList* self, int index);
extern "C" void tNISList_CheckOnLoading(tNISList* self);
extern "C" int cBXScriptEngine_GetRequestState(void* self, int a1);
extern "C" void* cCircularBuffer_GetNumEntries(void*);

/**
 * Readies an idle NIS list for playing and returns its state.
 *
 * A loading list (keNISListState_Loading) is polled first (tNISList_CheckOnLoading); a list that is not idle returns
 * its state. Otherwise stores @p playOnReady (+0xB4), returns 0 for an empty list, and finds the first entry that can
 * play (tNISList_SetupNextScript from 0); with none the list is reset (tNISList_Reset). Entries before it are dropped
 * (tNISList_RemoveFromHead), and the state becomes keNISListState_Loading while the head's script request waits for
 * data (keScriptRequestState_DataPending) or its video has no handle, else keNISListState_Ready. The following entry is
 * set up as the pending one (+0xBC).
 *
 * Likely bug: the pending search starts at the old index + 1 although that many head entries were just removed, so it
 * skips entries whenever the first playable one was not at index 0.
 *
 * @param playOnReady  when to play once ready (tNISList::ePlayOnReady)
 * @return the list state (+0xA4)
 */
int tNISList::ReadyList(int playOnReady)
{
    if (mState == keNISListState_Loading) {
        CheckOnLoading();
    }
    if (mState != keNISListState_Idle) {
        return mState;
    }
    mPlayOnReady = playOnReady;
    void* list = (char*)&mList;
    if (cCircularBuffer_GetNumEntries(list) == 0) {
        return 0;
    }
    int idx = SetupNextScript(0, false);
    if (idx < 0) {
        Reset(true);
        return mState;
    }
    RemoveFromHead(idx);
    tNISListEntry* entry = (tNISListEntry*)cCircularBuffer_operatorIndex(list, 0);
    if (IsVideo(entry) == 0) {
        if (cBXScriptEngine_GetRequestState(*(void**)this, entry->scriptHandle) == keScriptRequestState_DataPending) {
            mState = keNISListState_Loading;
        } else {
            mState = keNISListState_Ready;
        }
    } else {
        if (entry->scriptHandle < 0) {
            mState = keNISListState_Loading;
        } else {
            mState = keNISListState_Ready;
        }
    }
    mNextPendingScriptIndex = SetupNextScript(idx + 1, false);
    return mState;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_Play);
#ifdef SKIP_ASM
// The unit declares cSSXScriptEngine_PlayRequestScript as void; it returns cBXScriptEngine_PlayScript's result.
int cSSXScriptEngine_PlayRequestScript_i(void* self, int val, int key, bool b, bool c)
    __asm__("cSSXScriptEngine_PlayRequestScript");
extern "C" int cSSXScriptEngine_MakeTransitionObject(void* self, int a1, int a2);
extern "C" void cBXScriptEngine_PauseScript(void* self, int a1);
// PORT: real parameter order of cTransitionMan_StartTransition has the floats before the two trailing ints (cf. boardwakefx).
void cTransitionMan_StartTransition_f(void* snd, int a1, int h, int h2, float t0, float t1, float t2, bool a4, int a5)
    __asm__("cTransitionMan_StartTransition");
extern "C" void cTransitionMan_StartTransitionScreenGrab(void* snd, int a1, int h, float t, int a3);


// The unit declares tNISList_Play as void; it returns the state at 0xA4.

/**
 * Starts the NIS list's head script (or video) once it is ready, with its transition in, and returns the list state.
 *
 * Polls a loading list first (keNISListState_Loading: tNISList_CheckOnLoading, On Tour CheckOnLoading) and does nothing
 * unless the state (+0xA4) is keNISListState_Ready. It sets the state to keNISListState_Playing and calls virtual slot
 * 24 of the "hud" UI state (cUIStateStack_findState) with (0, 0) when that state is up.
 *
 * A script entry (tNISList_IsVideo, On Tour IsVideo, returns 0) is started with cSSXScriptEngine_PlayRequestScript (the
 * last flag is bit 3 of the entry's flags, +0x8). On the cut-scene list (+0x4) the running transition is ended
 * (cTransitionMan_EndTransition), and the script header's in/hold/out frame counts (GetSSXScriptHeader of the request's
 * player; 1/60 s each) build the transition in: keScriptTransition_CrossFade is a screen grab
 * (cTransitionMan_StartTransitionScreenGrab), any other type a full transition (cTransitionMan_StartTransition with two
 * cSSXScriptEngine_MakeTransitionObject objects). When in+hold frames remain (+0xB8) the request is paused
 * (cBXScriptEngine_PauseScript, On Tour PauseScript), +0xAC and +0xB0 (On Tour mIsStartTransition, mInScriptTransition)
 * are set and the forced update is skipped; then the cut scene starts (cCutSceneTransitionMan_StartCutScene, On Tour
 * cCutSceneTransitionMan::StartCutScene, over the transition-in time or 0.5 s). With the forced update the engine's
 * ForcePlayUpdate (virtual slot 6) runs the request once.
 *
 * A video entry forces cut-scene mode on the cut-scene list (cCutSceneTransitionMan_ForceToCutSceneMode), starts the
 * engine's video engine (cVidEngine_PlayVideo on &mpNISEngine->mpPlayer) and, with the forced update, updates it once
 * (cVidEngine_UpdateVideo).
 *
 * @param fade  start with the transition in (On Tour startWithTransitionIn); 0 drops its in and hold frames
 * @param notify  force an immediate update of the started script or video (On Tour forceUpdate)
 * @return the list state after the call (+0xA4)
 */
int tNISList::Play(bool fade, bool notify)
{
    tNISList* dm = (tNISList*)this;
    if (mState == keNISListState_Loading) {
        CheckOnLoading();
    }
    if (mState != keNISListState_Ready) {
        return mState;
    }
    tNISListEntry* item = (tNISListEntry*)cCircularBuffer_operatorIndex(&mList.mBuffer[0], 0);
    dm->mState = keNISListState_Playing;
    cUIStateStack* table = &SSXApp->Game->UI->mStateStack;
    cUIState* hudState = (cUIState*)table->findState(GetHashValue32("hud"));
    if (hudState != 0) {
        hudState->handleEvent(0, 0);
    }
    if (IsVideo(item) == 0) {
        cSSXScriptEngine_PlayRequestScript_i(*(void**)this, mViewIndex, item->scriptHandle, false,
                (item->controlBits >> 3) & 1);
        if (mIsCutSceneHandler != 0) {
            cTransitionMan* snd = SSXApp->Game->getTransitionMan(0);
            if (snd->mbPlayingTransition != 0) {
                snd->EndTransition();
            }
            int tIn = 0;
            int tHold = 0;
            float cutSceneTime = 0.0f;
            tSSXScriptHeader* transitionInfo = (tSSXScriptHeader*)GetSSXScriptHeader(
                cBXScriptEngine_GetRequestPlayerByReqHandle(*(void**)this, item->scriptHandle));
            if (fade) {
                tIn = transitionInfo->startFadeToTransitionFrames;
                tHold = transitionInfo->startHoldTransitionFrames;
            }
            mTransitionWaitFrames = 0;
            if (tIn + tHold + transitionInfo->startFadeFromTransitionFrames > 0) {
                if (transitionInfo->startTransitionType != keScriptTransition_CrossFade) {
                    int transition = cSSXScriptEngine_MakeTransitionObject(*(void**)this,
                        transitionInfo->startTransitionType, transitionInfo->startTransitionColour);
                    if (transition != 0) {
                        int transitionOut = cSSXScriptEngine_MakeTransitionObject(*(void**)this,
                            transitionInfo->startTransitionType, transitionInfo->startTransitionColour);
                        float tt = (float)tIn * (1.0f / 60.0f);
                        cTransitionMan_StartTransition_f(snd, 2, transition, transitionOut, tt,
                            (float)tHold * (1.0f / 60.0f),
                            (float)transitionInfo->startFadeFromTransitionFrames * (1.0f / 60.0f), false, 0);
                        cutSceneTime = tt;
                        mTransitionWaitFrames = tIn + tHold;
                    }
                } else if (tIn) {
                    int transition = cSSXScriptEngine_MakeTransitionObject(ScriptEngine, keScriptTransition_CrossFade,
                        transitionInfo->startTransitionColour);
                    float tt = (float)tIn * (1.0f / 60.0f);
                    cTransitionMan_StartTransitionScreenGrab(snd, 2, transition, tt, 0);
                    cutSceneTime = tt;
                }
                if (mTransitionWaitFrames > 0) {
                    notify = false;
                    cBXScriptEngine_PauseScript(*(void**)this, item->scriptHandle);
                    mIsStartTransition = 1;
                    mInScriptTransition = 1;
                }
            }
            if (cutSceneTime <= 0.0f) {
                cutSceneTime = 0.5f;
            }
            SSXApp->Game->CutSceneTransitionMan->StartCutScene(cutSceneTime);
        }
        if (notify) {
            mpNISEngine->ForcePlayUpdate(item->scriptHandle);
        }
    } else {
        if (mIsCutSceneHandler != 0) {
            SSXApp->Game->CutSceneTransitionMan->ForceToCutSceneMode();
        }
        mpNISEngine->PlayVideo();
        if (notify) {
            mpNISEngine->UpdateVideo();
        }
    }
    return mState;
}
#endif

extern "C" void tNISList_DoPause(void*, bool, bool);

//100%
INCLUDE_ASM("scripter/nislist", tNISList_Pause__FPvi);
#ifdef SKIP_ASM
/**
 * Pauses or resumes a NIS list: tNISList_DoPause(this, @p pauseList, 0).
 *
 * @param pauseList  nonzero to pause, 0 to resume
 */
void tNISList::Pause(bool pauseList)
{
    DoPause(pauseList, false);
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_SkipForward);
#ifdef SKIP_ASM
extern "C" void tNISList_PlayNextScriptOnAvailable(tNISList* self);
extern "C" int cBXScriptEngine_ReleaseRequest(void* self, int id);



/**
 * Skips @p delta scripts of a NIS list and returns its state.
 *
 * The target is @p delta past the skip position (+0xC0), at least the pending index (+0xBC); an unchanged target
 * returns at once. A list that is not playing drops the skipped entries (tNISList_RemoveFromHead), goes idle and, if it
 * was active, is readied again (tNISList_ReadyList with its play-on-ready mode, +0xB4); skipping past the end resets it
 * (tNISList_Reset). A playing list stores the target; a pending entry before the target is released (script:
 * cBXScriptEngine_ReleaseRequest; video: cVidEngine_ResetVideoEngine) and pausing on loading is undone
 * (tNISList_DoPause(self, 0, 1)) before the entry at the target is set up as pending. Unless it is paused on loading
 * (+0xA8), the next script starts (tNISList_PlayNextScriptOnAvailable) when @p force is 0 or
 * tNISList_DoTransitionToNext declines; with nothing pending the list is reset.
 *
 * Likely bug: a pending video is reset only when its handle is nonzero, but a readied video has handle 0
 * (tNISList_SetupNextScript), so the readied one is left running; tNISList_DoSkip and tNISList_RemoveFromHead test for
 * >= 0.
 *
 * @param delta  the number of scripts to skip
 * @param force  nonzero to try a transition to the next script (On Tour doTransition)
 * @return the list state (+0xA4)
 */
int tNISList::SkipForward(int delta, bool force)
{
    int pos = delta + mNumScriptsToSkipInProgress;
    if (pos == mNumScriptsToSkipInProgress) {
        return mState;
    }
    if (pos < mNextPendingScriptIndex) {
        pos = mNextPendingScriptIndex;
    }
    int n = mList.GetNumEntries();
    if (mState != keNISListState_Playing) {
        mNumScriptsToSkipInProgress = 0;
        if (pos < n) {
            RemoveFromHead(pos);
            int st = mState;
            mNextPendingScriptIndex = -1;
            mState = keNISListState_Idle;
            if (st != 0) {
                ReadyList(mPlayOnReady);
            }
            return mState;
        }
        goto reset;
    }
    mNumScriptsToSkipInProgress = pos;
    if (mNextPendingScriptIndex > 0 && mNextPendingScriptIndex < pos) {
        tNISListEntry* it = (tNISListEntry*)cCircularBuffer_operatorIndex(((char*)&mList), mNextPendingScriptIndex);
        if (IsVideo(it) == 0) {
            mpNISEngine->ReleaseRequest(it->scriptHandle);
        } else if (it->scriptHandle != 0) {
            mpNISEngine->ResetVideoEngine();
        }
        it->scriptHandle = -1;
        mNextPendingScriptIndex = -1;
        if (mPausedOnNextScriptLoading) {
            DoPause(false, true);
        }
        mNextPendingScriptIndex = SetupNextScript(pos, false);
    }
    if (mPausedOnNextScriptLoading == 0) {
        if (force == 0 || DoTransitionToNext() == 0) {
            if (mNextPendingScriptIndex < 0) {
                goto reset;
            }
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
INCLUDE_ASM("scripter/nislist", tNISList_Reset);
#ifdef SKIP_ASM
/**
 * Empties a NIS list and returns it to idle, undoing its pauses and, on the cut-scene list, its cut-scene mode.
 *
 * Undoes a pause on loading (tNISList_DoPause(self, 0, 1)) and any counted pauses (+0xC4 forced to 1, then
 * tNISList_DoPause(self, 0, 0)). When the cut-scene list (+0x4) is playing: with @p resetTransition, puts the game's
 * cut-scene transition manager back in regular mode (cCutSceneTransitionMan_ForceToRegularMode) and ends a running
 * script transition (+0xB0) with cTransitionMan_EndTransition; then calls virtual slot 24 of the "hud" UI state
 * (cUIStateStack_findState) with (1, 0). Last it drops all five entries (tNISList_RemoveFromHead) and clears the
 * pending index (-1), state and the flag and counter words at +0xAC-+0xC8.
 *
 * @param resetTransition  nonzero to also leave cut-scene mode and end the running transition
 */
void tNISList::Reset(bool resetTransition)
{
    if (mPausedOnNextScriptLoading != 0) {
        DoPause(false, true);
    }
    if (mNumPause != 0) {
        mNumPause = 1;
        DoPause(false, false);
    }
    if (mIsCutSceneHandler != 0 && mState == keNISListState_Playing) {
        cCutSceneTransitionMan* gm = SSXApp->Game->CutSceneTransitionMan;
        if (resetTransition != 0) {
            gm->ForceToRegularMode();
            if (mInScriptTransition != 0) {
                SSXApp->Game->getTransitionMan(0)->EndTransition();
            }
        }
        cUIStateStack* table = &SSXApp->Game->UI->mStateStack;
        cUIState* hudState = (cUIState*)table->findState(GetHashValue32("hud"));
        if (hudState != 0) {
            hudState->handleEvent(1, 0);
        }
    }
    RemoveFromHead(5);
    mNextPendingScriptIndex = -1;
    mState = keNISListState_Idle;
    mDoSkip = 0;
    mInScriptTransition = 0;
    mTransitionWaitFrames = 0;
    mIsStartTransition = 0;
    mNumScriptsToSkipInProgress = 0;
    mNumPause = 0;
    mPlayOnReady = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_GetScriptCategory);
#ifdef SKIP_ASM
/**
 * Returns the script category of entry @p i of a NIS list, or 0x1C (no script category) when @p i is past the end or
 * the entry is a video (category 29 and up).
 *
 * @param i  the entry index
 * @return the script category
 */
int tNISList::GetScriptCategory(int i)
{
    cCircularBuffer* list = &mList;
    if (i < list->GetNumEntries() && *(int*)cCircularBuffer_operatorIndex(list, i) < 0x1C) {
        return *(int*)cCircularBuffer_operatorIndex(list, i);
    }
    return 0x1C;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_GetVideoCategory);
#ifdef SKIP_ASM
/**
 * Returns the video category of entry @p i of a NIS list, or 0x20 (no video category) when @p i is past the end or the
 * entry is a script (category below 29).
 *
 * @param i  the entry index
 * @return the video category
 */
int tNISList::GetVideoCategory(int i)
{
    cCircularBuffer* list = &mList;
    if (i < list->GetNumEntries() && *(int*)cCircularBuffer_operatorIndex(list, i) >= 29) {
        return *(int*)cCircularBuffer_operatorIndex(list, i);
    }
    return 0x20;
}
#endif
//100%
INCLUDE_ASM("scripter/nislist", tNISList_GetScriptIndex);
#ifdef SKIP_ASM
extern "C" int cBXScriptEngine_GetRequestScriptIndex(void* self, int id);

/**
 * Returns the master-table script index of entry @p i of a NIS list.
 *
 * Past the end or for a video entry: -1. Otherwise the entry's own index (+0x4), or, when that is unset, the index of
 * its script request (cBXScriptEngine_GetRequestScriptIndex on its handle, +0xC), or -1 without a request.
 *
 * @param i  the entry index
 * @return the script index, or -1
 */
int tNISList::GetScriptIndex(int i)
{
    cCircularBuffer* list = &mList;
    if (i >= list->GetNumEntries()) {
        return -1;
    }
    tNISListEntry* item = (tNISListEntry*)cCircularBuffer_operatorIndex(list, i);
    if (IsVideo(item) != 0) {
        return -1;
    }
    int scriptIndex = item->scriptIndex;
    if (scriptIndex < 0) {
        int id = item->scriptHandle;
        scriptIndex = -1;
        if (id >= 0) {
            scriptIndex = cBXScriptEngine_GetRequestScriptIndex(*(void**)this, id);
        }
    }
    return scriptIndex;
}
#endif
//100%
INCLUDE_ASM("scripter/nislist", tNISList_GetScriptPlayer);
#ifdef SKIP_ASM
/**
 * Returns the InSeq script player of entry @p i of a NIS list (cBXScriptEngine_GetRequestPlayerByReqHandle on the
 * entry's request handle, +0xC), or 0 past the end, for a video entry or when no request exists.
 *
 * @param i  the entry index
 * @return the player, or 0
 */
void* tNISList::GetScriptPlayer(int i)
{
    cCircularBuffer* list = &mList;
    if (i < list->GetNumEntries()) {
        tNISListEntry* item = (tNISListEntry*)cCircularBuffer_operatorIndex(list, i);
        if (IsVideo(item) == 0) {
            int id = item->scriptHandle;
            if (id >= 0) {
                return cBXScriptEngine_GetRequestPlayerByReqHandle(*(void**)this, id);
            }
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_GetState);
#ifdef SKIP_ASM
/**
 * Returns the NIS list's state, first polling the load while it is still loading.
 *
 * In keNISListState_Loading it calls tNISList_CheckOnLoading (On Tour CheckOnLoading), which may advance the state. The
 * state word is +0xA4 (On Tour mState; tNISList_Play treats 2 as ready and 3 as playing).
 *
 * @return the list state (+0xA4)
 */
int tNISList::GetState()
{
    if (mState == keNISListState_Loading) {
        CheckOnLoading();
    }
    return mState;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_GetPlayState);
#ifdef SKIP_ASM
extern "C" int cBXScriptEngine_IsRequestPlaybackEnding(void* self, int a1);

/**
 * Classifies a NIS list's playback for the script engine (On Tour eNISListStatePlay).
 *
 * Returns keNISListStatePlay_Stopped unless the list is playing (+0xA4 == keNISListState_Playing) and
 * keNISListStatePlay_Paused while it is paused (+0xC4, On Tour mNumPause). Unless a skip is in progress (+0xC8, On Tour
 * mDoSkip), a head entry with flag bit 3 (controlBits) returns keNISListStatePlay_PlayLoop while a script transition is
 * running (+0xB0) with more than one wait frame left (+0xB8), and any other head entry returns
 * keNISListStatePlay_PlayOnce while cBXScriptEngine_IsRequestPlaybackEnding (On Tour IsRequestPlaybackEnding) returns 0
 * for its request (scriptHandle). Otherwise it returns keNISListStatePlay_GoingToNext, or
 * keNISListStatePlay_GoingToStop when no next script is pending (+0xBC < 0, On Tour mNextPendingScriptIndex).
 *
 * @return the play state (eNISListStatePlay)
 */
int tNISList::GetPlayState()
{
    if (mState != keNISListState_Playing) return keNISListStatePlay_Stopped;
    if (mNumPause != 0) return keNISListStatePlay_Paused;
    if (mDoSkip == 0) {
        void* list = (char*)&mList;
        if (cCircularBuffer_operatorIndex(list, 0)->controlBits & 8) {
            if (mInScriptTransition == 0) return keNISListStatePlay_PlayLoop;
            if (mTransitionWaitFrames - 1 > 0) return keNISListStatePlay_PlayLoop;
        } else {
            if (cBXScriptEngine_IsRequestPlaybackEnding(*(void**)this,
                    cCircularBuffer_operatorIndex(list, 0)->scriptHandle) == 0) return keNISListStatePlay_PlayOnce;
        }
    }
    return mNextPendingScriptIndex < 0 ? keNISListStatePlay_GoingToStop : keNISListStatePlay_GoingToNext;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_GetLength__FPv);
#ifdef SKIP_ASM
/**
 * Returns the number of entries in a NIS list (cCircularBuffer_GetNumEntries on the buffer at +0xC).
 *
 * @return the entry count
 */
int tNISList_GetLength(void* vvself)
{
    tNISList* vself = (tNISList*)vvself;
    tNISList* self = (tNISList*)vself;
    return self->mList.GetNumEntries();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/nislist", tNISList_Update);
#ifdef SKIP_ASM
extern "C" void tNISList_PlayNextScript(tNISList* self);
extern "C" void tNISList_DoTransitionToNext(void* self);
extern "C" void cBXScriptEngine_ResumeScript(void* self, int a1);

/**
 * Advances a NIS list by one frame.
 *
 * A loading list (keNISListState_Loading) only polls (tNISList_CheckOnLoading). A ready list (keNISListState_Ready)
 * with a play-on-ready mode (+0xB4) starts (tNISList_Play, with the transition in for
 * kePlayOnReady_YesWithTransitionIn) and clears the mode. The rest runs only while playing (keNISListState_Playing)
 * and not pause-counted (+0xC4): - During a script transition (+0xB0) the transition wait (+0xB8) counts down; at 0 the
 * next script starts (tNISList_PlayNextScriptOnAvailable) unless the start-transition flag (+0xAC) is set, in which
 * case the head resumes (cBXScriptEngine_ResumeScript or cVidEngine_PlayVideo). Once the game's transition manager
 * (cGame::getTransitionMan, mbPlayingTransition) is idle and the wait is over, both flags clear. - While paused on
 * loading (+0xA8), once the pending entry (+0xBC) is ready the pause is undone (tNISList_DoPause(this, 0, 1)) and
 * tNISList_PlayNextScript plays it. - A skip in progress (+0xC8) counts down; at 0 it ends a running transition
 * (cTransitionMan_EndTransition) and starts the next script. - Otherwise the next script starts once the head script's
 * request is back to keScriptRequestState_Ready or ending (cBXScriptEngine_IsRequestPlaybackEnding), or the head video
 * reports done (cVidEngine_IsVideoOnLastFrame), after tNISList_DoTransitionToNext.
 */
void tNISList::Update()
{
    if (mState == keNISListState_Loading) {
        CheckOnLoading();
        return;
    }
    if (mState == keNISListState_Ready) {
        int playOnReady = mPlayOnReady;
        if (playOnReady != tNISList::kePlayOnReady_No) {
            Play(playOnReady == tNISList::kePlayOnReady_YesWithTransitionIn, false);
            mPlayOnReady = tNISList::kePlayOnReady_No;
        }
    }
    if (mState != keNISListState_Playing) {
        return;
    }
    if (mNumPause != 0) {
        return;
    }
    if (mInScriptTransition != 0) {
        tNISListEntry* item = (tNISListEntry*)cCircularBuffer_operatorIndex(&mList, 0);
        cTransitionMan* obj = SSXApp->Game->getTransitionMan(0);
        if (mTransitionWaitFrames != 0) {
            if (--mTransitionWaitFrames == 0) {
                if (mIsStartTransition == 0) {
                    PlayNextScriptOnAvailable();
                    return;
                }
                if (IsVideo(item) == 0) {
                    cBXScriptEngine_ResumeScript(*(void**)this, item->scriptHandle);
                } else {
                    mpNISEngine->PlayVideo();
                }
            }
        }
        if (obj->mbPlayingTransition == 0 && mTransitionWaitFrames == 0) {
            mIsStartTransition = 0;
            mInScriptTransition = 0;
        }
    }
    if (mPausedOnNextScriptLoading != 0) {
        void* list = (char*)&mList;
        tNISListEntry* item = (tNISListEntry*)cCircularBuffer_operatorIndex(list, mNextPendingScriptIndex);
        int ok;
        if (IsVideo(item) == 0) {
            ok = cBXScriptEngine_GetRequestState(*(void**)this,
                     cCircularBuffer_operatorIndex(list, mNextPendingScriptIndex)->scriptHandle)
                 == keScriptRequestState_Ready;
        } else {
            ok = item->scriptHandle >= 0;
        }
        if (ok) {
            DoPause(false, true);
            PlayNextScript();
        }
        return;
    }
    if (mDoSkip != 0) {
        if (--mDoSkip == 0) {
            if (mInScriptTransition != 0) {
                SSXApp->Game->getTransitionMan(0)->EndTransition();
                mIsStartTransition = 0;
                mInScriptTransition = 0;
                mTransitionWaitFrames = 0;
            }
            PlayNextScriptOnAvailable();
            return;
        }
    }
    tNISListEntry* item = (tNISListEntry*)cCircularBuffer_operatorIndex(&mList, 0);
    int done = 0;
    if (IsVideo(item) == 0) {
        if (cBXScriptEngine_GetRequestState(*(void**)this, item->scriptHandle) == keScriptRequestState_Ready
            || cBXScriptEngine_IsRequestPlaybackEnding(*(void**)this, item->scriptHandle) != 0) {
            done = 1;
        }
    } else if (mpNISEngine->IsVideoOnLastFrame() != 0) {
        DoTransitionToNext();
        done = 1;
    }
    if (done) {
        PlayNextScriptOnAvailable();
    }
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_DoSkip);
#ifdef SKIP_ASM
/**
 * Skips the playing script of a NIS list if its entry allows it.
 *
 * Only while playing (3), with no skip in progress (+0xC8) and bit 0 of the head entry's control bits set. Marks
 * the skip (+0xC8 = 1) and finds the next entry that is not flagged to inherit the skip (tNISList_SetupNextScript with
 * skipFlagged). When that differs from the pending one (+0xBC), the old pending entry is released (script:
 * cBXScriptEngine_ReleaseRequest; video: cVidEngine_ResetVideoEngine) and replaced; when one is found the next script
 * starts (tNISList_PlayNextScriptOnAvailable).
 *
 * Quirk: with nothing pending, the search from entry 1 runs but its result is not stored.
 */
void tNISList::DoSkip()
{
    if (mState != keNISListState_Playing) {
        return;
    }
    if (mDoSkip != 0) {
        return;
    }
    void* list = (char*)&mList;
    tNISListEntry* entry = cCircularBuffer_operatorIndex(list, 0);
    if (!(entry->controlBits & 1)) {
        return;
    }
    mDoSkip = 1;
    if (mNextPendingScriptIndex < 0) {
        SetupNextScript(1, true);
        return;
    }
    int idx = SetupNextScript(mNextPendingScriptIndex, true);
    if (idx != mNextPendingScriptIndex) {
        tNISListEntry* pendingEntry = (tNISListEntry*)cCircularBuffer_operatorIndex(list, mNextPendingScriptIndex);
        if (IsVideo(pendingEntry) == 0) {
            cBXScriptEngine_ReleaseRequest(*(void**)this, pendingEntry->scriptHandle);
            pendingEntry->scriptHandle = -1;
        } else if (pendingEntry->scriptHandle >= 0) {
            mpNISEngine->ResetVideoEngine();
        }
        mNextPendingScriptIndex = idx;
    }
    if (idx >= 0) {
        PlayNextScriptOnAvailable();
    }
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_IsSkipAllowed);
#ifdef SKIP_ASM
/**
 * Says whether the playing NIS list may be skipped now.
 *
 * True only while playing (+0xA4 == 3) when the head entry's flag bit 0 (+0x8) is set and the list is not paused
 * waiting for its next script (+0xA8, On Tour mPausedOnNextScriptLoading). cSSXScriptEngine_Update checks it before
 * honouring the skip input, and cSSXScriptEngine_IsActiveNISSkippable reports it.
 *
 * @return 1 if the list may be skipped, else 0
 */
int tNISList::IsSkipAllowed()
{
    if (mState != keNISListState_Playing) {
        return 0;
    }
    int allowed = 0;
    tNISListEntry* headEntry = (tNISListEntry*)cCircularBuffer_operatorIndex((char*)&mList, 0);
    if (headEntry->controlBits & 1) {
        allowed = mPausedOnNextScriptLoading == 0;
    }
    return allowed;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_IsPauseMenuAllowed);
#ifdef SKIP_ASM
/**
 * Returns whether the pause menu may open: always when the list is not playing, else bit 2 of the head entry's control
 * bits (+0x8).
 *
 * @return 1 when allowed, else 0
 */
int tNISList::IsPauseMenuAllowed()
{
    if (mState != keNISListState_Playing) {
        return 1;
    }
    tNISListEntry* entry = (tNISListEntry*)cCircularBuffer_operatorIndex((char*)&mList, 0);
    return (entry->controlBits >> 2) & 1;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_IsPendingScriptReady);
#ifdef SKIP_ASM
/**
 * Returns whether the NIS list's pending entry (+0xBC) is ready to play.
 *
 * False while loading (keNISListState_Loading); true when nothing is pending; for a pending video whether it has a
 * handle (scriptHandle >= 0); for a pending script whether its request is ready (cBXScriptEngine_GetRequestState
 * returns keScriptRequestState_Ready).
 *
 * @return true when ready
 */
bool tNISList::IsPendingScriptReady()
{
    if (mState == keNISListState_Loading) {
        return false;
    }
    int idx = mNextPendingScriptIndex;
    void* list = (char*)&mList;
    if (idx < 0) {
        return true;
    }
    tNISListEntry* item = cCircularBuffer_operatorIndex(list, idx);
    if (IsVideo(item) != 0) {
        return item->scriptHandle >= 0;
    }
    return cBXScriptEngine_GetRequestState(*(void**)this,
               cCircularBuffer_operatorIndex(list, mNextPendingScriptIndex)->scriptHandle)
           == keScriptRequestState_Ready;
}
#endif
//100%
INCLUDE_ASM("scripter/nislist", tNISList_IsListFull);
#ifdef SKIP_ASM
extern "C" void cCircularBuffer_IsFull__FPv(int);

/**
 * Asks the NIS list's entry buffer (+0xC) whether it is full: cCircularBuffer_IsFull__FPv.
 *
 * The C declares no return value; the answer is left in the return register.
 *
 * @param nisList  the NIS list
 */
extern "C" void tNISList_IsListFull(int nisList) {
    cCircularBuffer_IsFull__FPv(nisList + 0xC);
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_IsPlayingScriptOwner);
#ifdef SKIP_ASM
/**
 * Returns whether @p obj is the script player of the NIS list's playing head entry.
 *
 * Requires the list to be playing (keNISListState_Playing) and the head to be a script (tNISList_IsVideo); compares @p
 * obj with cBXScriptEngine_GetRequestPlayerByReqHandle(ScriptEngine, head handle).
 *
 * @param obj  the InSeq script player (cScriptPlayerMain)
 * @return true when it is
 */
bool tNISList::IsPlayingScriptOwner(cScriptPlayerMain* obj)
{
    if (mState != keNISListState_Playing) {
        return false;
    }
    tNISListEntry* headEntry = (tNISListEntry*)cCircularBuffer_operatorIndex((char*)&mList, 0);
    if (IsVideo(headEntry) != 0) {
        return false;
    }
    return ((void*)obj) == ScriptEngine->GetRequestPlayerByReqHandle(headEntry->scriptHandle);
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_IsPlayingVideo);
#ifdef SKIP_ASM
/**
 * Returns whether the NIS list is playing (keNISListState_Playing) a video entry at its head (tNISList_IsVideo).
 *
 * @return 1 when playing a video, else 0
 */
int tNISList::IsPlayingVideo()
{
    if (mState != keNISListState_Playing) {
        return 0;
    }
    return IsVideo(cCircularBuffer_operatorIndex(&mList, 0));
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_IsPausedPendingNextScript);
#ifdef SKIP_ASM
/**
 * Says whether the playing NIS list is waiting for its next script to finish loading.
 *
 * True while playing (+0xA4 == 3) with the paused-on-loading flag (+0xA8, On Tour mPausedOnNextScriptLoading) set.
 * cSSXScriptEngine_Update shows the load indicator (cBXLoadIndicator::Show) while it is, if the "hud" UI state is up.
 *
 * @return 1 if paused pending the next script, else 0
 */
int tNISList::IsPausedPendingNextScript()
{
    int paused = 0;
    if (mState == keNISListState_Playing) {
        paused = mPausedOnNextScriptLoading != 0;
    }
    return paused;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_IsInTransition__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the NIS list is between scripts: returns its transition flag at +0xB0.
 *
 * @return the transition flag (nonzero during a transition)
 */
int tNISList_IsInTransition(void* vvself)
{
    tNISList* vself = (tNISList*)vvself;
    tNISList* self = (tNISList*)vself;
    return self->mInScriptTransition;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/nislist", tNISList_OnScriptPlay);
#ifdef SKIP_ASM
/**
 * Reacts to a script starting to play: for a script this NIS list owns, switches the custom irradiance.
 *
 * When tNISList_IsPlayingScriptOwner (On Tour IsPlayingScriptOwner) accepts the player and the script header from
 * GetSSXScriptHeader (GetSSXScriptHeader) starts with a non-zero byte, calls cRenderStateMan_setCustomIrradiance (On
 * Tour cRenderStateMan::setCustomIrradiance) with "TRANSP".
 *
 * @param requestHandle   the play request handle (On Tour requestHandle); unused
 * @param obj  the script player (On Tour cScriptPlayerMain*)
 */
void tNISList::OnScriptPlay(int requestHandle, cScriptPlayerMain* obj)
{
    if (IsPlayingScriptOwner((cScriptPlayerMain*)obj) != 0) {
        char* name = (char*)GetSSXScriptHeader(obj);
        char* msg = "TRANSP";
        if (*name != 0) {
            cRenderStateMan_setCustomIrradiance(msg);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/nislist", tNISList_OnScriptUpdate);
#ifdef SKIP_ASM
/**
 * Per-frame script callback: starts the transition to the next NIS once the playing script nears its end.
 *
 * Only for the list's own script player (tNISList_IsPlayingScriptOwner, On Tour IsPlayingScriptOwner) on the cut-scene
 * list (+0x4) and while the player's +0x1C word is 0: when the updates left
 * (cScriptPlayerMain::GetNumUpdatesToEndLeft()
 * + 1) drop to the script header's next-transition in-frame count (short at +0x12 of GetSSXScriptHeader's header),
 * calls tNISList_DoTransitionToNext (On Tour DoTransitionToNext). The current frame and frame delta that On Tour passes
 * are not declared (unused).
 *
 * @param requestHandle  the request handle (unused)
 * @param obj  the cScriptPlayerMain being updated
 */
void tNISList::OnScriptUpdate(int requestHandle, cScriptPlayerMain* obj)
{
    if (IsPlayingScriptOwner((cScriptPlayerMain*)obj) != 0 && mIsCutSceneHandler != 0 &&
        obj->mLoopScript == 0) {
        tSSXScriptHeader* name = (tSSXScriptHeader*)GetSSXScriptHeader(obj);
        if (obj->GetNumUpdatesToEndLeft() + 1 <= name->endFadeToTransitionFrames) {
            DoTransitionToNext();
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/nislist", tNISList_OnScriptStopping);
#ifdef SKIP_ASM
/**
 * Handles the NIS list's playing script starting to stop.
 *
 * Only for the list's own player (tNISList_IsPlayingScriptOwner): while a transition wait is pending (+0xB8) the
 * request is paused (cBXScriptEngine_PauseScript), then tNISList_WaitOnPendingNextScript checks whether the next script
 * must be waited for.
 *
 * @param requestHandle  the stopping script's request handle
 * @param obj  the stopping InSeq player
 */
void tNISList::OnScriptStopping(int requestHandle, cScriptPlayerMain* obj)
{
    if (IsPlayingScriptOwner((cScriptPlayerMain*)obj) != 0) {
        if (mTransitionWaitFrames != 0) {
            cBXScriptEngine_PauseScript(*(void**)this, requestHandle);
        }
        WaitOnPendingNextScript();
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/nislist", tNISList_OnScriptStop);
#ifdef SKIP_ASM
/**
 * Script stop callback: drops the custom irradiance the list's script had set.
 *
 * For the list's own script player (tNISList_IsPlayingScriptOwner, On Tour IsPlayingScriptOwner), when the script
 * header (GetSSXScriptHeader) starts with a non-empty name, calls cRenderStateMan_setCustomIrradiance(0) (On Tour
 * cRenderStateMan::setCustomIrradiance) to clear it.
 *
 * @param requestHandle  the request handle (unused)
 * @param obj  the cScriptPlayerMain that stopped
 */
void tNISList::OnScriptStop(int requestHandle, cScriptPlayerMain* obj)
{
    if (IsPlayingScriptOwner((cScriptPlayerMain*)obj) != 0) {
        if (*(char*)GetSSXScriptHeader(obj) != 0) {
            cRenderStateMan_setCustomIrradiance(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_SetupNextScript);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int cSSXScriptEngine_RequestScriptByCategory(void* self, int category, int a, int b, int c);


/**
 * Finds the next entry of the NIS list that can play, requesting its script or readying its video.
 *
 * Starting at @p index, an entry already requested is returned at once; a script entry is requested by index
 * (or by category when it has none) and returned when the request succeeds; a video entry readies its video
 * when no video player exists yet and is returned.
 *
 * @param index  entry to start searching at (On Tour startSearchIndex)
 * @param skipFlagged  nonzero to pass over entries with flag 2 (On Tour ignoreSkipInheritScripts)
 * @return the index of the entry set up, or -1 when none can be
 */
int tNISList::SetupNextScript(int index, bool skipFlagged)
{
    int count = mList.GetNumEntries();
    int i = index;
    for (; i < count; i++) {
        tNISListEntry* currEntry = (tNISListEntry*)cCircularBuffer_operatorIndex(&mList, i);
        if (skipFlagged && (currEntry->controlBits & 2))
            continue;
        if (currEntry->scriptHandle >= 0)
            return i;
        if (IsVideo(currEntry) == 0) {
            cSSXScriptEngine* eng = (cSSXScriptEngine*)(*(void**)this);
            if (currEntry->scriptIndex >= 0)
                currEntry->scriptHandle = eng->RequestScriptByIndex(currEntry->scriptIndex,
                                                                    currEntry->aiCharIndexMain,
                                                                    currEntry->aiCharIndexSupport0,
                                                                    currEntry->aiCharIndexSupport1);
            else
                currEntry->scriptHandle = cSSXScriptEngine_RequestScriptByCategory(*(void**)this, currEntry->category,
                        currEntry->aiCharIndexMain, currEntry->aiCharIndexSupport0, currEntry->aiCharIndexSupport1);
            if (currEntry->scriptHandle >= 0)
                return i;
        } else {
            if (mpNISEngine->mpPlayer == 0) {
                const tVideoDB* videoEntry = GetVideoDBRecord(currEntry);
                if (mpNISEngine->ReadyVideo(videoEntry->pFileName) != 0)
                    currEntry->scriptHandle = 0;
            }
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_RemoveFromHead);
#ifdef SKIP_ASM
/**
 * Removes up to @p n entries from the head of a NIS list, releasing what each one holds.
 *
 * Stops early when the buffer is empty (cCircularBuffer_IsEmpty). An entry with a handle (+0xC >= 0) releases its
 * script request (cBXScriptEngine_ReleaseRequest) or, for a video, sends the video record's music event when the video
 * engine is playing (mpNISEngine->mIsPlaying): the end event (+0x18 of the tNISList_GetVideoDBRecord record) once
 * cVidEngine_IsVideoOnLastFrame reports the video done, else the skip event (+0x14), through virtual slot 4 of the
 * bxAudio sound system (cAudioInterface_bxAudio, +0x118); then resets the video engine (cVidEngine_ResetVideoEngine).
 * Each entry is then popped (cCircularBuffer_RemoveFromHead).
 *
 * @param n  the number of entries to remove
 */
void tNISList::RemoveFromHead(int n)
{
    while (n != 0) {
        if (mList.IsEmpty() != 0) {
            return;
        }
        tNISListEntry cmd = *(tNISListEntry*)cCircularBuffer_operatorIndex(&mList, 0);
        if (cmd.scriptHandle >= 0) {
            if (IsVideo(&cmd) == 0) {
                cBXScriptEngine_ReleaseRequest(*(void**)this, cmd.scriptHandle);
            } else {
                if (mpNISEngine->mIsPlaying != 0) {
                    const tVideoDB* ent = GetVideoDBRecord(&cmd);
                    int snd;
                    if (mpNISEngine->IsVideoOnLastFrame() != 0) {
                        snd = ent->musicEventEnd;
                    } else {
                        snd = ent->musicEventSkip;
                    }
                    if (snd >= 0) {
                        cSSXAudio* soundMan = cAudioInterface::bxAudio();
                        cMusicSys& sys = *soundMan;
                        soundMan->SetMusicState(snd);
                    }
                }
                mpNISEngine->ResetVideoEngine();
            }
        }
        mList.RemoveFromHead(0);
        n--;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_WaitOnPendingNextScript);
#ifdef SKIP_ASM
/**
 * Pauses the NIS list on loading while its pending entry (+0xBC) is still loading.
 *
 * The pending entry is still loading when its script request waits for data (cBXScriptEngine_GetRequestState returns
 * keScriptRequestState_DataPending)
 * or, for a video, it has no handle (scriptHandle < 0); then tNISList_DoPause(self, 1, 1) pauses the list. Nothing
 * happens with nothing pending.
 */
void tNISList::WaitOnPendingNextScript()
{
    int idx = mNextPendingScriptIndex;
    if (idx >= 0) {
        void* list = (char*)&mList;
        tNISListEntry* nextEntry = cCircularBuffer_operatorIndex(list, idx);
        int ok;
        if (IsVideo(nextEntry) == 0) {
            ok = cBXScriptEngine_GetRequestState(*(void**)this,
                               cCircularBuffer_operatorIndex(list, mNextPendingScriptIndex)->scriptHandle)
                 == keScriptRequestState_DataPending;
        } else {
            ok = nextEntry->scriptHandle < 0;
        }
        if (ok) {
            DoPause(true, true);
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_CheckOnLoading);
#ifdef SKIP_ASM
/**
 * Moves a loading NIS list (keNISListState_Loading) to keNISListState_Ready once its head is ready.
 *
 * A head video counts as ready at once; a head script when its request state (cBXScriptEngine_GetRequestState) is
 * keScriptRequestState_Ready.
 */
void tNISList::CheckOnLoading()
{
    if (mState == keNISListState_Loading) {
        tNISListEntry* headEntry = (tNISListEntry*)((char*)cCircularBuffer_operatorIndex((char*)&mList, 0));
        if (IsVideo(headEntry) == 0) {
            int requestState = cBXScriptEngine_GetRequestState(*(void**)this, headEntry->scriptHandle);
            if (requestState == keScriptRequestState_Ready) {
                mState = requestState;
            }
        } else {
            mState = keNISListState_Ready;
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_PlayNextScriptOnAvailable);
#ifdef SKIP_ASM
/**
 * Plays the NIS list's next script when it is available: tNISList_WaitOnPendingNextScript first, then
 * tNISList_PlayNextScript unless the list is now paused on loading (+0xA8).
 */
void tNISList::PlayNextScriptOnAvailable()
{
    WaitOnPendingNextScript();
    if (mPausedOnNextScriptLoading == 0) {
        PlayNextScript();
    }
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_PlayNextScript);
#ifdef SKIP_ASM
extern "C" void cSSXScriptEngine_PlayRequestScript(void* self, int val, int key, bool b, bool c);



/**
 * Moves a NIS list on to its pending entry, or ends the list when nothing is pending.
 *
 * With a pending entry (+0xBC > 0): clears the skip (+0xC8), drops the entries before it (tNISList_RemoveFromHead),
 * clears the skip position (+0xC0) and pending index, and starts the new head: a script with
 * cSSXScriptEngine_PlayRequestScript (view index +0x8, bit 3 of its control bits) and the engine's virtual slot 6
 * (cSSXScriptEngine_ForcePlayUpdate), a video with cVidEngine_PlayVideo. A running script transition (+0xB0) sets the
 * start-transition flag (+0xAC); the next entry is set up as pending. Otherwise the list is reset without transitions
 * (tNISList_Reset) and, on the cut-scene list (+0x4), the game's fade (+0x64 of the game) gets
 * cCutSceneTransitionMan_EndCutScene with the transition manager's remaining time
 * (cTransitionMan_GetTransitionTimeLeft) when a script transition was running and the manager is busy, else 0.5.
 *
 */
void tNISList::PlayNextScript()
{
    if (mNextPendingScriptIndex > 0) {
        mDoSkip = 0;
        RemoveFromHead(mNextPendingScriptIndex);
        mNumScriptsToSkipInProgress = 0;
        mNextPendingScriptIndex = -1;
        tNISListEntry* cmd = (tNISListEntry*)cCircularBuffer_operatorIndex(&mList, 0);
        if (IsVideo(cmd) == 0) {
            cSSXScriptEngine_PlayRequestScript(*(void**)this, mViewIndex, cmd->scriptHandle, false,
                    (cmd->controlBits >> 3) & 1);
            mpNISEngine->ForcePlayUpdate(cmd->scriptHandle);
        } else {
            mpNISEngine->PlayVideo();
        }
        if (mInScriptTransition != 0) {
            mIsStartTransition = 1;
        }
        mNextPendingScriptIndex = SetupNextScript(1, false);
    } else {
        int wasOn = mInScriptTransition;
        Reset(false);
        if (mIsCutSceneHandler != 0) {
            cGame* app = SSXApp->Game;
            cCutSceneTransitionMan* fade = app->CutSceneTransitionMan;
            cTransitionMan* transitionMan = app->getTransitionMan(0);
            if (wasOn != 0 && transitionMan->mbPlayingTransition != 0) {
                fade->EndCutScene(transitionMan->GetTransitionTimeLeft());
            } else {
                fade->EndCutScene(0.5f);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_DoTransitionToNext);
#ifdef SKIP_ASM
extern "C" void cTransitionMan_StartTransition(void* snd, int initiator, int transitionIn, int transitionOut,
        float inTime, float holdTime, float outTime, bool useScreenGrab, int externalTimePercentage);
extern "C" void cTransitionMan_StartTransitionOut(void* snd, int a1, int h, float t);



// The unit declares tNISList_DoTransitionToNext as void; it returns whether it handled the update.

/**
 * Starts the transition from the current NIS entry into the next, or reports one already running.
 *
 * With a script transition running (+0xB0, On Tour mInScriptTransition) it returns 1, unless the start flag (+0xAC,
 * mIsStartTransition) is set: then it ends the transition (cTransitionMan_EndTransition on the game's transition
 * manager, cGame::getTransitionMan(Game, 0)) and returns 0. Otherwise it ends any transition and builds the next one.
 * For a script head entry it reads the next-transition record of the script header (GetSSXScriptHeader of the request's
 * player: type +0x10, colour +0x11, in/hold/out frame shorts +0x12..+0x16, 1/60 s each): keScriptTransition_CrossFade
 * is a screen grab (cTransitionMan_StartTransitionScreenGrab) with no wait, any other type a full transition
 * (cTransitionMan_StartTransition with two cSSXScriptEngine_MakeTransitionObject objects; returns 0 if none can be
 * made) whose in+hold frames go to +0xB8 (mTransitionWaitFrames). A video entry uses its video record
 * (tNISList_GetVideoDBRecord, On Tour GetVideoDBRecord) for a transition out (cTransitionMan_StartTransitionOut) or a
 * screen grab. A positive wait sets +0xB0 and clears +0xAC.
 *
 * @return +0xB0: 1 while a script transition is running
 */
int tNISList::DoTransitionToNext()
{
    if (mInScriptTransition != 0) {
        if (mIsStartTransition != 0) {
            SSXApp->Game->getTransitionMan(0)->EndTransition();
            return 0;
        }
        return 1;
    }
    tNISListEntry* item = cCircularBuffer_operatorIndex(&mList.mBuffer[0], 0);
    if (IsVideo(item) == 0) {
        tSSXScriptHeader* transitionInfo = (tSSXScriptHeader*)GetSSXScriptHeader(
            ScriptEngine->GetRequestPlayerByReqHandle(item->scriptHandle));
        cTransitionMan* snd = (cTransitionMan*)SSXApp->Game->getTransitionMan(0);
        if (snd->mbPlayingTransition != 0) {
            snd->EndTransition();
        }
        if (transitionInfo->endFadeToTransitionFrames + transitionInfo->endHoldTransitionFrames + transitionInfo->endFadeFromTransitionFrames > 0) {
            if (transitionInfo->endTransitionType != keScriptTransition_CrossFade) {
                int transition = cSSXScriptEngine_MakeTransitionObject(*(void**)this,
                        transitionInfo->endTransitionType, transitionInfo->endTransitionColour);
                if (transition == 0) {
                    return 0;
                }
                int transitionOut = cSSXScriptEngine_MakeTransitionObject(*(void**)this,
                        transitionInfo->endTransitionType, transitionInfo->endTransitionColour);
                cTransitionMan_StartTransition(snd, 2, transition, transitionOut,
                        (float)transitionInfo->endFadeToTransitionFrames * (1.0f / 60.0f),
                        (float)transitionInfo->endHoldTransitionFrames * (1.0f / 60.0f),
                        (float)transitionInfo->endFadeFromTransitionFrames * (1.0f / 60.0f), false, 0);
                mTransitionWaitFrames = transitionInfo->endFadeToTransitionFrames +
                        transitionInfo->endHoldTransitionFrames;
            } else {
                int transition = cSSXScriptEngine_MakeTransitionObject(ScriptEngine, keScriptTransition_CrossFade,
                    transitionInfo->endTransitionColour);
                cTransitionMan_StartTransitionScreenGrab(
                        snd, 2, transition, (float)transitionInfo->endFadeToTransitionFrames * (1.0f / 60.0f), 0);
                mTransitionWaitFrames = 0;
            }
            if (mTransitionWaitFrames > 0) {
                mIsStartTransition = 0;
                mInScriptTransition = 1;
            }
        }
    } else {
        const tVideoDB* videoInfo = GetVideoDBRecord(item);
        cTransitionMan* snd = (cTransitionMan*)SSXApp->Game->getTransitionMan(0);
        if (snd->mbPlayingTransition != 0) {
            snd->EndTransition();
        }
        if (0.0f < videoInfo->transitionOutTime) {
            if (videoInfo->transitionOut != keScriptTransition_CrossFade) {
                int transition = cSSXScriptEngine_MakeTransitionObject(*(void**)this, videoInfo->transitionOut,
                        videoInfo->transitionColour);
                cTransitionMan_StartTransitionOut(snd, 2, transition, videoInfo->transitionOutTime);
                mTransitionWaitFrames = 0;
            } else {
                int transition = cSSXScriptEngine_MakeTransitionObject(ScriptEngine, keScriptTransition_CrossFade,
                    videoInfo->transitionColour);
                cTransitionMan_StartTransitionScreenGrab(snd, 2, transition, videoInfo->transitionOutTime, 0);
                mTransitionWaitFrames = 0;
            }
        }
    }
    return mInScriptTransition;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_DoPause);
#ifdef SKIP_ASM
// The unit declares tNISList_DoPause as returning void*; the body returns nothing. Bind by asm label.

/**
 * Pauses or resumes a playing NIS list, through either the pause count or the pause-on-loading flag.
 *
 * Does nothing unless playing (3). With @p hard 0 the pause count (+0xC4) goes up or down and only the 0-to-1 or 1-to-0
 * step acts, and not while paused on loading (+0xA8). With @p hard set the pause-on-loading flag is set to @p on and
 * acts only when it changed and no counted pause is held. Acting pauses the head (a script request in states 3-5 with
 * cBXScriptEngine_PauseScript; a video with cVidEngine_PauseVideo) or resumes it (a paused request,
 * keScriptRequestState_Paused, with cBXScriptEngine_ResumeScript; a video with cVidEngine_PauseVideo), and on the
 * cut-scene list (+0x4) passes the same flag to the game's cut-scene transition manager (cCutSceneTransitionMan_Pause)
 * and, when busy (+0x44), to the transition manager (cTransitionMan_PauseTransition).
 *
 * @param on  nonzero to pause, 0 to resume
 * @param hard  nonzero for the pause-on-loading flag, 0 for the pause count
 */
void tNISList::DoPause(bool on, bool hard)
{
    if (mState != keNISListState_Playing) {
        return;
    }
    if (hard == 0) {
        int prevPauses = mNumPause;
        if (on) {
            mNumPause = prevPauses + 1;
            if (prevPauses != 0) {
                return;
            }
        } else {
            if (prevPauses <= 0) {
                return;
            }
            int remainingPauses = prevPauses - 1;
            mNumPause = remainingPauses;
            if (remainingPauses != 0) {
                return;
            }
        }
        if (mPausedOnNextScriptLoading) {
            return;
        }
    } else {
        if (mPausedOnNextScriptLoading == on) {
            return;
        }
        mPausedOnNextScriptLoading = on;
        if (mNumPause) {
            return;
        }
    }
    if (on) {
        tNISListEntry* it = (tNISListEntry*)cCircularBuffer_operatorIndex(((char*)&mList), 0);
        if (IsVideo(it) == 0) {
            int st = mpNISEngine->GetRequestState(it->scriptHandle);
            if (st >= keScriptRequestState_PlayPending && st <= keScriptRequestState_Paused) {
                mpNISEngine->PauseScript(it->scriptHandle);
            }
        } else {
            mpNISEngine->PauseVideo(true);
        }
        if (mIsCutSceneHandler) {
            SSXApp->Game->CutSceneTransitionMan->Pause(true);
            cTransitionMan* transitionMan = (cTransitionMan*)SSXApp->Game->getTransitionMan(0);
            if (transitionMan->mbPlayingTransition) {
                transitionMan->PauseTransition(true);
            }
        }
    } else {
        tNISListEntry* it = (tNISListEntry*)cCircularBuffer_operatorIndex(((char*)&mList), 0);
        if (IsVideo(it) == 0) {
            int requestState = mpNISEngine->GetRequestState(it->scriptHandle);
            if (requestState == keScriptRequestState_Paused) {
                mpNISEngine->ResumeScript(it->scriptHandle);
            }
        } else {
            mpNISEngine->PauseVideo(false);
        }
        if (mIsCutSceneHandler) {
            SSXApp->Game->CutSceneTransitionMan->Pause(false);
            cTransitionMan* transitionMan = (cTransitionMan*)SSXApp->Game->getTransitionMan(0);
            if (transitionMan->mbPlayingTransition) {
                transitionMan->PauseTransition(false);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_IsVideo);
#ifdef SKIP_ASM
/**
 * Returns whether a NIS list entry is a video: its category (+0x0) is 29 or more.
 *
 * @param entry  the list entry
 * @return true for a video, false for a script
 */
bool tNISList::IsVideo(tNISListEntry* entry)
{
    return *(int*)entry >= 29;
}
#endif

//100%
INCLUDE_ASM("scripter/nislist", tNISList_GetVideoDBRecord);
#ifdef SKIP_ASM
struct sDmCfg7DE8 {
    unsigned int flags;
    int v[(0x288 - 4) / 4];
};

extern sDmCfg7DE8 cBEOptionInterface_mOption;
extern tVideoDB D_004823DC[];
extern tVideoDB D_0048247C[];

/**
 * Returns the video record (0x1C bytes: file name, transition out, colour, out time, music events) for a NIS list video
 * entry.
 *
 * Calls cBE_getInterface_Fv(cBE_getBE(), 4), copies the whole cBEOptionInterface_mOption block to the stack to test its
 * flags, and picks the table at 0x00482708 when the widescreen setting (tBEOptionDB::iUseWidescreen, bits 20-21) is
 * kWidescreen_Anamorphic, else the one at 0x004827A8. The symbols
 * D_004823DC and D_0048247C are those tables less 29 records, so the entry's category (+0x0, 29-31) indexes them
 * directly.
 *
 * @param pEntry  the list entry (its category is the video category)
 * @return the video record
 */
const tVideoDB* tNISList::GetVideoDBRecord(tNISListEntry* pEntry)
{
    cBE::getBE()->getInterface(4);
    sDmCfg7DE8 cfg = cBEOptionInterface_mOption;
    if ((cfg.flags & kOptionWidescreenMask) != kWidescreen_Anamorphic << kOptionWidescreenShift) {
        return &D_0048247C[pEntry->category];
    }
    return &D_004823DC[pEntry->category];
}
#endif
