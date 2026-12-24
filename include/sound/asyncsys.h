#ifndef SOUND_ASYNCSYS_H
#define SOUND_ASYNCSYS_H
#pragma interface

// cAsyncSys: the asynchronous sound-bank loader. It queues bank loads (user handle = bank number, file-name slot,
// memory location, main-memory flags) in four 6-entry FIFOs and runs them one at a time through ASYNCFILE_*; when a
// load starts, needs memory, or ends it calls its own virtuals ASYNCSYS_OnBeginAsyncLoad / OnAsyncMainMemAlloc /
// OnAsyncMainMemSize / OnEndAsyncLoad, which cBankManager overrides (cBankManager is the only cAsyncSys: its primary
// base at offset 0, sound/bankmanager.h). EA source d:/ssx/code/source/sound/asyncsys.cpp (the July 2003 preview's
// assert strings "mpBuffer == NULL", "AsyncSysBuffer", "Size < mBufferSize", "mMemType.Peek() == ..."); retail
// methods: cAsyncSys_cAsyncSys / _$_9cAsyncSys / cAsyncSys_DoCancel (0x289DF0..0x28A1E8, in the splat unit
// sound/asyncsys), ASYNCSYS_Init .. ASYNCSYS_OnCurAsyncMainMemAlloc (sound/asyncsys) and the out-of-line inlines
// ASYNCSYS_Busy / GetCurrOperationUserHandle / CancelCurrent / CancelAll (bx/seg_1BA100).
//
// Size 0x1D8 [O] (On Tour class cAsyncSys, same offsets): data 0x1D4, then the vptr. cAsyncSys declares virtuals and
// has no base, so g++ 2.95 puts its vptr after its data (0x1D4) [R] (ctor stores cAsyncSys_vtbl 0x483B10: slot 1 the
// dtor, slots 2..5 __pure_virtual). gpAsyncSys (retail 0x4A3610) is the current cAsyncSys [O] (On Tour static
// gpAsyncSys, next to gpBankManager in both builds); [R] the ctor stores this, the dtor clears it.
//
// cCircBuffer is defined here because cAsyncSys embeds four of them; it used to live in sound/ssxaudio.h (cSSXAudio's
// mPlayHistory), which must include this header instead of defining it again.
//
// A real C++ class (`#pragma interface`: no unit emits its vtable; the equate after the class binds g++'s name to the
// retail table). cBankManager (sound/bankmanager.h) is still a flat layout that repeats these fields. Evidence tags:
//   [R] retail constructor cAsyncSys_cAsyncSys (four operator new[](0x18, "CircFIFOBuff") buffers) and destructor;
//   [P] the July 2003 preview's out-of-line inlines (ASYNCSYS_Busy, ASYNCSYS_GetCurrOperationUserHandle), carried to
//       retail by tools/layout_xlate.py (every observed offset unchanged);
//   [O] SSX On Tour's DWARF (class cAsyncSys 0x1D8; class cCircBuffer 0x10);
//   [U] how the retail methods use the field.

#include "layout.h"
#include "vtable.h"
#include "bx/memory.h"

// Where a sound bank's data lives (cAsyncSys::mMemType's entries, cBankInstance::mAllocLocation). [O] On Tour's enum
// eSoundMemLocation, names and values (ASYNCSYS_QueueLoad's memType; the preview asserts "mMemType.Peek() ==
// keSoundMemLocation_Dynamic"). [U] ASYNCSYS_StartLoad loads 0 and 2 into the shared buffer and asks the owner for
// main memory for 1; cBankInstance_SyncLoad loads 2 with sound-memory flags 0x100, 1 into the instance's main memory.
enum eSoundMemLocation {
    keSoundMemLocation_Dynamic = 0, keSoundMemLocation_Main = 1, keSoundMemLocation_Sound = 2
};

// How an asynchronous bank load ended (OnEndAsyncLoad's endState). [O] On Tour's enum eAsyncSysEndState, names and
// values. [U] ASYNCSYS_Update reports 0 for a loaded bank and 2 (with handle -1) for an empty file.
enum eAsyncSysEndState {
    keAsyncSysEndState_Complete = 0, keAsyncSysEndState_Cancelled = 1, keAsyncSysEndState_Error = 2
};

// "CircFIFOBuff", by its symbol: g++ would emit a literal in a header's function into every unit.
extern char str_CircFIFOBuff[];

