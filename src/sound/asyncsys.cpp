#include "common.h"
#include "sound/streamsys.h"
#include "bx/appman.h"
#include "sound/asyncsys.h"
#include "ealib/hlafile.h"
#include "worldpainter/worldpainterquery.h"
#include "ai/rider.h"
#include "be/beintnewrace.h"
#include "sound/ssxaudio.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "camera/camera.h"
#include "be/beintplayer.h"
#include "be/beintstat.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/filesys.h"
#include "ealib/snd.h"
#include "fe/ovstate.h"
#include "render/lightman.h"
#include "sound/ps2soundman.h"
#include "ealib/mem.h"
#include "ealib/timer.h"

#ifdef SKIP_ASM
struct cAsyncSys;
extern "C" void cAsyncSys_DoCancel(cAsyncSys*, bool);
#endif

//100%
INCLUDE_ASM("sound/asyncsys", cAsyncSys_DoCancel);
#ifdef SKIP_ASM
/**
 * Cancels the current asynchronous bank load, optionally the whole queue, then starts the next one.
 *
 * Pops the front entries of the four request queues (user handle, slot, kind, flags). While a load is busy, kinds 0..2
 * cancel and release the async file and report the end through the object's vtable slot 5 (state 1 when the cancel
 * succeeded, else 2, with the slot's file name), clearing the busy flag. With @p flush set the queues are emptied.
 * Finally cAsyncSys_ASYNCSYS_StartLoad. cAsyncSys_ASYNCSYS_Cancel, cAsyncSys_ASYNCSYS_CancelCurrent,
 * cAsyncSys_ASYNCSYS_CancelAll, cAsyncSys_ASYNCSYS_DeInit, cAsyncSys_ASYNCSYS_Update and cSSXAudio_InGamePurge call it.
 *
 * @param flush  nonzero to cancel every queued request too
 */
void cAsyncSys::DoCancel(bool flush)
{
    cAsyncSys* asyncSys = this;
    int id = -1;
    {
        cCircBuffer* queue = &asyncSys->mUserHandle;
        if (asyncSys->mUserHandle.Head != asyncSys->mUserHandle.Tail) {
            int frontValue = queue->Array[queue->Tail];
            if (++asyncSys->mUserHandle.Tail >= asyncSys->mUserHandle.ArraySize)
                asyncSys->mUserHandle.Tail = 0;
            id = frontValue;
        }
    }
    int slot;
    {
        cCircBuffer* queue = &asyncSys->mFilenameIndex;
        if (asyncSys->mFilenameIndex.Head == asyncSys->mFilenameIndex.Tail) {
            slot = -1;
        } else {
            int frontValue = queue->Array[queue->Tail];
            if (++asyncSys->mFilenameIndex.Tail >= asyncSys->mFilenameIndex.ArraySize)
                asyncSys->mFilenameIndex.Tail = 0;
            slot = frontValue;
        }
    }
    int kind;
    {
        cCircBuffer* queue = &asyncSys->mMemType;
        if (asyncSys->mMemType.Head == asyncSys->mMemType.Tail) {
            kind = -1;
        } else {
            int frontValue = queue->Array[queue->Tail];
            if (++asyncSys->mMemType.Tail >= asyncSys->mMemType.ArraySize)
                asyncSys->mMemType.Tail = 0;
            kind = frontValue;
        }
    }
    {
        cCircBuffer* queue = &asyncSys->mMainMemFlags;
        if (asyncSys->mMainMemFlags.Head != asyncSys->mMainMemFlags.Tail) {
            int frontValue = queue->Array[queue->Tail];
            if (++asyncSys->mMainMemFlags.Tail >= asyncSys->mMainMemFlags.ArraySize)
                asyncSys->mMainMemFlags.Tail = 0;
        }
    }
    if (asyncSys->mBusy) {
        switch (kind) {
        case keSoundMemLocation_Dynamic:
        case keSoundMemLocation_Sound: {
            int cancelResult = ASYNCFILE_cancel(asyncSys->mHandle);
            ASYNCFILE_release(asyncSys->mHandle, 0, 0);
            asyncSys->ASYNCSYS_OnEndAsyncLoad(id, -1,
                                              cancelResult == kASYNCFILE_Ok ? keAsyncSysEndState_Cancelled
                                                                            : keAsyncSysEndState_Error,
                                              asyncSys->mFilename[slot], 0, 0);
            asyncSys->mBusy = 0;
            break;
        }
        case keSoundMemLocation_Main: {
            int cancelResult = ASYNCFILE_cancel(asyncSys->mHandle);
            ASYNCFILE_release(asyncSys->mHandle, 0, 0);
            asyncSys->ASYNCSYS_OnEndAsyncLoad(id, -1,
                                              cancelResult == kASYNCFILE_Ok ? keAsyncSysEndState_Cancelled
                                                                            : keAsyncSysEndState_Error,
                                              asyncSys->mFilename[slot], 0, 0);
            asyncSys->mBusy = 0;
            break;
        }
        }
    }
    if (flush) {
        asyncSys->mUserHandle.Tail = asyncSys->mUserHandle.Head;
        asyncSys->mFilenameIndex.Tail = asyncSys->mFilenameIndex.Head;
        asyncSys->mMemType.Tail = asyncSys->mMemType.Head;
        asyncSys->mMainMemFlags.Tail = asyncSys->mMainMemFlags.Head;
    }
    ASYNCSYS_StartLoad();
}
#endif

