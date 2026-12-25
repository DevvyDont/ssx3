#include "common.h"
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
extern "C" int GetNumVariations1_impl__19cScriptPlayerEntityP29tInSeqScriptEntityBlockHeader(tInSeqScriptEntityBlockHeader* blockHeader);
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", __19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Constructs an InSeq script entity player with no script, channels or entity comm interface.
 *
 * Zeroes mpData through mpEntityComm (+0x4 to +0x2C); unk_00 and the three setup flags (+0x30 to +0x38) are
 * left alone.
 */
cScriptPlayerEntity::cScriptPlayerEntity()
{
    mpData = 0;
    mpOwner = 0;
    mpUserData = 0;
    mpBlockHeader = 0;
    mpVariationTable = 0;
    mCurrVariation = 0;
    mpSystemHeader = 0;
    mpHeader = 0;
    mpChannelPlayers = 0;
    mIsPlaying = 0;
    mpEntityComm = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("inseq/scriptplayerentity", _$_19cScriptPlayerEntity);
#ifdef SKIP_ASM
extern "C" void DeInit__19cScriptPlayerEntity(cScriptPlayerEntity* self);

/**
 * Destroys an entity player: runs DeInit().
 *
 * A deleted one goes back to the cInSeq heap it came from (the class operator delete, operator_delete1).
 */
cScriptPlayerEntity::~cScriptPlayerEntity()
{
    DeInit();
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", cScriptPlayerEntity_Init);
#ifdef SKIP_ASM
/**
 * Binds the entity player to its block of script data and selects variation 0.
 *
 * Stores @p data as mpData and mpBlockHeader, the owner, the variation table (data + 8) and the first
 * variation's header (data + table[0]); mpHeader points at that variation's custom header when its headerSize
 * is above 8, else 0.
 *
 * @param data  the entity's script block (a tInSeqScriptEntityBlockHeader first)
 * @param size  despite the name, the owning cScriptPlayerMain (On Tour pOwner), stored in mpOwner
 * @return the block's blockSize, so the caller can step to the next entity block
 */
int cScriptPlayerEntity::Init(tInSeqScriptEntityBlockHeader* data, int size)
{
    mpData = (const char*)data;
    mpBlockHeader = (tInSeqScriptEntityBlockHeader*)data;
    mpOwner = (cScriptPlayerMain*)size;
    mpVariationTable = (unsigned int*)(&data->varOffsetTableStart);
    mCurrVariation = 0;
    // ORIGINAL-PTR: the variation offset table holds byte offsets into the entity data
    tInSeqEntityHeader* rec = (tInSeqEntityHeader*)(((char*)data) + (int)data->varOffsetTableStart);
    mpSystemHeader = rec;
    if (rec->headerSize > 8) {
        mpHeader = (const char*)(&rec->nextSectionStart);
    } else {
        mpHeader = 0;
    }
    return mpBlockHeader->blockSize;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", DeInit__19cScriptPlayerEntity);
#ifdef SKIP_ASM
extern "C" void Stop__19cScriptPlayerEntity(cScriptPlayerEntity* self);

/**
 * Unbinds the entity player from its script data, stopping it first.
 *
 * Only acts when mpData is set: calls cScriptPlayerEntity::Stop(), then clears the data, owner, user data,
 * header and variation fields and the three setup flags (mSetupScriptHasKeysLeft,
 * mSetupScriptInitialEventBits, mWaitingPlayExec).
 */
void cScriptPlayerEntity::DeInit()
{
    if (mpData != 0) {
        Stop();
        mpData = 0;
        mpOwner = 0;
        mpUserData = 0;
        mpBlockHeader = 0;
        mpVariationTable = 0;
        mCurrVariation = 0;
        mpSystemHeader = 0;
        mpHeader = 0;
        mSetupScriptHasKeysLeft = 0;
        mSetupScriptInitialEventBits = 0;
        mWaitingPlayExec = 0;
    }
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", SetEntityVariation__19cScriptPlayerEntityi);
#ifdef SKIP_ASM
/**
 * Selects which variation of the entity's script is played.
 *
 * Stores @p idx in mCurrVariation and points mpSystemHeader at mpData + mpVariationTable[idx]; mpHeader is
 * the variation's custom header when its headerSize is above 8, else 0. The index is not range-checked.
 *
 * @param idx  variation index (On Tour varIndex)
 */
void cScriptPlayerEntity::SetEntityVariation(int idx)
{
    mCurrVariation = idx;
    // ORIGINAL-PTR: the variation offset table holds byte offsets into the entity data
    tInSeqEntityHeader* rec = (tInSeqEntityHeader*)(mpData + mpVariationTable[idx]);
    mpSystemHeader = rec;
    if (rec->headerSize > 8) {
        mpHeader = (const char*)(&rec->nextSectionStart);
    } else {
        mpHeader = 0;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("inseq/scriptplayerentity", SetupPlay__19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Creates and starts the channel players of one script entity.
 *
 * Clears mSetupScriptHasKeysLeft (+0x30) and the event bits (+0x34). For an entity with channels it allocates
 * mpChannelPlayers (+0x24) from the cInSeq heap (mpOwner->mpManager + 8, cScriptHeap::AllocMem) and, per channel record
 * (type +0x0, size +0x2), creates a spline (0x28 bytes), object (0x28), block (0x2C) or event (0x28) channel with
 * cScriptMemOp's operator new (cScriptMemOp::operator new), then starts it with the virtual Play, ORing in whether keys
 * are left and its event bits. Sets mIsPlaying (+0x28), asks the comm interface
 * (cScriptPlayerMain::GetInSeqCommInterface, slot 6) for the entity's comm object (mpEntityComm, +0x2C) and notifies it
 * (slot 1), and sets +0x38.
 *
 * @return mIsPlaying (1)
 */
int cScriptPlayerEntity::SetupPlay()
{
    mSetupScriptHasKeysLeft = 0;
    mSetupScriptInitialEventBits = 0;
    if (mpSystemHeader->numChannels) {
        cScriptHeap* heap = &mpOwner->mpManager->mHeap;
        mpChannelPlayers =
            (cScriptPlayerChannel**)heap->AllocMem(mpSystemHeader->numChannels * 4);
        // ORIGINAL-PTR: the channel records follow the variation header (headerSize bytes) and are dataSize bytes long
        char* channelData = (char*)(mpSystemHeader) + mpSystemHeader->headerSize;
        for (int i = 0; i < mpSystemHeader->numChannels; i++) {
            tInSeqEntityChannelHeader* channelHeader = (tInSeqEntityChannelHeader*)channelData;
            channelData += 4;
            // &mpChannelPlayers[i] in integer form below: the subscript changes retail's register allocation
            switch (channelHeader->type) {
            case kChannelSpline: {
                cScriptPlayerChannel** slot = (cScriptPlayerChannel**)((i << 2) + (int)mpChannelPlayers);
                *slot = new (heap) cScriptPlayerChannelSpline;
                break;
            }
            case kChannelObject: {
                cScriptPlayerChannel** slot = (cScriptPlayerChannel**)((i << 2) + (int)mpChannelPlayers);
                *slot = new (heap) cScriptPlayerChannelObject;
                break;
            }
            case kChannelBlock: {
                cScriptPlayerChannel** slot = (cScriptPlayerChannel**)((i << 2) + (int)mpChannelPlayers);
                *slot = new (heap) cScriptPlayerChannelBlock;
                break;
            }
            case kChannelEvent: {
                cScriptPlayerChannel** slot = (cScriptPlayerChannel**)((i << 2) + (int)mpChannelPlayers);
                *slot = new (heap) cScriptPlayerChannelEvent;
                break;
            }
            }
            int flag = 0;
            int* pd = &mSetupScriptHasKeysLeft;
            int keysLeft = 0;
            cScriptPlayerChannel* channel = mpChannelPlayers[i];
            if (channel->Play(channelData, this, flag) || mSetupScriptHasKeysLeft)
                keysLeft = 1;
            *pd = keysLeft;
            mSetupScriptInitialEventBits |= flag;
            channelData += channelHeader->dataSize;
        }
    }
    mIsPlaying = 1;
    cInSeqComm* comm = mpOwner->GetInSeqCommInterface();
    if (comm) {
        mpEntityComm = comm->OnInSeqRequestEntityCommInterface(this, mpSystemHeader->type);
    }
    if (mpEntityComm) {
        cInSeqCommEntity* entityComm = mpEntityComm;
        entityComm->OnInSeqLock(this, mpSystemHeader->type);
    }
    mWaitingPlayExec = 1;
    return mIsPlaying;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", ExecutePlay__19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Finishes a pending play: reports the setup's initial events to the entity comm interface and clears the
 * setup state.
 *
 * With an entity comm interface (mpEntityComm) it calls OnInSeqKeyEvent (slot 3) when
 * mSetupScriptInitialEventBits is nonzero, then OnInSeqUpdate (slot 4), with the entity type and frame 0.
 * Then clears mSetupScriptHasKeysLeft, mSetupScriptInitialEventBits and mWaitingPlayExec.
 *
 * @return mSetupScriptHasKeysLeft as it was: nonzero when a channel still has keys to play
 */
int cScriptPlayerEntity::ExecutePlay()
{
    cInSeqCommEntity* obj = mpEntityComm;
    int ret = mSetupScriptHasKeysLeft;
    if (obj != 0) {
        int eventBits = mSetupScriptInitialEventBits;
        if (eventBits != 0) {
            obj->OnInSeqKeyEvent(this, mpSystemHeader->type, 0.0f, eventBits);
        }
        mpEntityComm->OnInSeqUpdate(this,
            mpSystemHeader->type,
            0.0f, 0.0f, mSetupScriptInitialEventBits);
    }
    mSetupScriptHasKeysLeft = 0;
    mSetupScriptInitialEventBits = 0;
    mWaitingPlayExec = 0;
    return ret;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", Stop__19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Stops the entity's playback: releases its comm interface and deletes all of its channel players.
 *
 * Does nothing unless mIsPlaying. Calls the comm interface's OnInSeqRelease (slot 2) and clears mpEntityComm;
 * each channel then gets Stop (slot 2) and is deleted by type: spline channels (no destructor) straight through
 * cScriptMemOp's operator delete (operator_delete1), the others through their virtual destructor (slot 10, flags 3).
 * The channel array goes back to the owner's cInSeq heap (cScriptHeap_FreeMem) and mIsPlaying is cleared.
 */
void cScriptPlayerEntity::Stop()
{
    if (mIsPlaying == 0)
        return;
    cInSeqCommEntity* entityComm = mpEntityComm;
    if (entityComm != 0)
        entityComm->OnInSeqRelease(this, mpSystemHeader->type);
    mpEntityComm = 0;
    if (mpSystemHeader->numChannels != 0)
    {
        for (int i = 0; i < mpSystemHeader->numChannels; i++)
        {
            mpChannelPlayers[i]->Stop();
            switch (mpChannelPlayers[i]->GetType())
            {
            case kChannelSpline:
                delete (cScriptPlayerChannelSpline*)mpChannelPlayers[i];
                break;
            case kChannelObject:
                delete (cScriptPlayerChannelObject*)mpChannelPlayers[i];
                break;
            case kChannelBlock:
                delete (cScriptPlayerChannelBlock*)mpChannelPlayers[i];
                break;
            case kChannelEvent:
                delete (cScriptPlayerChannelEvent*)mpChannelPlayers[i];
                break;
            }
        }
        mpOwner->mpManager->mHeap.FreeMem(mpChannelPlayers);
        mpChannelPlayers = 0;
    }
    mIsPlaying = 0;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", Restart__19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Restarts every channel of a playing entity from the start of its data and reports the initial events.
 *
 * Walks the channel records after the variation header (4-byte record header, size at +2): each channel gets
 * Stop (slot 2), then Play(record + 4, self, &bits) (slot 1), and the event bits are ORed. With an entity
 * comm interface it then calls OnInSeqKeyEvent (slot 3, only when bits were raised) and OnInSeqUpdate (slot
 * 4) at frame 0.
 *
 * @return nonzero when any channel's Play returned nonzero (still has keys to play); 0 when not playing
 */
int cScriptPlayerEntity::Restart()
{
    if (mIsPlaying == 0)
        return 0;
    tInSeqEntityHeader* hdr = mpSystemHeader;
    int mask = 0;
    int i = 0;
    int changed = 0;
    // ORIGINAL-PTR: the channel records follow the variation header (headerSize bytes) and are dataSize bytes long
    char* channelData = (char*)hdr + hdr->headerSize;
    if (hdr->numChannels != 0)
    {
        do
        {
            tInSeqEntityChannelHeader* rec = (tInSeqEntityChannelHeader*)channelData;
            int ch = 0;
            channelData += 4;
            mpChannelPlayers[i]->Stop();
            int channelEvents = 0;
            if (mpChannelPlayers[i]->Play(channelData, this, channelEvents) != 0 || changed)
                ch = 1;
            i++;
            channelData += rec->dataSize;
            changed = ch;
            mask |= channelEvents;
        } while (i < mpSystemHeader->numChannels);
    }
    cInSeqCommEntity* entityComm = mpEntityComm;
    if (entityComm == 0)
        return changed;
    if (mask)
        entityComm->OnInSeqKeyEvent(this, mpSystemHeader->type, 0.0f, mask);
    mpEntityComm->OnInSeqUpdate(this, mpSystemHeader->type, 0.0f, 0.0f, mask);
    return changed;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", Update__19cScriptPlayerEntityfffi);
#ifdef SKIP_ASM
extern "C" int DoFrameUpdate__19cScriptPlayerEntityff(cScriptPlayerEntity* self, float t, float dt);

/**
 * Advances one script entity's channels to a new frame.
 *
 * Returns 1 at once when the entity is not playing (mIsPlaying). Without @p jump, a single
 * cScriptPlayerEntity::DoFrameUpdate(@p time, @p speed). With @p jump it walks from @p prev to @p time in steps that
 * stop at every channel key in between (each channel's next key time, vtable slot 6) and updates at each, stopping
 * early when an update returns 0.
 *
 * @param prev   the previous frame number
 * @param time   the new frame number
 * @param speed  the frame delta
 * @param jump   nonzero to visit every key between @p prev and @p time
 * @return the last cScriptPlayerEntity::DoFrameUpdate result (1 when not playing)
 */
int cScriptPlayerEntity::Update(float prev, float time, float speed, int jump)
{
    cScriptPlayerEntity* self = this;
    if (self->mIsPlaying == 0) {
        return 1;
    }
    if (jump) {
        for (;;) {
            float next = time;
            for (int i = 0; i < (self->mpSystemHeader)->numChannels; i++) {
                float channelNextTime = (float)self->mpChannelPlayers[i]->GetNextKeyFrame();
                if (channelNextTime >= 0.0f && channelNextTime < next) {
                    next = channelNextTime;
                }
            }
            if (next == time) {
                return self->DoFrameUpdate(time, time - prev);
            }
            float delta = next - prev;
            prev = next;
            if (!self->DoFrameUpdate(prev, delta)) {
                return 0;
            }
        }
    }
    return self->DoFrameUpdate(time, speed);
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", SetUserData__19cScriptPlayerEntityPv);
#ifdef SKIP_ASM
/**
 * Replaces the entity's mpUserData with @p userData and returns the previous value.
 *
 * @param pUserData  the new user data
 * @return the old mpUserData
 */
void* cScriptPlayerEntity::SetUserData(void* pUserData)
{
    void* old = mpUserData;
    mpUserData = pUserData;
    return old;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", SetEntityComm__19cScriptPlayerEntityP16cInSeqCommEntity);
#ifdef SKIP_ASM
/**
 * Replaces the entity's comm interface, releasing the old one and locking the new one.
 *
 * Calls OnInSeqRelease (slot 2) on the old interface and OnInSeqLock (slot 1) on the new one, each with the
 * entity and its type (mpSystemHeader->type).
 *
 * @param pEntityComm  the new entity comm interface (On Tour cInSeqCommEntity*), or 0 for none
 * @return the previous interface
 */
cInSeqCommEntity* cScriptPlayerEntity::SetEntityComm(cInSeqCommEntity* pEntityComm)
{
    cInSeqCommEntity* old = mpEntityComm;
    if (old != 0) {
        old->OnInSeqRelease(this, mpSystemHeader->type);
    }
    mpEntityComm = pEntityComm;
    if (pEntityComm != 0) {
        pEntityComm->OnInSeqLock(this, mpSystemHeader->type);
    }
    return old;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", GetChannel__19cScriptPlayerEntityi);
#ifdef SKIP_ASM
/**
 * Returns one of the entity's channel players.
 *
 * Reads mpChannelPlayers[@p channelIndex] (+0x24, the table cScriptPlayerEntity::SetupPlay fills); no bounds check.
 *
 * @param channelIndex  the channel index
 * @return the channel player
 */
cScriptPlayerChannel* cScriptPlayerEntity::GetChannel(int channelIndex)
{
    return mpChannelPlayers[channelIndex];
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", GetHeader__19cScriptPlayerEntityi);
#ifdef SKIP_ASM
/**
 * Returns the custom header of variation @p i of the entity's script, or 0 when the variation has none.
 *
 * The variation's tInSeqEntityHeader is at mpData + mpVariationTable[@p i]; when its headerSize is above 8 the custom
 * header starts at +0x8 (nextSectionStart). The script engine's per-type getters (GetSSXCameraManualHeader1 and the like) use it.
 *
 * @param i  the variation index
 * @return the custom header, or 0
 */
void* cScriptPlayerEntity::GetHeader(int i)
{
    int* table = (int*)mpVariationTable;
    const char* entityData = mpData + table[i];  // the table holds byte offsets into the entity data
    tInSeqEntityHeader* entityHeader = (tInSeqEntityHeader*)entityData;
    if (entityHeader->headerSize > 8) {
        return &entityHeader->nextSectionStart;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", cScriptPlayerEntity_GetHeader1);
#ifdef SKIP_ASM
/**
 * Returns the custom header of variation @p idx of an entity's script data block, or 0 when it has none.
 *
 * The variation header is at @p base + the variation offset table entry (@p base + 8 + 4 * @p idx); with a headerSize
 * above 8 the custom header starts at its +0x8. The script engine passes the block cScriptPlayerMain_GetEntityScriptData found.
 *
 * @param base  the entity's script data block (tInSeqScriptEntityBlockHeader)
 * @param idx  the variation index
 * @return the custom header, or 0
 */
extern "C" void* cScriptPlayerEntity_GetHeader1(char* base, int idx)
{
    tInSeqScriptEntityBlockHeader* block = (tInSeqScriptEntityBlockHeader*)base;
    unsigned int* table = &block->varOffsetTableStart;
    char* entityData = base + (int)table[idx];  // a byte offset into the block
    tInSeqEntityHeader* entityHeader = (tInSeqEntityHeader*)entityData;
    if (entityHeader->headerSize > 8)
        return &entityHeader->nextSectionStart;
    return 0;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", GetScriptLength__19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Returns the frame count of the entity's current variation (mpSystemHeader->numFrames).
 *
 * cScriptPlayerMain::GetScriptLength takes the maximum over all entities.
 *
 * @return the length in frames
 */
int cScriptPlayerEntity::GetScriptLength()
{
    return mpSystemHeader->numFrames;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", getVariationLength__19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Returns the frame count of the entity's current variation, looked up through the variation table.
 *
 * Reads numFrames from the header at mpData + mpVariationTable[mCurrVariation]; the same value cScriptPlayerEntity::GetScriptLength reads
 * through mpSystemHeader once a variation is set. No retail caller was found.
 *
 * @return the length in frames
 */
int cScriptPlayerEntity::getVariationLength()
{
    const char* base = mpData;
    int* tab = (int*)mpVariationTable;
    int i = mCurrVariation;
    const char* entityData = base + tab[i];  // the table holds byte offsets into the entity data
    return ((tInSeqEntityHeader*)entityData)->numFrames;
}
#endif
//100%
INCLUDE_ASM("inseq/scriptplayerentity", GetCurrVariation__19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Returns the entity's current variation index (mCurrVariation).
 *
 * @return mCurrVariation
 */
int cScriptPlayerEntity::GetCurrVariation()
{
    return (mCurrVariation);
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", GetNumVariations__19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Returns how many variations the entity's script block has (mpBlockHeader->numVariations).
 *
 * cSSXScriptEngine::OnStartScript uses it to pick a variation.
 *
 * @return the variation count
 */
int cScriptPlayerEntity::GetNumVariations()
{
    return (int)mpBlockHeader->numVariations;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", GetNumVariations1_impl__19cScriptPlayerEntityP29tInSeqScriptEntityBlockHeader);
#ifdef SKIP_ASM
/**
 * Returns the variation count (+0x4) of an entity script data block (tInSeqScriptEntityBlockHeader).
 *
 * @param blockHeader  the entity's script data block
 * @return its numVariations
 */
int cScriptPlayerEntity::GetNumVariations1_impl(tInSeqScriptEntityBlockHeader* blockHeader) {
    return blockHeader->numVariations;
}
#endif
//100%
INCLUDE_ASM("inseq/scriptplayerentity", GetProjectID__19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Returns the project id of the script this entity belongs to (mpOwner's mpSystemHeader, word +0x4).
 *
 * @return the script's projectID
 */
int cScriptPlayerEntity::GetProjectID()
{
    return ((int)mpOwner->mpSystemHeader->projectID);
}
#endif
//100%
INCLUDE_ASM("inseq/scriptplayerentity", GetDataSize__19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Returns the size in bytes of the entity's script data block (mpBlockHeader->blockSize).
 *
 * @return the block size
 */
int cScriptPlayerEntity::GetDataSize()
{
    return *((int*)mpBlockHeader);
}
#endif
//100%
INCLUDE_ASM("inseq/scriptplayerentity", cScriptPlayerEntity_GetDataSize1);
#ifdef SKIP_ASM
/**
 * Returns the size (blockSize, word +0x0) of an entity script data block.
 *
 * cScriptPlayerMain_GetEntityScriptData steps over entity blocks with it.
 *
 * @param blockHeader  the entity's script data block
 * @return its blockSize
 */
extern "C" int cScriptPlayerEntity_GetDataSize1(int *blockHeader) {
    return *blockHeader;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", GetType__19cScriptPlayerEntity);
#ifdef SKIP_ASM
/**
 * Returns the type of the entity's current variation (mpSystemHeader->type).
 *
 * The script engines (cSSXScriptEngine::OnStartScript, cScriptEntityCamera::OnInSeqLock) and cScriptCameraController::addCamera switch on it
 * to tell entity kinds apart (5 in OnStartScript; manual, target, subject and algorithmic cameras).
 *
 * @return the entity type
 */
unsigned char cScriptPlayerEntity::GetType()
{
    return mpSystemHeader->type;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", cScriptPlayerEntity_GetType1);
#ifdef SKIP_ASM
/**
 * Returns the entity type of an entity script data block: the type byte of the variation header its first table entry
 * (+0x8) points to.
 *
 * No retail caller was found.
 *
 * @param blockHeader  the entity's script data block
 * @return the type byte
 */
extern "C" unsigned char cScriptPlayerEntity_GetType1(tInSeqScriptEntityBlockHeader* blockHeader) {
    char* block = (char*)blockHeader;
    char* entityData = block + (int)blockHeader->varOffsetTableStart;  // a byte offset into the block
    return ((tInSeqEntityHeader*)entityData)->type;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerentity", DoFrameUpdate__19cScriptPlayerEntityff);
#ifdef SKIP_ASM
/**
 * Advances every channel of the entity to a frame and passes the resulting events to the entity comm
 * interface.
 *
 * Calls each channel's Update (slot 3) with @p currFrameNum and @p dt, ORing the results and the event bits
 * they raise. With an entity comm interface it then calls OnInSeqKeyEvent (slot 3, only when bits were
 * raised) and OnInSeqUpdate (slot 4) with the frame, the step and the entity type.
 *
 * @param currFrameNum  script frame to update to
 * @param dt            frame step since the last update (On Tour frameDelta)
 * @return nonzero while any channel is still playing (its Update returned true)
 */
int cScriptPlayerEntity::DoFrameUpdate(float currFrameNum, float dt)
{
    cScriptPlayerEntity* self = this;
    int flags = 0;
    bool any = false;
    for (int i = 0; i < (self->mpSystemHeader)->numChannels; i++) {
        int out = 0;
        any = self->mpChannelPlayers[i]->Update(currFrameNum, dt, out) | any;
        flags |= out;
    }
    cInSeqCommEntity* entityComm = self->mpEntityComm;
    if (entityComm != 0) {
        if (flags != 0) {
            entityComm->OnInSeqKeyEvent(self, self->mpSystemHeader->type, currFrameNum, flags);
        }
        self->mpEntityComm->OnInSeqUpdate(self, self->mpSystemHeader->type, currFrameNum, dt, flags);
    }
    return any;
}
#endif
