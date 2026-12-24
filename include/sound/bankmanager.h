#ifndef SOUND_BANKMANAGER_H
#define SOUND_BANKMANAGER_H
#pragma interface

// cBankManager and cBankInstance: the sound-bank table. cBankManager owns mMaxBanks cBankInstance slots (one per
// loaded .bnk file), loads them synchronously (BANK_SyncLoad) or through its cAsyncSys base (BANK_AsyncLoad, then the
// ASYNCSYS_On* overrides forward each step to the slot), and is the shared play-option / monitor object of the whole
// sound system through its cBankMonitor base. EA source d:/ssx/code/source/sound/bankmanager.cpp (the July 2003
// preview's assert strings "!gpBankManager->ASYNCSYS_Busy()", "mBankStatus != LOADING", "mSoundMemHandle >= 0",
// "mpNext == NULL && mpPrev == NULL", ... and the tags "StaticSoundMem", "DynamicSoundMem").
//
//   cBankManager : cAsyncSys (0x0), cBankMonitor (0x1D8), virtual cSoundSys
// Retail methods: cBankManager_cBankManager (0x28B9B8) .. cBankManager_ASYNCSYS_OnEndAsyncLoad (0x28BF38) in the
// splat unit sound/bankmanager, and the out-of-line inlines BANK_Status / BANK_Used / BANK_Loading / BANK_InUse /
// BANK_Handle (bx/seg_1BA100). cBankInstance's methods: cBankInstance::cBankInstance .. cBankInstance_Unload
// (0x28B248..0x28B588, splat unit sound/bankmanager) and cBankInstance_AllocMem .. cBankInstance_OnEndAsyncLoad
// (0x28B588..0x28B9B8, sound/bankmanager). gpBankManager (0x004A3614) is the one cBankManager [O] (On Tour static
// gpBankManager); [R] its ctor stores this, its dtor clears it.
//
// Non-virtual part 0xAD0 [R]: the ctor's in-charge branch puts the cSoundSys virtual base at this + 0xAD0 (sw
// this + 0xAD0 into 0x1D8, the cBankMonitor's virtual-base pointer, which cBankManager shares) and the
// "BankInstances" array (operator new[](count x 0x60)) at 0xACC; in cSSXAudio the object is at 0x6C98 and the next
// virtual base (cStreamSys) at 0x7768 = 0x6C98 + 0xAD0 (sound/ssxaudio.h). A complete cBankManager is 0xAD8. On Tour's
// 0xAD4 is the complete object too; its members sit 4 bytes earlier (mMaxBanks 0xAC4: its cBankMonitor's two bools are
// bytes). The preview had mBank at 0xAC0 (+0xC in retail; tools/layout_xlate.py).
// Vtables [R]: cBankManager_vtbl (0x483AD8) in the cAsyncSys vptr slot (0x1D4; slot 1 dtor, slots 2..5 the
// ASYNCSYS_On* overrides), cBankMonitor_vtbl (0x483B48) at 0xAB0 (the cBankMonitor's vptr), and cBankManager_cSoundSys_vtbl (the
// cSoundSys-in-cBankManager table, stored at cSoundSys + 0x4).
//
// A real C++ class (`#pragma interface`: no unit emits its vtables; the equates after the class bind g++'s names to
// the retail tables): cAsyncSys and cBankMonitor are its real bases, and cSoundSys, cBankMonitor's virtual base, is
// shared. g++ 2.95 builds cSoundSys only when the constructor is in charge (a complete cBankManager), and both
// cBankSys and cStreamSys (sound/banksys.h, sound/streamsys.h) have the class as a virtual base. Evidence tags:
//   [R] retail constructors cBankManager_cBankManager / cBankInstance::cBankInstance, destructors, allocation tags;
//   [P] the July 2003 preview's out-of-line inlines BANK_Status / Used / Loading / Handle (preview mBank 0xAC0) and
//       ASYNCSYS_Busy / GetCurrOperationUserHandle, carried to retail by tools/layout_xlate.py;
//   [O] SSX On Tour's DWARF (class cBankManager 0xAD4: mMaxBanks, mBank; class cBankInstance 0x60, same offsets);
//   [U] how the retail methods use the field.

