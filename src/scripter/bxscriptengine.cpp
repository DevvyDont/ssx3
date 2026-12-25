#include "common.h"
#include "scripter/scriptentitycam.h"
#include "scripter/scriptobjtransition.h"
#include "scripter/scriptentity.h"
#include "inseq/scriptplayerentity.h"
#include "inseq/scriptplayermain.h"
#include "scripter/bxscriptengine.h"
#include "inseq/inseq.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#if !RETAIL_VTABLES
#include "scripter/scriptobjcammgr.h"     // the camera manager's class (Pause / ResumeObjScript's host calls)
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", SetupBXEngine__15cBXScriptEngineiii);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d), like cMemMan_alloc.
#if !RETAIL_VTABLES
// Host build: the game's tagged operator new (cMemMan_alloc) for SetupBXEngine's new-expression.
#endif /* !RETAIL_VTABLES */

/**
 * Sets up the BX script engine: allocates the InSeq sequencer with its heap and an empty script database.
 *
 * Allocates @p heapSize bytes of "InSeqHeap" (mpInSeqHeap), creates the 0x20-byte "InSeq" sequencer (mpInSeq)
 * over that heap with this engine's cInSeqComm interface (+0x2AC), and allocates and zeroes @p scriptDatabaseSize
 * 8-byte "BXScriptDatabase" entries (mpScriptDatabase, count in mScriptDatabaseSize).
 *
 * @param scriptDatabaseSize  number of script database entries
 * @param maxUniqueAnimPlayers  passed to cInSeq::cInSeq() as its script limit (cInSeq's maxScripts)
 * @param heapSize  InSeq heap size in bytes
 */
