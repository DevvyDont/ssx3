#include "common.h"
#include "eefpu.h"
#include "replay/frame.h"
#include "ai/rider.h"
#include "inseq/scriptplayerchannel.h"
#include "inseq/scriptheap.h"
#include "inseq/inseq.h"
#include "inseq/scriptplayermain.h"
#include "inseq/scriptplayerentity.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "placementnew.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "scripter/scanimmgr.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, cScriptHeap* heap) __asm__("operator_new_array__FPv");
extern "C" void UpdateFrame__17cScriptPlayerMain(cScriptPlayerMain* p);
extern "C" void* cScriptPlayerMain_Init(void* data, void* src, void* owner, int id);
extern "C" void DeInit__17cScriptPlayerMain(cScriptPlayerMain* p);
extern "C" void Preview__17cScriptPlayerMainP10cInSeqComm(cScriptPlayerMain* self, int flag);
extern "C" void Stop__17cScriptPlayerMain(cScriptPlayerMain* p);
extern "C" void Pause__17cScriptPlayerMain(cScriptPlayerMain* self);
extern "C" void Resume__17cScriptPlayerMain(cScriptPlayerMain* self);
extern "C" int GetProjectID_impl__17cScriptPlayerMainP18tInSeqScriptHeader(tInSeqScriptHeader* scriptHeader);
extern "C" int GetDataSize_impl__17cScriptPlayerMainP18tInSeqScriptHeader(tInSeqScriptHeader* scriptHeader);
extern "C" unsigned char GetNumEntities_impl__17cScriptPlayerMainP18tInSeqScriptHeader(tInSeqScriptHeader* scriptHeader);
extern "C" int GetInSeqCommInterface__17cScriptPlayerMain(cScriptPlayerMain* self);
extern "C" int cScriptPlayerEntity_GetDataSize1(int *blockHeader);
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", __17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Constructs a stopped InSeq script player with no script loaded.
 *
 * mID, mScriptLength and mJumpFrame start at -1 and mPlaySpeed at 1.0; every other field (data, manager,
 * entity players, play state, frame, pause count, update flags, preview interface) is 0.
 */
