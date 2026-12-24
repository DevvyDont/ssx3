#include "vtable.h"
#include "common.h"
#include "sound/bankmanager.h"
#include "sound/soundsys.h"
#include "sound/ps2soundman.h"
#include "sound/asyncsys.h"
#include "sound/ssxaudio.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "ealib/snd.h"
#include "fe/ovstate.h"
#include "sound/bankmonitor.h"
#include "sound/songinstance.h"
#include "be/beintnewrace.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "ui/uiengine.h"
#include "be/beintplayer.h"
#include "be/beintoption.h"
#include "libc.h"

#ifdef SKIP_ASM
extern "C" int SNDbankadd(int* out, void* bank);
#endif

//100%
INCLUDE_ASM("sound/bankmanager", __13cBankInstance);
#ifdef SKIP_ASM
/**
 * Constructs an empty sound-bank instance.
 *
 * On Tour's cBankInstance layout (same offsets): mBankStatus (+0x0) 0 (EMPTY), mBankHandle (+0x4) -1, mAllocLocation
 * (+0x8) 0 (dynamic), mSoundMemHandle (+0xC) -1, mpMainMemData (+0x10) and mMainMemDataSize (+0x14) 0, no share links
 * mpNext / mpPrev (+0x18 / +0x1C) and an empty mBankFilename (+0x20). cBankManager_cBankManager builds its bank table
 * ("BankInstances") with it.
 */
