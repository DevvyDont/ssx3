#include "vtable.h"
#include "common.h"
#include "be/beintoption.h"
#include "ui/uistate.h"
#include "scripter/scriptobjcammgr.h"
#include "visualfx/transitionman.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "scripter/datamanager.h"
#include "scripter/bxscriptengine.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "visualfx/cutscenetransitionman.h"
#include "bx/memory.h"
#include "ealib/filesys.h"
#include "ealib/hlsfile.h"
#include "ealib/real.h"
#include "visualfx/renderstateman.h"

//100%
INCLUDE_ASM("scripter/datamanager", __12cDataManagerii);
#ifdef SKIP_ASM
/**
 * Constructs a data manager with a pool of data-instance records, all placed on the empty list.
 *
 * @param memFlags  memory flags for the record pool ("tDataInstanceInfo")
 * @param maxDataInstances  number of instance records
 */
cDataManager::cDataManager(int memFlags, int maxDataInstances)
{
    mMaxDataInstances = maxDataInstances;
    mpDataInstanceHeap = (tDataInstanceInfo*)operator_new(maxDataInstances * sizeof(tDataInstanceInfo),
                                                              "tDataInstanceInfo", memFlags, 0);
    mpEmptyDataInstanceList = 0;
    for (int i = 0; i < maxDataInstances; i++) {
        AddToEmptyInstanceList(&mpDataInstanceHeap[i]);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/datamanager", _$_12cDataManager);
#ifdef SKIP_ASM
/**
 * Destroys the data manager: frees the instance heap (+0x4) with cMemMan_free() when there is one.
 */
cDataManager::~cDataManager()
{
    void* instanceHeap = mpDataInstanceHeap;
    if (instanceHeap != 0) {
        cMemMan_free(instanceHeap);
    }
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cDataManager__cDataManager(cDataManager* self, int flags) __asm__("_$_12cDataManager");
extern "C" void cDataManager__cDataManager(cDataManager* self, int flags)
{
    self->cDataManager::~cDataManager();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("scripter/datamanager", AttachData__12cDataManagerPCcPvi);
#ifdef SKIP_ASM
extern "C" tDataInstanceInfo* cDataManager_AttachDataFromBigfile(cDataManager* self, char* big, tDataInstanceInfo* prev);

/**
 * Registers a block of data with the data manager and returns its instance record.
 *
 * Takes a free instance (cDataManager::GetEmptyInstance, On Tour GetEmptyInstance) and stores the data (+0x8), its size
 * (+0xC) and a reference count of 1 (+0x10). BIG_sizeofheader() then tells whether the data is a BIG archive
 * (REALabortflag is cleared around the call so a non-BIG block does not abort). A BIG file calls virtual slot 4 of the
 * manager's vtable (+0xC) and attaches its members with cDataManager_AttachDataFromBigfile; any other block calls slot
 * 2. Both callbacks get the name, data, size, the record and the record's +0x4 word.
 * cSSXScriptEngine::SyncLoadScriptBank and cSSXScriptEngine::ProcessAsyncLoadScriptBankComplete attach the script banks
 * with it.
 *
 * @param pName  the data's name, passed to the callbacks
 * @param data  the data block
 * @param size  its size in bytes
 * @return the instance record (the data handle)
 */
tDataInstanceInfo* cDataManager::AttachData(const char* pName, void* data, int size)
{
    tDataInstanceInfo* n = (tDataInstanceInfo*)GetEmptyInstance();
    int saved = REALabortflag;
    n->pData = data;
    n->isRoot = 1;
    n->dataSize = size;
    REALabortflag = 0;
    int big = BIG_sizeofheader((unsigned char*)data);
    REALabortflag = saved;
    if (big != 0) {
        OnAttachDataBigFile(pName, data, size, n->pUserData1, n->pUserData2);
        AttachDataFromBigfile((char*)data, n);
    } else {
        OnAttachData(pName, data, size, n->pUserData1, n->pUserData2);
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("scripter/datamanager", cDataManager_DetachData);
#ifdef SKIP_ASM
// PORT: the unit declares cDataManager_DetachData as returning void; it really returns the entry's key.

/**
 * Detaches an attached data handle and every instance linked to it, recycling their records.
 *
 * Each linked instance goes through the detach callback (virtual slot 3, OnDetachData); the head then gets slot 5
 * (OnDetachDataBigFile) when it had linked instances, otherwise slot 3.
 *
 * @param entry  the data handle returned by the attach
 * @return the detached data pointer, the handle's pData (On Tour returns void* pData)
 */
void* cDataManager::DetachData(tDataInstanceInfo* entry)
{
    tDataInstanceInfo* first = entry->pNext;
    if (first != 0) {
        tDataInstanceInfo* n = first;
        do {
            tDataInstanceInfo* next = n->pNext;
            OnDetachData(n->pData, n->dataSize, n->pUserData1, n->pUserData2);
            AddToEmptyInstanceList(n);
            n = next;
        } while (n != 0);
        OnDetachDataBigFile(entry->pData, entry->dataSize, entry->pUserData1, entry->pUserData2);
    } else {
        OnDetachData(entry->pData, entry->dataSize, entry->pUserData1, entry->pUserData2);
    }
    void* data = entry->pData;
    AddToEmptyInstanceList(entry);
    return data;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/datamanager", DetachAll__12cDataManager);
#ifdef SKIP_ASM
/**
 * Detaches every data entry of the data manager that is in use, through cDataManager_DetachData().
 */
void cDataManager::DetachAll()
{
    int i;
    for (i = 0; i < mMaxDataInstances; i++) {
        if (mpDataInstanceHeap[i].isRoot != 0) {
            DetachData(&mpDataInstanceHeap[i]);
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/datamanager", GetData__12cDataManagerP17tDataInstanceInfo);
#ifdef SKIP_ASM
/**
 * Returns the data of an attached-data handle: its pData word (+0x8 of the instance record).
 *
 * @param dataHandle  the handle cDataManager::AttachData returned
 * @return the attached data
 */
const void* cDataManager::GetData(tDataInstanceInfo* dataHandle)
{
    return dataHandle->pData;
}
#endif
//100%
INCLUDE_ASM("scripter/datamanager", GetDataUserData__12cDataManagerP17tDataInstanceInfoPPvT2);
#ifdef SKIP_ASM
/**
 * Reads the two user-data words of an attached-data handle (+0x0 and +0x4 of the instance record).
 *
 * @param dataHandle  the handle cDataManager::AttachData returned
 * @param out0  receives the first user-data word
 * @param out1  receives the second user-data word
 */
void cDataManager::GetDataUserData(tDataInstanceInfo* dataHandle, void** out0, void** out1)
{
    *out0 = dataHandle->pUserData1;
    *out1 = dataHandle->pUserData2;
}
#endif

//100%
INCLUDE_ASM("scripter/datamanager", cDataManager_AttachDataFromBigfile);
#ifdef SKIP_ASM
/**
 * Attaches every member of a BIG archive to the data manager as a chain of instance records, recursing into nested
 * archives.
 *
 * Walks the entries with BIG_locateentryz() (entry 0, then 1, 2, ... until it returns 0). A member that is itself a BIG
 * file (BIG_sizeofheader() with REALabortflag cleared) is attached recursively; any other member gets a free instance
 * (cDataManager::GetEmptyInstance) holding its address (+0x8) and size (+0xC), is linked after the previous record
 * through +0x14 and is announced through virtual slot 2 of the manager's vtable (+0xC) with its name, data, size,
 * record and record+0x4.
 *
 * Likely bug (also in On Tour): only the first BIG_locateentryz() call passes a size pointer; the later calls pass 0,
 * so every member after the first is recorded with the first member's size.
 *
 * @param big  the BIG archive in memory
 * @param prev  the record to chain the new records after
 * @return the last record of the chain
 */
tDataInstanceInfo* cDataManager::AttachDataFromBigfile(char* big, tDataInstanceInfo* prev)
{
    int ent[2];
    ent[0] = 0;
    ent[1] = 0;
    int i = 1;
    char* name = BIG_locateentryz(big, 0, 0, &ent[0], &ent[1]);
    while (name != 0) {
        char* sub = big + ent[0];
        int saved = REALabortflag;
        REALabortflag = 0;
        int headerSize = BIG_sizeofheader((unsigned char*)sub);
        REALabortflag = saved;
        if (headerSize != 0) {
            prev = AttachDataFromBigfile(sub, prev);
        } else {
            tDataInstanceInfo* n = (tDataInstanceInfo*)GetEmptyInstance();
            n->pData = sub;
            n->dataSize = ent[1];
            prev->pNext = n;
            prev = n;
            OnAttachData(name, sub, ent[1], prev->pUserData1, prev->pUserData2);
        }
        name = BIG_locateentryz(big, 0, i++, &ent[0], 0);
    }
    return prev;
}
#endif

//100%
INCLUDE_ASM("scripter/datamanager", cDataManager_AddToEmptyInstanceList__FPvT0);
#ifdef SKIP_ASM
/**
 * Clears a data instance record and pushes it onto the data manager's free list.
 *
 * Zeroes the record's first five words, links it in front of the list head at +0x8 through its next field
 * (+0x14), and makes it the new head.
 *
 * @param vnode  the instance record (On Tour tDataInstanceInfo*)
 */
void cDataManager::AddToEmptyInstanceList(void* vnode)
{
    tDataInstanceInfo* node = (tDataInstanceInfo*)vnode;
    node->pData = 0;
    node->dataSize = 0;
    node->isRoot = 0;
    node->pUserData1 = 0;
    node->pUserData2 = 0;
    node->pNext = (tDataInstanceInfo*)((void*)mpEmptyDataInstanceList);
    mpEmptyDataInstanceList = (tDataInstanceInfo*)node;
}
#endif

//100%
INCLUDE_ASM("scripter/datamanager", GetEmptyInstance__12cDataManager);
#ifdef SKIP_ASM
/**
 * Takes the first instance record off the manager's empty list (+0x8) and returns it with its next link (+0x14)
 * cleared.
 *
 * Quirk: the list is not checked for being empty.
 *
 * @return the instance record
 */
void* cDataManager::GetEmptyInstance()
{
    tDataInstanceInfo* head = mpEmptyDataInstanceList;
    mpEmptyDataInstanceList = (tDataInstanceInfo*)(head->pNext);
    head->pNext = 0;
    return ((void*)head);
}
#endif