void cBXScriptEngine::SetupBXEngine(int scriptDatabaseSize, int maxUniqueAnimPlayers, int heapSize)
{
    mpInSeqHeap = (char*)operator_new(heapSize, "InSeqHeap", 0, 0);
    mpInSeq = new ("InSeq", 0, 0) cInSeq(mpInSeqHeap, heapSize, maxUniqueAnimPlayers, this);
    mScriptDatabaseSize = scriptDatabaseSize;
    mpScriptDatabase = (tBXScriptState*)operator_new(scriptDatabaseSize * 8, "BXScriptDatabase", 0, 0);
    for (int i = 0; i < mScriptDatabaseSize; i++) {
        mpScriptDatabase[i].pScriptData = 0;
        mpScriptDatabase[i].numLocks = 0;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", PurgeBXEngine__15cBXScriptEngine);
#ifdef SKIP_ASM
/**
 * Tears down the BX script engine's script database, InSeq sequencer and InSeq heap.
 *
 * Does nothing unless mpScriptDatabase was allocated (SetupBXEngine). Otherwise it stops every script, releases every
 * script request, removes every database object, frees the database and zeroes its size, destroys mpInSeq
 * (destructor flags 3), frees mpInSeqHeap, and finally calls ResetInstVars().
 */
void cBXScriptEngine::PurgeBXEngine()
{
    if (mpScriptDatabase != 0) {
        StopScriptAll();
        ReleaseRequestAll();
        RemoveObjectAll();
        if (mpScriptDatabase != 0) {
            cMemMan_free(mpScriptDatabase);
        }
        mpScriptDatabase = 0;
        mScriptDatabaseSize = 0;
        delete mpInSeq;
        mpInSeq = 0;
        if (mpInSeqHeap != 0) {
            cMemMan_free(mpInSeqHeap);
        }
        mpInSeqHeap = 0;
        ResetInstVars();
    }
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", Update__15cBXScriptEngine);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).



// Retail builds compile the per-state debug hooks to nothing.
static inline void slotNop_2820B0(void* self, void* slot) {}
/**
 * Per-frame update of the script engine.
 *
 * Calls cInSeq::UpdateFrame() on the sequencer (mpInSeq), then for each of the 16 requests that is data pending runs
 * its pending-state handler by request type: an animation request goes to UpdatePendingRequestState, the other states
 * to slotNop_2820B0 (On Tour does this in UpdatePendingRequestState).
 */
void cBXScriptEngine::Update()
{
    int i;
    mpInSeq->UpdateFrame();
    for (i = 0; i < 16; i++) {
        tScriptRequestInfo* request = &((&mScriptRequests[0]))[i];
        if (request->requestType == keScriptRequestType_Unused) {
            continue;
        }
        if (request->requestType == keScriptRequestType_Animation) {
            switch (request->state) {
            case keScriptRequestState_Invalid: slotNop_2820B0(this, request); break;
            case keScriptRequestState_DataPending: UpdatePendingRequestState(request); break;
            case keScriptRequestState_Ready: slotNop_2820B0(this, request); break;
            case keScriptRequestState_PlayPending: slotNop_2820B0(this, request); break;
            case keScriptRequestState_Playing: slotNop_2820B0(this, request); break;
            case keScriptRequestState_Paused: slotNop_2820B0(this, request); break;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", AttachScript__15cBXScriptEnginePvi);
#ifdef SKIP_ASM
/**
 * Attaches script data to script database slot @p scriptIndex, unless the slot already holds data.
 *
 * Stores @p pScriptData in mpScriptDatabase[@p scriptIndex]. cSSXScriptEngine::OnAttachData calls it for each loaded
 * bank.
 *
 * @param pScriptData  the script data
 * @param scriptIndex  the script index
 * @return true when attached, false when the slot was taken
 */
bool cBXScriptEngine::AttachScript(void* pScriptData, int scriptIndex)
{
    if (mpScriptDatabase[scriptIndex].pScriptData != 0) {
        return false;
    }
    mpScriptDatabase[scriptIndex].pScriptData = (const char*)pScriptData;
    return true;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", DetachScript__15cBXScriptEnginei);
#ifdef SKIP_ASM
/**
 * Detaches the script data from script database slot @p scriptIndex and returns it.
 *
 * Clears the data of mpScriptDatabase[@p scriptIndex]. cSSXScriptEngine::OnDetachData calls it.
 *
 * @param scriptIndex  the script index
 * @return the detached script data, or 0 when the slot was empty
 */
void* cBXScriptEngine::DetachScript(int scriptIndex)
{
    tBXScriptState* slots = mpScriptDatabase;
    void* pScriptData = (void*)slots[scriptIndex].pScriptData;
    if (pScriptData == 0) {
        return 0;
    }
    slots[scriptIndex].pScriptData = 0;
    return pScriptData;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", RequestAnimationScript__15cBXScriptEngineiPv);
#ifdef SKIP_ASM
// cScriptPlayerMain::SetUserData (unit inseq/scriptplayermain, declared (void*, int) there), bound to its retail
// symbol.




/**
 * Creates an animation script request for script @p scriptIndex and returns its handle.
 *
 * Takes a free request from mScriptRequests with CreateNewRequest. When mpScriptDatabase[@p scriptIndex] holds no data
 * yet, the request waits for it (data pending, with loadingScriptIndex and loadPending set); the engine's virtual at
 * vtable slot 7 (cSSXScriptEngine::OnDataUnavailable) is asked to fetch it, and on refusal the request is reset with
 * ResetRequest and -1 is returned. Otherwise the request is ready: an InSeq player is readied (cInSeq::ReadyPlayer,
 * cInSeq::GetPlayer on mpInSeq), stored in pPlayer and given the request as user data (cScriptPlayerMain::SetUserData),
 * and the script's lock count goes up. @p pUserData is stored in the request.
 *
 * Likely bug: CreateNewRequest returns 0 when all 16 requests are in use, and the result is used unchecked.
 *
 * @param scriptIndex  the script index
 * @param pUserData  user data stored with the request
 * @return the request handle, or -1 when the data cannot be had
 */
int cBXScriptEngine::RequestAnimationScript(int scriptIndex, void* pUserData)
{
    tBXScriptState* scriptState = &mpScriptDatabase[scriptIndex];
    tScriptRequestInfo* request = CreateNewRequest(keScriptRequestType_Animation);
    if (scriptState->pScriptData == 0) {
        request->loadingScriptIndex = scriptIndex;
        request->state = keScriptRequestState_DataPending;
        request->loadPending = 1;
        if (!OnDataUnavailable(scriptIndex)) {
            request->state = keScriptRequestState_Reset;
            ResetRequest(request);
            return -1;
        }
    } else {
        request->data.animFields.animScriptIndex = scriptIndex;
        request->state = keScriptRequestState_Ready;
        int playerID = mpInSeq->ReadyPlayer(scriptState->pScriptData);
        cScriptPlayerMain* player = (cScriptPlayerMain*)mpInSeq->GetPlayer(playerID);
        request->pPlayer = player;
        player->SetUserData(request);
        scriptState->numLocks++;
    }
    request->pUserData = pUserData;
    return request->requestHandle;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", PlayScript__15cBXScriptEngineibT2);
#ifdef SKIP_ASM
/**
 * Starts playing a ready script request and returns its state.
 *
 * Looks the request up with GetRequest (0 for a free handle). Only a ready request is started: @p autoRecycle goes to
 * purgeAfterPlay, and an animation request becomes play pending and its player is started with cInSeq::Play on
 * mpInSeq. Any other state is returned unchanged.
 *
 * @param requestHandle  the request handle
 * @param autoRecycle  nonzero to release the request when it finishes playing
 * @param loop  passed to cInSeq::Play
 * @return the request state afterwards, or keScriptRequestState_Invalid for a free handle
 */
eScriptRequestState cBXScriptEngine::PlayScript(int requestHandle, bool autoRecycle, bool loop)
{
    tScriptRequestInfo* request = GetRequest(requestHandle);
    if (request == 0) {
        return keScriptRequestState_Invalid;
    }
    eScriptRequestState state = request->state;
    if (state != keScriptRequestState_Ready) {
        return state;
    }
    request->purgeAfterPlay = autoRecycle;
    if (request->requestType == keScriptRequestType_Animation) {
        request->state = keScriptRequestState_PlayPending;
        mpInSeq->Play(request->pPlayer->mID, loop);
    }
    return request->state;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", StopScript__15cBXScriptEnginei);
#ifdef SKIP_ASM
/**
 * Stops a script request's InSeq player if it is running.
 *
 * Looks the request up with GetRequest and calls cInSeq::Stop on mpInSeq for its player's mID when the player (pPlayer)
 * exists, its mPlayState is not 0 (stopped), and the request is an animation request.
 *
 * Quirk: the lookup result is not checked, so a free handle would be dereferenced; the callers only pass live requests.
 *
 * @param requestHandle  the request handle
 */
void cBXScriptEngine::StopScript(int requestHandle)
{
    tScriptRequestInfo* request = GetRequest(requestHandle);
    cScriptPlayerMain* player = request->pPlayer;
    if (player != 0 && player->mPlayState != 0 && request->requestType == keScriptRequestType_Animation) {
        mpInSeq->Stop(player->mID);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/bxscriptengine", StopScriptAll__15cBXScriptEngine);
#ifdef SKIP_ASM
/**
 * Stops the script of every script request that has a player.
 *
 * Walks the 16 mScriptRequests and, for each whose pPlayer is set, calls StopScript() with the request's handle, which
 * stops that script in the InSeq sequencer when it is running.
 */
void cBXScriptEngine::StopScriptAll()
{
    for (int i = 0; i < 16; i++) {
        tScriptRequestInfo* slot = &((&mScriptRequests[0]))[i];
        if (slot->pPlayer != 0) {
            StopScript(slot->requestHandle);
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", ReleaseRequestAll__15cBXScriptEngine);
#ifdef SKIP_ASM
/**
 * Releases every script request that is still in use.
 *
 * Walks the 16 mScriptRequests and calls ReleaseRequest() with the handle of each whose requestType is not Unused;
 * that runs the request type's cleanup, releases its player and database reference and returns the slot to the free
 * list.
 */
void cBXScriptEngine::ReleaseRequestAll()
{
    for (int i = 0; i < 16; i++) {
        tScriptRequestInfo* slot = &((&mScriptRequests[0]))[i];
        if (slot->requestType != keScriptRequestType_Unused) {
            ReleaseRequest(slot->requestHandle);
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", ForcePlayUpdate__15cBXScriptEnginei);
#ifdef SKIP_ASM
/**
 * Forces an immediate frame update of a playing script request.
 *
 * Finds the request record with GetRequest. When it exists and is play pending or playing (OnInSeqPlay moves the
 * first to the second), runs cScriptPlayerMain::UpdateFrame (On Tour cScriptPlayerMain::UpdateFrame) on the request's
 * player. cSSXScriptEngine::ForcePlayUpdate calls it before updating its camera managers.
 *
 * @param requestHandle  the request handle
 * @return true if the player was updated, false for an unknown or idle request
 */
bool cBXScriptEngine::ForcePlayUpdate(int requestHandle)
{
    tScriptRequestInfo* request = GetRequest(requestHandle);
    if (request == 0) {
        return false;
    }
    eScriptRequestState state = request->state;
    if (state == keScriptRequestState_PlayPending || state == keScriptRequestState_Playing) {
        request->pPlayer->UpdateFrame();
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", SetScriptPlayRate__15cBXScriptEngineif);
#ifdef SKIP_ASM
/**
 * Sets the play rate of a script request, or remembers it until the request's data arrives.
 *
 * Rates below 0.01 are refused. A data-pending request keeps the rate in playSpeedRequest for
 * UpdatePendingRequestState to apply; otherwise the rate goes to its player with cScriptPlayerMain::SetPlaySpeed.
 *
 * @param requestHandle  the request handle
 * @param playRate  the new play rate
 * @return true when set or stored, false for a rate below 0.01 or a free handle
 */
bool cBXScriptEngine::SetScriptPlayRate(int requestHandle, float playRate)
{
    if (playRate < 0.01f) return false;
    tScriptRequestInfo* request = GetRequest(requestHandle);
    if (request == 0) return false;
    if (request->state == keScriptRequestState_DataPending) {
        request->playSpeedRequest = playRate;
        return true;
    }
    request->pPlayer->SetPlaySpeed(playRate);
    return true;
}
#endif
//100%
INCLUDE_ASM("scripter/bxscriptengine", SetRequestUserData__15cBXScriptEngineP17cScriptPlayerMainPv);
#ifdef SKIP_ASM
/**
 * Replaces the user data of the request bound to InSeq player @p pPlayer and returns the old value.
 *
 * The request is the player's mpUserData (set by cScriptPlayerMain::SetUserData).
 *
 * @param pPlayer  the InSeq player
 * @param pUserData  the new user data
 * @return the previous user data
 */
void* cBXScriptEngine::SetRequestUserData(cScriptPlayerMain* pPlayer, void* pUserData)
{
    tScriptRequestInfo* request = (tScriptRequestInfo*)pPlayer->mpUserData;
    void* previous = request->pUserData;
    request->pUserData = pUserData;
    return previous;
}
#endif
//100%
INCLUDE_ASM("scripter/bxscriptengine", SetRequestUserData__15cBXScriptEngineiPv);
#ifdef SKIP_ASM
/**
 * Replaces the user data of script request @p requestHandle and returns the old value.
 *
 * Quirk: the GetRequest result is not checked, so a free handle would be dereferenced.
 *
 * @param requestHandle  the request handle
 * @param pUserData  the new user data
 * @return the previous user data
 */
void* cBXScriptEngine::SetRequestUserData(int requestHandle, void* pUserData)
{
    tScriptRequestInfo* request = GetRequest(requestHandle);
    void* previous = request->pUserData;
    request->pUserData = pUserData;
    return previous;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", ReleaseRequest__15cBXScriptEnginei);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Releases a script request: stops it, unbinds and recycles its player, drops its script lock, and frees the record.
 *
 * Does nothing but return Released for a free handle. Clears purgeAfterPlay, then by state: a request still waiting
 * for data calls the engine's virtual at vtable slot 8 (cSSXScriptEngine::OnPendingDataCancelled) with the pending
 * index while that script has no data; a request that is starting, playing or paused is stopped with StopScript. It
 * then calls the virtual at slot 12 (cSSXScriptEngine::OnReleaseRequest) with the handle and the user data. A player
 * gets its user data cleared (cScriptPlayerMain::SetUserData) and goes back to the InSeq pool (cInSeq::RecyclePlayer
 * with its ID). The lock count of the request's script in mpScriptDatabase drops, and at zero the virtual at slot 9
 * (cSSXScriptEngine::OnScriptDataReleased) is called. Last, the record is cleared with ResetRequest (its Reset state
 * store is overwritten there).
 *
 * @param requestHandle  the request handle
 * @return always keScriptRequestState_Released
 */
eScriptRequestState cBXScriptEngine::ReleaseRequest(int requestHandle)
{
    tScriptRequestInfo* request = GetRequest(requestHandle);
    if (request == 0 || request->requestType == keScriptRequestType_Unused) {
        return keScriptRequestState_Released;
    }
    request->purgeAfterPlay = 0;
    switch (request->state) {
    case keScriptRequestState_DataPending:
        {
            tBXScriptState* loadingState = mpScriptDatabase + request->loadingScriptIndex;
            if (loadingState->pScriptData == 0) {
                OnPendingDataCancelled(request->loadingScriptIndex);
            }
        }
        break;
    case keScriptRequestState_PlayPending:
    case keScriptRequestState_Playing:
    case keScriptRequestState_Paused:
        StopScript(requestHandle);
        break;
    case keScriptRequestState_Invalid:
    case keScriptRequestState_Ready:
    case keScriptRequestState_Released:
        break;
    }
    OnReleaseRequest(requestHandle, request->pUserData);
    if (request->pPlayer != 0) {
        request->pPlayer->SetUserData(0);
        mpInSeq->RecyclePlayer(request->pPlayer->mID);
    }
    if (request->data.animFields.animScriptIndex >= 0) {
        tBXScriptState* scriptState = mpScriptDatabase + request->data.animFields.animScriptIndex;
        if (--scriptState->numLocks == 0) {
            OnScriptDataReleased(request->data.animFields.animScriptIndex);
        }
    }
    request->state = keScriptRequestState_Reset;
    ResetRequest(request);
    return keScriptRequestState_Released;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", PauseAll__15cBXScriptEngine);
#ifdef SKIP_ASM
/**
 * Pauses every InSeq script player: cInSeq::PauseAll on mpInSeq.
 */
void cBXScriptEngine::PauseAll() {
    mpInSeq->PauseAll();
}
#endif
//100%
INCLUDE_ASM("scripter/bxscriptengine", ResumeAll__15cBXScriptEngine);
#ifdef SKIP_ASM
/**
 * Resumes every InSeq script player: cInSeq::ResumeAll on mpInSeq.
 */
void cBXScriptEngine::ResumeAll() {
    mpInSeq->ResumeAll();
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", PauseScript__15cBXScriptEnginei);
#ifdef SKIP_ASM
/**
 * Pauses script request @p requestHandle.
 *
 * Calls cScriptPlayerMain::Pause on the request's player (pPlayer) and marks the request paused when the player's
 * mNumPaused is above 0. The request is indexed directly in mScriptRequests without checking that it is live.
 *
 * @param requestHandle  the request handle (0-15)
 */
void cBXScriptEngine::PauseScript(int requestHandle)
{
    tScriptRequestInfo* request = &mScriptRequests[requestHandle];
    request->pPlayer->Pause();
    if (request->pPlayer->mNumPaused > 0) {
        request->state = keScriptRequestState_Paused;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", ResumeScript__15cBXScriptEnginei);
#ifdef SKIP_ASM
/**
 * Resumes script request @p requestHandle.
 *
 * Calls cScriptPlayerMain::Resume on the request's player. A paused request whose player is no longer paused
 * (mNumPaused at or below 0) goes back to playing when the player's mPlayState is Playing or PlayEnding, else to
 * play pending. The request is indexed directly in mScriptRequests.
 *
 * @param requestHandle  the request handle (0-15)
 */
void cBXScriptEngine::ResumeScript(int requestHandle)
{
    tScriptRequestInfo* request = &mScriptRequests[requestHandle];
    request->pPlayer->Resume();
    if (request->state == keScriptRequestState_Paused) {
        cScriptPlayerMain* player = request->pPlayer;
        if (player->mNumPaused <= 0) {
            int playState = player->mPlayState;
            if (playState == keScriptPlayState_Playing || playState == keScriptPlayState_PlayEnding) {
                request->state = keScriptRequestState_Playing;
            } else {
                request->state = keScriptRequestState_PlayPending;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", GetScriptEngine__15cBXScriptEngine);
#ifdef SKIP_ASM
extern int cBXScriptEngine_mpScriptEngine;

/**
 * Returns the base script engine instance, cBXScriptEngine_mpScriptEngine (set by cBXScriptEngine::cBXScriptEngine, cleared by its
 * destructor).
 *
 * @return the engine, or 0 when none exists
 */
int cBXScriptEngine::GetScriptEngine() {
    return cBXScriptEngine_mpScriptEngine;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", GetRequestState__15cBXScriptEnginei);
#ifdef SKIP_ASM
/**
 * Returns the state of script request @p requestHandle, first promoting it if its data has arrived.
 *
 * A data-pending request is passed to UpdatePendingRequestState, which makes it ready when its script data is
 * attached.
 *
 * @param requestHandle  the request handle
 * @return the request state, or keScriptRequestState_Invalid for a free handle
 */
eScriptRequestState cBXScriptEngine::GetRequestState(int requestHandle)
{
    tScriptRequestInfo* request = GetRequest(requestHandle);
    if (request == 0) {
        return keScriptRequestState_Invalid;
    }
    if (request->state == keScriptRequestState_DataPending) {
        UpdatePendingRequestState(request);
    }
    return request->state;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", GetRequestScriptIndex__15cBXScriptEnginei);
#ifdef SKIP_ASM
/**
 * Returns the script index of script request @p requestHandle.
 *
 * While the request waits for data that is the pending index (loadingScriptIndex); otherwise the bound index.
 *
 * @param requestHandle  the request handle
 * @return the script index, or -1 for a free handle
 */
int cBXScriptEngine::GetRequestScriptIndex(int requestHandle)
{
    tScriptRequestInfo* request = GetRequest(requestHandle);
    if (request == 0) return -1;
    if (request->state == keScriptRequestState_DataPending) return request->loadingScriptIndex;
    return request->data.animFields.animScriptIndex;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", IsRequestPlaybackEnding__15cBXScriptEnginei);
#ifdef SKIP_ASM
/**
 * Returns whether script request @p requestHandle is playing its end.
 *
 * A data-pending request is first updated with UpdatePendingRequestState. Only a playing or paused request can be
 * ending: then the result is whether its player's mPlayState is PlayEnding.
 *
 * @param requestHandle  the request handle
 * @return true when ending, else false (also for a free handle)
 */
bool cBXScriptEngine::IsRequestPlaybackEnding(int requestHandle)
{
    tScriptRequestInfo* request = GetRequest(requestHandle);
    if (request == 0) {
        return false;
    }
    if (request->state == keScriptRequestState_DataPending) {
        UpdatePendingRequestState(request);
    }
    if (request->state != keScriptRequestState_Playing && request->state != keScriptRequestState_Paused) {
        return false;
    }
    return request->pPlayer->mPlayState == keScriptPlayState_PlayEnding;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", ResetInstVars__15cBXScriptEngine);
#ifdef SKIP_ASM
/**
 * Resets the BX script engine's instance variables: the InSeq pointers and the 16 script request records.
 *
 * Zeroes mpInSeq and mpInSeqHeap without freeing them (PurgeBXEngine frees them first). Each request record gets its
 * index as its handle, no pending index (-1), and no player, state, type, flags or stored play rate; the script index
 * and the user data are left as they were.
 */
void cBXScriptEngine::ResetInstVars()
{
    int i;
    mpInSeq = 0;
    mpInSeqHeap = 0;
    for (i = 0; i < 16; i++) {
        mScriptRequests[i].requestHandle = i;
        mScriptRequests[i].requestType = keScriptRequestType_Unused;
        mScriptRequests[i].pPlayer = 0;
        mScriptRequests[i].state = keScriptRequestState_Invalid;
        mScriptRequests[i].purgeAfterPlay = 0;
        mScriptRequests[i].loadPending = 0;
        mScriptRequests[i].playSpeedRequest = 0.0f;
        mScriptRequests[i].loadingScriptIndex = -1;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", UpdatePendingRequestState__15cBXScriptEngineP18tScriptRequestInfo);
#ifdef SKIP_ASM
/**
 * Makes a data-pending script request ready once its script data has been attached.
 *
 * Does nothing while mpScriptDatabase[pending index] has no data. Otherwise binds the index, clears the pending index
 * (-1) and flag, marks the request ready, readies an InSeq player for the data (cInSeq::ReadyPlayer, cInSeq::GetPlayer
 * on mpInSeq), stores it in pPlayer with the request as its user data (cScriptPlayerMain::SetUserData), applies and
 * clears a stored play rate (cScriptPlayerMain::SetPlaySpeed) and raises the script's lock count.
 *
 * @param pRequest  the request record (an mScriptRequests entry)
 */
void cBXScriptEngine::UpdatePendingRequestState(tScriptRequestInfo* pRequest)
{
    tScriptRequestInfo* request = pRequest;
    int scriptIndex = request->loadingScriptIndex;
    tBXScriptState* scriptState = &mpScriptDatabase[scriptIndex];
    if (scriptState->pScriptData == 0) return;
    request->data.animFields.animScriptIndex = scriptIndex;
    request->loadingScriptIndex = -1;
    request->state = keScriptRequestState_Ready;
    request->loadPending = 0;
    int playerID = mpInSeq->ReadyPlayer(scriptState->pScriptData);
    cScriptPlayerMain* player = (cScriptPlayerMain*)mpInSeq->GetPlayer(playerID);
    request->pPlayer = player;
    player->SetUserData(request);
    if (request->playSpeedRequest > 0.0f) {
        request->pPlayer->SetPlaySpeed(request->playSpeedRequest);
        request->playSpeedRequest = 0.0f;
    }
    scriptState->numLocks++;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", OnInSeqPlay__15cBXScriptEngineP17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Sequencer callback for a script player that starts: notifies the owner and marks its request playing.
 *
 * The player's request record is its mpUserData. Calls virtual slot 10 of the engine's vtable (OnStartScript) with
 * the player and the request's script index and user data, then marks the request playing. On Tour asserts the
 * sequencer exists and the request was play pending; retail does not. cSSXScriptEngine::OnInSeqPlay forwards here.
 *
 * @param pPlayer  the cScriptPlayerMain that started
 */
void cBXScriptEngine::OnInSeqPlay(cScriptPlayerMain* pPlayer)
{
    tScriptRequestInfo* request = (tScriptRequestInfo*)pPlayer->mpUserData;
    OnStartScript(pPlayer, request->data.animFields.animScriptIndex, request->pUserData);
    request->state = keScriptRequestState_Playing;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", OnInSeqStop__15cBXScriptEngineP17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Sequencer callback for a script player that stops: notifies the owner, marks the request stopped and recycles it if
 * asked.
 *
 * Calls virtual slot 11 of the engine's vtable (OnStopScript) with the player and its request's script index and user
 * data, marks the request ready again and, when the request's purgeAfterPlay is set (PlayScript's autoRecycle),
 * releases the request by its handle with ReleaseRequest. cSSXScriptEngine::OnInSeqStop forwards here.
 *
 * @param pPlayer  the cScriptPlayerMain that stopped
 */
void cBXScriptEngine::OnInSeqStop(cScriptPlayerMain* pPlayer)
{
    tScriptRequestInfo* request = (tScriptRequestInfo*)pPlayer->mpUserData;
    OnStopScript(pPlayer, request->data.animFields.animScriptIndex, request->pUserData);
    request->state = keScriptRequestState_Ready;
    if (request->purgeAfterPlay != 0) {
        ReleaseRequest(request->requestHandle);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", OnInSeqRequestEntityCommInterface__15cBXScriptEngineP19cScriptPlayerEntityi);
#ifdef SKIP_ASM
/**
 * Finds the script entity that should drive InSeq player entity @p pEntity.
 *
 * Lists up to 30 candidate entities for the entity's owner player (its mpOwner's mID) with GetAvailableEntities and
 * returns the first whose virtual IsMatchingEntity (slot 5, e.g. cScriptObjRider::IsMatchingEntity) accepts
 * (@p pEntity, @p type).
 *
 * @param pEntity  the InSeq player entity
 * @param type  the entity type passed to the match test
 * @return the matching script entity, or 0
 */
cInSeqCommEntity* cBXScriptEngine::OnInSeqRequestEntityCommInterface(cScriptPlayerEntity* pEntity, int type)
{
    cScriptEntity* buf[30];
    cScriptEntity* found = 0;
    int n = GetAvailableEntities(pEntity->mpOwner->mID, buf, 30);
    for (int i = 0; i < n; i++) {
        cScriptEntity* candidate = buf[i];
        if (candidate->IsMatchingEntity(pEntity, type)) {
            found = candidate;
            break;
        }
    }
    return found;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", OnInSeqRemoteScriptPlayerReady__15cBXScriptEngineP17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Wraps a remotely started InSeq player in a new ready script request.
 *
 * Takes an animation request (CreateNewRequest), marks it ready with no script index (-1) and @p pPlayer as its
 * player, and binds the request as the player's user data (cScriptPlayerMain::SetUserData).
 *
 * Likely bug: the request is used unchecked when all 16 are in use.
 *
 * @param pPlayer  the InSeq player
 */
void cBXScriptEngine::OnInSeqRemoteScriptPlayerReady(cScriptPlayerMain* pPlayer)
{
    tScriptRequestInfo* request = CreateNewRequest(keScriptRequestType_Animation);
    request->state = keScriptRequestState_Ready;
    request->data.animFields.animScriptIndex = -1;
    request->pPlayer = pPlayer;
    pPlayer->SetUserData(request);
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", OnInSeqRemoteScriptPlayerDiscard__15cBXScriptEngineP17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Frees the script request bound to a discarded InSeq player.
 *
 * Takes the request from the player's mpUserData, marks it Reset and clears it with ResetRequest.
 *
 * @param pPlayer  the InSeq player
 */
void cBXScriptEngine::OnInSeqRemoteScriptPlayerDiscard(cScriptPlayerMain* pPlayer)
{
    tScriptRequestInfo* request = (tScriptRequestInfo*)pPlayer->mpUserData;
    request->state = keScriptRequestState_Reset;
    ResetRequest(request);
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", GetRequestUserData__15cBXScriptEngineP17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Returns the user data of the script request bound to InSeq player @p pPlayer (its mpUserData).
 *
 * @param pPlayer  the InSeq player
 * @return the request's user data
 */
void* cBXScriptEngine::GetRequestUserData(cScriptPlayerMain* pPlayer)
{
    tScriptRequestInfo* request = (tScriptRequestInfo*)pPlayer->mpUserData;
    return request->pUserData;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", cBXScriptEngine_GetRequestUserData1);
#ifdef SKIP_ASM
/**
 * Returns the user data of script request @p requestHandle.
 *
 * Quirk: the GetRequest result is not checked, so a free handle would be dereferenced.
 *
 * @param requestHandle  the request handle
 * @return the request's user data
 */
void* cBXScriptEngine::GetRequestUserData(int requestHandle)
{
    return GetRequest(requestHandle)->pUserData;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", GetRequestHandleFromPlayer__15cBXScriptEngineP17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Returns the handle (requestHandle) of the script request bound to InSeq player @p pPlayer (its mpUserData).
 *
 * cSSXScriptEngine's InSeq hooks (cSSXScriptEngine::OnInSeqPlay and others) use it to find the NIS list entry.
 *
 * @param pPlayer  the InSeq player
 * @return the request handle
 */
int cBXScriptEngine::GetRequestHandleFromPlayer(cScriptPlayerMain* pPlayer)
{
    tScriptRequestInfo* request = (tScriptRequestInfo*)pPlayer->mpUserData;
    return request->requestHandle;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", GetRequestPlayerByReqHandle__15cBXScriptEnginei);
#ifdef SKIP_ASM
/**
 * Returns the script player of a request handle.
 *
 * GetRequest finds the request record. The tNISList code and cSSXScriptEngine::ForcePlayUpdate use it to reach a
 * request's script header.
 *
 * @param requestHandle  the request handle
 * @return the request's player, or 0 for an unknown handle
 */
cScriptPlayerMain* cBXScriptEngine::GetRequestPlayerByReqHandle(int requestHandle)
{
    tScriptRequestInfo* request = GetRequest(requestHandle);
    if (request == 0) {
        return 0;
    }
    return request->pPlayer;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", GetRequestPlayerByPlayerID__15cBXScriptEnginei);
#ifdef SKIP_ASM
/**
 * Returns the sequencer's script player for a player ID: cInSeq::GetPlayer on mpInSeq.
 *
 * @param playerID  the InSeq player ID
 * @return the cScriptPlayerMain cInSeq::GetPlayer returns
 */
cScriptPlayerMain* cBXScriptEngine::GetRequestPlayerByPlayerID(int playerID)
{
    return (cScriptPlayerMain*)mpInSeq->GetPlayer(playerID);
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", CreateNewRequest__15cBXScriptEngine18eScriptRequestType);
#ifdef SKIP_ASM
/**
 * Claims the first free script request record (requestType Unused) of the 16 in mScriptRequests.
 *
 * Stores @p requestType; an animation request also gets no script index (-1).
 *
 * @param requestType  the request type
 * @return the record, or 0 when all 16 are in use
 */
tScriptRequestInfo* cBXScriptEngine::CreateNewRequest(eScriptRequestType requestType)
{
    int i = 0;
    do {
        if (mScriptRequests[i].requestType == keScriptRequestType_Unused) {
            mScriptRequests[i].requestType = requestType;
            switch (requestType) {
            case keScriptRequestType_Animation:
                mScriptRequests[i].data.animFields.animScriptIndex = -1;
                break;
            }
            return &mScriptRequests[i];
        }
        i++;
    } while (i < 16);
    return 0;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", ResetRequest__15cBXScriptEngineP18tScriptRequestInfo);
#ifdef SKIP_ASM
/**
 * Clears a script request record so it is free again.
 *
 * Zeroes the player, state, type, release and pending flags, stored play rate and user data, and sets the pending
 * index to -1. The script index and the handle stay.
 *
 * @param pRequest  the request record
 */
void cBXScriptEngine::ResetRequest(tScriptRequestInfo* pRequest)
{
    pRequest->pPlayer = 0;
    pRequest->state = keScriptRequestState_Invalid;
    pRequest->requestType = keScriptRequestType_Unused;
    pRequest->purgeAfterPlay = 0;
    pRequest->loadPending = 0;
    pRequest->loadingScriptIndex = -1;
    pRequest->playSpeedRequest = 0.0f;
    pRequest->pUserData = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/bxscriptengine", GetRequest__15cBXScriptEnginei);
#ifdef SKIP_ASM
/**
 * Returns script request record @p requestHandle (in mScriptRequests) when it is in use (requestType not Unused).
 *
 * The handle is not range-checked.
 *
 * @param requestHandle  the request handle (0-15)
 * @return the record, or 0 when it is free
 */
tScriptRequestInfo* cBXScriptEngine::GetRequest(int requestHandle)
{
    tScriptRequestInfo* request = &mScriptRequests[requestHandle];
    return request->requestType != keScriptRequestType_Unused ? request : 0;
}
#endif