cBankInstance::cBankInstance()
{
    mBankStatus = 0;
    mBankHandle = -1;
    mAllocLocation = 0;
    mSoundMemHandle = -1;
    mpMainMemData = 0;
    mMainMemDataSize = 0;
    mpNext = 0;
    mpPrev = 0;
    mBankFilename[0] = 0;
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", _$_13cBankInstance);
#ifdef SKIP_ASM
extern "C" void cBankInstance_Unload(cBankInstance* self);

/**
 * Destroys a sound-bank instance: unloads it (cBankInstance_Unload), then runs cBankInstance_UnshareBank and cBankInstance_DeallocMem, and frees it
 * with operator_delete when bit 0 of g++'s delete flag is set.
 *
 * _$_12cBankManager destroys its bank table with it.
 */
cBankInstance::~cBankInstance()
{
    Unload();
    UnshareBank();
    DeallocMem();
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it
 * (cBankManager::~cBankManager).
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cBankInstance__cBankInstance(cBankInstance* self, int flags) __asm__("_$_13cBankInstance");
extern "C" void cBankInstance__cBankInstance(cBankInstance* self, int flags)
{
    self->cBankInstance::~cBankInstance();
    if (flags & 1) {
        cBankInstance::operator delete(self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("sound/bankmanager", cBankInstance_SharedUnload);
#ifdef SKIP_ASM
/**
 * Unloads every other instance sharing this bank: walks the share ring through +0x18 (On Tour mpNext) back to this
 * instance and runs cBankInstance_Unload on each.
 *
 * Does nothing when the instance is not shared (+0x18 null).
 */
void cBankInstance::SharedUnload()
{
    if (mpNext != 0) {
        for (cBankInstance* node = mpNext; node != this; node = node->mpNext) {
            node->Unload();
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", cBankInstance_SyncLoad);
#ifdef SKIP_ASM
extern "C" void* FILE_loadsizez(const char* name, int* size, int align);
extern "C" int FILE_loadatz(const char* name, void* data, int size);

/**
 * Loads a sound-bank file synchronously into this bank instance and registers it with the sound library.
 *
 * First unloads the instance (cBankInstance_Unload) and the instances sharing it (cBankInstance_SharedUnload). By +0x8 (On Tour
 * mAllocLocation, an eSoundMemLocation): keSoundMemLocation_Dynamic loads the whole file with FILE_loadsizez using
 * @p align as its flags, keSoundMemLocation_Sound the same with flags 0x100, keSoundMemLocation_Main loads into the
 * instance's main memory (+0x10 mpMainMemData, +0x14 mMainMemDataSize bytes) with FILE_loadatz; a missing file returns
 * at once. For sound memory, virtual slot 6 of the
 * sound system reached through gpBankManager + 0x1D8 gets +0xC (mSoundMemHandle) first.
 *
 * SNDbankadd adds the bank and writes its handle to +0x4 (mBankHandle). Result kSNDBANKADD_Uploaded (7) keeps only the
 * header (SNDbankheadersize sizes it, SNDbankheadercopy copies it): into mpMainMemData for sound memory, otherwise into
 * a new MEM_alloc block tagged with the file name, which becomes mpMainMemData / mMainMemDataSize while the loaded file
 * is freed (MEM_free). kSNDBANKADD_Resident (8) keeps the loaded data (recorded as mpMainMemData and its size for a
 * dynamic bank). Both set +0x0 (mBankStatus) to USED; any other result frees the loaded data (unless it is the
 * instance's main memory) and sets it to EMPTY. Finally calls slot 7 of the same sound-system object and copies @p file
 * into +0x20 (mBankFilename). cBankManager_BANK_SyncLoad calls it.
 *
 * @param file  the bank file name
 * @param align  allocation flags for FILE_loadsizez when the bank is dynamic (On Tour mainMemFlag); despite the name,
 *               not an alignment
 */
void cBankInstance::SyncLoad(char* file, int align)
{
    void* data = 0;
    Unload();
    SharedUnload();
    int size = 0;
    switch (mAllocLocation) {
    case keSoundMemLocation_Dynamic:
        data = FILE_loadsizez(file, &size, align);
        if (data == 0) {
            return;
        }
        break;
    case keSoundMemLocation_Sound:
        data = FILE_loadsizez(file, &size, 0x100);
        if (data == 0) {
            return;
        }
        break;
    case keSoundMemLocation_Main:
        if (FILE_loadatz(file, mpMainMemData, mMainMemDataSize) == 0) {
            return;
        }
        size = mMainMemDataSize;
        data = mpMainMemData;
        break;
    }
    if (mAllocLocation == keSoundMemLocation_Sound) {
        gpBankManager->pManager->SetSoundMemLoadLimits(mSoundMemHandle);
    }
    switch (SNDbankadd(&mBankHandle, data)) {
    case kSNDBANKADD_Uploaded: {
        int headerSize = SNDbankheadersize(mBankHandle);
        if (mAllocLocation == keSoundMemLocation_Sound) {
            SNDbankheadercopy(mpMainMemData, mBankHandle);
        } else {
            void* headerMem = MEM_alloc((void*)file, headerSize, 0);
            mpMainMemData = (char*)headerMem;
            SNDbankheadercopy(headerMem, mBankHandle);
            MEM_free(data);
            mMainMemDataSize = headerSize;
        }
        mBankStatus = USED;
        break;
    }
    case kSNDBANKADD_Resident:
        if (mAllocLocation == keSoundMemLocation_Dynamic) {
            mpMainMemData = (char*)data;
            mMainMemDataSize = size;
        }
        mBankStatus = USED;
        break;
    default:
        if (mAllocLocation != keSoundMemLocation_Main) {
            MEM_free(data);
        }
        mBankStatus = EMPTY;
        break;
    }
    gpBankManager->pManager->RestoreSoundMemLoadLimits();
    strcpy(mBankFilename, file);
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", cBankInstance_Unload);
#ifdef SKIP_ASM
/**
 * Unloads this sound-bank instance when it holds a bank.
 *
 * When +0x0 (On Tour mBankStatus) is USED: sets it to EMPTY, removes the bank from the sound library (SNDbankremove on
 * +0x4, mBankHandle, which becomes -1) and, for a dynamic bank (+0x8 mAllocLocation keSoundMemLocation_Dynamic),
 * frees +0x10 (mpMainMemData) with MEM_free and clears it and +0x14 (mMainMemDataSize).
 */
void cBankInstance::Unload()
{
    if (mBankStatus == USED) {
        mBankStatus = EMPTY;
        SNDbankremove(mBankHandle);
        mBankHandle = -1;
        if (mAllocLocation == keSoundMemLocation_Dynamic) {
            MEM_free(mpMainMemData);
            mpMainMemData = 0;
            mMainMemDataSize = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", cBankInstance_AllocMem);
#ifdef SKIP_ASM
extern char str_StaticSoundMem[];
#include "sound/soundsys.h"

/**
 * Allocates a sound bank's memory: optional sound (SPU) memory and a main-memory block ("StaticSoundMem").
 *
 * Sound memory comes from the bank manager's stream allocator; if that reports -3 the sound part is added to the main
 * block instead. mAllocLocation becomes keSoundMemLocation_Main, or keSoundMemLocation_Sound when sound memory was
 * obtained. Nothing happens when both sizes are 0. The unit declares it void*, but it returns no value.
 *
 * @param size  main-memory size in bytes (On Tour mainMemSize)
 * @param extra  sound-memory size in bytes (On Tour soundMemSize)
 * @param tag  memory flags for the main block (On Tour memflags)
 * @return no meaningful value
 */
// PORT: the unit declares this void* (a caller forwards its $v0), but no value is returned.
void* cBankInstance::AllocMem(int size, int extra, int tag)
{
    if (size != 0 || extra != 0) {
        mAllocLocation = keSoundMemLocation_Main;
        if (extra != 0) {
            int id = gpBankManager->pManager->AllocSoundMem(extra);
            if (id >= 0) {
                mSoundMemHandle = id;
                mAllocLocation = keSoundMemLocation_Sound;
            } else if (id == -3) {
                size += extra;
            }
        }
        mMainMemDataSize = size;
        mpMainMemData = (char*)MEM_alloc(str_StaticSoundMem, size, tag);
    }
#ifdef HOST
    return 0; // retail returns no value here ($v0 holds MEM_alloc's result on one path, a leftover on the others)
#endif /* HOST */
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", cBankInstance_DeallocMem);
#ifdef SKIP_ASM
/**
 * Unloads the bank and frees the memory it was given.
 *
 * Calls cBankInstance_Unload; then, when the allocation location at +0x8 is non-zero: for keSoundMemLocation_Sound it
 * frees the sound-memory handle at +0xC through cPS2SoundManager_DeallocSoundMem (the virtual of the shared cSoundSys's
 * pManager, reached from gpBankManager's cBankMonitor) and sets the handle to -1; it then MEM_frees the main-memory
 * data at +0x10 and zeroes the data pointer, the size at +0x14 and the location. Called by
 * cBankInstance::~cBankInstance and, by bank index, by cBankManager_BANK_DeallocMem.
 */
void cBankInstance::DeallocMem()
{
    Unload();
    int state = mAllocLocation;
    if (state != 0) {
        if (state == keSoundMemLocation_Sound) {
            gpBankManager->pManager->DeallocSoundMem(mSoundMemHandle);
            mSoundMemHandle = -1;
        }
        MEM_free(mpMainMemData);
        mpMainMemData = 0;
        mMainMemDataSize = 0;
        mAllocLocation = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", cBankInstance_ShareBank);
#ifdef SKIP_ASM
/**
 * Makes bank @p dst share the memory of bank @p src.
 *
 * Links @p dst into @p src's ring of sharing banks (mpNext / mpPrev): after @p src when @p src is already in a ring,
 * else @p src and @p dst become a two-bank ring. When @p src has an allocation (mAllocLocation non-zero), copies the
 * location, the main-memory data and size (mpMainMemData, mMainMemDataSize) and the sound-memory handle
 * (mSoundMemHandle) into @p dst. Called by cBankManager_BANK_ShareBank with two banks of the manager's array.
 *
 * @param src  the bank whose memory is shared
 */
void cBankInstance::ShareBank(cBankInstance* src)
{
    int flag;

    if (src->mpNext != 0) {
        mpNext = src;
        mpPrev = src->mpPrev;
        src->mpPrev = this;
        mpPrev->mpNext = this;
    } else {
        src->mpNext = this;
        src->mpPrev = this;
        mpNext = src;
        mpPrev = src;
    }
    flag = src->mAllocLocation;
    if (flag != 0) {
        mAllocLocation = flag;
        mpMainMemData = src->mpMainMemData;
        mMainMemDataSize = src->mMainMemDataSize;
        mSoundMemHandle = src->mSoundMemHandle;
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", cBankInstance_UnshareBank);
#ifdef SKIP_ASM
/**
 * Takes the bank out of the ring of banks sharing one block of memory.
 *
 * Does nothing when next is null. Otherwise it sets the sound-memory handle unkC to -1, zeroes the main-memory data
 * unk10, its size unk14 and the location unk8 (nothing is freed), and unlinks the bank: when next == prev (a two-bank
 * ring) the other bank's next and prev are cleared, otherwise the neighbours are joined. Its own next and prev are then
 * cleared. Called by cBankInstance::~cBankInstance and, by bank index, by cBankManager_BANK_UnshareBank.
 */
void cBankInstance::UnshareBank()
{
    if (mpNext != 0) {
        mSoundMemHandle = -1;
        mpMainMemData = 0;
        mMainMemDataSize = 0;
        mAllocLocation = 0;
        if (mpNext == mpPrev) {
            mpNext->mpNext = 0;
            mpNext->mpPrev = 0;
        } else {
            mpNext->mpPrev = mpPrev;
            mpPrev->mpNext = mpNext;
        }
        mpPrev = 0;
        mpNext = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", cBankInstance_Attach);
#ifdef SKIP_ASM
extern "C" void cBankInstance_UnAttach(cBankInstance*);
extern "C" int SNDbankadd_2(void* sema, void* bankImage) __asm__("SNDbankadd");

/**
 * Attaches a bank image already in main memory to the bank.
 *
 * Calls cBankInstance_UnAttach to drop any attached bank, stores @p mainMemData and @p mainMemSize at +0x10 and +0x14, registers
 * the image with SNDbankadd (the bank handle goes to +0x4) and sets the status word at +0x0 to 1 (loaded). Called, by
 * bank index, by cBankManager_BANK_Attach (from cScriptSoundBankManager_LinkBank and cSSXAudio_AttachAudioBank).
 *
 * @param mainMemData  address of the bank image in main memory
 * @param mainMemSize  size of the image in bytes
 */
void cBankInstance::Attach(void* mainMemData, int mainMemSize)
{
    UnAttach();
    mpMainMemData = (char*)mainMemData;
    mMainMemDataSize = mainMemSize;
    SNDbankadd_2(&mBankHandle, mainMemData);
    mBankStatus = USED;
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", cBankInstance_UnAttach);
#ifdef SKIP_ASM
/**
 * Detaches the bank attached by cBankInstance_Attach.
 *
 * Sets mBankStatus to EMPTY; when mBankHandle is not kNoBankHandle it removes the bank with SNDbankremove and sets the
 * handle to kNoBankHandle; then it zeroes the main-memory data (+0x10) and size (+0x14) without freeing them. Called by
 * cBankInstance_Attach and, by bank index, by cBankManager_BANK_UnAttach.
 */
void cBankInstance::UnAttach()
{
    mBankStatus = EMPTY;
    if (mBankHandle != cBankInstance::kNoBankHandle) {
        SNDbankremove(mBankHandle);
        mBankHandle = cBankInstance::kNoBankHandle;
    }
    mpMainMemData = 0;
    mMainMemDataSize = 0;
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", cBankInstance_IsBankLoaded);
#ifdef SKIP_ASM
/**
 * Returns whether the bank holds the loaded file @p name.
 *
 * True only when mBankStatus is USED (loaded) and strcmp (strcmp) finds @p name equal to the bank's filename at +0x20.
 * cBankManager_BANK_SyncLoad and cBankManager_BANK_AsyncLoad use it to skip reloading a bank that is already loaded.
 *
 * @param name  file name to compare
 * @return 1 when the bank is loaded from @p name, else 0
 */
int cBankInstance::IsBankLoaded(void* name)
{
    int status = mBankStatus;
    if (status != USED) {
        return 0;
    }
    if (strcmp((const char*)name, (char*)&mBankFilename) != 0) {
        status = 0;
    }
    return status;
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", cBankInstance_OnBeginAsyncLoad);
#ifdef SKIP_ASM
/**
 * Prepares a bank slot for an asynchronous load: unloads whatever it holds and marks it loading.
 *
 * Calls cBankInstance_Unload and cBankInstance_SharedUnload (On Tour Unload and SharedUnload), sets mBankStatus to
 * LOADING and, for a bank held in sound memory (mAllocLocation keSoundMemLocation_Sound), passes its sound memory
 * handle (+0xC) to virtual slot 6 (SetSoundMemLoadLimits) of the sound manager, the pManager of the cSoundSys virtual
 * base reached through gpBankManager->BankMonitor.mpVSoundSys. On Tour asserts the bank was not already loading and
 * that the handle is valid; retail checks neither.
 */
void cBankInstance::OnBeginAsyncLoad()
{
    Unload();
    SharedUnload();
    mBankStatus = LOADING;
    if (mAllocLocation == keSoundMemLocation_Sound) {
        gpBankManager->pManager->SetSoundMemLoadLimits(mSoundMemHandle);
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", cBankInstance_OnAsyncMainMemAlloc);
#ifdef SKIP_ASM
extern char str_DynamicSoundMem[];

// PORT: real body returns the buffer; a later caller in this unit declares it void(void*, int, int)

/**
 * Supplies main memory for an asynchronous bank load, allocating it ("DynamicSoundMem") unless the bank has
 * some.
 *
 * @param size  size in bytes
 * @param flags  memory flags
 * @return the bank's main-memory block
 */
void* cBankInstance::OnAsyncMainMemAlloc(int size, int flags)
{
    if (mAllocLocation == 0) {
        mpMainMemData = (char*)MEM_alloc(str_DynamicSoundMem, size, flags);
        mMainMemDataSize = size;
    }
    return mpMainMemData;
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", cBankInstance_OnAsyncMainMemSize__FPv);
#ifdef SKIP_ASM
/**
 * Returns the size of the main-memory buffer reserved for a bank's asynchronous load.
 *
 * @return the bank's main-memory data size (+0x14, On Tour mMainMemDataSize)
 */
int cBankInstance::OnAsyncMainMemSize()
{
    return mMainMemDataSize;
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", cBankInstance_OnEndAsyncLoad);
#ifdef SKIP_ASM
/**
 * Finishes a bank's asynchronous load: records the sound handle, the outcome and the file name.
 *
 * Calls virtual slot 7 (RestoreSoundMemLoadLimits) of the sound manager (gpBankManager->BankMonitor.mpVSoundSys->
 * pManager), stores the sound handle as the bank
 * handle (+0x4), sets the status (+0x0) to 1 (loaded) when the end state is 0 and to 0 otherwise, and copies the file
 * name into the bank's name buffer (+0x20, 64 bytes in On Tour). On Tour also checks the buffer against the reserved
 * one and the size against it and logs "WARNING: Asynchronous bank loading operation failed." on failure; retail drops
 * those, so the last two arguments are unused. The name is copied even when the load failed.
 *
 * @param id  the sound handle the loader returned
 * @param flag  the end state (On Tour eAsyncSysEndState); 0 means success
 * @param name  the loaded file's name
 * @param pBuffer  the load buffer (unused)
 * @param dataSize  the number of bytes loaded (unused)
 */
void cBankInstance::OnEndAsyncLoad(int id, eAsyncSysEndState flag, char* name, void* pBuffer, int dataSize)
{
    gpBankManager->pManager->RestoreSoundMemLoadLimits();
    mBankHandle = id;
    if (flag == keAsyncSysEndState_Complete) {
        mBankStatus = USED;
    } else {
        mBankStatus = EMPTY;
    }
    strcpy(mBankFilename, name);
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", cBankManager_cBankManager);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");

/**
 * Constructs the bank manager: its cAsyncSys and cBankMonitor bases, the bank table and the global gpBankManager.
 *
 * In a complete cBankManager it also builds the shared cSoundSys virtual base (g++ 2.95 does that, and the vtable
 * fix-up of a not-in-charge construction, itself). Allocates @p count banks ("BankInstances").
 *
 * @param count      maximum number of banks (On Tour MaxBanks)
 * @param audioMode  the audio mode (eSOUNDDEF_MODE), passed to cSoundSys and the bank monitor
 */
cBankManager::cBankManager(int count, int audioMode) : cSoundSys(audioMode), cBankMonitor(audioMode)
{
    mMaxBanks = count;
    cBankInstance** slot = &mBank;
    *slot = new ("BankInstances", 0, 0) cBankInstance[count];
    gpBankManager = this;
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", _$_12cBankManager);
#ifdef SKIP_ASM
extern "C" void _$_13cBankInstance(void* self, int flags);

/**
 * Destroys the bank manager: frees its bank instances and clears gpBankManager.
 *
 * Destroys the cBankInstance array mBank last-first with cBankInstance::~cBankInstance (on the PS2 its count is the
 * word 0x10 bytes before it) and frees it; g++ 2.95 then destroys the cBankMonitor and cAsyncSys bases (and the
 * cSoundSys virtual base in a complete object).
 */
cBankManager::~cBankManager()
{
    gpBankManager = 0;
    if (mBank != 0) {
#if RETAIL_VTABLES
        // delete[] mBank as g++ 2.95 inlines it: the element count sits in the 16-byte new[] cookie before the array,
        // and the block starts at the cookie
        cBankInstance* bankInstance = mBank + ((int*)mBank)[-4];
        while (mBank != bankInstance) {
            bankInstance--;
            _$_13cBankInstance(bankInstance, 0);
        }
        cMemMan_free((char*)mBank - 0x10);
#else
        // the constructor's new[] is clang's on the host, with clang's cookie (the count in the word before the
        // array): delete[] reads it, destroys the instances last first and frees the block
        delete[] mBank;
#endif /* RETAIL_VTABLES */
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/bankmanager", cBankManager_BANK_SyncLoad);
#ifdef SKIP_ASM
extern "C" void cBankInstance_SyncLoad(void* bank, void* id, int a3);

/**
 * Loads bank file @p id into bank slot @p i now, unless that slot already holds it.
 *
 * The slots are 0x60-byte bank instances in the array at +0xACC. When cBankInstance_IsBankLoaded says slot @p i is not loaded from
 * @p id, it cancels any queued asynchronous load of the slot (cAsyncSys_ASYNCSYS_Cancel) and loads it synchronously
 * with cBankInstance_SyncLoad. Callers pass the cBankManager reached through cMusicSys's mpVStreamSys
 * (cSSXAudio_InGameLoad, cSSXAudio_FrontEndLoad, cSSXAudio_LoadGruntBanks, cSSXAudio_LoadLoadingScreenBank).
 *
 * @param i  bank slot index
 * @param id  bank file name
 * @param mainMemFlag  passed to cBankInstance_SyncLoad (callers pass 0)
 */
void cBankManager::BANK_SyncLoad(int i, void* id, int mainMemFlag)
{
    int off = i * 0x60;
    if (((cBankInstance*)((char*)mBank + off))->IsBankLoaded(id) == 0) {
        ASYNCSYS_Cancel(i);
        cBankInstance_SyncLoad((char*)mBank + off, id, mainMemFlag);
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", cBankManager_BANK_UnLoad);
#ifdef SKIP_ASM
/**
 * Unloads bank slot @p i: calls cBankInstance_Unload on the 0x60-byte bank instance @p i of the array at +0xACC.
 *
 * @param i  bank slot index
 */
void cBankManager::BANK_UnLoad(int i)
{
    mBank[i].Unload();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/bankmanager", cBankManager_BANK_AsyncLoad);
#ifdef SKIP_ASM
/**
 * Queues an asynchronous load of bank file @p id into bank slot @p i, unless that slot already holds it.
 *
 * When cBankInstance_IsBankLoaded says slot @p i (a 0x60-byte bank instance of the array at +0xACC) is not loaded from @p id, it
 * cancels any queued load of the slot (cAsyncSys_ASYNCSYS_Cancel) and calls cAsyncSys_ASYNCSYS_QueueLoad with the
 * slot's allocation location (+0x8 of the instance) and @p mainMemFlag. Called from cMusicSys_LoadRandomLoopBank (with 0x100) and
 * func_0029B818.
 *
 * @param i  bank slot index
 * @param id  bank file name
 * @param mainMemFlag  main-memory allocation flags for the load
 */
void cBankManager::BANK_AsyncLoad(int i, void* id, int mainMemFlag)
{
    if (mBank[i].IsBankLoaded(id) == 0) {
        ASYNCSYS_Cancel(i);
        ASYNCSYS_QueueLoad(i, (const char*)id, mBank[i].mAllocLocation, mainMemFlag);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/bankmanager", cBankManager_BANK_AllocMem);
#ifdef SKIP_ASM
/**
 * Allocates memory for bank slot @p i: forwards to cBankInstance_AllocMem on the 0x60-byte bank instance @p i of the
 * array at +0xACC and returns its result.
 *
 * cSSXAudio_InGameLoad uses it to reserve slots 3 (0x19000 bytes) and 12 (0x6A400 bytes) of main memory.
 *
 * @param i  bank slot index
 * @param mainMemSize  bytes of main memory
 * @param soundMemSize  bytes of sound memory
 * @param memFlags  allocation flags
 * @return cBankInstance_AllocMem's result
 */
void* cBankManager::BANK_AllocMem(int i, int mainMemSize, int soundMemSize, int memFlags)
{
    return mBank[i].AllocMem(mainMemSize, soundMemSize, memFlags);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/bankmanager", cBankManager_BANK_DeallocMem);
#ifdef SKIP_ASM
/**
 * Frees the memory of bank slot @p i: calls cBankInstance_DeallocMem on the 0x60-byte bank instance @p i of the array at +0xACC.
 *
 * cSSXAudio_InGamePurge uses it for slots 3 and 12, which cSSXAudio_InGameLoad allocated with cBankManager_BANK_AllocMem.
 *
 * @param i  bank slot index
 */
void cBankManager::BANK_DeallocMem(int i)
{
    mBank[i].DeallocMem();
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", cBankManager_BANK_ShareBank);
#ifdef SKIP_ASM
/**
 * Makes bank slot @p i share the memory of bank slot @p j: calls cBankInstance_ShareBank with those two 0x60-byte bank instances
 * of the array at +0xACC.
 *
 * @param i  bank slot that shares
 * @param j  bank slot whose memory is shared
 */
void cBankManager::BANK_ShareBank(int i, int j)
{
    mBank[i].ShareBank(&mBank[j]);
}
#endif
//100%
INCLUDE_ASM("sound/bankmanager", cBankManager_BANK_UnshareBank);
#ifdef SKIP_ASM
/**
 * Takes bank slot @p i out of its sharing ring: calls cBankInstance_UnshareBank on the 0x60-byte bank instance @p i of the array at
 * +0xACC.
 *
 * @param i  bank slot index
 */
void cBankManager::BANK_UnshareBank(int i)
{
    mBank[i].UnshareBank();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/bankmanager", cBankManager_BANK_Attach);
#ifdef SKIP_ASM
/**
 * Attaches a bank image in main memory to bank slot @p i: calls cBankInstance_Attach on the 0x60-byte bank instance @p i of
 * the array at +0xACC.
 *
 * Called by cScriptSoundBankManager_LinkBank and cSSXAudio_AttachAudioBank.
 *
 * @param i  bank slot index
 * @param mainMemData  address of the bank image
 * @param mainMemSize  size of the image in bytes
 */
void cBankManager::BANK_Attach(int i, void* mainMemData, int mainMemSize)
{
    mBank[i].Attach(mainMemData, mainMemSize);
}
#endif

//100%
INCLUDE_ASM("sound/bankmanager", cBankManager_BANK_UnAttach);
#ifdef SKIP_ASM
/**
 * Detaches the bank image from bank slot @p i: calls cBankInstance_UnAttach on the 0x60-byte bank instance @p i of the array at
 * +0xACC.
 *
 * Called by cScriptSoundBankManager_UnlinkBank and cSSXAudio_UnAttachAudioBank.
 *
 * @param i  bank slot index
 */
void cBankManager::BANK_UnAttach(int i)
{
    mBank[i].UnAttach();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/bankmanager", cBankManager_ASYNCSYS_OnBeginAsyncLoad);
#ifdef SKIP_ASM
/**
 * Async-loader callback for the start of a bank load: forwards it to that bank's instance.
 *
 * Calls cBankInstance_OnBeginAsyncLoad (On Tour cBankInstance::OnBeginAsyncLoad) on mBank[handle] (array at +0xACC, 0x60-byte records).
 * Slot 2 of the cAsyncSys interface vtable cSSXAudio_cBankManager_vtbl.
 *
 * @param i  the user handle given to the loader: the bank number
 */
void cBankManager::ASYNCSYS_OnBeginAsyncLoad(int i)
{
    mBank[i].OnBeginAsyncLoad();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/bankmanager", cBankManager_ASYNCSYS_OnAsyncMainMemAlloc);
#ifdef SKIP_ASM
/**
 * Async-loader callback that allocates a bank's main-memory buffer: forwards it to that bank's instance.
 *
 * Calls cBankInstance::OnAsyncMainMemAlloc on mBank[handle] (+0xACC, 0x60-byte records) with the size and memory
 * flags. Slot 3 of the cAsyncSys interface vtable cSSXAudio_cBankManager_vtbl.
 *
 * @param i  the user handle given to the loader: the bank number
 * @param size  the buffer size in bytes
 * @param memflags  the allocation flags
 * @return the bank's main-memory buffer
 */
void* cBankManager::ASYNCSYS_OnAsyncMainMemAlloc(int i, int size, int memflags)
{
    return mBank[i].OnAsyncMainMemAlloc(size, memflags);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/bankmanager", cBankManager_ASYNCSYS_OnAsyncMainMemSize);
#ifdef SKIP_ASM
/**
 * Async-loader callback asking for the size of a bank's main-memory buffer: forwards it to that bank's instance.
 *
 * Calls cBankInstance::OnAsyncMainMemSize (cBankInstance_OnAsyncMainMemSize__FPv) on mBank[handle] (+0xACC, 0x60-byte
 * records). Slot 4 of the cAsyncSys interface vtable cSSXAudio_cBankManager_vtbl.
 *
 * @param i  the user handle given to the loader: the bank number
 * @return the size of the bank's main-memory buffer
 */
int cBankManager::ASYNCSYS_OnAsyncMainMemSize(int i)
{
    return mBank[i].OnAsyncMainMemSize();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/bankmanager", cBankManager_ASYNCSYS_OnEndAsyncLoad);
#ifdef SKIP_ASM
/**
 * Async-loader callback for the end of a bank load: forwards the outcome to that bank's instance.
 *
 * Calls cBankInstance_OnEndAsyncLoad (On Tour cBankInstance::OnEndAsyncLoad) on mBank[handle] (+0xACC, 0x60-byte records) with the
 * other five arguments unchanged. Slot 5 of the cAsyncSys interface vtable cSSXAudio_cBankManager_vtbl.
 *
 * @param i  the user handle given to the loader: the bank number
 * @param soundHandle  the sound handle the load produced
 * @param endState  the end state (On Tour eAsyncSysEndState; 0 = success)
 * @param pFilename  the file name
 * @param pBuffer  the load buffer
 * @param dataSize  the number of bytes loaded
 */
void cBankManager::ASYNCSYS_OnEndAsyncLoad(int i, int soundHandle, eAsyncSysEndState endState, char* pFilename,
                                           void* pBuffer, int dataSize)
{
    mBank[i].OnEndAsyncLoad(soundHandle, endState, pFilename, pBuffer, dataSize);
}
#endif