#include "layout.h"
#include "vtable.h"
#include "sound/asyncsys.h"
#include "sound/bankmonitor.h"
#include "bx/memory.h"

// cBankInstance::mBankStatus: [O] On Tour's enum eBankStatus, names and values (the preview asserts "mBankStatus !=
// LOADING"). [U] SyncLoad / OnEndAsyncLoad set 1 for a loaded bank, OnBeginAsyncLoad 2 while it loads, Unload 0;
// IsBankLoaded tests 1.
enum eBankStatus { EMPTY = 0, USED = 1, LOADING = 2 };

// cBankInstance (0x60 [R] operator new[](count x 0x60, "BankInstances"); [O] same size and offsets): one bank slot.
// Its On Tour enums are kept as ints: eBankStatus (above), eSoundMemLocation (sound/asyncsys.h).

struct cBankInstance {
    int mBankStatus;            // 0x00 [O] eBankStatus; [R] ctor 0; [P] BANK_Status / BANK_Used (== 1) / BANK_Loading
                                //       (== 2) / BANK_Handle; [U] SyncLoad / OnEndAsyncLoad set 1 or 0,
                                //       OnBeginAsyncLoad 2, Unload / UnAttach 0, Attach 1, IsBankLoaded tests 1
    int mBankHandle;            // 0x04 [O]; [R] ctor -1; [P] BANK_Handle returns it when used; [U]
                                //       SNDbankadd(&mBankHandle) in SyncLoad / Attach, OnEndAsyncLoad stores it, Unload
                                //       / UnAttach SNDbankremove it and set -1
    // mBankHandle when no bank is added (name ours). [R] ctor -1; [U] Unload / UnAttach reset it and remove the bank
    // only when it differs.
    enum { kNoBankHandle = -1 };
    int mAllocLocation;         // 0x08 [O] eSoundMemLocation; [R] ctor 0; [U] AllocMem 1 or 2, DeallocMem 0 (frees
                                //       sound memory when 2), SyncLoad switches on it, BANK_AsyncLoad passes it to
                                //       ASYNCSYS_QueueLoad, ShareBank copies it
    int mSoundMemHandle;        // 0x0C [O]; [R] ctor -1; [U] AllocMem stores the sound-memory id, DeallocMem frees it
                                //       (-1), SyncLoad / OnBeginAsyncLoad pass it to the sound manager, ShareBank
                                //       copies it, UnshareBank -1
    char* mpMainMemData;        // 0x10 [O]; [R] ctor 0; [U] AllocMem MEM_alloc("StaticSoundMem"), OnAsyncMainMemAlloc
                                //       MEM_alloc("DynamicSoundMem"), Attach stores the image, SyncLoad loads into it,
                                //       DeallocMem / Unload free it
    int mMainMemDataSize;       // 0x14 [O]; [R] ctor 0; [U] AllocMem, Attach, SyncLoad, OnAsyncMainMemAlloc store it,
                                //       OnAsyncMainMemSize returns it
    cBankInstance* mpNext;      // 0x18 [O]; [R] ctor 0; [U] ShareBank / UnshareBank link the ring of banks sharing one
                                //       memory block, SharedUnload walks it
    cBankInstance* mpPrev;      // 0x1C [O]; [R] ctor 0; [U] ShareBank / UnshareBank
    char mBankFilename[64];     // 0x20 [O]; [R] ctor clears byte 0; [U] SyncLoad / OnEndAsyncLoad strcpy() the file
                                //       name, IsBankLoaded compares it

    int GetStatus() { return mBankStatus; }
    int Handle() { return mBankHandle; }