//100%
INCLUDE_ASM("sound/asyncsys", cAsyncSys_cAsyncSys);
#ifdef SKIP_ASM
/**
 * Constructs the asynchronous sound-bank loader.
 *
 * Creates four circular FIFOs of 6 entries (each a 0x18-byte "CircFIFOBuff" buffer, with zeroed read/write
 * indices), clears the other counters and stores itself in gpAsyncSys.
 */
cAsyncSys::cAsyncSys()
{
    mUserHandle.ArraySize = 6;
    mBusy = 0;
    mFileIndex = 0;
    mUserHandle.Head = 0;
    mUserHandle.Tail = 0;
    mUserHandle.Array = (int*)operator_new(0x18, "CircFIFOBuff", 0, 0);
    mFilenameIndex.ArraySize = 6;
    mFilenameIndex.Head = 0;
    mFilenameIndex.Tail = 0;
    mFilenameIndex.Array = (int*)operator_new(0x18, "CircFIFOBuff", 0, 0);
    mMemType.ArraySize = 6;
    mMemType.Head = 0;
    mMemType.Tail = 0;
    mMemType.Array = (int*)operator_new(0x18, "CircFIFOBuff", 0, 0);
    mMainMemFlags.ArraySize = 6;
    mMainMemFlags.Head = 0;
    mMainMemFlags.Tail = 0;
    mMainMemFlags.Array = (int*)operator_new(0x18, "CircFIFOBuff", 0, 0);
    mpBuffer = 0;
    mBufferSize = 0;
    gpAsyncSys = this;
}
#endif

//100%
INCLUDE_ASM("sound/asyncsys", _$_9cAsyncSys);
#ifdef SKIP_ASM
/**
 * Destroys the asynchronous sound-bank loader.
 *
 * Calls ASYNCSYS_DeInit, clears the singleton gpAsyncSys and frees the FIFO buffers at +0x1C0, +0x1B0, +0x1A0 and
 * +0x190 (the delete when bit 0 of the in-charge flags is set is g++'s).
 */
cAsyncSys::~cAsyncSys()
{
    ASYNCSYS_DeInit();
    gpAsyncSys = 0;
    if (mMainMemFlags.Array != 0) {
        cMemMan_free(mMainMemFlags.Array);
    }
    if (mMemType.Array != 0) {
        cMemMan_free(mMemType.Array);
    }
    if (mFilenameIndex.Array != 0) {
        cMemMan_free(mFilenameIndex.Array);
    }
    if (mUserHandle.Array != 0) {
        cMemMan_free(mUserHandle.Array);
    }
}
#endif

//100%
INCLUDE_ASM("sound/asyncsys", cAsyncSys_ASYNCSYS_Init__FP9cAsyncSysUi);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); unit declares 1 arg

/**
 * Allocates the async system's buffer.
 *
 * When @p x is nonzero, stores it at offset 0x1D0 and allocates an @p x-byte block named "AsyncSysBuffer" into
 * offset 0x1CC; with 0 it does nothing.
 *
 * @param x      buffer size in bytes, or 0 for no buffer
 * @param flags  allocation type passed to operator new
 */