// cCircBuffer (On Tour class, 0x10): a FIFO of ints.
struct cCircBuffer {
    int ArraySize; // 0x0 [O]; [R] cAsyncSys ctor stores 6 into each queue's, cSSXAudio ctor 200 into mPlayHistory's
    int* Array;    // 0x4 [O]; [R] operator new(ArraySize * 4, "CircFIFOBuff")
    int Head;      // 0x8 [O]; [U] the push index (QueueLoad writes Array[Head]); cAsyncSys ctor 0
    int Tail;      // 0xC [O]; [U] the pop / peek index (DoCancel, GetCurrOperationUserHandle read Array[Tail]); ctor 0

    cCircBuffer(int size) : ArraySize(size), Head(0), Tail(0)
    {
        Array = (int*)operator_new(size * sizeof(int), str_CircFIFOBuff, 0, 0);
    }
    ~cCircBuffer()
    {
        if (Array != 0) {
            cMemMan_free(Array);
        }
    }

    int Empty() { return Head == Tail; }
    int Full() { return (Head + 1) % ArraySize == Tail; }
    int Used() { return (Head - Tail + ArraySize) % ArraySize; }

    // A full buffer drops what is pushed; an empty one gives -1.
    void Push(int value)
    {
        if (Full()) {
            return;
        }
        Array[Head] = value;
        if (++Head >= ArraySize) {
            Head = 0;
        }
    }
    int Pop()
    {
        if (Empty()) {
            return -1;
        }
        int value = Array[Tail];
        if (++Tail >= ArraySize) {
            Tail = 0;
        }
        return value;
    }
    int Peek()
    {
        if (Empty()) {
            return -1;
        }
        return Array[Tail];
    }
    // The entry `index` places behind the oldest.
    int Peek(int index)
    {
        if (Empty() || index >= Used()) {
            return -1;
        }
        return Array[(Tail + index) % ArraySize];
    }
};

struct cAsyncSys {
    int mHandle;                // 0x000 [O]; [U] the ASYNCFILE handle of the load in progress: StartLoad stores
                                //       ASYNCFILE_loadat / ASYNCFILE_load's result, DoCancel passes it to
                                //       ASYNCFILE_cancel / ASYNCFILE_release, ASYNCSYS_Update polls it
    int mBusy;                  // 0x004 [O]; [P] ASYNCSYS_Busy (preview lw 0x4, seen); [R] ctor 0; [U] DoCancel clears,
                                //       StartLoad sets
    int mFileIndex;             // 0x008 [O]; [R] ctor 0; [U] QueueLoad strcpy()s the name into mFilename[mFileIndex]
                                //       and advances it (mod 6)
    char mFilename[6][64];      // 0x00C [O] (DWARF prints char[64][6]); [U] QueueLoad (sll 6 + 0xC), DoCancel passes
                                //       mFilename[slot] to OnEndAsyncLoad
    cCircBuffer mUserHandle;    // 0x18C [O]; [R] ctor ArraySize 6, Array "CircFIFOBuff"; [P] GetCurrOperationUserHandle
                                //       (0x190 / 0x194 / 0x198, seen)
    cCircBuffer mFilenameIndex; // 0x19C [O]; [R] ctor (6, "CircFIFOBuff")
    cCircBuffer mMemType;       // 0x1AC [O] eSoundMemLocation queue; [R] ctor (6, "CircFIFOBuff"); preview assert
                                //       "mMemType.Peek() == keSoundMemLocation_Dynamic"
    cCircBuffer mMainMemFlags;  // 0x1BC [O]; [R] ctor (6, "CircFIFOBuff")
    char* mpBuffer;             // 0x1CC [O]; [R] ctor 0; [U] ASYNCSYS_Init allocates it (operator new(size,
                                //       "AsyncSysBuffer")), DeInit frees it
    int mBufferSize;            // 0x1D0 [O]; [R] ctor 0; [U] ASYNCSYS_Init stores the size, DeInit clears it
    // 0x1D4: g++ 2.95's vptr ([R] cAsyncSys_vtbl in the ctor / dtor; cBankManager_vtbl (0x483AD8) in the
    //        cBankManager); DoCancel / ASYNCSYS_Update call slots 2..5 through it

    cAsyncSys() __asm__("cAsyncSys_cAsyncSys");