cScriptPlayerMain::cScriptPlayerMain()
{
    mID = -1;
    mpData = 0;
    mpManager = 0;
    mpUserData = 0;
    mpSystemHeader = 0;
    mpDataHeader = 0;
    mpEntityPlayers = 0;
    mLoopScript = 0;
    mPlayState = 0;
    mPlaySpeed = 1.0f;
    mCurrFrame = 0.0f;
    mNumPaused = 0;
    mScriptLength = -1;
    mJumpFrame = -1;
    mNumSteps = 0;
    mEntityUpdateInProgress = 0;
    mDoStopInEntityUpdate = 0;
    mpPreviewCommInterface = 0;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", _$_17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Destroys a script player: shuts it down with cScriptPlayerMain::DeInit and frees the object when asked.
 */
cScriptPlayerMain::~cScriptPlayerMain()
{
    this->DeInit();
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", cScriptPlayerMain_Init);
#ifdef SKIP_ASM
// PORT: array new[] with a heap argument; same symbol as the unit's operator_new_array(void*). The heap is typed:
// clang takes operator new[](size_t, void*) for the reserved placement form and never calls it, so the host would
// build the array over the heap object itself.




// PORT: cScriptPlayerEntity_Init's third argument receives the owning stream pointer as an int.
// PORT: the unit declares cScriptPlayerMain_Init as returning void*; it returns the header word.
/**
 * Binds a script player to its script data and creates one entity player per script entity.
 *
 * Stores @p playerId in mID, @p owner in mpManager and @p data in mpData and mpSystemHeader; mJumpFrame = -1, mNumSteps = 0,
 * mLoopScript = 0; mpDataHeader = @p data + 0xC when the header is at least 0xD bytes. With entities it allocates
 * numEntities 0x3C-byte cScriptPlayerEntity objects from the manager's heap (owner + 8, cScriptMemOp's operator new[]
 * operator_new_array), constructs them, and calls cScriptPlayerEntity_Init on each with the data that follows the header,
 * each consuming its block. cInSeq::ReadyPlayer calls it.
 *
 * @param data   the script data (On Tour pScriptData)
 * @param owner  the owning cInSeq manager (On Tour pManager)
 * @param playerId     the player id
 * @return the script header's size word (+0x8)
 */
int cScriptPlayerMain::Init(tInSeqScriptHeader* data, char* owner, int playerId)
{
    mID = playerId;
    *(char**)&mpManager = owner;
    *(tInSeqScriptHeader**)&mpData = data;
    mpSystemHeader = data;
    mJumpFrame = -1;
    mNumSteps = 0;
    mLoopScript = 0;
    if (data->headerSize >= 13) {
        mpDataHeader = (char*)&data->nextSectionStart;
    }
    // ORIGINAL-PTR: the entity blocks follow the script header (headerSize bytes); each is blockSize bytes long
    char* entityData = (char*)data + mpSystemHeader->headerSize;
    if (mpSystemHeader->numEntities != 0) {
        cScriptPlayerEntity** slot = &mpEntityPlayers;
        *slot = new (&((cInSeq*)owner)->mHeap) cScriptPlayerEntity[mpSystemHeader->numEntities];
        for (int i = 0; i < mpSystemHeader->numEntities; i++) {
            entityData += mpEntityPlayers[i].Init((tInSeqScriptEntityBlockHeader*)entityData, (int)this);
        }
    }
    return ((int)(mpSystemHeader)->size);
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", DeInit__17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Shuts a script player down: stops it, frees its entities and resets every field.
 *
 * Does nothing when no script is loaded (mpData null). Otherwise calls cScriptPlayerMain::Stop,
 * cScriptPlayerEntity::DeInit on each of the numEntities entities, deletes the entity array (delete[]: each entity's
 * destructor back to front, count from the 16-byte array cookie, then operator_delete_array). Then clears mID (-1),
 * mpData, mpManager, mpUserData, the header pointers, mLoopScript, mPlayState, mCurrFrame, mNumPaused and mNumSteps,
 * and sets mScriptLength and mJumpFrame to -1 and mPlaySpeed to 1.0. cInSeq::RecyclePlayer and the destructor
 * cScriptPlayerMain::~cScriptPlayerMain call it.
 *
 */
void cScriptPlayerMain::DeInit()
{
    cScriptPlayerMain* self = this;
    if (((void*)self->mpData) == 0) {
        return;
    }
    self->Stop();
    for (int i = 0; i < (self->mpSystemHeader)->numEntities; i++) {
        ((self->mpEntityPlayers)[i]).DeInit();
    }
    delete[] self->mpEntityPlayers;
    self->mNumSteps = 0;
    self->mID = -1;
    self->mpData = 0;
    self->mpManager = 0;
    self->mpUserData = 0;
    self->mpSystemHeader = 0;
    self->mpDataHeader = 0;
    self->mpEntityPlayers = 0;
    self->mLoopScript = 0;
    self->mPlayState = 0;
    self->mCurrFrame = 0.0f;
    self->mNumPaused = 0;
    self->mScriptLength = -1;
    self->mPlaySpeed = 1.0f;
    self->mJumpFrame = -1;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", SetPlaySpeed__17cScriptPlayerMainf);
#ifdef SKIP_ASM
/**
 * Sets the script player's playback speed (mPlaySpeed).
 *
 * The BX script engine sets it from a play request's rate (cBXScriptEngine::SetScriptPlayRate, cBXScriptEngine::UpdatePendingRequestState).
 *
 * @param val  the new speed (1.0 = normal)
 */
void cScriptPlayerMain::SetPlaySpeed(float val)
{
    mPlaySpeed = val;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", Play__17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Starts the script player with its current loop setting: calls cScriptPlayerMain::Play1 with mLoopScript.
 *
 * cScriptPlayerMain::UpdateFrame calls it to restart a looping script.
 */
void cScriptPlayerMain::Play()
{
    Play1(mLoopScript);
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", Play1__17cScriptPlayerMaini);
#ifdef SKIP_ASM
// the unit declares this as returning void*; the body returns nothing,
// so bind a void body to the symbol

/**
 * Starts the script player: a stopped player becomes PlayPending (mPlayState 1) with mLoopScript set to @p loopScript.
 *
 * If the player is not stopped and an entity update is in progress (mEntityUpdateInProgress), a stop requested during
 * it (mDoStopInEntityUpdate) is cancelled instead; otherwise a running player is left alone. cInSeq::Play,
 * cInSeq::Preview and cScriptPlayerMain::Play call it.
 *
 * @param loopScript  non-zero to loop the script
 */
void cScriptPlayerMain::Play1(int loopScript)
{
    if (mPlayState != 0) {
        if (mEntityUpdateInProgress != 0) {
            mDoStopInEntityUpdate = 0;
        }
    } else {
        mLoopScript = loopScript;
        mPlayState = 1;
    }
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", SetLoop__17cScriptPlayerMaini);
#ifdef SKIP_ASM
/**
 * Sets whether the script player loops (mLoopScript).
 *
 * @param loopScript  non-zero to loop
 */
void cScriptPlayerMain::SetLoop(int loopScript)
{
    mLoopScript = loopScript;
}
#endif
//100%
INCLUDE_ASM("inseq/scriptplayermain", Preview__17cScriptPlayerMainP10cInSeqComm);
#ifdef SKIP_ASM
/**
 * Runs the whole script at once through a preview comm interface, then restores the player's speed and loop
 * setting.
 *
 * Sets mpPreviewCommInterface, starts playback without looping (cScriptPlayerMain::Play1, which only starts a stopped
 * player) and calls the frame update cScriptPlayerMain::UpdateFrame at speed 1.0 until the play state is back to stopped; then
 * restores mPlaySpeed and mLoopScript and clears the preview interface.
 *
 * @param pPreviewCommInterface  the comm interface to preview through ([O])
 */
void cScriptPlayerMain::Preview(cInSeqComm* pPreviewCommInterface)
{
    float savedScale = mPlaySpeed;
    mpPreviewCommInterface = pPreviewCommInterface;
    mPlaySpeed = 1.0f;
    int savedIdx = mLoopScript;
    Play1(0);
    while (mPlayState != 0) {
        mPlaySpeed = 1.0f;
        UpdateFrame();
    }
    mPlaySpeed = savedScale;
    mLoopScript = savedIdx;
    mpPreviewCommInterface = 0;
}
#endif
//100%
INCLUDE_ASM("inseq/scriptplayermain", GoToFrame__17cScriptPlayerMaini);
#ifdef SKIP_ASM
/**
 * Asks the script player to jump to frame @p frameNum on its next update (mJumpFrame) and clears mNumSteps.
 *
 * @param frameNum  the frame to jump to
 */
void cScriptPlayerMain::GoToFrame(int frameNum)
{
    mJumpFrame = frameNum;
    mNumSteps = 0;
}
#endif
//100%
INCLUDE_ASM("inseq/scriptplayermain", StepNextFrame__17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Asks the script player to advance one more frame step (increments mNumSteps).
 *
 */
void cScriptPlayerMain::StepNextFrame()
{
    mNumSteps = (int) (mNumSteps + 1);
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", Stop__17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Stops the script: stops every entity and resets the play state, frame and cached length.
 *
 * Does nothing when already stopped. During an entity update (mEntityUpdateInProgress) it only sets
 * mDoStopInEntityUpdate, so the update stops afterwards. Otherwise it stops each entity
 * (cScriptPlayerEntity::Stop), zeroes mPlayState, mCurrFrame, mNumPaused and mNumSteps, sets mScriptLength and
 * mJumpFrame to -1 and calls the comm interface's slot 4 (OnInSeqStop by On Tour's order).
 */
void cScriptPlayerMain::Stop()
{
    if (mPlayState == 0) return;
    if (mEntityUpdateInProgress != 0) {
        mDoStopInEntityUpdate = 1;
        return;
    }
    for (int i = 0; i < mpSystemHeader->numEntities; i++) {
        mpEntityPlayers[i].Stop();
    }
    mPlayState = 0;
    mCurrFrame = 0.0f;
    mNumPaused = 0;
    mNumSteps = 0;
    mScriptLength = -1;
    mJumpFrame = -1;
    cInSeqComm* inSeqComm = GetInSeqCommInterface();
    if (inSeqComm != 0) {
        inSeqComm->OnInSeqStop(this);
    }
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", Pause__17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Pauses a playing script by raising its pause count (mNumPaused).
 *
 * Pauses nest: each needs a matching cScriptPlayerMain::Resume(). Nothing happens while stopped.
 */
void cScriptPlayerMain::Pause()
{
    if (mPlayState != 0) {
        mNumPaused += 1;
    }
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", Resume__17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Undoes one pause of a playing script: lowers mNumPaused, not below 0.
 *
 * Nothing happens while stopped.
 */
void cScriptPlayerMain::Resume()
{
    if (mPlayState != 0) {
        int numPaused = mNumPaused - 1;
        mNumPaused = numPaused;
        if (numPaused < 0) {
            mNumPaused = 0;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("inseq/scriptplayermain", UpdateFrame__17cScriptPlayerMain);
#ifdef SKIP_ASM
extern "C" int GetScriptLength__17cScriptPlayerMain(cScriptPlayerMain* self);
extern "C" void DoUpdateFrame__17cScriptPlayerMain(void* self);


/**
 * Advances a script player by one frame, honouring a pending jump or single-step request.
 *
 * A pending mJumpFrame (wrapped by the script length when looping) is played up to with mNumPaused cleared: back to the
 * start (Stop, Play, update) when the target is earlier, then a partial step to the next whole frame and whole-frame
 * updates until mCurrFrame reaches it. A pending mNumSteps runs that many updates and then pauses
 * (cScriptPlayerMain::Pause) unless already paused. Otherwise it runs one cScriptPlayerMain::DoUpdateFrame.
 * cInSeq::UpdateFrame calls it for each player.
 *
 */
void cScriptPlayerMain::UpdateFrame()
{
    cScriptPlayerMain* self = this;
    int need = 1;
    if (self->mJumpFrame >= 0)
    {
        int target = self->mJumpFrame;
        self->mJumpFrame = -1;
        int len = self->GetScriptLength();
        int saved = self->mNumPaused;
        self->mNumPaused = 0;
        if (self->mLoopScript != 0)
            target = target % len;
        float ft = (float)target;
        if (self->mPlayState == keScriptPlayState_PlayPending)
            self->DoUpdateFrame();
        if (ft != self->mCurrFrame)
        {
            if (ft < self->mCurrFrame)
            {
                self->Stop();
                self->Play();
                self->DoUpdateFrame();
            }
            float one = 1.0f;
            float pos = self->mCurrFrame;
            float frac = (float)((int)pos + 1) - pos;
            float speed = self->mPlaySpeed;
            if (frac < one)
            {
                self->mPlaySpeed = frac;
                self->DoUpdateFrame();
            }
            self->mPlaySpeed = one;
            while (self->mPlayState != 0 && self->mCurrFrame < ft)
                self->DoUpdateFrame();
            self->mPlaySpeed = speed;
        }
        if (self->mPlayState != 0)
            self->mNumPaused = saved;
        need = 0;
    }
    if (self->mNumSteps != 0)
    {
        int steps = self->mNumSteps;
        int saved2 = self->mNumPaused;
        self->mNumSteps = 0;
        self->mNumPaused = 0;
        if (self->mPlayState != 0)
        {
            do
            {
                self->DoUpdateFrame();
                steps--;
                if (self->mPlayState == 0)
                    goto skip;
            } while (steps != 0);
            self->mNumPaused = saved2;
        }
    skip:
        if (self->mNumPaused <= 0)
            self->Pause();
        need = 0;
    }
    if (need)
        self->DoUpdateFrame();
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", SetUserData__17cScriptPlayerMainPv);
#ifdef SKIP_ASM
/**
 * Replaces the script player's mpUserData with @p userData and returns the previous value.
 *
 * The BX script engine stores its play request there (cBXScriptEngine::RequestAnimationScript, cBXScriptEngine::UpdatePendingRequestState, cBXScriptEngine::OnInSeqRemoteScriptPlayerReady) and clears it
 * (cBXScriptEngine::ReleaseRequest).
 *
 * @param pUserData  the new user data
 * @return the old mpUserData
 */
void* cScriptPlayerMain::SetUserData(void* pUserData)
{
    void* old = mpUserData;
    mpUserData = pUserData;
    return old;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", GetEntity__17cScriptPlayerMaini);
#ifdef SKIP_ASM
/**
 * Returns one of the script's entity players: mpEntityPlayers + index * 0x3C.
 *
 * @param entityIndex  entity index (On Tour entityIndex)
 * @return the entity player at that index (not range-checked)
 */
void* cScriptPlayerMain::GetEntity(int entityIndex)
{
    return (char*)&mpEntityPlayers[entityIndex];
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", cScriptPlayerMain_GetHeader);
#ifdef SKIP_ASM
/**
 * Returns the data header of InSeq script data (+0xC, nextSectionStart) when its headerSize (+0x2) is at least 13, else
 * 0.
 *
 * GetSSXScriptHeader1 uses it.
 *
 * @param scriptHeader  the script data (its tInSeqScriptHeader)
 * @return the data header, or 0
 */
void* cScriptPlayerMain::GetHeader(tInSeqScriptHeader* scriptHeader)
{
    if (scriptHeader->headerSize >= 13) {
        return &scriptHeader->nextSectionStart;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", GetProjectID_impl__17cScriptPlayerMainP18tInSeqScriptHeader);
#ifdef SKIP_ASM
/**
 * Returns the projectID (+0x4) of InSeq script data (tInSeqScriptHeader).
 *
 * @param scriptHeader  the script data
 * @return its projectID
 */
int cScriptPlayerMain::GetProjectID_impl(tInSeqScriptHeader* scriptHeader) {
    return scriptHeader->projectID;
}
#endif
//100%
INCLUDE_ASM("inseq/scriptplayermain", GetDataSize_impl__17cScriptPlayerMainP18tInSeqScriptHeader);
#ifdef SKIP_ASM
/**
 * Returns the size (+0x8) of InSeq script data (tInSeqScriptHeader).
 *
 * @param scriptHeader  the script data
 * @return its size in bytes
 */
int cScriptPlayerMain::GetDataSize_impl(tInSeqScriptHeader* scriptHeader) {
    return scriptHeader->size;
}
#endif
//100%
INCLUDE_ASM("inseq/scriptplayermain", GetNumEntities_impl__17cScriptPlayerMainP18tInSeqScriptHeader);
#ifdef SKIP_ASM
/**
 * Returns the entity count (numEntities, byte +0x1) of InSeq script data (tInSeqScriptHeader).
 *
 * @param scriptHeader  the script data
 * @return its numEntities
 */
unsigned char cScriptPlayerMain::GetNumEntities_impl(tInSeqScriptHeader* scriptHeader) {
    return scriptHeader->numEntities;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("inseq/scriptplayermain", GetScriptLength__17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Returns the script's length in frames: the longest numFrames among its entities' current variations.
 *
 * Uses mScriptLength when it is not negative; otherwise computes the maximum with cScriptPlayerEntity::GetScriptLength over the
 * entities and caches it only while the script is playing.
 *
 * @return the length in frames
 */
int cScriptPlayerMain::GetScriptLength()
{
    int scriptLength = mScriptLength;
    if (scriptLength < 0) {
        int best = 0;
        int i;
        for (i = 0; i < mpSystemHeader->numEntities; i++) {
            int entityLength = mpEntityPlayers[i].GetScriptLength();
            if (best < entityLength) {
                best = entityLength;
            }
        }
        if (mPlayState != 0) {
            mScriptLength = best;
        }
        scriptLength = best;
    }
    return scriptLength;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", GetNumUpdatesToEndLeft__17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Returns how many more updates the script needs to reach its end at the current play speed.
 *
 * Computes (cScriptPlayerMain::GetScriptLength() - mCurrFrame) / mPlaySpeed and rounds it up.
 *
 * @return the number of updates left, rounded up
 */
int cScriptPlayerMain::GetNumUpdatesToEndLeft()
{
    float x = ((float)GetScriptLength() - mCurrFrame) / mPlaySpeed;
    float ceilVal = TruncF(x);
    if (ceilVal < x) {
        ceilVal += 1.0f;
    }
    return (int)ceilVal;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", GetInSeqCommInterface__17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Returns the comm interface the script reports to: the preview interface when set, else the manager's.
 *
 * The manager's interface is the first word of the cInSeq (mpManager + 0x0).
 *
 * @return the cInSeqComm interface, as an int
 */
cInSeqComm* cScriptPlayerMain::GetInSeqCommInterface()
{
    cInSeqComm* previewComm = mpPreviewCommInterface;
    if (previewComm != 0) {
        return previewComm;
    }
    return mpManager->mpCommInterface;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", cScriptPlayerMain_GetEntityScriptData);
#ifdef SKIP_ASM
// LANDING: unit declares `extern "C" int cScriptPlayerMain_GetEntityScriptData();` at line ~1887 (cInSeq_GetScriptDataNumEntityVariations caller); alias used here.

/**
 * Returns the script data block of entity @p count of InSeq script data @p scriptData.
 *
 * Starts after the script header (@p scriptData + headerSize) and steps over @p count entity blocks by their blockSize
 * (cScriptPlayerEntity_GetDataSize1). The script engine looks entity headers up in the block (cScriptPlayerEntity_GetHeader1).
 *
 * @param scriptData  the script data (it starts with its tInSeqScriptHeader)
 * @param count  the entity index
 * @return the entity's script data block
 */
extern "C" char* cScriptPlayerMain_GetEntityScriptData(char* scriptData, int count)
{
    tInSeqScriptHeader* header = (tInSeqScriptHeader*)scriptData;
    char* block = scriptData + header->headerSize;
    while (count != 0) {
        count--;
        block += cScriptPlayerEntity_GetDataSize1((int*)block);
    }
    return block;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayermain", DoUpdateFrame__17cScriptPlayerMain);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Advances playback by one step: plays tracks up to the new time, handles looping and stop/finish events.
// Like cScriptPlayerMain::DoUpdate, it collects the tracks' "changed" results; this build never reads them.



/**
 * Runs one playback step of a script player: starts the entities on the first step, then advances them, handling the
 * end of the script.
 *
 * Skipped while stopped or paused (mNumPaused > 0). State 1 becomes 2 and the comm interface hears about it (slot 1).
 * In states 3/4 it advances by mPlaySpeed through cScriptPlayerMain::DoUpdate, clamped to the script length; otherwise
 * it sets up and executes every entity (cScriptPlayerEntity::SetupPlay, _ExecutePlay), enters state 3 and notifies the
 * interface (slot 2). A pending stop request (mDoStopInEntityUpdate, +0x40) or state 4 stops the player. At the end of
 * the script a looping player restarts its entities (cScriptPlayerEntity::Restart) and replays the overshoot; otherwise
 * the comm interface (slot 5) is consulted before stopping.
 */
void cScriptPlayerMain::DoUpdateFrame()
{
    if (mPlayState == 0 || mNumPaused > 0) {
        return;
    }
    cInSeqComm* comm = GetInSeqCommInterface();
    if (mPlayState == keScriptPlayState_PlayPending) {
        mPlayState = keScriptPlayState_PlayExecuting;
        if (comm != 0) {
            comm->OnInSeqPlay(this);
        }
    }
    if (mNumPaused > 0 || mPlayState == 0) {
        return;
    }
    int changed = 0;
    float scriptLength = (float)GetScriptLength();
    int hit = 0;
    float rem = 0.0f;
    if (mPlayState == keScriptPlayState_PlayEnding && scriptLength <= mCurrFrame) {
        Stop();
        return;
    }
    if ((unsigned)(mPlayState - 3) < 2) {
        float step = mPlaySpeed;
        float currFrame = mCurrFrame;
        float fullStep = step;
        float lim = currFrame + step;
        if (mPlayState == keScriptPlayState_PlayEnding) {
            lim = scriptLength;
        }
        if (scriptLength <= lim) {
            step = lim - currFrame;
            hit = 1;
            lim = scriptLength;
            rem = fullStep - step;
        }
        mEntityUpdateInProgress = 1;
        changed = DoUpdate(lim, currFrame, step);
        mEntityUpdateInProgress = 0;
    } else {
        if (scriptLength == 0.0f) {
            hit = 1;
        }
        mEntityUpdateInProgress = 1;
        for (int i = 0; i < mpSystemHeader->numEntities; i++) {
            mpEntityPlayers[i].SetupPlay();
        }
        for (int i = 0; i < mpSystemHeader->numEntities; i++) {
            int anyChanged = 0;
            if (mpEntityPlayers[i].ExecutePlay() != 0 || changed != 0) {
                anyChanged = 1;
            }
            changed = anyChanged;
        }
        mEntityUpdateInProgress = 0;
        mPlayState = 3;
        if (comm != 0) {
            comm->OnInSeqUpdate(this, 0.0f, 0.0f);
        }
    }
    if (mDoStopInEntityUpdate != 0 || mPlayState == keScriptPlayState_PlayEnding) {
        Stop();
        return;
    }
    if (hit != 0 && mLoopScript != 0) {
        int changed2 = 0;
        for (int i = 0; i < mpSystemHeader->numEntities; i++) {
            int anyChanged = 0;
            if (mpEntityPlayers[i].Restart() != 0 || changed2 != 0) {
                anyChanged = 1;
            }
            changed2 = anyChanged;
        }
        mCurrFrame = 0.0f;
        while (scriptLength < rem) {
            rem -= scriptLength;
        }
        if (rem != 0.0f) {
            mEntityUpdateInProgress = 1;
            changed2 = DoUpdate(mCurrFrame + rem, mCurrFrame, rem);
            mEntityUpdateInProgress = 0;
        }
        if (mDoStopInEntityUpdate != 0) {
            Stop();
        }
    } else {
        if (scriptLength <= mCurrFrame + mPlaySpeed) {
            int keepPlaying = mLoopScript;
            if (keepPlaying != 0) {
                if (comm != 0) {
                    keepPlaying = comm->OnInSeqLoop(this);
                }
                if (mPlayState == 0 || keepPlaying != 0) {
                    return;
                }
            }
            mPlayState = 4;
            if (comm != 0) {
                comm->OnInSeqPlayStopping(this);
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("inseq/scriptplayermain", DoUpdate__17cScriptPlayerMainfff);
#ifdef SKIP_ASM
/**
 * Updates every entity of a script player to a new frame.
 *
 * Stores @p time in mCurrFrame and treats the step as a jump when @p speed is above 1 or the step crosses an integer
 * frame, then calls cScriptPlayerEntity::Update on each entity (0x3C bytes apiece) and tells the comm interface
 * (cScriptPlayerMain::GetInSeqCommInterface, slot 2) the new time and speed.
 *
 * @param time   the new frame number
 * @param prev   the previous frame number
 * @param speed  the frame delta
 * @return nonzero when any entity reported a change
 */
int cScriptPlayerMain::DoUpdate(float time, float prev, float speed)
{
    int changed = 0;
    int jump = 0;
    mCurrFrame = time;
    if (speed > 1.0f) {
        jump = 1;
    } else {
        int ti = (int)time;
        int pi = (int)prev;
        if ((float)ti != time) {
            jump = pi != ti;
        }
    }
    for (int i = 0; i < mpSystemHeader->numEntities; i++) {
        int anyChanged = 0;
        if (mpEntityPlayers[i].Update(prev, mCurrFrame, speed, jump) != 0 || changed != 0) {
            anyChanged = 1;
        }
        changed = anyChanged;
    }
    cInSeqComm* comm = GetInSeqCommInterface();
    if (comm != 0) {
        comm->OnInSeqUpdate(this, mCurrFrame, speed);
    }
    return changed;
}
#endif