void cAsyncSys::ASYNCSYS_Init(int x, int flags)
{
    if (x != 0) {
        mBufferSize = x;
        mpBuffer = (char*)operator_new(x, "AsyncSysBuffer", flags, 0);
    }
}
#endif

//100%
INCLUDE_ASM("sound/asyncsys", cAsyncSys_ASYNCSYS_DeInit);
#ifdef SKIP_ASM
/**
 * Shuts the async system down: services it until no request is pending, then frees its buffer.
 *
 * Calls cAsyncSys_DoCancel(self, 1) and, while the pending count (+0x4) is nonzero, sleeps (TIMER_waitticks(2)) and calls
 * it again. Frees the "AsyncSysBuffer" (+0x1CC) and clears it and its size (+0x1D0).
 */
void cAsyncSys::ASYNCSYS_DeInit()
{
    DoCancel(true);
    while (mBusy != 0) {
        TIMER_waitticks(2);
        DoCancel(true);
    }
    if (mpBuffer != 0) {
        cMemMan_free(mpBuffer);
        mpBuffer = 0;
        mBufferSize = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/asyncsys", cAsyncSys_ASYNCSYS_StartLoad);
#ifdef SKIP_ASM
extern "C" int ASYNCFILE_loadat(char* name, void* buf, int size);
extern "C" int ASYNCFILE_load(char* name, int a1);





/**
 * Starts the next queued sound-bank load when the async system is idle and something is queued.
 *
 * Field names are On Tour's cAsyncSys (same offsets): sets mBusy (+0x4) and tells the owner through virtual slot 2
 * (cBankManager_ASYNCSYS_OnBeginAsyncLoad; vtable at +0x1D4) with the front user handle (queue mUserHandle, +0x18C).
 * Then by the front memory type (queue mMemType, +0x1AC, an eSoundMemLocation): keSoundMemLocation_Dynamic and
 * keSoundMemLocation_Sound load the front file name (mFilename slot from queue mFilenameIndex, +0x19C) into the shared
 * buffer mpBuffer (+0x1CC) of mBufferSize (+0x1D0) bytes with ASYNCFILE_loadat; keSoundMemLocation_Main asks the owner
 * for main memory through slots 3
 * (cBankManager_ASYNCSYS_OnAsyncMainMemAlloc, size -1 and the front flags of queue mMainMemFlags, +0x1BC) and 4
 * (cBankManager_ASYNCSYS_OnAsyncMainMemSize) and loads there with ASYNCFILE_loadat, or with ASYNCFILE_load and those flags
 * when no memory came back. The file handle goes to mHandle (+0x0). Any other memory type starts nothing but leaves
 * mBusy set.
 *
 * The queues are only peeked here; cAsyncSys_ASYNCSYS_Update pops them when the load has ended.
 */
void cAsyncSys::ASYNCSYS_StartLoad()
{
    if (mBusy != 0) {
        return;
    }
    cCircBuffer* userHandleQueue = &mUserHandle;
    if (mUserHandle.Head == mUserHandle.Tail) {
        return;
    }
    mBusy = 1;
    ASYNCSYS_OnBeginAsyncLoad(userHandleQueue->Array[userHandleQueue->Tail]);
    switch (mMemType.Peek()) {
    case keSoundMemLocation_Dynamic: {
        mHandle = ASYNCFILE_loadat(mFilename[mFilenameIndex.Peek()], mpBuffer, mBufferSize);
        break;
    }
    case keSoundMemLocation_Sound: {
        mHandle = ASYNCFILE_loadat(mFilename[mFilenameIndex.Peek()], mpBuffer, mBufferSize);
        break;
    }
    case keSoundMemLocation_Main: {
        char* name = mFilename[mFilenameIndex.Peek()];
        void* allocBuffer = ASYNCSYS_OnAsyncMainMemAlloc(mUserHandle.Peek(), -1, mMainMemFlags.Peek());
        int allocSize = ASYNCSYS_OnAsyncMainMemSize(mUserHandle.Peek());
        if (allocBuffer != 0) {
            mHandle = ASYNCFILE_loadat(name, allocBuffer, allocSize);
        } else {
            mHandle = ASYNCFILE_load(name, mMainMemFlags.Peek());
        }
        break;
    }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/asyncsys", cAsyncSys_ASYNCSYS_QueueLoad);
#ifdef SKIP_ASM
/**
 * Queues a sound-bank file for asynchronous loading and starts it when the system is idle.
 *
 * Pushes @p bankId onto the user-handle queue (+0x18C, On Tour mUserHandle), @p memType onto the memory-type queue (+0x1AC,
 * mMemType) and @p memFlags onto the flags queue (+0x1BC, mMainMemFlags); each push is skipped when that queue is full.
 * Copies @p name into the file-name slot +0x8 (mFileIndex) of the six 64-byte names at +0xC, pushes that slot onto the
 * name-index queue (+0x19C), advances the slot (back to 0 after 5) and calls cAsyncSys_ASYNCSYS_StartLoad. The name ring has six slots
 * whatever the queue size, so a seventh pending load overwrites the oldest name. cBankManager_BANK_AsyncLoad (the bank manager's
 * async load) calls it.
 *
 * @param bankId  the bank's user handle, given back to the owner's callbacks (On Tour bankID)
 * @param name  the file name
 * @param memType  where the bank goes: 0 dynamic (shared buffer), 1 main memory, 2 sound memory (On Tour eSoundMemLocation)
 * @param memFlags  main-memory allocation flags (On Tour allocMainMemFlags)
 */
void cAsyncSys::ASYNCSYS_QueueLoad(int bankId, const char* name, int memType, int memFlags)
{
    {
        cCircBuffer* pushQueue = &mUserHandle;
        if ((mUserHandle.Head + 1) % mUserHandle.ArraySize != mUserHandle.Tail) {
            pushQueue->Array[pushQueue->Head] = bankId;
            if (++mUserHandle.Head >= mUserHandle.ArraySize) {
                mUserHandle.Head = 0;
            }
        }
    }
    {
        cCircBuffer* pushQueue = &mMemType;
        if ((mMemType.Head + 1) % mMemType.ArraySize != mMemType.Tail) {
            pushQueue->Array[pushQueue->Head] = memType;
            if (++mMemType.Head >= mMemType.ArraySize) {
                mMemType.Head = 0;
            }
        }
    }
    {
        cCircBuffer* pushQueue = &mMainMemFlags;
        if ((mMainMemFlags.Head + 1) % mMainMemFlags.ArraySize != mMainMemFlags.Tail) {
            pushQueue->Array[pushQueue->Head] = memFlags;
            if (++mMainMemFlags.Head >= mMainMemFlags.ArraySize) {
                mMainMemFlags.Head = 0;
            }
        }
    }
    strcpy(mFilename[mFileIndex], name);
    int slot = mFileIndex++;
    {
        cCircBuffer* pushQueue = &mFilenameIndex;
        if ((mFilenameIndex.Head + 1) % mFilenameIndex.ArraySize != mFilenameIndex.Tail) {
            pushQueue->Array[pushQueue->Head] = slot;
            if (++mFilenameIndex.Head >= mFilenameIndex.ArraySize) {
                mFilenameIndex.Head = 0;
            }
        }
    }
    if (mFileIndex >= 6) {
        mFileIndex = 0;
    }
    ASYNCSYS_StartLoad();
}
#endif

//100%
INCLUDE_ASM("sound/asyncsys", cAsyncSys_ASYNCSYS_Cancel);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


static inline int IsEmpty_UserHandle(cAsyncSys* s)
{
    return s->mUserHandle.Head == s->mUserHandle.Tail;
}

static inline int IsEmpty_FilenameIndex(cAsyncSys* s)
{
    return s->mFilenameIndex.Head == s->mFilenameIndex.Tail;
}

static inline int IsEmpty_MemType(cAsyncSys* s)
{
    return s->mMemType.Head == s->mMemType.Tail;
}

static inline int IsEmpty_MainMemFlags(cAsyncSys* s)
{
    return s->mMainMemFlags.Head == s->mMainMemFlags.Tail;
}

static inline int Peek_UserHandle(cAsyncSys* s)
{
    cCircBuffer* q = &s->mUserHandle;
    if (IsEmpty_UserHandle(s)) {
        return -1;
    }
    return q->Array[q->Tail];
}

static inline int Pop_UserHandle(cAsyncSys* s)
{
    cCircBuffer* q = &s->mUserHandle;
    if (IsEmpty_UserHandle(s)) {
        return -1;
    }
    int v = q->Array[q->Tail];
    if (++s->mUserHandle.Tail >= s->mUserHandle.ArraySize) {
        s->mUserHandle.Tail = 0;
    }
    return v;
}

static inline int Pop_FilenameIndex(cAsyncSys* s)
{
    cCircBuffer* q = &s->mFilenameIndex;
    if (IsEmpty_FilenameIndex(s)) {
        return -1;
    }
    int v = q->Array[q->Tail];
    if (++s->mFilenameIndex.Tail >= s->mFilenameIndex.ArraySize) {
        s->mFilenameIndex.Tail = 0;
    }
    return v;
}

static inline int Pop_MemType(cAsyncSys* s)
{
    cCircBuffer* q = &s->mMemType;
    if (IsEmpty_MemType(s)) {
        return -1;
    }
    int v = q->Array[q->Tail];
    if (++s->mMemType.Tail >= s->mMemType.ArraySize) {
        s->mMemType.Tail = 0;
    }
    return v;
}

static inline int Pop_MainMemFlags(cAsyncSys* s)
{
    cCircBuffer* q = &s->mMainMemFlags;
    if (IsEmpty_MainMemFlags(s)) {
        return -1;
    }
    int v = q->Array[q->Tail];
    if (++s->mMainMemFlags.Tail >= s->mMainMemFlags.ArraySize) {
        s->mMainMemFlags.Tail = 0;
    }
    return v;
}

static inline void Push_UserHandle(cAsyncSys* s, int v)
{
    cCircBuffer* q = &s->mUserHandle;
    if ((s->mUserHandle.Head + 1) % s->mUserHandle.ArraySize != s->mUserHandle.Tail) {
        q->Array[q->Head] = v;
        if (++s->mUserHandle.Head >= s->mUserHandle.ArraySize) {
            s->mUserHandle.Head = 0;
        }
    }
}

static inline void Push_FilenameIndex(cAsyncSys* s, int v)
{
    cCircBuffer* q = &s->mFilenameIndex;
    if ((s->mFilenameIndex.Head + 1) % s->mFilenameIndex.ArraySize != s->mFilenameIndex.Tail) {
        q->Array[q->Head] = v;
        if (++s->mFilenameIndex.Head >= s->mFilenameIndex.ArraySize) {
            s->mFilenameIndex.Head = 0;
        }
    }
}

static inline void Push_MemType(cAsyncSys* s, int v)
{
    cCircBuffer* q = &s->mMemType;
    if ((s->mMemType.Head + 1) % s->mMemType.ArraySize != s->mMemType.Tail) {
        q->Array[q->Head] = v;
        if (++s->mMemType.Head >= s->mMemType.ArraySize) {
            s->mMemType.Head = 0;
        }
    }
}

static inline void Push_MainMemFlags(cAsyncSys* s, int v)
{
    cCircBuffer* q = &s->mMainMemFlags;
    if ((s->mMainMemFlags.Head + 1) % s->mMainMemFlags.ArraySize != s->mMainMemFlags.Tail) {
        q->Array[q->Head] = v;
        if (++s->mMainMemFlags.Head >= s->mMainMemFlags.ArraySize) {
            s->mMainMemFlags.Head = 0;
        }
    }
}

/**
 * Cancels every load queued for one bank, aborting it when it is the one in progress.
 *
 * When busy (+0x4) and the front user handle (+0x18C) is @p id, calls cAsyncSys_DoCancel(this, 0) and returns. Otherwise
 * pops every queued entry from the four queues (user handle, name index, memory type, flags) and pushes back those
 * whose user handle is not @p id, which keeps their order; then, when not busy, starts the next load (cAsyncSys_ASYNCSYS_StartLoad).
 * cBankManager_BANK_SyncLoad calls it.
 *
 * @param id  the bank's user handle (On Tour bankID)
 */
void cAsyncSys::ASYNCSYS_Cancel(int id)
{
    if (mBusy != 0 && Peek_UserHandle(this) == id) {
        DoCancel(false);
        return;
    }
    int n = (mUserHandle.Head - mUserHandle.Tail + mUserHandle.ArraySize) % mUserHandle.ArraySize;
    for (int i = 0; i < n; i++) {
        int queuedHandle = Pop_UserHandle(this);
        if (queuedHandle == id) {
            Pop_FilenameIndex(this);
            Pop_MemType(this);
            Pop_MainMemFlags(this);
        } else {
            Push_UserHandle(this, queuedHandle);
            Push_FilenameIndex(this, Pop_FilenameIndex(this));
            Push_MemType(this, Pop_MemType(this));
            Push_MainMemFlags(this, Pop_MainMemFlags(this));
        }
    }
    if (mBusy == 0) {
        ASYNCSYS_StartLoad();
    }
}
#endif

//100%
INCLUDE_ASM("sound/asyncsys", cAsyncSys_ASYNCSYS_Update);
#ifdef SKIP_ASM
extern "C" int SNDbankadd(int* out, void* bank);

/**
 * Polls the sound-bank load in progress and, once it has finished, registers the bank, hands it to the owner and starts
 * the next load.
 *
 * Only while busy (+0x4). By the front memory type (+0x1AC, an eSoundMemLocation): for keSoundMemLocation_Dynamic and
 * keSoundMemLocation_Sound (loaded into the shared buffer) and for keSoundMemLocation_Main it checks
 * ASYNCFILE_getstatus on the file handle (+0x0): kASYNCFILE_Pending is still loading; kASYNCFILE_Done is done:
 * ASYNCFILE_release gives the data and size. Shared buffer: SNDbankadd adds the bank and writes its handle to +0x0;
 * unless it returns kSNDBANKADD_Uploaded the bank is removed again (SNDbankremove), the owner provides main memory of
 * the full size (virtual slot 3, cBankManager_ASYNCSYS_OnAsyncMainMemAlloc, with the front user handle and flags), the
 * data is copied there (MEM_copy) and added from there; on kSNDBANKADD_Uploaded only the header is kept:
 * SNDbankheadersize gives its size, the owner provides that much and SNDbankheadercopy copies it. Main memory: the data
 * is added where it is. The owner then gets virtual slot 5 (cBankManager_ASYNCSYS_OnEndAsyncLoad) with the user handle,
 * the bank handle, end state 0 (complete), the file name, the memory and the size; an empty file reports handle -1 and
 * end state 2 (error). Then mBusy is cleared, all four queues are popped and cAsyncSys_ASYNCSYS_StartLoad starts the
 * next load. Any other status (kASYNCFILE_Invalid) cancels through cAsyncSys_DoCancel(this, 0).
 *
 * cController_Update (the stream system's update) calls it.
 */
void cAsyncSys::ASYNCSYS_Update()
{
    if (mBusy == 0) {
        return;
    }
    int kind;
    {
        cCircBuffer* memTypeQueue = &mMemType;
        if (mMemType.Head == mMemType.Tail) {
            kind = -1;
        } else {
            kind = memTypeQueue->Array[memTypeQueue->Tail];
        }
    }
    switch (kind) {
    case keSoundMemLocation_Dynamic:
    case keSoundMemLocation_Sound:
        switch (ASYNCFILE_getstatus(mHandle)) {
        case kASYNCFILE_Pending:
            break;
        case kASYNCFILE_Done: {
            void* buf = 0;
            int size = 0;
            ASYNCFILE_release(mHandle, (int*)(&buf), &size);
            if (size > 0) {
                if (SNDbankadd(&mHandle, buf) != kSNDBANKADD_Uploaded) {
                    SNDbankremove(mHandle);
                    void* allocBuffer = ASYNCSYS_OnAsyncMainMemAlloc(mUserHandle.Peek(), size, mMainMemFlags.Peek());
                    MEM_copy(allocBuffer, buf, size);
                    SNDbankadd(&mHandle, allocBuffer);
                    ASYNCSYS_OnEndAsyncLoad(mUserHandle.Peek(), mHandle, keAsyncSysEndState_Complete,
                                            mFilename[mFilenameIndex.Peek()], allocBuffer, size);
                } else {
                    int id = SNDbankheadersize(mHandle);
                    cCircBuffer* userHandleQueue = &mUserHandle;
                    void* allocBuffer = ASYNCSYS_OnAsyncMainMemAlloc(mUserHandle.Peek(), id, mMainMemFlags.Peek());
                    SNDbankheadercopy(allocBuffer, mHandle);
                    ASYNCSYS_OnEndAsyncLoad(mUserHandle.Peek(), mHandle, keAsyncSysEndState_Complete,
                                            mFilename[mFilenameIndex.Peek()], allocBuffer, id);
                }
            } else {
                ASYNCSYS_OnEndAsyncLoad(mUserHandle.Peek(), -1, keAsyncSysEndState_Error,
                                        mFilename[mFilenameIndex.Peek()], 0, 0);
            }
            mBusy = 0;
            if (mUserHandle.Head != mUserHandle.Tail) {
                if (++mUserHandle.Tail >= mUserHandle.ArraySize) {
                    mUserHandle.Tail = 0;
                }
            }
            if (mFilenameIndex.Head != mFilenameIndex.Tail) {
                if (++mFilenameIndex.Tail >= mFilenameIndex.ArraySize) {
                    mFilenameIndex.Tail = 0;
                }
            }
            if (mMemType.Head != mMemType.Tail) {
                if (++mMemType.Tail >= mMemType.ArraySize) {
                    mMemType.Tail = 0;
                }
            }
            if (mMainMemFlags.Head != mMainMemFlags.Tail) {
                if (++mMainMemFlags.Tail >= mMainMemFlags.ArraySize) {
                    mMainMemFlags.Tail = 0;
                }
            }
            ASYNCSYS_StartLoad();
            break;
        }
        case kASYNCFILE_Invalid:
        default:
            DoCancel(false);
            break;
        }
        break;
    case keSoundMemLocation_Main:
        switch (ASYNCFILE_getstatus(mHandle)) {
        case kASYNCFILE_Pending:
            break;
        case kASYNCFILE_Done: {
            void* buf = 0;
            int size = 0;
            ASYNCFILE_release(mHandle, (int*)(&buf), &size);
            if (size > 0) {
                SNDbankadd(&mHandle, buf);
                ASYNCSYS_OnEndAsyncLoad(mUserHandle.Peek(), mHandle, keAsyncSysEndState_Complete,
                                        mFilename[mFilenameIndex.Peek()], buf, size);
            } else {
                ASYNCSYS_OnEndAsyncLoad(mUserHandle.Peek(), -1, keAsyncSysEndState_Error,
                                        mFilename[mFilenameIndex.Peek()], buf, 0);
            }
            mBusy = 0;
            if (mUserHandle.Head != mUserHandle.Tail) {
                if (++mUserHandle.Tail >= mUserHandle.ArraySize) {
                    mUserHandle.Tail = 0;
                }
            }
            if (mFilenameIndex.Head != mFilenameIndex.Tail) {
                if (++mFilenameIndex.Tail >= mFilenameIndex.ArraySize) {
                    mFilenameIndex.Tail = 0;
                }
            }
            if (mMemType.Head != mMemType.Tail) {
                if (++mMemType.Tail >= mMemType.ArraySize) {
                    mMemType.Tail = 0;
                }
            }
            if (mMainMemFlags.Head != mMainMemFlags.Tail) {
                if (++mMainMemFlags.Tail >= mMainMemFlags.ArraySize) {
                    mMainMemFlags.Tail = 0;
                }
            }
            ASYNCSYS_StartLoad();
            break;
        }
        case kASYNCFILE_Invalid:
        default:
            DoCancel(false);
            break;
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("sound/asyncsys", cAsyncSys_ASYNCSYS_OnCurAsyncMainMemAlloc);
#ifdef SKIP_ASM
/**
 * Asks the owner for main memory for the load in progress: virtual slot 3 (cBankManager_ASYNCSYS_OnAsyncMainMemAlloc)
 * with the front user handle (+0x18C), @p size and the front allocation flags (+0x1BC).
 *
 * Declared void, but the owner's result (the memory) stays in the return register. Nothing in the program calls it.
 *
 * @param size  the number of bytes wanted
 */
void cAsyncSys::ASYNCSYS_OnCurAsyncMainMemAlloc(int size)
{
    ASYNCSYS_OnAsyncMainMemAlloc(mUserHandle.Peek(), size, mMainMemFlags.Peek());
}
#endif
