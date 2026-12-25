#include "common.h"
#include "replay/frame.h"
#include "ai/rider.h"
#include "inseq/scriptplayerchannel.h"
#include "inseq/inseq.h"
#include "inseq/scriptplayerentity.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "bx/memory.h"
#include "scripter/scanimmgr.h"

//100%
INCLUDE_ASM("inseq/scriptplayerchannel", __25cScriptPlayerChannelBlock);
#ifdef SKIP_ASM
/**
 * Constructs a block channel: clears the data, owner, header, next-key, block-array and active-block fields.
 */
cScriptPlayerChannelBlock::cScriptPlayerChannelBlock()
{
    mpData = 0;
    mpOwner = 0;
    mpHeader = 0;
    mpNextKey = 0;
    mNextKeyIndex = 0;
    mpBlockArray = 0;
    mpActiveBlockList = 0;
    mNumActiveBlocks = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("inseq/scriptplayerchannel", _$_25cScriptPlayerChannelBlock);
#ifdef SKIP_ASM
/**
 * Destroys a block channel: stops it (freeing its key buffer). Its memory goes back through cScriptMemOp's operator
 * delete (operator_delete1).
 */
cScriptPlayerChannelBlock::~cScriptPlayerChannelBlock()
{
    cScriptPlayerChannelBlock::Stop();   // qualified: not a virtual call
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("inseq/scriptplayerchannel", Play__25cScriptPlayerChannelBlockPCcP19cScriptPlayerEntityRi);
#ifdef SKIP_ASM
extern "C" void LoadNextScriptKey__25cScriptPlayerChannelBlock(cScriptPlayerChannelBlock* self);

/**
 * Starts a block channel of an in-game script sequence and activates every key that starts at frame 0.
 *
 * Stores the data and owner; when the channel has keys it allocates data[1] active-key records of 0x1C bytes from
 * the owner's script heap (cScriptHeap::AllocMem, On Tour cScriptHeap::AllocMem), resets the index and starts at the first
 * key (data + 4). Each key whose start frame (+4) is 0 sets 0x4 in @p events and is activated
 * (cScriptPlayerChannelBlock::AddActiveKey, LoadNextScriptKey).
 *
 * @param pScriptData  the channel's script data: key count, active-key count, keys
 * @param pOwner  the script player entity that owns the channel
 * @param events  the sequence's event bits
 * @return true when the channel has keys, otherwise false
 */
bool cScriptPlayerChannelBlock::Play(const char* pScriptData, cScriptPlayerEntity* pOwner, int& events)
{
    tInSeqBlockChannelHeader* header = (tInSeqBlockChannelHeader*)pScriptData;
    mpData = pScriptData;
    mpOwner = pOwner;
    mpHeader = header;
    if (header->numKeys != 0) {
        cInSeq* heap = pOwner->mpOwner->mpManager;
        mpBlockArray = (tBlockEntry*)heap->mHeap.AllocMem(header->numTracks * 0x1C);
        mNextKeyIndex = 0;
        tInSeqBlockChannelHeader* base = mpHeader;
        mpNextKey = (tInSeqBlockChannelKey*)&base->keyStart;
        if (&base->keyStart != 0 && ((tInSeqBlockChannelKey*)&base->keyStart)->frameStart == 0) do {
            events |= 4;
            AddActiveKey(mpNextKey);
            LoadNextScriptKey();
        } while (mpNextKey != 0 &&
               mpNextKey->frameStart == 0);
    }
    return mpHeader->numKeys != 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("inseq/scriptplayerchannel", Stop__25cScriptPlayerChannelBlock);
#ifdef SKIP_ASM
/**
 * Stops a block channel: frees its active-key buffer to the owner's script heap and clears its state (only when it
 * has an owner).
 */
void cScriptPlayerChannelBlock::Stop()
{
    cScriptPlayerEntity* owner = mpOwner;
    if (((char*)owner) != 0) {
        void* heapBlock = mpBlockArray;
        if (heapBlock != 0) {
            owner->mpOwner->mpManager->mHeap.FreeMem(heapBlock);
        }
        mpData = 0;
        mpOwner = 0;
        mpHeader = 0;
        mpNextKey = 0;
        mNextKeyIndex = 0;
        mpBlockArray = 0;
        mpActiveBlockList = 0;
        mNumActiveBlocks = 0;
    }
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerchannel", Update__25cScriptPlayerChannelBlockffRi);
#ifdef SKIP_ASM
/**
 * Advances a block channel to a frame: drops active keys that have ended and activates every key that has started.
 *
 * Each active key whose end frame has passed is unlinked (0x8 in @p events) and the active count drops; then every
 * pending key whose start frame is reached sets 0x4 and is activated (AddActiveKey, LoadNextScriptKey).
 *
 * @param currFrameNum  the sequence's current frame
 * @param frameDelta  the frames since the last update (unused)
 * @param events  the sequence's event bits
 * @return false when no key is active or pending, otherwise true
 */
bool cScriptPlayerChannelBlock::Update(float currFrameNum, float frameDelta, int& events)
{
    float zeroF;
    tBlockEntry* prev = 0;
    tBlockEntry* event = mpActiveBlockList;
    while (event != 0) {
        if ((float)event->data.scriptEndFrame <= currFrameNum) {
            events |= 8;
            if (prev == 0) {
                event = mpActiveBlockList = event->pNext;
            } else {
                event = event->pNext;
                prev->pNext = event;
            }
            mNumActiveBlocks--;
        } else {
            prev = event;
            event = event->pNext;
        }
    }
    zeroF = 0.0f;
loop:
    do {
        if (mpNextKey != 0 && currFrameNum - (float)(mpNextKey)->frameStart >= zeroF) {
            events |= 4;
            AddActiveKey(mpNextKey);
            LoadNextScriptKey();
            goto loop;
        }
    } while (0);
    if (mpActiveBlockList == 0 && mpNextKey == 0)
        return false;
    return true;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerchannel", GetNextKeyFrame__25cScriptPlayerChannelBlock);
#ifdef SKIP_ASM
struct sCacheTimeNode {
    char pad[0xC];
    int time;
    char pad2[0x18 - 0x10];
    sCacheTimeNode* next;
};

/**
 * Returns the earliest frame at which the block channel changes: the soonest end of an active key or the next key's
 * start.
 *
 * @return that frame, or -1 when the channel is not playing, has no keys or nothing is left
 */
int cScriptPlayerChannelBlock::GetNextKeyFrame()
{
    if (mpData == 0) {
        return -1;
    }
    if (*(unsigned short*)mpHeader == 0) {
        return -1;
    }
    int best = -1;
    sCacheTimeNode* n = (sCacheTimeNode*)mpActiveBlockList;
    unsigned short* cur = (unsigned short*)mpNextKey;
    for (; n != 0; n = n->next) {
        int keyTime = n->time;
        if (best < 0 || keyTime < best) {
            best = keyTime;
        }
    }
    if (cur != 0) {
        int keyTime = cur[2];
        if (best < 0 || keyTime < best) {
            best = keyTime;
        }
    }
    return best;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerchannel", AddActiveKey__25cScriptPlayerChannelBlockP21tInSeqBlockChannelKey);
#ifdef SKIP_ASM
/**
 * Starts a block key: fills mpBlockArray[key track] from the key and pushes it on mpActiveBlockList.
 *
 * Copies the key's fields, points the entry's custom data at the bytes after the key's 0x10-byte header when the key
 * is larger, and counts mNumActiveBlocks up.
 *
 * @param pKey  the key to start
 * @return the entry
 */
tBlockEntry* cScriptPlayerChannelBlock::AddActiveKey(tInSeqBlockChannelKey* pKey)
{
    tBlockEntry* pNewKey = &mpBlockArray[pKey->track];
    pNewKey->data.value = pKey->enumVal;
    pNewKey->data.track = pKey->track;
    pNewKey->data.overlapInFrames = pKey->numOverlapFrames;
    pNewKey->data.scriptStartFrame = pKey->frameStart;
    pNewKey->data.scriptEndFrame = pKey->frameEnd;
    pNewKey->pCustom = 0;
    if (pKey->keySize > 0x10) {
        pNewKey->pCustom = &pKey->customDataStart;
    }
    pNewKey->pNext = mpActiveBlockList;
    mpActiveBlockList = pNewKey;
    mNumActiveBlocks++;
    return pNewKey;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerchannel", LoadNextScriptKey__25cScriptPlayerChannelBlock);
#ifdef SKIP_ASM
/**
 * Steps mpNextKey to the following key (each key starts with its size), or to 0 after the header's last key.
 */
void cScriptPlayerChannelBlock::LoadNextScriptKey()
{
    int idx = mNextKeyIndex;
    if (idx == mpHeader->numKeys - 1) {
        mpNextKey = 0;
    } else {
        // ORIGINAL-PTR: keys are variable-length records; the next one starts keySize bytes on
        tInSeqBlockChannelKey* key = mpNextKey;
        char* cur = (char*)key;
        mpNextKey = (tInSeqBlockChannelKey*)(cur + key->keySize);
        mNextKeyIndex = idx + 1;
    }
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerchannel", __25cScriptPlayerChannelEvent);
#ifdef SKIP_ASM
/**
 * Constructs an event channel: clears the data, owner, header, next-key and event-array fields, mNumActiveEvents
 * and mEventFrame.
 */
cScriptPlayerChannelEvent::cScriptPlayerChannelEvent()
{
    mpData = 0;
    mpOwner = 0;
    mpHeader = 0;
    mpNextKey = 0;
    mNextKeyIndex = 0;
    mpEventArray = 0;
    mNumActiveEvents = 0;
    mEventFrame = 0.0f;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("inseq/scriptplayerchannel", _$_25cScriptPlayerChannelEvent);
#ifdef SKIP_ASM
/**
 * Destroys an event channel: stops it (freeing its key buffer). Its memory goes back through cScriptMemOp's operator
 * delete (operator_delete1).
 */
cScriptPlayerChannelEvent::~cScriptPlayerChannelEvent()
{
    cScriptPlayerChannelEvent::Stop();   // qualified: not a virtual call
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("inseq/scriptplayerchannel", Play__25cScriptPlayerChannelEventPCcP19cScriptPlayerEntityRi);
#ifdef SKIP_ASM
extern "C" tEventEntry* AddActiveKey__25cScriptPlayerChannelEventP21tInSeqEventChannelKey(cScriptPlayerChannelEvent* self,
                                                               tInSeqEventChannelKey* rec);
extern "C" void LoadNextScriptKey__25cScriptPlayerChannelEvent(cScriptPlayerChannelEvent* self);

/**
 * Starts an event channel of an in-game script sequence and fires every event key at frame 0.
 *
 * Stores the data and owner; when the channel has keys it allocates data[1] records of 8 bytes from the owner's
 * script heap (cScriptHeap::AllocMem), resets the index and starts at the first key (data + 4). Each key whose frame (+2)
 * is 0 sets 0x10 in @p events and is fired (AddActiveKey, LoadNextScriptKey); the last-fired frame (+0x24) is reset
 * each time.
 *
 * @param pScriptData  the channel's script data: key count, buffer count, keys
 * @param pOwner  the script player entity that owns the channel
 * @param events  the sequence's event bits
 * @return true while a key is still pending, otherwise false
 */
bool cScriptPlayerChannelEvent::Play(const char* pScriptData, cScriptPlayerEntity* pOwner, int& events)
{
    tInSeqEventChannelHeader* header = (tInSeqEventChannelHeader*)pScriptData;
    mpData = pScriptData;
    mpOwner = pOwner;
    mpHeader = header;
    if (header->numKeys != 0) {
        cInSeq* heap = pOwner->mpOwner->mpManager;
        mpEventArray = (tEventEntry*)heap->mHeap.AllocMem(header->maxSimultaneousEvents * 8);
        mNextKeyIndex = 0;
        tInSeqEventChannelHeader* base = mpHeader;
        mpNextKey = (tInSeqEventChannelKey*)&base->keyStart;
        if (&base->keyStart != 0 && ((tInSeqEventChannelKey*)&base->keyStart)->frameNum == 0) do {
            events |= 0x10;
            AddActiveKey(mpNextKey);
            LoadNextScriptKey();
            mEventFrame = 0.0f;
        } while (mpNextKey != 0 &&
               mpNextKey->frameNum == 0);
    }
    return mpNextKey != 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("inseq/scriptplayerchannel", Stop__25cScriptPlayerChannelEvent);
#ifdef SKIP_ASM
/**
 * Stops an event channel: frees its key buffer to the owner's script heap and clears its state (only when it has an
 * owner).
 */
void cScriptPlayerChannelEvent::Stop()
{
    cScriptPlayerEntity* owner = mpOwner;
    if (((char*)owner) != 0) {
        void* heapBlock = mpEventArray;
        if (heapBlock != 0) {
            owner->mpOwner->mpManager->mHeap.FreeMem(heapBlock);
        }
        mpData = 0;
        mpOwner = 0;
        mpHeader = 0;
        mpNextKey = 0;
        mNextKeyIndex = 0;
        mpEventArray = 0;
        mNumActiveEvents = 0;
        mEventFrame = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerchannel", Update__25cScriptPlayerChannelEventffRi);
#ifdef SKIP_ASM
/**
 * Advances an event channel to a frame and fires every event key that has been reached.
 *
 * When @p currFrameNum differs from the last fired frame (+0x24) the per-frame count (+0x20) is cleared. Each pending key
 * whose frame is reached sets 0x10 in @p events, is fired (AddActiveKey), records its frame and loads the next key.
 *
 * @param currFrameNum  the sequence's current frame
 * @param frameDelta  the frames since the last update (unused)
 * @param events  the sequence's event bits
 * @return true while a key is still pending, otherwise false
 */
bool cScriptPlayerChannelEvent::Update(float currFrameNum, float frameDelta, int& events)
{
    if (mEventFrame != currFrameNum) {
        mNumActiveEvents = 0;
    }
    while ((char*)mpNextKey != 0) {
        float keyFrameNum = (float)mpNextKey->frameNum;
        if (currFrameNum < keyFrameNum) break;
        events |= 0x10;
        AddActiveKey(mpNextKey);
        mEventFrame = keyFrameNum;
        LoadNextScriptKey();
    }
    return (char*)mpNextKey != 0;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerchannel", GetNextKeyFrame__25cScriptPlayerChannelEvent);
#ifdef SKIP_ASM
/**
 * Returns the frame of the event channel's next pending key.
 *
 * @return that frame, or -1 when the channel is not playing, has no keys or none is pending
 */
int cScriptPlayerChannelEvent::GetNextKeyFrame()
{
    if (mpData == 0) {
        return -1;
    }
    if (*(unsigned short*)mpHeader == 0) {
        return -1;
    }
    unsigned short* cur = (unsigned short*)mpNextKey;
    int nextKeyFrame = -1;
    if (cur) {
        nextKeyFrame = cur[1];
    }
    return nextKeyFrame;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerchannel", AddActiveKey__25cScriptPlayerChannelEventP21tInSeqEventChannelKey);
#ifdef SKIP_ASM
/**
 * Fires an event key: fills mpEventArray[mNumActiveEvents] with the key's id and its payload (the bytes after the
 * 8-byte header, when any), and counts mNumActiveEvents up.
 *
 * @param rec  the key (On Tour tInSeqEventChannelKey* pKey)
 * @return the entry (On Tour tEventEntry*)
 */
tEventEntry* cScriptPlayerChannelEvent::AddActiveKey(tInSeqEventChannelKey* rec)
{
    tEventEntry* newKey = &mpEventArray[mNumActiveEvents];
    newKey->eventID = rec->enumVal;
    newKey->pCustom = 0;
    if (rec->keySize > 8) {
        newKey->pCustom = &rec->customDataStart;
    }
    mNumActiveEvents += 1;
    return newKey;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerchannel", LoadNextScriptKey__25cScriptPlayerChannelEvent);
#ifdef SKIP_ASM
/**
 * Steps mpNextKey to the following key (each key starts with its size), or to 0 after the header's last key.
 */
void cScriptPlayerChannelEvent::LoadNextScriptKey()
{
    int idx = mNextKeyIndex;
    if (idx == mpHeader->numKeys - 1) {
        mpNextKey = 0;
    } else {
        // ORIGINAL-PTR: keys are variable-length records; the next one starts keySize bytes on
        tInSeqEventChannelKey* key = mpNextKey;
        char* cur = (char*)key;
        mpNextKey = (tInSeqEventChannelKey*)(cur + key->keySize);
        mNextKeyIndex = idx + 1;
    }
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerchannel", __26cScriptPlayerChannelObject);
#ifdef SKIP_ASM
/**
 * Constructs an object channel: clears the data, owner, header, next-key, object-array and active-object fields.
 */
cScriptPlayerChannelObject::cScriptPlayerChannelObject()
{
    mpData = 0;
    mpOwner = 0;
    mpHeader = 0;
    mpNextKey = 0;
    mNextKeyIndex = 0;
    mpObjectArray = 0;
    mpActiveObjectList = 0;
    mNumActiveObjects = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("inseq/scriptplayerchannel", _$_26cScriptPlayerChannelObject);
#ifdef SKIP_ASM
/**
 * Destroys an object channel: stops it (freeing its key buffer). Its memory goes back through cScriptMemOp's operator
 * delete (operator_delete1).
 */
cScriptPlayerChannelObject::~cScriptPlayerChannelObject()
{
    cScriptPlayerChannelObject::Stop();   // qualified: not a virtual call
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("inseq/scriptplayerchannel", Play__26cScriptPlayerChannelObjectPCcP19cScriptPlayerEntityRi);
#ifdef SKIP_ASM
extern "C" void LoadNextScriptKey__26cScriptPlayerChannelObject(cScriptPlayerChannelObject* self);

/**
 * Starts an object channel of an in-game script sequence and activates every key that starts at frame 0.
 *
 * Stores the data and owner; when the channel has keys it allocates data[1] active-key records of 0x24 bytes from
 * the owner's script heap (cScriptHeap::AllocMem; an empty loop over them follows), resets the index and starts at the
 * first key. Each key whose start frame (+4) is 0 sets 0x1 in @p events and is activated
 * (cScriptPlayerChannelObject::AddActiveKey, LoadNextScriptKey).
 *
 * @param pScriptData  the channel's script data: key count, active-key count, keys
 * @param pOwner  the script player entity that owns the channel
 * @param events  the sequence's event bits
 * @return true when the channel has keys, otherwise false
 */
bool cScriptPlayerChannelObject::Play(const char* pScriptData, cScriptPlayerEntity* pOwner, int& events)
{
    tInSeqObjectChannelHeader* header = (tInSeqObjectChannelHeader*)pScriptData;
    mpData = pScriptData;
    mpOwner = pOwner;
    mpHeader = header;
    if (header->numKeys != 0) {
        cInSeq* heap = pOwner->mpOwner->mpManager;
        mpObjectArray = (tObjectEntry*)heap->mHeap.AllocMem(header->numTracks * 36);
        for (int i = 0; i < mpHeader->numTracks; i++) {
        }
        mNextKeyIndex = 0;
        tInSeqObjectChannelHeader* base = mpHeader;
        mpNextKey = (tInSeqObjectChannelKey*)&base->keyStart;
        if (&base->keyStart != 0 && ((tInSeqObjectChannelKey*)&base->keyStart)->frameStart == 0) do {
            events |= 1;
            AddActiveKey(mpNextKey);
            LoadNextScriptKey();
        } while (mpNextKey != 0 &&
               mpNextKey->frameStart == 0);
    }
    return mpHeader->numKeys != 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("inseq/scriptplayerchannel", Stop__26cScriptPlayerChannelObject);
#ifdef SKIP_ASM
/**
 * Stops an object channel: frees its active-key buffer to the owner's script heap and clears its state (only when
 * it has an owner).
 */
void cScriptPlayerChannelObject::Stop()
{
    cScriptPlayerEntity* owner = mpOwner;
    if (((char*)owner) != 0) {
        void* heapBlock = mpObjectArray;
        if (heapBlock != 0) {
            owner->mpOwner->mpManager->mHeap.FreeMem(heapBlock);
        }
        mpData = 0;
        mpOwner = 0;
        mpHeader = 0;
        mpNextKey = 0;
        mNextKeyIndex = 0;
        mpObjectArray = 0;
        mpActiveObjectList = 0;
        mNumActiveObjects = 0;
    }
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerchannel", Update__26cScriptPlayerChannelObjectffRi);
#ifdef SKIP_ASM
/**
 * Advances an object channel to a frame: moves active keys on, drops ended ones and activates every key that has
 * started.
 *
 * Active keys that have ended are unlinked (0x2 in @p events); the others advance their value by speed * @p frameDelta.
 * Each pending key whose start frame is reached sets 0x1, is activated and has its value advanced by the frames it is
 * late (t - start) times its speed.
 *
 * @param currFrameNum  the sequence's current frame
 * @param frameDelta  the frames since the last update
 * @param events  the sequence's event bits
 * @return false when no key is active or pending, otherwise true
 */
bool cScriptPlayerChannelObject::Update(float currFrameNum, float frameDelta, int& events)
{
    float zeroF;
    tObjectEntry* prev = 0;
    tObjectEntry* event = mpActiveObjectList;
    while (event != 0) {
        if ((float)event->data.scriptEndFrame <= currFrameNum) {
            events |= 2;
            if (prev == 0) {
                event = mpActiveObjectList = event->pNext;
            } else {
                event = event->pNext;
                prev->pNext = event;
            }
            mNumActiveObjects--;
        } else {
            prev = event;
            event->data.currObjectFrame += event->data.playRate * frameDelta;
            event = event->pNext;
        }
    }
    zeroF = 0.0f;
loop:
    do {
        if (mpNextKey != 0) {
            float frameDiff = currFrameNum - (float)(mpNextKey)->frameStart;
            if (frameDiff >= zeroF) {
                events |= 1;
                tObjectEntry* n = AddActiveKey(mpNextKey);
                n->data.currObjectFrame += frameDiff * n->data.playRate;
                LoadNextScriptKey();
                goto loop;
            }
        }
    } while (0);
    if (mpActiveObjectList == 0 && mpNextKey == 0)
        return false;
    return true;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerchannel", GetNextKeyFrame__26cScriptPlayerChannelObject);
#ifdef SKIP_ASM
struct sCacheTimeNode2 {
    char pad[0x8];
    int time;
    char pad2[0x20 - 0xC];
    sCacheTimeNode2* next;
};

/**
 * Returns the earliest frame at which the object channel changes: the soonest end of an active key or the next
 * key's start.
 *
 * @return that frame, or -1 when the channel is not playing, has no keys or nothing is left
 */
int cScriptPlayerChannelObject::GetNextKeyFrame()
{
    if (mpData == 0) {
        return -1;
    }
    if (*(unsigned short*)mpHeader == 0) {
        return -1;
    }
    int best = -1;
    sCacheTimeNode2* n = (sCacheTimeNode2*)mpActiveObjectList;
    unsigned short* cur = (unsigned short*)mpNextKey;
    for (; n != 0; n = n->next) {
        int keyTime = n->time;
        if (best < 0 || keyTime < best) {
            best = keyTime;
        }
    }
    if (cur != 0) {
        int keyTime = cur[2];
        if (best < 0 || keyTime < best) {
            best = keyTime;
        }
    }
    return best;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerchannel", AddActiveKey__26cScriptPlayerChannelObjectP22tInSeqObjectChannelKey);
#ifdef SKIP_ASM
/**
 * Starts an object key: fills mpObjectArray[key track] from the key and pushes it on mpActiveObjectList.
 *
 * Copies the key's fields (the object's start frame becomes its float current frame), points the entry's custom data
 * at the bytes after the key's 0x18-byte header when the key is larger, and counts mNumActiveObjects up.
 *
 * @param pKey  the key to start
 * @return the entry
 */
tObjectEntry* cScriptPlayerChannelObject::AddActiveKey(tInSeqObjectChannelKey* pKey)
{
    tObjectEntry* pNewKey = &mpObjectArray[pKey->track];
    pNewKey->data.objectID = pKey->objectID;
    pNewKey->data.blendInFrames = pKey->blendInFrames;
    pNewKey->data.currObjectFrame = pKey->objectFrameStart;
    pNewKey->data.playRate = pKey->playRate;
    pNewKey->data.trackIndex = pKey->track;
    pNewKey->data.scriptStartFrame = pKey->frameStart;
    pNewKey->data.scriptEndFrame = pKey->frameEnd;
    pNewKey->pCustom = 0;
    if (pKey->keySize > 0x18) {
        pNewKey->pCustom = &pKey->customDataStart;
    }
    pNewKey->pNext = mpActiveObjectList;
    mpActiveObjectList = pNewKey;
    mNumActiveObjects++;
    return pNewKey;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerchannel", LoadNextScriptKey__26cScriptPlayerChannelObject);
#ifdef SKIP_ASM
/**
 * Steps mpNextKey to the following key (each key starts with its size), or to 0 after the header's last key.
 */
void cScriptPlayerChannelObject::LoadNextScriptKey()
{
    int idx = mNextKeyIndex;
    if (idx == mpHeader->numKeys - 1) {
        mpNextKey = 0;
    } else {
        // ORIGINAL-PTR: keys are variable-length records; the next one starts keySize bytes on
        tInSeqObjectChannelKey* key = mpNextKey;
        char* cur = (char*)key;
        mpNextKey = (tInSeqObjectChannelKey*)(cur + key->keySize);
        mNextKeyIndex = idx + 1;
    }
}
#endif
