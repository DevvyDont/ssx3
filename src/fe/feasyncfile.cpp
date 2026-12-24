#include "common.h"
#include "ui/uithing.h"
#include "fe/feasyncmanager.h"
#include "ui/uiengine.h"
#include "fe/festatempcircuit.h"
#include "ui/uiscreen.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "bx/bx.h"
#include "ui/uiinput.h"
#include "util/locale.h"
#include "fe/festateload.h"
#include "fe/festateoptions.h"
#include "ealib/shape.h"
#include "ui/uilistbox.h"
#include "online/onlineevent.h"
#include "be/beintoption.h"
#include "online/privatemessage.h"
#include "sound/ssxaudio.h"
#include "ui/uiprogress.h"
#include "ui/uiscrollbar.h"
#include "bx/appman.h"
#include "util/menu.h"
#include "fe/festatenethelppopup.h"
#include "ui/uimenu.h"
#include "fe/screenpopup.h"
#include "fe/keyboardpopup.h"
#include "be/beintnewrace.h"
#include "ui/uitext.h"
#include "fe/festatelogin.h"
#include "fe/festatenetcreateroompopup.h"
#include "fe/festateauthdnas.h"
#include "fe/festatenetquickmessages.h"
#include "fe/festateonlineagreement.h"
#include "fe/festatereadmessagepopup.h"
#include "fe/festatenetquickplaypopup.h"
#include "fe/festateonlinecharacterselect.h"
#include "fe/festatecreateduplicate.h"
#include "fe/festatechatroom.h"
#include "fe/festatenetchallenge.h"
#include "fe/festatenetaccount.h"
#include "fe/festatestats.h"
#include "fe/festatenetlobby.h"
#include "fe/festatenetcreate.h"
#include "fe/festatenetconfig.h"
#include "fe/festatenetmessenger.h"
#include "ealib/hlafile.h"
#include "online/buddyman.h"
#include "render/ps2graphicsman.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "fe/festatenetnews.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festatenetssxworld.h"
#include "util/bxmemcard.h"
#include "be/beintmission.h"
#include "be/beintstat.h"
#include "online/connman.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/filesys.h"
#include "fe/feasyncfile.h"
#include "fe/festatecharselect.h"
#include "fe/festaterewards.h"
#include "fe/messagecenter.h"
#include "libc.h"
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

//100%
INCLUDE_ASM("fe/feasyncfile", __15cFEAsyncManager);
#ifdef SKIP_ASM
extern "C" void FILESYS_addbigsync(char* name, int a1, int a2, void* out);

/**
 * Constructs the front end's async manager, opening data/ui/mapgfx.big when it exists (handle at +0x58C).
 */