    // Methods bound to their retail symbols by asm labels.
    void SharedUnload() __asm__("cBankInstance_SharedUnload");
    void* AllocMem(int size, int extra, int tag) __asm__("cBankInstance_AllocMem");
    void DeallocMem() __asm__("cBankInstance_DeallocMem");
    void ShareBank(cBankInstance* src) __asm__("cBankInstance_ShareBank");
    void UnshareBank() __asm__("cBankInstance_UnshareBank");
    int IsBankLoaded(void* name) __asm__("cBankInstance_IsBankLoaded");
    int OnAsyncMainMemSize() __asm__("cBankInstance_OnAsyncMainMemSize__FPv");
    void SyncLoad(char* file, int align) __asm__("cBankInstance_SyncLoad");
    void Unload() __asm__("cBankInstance_Unload");
    void UnAttach() __asm__("cBankInstance_UnAttach");
    void OnBeginAsyncLoad() __asm__("cBankInstance_OnBeginAsyncLoad");
    void* OnAsyncMainMemAlloc(int size, int flags) __asm__("cBankInstance_OnAsyncMainMemAlloc");
    void Attach(void* mainMemData, int mainMemSize) __asm__("cBankInstance_Attach");
    void OnEndAsyncLoad(int id, eAsyncSysEndState flag, char* name, void* pBuffer, int dataSize)
        __asm__("cBankInstance_OnEndAsyncLoad");

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    cBankInstance();
    ~cBankInstance();
    static void operator delete(void* p) { operator_delete((int*)p); }
    static void operator delete[](void* p) { cMemMan_free(p); }
};

struct cBankManager : cAsyncSys, cBankMonitor {
    // 0x000 .. 0x1D7: cAsyncSys (sound/asyncsys.h; its vptr at 0x1D4 holds [R] cBankManager_vtbl, cAsyncSys_vtbl while
    //        the base is built)
    // 0x1D8 .. 0xAC7: cBankMonitor (sound/bankmonitor.h; its virtual-base pointer at 0x1D8 is this + 0xAD0 in a
    //        complete cBankManager, its vptr at 0xAB0 holds cBankMonitor_vtbl); [U] the cBankMonitor part
    //        (gpBankManager + 0x1D8) is how every sound class reaches the play options and monitors
    // --- cBankManager
    int mMaxBanks;              // 0xAC8 [O]; [R] ctor stores its count argument
    cBankInstance* mBank;       // 0xACC [O]; [R] operator new[](count x 0x60, "BankInstances") with
                                //       cBankInstance::cBankInstance; the dtor destroys the array (count from its new[]
                                //       cookie, cBankInstance::~cBankInstance) and frees it; [P] BANK_Status / Used /
                                //       Loading / Handle (preview 0xAC0, seen); [U] every BANK_* / ASYNCSYS_On* method
                                //       indexes it by bank number

    // The retail label on the PS2 build only (a class with virtual bases: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cBankManager(int count, int audioMode) __asm__("cBankManager_cBankManager");
#else
    cBankManager(int count, int audioMode);
#endif /* RETAIL_VTABLES */
    ~cBankManager();     // overrides ~cAsyncSys (cBankManager_vtbl slot 1) and ~cSoundSys (cBankManager_cSoundSys_vtbl)

    // Methods bound to their retail symbols by asm labels.
    int BANK_Status(int bankId) __asm__("cBankManager_BANK_Status");
    bool BANK_Used(int bankId) __asm__("cBankManager_BANK_Used");
    bool BANK_Loading(int bankId) __asm__("cBankManager_BANK_Loading");
    int BANK_InUse(int bankId) __asm__("cBankManager_BANK_InUse");
    int BANK_Handle(int bankId) __asm__("cBankManager_BANK_Handle");
    void BANK_SyncLoad(int i, void* id, int mainMemFlag) __asm__("cBankManager_BANK_SyncLoad");
    void BANK_UnLoad(int i) __asm__("cBankManager_BANK_UnLoad");
    void BANK_AsyncLoad(int i, void* id, int mainMemFlag) __asm__("cBankManager_BANK_AsyncLoad");
    void BANK_AllocMem(int i, int mainMemSize, int soundMemSize, int memFlags) __asm__("cBankManager_BANK_AllocMem");
    void BANK_DeallocMem(int i) __asm__("cBankManager_BANK_DeallocMem");
    void BANK_ShareBank(int i, int j) __asm__("cBankManager_BANK_ShareBank");
    void BANK_UnshareBank(int i) __asm__("cBankManager_BANK_UnshareBank");
    void BANK_Attach(int i, void* mainMemData, int mainMemSize) __asm__("cBankManager_BANK_Attach");
    void BANK_UnAttach(int i) __asm__("cBankManager_BANK_UnAttach");
    // cAsyncSys's load hooks (cBankManager_vtbl slots 2..5).
    void ASYNCSYS_OnBeginAsyncLoad(int i) __asm__("cBankManager_ASYNCSYS_OnBeginAsyncLoad");
    void* ASYNCSYS_OnAsyncMainMemAlloc(int i, int size, int memflags)
        __asm__("cBankManager_ASYNCSYS_OnAsyncMainMemAlloc");
    int ASYNCSYS_OnAsyncMainMemSize(int i) __asm__("cBankManager_ASYNCSYS_OnAsyncMainMemSize");
    void ASYNCSYS_OnEndAsyncLoad(int i, int soundHandle, eAsyncSysEndState endState, char* pFilename, void* pBuffer,
                                 int dataSize)
        __asm__("cBankManager_ASYNCSYS_OnEndAsyncLoad");
};