    // The virtuals in cAsyncSys_vtbl's slot order: slot 1 the dtor, slots 2..5 the load hooks (pure here; [R]
    // cBankManager_vtbl's overrides cBankManager_ASYNCSYS_On*; [O] On Tour's names).
    virtual ~cAsyncSys();                                                                 // 1 (_$_9cAsyncSys)
    virtual void ASYNCSYS_OnBeginAsyncLoad(int userHandle) = 0;                           // 2
    virtual void* ASYNCSYS_OnAsyncMainMemAlloc(int userHandle, int size, int memFlags) = 0; // 3: the memory
    virtual int ASYNCSYS_OnAsyncMainMemSize(int userHandle) = 0;                          // 4: its size
    virtual void ASYNCSYS_OnEndAsyncLoad(int userHandle, int soundHandle, eAsyncSysEndState endState, char* pFilename,
                                         void* pBuffer, int dataSize) = 0;               // 5

    // Methods bound to their retail symbols by asm labels.
    int ASYNCSYS_Busy() __asm__("cAsyncSys_ASYNCSYS_Busy");
    int ASYNCSYS_GetCurrOperationUserHandle() __asm__("cAsyncSys_ASYNCSYS_GetCurrOperationUserHandle");
    void ASYNCSYS_CancelCurrent() __asm__("cAsyncSys_ASYNCSYS_CancelCurrent");
    void ASYNCSYS_CancelAll() __asm__("cAsyncSys_ASYNCSYS_CancelAll");
    void ASYNCSYS_Init(int x, int flags) __asm__("cAsyncSys_ASYNCSYS_Init__FP9cAsyncSysUi");
    void ASYNCSYS_DeInit() __asm__("cAsyncSys_ASYNCSYS_DeInit");
    void ASYNCSYS_StartLoad() __asm__("cAsyncSys_ASYNCSYS_StartLoad");
    void ASYNCSYS_QueueLoad(int bankId, const char* name, int memType, int memFlags)
        __asm__("cAsyncSys_ASYNCSYS_QueueLoad");
    void ASYNCSYS_Cancel(int id) __asm__("cAsyncSys_ASYNCSYS_Cancel");
    void ASYNCSYS_Update() __asm__("cAsyncSys_ASYNCSYS_Update");
    void ASYNCSYS_OnCurAsyncMainMemAlloc(int size) __asm__("cAsyncSys_ASYNCSYS_OnCurAsyncMainMemAlloc");
    void DoCancel(bool flush) __asm__("cAsyncSys_DoCancel");
};

CHECK_OFFSET(cCircBuffer, ArraySize, 0x0);
CHECK_OFFSET(cCircBuffer, Array, 0x4);
CHECK_OFFSET(cCircBuffer, Head, 0x8);
CHECK_OFFSET(cCircBuffer, Tail, 0xC);
CHECK_SIZE(cCircBuffer, 0x10);

CHECK_OFFSET(cAsyncSys, mHandle, 0x000);
CHECK_OFFSET(cAsyncSys, mBusy, 0x004);
CHECK_OFFSET(cAsyncSys, mFileIndex, 0x008);
CHECK_OFFSET(cAsyncSys, mFilename, 0x00C);
CHECK_OFFSET(cAsyncSys, mUserHandle, 0x18C);
CHECK_OFFSET(cAsyncSys, mFilenameIndex, 0x19C);
CHECK_OFFSET(cAsyncSys, mMemType, 0x1AC);
CHECK_OFFSET(cAsyncSys, mMainMemFlags, 0x1BC);
CHECK_OFFSET(cAsyncSys, mpBuffer, 0x1CC);
CHECK_OFFSET(cAsyncSys, mBufferSize, 0x1D0);
CHECK_SIZE(cAsyncSys, 0x1D8);

RETAIL_VTABLE_ALIAS("_vt$9cAsyncSys", "cAsyncSys_vtbl")

extern char cAsyncSys_vtbl[];
extern void* gpAsyncSys;

inline int cAsyncSys::ASYNCSYS_Busy() { return mBusy; }
inline int cAsyncSys::ASYNCSYS_GetCurrOperationUserHandle() { return mBusy ? mUserHandle.Peek() : -1; }
inline void cAsyncSys::ASYNCSYS_CancelCurrent() { DoCancel(false); }
inline void cAsyncSys::ASYNCSYS_CancelAll() { DoCancel(true); }

#endif /* SOUND_ASYNCSYS_H */