cFEAsyncManager::cFEAsyncManager()
{
    if (BXFILE_exists("data/ui/mapgfx.big") != 0) {
        FILESYS_addbigsync("data/ui/mapgfx.big", 0, 100, (char*)&mMapGfxBigFile);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", _$_15cFEAsyncManager);
#ifdef SKIP_ASM
extern "C" void FILESYS_delbigsync(void* handle, int arg);

/**
 * Destroys the async manager: closes data/ui/mapgfx.big if it exists, then frees the object when asked to.
 */
cFEAsyncManager::~cFEAsyncManager()
{
    if (BXFILE_exists("data/ui/mapgfx.big") != 0) {
        FILESYS_delbigsync((void*)mMapGfxBigFile, 100);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEAsyncManager_Init);
#ifdef SKIP_ASM
extern unsigned char str_empty_d[];

/**
 * Resets the front-end async file manager's five file slots to empty.
 *
 * Each slot (tFEAsyncFile) gets an empty name, a null data pointer, handle -1, useAsync 1, size 0, texture id -1,
 * status kFileFree and safeToDeleteTick -1.
 */
void cFEAsyncManager::Init()
{
    int i;
    for (i = 0; i < 5; i++) {
        unsigned char nulChar = str_empty_d[0];
        fileList[i].dataPtr = 0;
        fileList[i].fileName[0] = nulChar;
        fileList[i].asyncFileHandle = -1;
        fileList[i].useAsync = 1;
        fileList[i].fileSize = 0;
        fileList[i].texID = -1;
        fileList[i].fileStatus = kFileFree;
        fileList[i].safeToDeleteTick = -1;
    }
}
#endif


//100%
INCLUDE_ASM("fe/feasyncfile", cFEAsyncManager_UnloadAll);
#ifdef SKIP_ASM
/**
 * Unloads all five front-end async file slots (cFEAsyncManager_UnloadFEAsyncFile on 0-4).
 *
 * Nothing in the program calls it.
 *
 */
void cFEAsyncManager::UnloadAll()
{
    for (int i = 0; i < 5; i++) {
        UnloadFEAsyncFile(i);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEAsyncManager_Load3PeakPic);
#ifdef SKIP_ASM
struct cFEAsyncManager;

struct sFE3PeakPicEntry {
    char mName[0x108];
    int mParam; // 0x108
    char pad[0x11C - 0x10C];
};

struct sFE3PeakPicFiles {
    sFE3PeakPicEntry mFiles[1];
};

/**
 * Requests the whole-mountain map picture ("|map_mtn.ssh") into an async file slot.
 *
 * Writes the name into the slot, stores @p useAsync with it and sets the slot's status to kFileRequested.
 *
 * @param slot   index of the async file slot
 * @param useAsync  value stored with the request (On Tour's LoadLocationPic calls it useAsync)
 */
void cFEAsyncManager::Load3PeakPic(int slot, bool useAsync)
{
    sFE3PeakPicFiles* files = (sFE3PeakPicFiles*)this;
    sprintf(files->mFiles[slot].mName, "%s%s", gMap_3PeakFilename, ".ssh");
    files->mFiles[slot].mParam = useAsync;
    SetFileStatus(slot, kFileRequested);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEAsyncManager_Load1PeakPic);
#ifdef SKIP_ASM
struct cFEAsyncManager;

struct sFEPeakPicEntry {
    char mName[0x108];
    int mParam; // 0x108
    char pad[0x11C - 0x10C];
};

struct sFEPeakPicFiles {
    sFEPeakPicEntry mFiles[1];
};

/**
 * Requests one peak's map picture ("|map_peakA.ssh", B or C) into an async file slot.
 *
 * Writes the name into the slot, stores @p useAsync with it and sets the slot's status to kFileRequested.
 *
 * @param pic    the peak, 0 to 2
 * @param slot   index of the async file slot
 * @param useAsync  value stored with the request (On Tour's LoadLocationPic calls it useAsync)
 */
void cFEAsyncManager::Load1PeakPic(int pic, int slot, bool useAsync)
{
    sFEPeakPicFiles* files = (sFEPeakPicFiles*)this;
    sprintf(files->mFiles[slot].mName, "%s%s", gMap_1PeakFilenames[pic], ".ssh");
    files->mFiles[slot].mParam = useAsync;
    SetFileStatus(slot, kFileRequested);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEAsyncManager_LoadLocationPic);
#ifdef SKIP_ASM
/**
 * Requests a location's picture into an async file slot.
 *
 * The name is "|" + cBEMissionInterface_getPictureFileName() + ".ssh". A negative location ID requests nothing.
 *
 * @param id     the location ID (On Tour eBELocationID locID)
 * @param slot   index of the async file slot (On Tour pos)
 * @param useAsync  value stored with the request (On Tour useAsync)
 */
void cFEAsyncManager::LoadLocationPic(int id, int slot, bool useAsync)
{
    if (id >= 0) {
        cBEMissionInterface* iface = (cBEMissionInterface*)cBE::getBE()->getInterface(10);
        sFEPeakPicFiles* files = (sFEPeakPicFiles*)this;
        sprintf(files->mFiles[slot].mName, "%s%s%s", "|", iface->getPictureFileName(id), ".ssh");
        files->mFiles[slot].mParam = useAsync;
        SetFileStatus(slot, kFileRequested);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEAsyncManager_UnloadFEAsyncFile);
#ifdef SKIP_ASM
/**
 * Releases an async file slot at whatever stage its load is in and marks it free (kFileFree).
 *
 * kFileRequested: only the status changes. kFileLoading: releases the ASYNCFILE handle and frees the buffer.
 * kFileLoaded: keeps the texture and buffer and sets safeToDeleteTick to the graphics frame count (GrMan vtable
 * slot 114) + 14, so cFEAsyncManager_Update() frees them once that frame has passed.
 *
 * @param idx  index of the file slot (On Tour fileNum)
 */
void cFEAsyncManager::UnloadFEAsyncFile(int idx)
{
    if (GetFileStatus(idx) == kFileRequested) {
        SetFileStatus(idx, kFileFree);
    } else if (GetFileStatus(idx) == kFileLoading) {
        ASYNCFILE_release(fileList[idx].asyncFileHandle, 0, 0);
        if (fileList[idx].dataPtr != 0) {
            cMemMan_free(fileList[idx].dataPtr);
        }
        fileList[idx].dataPtr = 0;
        SetFileStatus(idx, kFileFree);
    } else if (GetFileStatus(idx) == kFileLoaded) {
        cPS2GraphicsMan* obj = GrMan;
        fileList[idx].safeToDeleteTick = obj->getCurrentFrameCount() + 0xE;
        SetFileStatus(idx, kFileFree);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEAsyncManager_GetFileStatus__FP15cFEAsyncManageri);
#ifdef SKIP_ASM
/**
 * Returns the status of one of the async manager's files.
 *
 * @param index  file slot, not range-checked
 * @return fileList[index].fileStatus
 */
int cFEAsyncManager::GetFileStatus(int index)
{
    return fileList[index].fileStatus;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEAsyncManager_SetFileStatus__FP15cFEAsyncManagerii);
#ifdef SKIP_ASM
/**
 * Sets the status of one of the async manager's files.
 *
 * @param index   file slot, not range-checked
 * @param status  value stored in fileList[index].fileStatus
 */
void cFEAsyncManager::SetFileStatus(int index, int status)
{
    fileList[index].fileStatus = status;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEAsyncManager_Update);
#ifdef SKIP_ASM
extern "C" void cFEAsyncManager_LoadDataFile(cFEAsyncManager* self, int idx);

/**
 * Advances the five async file slots by one frame: deferred frees, load starts and finished reads.
 *
 * A free or requested slot whose release frame (safeToDeleteTick) is before the current frame count and which
 * still holds a buffer releases its texture (GrMan vtable slot 50) and buffer; a requested slot past that frame
 * then starts loading (cFEAsyncManager_LoadDataFile()). A loading slot whose ASYNCFILE read is done
 * (kASYNCFILE_Done) becomes kFileLoaded: its handle is released and the image (file + its word at +0x14) becomes a
 * texture named "map" (GrMan slot 46), whose ID goes to texID.
 */
void cFEAsyncManager::Update()
{
    int i;
    for (i = 0; i < 5; i++) {
        if (GetFileStatus(i) == kFileFree || GetFileStatus(i) == kFileRequested) {
            cPS2GraphicsMan* obj = GrMan;
            if (fileList[i].safeToDeleteTick < obj->getCurrentFrameCount()) {
                if (fileList[i].dataPtr != 0) {
                    cPS2GraphicsMan* obj2 = GrMan;
                    obj2->RemoveTexture(fileList[i].texID);
                    if (fileList[i].dataPtr != 0) {
                        cMemMan_free(fileList[i].dataPtr);
                    }
                    fileList[i].dataPtr = 0;
                    fileList[i].safeToDeleteTick = 0;
                    fileList[i].texID = -1;
                }
            }
        }
        if (GetFileStatus(i) == kFileRequested) {
            cPS2GraphicsMan* obj = GrMan;
            if (fileList[i].safeToDeleteTick < obj->getCurrentFrameCount()) {
                LoadDataFile(i);
            }
        }
        if (GetFileStatus(i) == kFileLoading) {
            if (ASYNCFILE_getstatus(fileList[i].asyncFileHandle) == kASYNCFILE_Done) {
                SetFileStatus(i, kFileLoaded);
                ASYNCFILE_release(fileList[i].asyncFileHandle, 0, 0);
                cPS2GraphicsMan* obj = GrMan;
                // ORIGINAL-PTR: the loaded file is a texture file blob; its word at +0x14 is its SHAPE's byte offset.
                char* data = (char*)fileList[i].dataPtr;
                fileList[i].texID =
                    obj->AddTexture((const SHAPE*)(data + *(int*)(data + 0x14)), "map", 0, 0, -1);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEAsyncManager_GetFreeAsyncFile);
#ifdef SKIP_ASM
/**
 * Finds the first of the 5 async file slots that is idle.
 *
 * @return the slot index whose cFEAsyncManager_GetFileStatus() is kFileFree, or -1 when all 5 are busy
 */
int cFEAsyncManager::GetFreeAsyncFile()
{
    int i;
    for (i = 0; i < 5; i++) {
        if (GetFileStatus(i) == kFileFree) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEAsyncManager_FlushFEAsyncTextures);
#ifdef SKIP_ASM
/**
 * Releases the front-end's five asynchronously loaded textures.
 *
 * For each slot with data: unloads its texture id through graphics manager slot 50, frees the data (cMemMan_free),
 * then clears dataPtr and safeToDeleteTick and sets texID to -1.
 */
void cFEAsyncManager::FlushFEAsyncTextures()
{
    int i;
    for (i = 0; i < 5; i++) {
        if (fileList[i].dataPtr != 0) {
            cPS2GraphicsMan* obj = GrMan;
            obj->RemoveTexture(fileList[i].texID);
            if (fileList[i].dataPtr != 0) {
                cMemMan_free(fileList[i].dataPtr);
            }
            fileList[i].dataPtr = 0;
            fileList[i].safeToDeleteTick = 0;
            fileList[i].texID = -1;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEAsyncManager_LoadDataFile);
#ifdef SKIP_ASM
struct sFEAsyncFile {
    char name[0x100];
    void* data;    // 0x100
    int handle;    // 0x104
    int async;     // 0x108
    int size;      // 0x10C
    int pad110;
    int status;    // 0x114
    int pad118;
};

struct sFEAsyncFiles {
    sFEAsyncFile files[5];
};

// PORT: operator_new__FUi really takes (size, tag, flags, d)
extern "C" int ASYNCFILE_loadat(void* file, void* data, int size);
extern "C" void FILE_loadatz(void* file, void* data, int size);

/**
 * Starts reading a slot's file into a new buffer of a fixed 0x109A0 bytes (tag "FE Async Texture").
 *
 * Sets the status to 2 (loading). With the slot's async flag it starts an asynchronous read
 * (ASYNCFILE_loadat) and keeps its handle; otherwise it reads synchronously (FILE_loadatz) and sets
 * status 3 directly, skipping the texture step that cFEAsyncManager_Update() runs only for asynchronous
 * loads.
 *
 * @param idx  index of the file slot (On Tour fileNum)
 */
void cFEAsyncManager::LoadDataFile(int idx)
{
    sFEAsyncFiles* asyncMan = (sFEAsyncFiles*)this;
    void** pData;
    void** dataField;
    asyncMan->files[idx].size = 0x109A0;
    // &files[idx].data, spelled as slot 0's field plus idx slots: retail adds the 0x100 before the slot offset.
    dataField = &asyncMan->files[0].data;
    pData = dataField + idx * (sizeof(sFEAsyncFile) / sizeof(void*));
    *pData = operator_new(0x109A0, "FE Async Texture", 0x25000000, 0);
    SetFileStatus(idx, kFileLoading);
    if (asyncMan->files[idx].async != 0) {
        SetFileStatus(idx, kFileLoading);
        asyncMan->files[idx].handle = ASYNCFILE_loadat(&asyncMan->files[idx], *pData, asyncMan->files[idx].size);
    } else {
        FILE_loadatz(&asyncMan->files[idx], *pData, asyncMan->files[idx].size);
        SetFileStatus(idx, kFileLoaded);
    }
}
#endif