CHECK_OFFSET(cBankInstance, mBankStatus, 0x00);
CHECK_OFFSET(cBankInstance, mBankHandle, 0x04);
CHECK_OFFSET(cBankInstance, mAllocLocation, 0x08);
CHECK_OFFSET(cBankInstance, mSoundMemHandle, 0x0C);
CHECK_OFFSET(cBankInstance, mpMainMemData, 0x10);
CHECK_OFFSET(cBankInstance, mMainMemDataSize, 0x14);
CHECK_OFFSET(cBankInstance, mpNext, 0x18);
CHECK_OFFSET(cBankInstance, mpPrev, 0x1C);
CHECK_OFFSET(cBankInstance, mBankFilename, 0x20);
CHECK_SIZE(cBankInstance, 0x60);

CHECK_OFFSET(cBankManager, mMaxBanks, 0xAC8);
CHECK_OFFSET(cBankManager, mBank, 0xACC);
CHECK_SIZE(cBankManager, 0xAD0 + sizeof(cSoundSys));
// cBankManager's own vptr (the last word of its cAsyncSys base), for the hand-written ctors and dtors.
#define BANKMANAGER_VPTR 0x1D4
// The vptr of a cBankManager's cBankMonitor base (at 0x1D8), for hand vtable calls through a cBankManager*.
#define BANKMANAGER_MONITOR_VPTR (0x1D8 + BANKMONITOR_VPTR)
RETAIL_VTABLE_ALIAS("_vt$12cBankManager", "cBankManager_vtbl")
// the cSoundSys-in-cBankManager vtable
RETAIL_VTABLE_ALIAS("_vt$12cBankManager$9cSoundSys", "cBankManager_cSoundSys_vtbl")
// The cBankMonitor-in-cBankManager vtable: retail stores cBankMonitor's own table (cBankMonitor_vtbl) there, so g++'s
// separate name is bound to it.
RETAIL_VTABLE_ALIAS("_vt$12cBankManager$12cBankMonitor", "cBankMonitor_vtbl")

// The one bank manager (the cBankManager base of the one cSSXAudio): its constructor stores itself here, its
// destructor clears it. [O] On Tour static gpBankManager.
extern cBankManager* gpBankManager;

inline int cBankManager::BANK_Status(int bankId) { return mBank[bankId].GetStatus(); }
inline bool cBankManager::BANK_Used(int bankId) { return mBank[bankId].GetStatus() == USED; }
inline bool cBankManager::BANK_Loading(int bankId) { return mBank[bankId].GetStatus() == LOADING; }


// Whether the audio library still plays from the bank.
inline int cBankManager::BANK_InUse(int bankId)
{
    int inUse = 0;
    SNDSYS_entercritical();
    if (BANK_Used(bankId)) {
        inUse = SNDbankinuse(BANK_Handle(bankId)) == true;
    }
    SNDSYS_leavecritical();
    return inUse;
}

inline int cBankManager::BANK_Handle(int bankId)
{
    if (BANK_Used(bankId)) {
        return mBank[bankId].Handle();
    }
    return cBankInstance::kNoBankHandle;
}

#endif /* SOUND_BANKMANAGER_H */
